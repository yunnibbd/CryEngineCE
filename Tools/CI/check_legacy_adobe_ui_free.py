#!/usr/bin/env python3
"""Reject new Scaleform/GFx/Flash dependencies in CryEngine-owned files.

The default mode compares the current tree with a checked-in debt baseline.
Existing findings may disappear, but a new fingerprint or a higher occurrence
count fails the check.  ``--strict`` is the final zero-debt mode.
"""

import argparse
import copy
import fnmatch
import re
import sys
import zipfile
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Iterator, List, Optional, Sequence, Tuple


TEXT_SUFFIXES = frozenset(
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
        ".m",
        ".mm",
        ".cs",
        ".i",
        ".lua",
        ".rc",
        ".rc2",
        ".cmake",
        ".py",
        ".json",
        ".xml",
        ".cfg",
        ".ini",
        ".txt",
        ".cryproject",
        ".cryengine",
        ".bat",
        ".cmd",
        ".ps1",
        ".sh",
        ".sln",
        ".vcxproj",
        ".props",
        ".targets",
        ".ninja",
        ".yaml",
        ".yml",
        ".cfx",
        ".ext",
        ".shader",
        ".thread_config",
    }
)
TEXT_NAMES = frozenset({"cmakelists.txt", "makefile"})
LEGACY_ASSET_SUFFIXES = frozenset({".swf", ".gfx", ".fla", ".as", ".jsfl", ".swd"})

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
    "bin",
    "solutions_cmake",
    "tools/python/python27/lib",
)

# These files necessarily contain the vocabulary that they validate.
SELF_EXCLUDED_FILES = frozenset(
    {
		"tools/ci/check_legacy_adobe_ui_free.py",
		"tools/ci/legacy_adobe_ui_baseline.txt",
		"tools/ci/check_fairygui_boundaries.cmake",
		"tools/ci/gamesdk_legacy_ui_impact.py",
		"tools/ci/migrate_gamesdk_ui_assets.py",
		"tools/ci/validate_gamesdk_fairygui_project.py",
    }
)


# Exclusion declarations reject obsolete inputs during packaging.
PACKAGING_EXCLUSIONS = {
    "tools/cryversionselector/release_project.py": re.compile(
        r'(?m)^RETIRED_UI_(?:MODULES = \("[a-z0-9_]+"(?:, "[a-z0-9_]+")*\)'
        r'|TYPES = \{"\.[a-z0-9]+"(?:, "\.[a-z0-9]+")*\})[ \t]*\r?$'
    ),
    "tools/cryversionselector/rc_jobs/game_assets.xml": re.compile(
        r'(?m)^[ \t]*<Properties LegacyUIAssets="[^"\n]*" />[ \t]*\r?$'
    ),
    "tools/pakshaders.bat": re.compile(
        r'(?m)^[ \t]*set "retiredShaderPattern=Scaleform\*"[ \t]*\r?$'
    ),
}


@dataclass(frozen=True)
class Rule:
    rule_id: str
    pattern: re.Pattern
    casefold_match: bool = False


CONTENT_RULES = (
    Rule(
        "scaleform-token",
        re.compile(
            r"\b(?:CryScaleform\w*|UNITY_CryScaleform\w*|"
            r"Scaleform(?:\d+|SDK|Helper|Interface|Schematyc|Selector)?|"
            r"(?:[A-Z0-9]+_)+SCALEFORM(?:[34]|_[A-Z0-9_]+)?)\b",
            re.IGNORECASE,
        ),
        True,
    ),
    Rule("gfx-token", re.compile(r"\bGFx[A-Za-z0-9_]*\b")),
    Rule("flash-interface", re.compile(r"\bIFlash(?:Player|UI|Variable)\w*\b")),
    Rule(
        "legacy-ui-interface",
        re.compile(
            r"\b(?:IUIAction|IUIElement|IUIEventSystem|IUIModule|"
            r"SUIArguments|SFlashVarValue)\w*\b"
        ),
    ),
    Rule(
        "flash-renderer",
        re.compile(
            r"\b(?:FlashRender\w*|CFlashTextureSource|DTS_I_FLASHPLAYER|"
            r"SF_(?:Create|Playback)\w*|(?:Start|Stop)LoadtimeFlashPlayback)\b"
        ),
    ),
    Rule("flashui-token", re.compile(r"FlashUI", re.IGNORECASE), True),
    Rule("legacy-tool", re.compile(r"\b(?:FlashPlayer|FxMediaPlayer|GFxExport|ActionScript)\b", re.IGNORECASE), True),
    Rule("legacy-ui-asset-reference", re.compile(r"\.(?:gfx|swf|fla|jsfl|swd)\b", re.IGNORECASE), True),
)


