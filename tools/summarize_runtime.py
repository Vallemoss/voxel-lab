# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

"""Validate and summarize natural runtime captures without treating missing GPU samples as zero."""
import argparse
import csv
import json
import math
from pathlib import Path
import statistics

FIELDS = ("frame_ms", "loading_ms", "volume_ms", "horizon_ms", "plants_ms", "water_ms", "draw_ms", "swap_ms", "gpu_ms")
OPTIONAL_FIELDS = ("physics_ms", "static_ms", "torch_ms")
CONFIG = ("renderer", "build", "width", "height", "radius", "plants", "frames", "moving", "route_speed", "paced", "render_target", "events", "lighting", "seed", "fov", "async_horizon", "scope", "lighting_mode", "warm_lighting", "coverage_contract", "world", "profile", "fog_policy", "route", "physics", "texture_quality", "native_start", "clock_phase", "presentation", "geometry_policy")

def summarize(values):
    values = sorted(values)
    if not values:
        return {"count": 0, "mean": None, "median": None, "p95": None, "p99": None, "max": None}
    percentile = lambda p: values[max(0, math.ceil(len(values) * p) - 1)]
    return {"count": len(values), "mean": statistics.mean(values), "median": statistics.median(values),
            "p95": percentile(.95), "p99": percentile(.99), "max": values[-1]}

