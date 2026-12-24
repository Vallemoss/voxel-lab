# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from compare_exploration import compare, IDENTITY


def sample():
    summary = dict.fromkeys(IDENTITY, "1")
    summary.update(status="completed", source_tree_at_configure="clean", format="exploration_v3",
                   source_revision_at_configure="a"*40, samples="32", transitions="8",
                   fps="60", p99_ms="18", max_ms="21")
    record = dict(summary=summary, median_transition_ms=12,
                  transitions=[dict(request_sample=i*3, commit_sample=i*3+2) for i in range(8)],
                  host_totals_ms=dict(mesh_build_s=20, upload_s=10))
    return dict(format="exploration_series_v1", runs=[copy.deepcopy(record) for _ in range(3)])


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
