# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
"""Summarise three paired runtime captures. Diagnostics go to stderr."""
import csv
import math
import sys
from statistics import median
from pathlib import Path


def rows(path):
    with path.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))


def quantile(series, percent):
    if not series or not all(math.isfinite(x) and x >= 0 for x in series):
        raise ValueError("Invalid timing series")
    return round(sorted(series)[math.ceil(len(series) * percent / 100) - 1], 4)


# Mutually exclusive main-thread spans. GPU and worker queries overlap them.
PHASES = ("loading", "physics", "volume", "horizon", "plants", "water",
          "lighting", "static", "torch", "draw", "swap")


def slow_frames(folder):
    for row in rows(folder / "frames.csv"):
        duration = float(row["frame_ms"])
        if not math.isfinite(duration) or duration < 0:
            raise ValueError(f"{folder}: invalid frame time")
        if duration <= 1000 / 30:
            continue
        phases = {name: float(row[name + "_ms"]) for name in PHASES}
        if any(not math.isfinite(t) or t < 0 for t in phases.values()):
            raise ValueError(f"{folder}: invalid phase timing")
        phases["other"] = max(0, duration - sum(phases.values()))
        largest = max(phases, key=phases.get)
        yield dict(capture=folder.name, frame=row["frame"], event=row["event"],
                   frame_ms=duration, largest_span=largest,
                   span_ms=round(phases[largest], 4), gpu_ms=row["gpu_ms"])


def report(folder, radius, trial, reference):
    lines = (folder / "metadata.txt").read_text(encoding="utf-8").splitlines()
    meta = dict(line.split("=", 1) for line in lines if "=" in line)
    required = dict(radius=str(radius), build="Release", state="clean", moving="1",
                    water_ticks="1", events="1", paced="1", warm_lighting="1",
                    route="surface_camera", frames="240")
    for k, value in required.items():
        if meta.get(k) != value:
            raise ValueError(f"{folder}: unexpected {k}")
    for k in ("revision", "executable", "renderer", "driver", "width", "height",
              "world", "seed", "plants", "texture_quality", "route_speed", "clock_phase",
              "lighting_mode", "presentation", "fov", "geometry_policy"):
        if reference.setdefault(k, meta[k]) != meta[k]:
            raise ValueError(f"{folder}: unmatched {k}")
    for key in ("horizon_workers", "async_horizon", "coverage_contract", "native_start"):
        if reference.setdefault(key, meta.get(key)) != meta.get(key):
            raise ValueError(f"{folder}: unmatched {key}")
    frame = rows(folder / "frames.csv")
    flow = rows(folder / "flow.csv")
    if len(frame) != 240 or len(flow) != 240 or any(int(v["frame"]) != i for i, v in enumerate(frame)):
        raise ValueError(f"{folder}: incomplete capture")
    if any(int(v[key]) < 0 for v in flow for key in ("pending", "deferred", "changed")):
        raise ValueError(f"{folder}: negative solver counter")
    ft = [float(v["frame_ms"]) for v in frame]
    water = [float(v["ms"]) for v in flow]
    if any(not 0 <= int(v["processed"]) <= 64 or int(v["saturated"]) for v in flow):
        raise ValueError(f"{folder}: solver budget failure")
    coverage = [int(v["verified_resident_coverage"]) for v in frame]
    if any(not 0 <= value <= radius for value in coverage):
        raise ValueError(f"{folder}: invalid resident radius")
    gpu = [float(v["gpu_ms"]) for v in frame if float(v["gpu_ms"]) >= 0]
    return dict(revision=meta["revision"][:12], radius=radius, trial=trial,
                median_ms=quantile(ft, 50), p95_ms=quantile(ft, 95), p99_ms=quantile(ft, 99),
                over_60hz=sum(t > 1000/60 for t in ft), over_33ms=sum(t > 1000/30 for t in ft),
                prep_s=round(float(meta["geometry_preparation_ms"])/1000, 3),
                horizon_mib=round(int(meta["horizon_gpu_payload_bytes"])/1048576, 2),
                flow_p95_ms=quantile(water, 95), flow_max_ms=quantile(water, 100),
                processed=sum(int(v["processed"]) for v in flow),
                changed=sum(int(v["changed"]) for v in flow),
                deferred=int(flow[-1]["deferred"]),
                backlog=int(flow[-1]["pending"]), far=int(meta["end_far_pending"]),
                native=int(meta["end_native_pending"]),
                min_resident=min(coverage), full_radius_frames=coverage.count(radius),
                gpu_samples=len(gpu), gpu_p95_ms=quantile(gpu, 95) if gpu else "",
                workers=meta.get("horizon_workers", ""),
                native_prep_ms=meta.get("native_preparation_ms", ""),
                horizon_prep_ms=meta.get("horizon_preparation_ms", ""),
                shared_index_bytes=meta.get("shared_index_bytes", ""))


def main(prefix):
    if "--spikes" in sys.argv[2:]:
        fields = ("capture", "frame", "event", "frame_ms", "largest_span", "span_ms", "gpu_ms")
        writer = csv.DictWriter(sys.stdout, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        folders = [Path(prefix)] if Path(prefix).is_dir() else [
            Path(f"{prefix}-r{r}-{i}") for r in (12, 32) for i in (1, 2, 3)]
        for folder in folders:
            writer.writerows(slow_frames(folder))
        return
    reference = {}
    results = [report(Path(f"{prefix}-r{r}-{i}"), r, i, reference)
               for r in (12, 32) for i in (1, 2, 3)]
    if "--summary" in sys.argv[2:]:
        for r in (12, 32):
            group = [row for row in results if row["radius"] == r]
            misses = sum(row["over_60hz"] for row in group)
            print(f"{r} chunks: {misses}/720 frames over 16.67 ms")
            for metric in ("prep_s", "p95_ms", "flow_p95_ms", "flow_max_ms"):
                print(f"  median {metric}: {median(row[metric] for row in group)}")
            if not any(row["changed"] for row in group):
                print("  No water edits. Use water_lab to measure active flow.")
        return
    writer = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)


if __name__ == "__main__":
    main(sys.argv[1])
