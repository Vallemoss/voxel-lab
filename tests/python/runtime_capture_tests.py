# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.

import importlib.util
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("runtime_summary", ROOT / "tools" / "summarize_runtime.py")
summary = importlib.util.module_from_spec(spec)
spec.loader.exec_module(summary)

class CaptureContracts(unittest.TestCase):
    def fixture(self, directory):
        metadata = {"renderer": "fixture GPU", "revision": "fixture", "state": "clean", "build": "Release", "width": "1920",
                    "height": "1080", "radius": "12", "plants": "2", "frames": "2", "moving": "1", "route_speed": "8"}
        (directory / "metadata.txt").write_text("\n".join(k + "=" + v for k, v in metadata.items()), encoding="utf-8")
        fields = ["frame", *summary.FIELDS, "draws", "triangles", "columns", "far_pending"]
        rows = ["0,1,0,0,0,0,0,0,1,,10,100,81,0", "1,9,1,1,1,1,1,1,3,0,10,100,81,0"]
        (directory / "frames.csv").write_text(",".join(fields) + "\n" + "\n".join(rows), encoding="utf-8")
    def test_missing_gpu_is_distinct_from_zero_and_tail_is_retained(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            capture = summary.load_capture(directory, True)
            self.assertEqual(capture["summary"]["gpu_ms"]["count"], 1)
            self.assertEqual(capture["summary"]["physics_ms"]["count"], 0)
            self.assertIsNone(capture["summary"]["static_ms"]["median"])
            self.assertEqual(capture["summary"]["gpu_ms"]["median"], 0)
            self.assertEqual(capture["summary"]["frame_ms"]["median"], 5)
            self.assertEqual(capture["summary"]["frame_ms"]["p99"], 9)
    def test_presentation_scope_and_host_residual(self):
        with tempfile.TemporaryDirectory() as temp:
            directory=Path(temp);self.fixture(directory)
            first=summary.load_capture(directory)
            self.assertEqual(first["presentation_excluded_host_ms"]["median"],3)
            second=summary.load_capture(directory);second["metadata"]["presentation"]="offscreen_flush"
            with self.assertRaises(ValueError): summary.compare_configuration([first,second])

    def test_horizon_cache_and_worker_counters_are_bounded_and_monotonic(self):
        import csv
        with tempfile.TemporaryDirectory() as temp:
            directory=Path(temp);self.fixture(directory);path=directory/"frames.csv"
            with path.open(newline="") as f: rows=list(csv.DictReader(f))
            for i,row in enumerate(rows):
                row.update(horizon_cancelled_total=str(i),horizon_reused_total=str(i),horizon_cached_columns_total=str(i*12),horizon_sampled_columns_total=str(i*36),horizon_pending_jobs="2")
            def save():
                with path.open("w",newline="") as f:
                    writer=csv.DictWriter(f,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
            save();summary.load_capture(directory)
            rows[1]["horizon_pending_jobs"]="3";save()
            with self.assertRaises(ValueError):summary.load_capture(directory)
            rows[1]["horizon_pending_jobs"]="1";rows[1]["horizon_cached_columns_total"]="37";save()
            with self.assertRaises(ValueError):summary.load_capture(directory)
            rows[1]["horizon_cached_columns_total"]="0";rows[0]["horizon_cancelled_total"]="5";save()
            with self.assertRaises(ValueError):summary.load_capture(directory)

    def test_native_completion_retains_unfinished_work(self):
        import csv
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            path = directory / "frames.csv"
            with path.open(newline="") as f: rows = list(csv.DictReader(f))
            for i, row in enumerate(rows): row["native_pending"] = str(1-i)
            with path.open("w", newline="") as f:
                w = csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
            result = summary.load_capture(directory)["readiness"]
            self.assertEqual(result["first_complete_native_frame"], 1)
            self.assertEqual(result["end_native_pending"], 0)
            self.assertEqual(result["end_far_pending"], 0)

    def test_missing_required_stage_is_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            path = directory / "frames.csv"
            path.write_text(path.read_text().replace("loading_ms", "removed_loading_ms"))
            with self.assertRaises(KeyError): summary.load_capture(directory)

    def test_lighting_phases_counters_and_configuration_are_preserved(self):
        import csv
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            path = directory / "frames.csv"
            with path.open(newline="") as stream: rows = list(csv.DictReader(stream))
            for index, row in enumerate(rows):
                row.update(lighting_ms="2", roof_ms="1", field_ms="0.8", upload_ms="0.1",
                           light_updates="1", roof_reads="4", propagation_steps="5", coverage="12",
                           phase="startup" if index == 0 else "invalidation", event="fixture")
            with path.open("w", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(rows[0])); writer.writeheader(); writer.writerows(rows)
            capture = summary.load_capture(directory)
            self.assertEqual(capture["lighting"]["updates"], 2)
            self.assertEqual(capture["lighting"]["roof_reads"], 8)
            self.assertEqual(capture["lighting"]["startup"]["lighting_ms"]["count"], 1)
            path.write_text(path.read_text().replace(",12,", ",-1,"))
            self.assertEqual(summary.load_capture(directory)["lighting"]["minimum_coverage"], -1)
            second = summary.load_capture(directory); second["metadata"]["coverage_contract"] = "gpu_presented_v2"
            with self.assertRaises(ValueError): summary.compare_configuration([capture, second])
            second = summary.load_capture(directory); second["metadata"]["fog_policy"] = "resident_compatible_v2"
            with self.assertRaises(ValueError): summary.compare_configuration([capture, second])
            second = summary.load_capture(directory); second["metadata"]["world"] = "geology"; second["metadata"]["profile"] = "14"
            with self.assertRaises(ValueError): summary.compare_configuration([capture, second])
            second = summary.load_capture(directory); second["metadata"]["lighting"] = "local_33_roof_209"
            with self.assertRaises(ValueError): summary.compare_configuration([capture, second])
            path.write_text(path.read_text().replace(",startup,", ",unknown,"))
            with self.assertRaises(ValueError): summary.load_capture(directory)

    def test_nan_dirty_and_mismatched_configuration_are_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            first = summary.load_capture(directory)
            second = summary.load_capture(directory)
            for key, value in (("native_start", "cold"), ("clock_phase", "0"), ("route", "surface_camera"), ("route", "vertical_camera_y160_to_minus240_negative_xz"), ("route", "controlled_2x2_shaft_gravity_fall_y160_to_minus240"), ("physics", "fixed_tick_gravity_collision_terrain_stream"), ("texture_quality", "low")):
                second = summary.load_capture(directory); second["metadata"][key] = value
                with self.assertRaises(ValueError): summary.compare_configuration([first, second])
            second = summary.load_capture(directory)
            second["metadata"]["radius"] = "32"
            with self.assertRaises(ValueError): summary.compare_configuration([first, second])
            path = directory / "metadata.txt"
            path.write_text(path.read_text().replace("state=clean", "state=dirty"))
            with self.assertRaises(ValueError): summary.load_capture(directory, True)
            path = directory / "frames.csv"
            path.write_text(path.read_text().replace("0,1,0,0", "0,nan,0,0"))
            with self.assertRaises(ValueError): summary.load_capture(directory)

if __name__ == "__main__":
    unittest.main()
