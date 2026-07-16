#!/usr/bin/env python3
"""Fail when selected first-party source/build files contain MFC dependencies.

This checker is intentionally target-scoped: pass only directories or files that
have already been designated MFC-free.  It is not a whole-repository allowlist.
"""

import argparse
import fnmatch
import os
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Iterator, List, Optional, Sequence, Tuple


SCANNED_SUFFIXES = frozenset(
    {
        ".c",
        ".cc",
        ".cpp",
        ".cxx",
        ".c++",
        ".h",
        ".hh",
        ".hpp",
        ".hxx",
        ".inl",
        ".ipp",
        ".tpp",
        ".rc",
        ".rc2",
        ".cmake",
    }
)
SCANNED_NAMES = frozenset({"cmakelists.txt", "wscript"})

# Directory names are matched case-insensitively.  Explicitly passed files are
# still scanned, even when they live below one of these directories.
DEFAULT_EXCLUDED_DIRS = (
    ".git",
    ".hg",
    ".svn",
    "__pycache__",
    "node_modules",
    "3rdparty",
    "thirdparty",
    "third_party",
    "vendor",
    "vendors",
    "external",
    "externals",
    "sdk",
    "sdks",
)


@dataclass(frozen=True)
class Rule:
    rule_id: str
    description: str
    pattern: re.Pattern


RULES = (
    Rule(
        "mfc-header",
        "direct inclusion of an afx header",
        re.compile(
            r'^\s*#\s*include\s*[<"](?:[^>"]*[\\/])?afx[a-z0-9_+.-]*\.h[>"]',
            re.IGNORECASE,
        ),
    ),
    Rule(
        "cry-mfc-switch",
        "CryEngine MFC/XT precompiled-header switch",
        re.compile(r"\bCRY_USE_(?:MFC|XT)\b"),
    ),
    Rule(
        "mfc-rtti",
        "MFC run-time type information or serialization macro",
        re.compile(
            r"\b(?:DECLARE|IMPLEMENT)_(?:DYNAMIC|DYNCREATE|SERIAL)\b"
            r"|\b(?:RUNTIME_CLASS|DYNAMIC_DOWNCAST|STATIC_DOWNCAST)\s*\("
        ),
    ),
    Rule(
        "mfc-type",
        "MFC class or helper type",
        re.compile(
            # MFC classes live in the global namespace. This avoids false positives
            # for unrelated engine types such as Cry::UDR::CString.
            r"(?<![:\w])(?:"
            r"CObject|CCmdTarget|CWnd|CFrameWnd|CMDIFrameWnd|CMDIChildWnd|"
            r"CDialog|CDialogEx|CPropertyPage|CPropertySheet|CWinApp|CWinAppEx|"
            r"CDocument|CView|CFormView|CScrollView|CTreeView|CListView|CEditView|"
            r"CArchive|CRuntimeClass|CDataExchange|CWinThread|CException|"
            r"CString(?:A|W)?|CFileFind|CRecentFileList|CTime|CTimeSpan|POSITION|"
            r"CDC|CPaintDC|CClientDC|CWindowDC|CBitmap|CBrush|CPen|CFont|CRgn|"
            r"CImageList|CMenu|CToolBar|CStatusBar|CReBar|CToolTipCtrl|"
            r"CListCtrl|CTreeCtrl|CEdit|CButton|CComboBox|CListBox|CStatic|"
            r"CProgressCtrl|CSliderCtrl|CSpinButtonCtrl|CTabCtrl|CDateTimeCtrl|"
            r"CFile|CStdioFile|CMemFile|CFileDialog|CColorDialog|CFontDialog|"
            r"CPrintDialog|CPoint|CRect|CSize"
            r")\b"
        ),
    ),
    Rule(
        "mfc-message-map",
        "MFC message/dispatch map macro",
        re.compile(
            r"\b(?:BEGIN|END|DECLARE)_(?:MESSAGE|DISPATCH|EVENTSINK|INTERFACE|CONNECTION)_MAP\b"
            r"|\bON_(?:"
            r"WM_|COMMAND|UPDATE_COMMAND_UI|CONTROL|NOTIFY|MESSAGE|REGISTERED_MESSAGE|"
            r"THREAD_MESSAGE|BN_|CBN_|EN_|LBN_|STN_|LVN_|TVN_|NM_|HDN_|TTN_|DTN_|"
            r"UDN_|XTP_|OLE|DISPATCH|EVENT|PROPNOTIFY|PROPERTY"
            r")[A-Z0-9_]*\s*\("
        ),
    ),
    Rule(
        "mfc-runtime-api",
        "MFC application/runtime API",
        re.compile(
            r"\b(?:Afx[A-Z][A-Za-z0-9_]*(?=\s*\()|"
            r"AFX_(?:MANAGE_STATE|EXT_CLASS|DATA(?:_DEF)?|MSG|MODULE_STATE|"
            r"EXTENSION_MODULE|THREADPROC|CDECL)|afx_msg|AFXAPI)\b",
            re.IGNORECASE,
        ),
    ),
    Rule(
        "toolkitpro-api",
        "Codejock/XT ToolkitPro API",
        re.compile(r"\b(?:C?XTP[A-Za-z0-9_]*|XTToolkitPro)\b"),
    ),
    Rule(
        "editor-mfc-bridge",
        "legacy editor helper backed by MFC or the Qt/MFC HWND bridge",
        re.compile(
            r"\b(?:CVarBlock(?:Ptr)?|IVariable(?:Ptr)?|CVariable|CPropertyCtrl|"
            r"CPropertyItem|CFileUtil|QWinHost(?:Pane)?|QMfcApp|CToolbarDialog|"
            r"CBaseFrameWnd|CDatabaseFrameWnd)\b"
        ),
    ),
    Rule(
        "mfc-build-link",
        "MFC/ToolkitPro build or link dependency",
        re.compile(
            r"\b(?:_AFXDLL|ATLMFC|UseOfMfc|MFCToolsPlugin|ToolkitPro|XT_13_4|"
            r"copy_mfc_binaries|NO_WARN_MBCS_MFC_DEPRECATION)\b"
            r"|\buse_xt\s*\("
            r"|\bmfc(?:m|s)?\d+[a-z]*(?:\.lib|\.dll)?\b",
            re.IGNORECASE,
        ),
    ),
)
RULE_IDS = frozenset(rule.rule_id for rule in RULES)


