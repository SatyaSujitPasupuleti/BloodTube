"""Install the pinned graphics driver interface without changing system files."""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

root = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
dest = root / "bloodtube/wgpu-29.0.1.1/libwgpu_native.so"
digest = "be0d8270dd9d78e1039eeb413ee21be8a89776a752e56d6b0f57eefbbc2d749c"
if not dest.exists() or hashlib.sha256(dest.read_bytes()).hexdigest() != digest:
    dest.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        archive = Path(tmp) / "wgpu.zip"
        subprocess.run(["/bin/sh", "-c", '. "$1"; download "$2" "$3" 15962605 120', "setup",
                        Path(__file__).with_name("download.sh"),
                        "https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip",
                        archive], check=True)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != "95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a":
            print("BT damaged", flush=True)
            raise SystemExit(1)
        print("BT install", flush=True)
        with zipfile.ZipFile(archive) as z:
            data = z.read("lib/" + dest.name)
        if hashlib.sha256(data).hexdigest() != digest:
            print("BT damaged", flush=True)
            raise SystemExit(1)
        staged = Path(tmp) / dest.name
        staged.write_bytes(data)
        staged.replace(dest)
print(dest.parent)
