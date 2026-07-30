#!/usr/bin/env python3
"""Prevent regressions to MFC-backed editor object and edit-tool factories.

The editor still has a few explicit compatibility adapters.  Those call sites
must be documented with an immediately preceding ``MFC-COMPAT:`` comment.  New
first-party code should use TObjectClassDesc<T>, SEditToolFactory, or a typed
descriptor instead of adding another exception.
"""

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterator, List, Optional, Sequence, Tuple

import check_mfc_free


COMPAT_MARKER = "MFC-COMPAT:"
SOURCE_SUFFIXES = frozenset(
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
    }
)

EDITOR_OBJECT_TYPE = (
    r"(?:[A-Za-z_]\w*(?:Object|Entity|Point)|CGroup|CArea(?:Box|Sphere)|"
    r"CAICoverSurface|CAIReinforcementSpot|CProximityTrigger|CRefPicture|"
    r"CSplineDistributor|CVehicle(?:Component|Helper|Part|Prototype|Seat|Weapon))"
)

EDIT_TOOL_TYPE = r"(?:[A-Za-z_]\w*Tool|CObjectMode|DesignerEditor)"


@dataclass(frozen=True)
class Rule:
    rule_id: str
    description: str
    pattern: re.Pattern
    path_fragments: tuple = ()
    excluded_path_fragments: tuple = ()


