"""Compare paired renderer captures in display space. Requires NumPy and Pillow.

The input is a CSV in playback order. Each row has sequence, frame,
reference, before and after. Paths are relative to the CSV. Use a different
sequence for each camera cut, scene or exposure. Inputs must already match
in camera, exposure, sampling interval and geometry.
"""

import argparse
import csv
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image


def read_film(path):
    with Image.open(path) as image:
        if image.format != "PNG" or image.mode not in ("RGB", "RGBA"):
            raise ValueError(f"{path} must be an 8-bit RGB or RGBA PNG")
        return np.asarray(image.convert("RGBA"), dtype=np.float32)


def measure(sample, reference, previous):
    if sample.shape != reference.shape:
        raise ValueError("Resolution mismatch")
    delta = sample - reference
    rgb = delta[:, :, :3]
    luma = rgb[:, :, 0] * .2126 + rgb[:, :, 1] * .7152 + rgb[:, :, 2] * .0722
    if previous is not None and previous.shape != luma.shape:
        raise ValueError("Resolution changed within a sequence")
    square = np.mean(rgb * rgb, dtype=np.float64)
    # Differentiate the error, so actual camera motion or changes in
    # illumination in the reference are not counted as flicker.
    axes = [np.mean(np.abs(np.diff(luma, axis=i)), dtype=np.float64)
            for i in range(2) if luma.shape[i] > 1]
    metrics = {
        "rgb_mae": float(np.mean(np.abs(rgb), dtype=np.float64)),
        "psnr_db": None if square == 0 else 10 * math.log10(255**2 / square),
        "alpha_max": float(np.max(np.abs(delta[:, :, 3]))),
        "luma_bias": float(np.mean(luma, dtype=np.float64)),
        "gradient_mae": float(np.mean(axes)) if axes else None,
        "temporal_mae": float(np.mean(np.abs(luma - previous), dtype=np.float64))
                        if previous is not None else None,
    }
    return metrics, luma


def compare(manifest):
    frames = []
    last = {key: None for key in ("before", "after")}
    sequence = number = None
    finished = set()
    with manifest.open(encoding="utf-8-sig", newline="") as source:
        for row in csv.DictReader(source):
            if not row["sequence"]:
                raise ValueError("Missing sequence")
            if row["sequence"] != sequence:
                finished.add(sequence)
                sequence = row["sequence"]
                if sequence in finished:
                    raise ValueError("Sequence must be contiguous")
                last = dict.fromkeys(last)
                number = None
            if number is not None and int(row["frame"]) <= number:
                raise ValueError("Frames must increase within each sequence")
            number = int(row["frame"])
            item = {"sequence": sequence, "frame": number}
            reference = read_film(manifest.parent / row["reference"])
            for key in last:
                film = read_film(manifest.parent / row[key])
                item[key], last[key] = measure(film, reference, last[key])
            frames.append(item)
    if not frames:
        raise ValueError("No paired captures")
    return frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--max-mae-increase", type=float,
                        help="Fail if RGB MAE rises by more than this many 8-bit levels on any frame")
    parser.add_argument("--max-alpha-error", type=float,
                        help="Fail on a larger absolute alpha error in the new film")
    args = parser.parse_args()
    frames = compare(args.manifest)
    data = json.dumps(frames, allow_nan=False, indent=2)
    if args.output:
        args.output.write_bytes((data + "\n").encode("utf-8"))
    else:
        print(data)
    for item in frames:
        diff = item["after"]["rgb_mae"] - item["before"]["rgb_mae"]
        if ((args.max_mae_increase is not None and diff > args.max_mae_increase) or
                (args.max_alpha_error is not None and item["after"]["alpha_max"] > args.max_alpha_error)):
            raise SystemExit(f"Capture outside tolerance at {item['sequence']} frame {item['frame']}")


if __name__ == "__main__":
    main()