@dataclass(frozen=True)
class Finding:
    path: Path
    display_path: str
    line_number: int
    rule_id: str
    description: str
    source_line: str

    def diagnostic(self) -> str:
        source = " ".join(self.source_line.strip().split())
        if len(source) > 240:
            source = source[:237] + "..."
        return (
            f"{self.display_path}:{self.line_number}: {self.rule_id}: "
            f"{self.description}: {source}"
        )


@dataclass(frozen=True)
class AllowPattern:
    path_glob: str
    rule_id: Optional[str]


@dataclass
class ScanResult:
    findings: List[Finding]
    scanned_files: int
    suppressed_findings: int
    errors: List[str]


def _normalise_path(value: str) -> str:
    value = value.replace("\\", "/")
    while value.startswith("./"):
        value = value[2:]
    return value


def _display_path(path: Path, cwd: Path) -> str:
    resolved = path.resolve()
    try:
        return resolved.relative_to(cwd.resolve()).as_posix()
    except ValueError:
        return resolved.as_posix()


def _matches_glob(pattern: str, candidates: Iterable[str]) -> bool:
    normalised_pattern = _normalise_path(pattern).casefold()
    patterns = [normalised_pattern]
    if normalised_pattern.startswith("**/"):
        patterns.append(normalised_pattern[3:])

    for candidate in candidates:
        normalised_candidate = _normalise_path(candidate).casefold()
        if any(fnmatch.fnmatchcase(normalised_candidate, item) for item in patterns):
            return True
    return False


