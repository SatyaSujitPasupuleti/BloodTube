"""Exercise the setup progress protocol without external downloads."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

BOOT = Path(__file__).resolve().parents[1] / "desktop/bootstrap"


@unittest.skipUnless(os.name == "posix", "Unix download installer")
class SetupProgress(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory(prefix="Setup profile ")
        self.addCleanup(home.cleanup)
        self.root = Path(home.name)
        self.env = dict(os.environ, HOME=home.name, XDG_DATA_HOME=home.name,
                        PATH=home.name + os.pathsep + os.environ["PATH"], BT_SETUP_PROGRESS="1")
        # The first chunk stays on disk long enough for a progress sample.
        curl = self.root / "curl"
        curl.write_text("""#!/bin/sh
while [ "$1" != -o ]; do shift; done
printf 'part' > "$2"
sleep 0.45
if [ "$FAIL" = 1 ]; then exit 7; fi
printf 'done' >> "$2"
""")
        curl.chmod(0o700)

    def transfer(self):
        return subprocess.run(["/bin/sh", "-ec", '. "$1"; download https://example.invalid out 8 5',
                               "setup", BOOT / "download.sh"],
                              env=self.env, cwd=self.root, capture_output=True, text=True, timeout=6)

    def test_bytes_and_completion(self):
        result = self.transfer()
        self.assertEqual(result.returncode, 0, result.stderr)
        events = [line.split() for line in result.stdout.splitlines()]
        self.assertEqual(events[0], ["BT", "download", "0", "8"])
        self.assertIn(["BT", "download", "4", "8"], events)
        self.assertEqual(events[-2:], [["BT", "download", "8", "8"], ["BT", "verify"]])

    def test_interrupted_then_retry(self):
        self.env["FAIL"] = "1"
        failed = self.transfer()
        self.assertNotEqual(failed.returncode, 0)
        self.assertIn("BT network", failed.stdout)
        self.assertNotIn("BT verify", failed.stdout)
        del self.env["FAIL"]
        self.assertEqual(self.transfer().returncode, 0)
        self.assertEqual((self.root / "out").read_bytes(), b"partdone")

    def test_background_client_gets_no_progress_text(self):
        del self.env["BT_SETUP_PROGRESS"]
        result = self.transfer()
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout, "")

    def test_bad_archive_is_rejected_and_removed(self):
        result = subprocess.run(["/bin/sh", BOOT / "helper.sh"], env=self.env, cwd=self.root,
                                capture_output=True, text=True, timeout=6)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("BT damaged", result.stdout)
        self.assertFalse(list(self.root.rglob("install.*")))
        self.assertFalse(list(self.root.rglob("bdlp")))