RULES = (
    Rule(
        "legacy-object-descriptor",
        "direct CObjectClassDesc inheritance bypasses the typed object factory",
        re.compile(r":\s*public\s+CObjectClassDesc\b"),
    ),
    Rule(
        "legacy-runtime-create",
        "no-argument CRuntimeClass::CreateObject call bypasses a typed factory",
        re.compile(
            r"(?:\b[A-Za-z_]\w*Class|GetRuntimeClass\s*\(\s*\)|\brtc)"
            r"\s*->\s*CreateObject\s*\(\s*\)"
        ),
    ),
    Rule(
        "legacy-mfc-type-check",
        "MFC IsKindOf/RUNTIME_CLASS check in a migrated editor object domain",
        re.compile(r"\bIsKindOf\s*\(\s*RUNTIME_CLASS\s*\("),
        (
            "code/sandbox/editorqt/objects/",
            "code/sandbox/plugins/editorcommon/objects/",
            "code/sandbox/plugins/crydesigner/",
            "code/sandbox/plugins/vehicleeditor/",
            "code/sandbox/plugins/smartobjecteditor/",
            "code/sandbox/plugins/editortrackview/",
            "code/sandbox/plugins/editorparticle/",
        ),
    ),
    Rule(
        "legacy-mfc-object-type-check",
        "MFC IsKindOf/RUNTIME_CLASS check for an editor object type",
        re.compile(
            r"\bIsKindOf\s*\(\s*RUNTIME_CLASS\s*\(\s*"
            + EDITOR_OBJECT_TYPE
            + r"\b"
        ),
        ("code/sandbox/editorqt/",),
        ("code/sandbox/editorqt/objects/",),
    ),
    Rule(
        "legacy-object-mfc-macro",
        "MFC dynamic-type macro on an editor object class",
        re.compile(
            r"\b(?:DECLARE|IMPLEMENT)_(?:DYNAMIC|DYNCREATE)\s*\(\s*"
            + EDITOR_OBJECT_TYPE
            + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-object-dynamic-downcast",
        "MFC DYNAMIC_DOWNCAST for an editor object class",
        re.compile(
            r"\bDYNAMIC_DOWNCAST\s*\(\s*" + EDITOR_OBJECT_TYPE + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-object-runtime-class",
        "MFC runtime-class metadata exposed for an editor object class",
        re.compile(
            r"\bGetRuntimeClass\s*\([^)]*\)[^{;]*\{[^}\r\n]*"
            r"RUNTIME_CLASS\s*\(\s*"
            + EDITOR_OBJECT_TYPE
            + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-base-object-cobject",
        "CBaseObject must not inherit CObject or publish MFC dynamic metadata",
        re.compile(
            r"(?:\bCBaseObject\s*:\s*public\s+CObject\b|"
            r"\b(?:DECLARE|IMPLEMENT)_DYNAMIC\s*\(\s*CBaseObject\b)"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-edit-tool-mfc-type-check",
        "MFC IsKindOf/RUNTIME_CLASS check for an editor tool type",
        re.compile(
            r"\bIsKindOf\s*\(\s*RUNTIME_CLASS\s*\(\s*"
            + EDIT_TOOL_TYPE
            + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-edit-tool-mfc-macro",
        "MFC dynamic-type macro on an editor tool class",
        re.compile(
            r"\b(?:DECLARE|IMPLEMENT)_(?:DYNAMIC|DYNCREATE)\s*\(\s*"
            + EDIT_TOOL_TYPE
            + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-edit-tool-dynamic-downcast",
        "MFC DYNAMIC_DOWNCAST for an editor tool class",
        re.compile(r"\bDYNAMIC_DOWNCAST\s*\(\s*" + EDIT_TOOL_TYPE + r"\b"),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-edit-tool-runtime-class",
        "MFC runtime-class metadata exposed for an editor tool class",
        re.compile(
            r"\bGetRuntimeClass\s*\([^)]*\)[^{;]*\{[^}\r\n]*"
            r"RUNTIME_CLASS\s*\(\s*"
            + EDIT_TOOL_TYPE
            + r"\b"
        ),
        ("code/sandbox/",),
    ),
    Rule(
        "legacy-base-edit-tool-cobject",
        "CEditTool must not inherit CObject",
        re.compile(r"\bCEditTool\s*:\s*public\s+CObject\b"),
        ("code/sandbox/",),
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
        return (
            f"{self.display_path}:{self.line_number}: {self.rule_id}: "
            f"{self.description}: {source}"
        )


@dataclass
class ScanResult:
    findings: List[Finding]
    scanned_files: int
    suppressed_findings: int
    errors: List[str]


def _scan_file(path: Path, cwd: Path) -> Iterator[Tuple[Finding, bool]]:
    in_block_comment = False
    previous_line_has_marker = False
    display_path = check_mfc_free._display_path(path, cwd)
    normalised_display_path = display_path.casefold()

    with path.open("r", encoding="utf-8-sig", newline=None) as source:
        for line_number, raw_line in enumerate(source, start=1):
            code_line, in_block_comment = check_mfc_free._strip_cpp_comments(
                raw_line, in_block_comment
            )
            current_line_has_marker = COMPAT_MARKER in raw_line

            for rule in RULES:
                if rule.path_fragments and not any(
                    fragment in normalised_display_path
                    for fragment in rule.path_fragments
                ):
                    continue
                if rule.excluded_path_fragments and any(
                    fragment in normalised_display_path
                    for fragment in rule.excluded_path_fragments
                ):
                    continue
                if rule.pattern.search(code_line):
                    yield (
                        Finding(
                            path=path,
                            display_path=display_path,
                            line_number=line_number,
                            rule_id=rule.rule_id,
                            description=rule.description,
                            source_line=raw_line,
                        ),
                        current_line_has_marker or previous_line_has_marker,
                    )

            previous_line_has_marker = current_line_has_marker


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
    suppressed = 0

    for path in files:
        if path.suffix.casefold() not in SOURCE_SUFFIXES:
            continue
        try:
            for finding, is_suppressed in _scan_file(path, working_directory):
                if is_suppressed:
                    suppressed += 1
                else:
                    findings.append(finding)
        except UnicodeDecodeError as error:
            errors.append(
                f"{check_mfc_free._display_path(path, working_directory)}: "
                f"not valid UTF-8 (byte {error.start})"
            )
        except OSError as error:
            errors.append(
                f"{check_mfc_free._display_path(path, working_directory)}: "
                f"cannot read: {error}"
            )

    scanned_files = sum(
        1
        for path in files
        if path.suffix.casefold() in SOURCE_SUFFIXES
    )
    return ScanResult(findings, scanned_files, suppressed, errors)


def _create_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Check editor C/C++ files for direct legacy object descriptors and "
            "no-argument runtime-class creation."
        )
    )
    parser.add_argument("paths", nargs="+", type=Path, help="files or directories to scan")
    parser.add_argument(
        "--exclude-dir",
        action="append",
        default=[],
        metavar="DIR_GLOB",
        help="add a case-insensitive directory exclusion glob",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    arguments = _create_argument_parser().parse_args(argv)
    result = scan_paths(
        arguments.paths,
        exclude_patterns=list(check_mfc_free.DEFAULT_EXCLUDED_DIRS)
        + list(arguments.exclude_dir),
    )

    for finding in result.findings:
        print(finding.diagnostic())
    for error in result.errors:
        print(f"error: {error}", file=sys.stderr)

    if result.errors:
        return 2
    if result.findings:
        print(
            f"Editor factory check failed: {len(result.findings)} finding(s) in "
            f"{result.scanned_files} scanned file(s) "
            f"({result.suppressed_findings} compatibility finding(s) suppressed)."
        )
        return 1

    print(
        f"Editor factory check passed: {result.scanned_files} file(s) scanned "
        f"({result.suppressed_findings} compatibility finding(s) suppressed)."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
