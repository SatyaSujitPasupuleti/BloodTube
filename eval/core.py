"""Check the portable Blood package in isolation with no video host or helper."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
local = root / ".blood" / "bin" / ("blood.exe" if os.name == "nt" else "blood")
compiler = str(local) if local.is_file() else "blood"

with tempfile.TemporaryDirectory() as tmp:
    package = Path(tmp) / "core"
    package.mkdir()
    for source in (root / "core").glob("*.blood"):
        shutil.copyfile(source, package / source.name)
    env = dict(os.environ, BLOOD_TOOLCHAIN="local", BLOOD_CALLS="off",
               BLOOD_DB=str(Path(tmp) / "db"), XDG_CACHE_HOME=str(Path(tmp) / "cache"))
    for command in ("check", "test"):
        subprocess.run([compiler, command], cwd=package, env=env, check=True)
