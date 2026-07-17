#!/usr/bin/env python3
"""Reject MFC UI classes, message maps, and dialog resources not in a baseline."""

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, List, Optional, Sequence, Set, Tuple

import check_mfc_free


SOURCE_SUFFIXES = frozenset({".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"})
RESOURCE_SUFFIXES = frozenset({".rc", ".rc2"})

MFC_UI_BASE = (
    r"(?:C(?:Dialog(?:Ex)?|PropertyPage|PropertySheet|Wnd|FrameWnd|MDIFrameWnd|"
    r"MDIChildWnd|View|FormView|ScrollView|TreeView|ListView|EditView|ToolBar|"
    r"StatusBar|ReBar|ControlBar)|C(?:ToolbarDialog|BaseFrameWnd|DatabaseFrameWnd)|"
    r"C?XTP[A-Za-z0-9_]+)"
)
UI_CLASS_PATTERN = re.compile(
    r"\bclass\s+(?:(?:[A-Z][A-Z0-9_]*(?:_API|_EXPORTS?)|"
    r"__declspec\s*\([^)]*\))\s+)*"
    r"(?P<class_name>[A-Za-z_][A-Za-z0-9_]*)\s*(?:final\s*)?"
    r":(?P<bases>[^\{;]*?)\bpublic\s+(?P<base_name>" + MFC_UI_BASE + r")\b",
    re.MULTILINE | re.DOTALL,
)
MESSAGE_MAP_PATTERN = re.compile(
    r"\bBEGIN_MESSAGE_MAP\s*\(\s*(?P<class_name>[A-Za-z_][A-Za-z0-9_:]*)\s*,\s*"
    r"(?P<base_name>[A-Za-z_][A-Za-z0-9_:]*)\s*\)"
)
DIALOG_RESOURCE_PATTERN = re.compile(
    r"^\s*(?P<resource_name>[A-Za-z_][A-Za-z0-9_]*)\s+DIALOG(?:EX)?\b",
    re.MULTILINE,
)


@dataclass(frozen=True, order=True)
class Fingerprint:
    kind: str
    path: str
    name: str
    base: str = ""

    def serialize(self) -> str:
        fields = (self.kind, self.path, self.name, self.base)
        return "\t".join(fields).rstrip("\t")

    @classmethod
    def parse(cls, line: str, line_number: int) -> "Fingerprint":
        fields = line.rstrip("\r\n").split("\t")
        if len(fields) not in (3, 4) or not all(fields[:3]):
            raise ValueError(f"line {line_number}: expected KIND<TAB>PATH<TAB>NAME[<TAB>BASE]")
        if fields[0] not in {"ui-class", "message-map", "dialog-resource"}:
            raise ValueError(f"line {line_number}: unknown fingerprint kind '{fields[0]}'")
        return cls(fields[0], check_mfc_free._normalise_path(fields[1]), fields[2], fields[3] if len(fields) == 4 else "")


@dataclass
class ScanResult:
    fingerprints: Set[Fingerprint]
    scanned_files: int
    errors: List[str]


def _without_cpp_comments(text: str) -> str:
    lines = []
    in_block_comment = False
    for raw_line in text.splitlines(keepends=True):
        code_line, in_block_comment = check_mfc_free._strip_cpp_comments(raw_line, in_block_comment)
        lines.append(code_line)
        if raw_line.endswith("\n") and not code_line.endswith("\n"):
            lines.append("\n")
    return "".join(lines)


def _fingerprints_for_file(path: Path, cwd: Path) -> Iterable[Fingerprint]:
    display_path = check_mfc_free._display_path(path, cwd)
    raw_text = path.read_bytes()
    if raw_text.startswith((b"\xff\xfe", b"\xfe\xff")):
        text = raw_text.decode("utf-16")
    else:
        text = raw_text.decode("utf-8-sig")
    code = _without_cpp_comments(text)

    if path.suffix.casefold() in SOURCE_SUFFIXES:
        for match in UI_CLASS_PATTERN.finditer(code):
            yield Fingerprint("ui-class", display_path, match.group("class_name"), match.group("base_name"))
        for match in MESSAGE_MAP_PATTERN.finditer(code):
            yield Fingerprint("message-map", display_path, match.group("class_name"), match.group("base_name"))
    elif path.suffix.casefold() in RESOURCE_SUFFIXES:
        for match in DIALOG_RESOURCE_PATTERN.finditer(code):
            yield Fingerprint("dialog-resource", display_path, match.group("resource_name"))