def load_capture(directory, require_clean=False):
    directory = Path(directory)
    metadata = dict(line.split("=", 1) for line in (directory / "metadata.txt").read_text(encoding="utf-8").splitlines())
    metadata.setdefault("paced", "0")
    for key, value in (("events", "0"), ("lighting", "excluded"), ("seed", "1337"), ("fov", "45"), ("async_horizon", "legacy_unspecified"), ("scope", "legacy_partial_camera_survey"), ("lighting_mode", "synchronous"), ("warm_lighting", "0"), ("coverage_contract", "cpu_prepared_v1"), ("world", "natural"), ("profile", "11"), ("fog_policy", "legacy_unspecified")):
        metadata.setdefault(key, value)
    metadata.setdefault("render_target", "default_window")
    metadata.setdefault("geometry_policy", "legacy_heightfield_native")
    metadata.setdefault("presentation", "hidden_window_swap")
    metadata.setdefault("native_start", "prepared")
    metadata.setdefault("clock_phase", "0.45")
    metadata.setdefault("route", "legacy_unspecified")
    metadata.setdefault("physics", "legacy_unspecified")
    metadata.setdefault("texture_quality", "legacy_unspecified")
    for field in ("revision", "state", *CONFIG):
        if not metadata.get(field):
            raise ValueError("Missing metadata: " + field)
    if require_clean and metadata["state"] != "clean":
        raise ValueError("Capture source is not clean")
    with (directory / "frames.csv").open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != int(metadata["frames"]) or not rows:
        raise ValueError("Frame count differs from metadata")
    values = {field: [] for field in (*FIELDS, *OPTIONAL_FIELDS)}
    for index, row in enumerate(rows):
        if int(row["frame"]) != index:
            raise ValueError("Frames must be contiguous and ordered")
        for field in (*FIELDS, *OPTIONAL_FIELDS):
            if field in OPTIONAL_FIELDS and field not in row:
                continue
            text = row[field]
            if field == "gpu_ms" and text == "":
                continue
            value = float(text)
            if not math.isfinite(value) or value < 0:
                raise ValueError("Invalid timing: " + field)
            values[field].append(value)
        for field in ("draws", "triangles", "columns", "far_pending"):
            if int(row[field]) < 0:
                raise ValueError("Invalid counter: " + field)
    lighting = None
    if "lighting_ms" in rows[0]:
        timings = ("lighting_ms", "roof_ms", "field_ms", "upload_ms")
        for row in rows:
            for key in timings:
                if not math.isfinite(float(row[key])) or float(row[key]) < 0:
                    raise ValueError("Invalid lighting duration: " + key)
            if row["phase"] not in ("startup", "steady", "invalidation"):
                raise ValueError("Invalid capture phase")
            for key in ("light_updates", "roof_reads", "propagation_steps", "coverage"):
                if int(row[key]) < (-1 if key == "coverage" else 0):
                    raise ValueError("Invalid lighting counter: " + key)
        lighting = {phase: {key: summarize([float(r[key]) for r in rows if r["phase"] == phase]) for key in ("frame_ms", *timings)} for phase in ("startup", "steady", "invalidation")}
        lighting["updates"] = sum(int(r["light_updates"]) for r in rows)
        lighting["roof_reads"] = sum(int(r["roof_reads"]) for r in rows)
        if "light_pending" in rows[0]:
            pending = [int(r["light_pending"]) for r in rows]
            latencies = [float(r["light_completion_s"]) for r in rows]
            if any(v < 0 for v in pending) or any(not math.isfinite(v) or v < 0 for v in latencies):
                raise ValueError("Invalid lighting pending/latency")
            lighting["pending_frames"] = sum(v > 0 for v in pending)
            lighting["pending_at_end"] = pending[-1]
            lighting["completion_seconds"] = summarize([v for v in latencies if v > 0])
            if "roof_ready" in rows[0]:
                lighting["unknown_roof_frames"] = sum(r["roof_ready"] == "0" for r in rows)
                lighting["ready_roof_anchor_lag"] = summarize([float(r["roof_anchor_lag"]) for r in rows if r["roof_ready"] == "1"])
        if "snapshot_ms" in rows[0]:
            lighting["async_roof"] = {"snapshot_ms": summarize([float(r["snapshot_ms"]) for r in rows]),
                "worker_job_ms": summarize([float(r["roof_worker_ms"]) for r in rows if int(r["roof_jobs"]) > 0]),
                "jobs": sum(int(r["roof_jobs"]) for r in rows), "cancelled": sum(int(r["roof_cancelled"]) for r in rows),
                "stale": sum(int(r["roof_stale"]) for r in rows), "reads": sum(int(r["worker_roof_reads"]) for r in rows),
                "max_cache_columns": max(int(r["roof_cache_columns"]) for r in rows),
                "max_snapshot_payload_bytes": max(int(r["snapshot_payload_bytes"]) for r in rows),
                "max_snapshot_regions_per_frame": max(int(r["snapshot_regions"]) for r in rows),
                "max_pending_jobs": max(int(r["light_pending_jobs"]) for r in rows),
                "retained_roof_frames": sum(r["roof_retained"] == "1" for r in rows)}
        lighting["minimum_coverage"] = min(int(r["coverage"]) for r in rows)
    worker = None
    if "worker_build_ms" in rows[0]:
        durations = [float(r["worker_build_ms"]) for r in rows]
        if any(not math.isfinite(v) or v < 0 for v in durations):
            raise ValueError("Invalid worker duration")
        for row in rows:
            if not 0 <= int(row["stale_jobs"]) <= int(row["worker_jobs"]):
                raise ValueError("Invalid worker counters")
        worker = {"build_elapsed_ms": sum(durations), "jobs": sum(int(r["worker_jobs"]) for r in rows),
                  "stale_jobs": sum(int(r["stale_jobs"]) for r in rows)}
    if "horizon_cached_columns_total" in rows[0]:
        counters=("horizon_cancelled_total","horizon_reused_total","horizon_cached_columns_total","horizon_sampled_columns_total")
        previous={key:0 for key in counters}
        for row in rows:
            for key in counters:
                current=int(row[key])
                if current<previous[key]: raise ValueError("Non-monotonic horizon counter: "+key)
                previous[key]=current
            if not 0<=int(row["horizon_cached_columns_total"])<=int(row["horizon_sampled_columns_total"]) or not 0<=int(row["horizon_pending_jobs"])<=int(metadata.get("horizon_job_capacity","2")):
                raise ValueError("Invalid bounded horizon cache/job counters")
    if not 1<=int(metadata.get("horizon_job_capacity","2"))<=8:
        raise ValueError("Invalid horizon job capacity")
    without_presentation = []
    for row in rows:
        remainder = float(row["frame_ms"]) - float(row["swap_ms"])
        if remainder < -.001: raise ValueError("Presentation call exceeds frame span")
        without_presentation.append(max(0., remainder))
    readiness = None
    if "native_pending" in rows[0]:
        readiness = {"first_complete_native_frame": next((int(r["frame"]) for r in rows if int(r["columns"]) == 81 and int(r["native_pending"]) == 0), None),
                     "end_native_pending": int(rows[-1]["native_pending"]), "end_far_pending": int(rows[-1]["far_pending"])}
    return {"presentation_excluded_host_ms": summarize(without_presentation), "readiness": readiness, "lighting": lighting, "worker": worker, "path": str(directory), "metadata": metadata, "summary": {k: summarize(v) for k, v in values.items()},
            "geometry": {k: {"min": min(int(r[k]) for r in rows), "max": max(int(r[k]) for r in rows)}
                         for k in ("draws", "triangles", "columns", "far_pending")}}

def compare_configuration(captures):
    for capture in captures[1:]:
        for field in CONFIG:
            if capture["metadata"][field] != captures[0]["metadata"][field]:
                raise ValueError("Incompatible capture configuration: " + field)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", nargs="+", type=Path)
    parser.add_argument("--require-clean", action="store_true")
    parser.add_argument("--output", type=Path)
    options = parser.parse_args()
    try:
        captures = [load_capture(p, options.require_clean) for p in options.captures]
        compare_configuration(captures)
        if options.output and options.output.exists():
            parser.error("Output exists; choose a new filename")
        report = json.dumps({"scope": "Recorded runtime camera survey or controlled shaft fall; see each capture route and physics scope; separate from interactive FPS",
                             "captures": captures}, indent=2)
        if options.output:
            options.output.write_text(report + "\n", encoding="utf-8")
        else:
            print(report)
    except (ValueError, KeyError, OSError) as error:
        parser.error(str(error))

if __name__ == "__main__":
    main()
