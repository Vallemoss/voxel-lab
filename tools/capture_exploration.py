"""Repeat exploration captures and reconcile their raw reports using Python's standard library."""
import argparse
import csv
import json
import math
from pathlib import Path
import statistics
import subprocess
import time


def verify(directory):
    summary = dict(line.split("=", 1) for line in (directory / "summary.txt").read_text().splitlines())
    if summary["status"] != "completed":
        raise ValueError("Capture did not complete")
    with (directory / "frames.csv").open(newline="") as stream:
        frames = list(csv.DictReader(stream))
    with (directory / "transitions.csv").open(newline="") as stream:
        transitions = list(csv.DictReader(stream))
    count = len(frames)
    assert count == int(summary["samples"]) and count > 0
    assert len(transitions) == int(summary["transitions"]) == 8
    values = sorted(float(row["interval_s"]) for row in frames)
    assert all(math.isfinite(x) and x > 0 for x in values)
    slow = math.ceil(count / 100)
    metrics = {
        "fps": count / sum(values),
        "mean_ms": 1000 * statistics.mean(values),
        "max_ms": values[-1] * 1000,
        "low_1_percent_fps": slow / sum(values[-slow:]),
    }
    for percentile in (50, 95, 99):
        metrics[f"p{percentile}_ms"] = values[math.ceil(count * percentile / 100) - 1] * 1000
    for key, value in metrics.items():
        assert math.isclose(value, float(summary[key]), rel_tol=1e-10), key
    for index, row in enumerate(frames):
        assert int(row["sample"]) == index and int(row["cached_regions"]) <= 8
        for key in ("physics_s", "loading_s", "draw_s"):
            assert 0 <= float(row[key]) <= float(row["interval_s"]) + 1e-6
    assert max(float(row["x"]) for row in frames) >= 144 - 1e-6
    assert abs(float(frames[-1]["x"])) < 1e-6 and int(frames[-1]["center_x"]) == 0
    if summary["route"] == "hollows_diagonal_survey_v1":
        assert count == 5760
        assert summary["terrain_profile"] == "hollows" and summary["generator_version"] == "4"
        assert summary["movement"] == "fixed_aerial_survey_y34" and summary["expected_edits"] == "2"
        for i,row in enumerate(frames):
            expected = (i+1 if i<2880 else 5759-i)*0.05
            assert abs(float(row["x"])-expected) < 1e-9
            assert abs(float(row["z"])-expected) < 1e-9 and float(row["y"]) == 34
            assert row["center_x"] == row["center_z"]
            assert int(row["submitted_indices"]) % 3 == 0
        assert int(frames[-1]["center_z"]) == 0
    for shift in transitions:
        assert 0 <= int(shift["request_sample"]) < int(shift["commit_sample"]) < count
        assert float(shift["wall_seconds"]) > 0
    for column, key in (("working_set_bytes", "sampled_peak_working_set_bytes"),
                        ("private_commit_bytes", "sampled_peak_private_commit_bytes")):
        readings = [int(row[column]) for row in frames if row[column]]
        assert len(readings) == int(summary["memory_samples"])
        assert max(readings, default=0) == int(summary[key])
    budgeted = summary.get("format") == "exploration_v4"
    detailed = budgeted or summary.get("format") == "exploration_v3"
    components = ("terrain_step_s", "mesh_build_s", "upload_s", "publication_s")
    if detailed:
        for row in frames:
            if budgeted:
                visits = int(row["visited_keys"])
                air = int(row["air_chunks"])
                assert 0 <= air <= visits <= int(summary["key_budget"])
                assert air + int(row["rebuilt_chunks"]) <= visits
            total = sum(float(row[key]) for key in components)
            assert all(math.isfinite(float(row[key])) and float(row[key]) >= 0
                       for key in components + ("generation_s", "swap_s"))
            assert 0 <= float(row["generation_s"]) <= float(row["terrain_step_s"]) + 1e-6
            assert total <= float(row["loading_s"]) + 1e-6
            assert float(row["swap_s"]) <= float(row["interval_s"]) + 1e-6
            assert (float(row["physics_s"]) + float(row["loading_s"]) +
                    float(row["draw_s"]) + float(row["swap_s"])) <= float(row["interval_s"]) + 1e-6
            assert 0 <= int(row["uploaded_meshes"]) <= int(row["rebuilt_chunks"]) <= int(summary["mesh_budget"])
            assert (int(row["upload_bytes"]) > 0) == (int(row["uploaded_meshes"]) > 0)
        assert any(float(row["generation_s"]) > 0 for row in frames)
        assert any(int(row["uploaded_meshes"]) > 0 for row in frames)
    worst = max(frames, key=lambda row: float(row["interval_s"]))
    return {
        "directory": directory.name, "summary": summary, "transitions": transitions,
        "jump_frames": sum(int(row.get("jumped", 0)) for row in frames),
        "transition_updates": [int(t["commit_sample"]) - int(t["request_sample"]) + 1
                               for t in transitions],
        "mesh_totals": {name: sum(int(row[name]) for row in frames) for name in
                        ("air_chunks", "visited_keys", "rebuilt_chunks", "uploaded_meshes", "upload_bytes")}
                       if budgeted else {},
        "max_loading_ms": 1000 * max(float(row["loading_s"]) for row in frames),
        "worst_frame": worst,
        "host_totals_ms": {key: 1000 * sum(float(row[key]) for row in frames)
                           for key in components + ("generation_s", "swap_s")} if detailed else {},
        "component_peaks": {key: max(frames, key=lambda row: float(row[key]))
                            for key in components + ("generation_s", "swap_s")} if detailed else {},
        "median_transition_ms": 1000 * statistics.median(float(x["wall_seconds"]) for x in transitions),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--scenario", choices=("flat", "hills", "hollows"), default="flat")
    parser.add_argument("--hidden", action="store_true")
    parser.add_argument("--no-vsync", action="store_true")
    parser.add_argument("--executable", type=Path, default=Path("build/release/exploration_benchmark.exe"))
    args = parser.parse_args()
    if not 1 <= args.runs <= 10:
        parser.error("--runs must be between 1 and 10")
    root = Path(__file__).resolve().parents[1]
    executable = (root / args.executable).resolve()
    folder = root / "benchmark-results"
    records = []
    for index in range(args.runs):
        command = [str(executable), "--scenario", args.scenario]
        if args.hidden:
            command.append("--hidden")
        if args.no_vsync:
            command.append("--no-vsync")
        completed = subprocess.run(command, cwd=root, text=True, capture_output=True, timeout=300, check=True)
        last = completed.stdout.strip().splitlines()[-1].split(" | ")[0]
        report = (root / last.replace("\\", "/")).resolve()
        assert report.parent == folder.resolve()
        record = verify(report)
        records.append(record)
        print(f"Run {index + 1}/{args.runs}: {report.name} verified", flush=True)
    identity = ("format", "route", "build", "source_revision_at_configure", "source_tree_at_configure",
                "hidden", "requested_swap_interval", "framebuffer", "mesh_budget", "key_budget")
    assert all(all(record["summary"][key] == records[0]["summary"][key] for key in identity)
               for record in records)
    destination = folder / f"exploration-series-{time.time_ns()}.json"
    with destination.open("x", encoding="utf8") as stream:
        json.dump({"format": "exploration_series_v1", "runs": records}, stream, indent=2)
    print(destination)


if __name__ == "__main__":
    main()
