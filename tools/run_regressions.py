# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

"""Run durable CPU/GPU checks and preserve build provenance in a new local capture."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default="build/release")
    parser.add_argument("--output", required=True)
    parser.add_argument("--gpu", action="store_true")
    parser.add_argument("--require-clean", action="store_true")
    options = parser.parse_args()
    build = (ROOT / options.build_dir).resolve()
    output = (ROOT / options.output).resolve()
    if output.exists():
        parser.error("Output already exists; choose a new capture directory")
    info_path = build / "generated" / "BuildInfo.hpp"
    info = info_path.read_text(encoding="utf-8") if info_path.exists() else ""
    metadata = dict(re.findall(r'Voxel(\w+)="([^"]*)"', info))
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    dirty = bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True).strip())
    if options.require_clean and (dirty or metadata.get("SourceRevisionAtConfigure") != revision or metadata.get("SourceTreeAtConfigure") != "clean"):
        parser.error("Source/build provenance differs or is dirty; reconfigure and rebuild after the commit")
    if not build.is_dir():
        parser.error("Build directory does not exist")
    output.mkdir(parents=True)
    report = {"revision": revision, "source_state": "dirty" if dirty else "clean",
              "build_directory": str(build), "build_metadata": metadata, "checks": []}
    commands = [("cpu", ["ctest", "--test-dir", str(build), "--output-on-failure", "--no-tests=error"])]
    if options.gpu:
        executable = str(build / "terrain_gpu_tests.exe")
        commands += [("hud", [str(build / "hud_gpu_tests.exe")]),
                     ("torch_and_lighting", [str(build / "torch_gpu_tests.exe"),str(output / "torches")]),
                     ("graphics", [executable]),
                     ("streaming_coverage", [str(build / "streaming_probe.exe"), str(output / "streaming"), "--live"]),
                     ("surface_features_and_liquids", [str(build / "surface_features_benchmark.exe"), str(output / "surface-features"), "--smoke"]),
                     ("sealed_ceiling_and_real_shaft", [executable, "--cave-probe", str(output / "ceiling.rgba")]),
                     ("rapid_edit_loading", [executable, "--fast-dig-probe", str(output / "rapid-edit.txt")]),
                     ("horizon_and_borders", [executable, "--horizon-probe", str(output / "horizon.rgba")]),
                     ("vertical_material_continuity", [executable, "--depth-probe", str(output / "vertical-material")])]
    success = True
    for name, command in commands:
        start = time.perf_counter()
        result = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (output / (name + ".log")).write_text(result.stdout, encoding="utf-8")
        report["checks"].append({"name": name, "return_code": result.returncode,
                                 "elapsed_seconds": time.perf_counter() - start, "command": command})
        print(name, "PASS" if result.returncode == 0 else "FAIL", flush=True)
        success &= result.returncode == 0
    report["passed"] = success
    (output / "validation.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return 0 if success else 1

if __name__ == "__main__":
    raise SystemExit(main())