@dataclass(frozen=True, order=True)
class Fingerprint:
    rule_id: str
    path: str
    token: str

    def serialize(self, count: int) -> str:
        return "\t".join((self.rule_id, self.path, self.token, str(count)))

    @classmethod
    def parse(cls, line: str, line_number: int) -> Tuple["Fingerprint", int]:
        fields = line.rstrip("\r\n").split("\t")
        if len(fields) != 4 or not all(fields):
            raise ValueError(
                "line {}: expected RULE<TAB>PATH<TAB>TOKEN<TAB>COUNT".format(
                    line_number
                )
            )
        try:
            count = int(fields[3])
        except ValueError:
            raise ValueError("line {}: COUNT must be an integer".format(line_number))
        if count <= 0:
            raise ValueError("line {}: COUNT must be positive".format(line_number))
        return cls(fields[0], _normalise_path(fields[1]), fields[2]), count


@dataclass
class ScanResult:
    findings: Counter
    scanned_files: int
    errors: List[str]


def _normalise_path(value: str) -> str:
    return value.replace("\\", "/").lstrip("./").casefold()


def _display_path(path: Path, cwd: Path) -> str:
    try:
        return path.resolve().relative_to(cwd).as_posix()
    except ValueError:
        return path.resolve().as_posix()


def _matches_exclusion(relative_path: Path, patterns: Sequence[str]) -> bool:
    directory_parts = relative_path.parts[:-1]
    for index, part in enumerate(directory_parts):
        folded_part = part.casefold()
        folded_prefix = "/".join(directory_parts[: index + 1]).casefold()
        for pattern in patterns:
            folded_pattern = pattern.replace("\\", "/").casefold()
            if fnmatch.fnmatch(folded_part, folded_pattern) or fnmatch.fnmatch(
                folded_prefix, folded_pattern
            ):
                return True
    return False


def _iter_files(
    inputs: Sequence[Path], cwd: Path, exclude_patterns: Sequence[str]
) -> Tuple[List[Path], List[str]]:
    files = set()
    errors = []
    for source_path in inputs:
        path = source_path if source_path.is_absolute() else cwd / source_path
        try:
            path = path.resolve()
        except OSError as error:
            errors.append("{}: cannot resolve: {}".format(source_path, error))
            continue
        if not path.exists():
            errors.append("{}: path does not exist".format(source_path))
            continue
        candidates = [path] if path.is_file() else path.rglob("*")
        try:
            for candidate in candidates:
                if not candidate.is_file():
                    continue
                display_path = _display_path(candidate, cwd)
                normalised = _normalise_path(display_path)
                if normalised in SELF_EXCLUDED_FILES:
                    continue
                relative = Path(display_path)
                if _matches_exclusion(relative, exclude_patterns):
                    continue
                files.add(candidate.resolve())
        except OSError as error:
            errors.append("{}: cannot enumerate: {}".format(source_path, error))
    return sorted(files, key=lambda item: _display_path(item, cwd).casefold()), errors


def _path_findings(path: Path, display_path: str) -> Iterator[Fingerprint]:
    normalised_path = _normalise_path(display_path)
    if "scaleform" in normalised_path:
        yield Fingerprint("scaleform-path", normalised_path, "scaleform")
    if "flashui" in normalised_path:
        yield Fingerprint("flashui-path", normalised_path, "flashui")
    for tool_name in ("flashplayer", "gfxexport", "fxmediaplayer"):
        if tool_name in normalised_path:
            yield Fingerprint("legacy-tool-path", normalised_path, tool_name)
    if "GFx" in display_path:
        yield Fingerprint("gfx-path", normalised_path, "GFx")
    suffix = path.suffix.casefold()
    if suffix in LEGACY_ASSET_SUFFIXES:
        yield Fingerprint("legacy-asset", normalised_path, suffix)


def _content_findings(
    path: Path, display_path: str, raw_source: Optional[bytes] = None
) -> Iterator[Fingerprint]:
    if path.name.casefold() not in TEXT_NAMES and path.suffix.casefold() not in TEXT_SUFFIXES:
        return
    if raw_source is None:
        raw_source = path.read_bytes()
    try:
        source = raw_source.decode("utf-8-sig")
    except UnicodeDecodeError:
        # Every legacy identifier is ASCII, so this also handles old source encodings.
        source = raw_source.decode("latin-1")
    normalised_path = _normalise_path(display_path)
    exclusion = PACKAGING_EXCLUSIONS.get(normalised_path)
    if exclusion is not None:
        source = exclusion.sub("", source)
    for rule in CONTENT_RULES:
        for match in rule.pattern.finditer(source):
            token = match.group(0).casefold() if rule.casefold_match else match.group(0)
            yield Fingerprint(rule.rule_id, normalised_path, token)


def read_entry(archive: zipfile.ZipFile, info: zipfile.ZipInfo) -> bytes:
    """Read CryPak ZIP entries whose local header uses backslashes.

    Older CryPak writers normalized only the central-directory name. Python's
    zipfile correctly treats the mismatch as suspicious, so retry with the
    exact legacy local-header spelling while keeping extraction path-safe.
    """
    try:
        return archive.read(info)
    except zipfile.BadZipFile as original_error:
        legacy_info = copy.copy(info)
        legacy_info.orig_filename = info.orig_filename.replace("/", "\\")
        try:
            return archive.read(legacy_info)
        except zipfile.BadZipFile:
            raise original_error


