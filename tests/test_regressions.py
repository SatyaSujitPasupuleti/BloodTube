"""Exercise the real performance gate without a network or a display."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class PerformanceGate(unittest.TestCase):
    def setUp(self):
        budget = json.loads((ROOT / "eval/budget.json").read_text())
        self.rows = {
            case: dict(metrics, app="bloodtube", scenario=case, passed=True, client="desktop",
                       fps=60, start={"drops": 7}, end={"drops": 7})
            for case, metrics in budget.items()
        }

    def check(self, error=None, extra=()):
        with tempfile.TemporaryDirectory() as tmp:
            report = Path(tmp) / "results"
            report.write_text("".join(json.dumps(row) + "\n" for row in self.rows.values()))
            result = subprocess.run([sys.executable, str(ROOT / "eval/check.py"), str(report),
                                     "--client", "desktop", *extra], capture_output=True, text=True)
        if error is None:
            self.assertEqual(result.returncode, 0, result.stderr)
        else:
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)

    def test_exact_delivery_limits_pass(self):
        self.rows["pip"].update(fps=54, end={"drops": 40})
        self.check()

    def test_missing_resolution(self):
        del self.rows["2160"]
        self.check("2160 missing")

    def test_missing_interaction(self):
        self.check("pip1080 missing", ("--require", "pip1080"))

    def test_wrong_client(self):
        self.rows["720"]["client"] = "classic"
        self.check("720 did not run in desktop")

    def test_duplicate(self):
        self.rows["copy"] = self.rows["pip"]
        self.check("Duplicate pip")

    def test_failed_interaction(self):
        self.rows["live"] = dict(scenario="live", client="desktop", app="bloodtube", passed=False)
        self.check("live failed")

    def test_frame_regressions(self):
        self.rows["1440"]["fps"] = 53.9
        self.check("1440 frame delivery degraded")
        self.rows["1440"].update(fps=60, end={"drops": 41})
        self.check("1440 frame delivery degraded")

    def test_resource_regressions(self):
        for metric in ("cpu_pct", "rss_mib"):
            with self.subTest(metric=metric):
                before = self.rows["1080"][metric]
                self.rows["1080"][metric] = 10000
                self.check(f"1080 {metric} increased")
                self.rows["1080"][metric] = before

    def test_invalid_telemetry(self):
        for metric, value in (("fps", float("nan")), ("cpu_pct", -1), ("rss_mib", None)):
            with self.subTest(metric=metric):
                before = self.rows["pip"][metric]
                self.rows["pip"][metric] = value
                self.check(f"pip invalid {metric}")
                self.rows["pip"][metric] = before
