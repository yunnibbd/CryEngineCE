#!/usr/bin/env python3
"""Audit, archive and remove legacy Adobe UI assets from a GameSDK copy.

The launcher-owned 5.7.1 sample is never modified. Point this tool at the
working migration copy (normally D:/codes/cpp/GameSDK_571_FairyGUI).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import stat
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile
from collections import Counter
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from typing import Iterable

from check_legacy_adobe_ui_free import read_entry


LEGACY_EXTENSIONS = {".gfx", ".swf", ".usm", ".fla", ".as", ".jsfl", ".swd"}
LEGACY_PREFIXES = (
    "libs/ui/uiactions/",
    "libs/ui/uielements/",
    "libs/ui/flashassets/",
)
PRECACHE_LIST = "scripts/gamerules/precachelists.xml"
LEGACY_PRECACHE_REFERENCE = re.compile(rb"<GFXs?\b|\.(?:gfx|swf|usm)\b", re.IGNORECASE)
LEGACY_PRECACHE_GROUP = re.compile(
    rb"[ \t]*<GFXs\b[^>]*?(?:/\s*>|>.*?</GFXs\s*>)[ \t]*(?:\r?\n)?",
    re.IGNORECASE | re.DOTALL,
)


@dataclass(frozen=True)
class LegacyEntry:
    pak: Path
    name: str
    size: int
    category: str


def normalized(name: str) -> str:
    return name.replace("\\", "/").lstrip("/").lower()


def category_for(name: str) -> str | None:
    value = normalized(name)
    suffix = PurePosixPath(value).suffix
    if suffix in LEGACY_EXTENSIONS:
        return suffix[1:].upper()
    if value.startswith("libs/ui/uiactions/"):
        return "UIAction XML"
    if value.startswith("libs/ui/uielements/"):
        return "UIElement XML"
    if value.startswith("libs/ui/flashassets/"):
        return "Flash asset directory"
    return None


def iter_paks(project_root: Path) -> Iterable[Path]:
    assets = project_root / "gamesdk"
    yield from sorted(assets.rglob("*.pak"), key=lambda path: str(path).lower())


def audit(project_root: Path) -> list[LegacyEntry]:
    result: list[LegacyEntry] = []
    for pak in iter_paks(project_root):
        try:
            with zipfile.ZipFile(pak, "r") as archive:
                for info in archive.infolist():
                    category = category_for(info.filename)
                    if normalized(info.filename) == PRECACHE_LIST:
                        if LEGACY_PRECACHE_REFERENCE.search(read_entry(archive, info)):
                            category = "Legacy UI preload references"
                    if category is not None:
                        result.append(LegacyEntry(pak, info.filename, info.file_size, category))
        except zipfile.BadZipFile as exc:
            raise RuntimeError(f"GameSDK PAK is not a readable ZIP archive: {pak}") from exc
    return result


def safe_relative(name: str) -> Path:
    parts = [part for part in PurePosixPath(name).parts if part not in ("", ".", "..")]
    return Path(*parts)


def extract_baseline(project_root: Path, entries: list[LegacyEntry]) -> Path:
    destination = project_root / "migration_baseline" / "legacy_adobe_ui"
    destination.mkdir(parents=True, exist_ok=True)
    grouped: dict[Path, list[LegacyEntry]] = {}
    for entry in entries:
        grouped.setdefault(entry.pak, []).append(entry)

    for pak, pak_entries in grouped.items():
        pak_root = destination / pak.relative_to(project_root / "gamesdk").with_suffix("")
        with zipfile.ZipFile(pak, "r") as archive:
            for entry in pak_entries:
                output = pak_root / safe_relative(entry.name)
                output.parent.mkdir(parents=True, exist_ok=True)
                output.write_bytes(read_entry(archive, archive.getinfo(entry.name)))

    manifest = {
        "source": str(project_root),
        "entries": [
            {
                "pak": str(entry.pak.relative_to(project_root)),
                "name": entry.name,
                "size": entry.size,
                "category": entry.category,
            }
            for entry in entries
        ],
    }
    (destination / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    return destination


def migration_target(action_name: str) -> tuple[str, str]:
    lowered = action_name.lower()
    if "dialog" in lowered or "confirmation" in lowered:
        return "UIDialogs + GameUI::Schema::Screen", "typed event bridge"
    if lowered.startswith("mm_lobby") or "joinmp" in lowered or "hostmp" in lowered:
        return "UILobbyMP/UIMultiPlayer + GameUI::EPackage::Lobby", "typed event bridge"
    if lowered.startswith("mm_"):
        return "UIMenuEvents/UISettings + GameUI::EPackage::FrontEnd", "typed event bridge"
    if lowered.startswith(("hud", "mp_", "sp_", "spmp_", "demo_hud")):
        return "UIGameEvents/UIHUD3D + GameUI::EPackage::Hud", "typed event bridge"
    if lowered == "displayusetext":
        return "UIEntityTag/UIEntityDynTexTag", "typed event bridge"
    if lowered == "sys_statecontrol":
        return "CUIManager state controller", "native state bridge"
    return "GameUI business-event bridge", "manual review"


ATTRIBUTE_PATTERN = re.compile(r'([A-Za-z_][A-Za-z0-9_:.-]*)="([^"]*)"')


def attributes(fragment: str) -> dict[str, str]:
    return {match.group(1): match.group(2) for match in ATTRIBUTE_PATTERN.finditer(fragment)}


def action_records(baseline: Path) -> list[dict[str, object]]:
    records: list[dict[str, object]] = []
    for source in sorted(baseline.rglob("UIActions/*.xml"), key=lambda path: str(path).lower()):
        try:
            text = source.read_text(encoding="utf-8-sig")
            graph_match = re.search(r"<Graph\b([^>]*)>", text, re.IGNORECASE)
            if graph_match is None:
                raise ValueError("missing Graph root")
            graph = attributes(graph_match.group(1))
        except (UnicodeDecodeError, ValueError) as exc:
            records.append({"name": source.stem, "error": str(exc), "source": source})
            continue

        classes: Counter[str] = Counter()
        elements: set[str] = set()
        for node_match in re.finditer(
            r"<Node\b([^>]*)>(.*?)</Node>", text, re.IGNORECASE | re.DOTALL
        ):
            node = attributes(node_match.group(1))
            class_name = node.get("Class", "")
            if class_name:
                classes[class_name] += 1
            inputs_match = re.search(r"<Inputs\b([^>]*)/?>", node_match.group(2), re.IGNORECASE)
            if inputs_match is not None:
                for key, value in attributes(inputs_match.group(1)).items():
                    if key.lower().endswith("_element") and value:
                        elements.add(value)
        target, status = migration_target(source.stem)
        records.append(
            {
                "name": source.stem,
                "description": graph.get("Description", ""),
                "group": graph.get("Group", ""),
                "classes": classes,
                "elements": sorted(elements),
                "target": target,
                "status": status,
                "source": source,
            }
        )
    return records


def write_action_report(records: list[dict[str, object]], report: Path, baseline: Path) -> None:
    report.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "# GameSDK UIAction 迁移映射",
        "",
        "此报告由 `Tools/CI/migrate_gamesdk_ui_assets.py` 从工作副本 PAK 中的旧 UIAction 图生成。",
        f"旧文件已归档到 `{baseline}`，运行资产不再以这些 XML 作为 UI 行为入口。",
        "",
        "| 旧 UIAction | 旧节点类 | 旧 UI 元素 | 新实现归属 | 状态 |",
        "|---|---|---|---|---|",
    ]
    for record in records:
        if "error" in record:
            lines.append(
                f"| {record['name']} | 解析失败 | - | 人工检查 | `{record['error']}` |"
            )
            continue
        classes = record["classes"]
        class_text = ", ".join(
            f"{name}×{count}" if count > 1 else name for name, count in sorted(classes.items())
        )
        element_text = ", ".join(record["elements"]) or "-"
        lines.append(
            f"| {record['name']} | {class_text or '-'} | {element_text} | "
            f"{record['target']} | {record['status']} |"
        )
    lines.extend(
        [
            "",
            "## 验收规则",
            "",
            "- GameSDK C++ 通过旧 UI ABI 检查。",
            "- UIAction 的输入输出通过 `GameUIContracts.h` 中的类型化事件传递。",
            "- PAK 校验覆盖旧 UI 资产、UIAction/UIElement 目录和关卡预加载引用。",
            "- 原 Launcher 缓存保持只读，所有删除只发生在迁移工作副本。",
            "",
        ]
    )
    report.write_text("\n".join(lines), encoding="utf-8")


def clone_zip_info(info: zipfile.ZipInfo) -> zipfile.ZipInfo:
    result = zipfile.ZipInfo(info.filename, info.date_time)
    result.comment = info.comment
    result.extra = info.extra
    result.internal_attr = info.internal_attr
    result.external_attr = info.external_attr
    result.create_system = info.create_system
    result.flag_bits = info.flag_bits
    result.compress_type = info.compress_type
    return result


def rewrite_pak(pak: Path) -> int:
    temp: Path | None = None
    with zipfile.ZipFile(pak, "r") as source:
        entries = source.infolist()
        removable = {info for info in entries if category_for(info.filename) is not None}
        updated_precaches = {}
        for info in entries:
            if normalized(info.filename) != PRECACHE_LIST:
                continue
            data = read_entry(source, info)
            if not LEGACY_PRECACHE_REFERENCE.search(data):
                continue
            cleaned = LEGACY_PRECACHE_GROUP.sub(b"", data)
            if LEGACY_PRECACHE_REFERENCE.search(cleaned):
                raise RuntimeError(f"{pak}:{info.filename} contains legacy references outside the preload groups")
            try:
                ET.fromstring(cleaned)
            except ET.ParseError as exc:
                raise RuntimeError(f"{pak}:{info.filename} would contain invalid XML") from exc
            updated_precaches[info] = cleaned

        if not removable and not updated_precaches:
            return 0

        fd, temp_name = tempfile.mkstemp(prefix=pak.name + ".", suffix=".tmp", dir=pak.parent)
        os.close(fd)
        temp = Path(temp_name)
        try:
            with zipfile.ZipFile(temp, "w", allowZip64=True) as destination:
                destination.comment = source.comment
                for info in entries:
                    if info in removable:
                        continue
                    data = updated_precaches[info] if info in updated_precaches else read_entry(source, info)
                    destination.writestr(clone_zip_info(info), data)
        except Exception:
            if temp.exists():
                temp.unlink()
            raise
    try:
        pak.chmod(pak.stat().st_mode | stat.S_IWRITE)
        os.replace(str(temp), str(pak))
    except Exception:
        if temp is not None and temp.exists():
            temp.unlink()
        raise
    return len(removable) + len(updated_precaches)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("project_root", type=Path)
    parser.add_argument("--extract", action="store_true", help="archive legacy entries")
    parser.add_argument("--report", type=Path, help="write UIAction migration Markdown")
    parser.add_argument("--rewrite-paks", action="store_true", help="remove legacy assets and clean preload lists")
    parser.add_argument("--check", action="store_true", help="fail if legacy entries remain")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    project_root = args.project_root.resolve()
    if not (project_root / "gamesdk.cryproject").is_file():
        print(f"Not a GameSDK migration copy: {project_root}", file=sys.stderr)
        return 2

    entries = audit(project_root)
    counts = Counter(entry.category for entry in entries)
    print(f"Legacy Adobe UI entries: {len(entries)}")
    for category, count in sorted(counts.items()):
        print(f"  {category}: {count}")

    baseline: Path | None = None
    if args.extract:
        baseline = extract_baseline(project_root, entries)
        print(f"Archived: {baseline}")
    if args.report:
        if baseline is None:
            baseline = project_root / "migration_baseline" / "legacy_adobe_ui"
        records = action_records(baseline)
        write_action_report(records, args.report.resolve(), baseline)
        print(f"UIAction report: {args.report.resolve()} ({len(records)} actions)")
    if args.rewrite_paks:
        removed = 0
        for pak in iter_paks(project_root):
            count = rewrite_pak(pak)
            if count:
                print(f"Cleaned {count} entries in {pak}")
                removed += count
        print(f"Cleaned total: {removed}")
        entries = audit(project_root)
    if args.check and entries:
        for entry in entries:
            print(f"{entry.pak}: {entry.name} ({entry.category})", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