def parse_allow_patterns(values: Sequence[str]) -> List[AllowPattern]:
    parsed = []
    for value in values:
        path_glob = value
        rule_id = None
        if "::" in value:
            path_glob, rule_id = value.rsplit("::", 1)
            if rule_id not in RULE_IDS and rule_id != "*":
                available = ", ".join(sorted(RULE_IDS))
                raise ValueError(
                    f"unknown rule id '{rule_id}' in allow pattern '{value}'; "
                    f"expected one of: {available}"
                )
        if not path_glob:
            raise ValueError(f"allow pattern '{value}' has an empty path glob")
        parsed.append(AllowPattern(path_glob, rule_id))
    return parsed


def _is_allowed(finding: Finding, allow_patterns: Sequence[AllowPattern]) -> bool:
    absolute_path = finding.path.resolve().as_posix()
    candidates = (finding.display_path, absolute_path, finding.path.name)
    for allow in allow_patterns:
        if allow.rule_id not in (None, "*", finding.rule_id):
            continue
        if _matches_glob(allow.path_glob, candidates):
            return True
    return False


def _is_scannable(path: Path) -> bool:
    return path.name.casefold() in SCANNED_NAMES or path.suffix.casefold() in SCANNED_SUFFIXES


def _directory_is_excluded(
    directory: Path,
    scan_root: Path,
    cwd: Path,
    exclude_patterns: Sequence[str],
) -> bool:
    relative_to_root = directory.relative_to(scan_root).as_posix()
    display = _display_path(directory, cwd)
    candidates = (directory.name, relative_to_root, display, directory.resolve().as_posix())
    return any(_matches_glob(pattern, candidates) for pattern in exclude_patterns)


def _iter_files(
    inputs: Sequence[Path],
    cwd: Path,
    exclude_patterns: Sequence[str],
) -> Tuple[List[Path], List[str]]:
    files = []
    errors = []
    seen = set()

    def add_file(path: Path) -> None:
        if not _is_scannable(path):
            return
        key = os.path.normcase(str(path.resolve()))
        if key not in seen:
            seen.add(key)
            files.append(path)

    for supplied_path in inputs:
        path = supplied_path if supplied_path.is_absolute() else cwd / supplied_path
        if not path.exists():
            errors.append(f"{_normalise_path(str(supplied_path))}: input path does not exist")
            continue
        if path.is_file():
            add_file(path)
            continue
        if not path.is_dir():
            errors.append(f"{_display_path(path, cwd)}: input is not a regular file or directory")
            continue

        for current_root, directory_names, file_names in os.walk(path, followlinks=False):
            current_path = Path(current_root)
            retained_directories = []
            for directory_name in sorted(directory_names, key=str.casefold):
                directory = current_path / directory_name
                if not _directory_is_excluded(directory, path, cwd, exclude_patterns):
                    retained_directories.append(directory_name)
            directory_names[:] = retained_directories

            for file_name in sorted(file_names, key=str.casefold):
                add_file(current_path / file_name)

    files.sort(key=lambda item: _display_path(item, cwd).casefold())
    return files, errors


def _strip_cpp_comments(line: str, in_block_comment: bool) -> Tuple[str, bool]:
    """Remove C/C++ comments while preserving quoted text and column order loosely."""

    output = []
    index = 0
    quote = None
    escaped = False
    while index < len(line):
        if in_block_comment:
            end = line.find("*/", index)
            if end < 0:
                return "".join(output), True
            in_block_comment = False
            index = end + 2
            continue

        character = line[index]
        next_character = line[index + 1] if index + 1 < len(line) else ""
        if quote is not None:
            output.append(character)
            if escaped:
                escaped = False
            elif character == "\\":
                escaped = True
            elif character == quote:
                quote = None
            index += 1
            continue

        if character in ('"', "'"):
            quote = character
            output.append(character)
            index += 1
        elif character == "/" and next_character == "/":
            break
        elif character == "/" and next_character == "*":
            in_block_comment = True
            index += 2
        else:
            output.append(character)
            index += 1

    return "".join(output), in_block_comment


def _strip_hash_comment(line: str) -> str:
    output = []
    quote = None
    escaped = False
    for character in line:
        if quote is not None:
            output.append(character)
            if escaped:
                escaped = False
            elif character == "\\":
                escaped = True
            elif character == quote:
                quote = None
            continue
        if character in ('"', "'"):
            quote = character
            output.append(character)
        elif character == "#":
            break
        else:
            output.append(character)
    return "".join(output)


