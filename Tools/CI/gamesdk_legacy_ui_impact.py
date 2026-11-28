#!/usr/bin/env python3
"""Generate or verify the GameSDK legacy-UI zero-dependency report."""

import argparse
import re
import sys
from collections import Counter
from pathlib import Path


TEXT_SUFFIXES = frozenset({".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"})
RULES = (
    ("Flash player/variable ABI", re.compile(r"\bIFlash(?:Player|UI|Variable)\w*\b")),
    ("Dynamic Flash value ABI", re.compile(r"\bSFlashVarValue\b")),
    ("Legacy UI action/event ABI", re.compile(r"\b(?:IUIAction|IUIElement|IUIEventSystem|IUIModule|SUIArguments)\w*\b")),
    ("Global Flash UI service", re.compile(r"\bpFlashUI\b")),
    ("Scaleform/FlashUI implementation token", re.compile(r"\b(?:Scaleform|FlashUI)\w*\b", re.IGNORECASE)),
    ("CryUI/FairyGUI runtime", re.compile(r"\b(?:ICryUI|CryUI|CryFairyGUI|FairyGUI)\b")),
)


def scan(root: Path):
    files = []
    totals = Counter()
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.casefold() not in TEXT_SUFFIXES:
            continue
        raw = path.read_bytes()
        # Some untouched GameSDK 5.7.1 sources still contain legacy bytes.  The
        # audited ABI identifiers are ASCII, so preserve undecodable bytes as
        # surrogates instead of rewriting source files during this check.
        source = raw.decode("utf-8-sig", errors="surrogateescape")
        file_counts = Counter()
        for name, pattern in RULES:
            count = len(pattern.findall(source))
            if count:
                file_counts[name] = count
                totals[name] += count
        if file_counts:
            files.append((path, file_counts))
    return files, totals


def render(engine_root: Path, gamesdk_root: Path) -> str:
    files, totals = scan(gamesdk_root)
    relative_root = gamesdk_root.relative_to(engine_root).as_posix()
    total_occurrences = sum(totals.values())
    lines = [
        "# GameSDK 旧 UI ABI 清零报告",
        "",
        "> 使用 `Tools/CI/gamesdk_legacy_ui_impact.py` 检查 GameSDK C++ 中的旧 UI 引用。",
        "> 任一命中都会使 `--check` 失败。",
        "",
        "## 构建策略",
        "",
        "- 使用 `PROJECT_CRYENGINE_GAMESDK=ON` 构建 GameSDK。",
        "- 桌面 Launcher 的 GameSDK UI 加载原生 CryGameUI 插件。",
        "- 在检查旧 UI 引用的同时验证桌面 Release 构建和专用服务器构建。",
        "",
        "## 扫描摘要",
        "",
        f"- 扫描根目录：`{relative_root}`",
        f"- 直接依赖文件：**{len(files)}**",
        f"- 旧 ABI/实现标识命中：**{total_occurrences}**",
        "",
        "| 分类 | 命中数 |",
        "|---|---:|",
    ]
    for name, _ in RULES:
        lines.append(f"| {name} | {totals[name]} |")
    lines.extend(
        [
            "",
            "## 文件级影响",
            "",
            "| 文件 | 依赖分类（命中数） |",
            "|---|---|",
        ]
    )
    for path, counts in files:
        relative = path.relative_to(engine_root).as_posix()
        details = ", ".join(f"{name}: {counts[name]}" for name, _ in RULES if counts[name])
        lines.append(f"| `{relative}` | {details} |")
    lines.extend(
        [
            "",
            "## 禁止回流的 ABI",
            "",
            "以下接口已经从 GameSDK 消费者中清零，并由门禁持续禁止回流：",
            "`IFlashPlayer`、`IFlashUI`、`IFlashVariableObject`、`SFlashVarValue`、",
            "`IUIAction`、`IUIElement`、`IUIEventSystem`、`IUIModule`、`SUIArguments`",
            "以及全局 `pFlashUI` 服务。这里不提供兼容 stub。",
            "",
        ]
    )
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--engine-root", type=Path, default=Path.cwd())
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    engine_root = args.engine_root.resolve()
    gamesdk_root = engine_root / "Code" / "GameSDK"
    output = args.output if args.output.is_absolute() else engine_root / args.output
    if not gamesdk_root.is_dir():
        print(f"GameSDK root does not exist: {gamesdk_root}", file=sys.stderr)
        return 2

    content = render(engine_root, gamesdk_root)
    if args.check:
        try:
            current = output.read_text(encoding="utf-8-sig")
        except OSError as error:
            print(f"Cannot read impact report: {error}", file=sys.stderr)
            return 2
        if current != content:
            print(
                "GameSDK legacy-UI impact report is stale; run "
                "Tools/CI/gamesdk_legacy_ui_impact.py --output "
                "Documentation/GameSDK_Legacy_UI_Impact.md",
                file=sys.stderr,
            )
            return 1
        files, totals = scan(gamesdk_root)
        if files or sum(totals.values()):
            print("GameSDK still contains legacy UI dependencies", file=sys.stderr)
            return 1
        print("GameSDK legacy-UI report is current and dependency count is zero")
        return 0

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(content, encoding="utf-8")
    print(f"Wrote {output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
