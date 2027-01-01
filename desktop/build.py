"""Build the native Blood desktop target separately from the AppKit workspace."""
import argparse
from bundle import bundle_mac, portable
import os
import plistlib
import sys
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--package", action="store_true", help="bundle the portable runtime for distribution")
parser.add_argument("--live", action="store_true", help="also decode a public benchmark with null outputs")
parser.add_argument("--cross-check", action="store_true", help="also emit Windows and Linux compiler IR")
parser.add_argument("--portable", action="store_true", help="use the standalone Blood UI window on macOS")
parser.add_argument("--eval-player", action="store_true", help="build the isolated AppKit evaluation host")
parser.add_argument("--output", type=Path, default=root / "out/desktop")
parser.add_argument("--visual-client", action="store_true", help="build a separate deterministic portable UI eval executable")
args = parser.parse_args()
if args.visual_client and (args.package or args.eval_player):
    parser.error("visual fixtures cannot be packaged")
mac = sys.platform == "darwin" and not args.portable and not args.visual_client
if args.eval_player and not mac:
    parser.error("The AVKit evaluation host requires macOS")
env = os.environ.copy()
env.update(BLOOD_TOOLCHAIN="local", BLOOD_CALLS="off")
env["PATH"] = os.pathsep.join([str(root / ".blood/bin"), str(root / ".tools"), env["PATH"]])
xcode = Path("/Applications/Xcode.app/Contents/Developer")
if xcode.exists():
    env.setdefault("DEVELOPER_DIR", str(xcode))
env.setdefault("XDG_CACHE_HOME", str(Path(tempfile.gettempdir()) / "bloodtube-ui-cache"))
compiler = shutil.which("blood", path=env["PATH"])
if not compiler:
    parser.error("Install Blood 0.0.25 or add it to PATH")
if args.live and not shutil.which("bdlp", path=env["PATH"]):
    parser.error("The live test needs bdlp")
