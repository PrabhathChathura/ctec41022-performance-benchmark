#!/usr/bin/env python3

import csv
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class AnalyzeTests(unittest.TestCase):
    def test_fixture_produces_expected_summaries_and_speedups(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            result = subprocess.run(
                [
                    sys.executable,
                    str(ROOT / "scripts/analyze.py"),
                    "--input",
                    str(ROOT / "tests/fixtures/sample-results.csv"),
                    "--output",
                    str(output),
                ],
                check=False,
                capture_output=True,
                text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)

            with (output / "summary.csv").open(newline="", encoding="utf-8") as handle:
                summaries = list(csv.DictReader(handle))
            self.assertEqual(len(summaries), 3)
            self.assertTrue(all(row["successful_runs"] == "2" for row in summaries))

            with (output / "comparisons.csv").open(newline="", encoding="utf-8") as handle:
                comparisons = list(csv.DictReader(handle))
            kinds = {row["comparison"] for row in comparisons}
            self.assertIn("compiler_speedup", kinds)
            self.assertIn("manual_optimization_speedup", kinds)


if __name__ == "__main__":
    unittest.main()
