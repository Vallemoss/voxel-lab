# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from compare_exploration import chart, compare, IDENTITY, peak_context, select_series
from xml.etree import ElementTree


def sample():
    summary = dict.fromkeys(IDENTITY, "1")
    summary.update(status="completed", source_tree_at_configure="clean", format="exploration_v3",
                   source_revision_at_configure="a"*40, samples="32", transitions="8",
                   fps="60", p99_ms="18", max_ms="21")
    record = dict(summary=summary, median_transition_ms=12,
                  transitions=[dict(request_sample=i*3, commit_sample=i*3+2) for i in range(8)],
                  host_totals_ms=dict(mesh_build_s=20, upload_s=10))
    return dict(format="exploration_series_v1", runs=[dict(copy.deepcopy(record), directory=str(i)) for i in range(3)])


class ComparisonTests(unittest.TestCase):
    def test_cross_format(self):
        after = sample()
        for run in after["runs"]:
            run["summary"].update(format="exploration_v4", source_revision_at_configure="b"*40)
            run["host_totals_ms"]["mesh_build_s"] = 10
        after["runs"][0]["host_totals_ms"]["mesh_build_s"] = 100
        report = compare(sample(), after)
        self.assertIn("-50.0%", report)
        self.assertIn("24.000", report)
        self.assertIn("air accounting", report)

    def test_reject_mismatched_conditions(self):
        for key in ("route", "renderer", "hidden", "framebuffer", "build", "requested_swap_interval"):
            after = sample()
            for run in after["runs"]:
                run["summary"][key] = "other"
            with self.assertRaisesRegex(ValueError, key):
                compare(sample(), after)

    def test_combined_archive_and_duplicates(self):
        data = sample()
        self.assertIs(select_series({"flat": data}, "flat"), data)
        with self.assertRaises(ValueError):
            select_series({"walks": data}, "flat")
        data["runs"][1] = data["runs"][0]
        with self.assertRaisesRegex(ValueError, "Repeated"):
            compare(sample(), data)

    def test_chart(self):
        data = sample()
        root = ElementTree.fromstring(chart(data, data))
        bars = root.findall("{http://www.w3.org/2000/svg}rect")
        self.assertEqual(len(bars), 16)
        self.assertTrue(all(float(rect.get("width")) == 384 for rect in bars[2:]))
        data["runs"][0]["summary"]["route"] = "other"
        with self.assertRaises(ValueError):
            chart(sample(), data)

    def test_peak_intervals(self):
        data = sample()
        for run in data["runs"]:
            run["worst_frame"] = dict(sample=9, interval_s=0.021, physics_s=0.001,
                                      loading_s=0.002, draw_s=0.003, swap_s=0.014)
        self.assertEqual(peak_context(data).count("14.0000 | 1.0000"), 3)
        for name, val in (("interval_s", 0.025), ("sample", 32), ("swap_s", 0.023), ("physics_s", -1)):
            invalid = copy.deepcopy(data)
            invalid["runs"][1]["worst_frame"][name] = val
            with self.assertRaises(ValueError):
                peak_context(invalid)

    def test_reject_invalid_runs(self):
        for field, value in (("fps","nan"), ("p99_ms","0"), ("source_tree_at_configure","dirty"),
                             ("source_revision_at_configure","b"*40), ("status","partial")):
            after = sample()
            after["runs"][0]["summary"][field] = value
            with self.assertRaises(ValueError):
                compare(sample(), after)
        after = sample()
        after["runs"][0]["transitions"][1]["request_sample"] = 0
        with self.assertRaises(ValueError):
            compare(sample(), after)
        after["runs"].pop()
        with self.assertRaises(ValueError):
            compare(sample(), after)


if __name__ == "__main__":
    unittest.main()