def _scan_file(path: Path, cwd: Path) -> Iterator[Finding]:
    is_build_script = path.name.casefold() in SCANNED_NAMES or path.suffix.casefold() == ".cmake"
    in_block_comment = False
    with path.open("r", encoding="utf-8-sig", newline=None) as source:
        for line_number, raw_line in enumerate(source, start=1):
            if is_build_script:
                code_line = _strip_hash_comment(raw_line)
            else:
                code_line, in_block_comment = _strip_cpp_comments(raw_line, in_block_comment)

            for rule in RULES:
                if rule.pattern.search(code_line):
                    yield Finding(
                        path=path,
                        display_path=_display_path(path, cwd),
                        line_number=line_number,
                        rule_id=rule.rule_id,
                        description=rule.description,
                        source_line=raw_line,
                    )


def scan_paths(
    inputs: Sequence[Path],
    *,
    cwd: Optional[Path] = None,
    allow_patterns: Sequence[AllowPattern] = (),
    exclude_patterns: Sequence[str] = DEFAULT_EXCLUDED_DIRS,
) -> ScanResult:
    working_directory = (cwd or Path.cwd()).resolve()
    files, errors = _iter_files(inputs, working_directory, exclude_patterns)
    findings = []
    suppressed = 0

    for path in files:
        try:
            for finding in _scan_file(path, working_directory):
                if _is_allowed(finding, allow_patterns):
                    suppressed += 1
                else:
                    findings.append(finding)
        except UnicodeDecodeError as error:
            errors.append(
                f"{_display_path(path, working_directory)}: not valid UTF-8 "
                f"(byte {error.start})"
            )
        except OSError as error:
            errors.append(f"{_display_path(path, working_directory)}: cannot read: {error}")

    return ScanResult(findings, len(files), suppressed, errors)


def _create_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Check selected first-party C/C++/RC/CMake/wscript files for MFC and "
            "ToolkitPro dependencies."
        ),
        epilog=(
            "Allow patterns are case-insensitive path globs. Append '::RULE_ID' to "
            "limit an exception, for example: "
            "--allow-pattern '**/LegacyBridge.cpp::mfc-runtime-api'."
        ),
    )
    parser.add_argument("paths", nargs="+", type=Path, help="files or directories to scan")
    parser.add_argument(
        "--allow-pattern",
        action="append",
        default=[],
        metavar="PATH_GLOB[::RULE_ID]",
        help="suppress a known finding; repeat for multiple explicit exceptions",
    )
    parser.add_argument(
        "--exclude-dir",
        action="append",
        default=[],
        metavar="DIR_GLOB",
        help="add a case-insensitive directory exclusion glob",
    )
    parser.add_argument(
        "--no-default-excludes",
        action="store_true",
        help="scan common vendor directories instead of excluding them",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = _create_argument_parser()
    arguments = parser.parse_args(argv)
    try:
        allow_patterns = parse_allow_patterns(arguments.allow_pattern)
    except ValueError as error:
        parser.error(str(error))

    exclude_patterns = list(arguments.exclude_dir)
    if not arguments.no_default_excludes:
        exclude_patterns = list(DEFAULT_EXCLUDED_DIRS) + exclude_patterns

    result = scan_paths(
        arguments.paths,
        allow_patterns=allow_patterns,
        exclude_patterns=exclude_patterns,
    )

    for finding in result.findings:
        print(finding.diagnostic())
    for error in result.errors:
        print(f"error: {error}", file=sys.stderr)

    if result.errors:
        return 2
    if result.findings:
        print(
            f"MFC-free check failed: {len(result.findings)} finding(s) in "
            f"{result.scanned_files} scanned file(s) "
            f"({result.suppressed_findings} suppressed)."
        )
        return 1

    print(
        f"MFC-free check passed: {result.scanned_files} file(s) scanned "
        f"({result.suppressed_findings} finding(s) suppressed)."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