out = args.output.resolve()
out.mkdir(exist_ok=True, parents=True)
binary = "BloodTube.exe" if os.name == "nt" else "BloodTube"
with tempfile.TemporaryDirectory() as tmp:
    workspace = Path(tmp) / "source"
    env["BLOOD_DB"] = str(Path(tmp) / "db")
    for package in ("core", "desktop"):
        dest = workspace / package
        dest.mkdir(parents=True)
        for source in (root / package).glob("*.blood"):
            shutil.copyfile(source, dest / source.name)
    # Stage portable controls for their headless tests on every platform.
    # Select exactly one platform entry point in configure().
    for source in (root / "desktop/portable").glob("*.blood"):
        if source.name != "main.blood":
            shutil.copyfile(source, dest / source.name)

    shutil.copyfile(root / "desktop/portable/frame.c", dest / "frame.c")

    def configure(native):
        members = '"desktop","core"'
        manifest = (root / "desktop/package.blood").read_text()
        if native:
            members += ',"videos"'
            manifest = manifest.replace("deps: [", 'deps: [\n        Dep { name: "videos", allow_ffi: true }')
        (dest / "package.blood").write_text(manifest)
        (workspace / "workspace.blood").write_text('Workspace { members: [' + members + '] }\n')
        shutil.copyfile(root / "desktop" / ("mac" if native else "portable") / "main.blood", dest / "entry.blood")

    if mac:
        host = workspace / "videos"
        host.mkdir()
        for header in (root / "videos").rglob("*.h"):
            target_header = host / header.relative_to(root / "videos")
            target_header.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(header, target_header)
        for pattern in ("*.blood", "Native.m"):
            for source in (root / "videos").glob(pattern):
                shutil.copyfile(source, host / source.name)
        if args.eval_player:
            for header in (root / "eval/macos").glob("*.h"):
                shutil.copyfile(header, host / header.name)
            (host / "Native.m").rename(host / "Application.m")
            shutil.copyfile(root / "eval/macos/Player.m", host / "Native.m")
    configure(mac)
    lock = root / "desktop/package.lock"
    shutil.copyfile(lock, workspace / "package.lock")
    # A fresh checkout has no package receipts. Populate the cache from the
    # committed lock before frozen checks, without accepting a new resolution.
    subprocess.run([compiler, "pkg", "fetch"], cwd=dest, env=env, check=True)
    if (workspace / "package.lock").read_bytes() != lock.read_bytes():
        sys.exit("Dependency fetch changed package.lock. Review the desktop package manifest.")
    if args.live:
        shutil.copyfile(root / "eval/DesktopLive.blood", dest / "live.blood")
    # A tiny offline playback source for the native libmpv test. It lives only
    # in the temporary package and is never bundled with the application.
    with (dest / "playback.y4m").open("wb") as clip:
        clip.write(b"YUV4MPEG2 W64 H48 F24:1 Ip A1:1 C420jpeg\n")
        for frame in range(96):
            clip.write(b"FRAME\n" + bytes([32 + frame]) * 3072 + bytes([128]) * 1536)
    env["BT_PLAYBACK_FIXTURE"] = (dest / "playback.y4m").as_posix()
    target = out / binary
    if mac:
        name = "BloodTubeDesktopEval" if args.eval_player else "BloodTube"
        bundle = Path(tmp) / (name + ".app")
        target = bundle / "Contents/MacOS" / name
        target.parent.mkdir(parents=True)
        resources = bundle / "Contents/Resources"
        resources.mkdir()
        for script in ("helper.sh", "download.sh"):
            shutil.copy2(root / "desktop/bootstrap" / script, resources / script)
        info = dict(CFBundleExecutable=name, CFBundleName=name, CFBundlePackageType="APPL",
                    CFBundleIdentifier="local.bloodtube.desktop.eval" if args.eval_player else "local.bloodtube.desktop",
                    CFBundleVersion="3", CFBundleShortVersionString="0.1.2", NSHighResolutionCapable=True, LSUIElement=args.eval_player)
        (bundle / "Contents/Info.plist").write_bytes(plistlib.dumps(info))
    if args.visual_client:
        shutil.copyfile(root / "eval/PortableVisual.blood", dest / "entry.blood")
        target = out / ("Visual.exe" if os.name == "nt" else "Visual")
        # Match the portable decoder tests. Keep this fixture entirely offline.
        with (out / "Motion.y4m").open("wb") as frames:
            frames.write(b"YUV4MPEG2 W160 H90 F24:1 Ip A1:1 C420jpeg\n")
            for frame in range(240):
                offset = frame * 3 % 128
                pattern = bytes([42]) * offset + bytes([210]) * 32 + bytes([42]) * (128 - offset)
                frames.write(b"FRAME\n" + pattern * 90 + bytes([180]) * 3600 + bytes([85]) * 3600)
    commands = [["check"]]
    if not args.visual_client:
        commands.append(["test"])
    commands.append(["build", "-o", str(target)])
    for command in commands:
        subprocess.run([compiler, *command, "--frozen"], cwd=dest, env=env, check=True)

    if mac:
        if not args.eval_player:
            bundle_mac(bundle)
        subprocess.run(["xattr", "-cr", bundle], check=True)
        subprocess.run(["codesign", "--force", "--sign", "-", bundle], check=True)
        subprocess.run(["codesign", "--verify", "--deep", "--strict", bundle], check=True)
        if not args.eval_player:
            subprocess.run(["ditto", "-c", "-k", "--keepParent", "--noextattr", bundle, out / "BloodTube.zip"], check=True)
        # Never merge into a signed bundle. Stale resources or Finder attributes
        # can break its seal, and a running process may still own the old image.
        destination = out / bundle.name
        with tempfile.TemporaryDirectory(dir=out) as stage:
            staged = Path(stage) / bundle.name
            previous = Path(stage) / "previous.app"
            subprocess.run(["ditto", "--noextattr", bundle, staged], check=True)
            subprocess.run(["codesign", "--verify", "--deep", staged], check=True)
            if destination.exists():
                destination.rename(previous)
            try:
                staged.rename(destination)
            except OSError:
                if previous.exists():
                    previous.rename(destination)
                raise

    if not mac and args.package:
        portable(out)

    if args.cross_check:
        configure(False)
        for target in ("x86_64-pc-windows-msvc", "x86_64-unknown-linux-gnu"):
            subprocess.run([compiler, "build", "--target", target, "--emit", "ir",
                            "-o", str(Path(tmp) / target), "--frozen"], cwd=dest, env=env, check=True)
