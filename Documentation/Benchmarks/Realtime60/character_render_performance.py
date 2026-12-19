"""Summarize the 60-character raster/path tracing comparisons."""

import csv
import math
import re
import statistics
import sys
from pathlib import Path


def quantile(values, fraction=.5):
    if not values:
        return ""
    ordered = sorted(values)
    return round(ordered[max(0, math.ceil(len(ordered) * fraction) - 1)], 3)


def median(values):
    return round(statistics.median(values), 3) if values else ""


def read_trace(directory):
    with (directory / "trace.csv").open(encoding="utf-8", errors="replace", newline="") as stream:
        return list(csv.reader(stream))


def measurements(rows):
    events = [row for row in rows if row and row[0] == "event"]
    for event in events:
        label = event[2]
        if label in ("character-static", "character-motion"):
            end_label = label + "-end"
        elif label == "measured" and event[3] == "6":
            end_label = "return"
        else:
            continue
        end = next((row for row in events if row[2] == end_label and
                    row[4] == event[4] and float(row[1]) > float(event[1])), None)
        if end:
            yield event, end


def summarize(directory):
    rows = read_trace(directory)
    for begin, end in measurements(rows):
        label, phase, run = begin[2:5]
        # The first movement frame follows a synchronous screenshot. Keep the
        # comparison window clear of that operation and transition frames.
        start_time = float(begin[1]) + (1000 if label == "character-motion" else 300)
        end_time = float(end[1])
        window = [row for row in rows if row and row[0] in ("frame", "character-frame", "stage", "rt", "shader")
                  and start_time <= float(row[1]) <= end_time]
        frames = [row for row in window if row[0] == "frame" and row[2] == phase and row[3] == run]
        if not frames:
            continue
        frame_times = [float(row[5]) for row in frames]
        secs = sum(frame_times) / 1000
        gpu_frames = [row for row in frames if float(row[6]) > 0 and int(row[7]) > 0]
        rays = [row for row in window if row[0] == "rt"]
        cpu = [row for row in window if row[0] == "character-frame" and row[2] == phase]
        stages = [row for row in window if row[0] == "stage"]
        shader_pending = [int(row[4]) for row in window if row[0] == "shader"]
        human = [row for row in rows if row and row[0] == "character-count" and
                 float(begin[1]) - 2 <= float(row[1]) <= end_time + 2]

        def stage(name, index):
            return median([float(row[index]) for row in stages if row[3] == name])

        yield {
            "run": directory.name,
            "pair": int(run),
            "phase": label,
            "path_mode": int(begin[6]),
            "duration_s": round(secs, 3),
            "submissions": len(frames),
            "fps": round(len(frames) / secs, 3),
            "fresh_fps": round(min(len(frames), len(rays)) / secs, 3) if rays else "",
            "frame_p50_ms": median(frame_times),
            "frame_p99_ms": quantile(frame_times, .99),
            "gpu_samples": len(gpu_frames),
            "gpu_frame_p50_ms": median([float(row[6]) for row in gpu_frames]),
            "draw_calls_p50": median([int(row[7]) for row in gpu_frames]),
            "submitted_triangles_p50": median([int(row[8]) for row in gpu_frames]),
            "render_scene_cpu_p50_ms": median([float(row[6]) for row in cpu]),
            "render_thread_cpu_p50_ms": median([float(row[7]) for row in cpu]),
            "scene_stage_cpu_p50_ms": stage("SCENE", 6),
            "compile_objects_cpu_p50_ms": stage("COMPILE_RENDER_OBJECTS", 6),
            "shadow_gpu_p50_ms": stage("SHADOWMAPS", 5),
            "shadow_draws_p50": stage("SHADOWMAPS", 7),
            "shadow_triangles_p50": stage("SHADOWMAPS", 8),
            "path_as_p50_ms": median([float(row[8]) for row in rays]),
            "path_trace_p50_ms": median([float(row[9]) for row in rays]),
            "path_resolve_p50_ms": median([float(row[10]) for row in rays]),
            "visible_humans_min": min((int(row[4]) for row in human), default=""),
            "human_entities_min": min((int(row[3]) for row in human), default=""),
            "shader_pending_max": max(shader_pending, default=""),
            "camera_movement_max_m": round(max(math.dist(
                [float(value) for value in frames[0][9:12]],
                [float(value) for value in row[9:12]]) for row in frames), 3),
        }


