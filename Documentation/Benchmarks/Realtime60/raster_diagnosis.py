"""Summarize the isolated raster diagnosis logs without including warm-up frames."""

import collections
import csv
import math
import statistics
import sys
from datetime import datetime
from pathlib import Path


def quantile(values, fraction):
    if not values:
        return None
    ordered = sorted(values)
    return ordered[max(0, math.ceil(len(ordered) * fraction) - 1)]


def median(values):
    return statistics.median(values) if values else None


def rounded(value):
    return "" if value is None else round(value, 3)


def read_gpu_samples(path):
    samples = []
    origin = None
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            try:
                timestamp = datetime.strptime(row["timestamp"], "%Y/%m/%d %H:%M:%S.%f")
                if origin is None:
                    origin = timestamp
                samples.append(((timestamp - origin).total_seconds(),
                                float(row["tick"]), float(row["mem"]),
                                float(row["util"]), float(row["power"])))
            except (ValueError, TypeError):
                continue
    return samples


def read_threads(path):
    threads = collections.defaultdict(list)
    with path.open(newline="") as stream:
        for row in csv.DictReader(stream):
            threads[row["tid"]].append((float(row["elapsed_s"]), row["name"],
                                         int(row["utime_ticks"]) + int(row["stime_ticks"])))
    return threads


def summarize_case(case, records, stages, timings, gpu_samples, threads, visibility, poses, shader_samples):
    # The engine's QPC clock starts slightly after the launcher. Trim the edges
    # of these approximate wall-clock intervals when joining asynchronous samples.
    start = timings["measure"] / 1000 + 2
    end = timings["end"] / 1000 - 1
    gpu = [sample[1:] for sample in gpu_samples if start < sample[0] < end]
    usage = collections.Counter()
    for thread in threads.values():
        selected = [entry for entry in thread if start < entry[0] < end]
        if len(selected) > 1:
            first, last = selected[0], selected[-1]
            usage[last[1]] += (last[2] - first[2]) / (last[0] - first[0])

    columns = list(zip(*records))
    wall = columns[2]
    valid_gpu = [record for record in records if record[3] > 0 and record[4] > 0]
    camera = poses.get(case, [])
    pending = [count for timestamp, count in shader_samples
               if timings["measure"] <= timestamp <= timings["end"]]
    stage_gpu = lambda name: median([sample[0] for sample in stages.get(name, [])])
    stage_cpu = lambda name: median([sample[1] for sample in stages.get(name, [])])
    return {
        "case": case,
        "frames": len(records),
        "width": int(median(columns[0])),
        "height": int(median(columns[1])),
        "fps": rounded(1000 / statistics.mean(wall)),
        "frame_p50_ms": rounded(median(wall)),
        "frame_p99_ms": rounded(quantile(wall, .99)),
        "gpu_valid_frames": len(valid_gpu),
        "gpu_frame_p50_ms": rounded(median([sample[3] for sample in valid_gpu])),
        "draw_calls_p50": rounded(median([sample[4] for sample in valid_gpu])),
        "submitted_triangles_p50": rounded(median([sample[5] for sample in valid_gpu])),
        "render_wait_main_p50_ms": rounded(median(columns[6])),
        "main_wait_render_p50_ms": rounded(median(columns[7])),
        "render_thread_p50_ms": rounded(median(columns[10])),
        "render_scene_p50_ms": rounded(median(columns[11])),
        "scene_gpu_p50_ms": rounded(stage_gpu("SCENE")),
        "scene_cpu_p50_ms": rounded(stage_cpu("SCENE")),
        "shadow_gpu_p50_ms": rounded(stage_gpu("SHADOWMAPS")),
        "gbuffer_gpu_p50_ms": rounded(stage_gpu("GBUFFER")),
        "gpu_samples": len(gpu),
        "graphics_mhz_p50": rounded(median([sample[0] for sample in gpu])),
        "memory_mhz_p50": rounded(median([sample[1] for sample in gpu])),
        "gpu_util_pct_p50": rounded(median([sample[2] for sample in gpu])),
        "gpu_power_w_p50": rounded(median([sample[3] for sample in gpu])),
        "main_cpu_pct_one_core": rounded(usage.get("Main")),
        "render_cpu_pct_one_core": rounded(usage.get("RenderThread")),
        "job_worker_cpu_pct_one_core": rounded(usage.get("JobSystem_Worke")),
        "human_entities": visibility.get(case, ("", ""))[0],
        "hidden_human_entities": visibility.get(case, ("", ""))[1],
        "shader_pending_max": max(pending, default=""),
        "camera_xyz": " ".join(f"{median(list(values)):.5f}" for values in zip(*[pose[:3] for pose in camera])),
        "camera_forward": " ".join(f"{median(list(values)):.6f}" for values in zip(*[pose[3:6] for pose in camera])),
        "camera_fov_rad": rounded(median([pose[6] for pose in camera])),
        "camera_movement_max_m": rounded(max((math.dist(camera[0][:3], pose[:3]) for pose in camera), default=None)),
        "simulation_time_range_s": rounded(max(pose[7] for pose in camera) - min(pose[7] for pose in camera) if camera else None),
    }


