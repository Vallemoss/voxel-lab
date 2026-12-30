# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
"""Summarize one or more flight_probe captures on standard output."""
import csv
import math
from pathlib import Path
import sys


def summarize(folder):
    with (folder / "flight.csv").open(encoding="utf-8") as stream:
        metadata = next(stream).strip()
        frames = list(csv.DictReader(stream))
    warm = [f for f in frames if int(f["pass"]) == -1]
    frames = [f for f in frames if int(f["pass"]) >= 0]
    if not warm or not frames:
        raise ValueError(f"{folder} has no warmup or no measured frames")
    passes = {}
    for frame in frames:
        pose = tuple(frame[k] for k in ("frame", "x", "y", "z", "yaw", "pitch", "fov"))
        passes.setdefault(int(frame["pass"]), []).append(pose)
    route = passes[0]
    if any(path != route for path in passes.values()):
        raise ValueError(f"Route mismatch in {folder}")
    with (folder / "pixels.csv").open(encoding="utf-8") as stream:
        samples = list(csv.DictReader(stream))
    expected = {(p, i) for p in passes for i in range(len(route))
                if i % 30 == 0 or i in (65, len(route)-2)}
    if {(int(s["pass"]), int(s["frame"])) for s in samples} != expected:
        raise ValueError(f"Incomplete capture set in {folder}")
    print(folder, metadata)
    print(f"  {len(warm)} warmup frames, {len(passes)} passes of {len(route)} poses")
    for name in ("light_ms", "host_ms", "source_ms", "compose_ms", "upload_ms"):
        if name not in frames[0]:
            continue
        data = sorted(float(f[name]) for f in frames)
        if any(not math.isfinite(v) or v < 0 for v in data):
            raise ValueError(name)
        print(f"  {name} p99 {data[math.ceil(.99*len(data))-1]:.3f} max {data[-1]:.3f}")
    if "ready_px" in frames[0]:
        directions = ("ready_px", "ready_nx", "ready_pz", "ready_nz")
        view = int(frames[0]["view_blocks"])
        for row in frames:
            if not all(0 < float(row[key]) <= view for key in directions):
                raise ValueError("Invalid directional range")
        waits = sorted(float(f["ready_batch_max_s"]) for f in frames if float(f["ready_batch_max_s"]) > 0)
        if waits:
            print(f"  batch wait p95 {waits[math.ceil(.95*len(waits))-1]:.3f} route seconds")
        for key in ("oldest_s", "cancelled", "stale"):
            print(f"  {key} max {max(float(f[key]) for f in frames):g}")
        costs = sorted(float(f["host_ms"]) for f in frames)
        print(f"  host p50 {costs[len(costs)//2]:.2f} p95 {costs[math.ceil(.95*len(costs))-1]:.2f} ms")
        print(f"  over 16.67 ms {sum(v>16.67 for v in costs)}/{len(costs)}")
    if "completion_ms" in frames[0]:
        waits = sorted(float(f["completion_ms"]) for f in frames if float(f["completion_ms"]) > 0)
        if waits:
            print(f"  {len(waits)} roof publications, p99 latency {waits[math.ceil(.99*len(waits))-1]:.3f} ms")
    empty = sorted({int(f["frame"]) for f in frames if int(f["coverage"]) == 0})
    dark = sorted({int(s["frame"]) for s in samples if int(s["dark_pixels"])})
    print(f"  Zero certified radius at {empty}, dark samples at {dark}")
    return route


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit("Usage: flight_summary.py CAPTURE_DIR [CAPTURE_DIR ...]")
    first = summarize(Path(sys.argv[1]))
    for arg in sys.argv[2:]:
        if summarize(Path(arg)) != first:
            raise SystemExit("Cannot compare different flight paths")
