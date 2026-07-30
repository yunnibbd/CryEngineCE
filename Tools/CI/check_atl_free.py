#!/usr/bin/env python3
"""Fail when selected first-party files contain Microsoft ATL/WTL dependencies."""

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterator, List, Optional, Sequence

import check_mfc_free


# ATL can also be injected by Python build helpers and generated Visual Studio
# project metadata, so scan those formats in addition to C/C++ and CMake.
check_mfc_free.SCANNED_SUFFIXES = check_mfc_free.SCANNED_SUFFIXES | frozenset(
    {".json", ".props", ".py", ".targets", ".vcxproj", ".xml"}
)


@dataclass(frozen=True)
class Rule:
    rule_id: str
    description: str
    pattern: re.Pattern


RULES = (
    Rule(
        "atl-header",
        "direct inclusion of a Microsoft ATL header",
        re.compile(
            r'^\s*#\s*include\s*[<"](?:[^>"]*[\\/])?atl[a-z0-9_+.-]*\.h[>"]',
            re.IGNORECASE,
        ),
    ),
    Rule(
        "cry-atl-wrapper",
        "CryEngine ATL compatibility wrapper or switch",
        re.compile(
            r"\bCryAtl(?:Mfc)?\.h\b|\bCRY_USE_ATL\b|"
            r"\bCRY_INCLUDE_WINDOWS_VIA_ATL_INCLUDES\b"
        ),
    ),
    Rule(
        "atl-type",
        "Microsoft ATL class or namespace",
        re.compile(
            r"(?<![:\w])(?:CCom[A-Z][A-Za-z0-9_]*|CAtl[A-Z][A-Za-z0-9_]*)\b|"
            r"\bATL::"
        ),
    ),
    Rule(
        "atl-conversion",
        "ATL string conversion helper",
        re.compile(
            r"(?<![:\w])(?:CA2W|CW2A|CT2A|CA2T|CW2T|CT2W|USES_CONVERSION)\b"
        ),
    ),
    Rule(
        "wtl-windowing",
        "ATL/WTL window class or message-map facility",
        re.compile(
            r"(?<![:\w])(?:CWindowImpl|CDialogImpl|CContainedWindow)\b|"
            r"\b(?:BEGIN_MSG_MAP|END_MSG_MAP|ALT_MSG_MAP|CHAIN_MSG_MAP|"
            r"REFLECT_NOTIFICATIONS|DEFAULT_REFLECTION_HANDLER|"
            r"REFLECTED_COMMAND_CODE_HANDLER|ATLASSERT)\b"
        ),
    ),
    Rule(
        "atl-build",
        "ATL include/library/toolchain dependency",
        re.compile(
            r"\batlmfc\b|\bUseOfAtl\b|\bATLMinimizesCRunTimeLibraryUsage\b|"
            r"Microsoft\.VisualStudio\.Component\.VC\.ATL\b|"
            r"\b_ATL_[A-Z0-9_]+\b",
            re.IGNORECASE,
        ),
    ),
)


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


@dataclass
class ScanResult:
    findings: List[Finding]
    scanned_files: int
    errors: List[str]


def _scan_file(path: Path, cwd: Path) -> Iterator[Finding]:
    is_hash_comment_file = (
        path.name.casefold() in check_mfc_free.SCANNED_NAMES
        or path.suffix.casefold() in {".cmake", ".py"}
    )
    in_block_comment = False
    raw_source = path.read_bytes()
    try:
        source = raw_source.decode("utf-8-sig")
    except UnicodeDecodeError:
        # Several legacy engine files use old single-byte encodings. ATL tokens
        # are ASCII, so a lossless Latin-1 fallback still detects every rule.
        source = raw_source.decode("latin-1")

    for line_number, raw_line in enumerate(source.splitlines(), start=1):
        if is_hash_comment_file:
            code_line = check_mfc_free._strip_hash_comment(raw_line)
        elif path.suffix.casefold() in {".json", ".props", ".targets", ".vcxproj", ".xml"}:
            code_line = raw_line
        else:
            code_line, in_block_comment = check_mfc_free._strip_cpp_comments(
                raw_line, in_block_comment
            )

        for rule in RULES:
            if rule.pattern.search(code_line):
                yield Finding(
                    path=path,
                    display_path=check_mfc_free._display_path(path, cwd),
                    line_number=line_number,
                    rule_id=rule.rule_id,
                    description=rule.description,
                    source_line=raw_line,
                )


def scan_paths(
    inputs: Sequence[Path],
    *,
    cwd: Optional[Path] = None,
    exclude_patterns: Sequence[str] = check_mfc_free.DEFAULT_EXCLUDED_DIRS,
) -> ScanResult:
    working_directory = (cwd or Path.cwd()).resolve()
    files, errors = check_mfc_free._iter_files(
        inputs, working_directory, exclude_patterns
    )
    findings = []

    for path in files:
        try:
            findings.extend(_scan_file(path, working_directory))
        except OSError as error:
            errors.append(
                f"{check_mfc_free._display_path(path, working_directory)}: "
                f"cannot read: {error}"
            )

    return ScanResult(findings, len(files), errors)


def _create_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Check selected first-party files for Microsoft ATL/WTL dependencies."
    )
    parser.add_argument("paths", nargs="+", type=Path, help="files or directories to scan")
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
    arguments = _create_argument_parser().parse_args(argv)
    exclude_patterns = list(arguments.exclude_dir)
    if not arguments.no_default_excludes:
        exclude_patterns = list(check_mfc_free.DEFAULT_EXCLUDED_DIRS) + exclude_patterns

    result = scan_paths(arguments.paths, exclude_patterns=exclude_patterns)
    for finding in result.findings:
        print(finding.diagnostic())
    for error in result.errors:
        print(f"error: {error}", file=sys.stderr)

    if result.errors:
        return 2
    if result.findings:
        print(
            f"ATL-free check failed: {len(result.findings)} finding(s) in "
            f"{result.scanned_files} scanned file(s)."
        )
        return 1

    print(f"ATL-free check passed: {result.scanned_files} file(s) scanned.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