def scan_paths(
    inputs: Sequence[Path],
    *,
    cwd: Optional[Path] = None,
    exclude_patterns: Sequence[str] = check_mfc_free.DEFAULT_EXCLUDED_DIRS,
) -> ScanResult:
    working_directory = (cwd or Path.cwd()).resolve()
    files, errors = check_mfc_free._iter_files(inputs, working_directory, exclude_patterns)
    files = [
        path
        for path in files
        if path.suffix.casefold() in SOURCE_SUFFIXES | RESOURCE_SUFFIXES
    ]
    fingerprints: Set[Fingerprint] = set()

    for path in files:
        try:
            fingerprints.update(_fingerprints_for_file(path, working_directory))
        except UnicodeDecodeError as error:
            errors.append(
                f"{check_mfc_free._display_path(path, working_directory)}: not valid UTF-8 "
                f"(byte {error.start})"
            )
        except OSError as error:
            errors.append(f"{check_mfc_free._display_path(path, working_directory)}: cannot read: {error}")

    return ScanResult(fingerprints, len(files), errors)


def load_baseline(path: Path) -> Tuple[Set[Fingerprint], List[str]]:
    fingerprints: Set[Fingerprint] = set()
    errors: List[str] = []
    try:
        lines = path.read_text(encoding="utf-8-sig").splitlines()
    except (OSError, UnicodeDecodeError) as error:
        return fingerprints, [f"{path}: cannot read baseline: {error}"]

    for line_number, line in enumerate(lines, start=1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        try:
            fingerprint = Fingerprint.parse(line, line_number)
        except ValueError as error:
            errors.append(f"{path}:{error}")
            continue
        if fingerprint in fingerprints:
            errors.append(f"{path}:line {line_number}: duplicate fingerprint: {fingerprint.serialize()}")
        fingerprints.add(fingerprint)
    return fingerprints, errors


def format_baseline(fingerprints: Iterable[Fingerprint]) -> str:
    lines = [
        "# Existing MFC UI fingerprints. New entries fail check_mfc_ui_baseline.py.",
        "# Remove an entry after the corresponding legacy UI is deleted or migrated.",
    ]
    lines.extend(item.serialize() for item in sorted(fingerprints))
    return "\n".join(lines) + "\n"


def _create_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Reject MFC UI fingerprints that are absent from the checked-in legacy baseline."
    )
    parser.add_argument("paths", nargs="+", type=Path, help="source directories or files to scan")
    parser.add_argument("--baseline", type=Path, help="checked-in baseline file")
    parser.add_argument(
        "--emit-baseline",
        action="store_true",
        help="print a baseline for the current source tree instead of checking it",
    )
    parser.add_argument(
        "--exclude-dir",
        action="append",
        default=[],
        metavar="DIR_GLOB",
        help="add a case-insensitive directory exclusion glob",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = _create_argument_parser()
    arguments = parser.parse_args(argv)
    if not arguments.emit_baseline and arguments.baseline is None:
        parser.error("--baseline is required unless --emit-baseline is used")

    exclude_patterns = list(check_mfc_free.DEFAULT_EXCLUDED_DIRS) + arguments.exclude_dir
    result = scan_paths(arguments.paths, exclude_patterns=exclude_patterns)
    for error in result.errors:
        print(f"error: {error}", file=sys.stderr)
    if result.errors:
        return 2

    if arguments.emit_baseline:
        print(format_baseline(result.fingerprints), end="")
        return 0

    baseline, baseline_errors = load_baseline(arguments.baseline)
    for error in baseline_errors:
        print(f"error: {error}", file=sys.stderr)
    if baseline_errors:
        return 2

    additions = sorted(result.fingerprints - baseline)
    removals = baseline - result.fingerprints
    for fingerprint in additions:
        print(f"new MFC UI: {fingerprint.serialize()}")
    if additions:
        print(
            f"MFC UI baseline check failed: {len(additions)} new fingerprint(s) in "
            f"{result.scanned_files} scanned file(s)."
        )
        return 1

    print(
        f"MFC UI baseline check passed: {len(result.fingerprints)} legacy fingerprint(s), "
        f"{len(removals)} removed, {result.scanned_files} file(s) scanned."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
