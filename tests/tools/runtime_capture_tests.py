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
            self.assertEqual(capture["summary"]["gpu_ms"]["median"], 0)
            self.assertEqual(capture["summary"]["frame_ms"]["median"], 5)
            self.assertEqual(capture["summary"]["frame_ms"]["p99"], 9)
    def test_nan_dirty_and_mismatched_configuration_are_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.fixture(directory)
            first = summary.load_capture(directory)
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
