#!/usr/bin/env python3
"""Validate a migrated GameSDK project without launching Sandbox.

This gate is intentionally project-facing: it checks the external writable
GameSDK copy as well as the assets stored inside its PAK files.  It never
modifies the launcher-owned GameSDK sample.
"""

from __future__ import print_function

import argparse
import json
import subprocess
import sys
from pathlib import Path

from migrate_gamesdk_ui_assets import LEGACY_EXTENSIONS, audit


REQUIRED_PLUGINS = {"CryFairyGUI", "CEVPlayer"}
FORBIDDEN_PLUGINS = {"CryScaleform"}
PACKAGE_CONTRACTS = (
    ("Bootstrap", "gamesdk/ui/gamesdk/bootstrap/modalwaiting.fui", "Main"),
    ("FrontEnd", "gamesdk/ui/gamesdk/frontend/mainmenu.fui", "Main"),
    ("Hud", "gamesdk/ui/gamesdk/hud/basics.fui", "Main"),
    ("Lobby", "gamesdk/ui/gamesdk/lobby/bag.fui", "Main"),
    ("Dialogs", "gamesdk/ui/gamesdk/dialogs/guide.fui", "Main"),
    ("WorldSpace", "gamesdk/ui/gamesdk/worldspace/joystick.fui", "Main"),
)


class Validation:
    def __init__(self):
        self.errors = []
        self.warnings = []

    def require(self, condition, message):
        if not condition:
            self.errors.append(message)

    def warn(self, condition, message):
        if not condition:
            self.warnings.append(message)


def load_project(path, validation):
    try:
        with path.open("r", encoding="utf-8") as stream:
            return json.load(stream)
    except (OSError, ValueError) as exc:
        validation.errors.append("Cannot read {}: {}".format(path, exc))
        return {}


def plugin_names(project):
    result = set()
    for plugin in project.get("require", {}).get("plugins", []):
        if not isinstance(plugin, dict):
            continue
        name = plugin.get("path") or plugin.get("name")
        if isinstance(name, str):
            result.add(name)
    return result


def validate_package(validator, package_path, resource_name, validation):
    try:
        process = subprocess.run(
            [str(validator), str(package_path), "--dump-only"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True,
            check=False,
        )
    except OSError as exc:
        validation.errors.append("Cannot run package validator: {}".format(exc))
        return

    if process.returncode != 0:
        detail = process.stderr.strip() or process.stdout.strip()
        validation.errors.append(
            "Invalid FairyGUI package {}: {}".format(package_path, detail)
        )
        return
    try:
        package = json.loads(process.stdout)
    except ValueError as exc:
        validation.errors.append(
            "Validator returned invalid JSON for {}: {}".format(package_path, exc)
        )
        return
    resources = {
        item.get("name")
        for item in package.get("items", [])
        if isinstance(item, dict) and item.get("type") == "component"
    }
    validation.require(
        resource_name in resources,
        "{} does not contain component {!r}".format(package_path, resource_name),
    )


def validate_video(video, validation):
    if not video.is_file():
        validation.errors.append("Missing CEVPlayer test video: {}".format(video))
        return
    try:
        with video.open("rb") as stream:
            signature = stream.read(4)
    except OSError as exc:
        validation.errors.append("Cannot read {}: {}".format(video, exc))
        return
    validation.require(
        signature == b"\x1a\x45\xdf\xa3",
        "{} is not an EBML/WebM file".format(video),
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("project_root", type=Path)
    parser.add_argument(
        "--validator",
        type=Path,
        required=True,
        help="Path to FairyGUIPackageValidator.exe",
    )
    parser.add_argument(
        "--release",
        action="store_true",
        help="Also reject official example seed packages that still need GameSDK authoring",
    )
    args = parser.parse_args()

    root = args.project_root.resolve()
    validation = Validation()
    validation.require(root.is_dir(), "Project root does not exist: {}".format(root))
    validation.require(args.validator.is_file(), "Missing validator: {}".format(args.validator))

    project_file = root / "gamesdk.cryproject"
    project = load_project(project_file, validation)
    plugins = plugin_names(project)
    for required in sorted(REQUIRED_PLUGINS):
        validation.require(required in plugins, "Missing required plugin: {}".format(required))
    for forbidden in sorted(FORBIDDEN_PLUGINS):
        validation.require(forbidden not in plugins, "Forbidden plugin is still enabled: {}".format(forbidden))

    for role, relative, resource in PACKAGE_CONTRACTS:
        package_path = root / relative
        validation.require(package_path.is_file(), "Missing {} package: {}".format(role, package_path))
        if package_path.is_file() and args.validator.is_file():
            validate_package(args.validator, package_path, resource, validation)
        atlases = list(package_path.parent.glob("*.dds")) if package_path.parent.is_dir() else []
        validation.require(bool(atlases), "{} has no DDS atlas beside it".format(package_path))

    assets = root / "gamesdk"
    if assets.is_dir():
        loose = [
            path for path in assets.rglob("*")
            if path.is_file() and path.suffix.lower() in LEGACY_EXTENSIONS
        ]
        for path in loose:
            validation.errors.append("Forbidden loose Adobe asset: {}".format(path))
    else:
        validation.errors.append("Missing GameSDK asset directory: {}".format(assets))

    try:
        legacy_entries = audit(root)
    except RuntimeError as exc:
        validation.errors.append(str(exc))
        legacy_entries = []
    for entry in legacy_entries:
        validation.errors.append(
            "Forbidden PAK content: {}:{} ({})".format(entry.pak, entry.name, entry.category)
        )

    validate_video(assets / "Videos" / "IntroMovies.webm", validation)
    validation.require(
        (root / "bin" / "win_x64" / "CryGameSDK.dll").is_file(),
        "Missing migrated bin/win_x64/CryGameSDK.dll",
    )

    contract_file = assets / "ui" / "gamesdk" / "packages.json"
    contract = load_project(contract_file, validation)
    production_ready = contract.get("production_ready") is True
    if args.release:
        validation.require(
            production_ready,
            "Release gate is closed by gamesdk/ui/gamesdk/packages.json: "
            "official example seeds have not been replaced by authored GameSDK pages",
        )
    elif not production_ready:
        validation.warnings.append(
            "Package/load gate passed, but production GameSDK page authoring and runtime smoke remain"
        )

    for message in validation.warnings:
        print("WARNING: {}".format(message))
    for message in validation.errors:
        print("ERROR: {}".format(message), file=sys.stderr)
    if validation.errors:
        print("GameSDK FairyGUI validation failed: {} error(s)".format(len(validation.errors)))
        return 1
    print(
        "GameSDK FairyGUI validation passed: {} packages, {} plugins, no legacy Adobe assets".format(
            len(PACKAGE_CONTRACTS), len(plugins)
        )
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
