# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

"""Run repeatable runtime controls without overwriting evidence or pooling configurations."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from summarize_runtime import load_capture, summarize

CASES = {
    "cold-day": ["--static", "--cold-native", "--phase", "0.45"],
    "cold-night": ["--static", "--cold-native", "--phase", "0"],
    "walk": ["--speed", "6", "--warm-lighting"],
    "sprint": ["--speed", "10", "--warm-lighting"],
    "night-edits": ["--speed", "6", "--phase", "0", "--events", "--warm-lighting"],
    "shaft": ["--shaft", "--events", "--phase", "0"],
}

def readiness(directory):
    import csv
    with (directory / "frames.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    complete = next((int(r["frame"]) for r in rows if int(r["columns"]) == 81 and int(r["native_pending"]) == 0), None)
    return {"first_complete_native_frame": complete,
            "end_far_pending": int(rows[-1]["far_pending"]),
            "minimum_resident_radius": min(int(r["verified_resident_coverage"]) for r in rows),
            "max_static_cpu_payload_bytes": max(int(r["static_cpu_payload_bytes"]) for r in rows),
            "max_static_gpu_payload_bytes": max(int(r["static_gpu_payload_bytes"]) for r in rows),
            "unknown_contact_frames": sum(int(r["physics_unknown"]) for r in rows)}

def main():
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument("output", type=Path)
    a.add_argument("--executable", type=Path, default=Path("build/release/runtime_benchmark.exe"))
    a.add_argument("--cases", nargs="+", choices=CASES, default=list(CASES))
    a.add_argument("--runs", type=int, default=3)
    a.add_argument("--frames", type=int, default=600)
    a.add_argument("--radius", type=int, choices=(12,16,24,32), default=32)
    a.add_argument("--unpaced", action="store_true")
    args = a.parse_args()
    if args.output.exists() or args.runs < 3 or not 1 <= args.frames <= 3600:
        a.error("Choose a new output directory, at least three runs and 1..3600 frames")
    exe = args.executable.resolve()
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if subprocess.check_output(["git", "status", "--porcelain"]):
        a.error("Commit the source before capturing")
    args.output.mkdir(parents=True)
    results = []
    try:
        for case in args.cases:
            for run in range(args.runs):
                directory = args.output / (case + "-" + str(run+1))
                command = [str(exe), str(directory), "--world", "geology", "--seed", "1337", "--width", "1920", "--height", "1080", "--radius", str(args.radius), "--frames", str(args.frames), *CASES[case]]
                if not args.unpaced: command.append("--pace60")
                print(case, run+1, flush=True)
                proc = subprocess.run(command, capture_output=True)
                (args.output / (directory.name+".log")).write_bytes(proc.stdout+proc.stderr)
                if proc.returncode: raise RuntimeError("Capture failed: " + directory.name)
                capture = load_capture(directory, True)
                if capture["metadata"]["revision"] != revision:
                    raise RuntimeError("Reconfigure/rebuild: executable revision differs from HEAD")
                results.append({"case": case, "run": run+1, "capture": capture, "readiness": readiness(directory)})
    finally:
        (args.output/"series.json").write_text(json.dumps({"revision":revision, "executable_sha256": hashlib.sha256(exe.read_bytes()).hexdigest(), "captures":results, "scope":"Offscreen controls; repeated runs remain separate. Camera routes do not simulate input, flight or HUD. Payload bytes exclude allocator and driver overhead."}, indent=2)+"\n")
    return 0

if __name__ == "__main__":
    sys.exit(main())
