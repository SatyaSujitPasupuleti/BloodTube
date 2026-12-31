"""Check the paths used by contributors and by the macOS package loader."""
from pathlib import Path
import re
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]


class RepositoryLayout(unittest.TestCase):
    @unittest.skipUnless((ROOT / ".git").exists(), "requires a Git checkout")
    def test_no_ignored_artifacts_tracked(self):
        tracked = subprocess.check_output(
            ["git", "ls-files", "--cached", "--ignored", "--exclude-per-directory=.gitignore"],
            cwd=ROOT, text=True,
        )
        self.assertFalse(tracked, f"Tracked files covered by repository ignore rules:\n{tracked}")

    def test_document_links(self):
        for doc in [ROOT / "README.md", *ROOT.glob("docs/*.md"), *ROOT.glob("*/README.md")]:
            for link in re.findall(r"\]\(([^)]+)\)", doc.read_text()):
                path = link.split("#")[0]
                if path and "://" not in path:
                    with self.subTest(doc=doc.name, link=link):
                        self.assertTrue((doc.parent / path).exists())

    def test_local_includes(self):
        for directory in ("videos", "tests/macos", "eval/macos"):
            for source in (ROOT / directory).rglob("*"):
                if source.suffix not in {".m", ".h"}:
                    continue
                for include in re.findall(r'^#(?:include|import) "([^"]+)"', source.read_text(), re.M):
                    if Path(include).is_absolute():
                        continue
                    if source.name == "Player.m" and include == "Application.m":
                        # The isolated runner renames the production entry point.
                        self.assertTrue((ROOT / "videos/Native.m").is_file())
                        continue
                    with self.subTest(source=source.name, include=include):
                        self.assertTrue((source.parent / include).is_file())
