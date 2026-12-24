"""Compare verified exploration series from matching runs. Standard library only."""
# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
import argparse
import json
import math
from pathlib import Path
from statistics import median

IDENTITY = ("build", "renderer", "hidden", "requested_swap_interval", "framebuffer",
            "route", "seed", "minimum_surface_y", "maximum_surface_y", "expected_edits",
            "simulation_step_s", "warmup_updates", "samples", "transitions", "timing_scope",
            "mesh_budget", "key_budget")


def positive(value):
    value = float(value)
    if not math.isfinite(value) or value <= 0:
        raise ValueError("Expected a positive finite measurement")
    return value


def describe(series):
    if "walks" in series:
        series = series["walks"]
    if series["format"] != "exploration_series_v1" or len(series["runs"]) < 3:
        raise ValueError("Use at least three verified exploration runs")
    records = []
    identities = set()
    for run in series["runs"]:
        s = run["summary"]
        if s["status"] != "completed" or s["source_tree_at_configure"] != "clean":
            raise ValueError("Require completed captures with clean sources")
        if s["format"] not in ("exploration_v3", "exploration_v4"):
            raise ValueError("Host loading scopes require v3 or v4")
        revision = s["source_revision_at_configure"]
        if len(revision) != 40 or any(c not in "0123456789abcdef" for c in revision):
            raise ValueError("Missing source revision")
        identities.add((revision, s["format"], tuple(s[key] for key in IDENTITY)))
        shifts = run["transitions"]
        if len(shifts) != int(s["transitions"]) or len(shifts) != 8:
            raise ValueError("Incomplete route")
        previous = -1
        updates = 0
        for shift in shifts:
            start, end = int(shift["request_sample"]), int(shift["commit_sample"])
            if not previous < start < end < int(s["samples"]):
                raise ValueError("Invalid transition order")
            updates += end - start + 1
            previous = end
        host = run["host_totals_ms"]
        records.append({
            "CPU mesh ms per route": positive(host["mesh_build_s"]),
            "Upload host ms per route": positive(host["upload_s"]),
            "Transition updates": updates,
            "Median transition ms": positive(run["median_transition_ms"]),
            "Frame P99 ms": positive(s["p99_ms"]),
            "Longest frame ms": positive(s["max_ms"]),
            "FPS": positive(s["fps"]),
        })
    if len(identities) != 1:
        raise ValueError("Mixed runs in a series")
    rev, version, identity = identities.pop()
    return rev, version, identity, records


def compare(first, second):
    a, v1, tags, left = describe(first)
    b, v2, other, right = describe(second)
    if tags != other:
        raise ValueError("Different settings: " + ", ".join(
            k for k, x, y in zip(IDENTITY, tags, other) if x != y))
    lines = [f"{a[:8]} ({len(left)} runs) vs {b[:8]} ({len(right)} runs)",
             f"{tags[5]}, {tags[0]}, {tags[4]}, interval {tags[3]}, hidden={tags[2]}",
             f"{tags[1]}. Median [min, max] across runs. Positive change means a larger value."]
    if v1 != v2:
        lines.append("Versions differ. Rebuild counts are excluded because air accounting changed.")
    lines += ["", "| Metric | Before | After | Change |", "|---|---:|---:|---:|"]
    for label in left[0]:
        x, y = ([row[label] for row in group] for group in (left, right))
        def span(values):
            return f"{median(values):.3f} [{min(values):.3f}, {max(values):.3f}]"
        delta = median(y)/median(x)-1
        lines.append(f"| {label} | {span(x)} | {span(y)} | {delta:+.1%} |")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    args = parser.parse_args()
    try:
        print(compare(*(json.loads(f.read_text(encoding="utf8")) for f in (args.before, args.after))))
    except (OSError, ValueError, KeyError, TypeError, OverflowError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
