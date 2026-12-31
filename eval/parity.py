"""Run all gates against one source revision, including uncommitted changes."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def fingerprint():
    # Include new source files even in a source archive without Git metadata.
    files = [ROOT / "Makefile", ROOT / "workspace.blood"]
    for folder in ("core", "videos", "desktop", "tests", "eval", "scripts"):
        for path in (ROOT / folder).rglob("*"):
            if "__pycache__" in path.parts or path.name in {".DS_Store", "Host.m"}:
                continue
            if path.is_relative_to(ROOT / "eval/results"):
                continue
            files.append(path)
    digest = hashlib.sha256()
    for path in sorted(files):
        name = os.fsencode(path.relative_to(ROOT))
        if path.is_file():
            digest.update(name + b"\0")
            digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def main():
    if not os.environ.get("BT_EVAL_SPACE"):
        sys.exit("Set BT_EVAL_SPACE to an inactive desktop ID")
    before = fingerprint()
    print("Parity source", before, flush=True)
    subprocess.run(["make", "test"], cwd=ROOT, check=True)
    subprocess.run(["./eval/verify.sh", "desktop"], cwd=ROOT, check=True,
                   env=dict(os.environ, BT_VERIFY_VISUAL="1"))
    if fingerprint() != before:
        sys.exit("Source changed during evaluation. Re-run make parity with a stable checkout.")
    subprocess.run([sys.executable, "scripts/code_share.py"], cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
