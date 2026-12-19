"""Summarize the shadow submission and dynamic combat regression runs."""

import re
import sys
from collections import defaultdict
from pathlib import Path

from character_render_performance import compare_images, measurements, median, read_trace, summarize, write_csv


MAIN_TIMING_FIELDS = (
    "system", "animation_sync_camera", "pre_render", "main_render", "submit",
    "wait_render", "wait_gpu_mt", "wait_main", "wait_gpu_rt", "render_thread", "render_scene",
)


def main_timings(directory):
    rows = read_trace(directory)
    for begin, end in measurements(rows):
        label, phase, pair = begin[2:5]
        start = float(begin[1]) + (1000 if label == "character-motion" else 300)
        stop = float(end[1])
        frames = [row for row in rows if row and row[0] == "main-timing" and
                  row[2] == phase and row[3] == pair and start <= float(row[1]) <= stop]
        yield {
            "run": directory.name, "pair": int(pair), "phase": label, "samples": len(frames),
            **{f"{name}_p50_ms": median([float(row[index]) for row in frames])
               for index, name in enumerate(MAIN_TIMING_FIELDS, 4)},
        }


def cpu_sections(directory):
    rows = read_trace(directory)
    for begin, end in measurements(rows):
        start, stop = float(begin[1]) + 300, float(end[1])
        samples = [row for row in rows if row and row[0] == "cpu-section" and start <= float(row[1]) <= stop]
        sample_count = len({row[1] for row in samples})
        if not sample_count:
            continue
        timings = defaultdict(lambda: [0.0, 0.0])
        for row in samples:
            for key in (("module", row[3], row[3]), ("section", row[3], row[7])):
                totals = timings[key]
                totals[0] += float(row[4])
                totals[1] += float(row[5])
        for (kind, module, name), (self_ms, total_ms) in sorted(timings.items(), key=lambda item: -item[1][0]):
            yield {"run": directory.name, "phase": begin[2], "pair": int(begin[4]), "samples": sample_count,
                   "kind": kind, "module": module, "name": name,
                   "mean_self_ms": round(self_ms / sample_count, 4),
                   "mean_inclusive_ms": round(total_ms / sample_count, 4) if kind == "section" else ""}


def shadow_bindings(directory, log):
    pattern = re.compile(r"\[(?:VulkanShadowBindings|ShadowBindings)\] frame (\d+) (.*?) reuse (\d+) draws (\d+) material-and-extra switches (\d+)")
    for match in pattern.finditer(log):
        frame, label, enabled, draws, switches = match.groups()
        yield {"run": directory.name, "frame": int(frame), "pass": label, "enabled": int(enabled),
               "draws": int(draws), "resource_set_switches": int(switches)}


def reuse_storage(directory, log):
    pattern = re.compile(r"\[VulkanViewReuse\] frame (\d+) shadow (\d+) reused (\d+) available (\d+)")
    for match in pattern.finditer(log):
        frame, shadow, reused, available = map(int, match.groups())
        yield {"run": directory.name, "frame": frame, "shadow": shadow, "reused": reused, "available": available}


def run_health(directory, log):
    rows = read_trace(directory)
    humans = [row for row in rows if row and row[0] == "character-count"]
    assert_files = [re.search(r"\[File=([^\]]*)\]", entry) for entry in log.split("[Assert]")[1:]]
    filenames = [match[1].rsplit("\\", 1)[-1] for match in assert_files if match]
    tracer_growth = [tuple(map(int, match.groups())) for match in re.finditer(
        r"\[TracerPool\] grew to (\d+) slots for (\d+) active tracers", log)]
    return {"run": directory.name, "kills": log.count("KillPlayer"), "asserts": log.count("[Assert]"),
            "item_asserts": filenames.count("ItemSystem.cpp"),
            "attachment_asserts": filenames.count("AttachmentManager.cpp"),
            "hud_asserts": filenames.count("HUDMissionObjectiveSystem.cpp"),
            "tracer_asserts": filenames.count("TracerManager.cpp"),
            "tracer_pool_growths": len(tracer_growth),
            "tracer_slots_max_at_growth": max((row[0] for row in tracer_growth), default=""),
            "humans_min": min((int(row[3]) for row in humans), default=""),
            "unhidden_min": min((int(row[4]) for row in humans), default="")}


def add_settings(rows, directory):
    settings = [row[1:3] for row in read_trace(directory) if row and row[0] == "shadow-batch-setting" and len(row) == 3]
    for row in rows:
        pair = row["pair"]
        enabled = settings[pair] if pair < len(settings) else ("", "")
        yield {**row, "shadow_binding_reuse": enabled[0] if enabled[0] in ("0", "1") else "",
               "temporary_storage_reuse": enabled[1] if enabled[1] in ("0", "1") else ""}


def main(root):
    output = Path(__file__).resolve().parent
    tables = defaultdict(list)
    for directory in sorted(root.iterdir()):
        if not directory.is_dir() or not (directory / "done").is_file() or not (directory / "trace.csv").is_file():
            continue
        if directory.name.startswith("016-"):
            # The first range-merging experiment had no eligible merges and
            # its diagnostic read a render-thread-only API on worker threads.
            continue
        log = (directory / "capture.log").read_text(encoding="utf-8", errors="replace")
        tables["performance"].extend(add_settings(summarize(directory), directory))
        tables["main-timing"].extend(add_settings(main_timings(directory), directory))
        tables["cpu"].extend(cpu_sections(directory))
        tables["quality"].extend(compare_images(directory))
        tables["shadow-bindings"].extend(shadow_bindings(directory, log))
        tables["storage"].extend(reuse_storage(directory, log))
        tables["health"].append(run_health(directory, log))
    for name, rows in tables.items():
        write_csv(output / f"shadow-combat-{name}.csv", rows)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python shadow_combat_performance.py <test result directory>")
    main(Path(sys.argv[1]))