def summarize_run(directory):
    records = collections.defaultdict(list)
    stages = collections.defaultdict(lambda: collections.defaultdict(list))
    timings = collections.defaultdict(dict)
    visibility = {}
    poses = collections.defaultdict(list)
    last_frame = None
    shader_samples = []
    with (directory / "trace.csv").open(newline="") as stream:
        for row in csv.reader(stream):
            if not row:
                continue
            if row[0] == "frame":
                last_frame = row
            elif row[0] == "raster-frame":
                records[row[2]].append([float(value) for value in row[3:]])
                if last_frame and last_frame[1] == row[1]:
                    poses[row[2]].append([float(value) for value in last_frame[9:16]] + [float(last_frame[17])])
            elif row[0] == "raster-stage":
                stages[row[2]][row[3]].append([float(value) for value in row[5:9]])
            elif row[0] == "raster-case" and row[3] in ("measure", "end"):
                timings[row[2]][row[3]] = float(row[1])
            elif row[0] == "raster-actors":
                visibility[row[2]] = int(row[3]), int(row[4])
            elif row[0] == "shader":
                shader_samples.append((float(row[1]), int(row[4])))
    gpu_samples = read_gpu_samples(directory / "gpu.csv")
    threads = read_threads(directory / "cpu_threads.csv")
    for case, rows in records.items():
        if "measure" not in timings[case] or "end" not in timings[case]:
            continue
        result = summarize_case(case, rows, stages[case], timings[case], gpu_samples, threads, visibility, poses, shader_samples)
        yield {"run": directory.name, **result}


def native_comparisons(path):
    run = None
    backend = None
    round_number = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if "'name': 'rasterprobe.zip'" in line:
            run = "003-native-vs-wine"
        elif "'name': 'rasterprobe-paced.zip'" in line:
            run = "007-paced-native-wine"
        elif "Native Vulkan round " in line or "Wine Vulkan round " in line:
            backend = "native" if "Native Vulkan round " in line else "wine"
            round_number = int(line.split()[-1])
        elif "| RESULT," in line and run:
            row = next(csv.reader([line.split("| ", 1)[1]]))
            fields = ("case", "samples", "draws", "instances", "record_p50_ms", "record_p95_ms",
                      "wall_p50_ms", "wall_p95_ms", "gpu_p50_ms", "gpu_p95_ms")
            yield {"run": run, "backend": backend, "round": round_number, **dict(zip(fields, row[1:]))}


def write_rows(path, rows):
    if not rows:
        return
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python raster_diagnosis.py <raster-origin-diagnosis directory>")
    root = Path(sys.argv[1])
    output = Path(__file__).resolve().parent
    cases = []
    for directory in sorted(root.iterdir()):
        if directory.is_dir() and (directory / "trace.csv").exists():
            cases.extend(summarize_run(directory))
    write_rows(output / "raster-diagnosis.csv", cases)
    write_rows(output / "vulkan-native-wine.csv", list(native_comparisons(root / "session.txt")))
