"""Build thin packages with separately installed playback dependencies."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
BOOT = HERE / "bootstrap"


def notices(dest):
    shutil.copytree(HERE / "notices", dest)
    shutil.copy2(HERE.parent / "LICENSE", dest / "LICENSE")


def bundle_mac(app):
    contents = app / "Contents"
    resources = contents / "Resources"
    notices(resources / "Notices")
    for name in ("mac.sh", "mac.sha256"):
        shutil.copyfile(BOOT / name, resources / name)
    main = contents / "MacOS/BloodTube"
    client = main.rename(main.with_name("BloodTubeClient"))
    links = subprocess.check_output(["otool", "-L", client], text=True).splitlines()[1:]
    refs = [line.strip().split(" (compatibility")[0] for line in links]
    mpv, = [r for r in refs if not r.startswith(("/usr/lib/", "/System/Library/"))]
    if not mpv.endswith("/libmpv.2.dylib"):
        raise RuntimeError(mpv)
    subprocess.run(["install_name_tool", "-change", mpv, "@rpath/libmpv.2.dylib", client], check=True)
    subprocess.run(["codesign", "--force", "--sign", "-", client], check=True)
    subprocess.run(["clang", "-fobjc-arc", "-framework", "Cocoa", BOOT / "Launcher.m",
                    "-o", main], check=True)


def portable(out):
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp) / "BloodTube"
        folder.mkdir()
        if sys.platform == "win32":
            notices(folder / "Notices")
            shutil.copy2(out / "BloodTube.exe", folder / "BloodTubeClient.exe")
            compiler = Path(os.environ["SystemRoot"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
            subprocess.run([compiler, "/target:winexe", "/codepage:65001", "/reference:System.Drawing.dll", "/out:" + str(folder / "BloodTube.exe"),
                            BOOT / "Launcher.cs"], check=True)
            with zipfile.ZipFile(out / "BloodTube-windows-x64.zip", "w", zipfile.ZIP_DEFLATED) as archive:
                for item in folder.rglob("*"):
                    if item.is_file():
                        archive.write(item, item.relative_to(folder.parent))
            return
        dest = folder / "usr/lib/bloodtube"
        dest.mkdir(parents=True)
        notices(folder / "usr/share/doc/bloodtube")
        shutil.copy2(out / "BloodTube", dest / "BloodTube")
        for file in ("helper.sh", "download.sh", "graphics.py", "setup.py", "thumbnail.py"):
            shutil.copyfile(BOOT / file, dest / file)
        launcher = folder / "usr/bin/bloodtube"
        launcher.parent.mkdir()
        shutil.copyfile(BOOT / "linux.sh", launcher)
        launcher.chmod(0o755)
        (folder / "DEBIAN").mkdir()
        shutil.copyfile(BOOT / "control", folder / "DEBIAN/control")
        subprocess.run(["dpkg-deb", "--root-owner-group", "--build", folder,
                        out / "BloodTube-linux-x64.deb"], check=True)
