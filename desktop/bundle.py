"""Collect platform runtimes in a clean staging directory before archiving."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile
import zipfile


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def mac_links(image):
    lines = output("otool", "-L", image).splitlines()[1:]
    return [line.strip().split(" (compatibility version")[0] for line in lines]


def bundle_mac(app):
    contents = app / "Contents"
    frameworks = contents / "Frameworks"
    frameworks.mkdir()
    notices = contents / "Resources/Notices"
    notices.mkdir()
    main = contents / "MacOS/BloodTube"
    pending = [(main, main)]
    sources = {}
    while pending:
        source, image = pending.pop()
        args = []
        links = mac_links(source)
        if image.parent == frameworks:
            args += ["-id", "@loader_path/" + image.name]
            links = links[1:]  # dylib install ID
        for ref in links:
            if ref.startswith(("/System/Library/", "/usr/lib/")):
                continue
            dep = Path(ref.replace("@loader_path", str(source.parent)))
            if ref.startswith("@rpath/"):
                deps = [source.parent / dep.name, Path("/opt/homebrew/lib") / dep.name]
                dep = next((p for p in deps if p.is_file()), dep)
            if not dep.is_absolute() or not dep.is_file():
                raise RuntimeError(f"Unresolved dependency {ref} in {source}")
            name = dep.name
            original = dep.resolve()
            if name in sources and sources[name] != original:
                raise RuntimeError(f"Ambiguous library {name}")
            if name not in sources:
                sources[name] = original
                target = frameworks / name
                shutil.copyfile(original, target)
                target.chmod(0o755)
                pending.append((original, target))
                if "Cellar" in original.parts:
                    prefix = Path(*original.parts[:original.parts.index("Cellar")+3])
                    for pattern in ("LICENSE*", "COPYING*", "COPYRIGHT*", "LICENCE*"):
                        for file in prefix.glob(pattern):
                            if file.is_file():
                                shutil.copyfile(file, notices / (prefix.parent.name + "-" + file.name))
            rel = os.path.relpath(frameworks / name, image.parent)
            args += ["-change", ref, "@loader_path/" + rel]
        if args:
            subprocess.run(["install_name_tool", *args, image], check=True)
        if image != main and args:
            subprocess.run(["codesign", "--force", "--sign", "-", image], check=True)
    if "libmpv.2.dylib" not in sources:
        raise RuntimeError("Missing embedded libmpv")
    (notices / "runtime.txt").write_text("\n".join(sorted(sources)) + "\n")


def linux_libraries(binary):
    result = subprocess.run(["ldd", binary], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode and "not a dynamic executable" not in result.stdout:
        raise RuntimeError(result.stdout)
    for line in result.stdout.splitlines():
        if "not found" in line:
            raise RuntimeError(line)
        if " => /" in line:
            name, path = line.strip().split(" => ", 1)
            if name.split(".so")[0] in {"libc", "libm", "libpthread", "libdl", "librt",
                                         "libresolv", "libutil", "libmvec", "libanl"}:
                continue
            yield name, Path(path.split(" (0x")[0])


def portable(out):
    windows = sys.platform == "win32"
    suffix = ".exe" if windows else ""
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp) / "BloodTube"
        folder.mkdir()
        binary = folder / ("BloodTube" + suffix if windows else "bin/BloodTube")
        binary.parent.mkdir(exist_ok=True)
        shutil.copy2(out / ("BloodTube" + suffix), binary)
        if windows:
            binary.rename(folder / "BloodTubeClient.exe")
            compiler = Path(os.environ["SystemRoot"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
            subprocess.run([compiler, "/target:winexe", "/out:" + str(binary),
                            Path(__file__).parent / "bootstrap/Launcher.cs"], check=True)
            dll = Path(os.environ["BT_MPV_DLL"])
            shutil.copy2(dll, folder / dll.name)
            for notice in dll.parent.glob("LICENSE*"):
                if notice.is_file():
                    shutil.copy2(notice, folder)
            with zipfile.ZipFile(out / "BloodTube-windows-x64.zip", "w", zipfile.ZIP_DEFLATED) as archive:
                for item in folder.iterdir():
                    archive.write(item, "BloodTube/" + item.name)
            return
        libs = folder / "lib"
        libs.mkdir()
        notices = folder / "Notices"
        notices.mkdir()
        # bdlp invokes curl. Minimal Linux desktops may have libcurl only.
        curl = binary.with_name("curl")
        shutil.copy2("/usr/bin/curl", curl)
        names = ["*/curl"]
        for exe in (binary, curl):
            for name, source in linux_libraries(exe):
                dest = libs / name
                if dest.exists():
                    continue
                shutil.copy2(source, dest)
                names.append("*/" + name)
        result = subprocess.run(["dpkg-query", "-S", *names], capture_output=True, text=True)
        for line in result.stdout.splitlines():
            package = line.split(":")[0]
            doc = Path("/usr/share/doc") / package / "copyright"
            if doc.is_file():
                shutil.copyfile(doc, notices / package)
        for pattern in ("libmpv.so*", "libwgpu_native.so*"):
            if not any(libs.glob(pattern)):
                raise RuntimeError(f"Missing {pattern}")
        shutil.copy2(Path(__file__).parent / "bootstrap/helper.sh", binary.with_name("helper.sh"))
        launcher = folder / "BloodTube"
        launcher.write_text('''#!/bin/sh
set -eu
root=$(dirname "$(readlink -f "$0")")
export PATH="$root/bin:$PATH"
export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
helper=$(/bin/sh "$root/bin/helper.sh") || {
    echo "Unable to install the BloodTube video helper. Check your connection and restart." >&2
    exit 1
}
export PATH="$(dirname "$helper"):$PATH"
exec "$root/bin/BloodTube" "$@"
''')
        launcher.chmod(0o755)
        with tarfile.open(out / "BloodTube-linux-x64.tar.gz", "w:gz") as archive:
            archive.add(folder, arcname="BloodTube")