def cache_stats(directory):
    pattern = re.compile(
        r"\[(?:VulkanCompile|RenderCompile)\] frame (\d+) reuse (\d+) geometry (\d+)/(\d+) "
        r"constants (\d+)/(\d+) skin bindings (\d+)/(\d+) shadow-only PSOs (\d+)"
    )
    fields = ("frame", "reuse", "geometry_hits", "geometry_requests", "constant_hits", "constant_requests",
              "skinning_hits", "skinning_requests", "shadow_only_pipelines")
    path = directory / "capture.log"
    if path.exists():
        for match in pattern.finditer(path.read_text(encoding="utf-8", errors="replace")):
            yield {"run": directory.name, **dict(zip(fields, map(int, match.groups())))}


def compare_images(directory):
    """Same-camera captures and within-run variation from animation/temporal effects."""
    paths = {(phase, variant): directory / f"character-{phase}-{variant}.png"
             for phase in ("static", "return") for variant in ("before", "after")}
    if not all(path.is_file() for path in paths.values()):
        return

    from PIL import Image, ImageChops, ImageStat

    shots = {}
    for key, path in paths.items():
        with Image.open(path) as source:
            shots[key] = source.convert("RGB")
    size = shots["static", "before"].size
    if size != (1920, 1080) or any(shot.size != size for shot in shots.values()):
        raise ValueError(f"{directory}: expected native 1920x1080 captures")

    regions = {
        "full": (0, 0, 1920, 1080),
        "roof": (240, 260, 720, 440),
        "wall": (615, 490, 820, 650),
        "ground": (600, 720, 1450, 1040),
        "foreground_character": (425, 470, 590, 970),
    }
    comparisons = {
        "static_before_after": (("static", "before"), ("static", "after")),
        "return_before_after": (("return", "before"), ("return", "after")),
        "before_static_return": (("static", "before"), ("return", "before")),
        "after_static_return": (("static", "after"), ("return", "after")),
    }
    for name, (first, second) in comparisons.items():
        for region, box in regions.items():
            difference = ImageChops.difference(shots[first].crop(box), shots[second].crop(box))
            mean = statistics.mean(ImageStat.Stat(difference).mean)
            channels = difference.split()
            max_channel = ImageChops.lighter(ImageChops.lighter(channels[0], channels[1]), channels[2])
            histogram = max_channel.histogram()
            yield {"run": directory.name, "comparison": name, "region": region,
                   "rgb_mae_255": round(mean, 4),
                   "pixels_above_16_percent": round(100 * sum(histogram[17:]) / sum(histogram), 4)}


def write_csv(path, data):
    if data:
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(data[0]), lineterminator="\n")
            writer.writeheader()
            writer.writerows(data)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python character_render_performance.py <test result directory>")
    root = Path(sys.argv[1])
    output = Path(__file__).resolve().parent
    measurements_data = []
    reuse_data = []
    quality_data = []
    for directory in sorted(root.iterdir()):
        if directory.is_dir() and (directory / "done").is_file() and (directory / "trace.csv").is_file():
            measurements_data.extend(summarize(directory))
            reuse_data.extend(cache_stats(directory))
            quality_data.extend(compare_images(directory))
    write_csv(output / "character-render-performance.csv", measurements_data)
    write_csv(output / "character-render-cache.csv", reuse_data)
    write_csv(output / "character-render-quality.csv", quality_data)
