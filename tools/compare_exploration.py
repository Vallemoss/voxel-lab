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


def select_series(data, route):
    if route in data:
        return data[route]
    if "walks" in data or (route == "flat" and any(
            not run["summary"]["route"].startswith("flat_") for run in data["runs"])):
        raise ValueError("Requested route is unavailable")
    return data


def describe(series):
    if "walks" in series:
        series = series["walks"]
    if series["format"] != "exploration_series_v1" or len(series["runs"]) < 3:
        raise ValueError("Use at least three verified exploration runs")
    records = []
    directories = set()
    identities = set()
    for run in series["runs"]:
        s = run["summary"]
        if run["directory"] in directories:
            raise ValueError("Repeated capture in a series")
        directories.add(run["directory"])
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


def chart(first, second):
    """Transparent, theme-aware SVG. Each metric has its own zero-based scale."""
    a, _, tags, left = describe(first)
    b, _, other, right = describe(second)
    if tags != other:
        raise ValueError("Different capture settings")
    items = list(left[0])
    height = 110 + len(items) * 62
    svg = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="820" height="{height}" viewBox="0 0 820 {height}" role="img">',
        '<title>Exploration medians by revision</title>',
        '<desc>Paired bars use independent scales per row. Only FPS favors larger values.</desc>',
        '<style>text{font:15px system-ui,sans-serif;fill:#334155}.title{font-size:21px;font-weight:650}'
        '.value{font:15px monospace}@media(prefers-color-scheme:dark){text{fill:#dbeafe}}</style>',
        '<text x="10" y="26" class="title">Exploration medians</text>',
        '<text x="10" y="51">Each pair starts at zero. Compare only within a row. Higher is better for FPS.</text>'
    ]
    colors = ("#d48529", "#12978f")
    for i, (rev, records) in enumerate(((a, left), (b, right))):
        x = 10 + 270*i
        svg.append(f'<rect x="{x}" y="70" width="13" height="13" fill="{colors[i]}"/>')
        svg.append(f'<text x="{x+21}" y="82">{rev[:8]} ({len(records)} runs)</text>')
    for index, name in enumerate(items):
        y = 102 + 62*index
        values = [median(r[name] for r in runs) for runs in (left, right)]
        svg.append(f'<text x="10" y="{y+24}">{name}</text>')
        for i, value in enumerate(values):
            length = 384 * (value / max(values))
            row = y + i*21
            svg.append(f'<rect x="230" y="{row}" width="{length:.2f}" height="14" rx="2" fill="{colors[i]}"/>')
            svg.append(f'<text x="626" y="{row+13}" class="value">{value:,.3f}</text>')
        delta = values[1]/values[0] - 1
        svg.append(f'<text x="810" text-anchor="end" y="{y+24}" class="value">{delta:+.1%}</text>')
    return "\n".join(svg + ["</svg>"])


def peak_context(series):
    """Attribute the worst frame within each run to measured host intervals."""
    describe(series)
    runs = series.get("walks", series)["runs"]
    output = ["| Run | Sample | Frame ms | Physics | Loading | Draw | Swap | Other |",
              "|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for i, run in enumerate(runs, 1):
        row = run["worst_frame"]
        duration = positive(row["interval_s"])
        if not math.isclose(duration*1000, float(run["summary"]["max_ms"]), abs_tol=1e-6):
            raise ValueError("Peak does not match the frame summary")
        spans = [float(row[key]) for key in ("physics_s", "loading_s", "draw_s", "swap_s")]
        if any(not math.isfinite(x) or x < 0 for x in spans) or sum(spans) > duration+1e-6:
            raise ValueError("Invalid host scopes")
        sample = int(row["sample"])
        if not 0 <= sample < int(run["summary"]["samples"]):
            raise ValueError("Invalid peak sample")
        values = [duration, *spans, max(0.0, duration-sum(spans))]
        output.append(f"| {i} | {sample} | " + " | ".join(f"{x*1000:.4f}" for x in values) + " |")
    return "\n".join(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--flat", action="store_true", help="Read the flat route in a combined archive")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--svg", type=Path, help="Write a paired chart to a new SVG file")
    modes.add_argument("--peaks", action="store_true", help="Include the worst host intervals per run")
    args = parser.parse_args()
    try:
        route = "flat" if args.flat else "walks"
        before, after = (select_series(json.loads(f.read_text(encoding="utf8")), route)
                         for f in (args.before, args.after))
        report = compare(before, after)
        if args.svg:
            graphic = chart(before, after)
            with args.svg.open("x", encoding="utf8") as stream:
                print(graphic, file=stream)
        if args.peaks:
            for label, series in (("Before", before), ("After", after)):
                report += f"\n\n### {label} peak intervals (ms)\n\n" + peak_context(series)
        print(report)
    except (OSError, ValueError, KeyError, TypeError, AttributeError, OverflowError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