def scan_paths(
    inputs: Sequence[Path],
    *,
    cwd: Optional[Path] = None,
    exclude_patterns: Sequence[str] = DEFAULT_EXCLUDED_DIRS
) -> ScanResult:
    working_directory = (cwd or Path.cwd()).resolve()
    files, errors = _iter_files(inputs, working_directory, exclude_patterns)
    findings = Counter()
    for path in files:
        display_path = _display_path(path, working_directory)
        try:
            findings.update(_path_findings(path, display_path))
            findings.update(_content_findings(path, display_path))
            if path.suffix.casefold() == ".pak":
                with zipfile.ZipFile(path) as archive:
                    for info in archive.infolist():
                        packed_path = Path(info.filename.replace("\\", "/"))
                        packed_display_path = f"{display_path}:{info.filename}"
                        findings.update(_path_findings(packed_path, packed_display_path))
                        if packed_path.suffix.casefold() == ".thread_config":
                            findings.update(
                                _content_findings(packed_path, packed_display_path, read_entry(archive, info))
                            )
        except (OSError, zipfile.BadZipFile) as error:
            errors.append("{}: cannot read: {}".format(display_path, error))
    return ScanResult(findings, len(files), errors)


def format_baseline(findings: Counter) -> str:
    lines = [
        "# Existing CryEngine-owned Scaleform/GFx/Flash debt.",
        "# New fingerprints or increased counts fail check_legacy_adobe_ui_free.py.",
        "# GameSDK and external project assets are intentionally outside this baseline.",
    ]
    lines.extend(
        fingerprint.serialize(findings[fingerprint])
        for fingerprint in sorted(findings)
    )
    return "\n".join(lines) + "\n"


def load_baseline(path: Path) -> Tuple[Counter, List[str]]:
    findings = Counter()
    errors = []
    try:
        lines = path.read_text(encoding="utf-8-sig").splitlines()
    except (OSError, UnicodeDecodeError) as error:
        return findings, ["{}: cannot read baseline: {}".format(path, error)]
    for line_number, line in enumerate(lines, start=1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        try:
            fingerprint, count = Fingerprint.parse(line, line_number)
        except ValueError as error:
            errors.append("{}:{}".format(path, error))
            continue
        if fingerprint in findings:
            errors.append(
                "{}:line {}: duplicate fingerprint: {}".format(
                    path, line_number, fingerprint.serialize(count)
                )
            )
        findings[fingerprint] = count
    return findings, errors


def _create_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Reject new Scaleform/GFx/Flash dependencies in CryEngine-owned files."
    )
    parser.add_argument("paths", nargs="+", type=Path, help="Engine files or directories to scan")
    parser.add_argument("--baseline", type=Path, help="checked-in ratchet baseline")
    parser.add_argument(
        "--emit-baseline",
        action="store_true",
        help="print the current findings as a baseline",
    )
    parser.add_argument(
        "--strict", action="store_true", help="fail on every finding and ignore the baseline"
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
        help="scan common generated/vendor directories",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = _create_argument_parser()
    arguments = parser.parse_args(argv)
    if not arguments.emit_baseline and not arguments.strict and arguments.baseline is None:
        parser.error("--baseline is required unless --emit-baseline or --strict is used")

    exclude_patterns = list(arguments.exclude_dir)
    if not arguments.no_default_excludes:
        exclude_patterns = list(DEFAULT_EXCLUDED_DIRS) + exclude_patterns
    result = scan_paths(arguments.paths, exclude_patterns=exclude_patterns)
    for error in result.errors:
        print("error: {}".format(error), file=sys.stderr)
    if result.errors:
        return 2

    if arguments.emit_baseline:
        print(format_baseline(result.findings), end="")
        return 0

    if arguments.strict:
        additions = result.findings
        removed_count = 0
    else:
        baseline, errors = load_baseline(arguments.baseline)
        for error in errors:
            print("error: {}".format(error), file=sys.stderr)
        if errors:
            return 2
        additions = Counter(
            {
                fingerprint: count - baseline.get(fingerprint, 0)
                for fingerprint, count in result.findings.items()
                if count > baseline.get(fingerprint, 0)
            }
        )
        removed_count = sum(
            max(0, count - result.findings.get(fingerprint, 0))
            for fingerprint, count in baseline.items()
        )

    for fingerprint in sorted(additions):
        print(
            "new legacy dependency: {} (+{})".format(
                fingerprint.serialize(result.findings[fingerprint]),
                additions[fingerprint],
            )
        )
    if additions:
        print(
            "Scaleform/Flash check failed: {} increased fingerprint(s), "
            "{} occurrence(s), {} file(s) scanned.".format(
                len(additions), sum(additions.values()), result.scanned_files
            )
        )
        return 1

    print(
        "Scaleform/Flash check passed: {} fingerprint(s), {} occurrence(s), "
        "{} removed occurrence(s), {} file(s) scanned.".format(
            len(result.findings),
            sum(result.findings.values()),
            removed_count,
            result.scanned_files,
        )
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
