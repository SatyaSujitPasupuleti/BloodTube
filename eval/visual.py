"""Compare independent AppKit fixtures from the frozen Classic revision and Desktop."""
import hashlib
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[1]
os.chdir(root)
env = os.environ.copy()
if int(env.get("BT_EVAL_SPACE", 0)) <= 0:
    sys.exit("Set BT_EVAL_SPACE to an inactive managed Space ID")
env.update(BLOOD_TOOLCHAIN="local", BLOOD_CALLS="off")
env["PATH"] = str(root / ".blood/bin") + os.pathsep + env["PATH"]
if pathlib.Path("/Applications/Xcode.app").exists():
    env.setdefault("DEVELOPER_DIR", "/Applications/Xcode.app/Contents/Developer")
reference = "06dbb5d"
(root / "out/eval").mkdir(parents=True, exist_ok=True)
report = pathlib.Path(tempfile.mkdtemp(prefix="visual-", dir=root / "out/eval"))
print("Visual comparison", report, flush=True)
# Lossless NSBitmapImageRep PNGs from Classic 06dbb5d, captured in the
# dual-render run visual-7_13k87m. This opt-in check also compares PNG metadata.
if env.get("BT_CLASSIC_PNG") == "1":
    expected = {
        "Channel": "811fd3ba9bfd501a53ef70a46d46e1d01aeb72755f963282737d4a8bd363abfc",
        "Favorites": "200df1ece2134c45d3efab6443a7c2e1f522b15034bc20a7f20d833e719a7126",
        "Featured": "e5ca27a0171794e557d7ae57b6bfe68a3f346d3dbaa3d0501cb047a9d8b309be",
        "Guide": "dab2d22464bf1ad21c127c964eee7d1a9bff313ada822e59a1f3bd0912ef013b",
        "History": "743f30434999fd8a6e3b2dacd652141fc90e39ce0cfd8297aac3c85c1afd6467",
        "Live": "f641f1d0fb3862554ccd7bda3f1fb2948d7fe1146eaf91ec388245fcb736d41c",
        "Player": "2386d20d1179f378f33d3d2d9f06faac4d3cfc0293bc03b8cd94d7c43ae4db58",
        "Search": "45509f16cc2ca597517d7efd707ed0e0910da95acc589cc45f8f6b586af19343",
        "Subscriptions": "51d5d3c7cb0d3e679dd003744c46eb4118bd0287d568144b586f6b9e4a16f75f",
    }
    desktop = root / env.get("BT_DESKTOP_OUTPUT", "out/desktop") / "BloodTubeDesktopEval.app/Contents/MacOS/BloodTubeDesktopEval"
    output = report / "desktop"
    output.mkdir()
    env.update(BT_SNAPSHOTS=str(output), BT_EVAL_DESKTOP="1")
    subprocess.run([desktop, "visual"], env=env, check=True, timeout=20)
    failed = []
    for name, digest in expected.items():
        if hashlib.sha256((output / (name + ".png")).read_bytes()).hexdigest() != digest:
            failed.append(name)
        else:
            print(name, "Classic PNG match")
        (output / (name + ".raw")).unlink()
    if failed:
        sys.exit("Classic PNG differences: " + ", ".join(failed))
    sys.exit(0)

with tempfile.TemporaryDirectory() as temporary:
    work = pathlib.Path(temporary)
    base = work / "baseline"
    archive = work / "classic.zip"
    subprocess.run(["git", "archive", "--format=zip", "-o", archive, reference, "--",
                    "workspace.blood", "core", "videos", "eval"], check=True)
    with zipfile.ZipFile(archive) as snapshot:
        for name in snapshot.namelist():
            if pathlib.Path(name).suffix in {".blood", ".m", ".h"}:
                snapshot.extract(name, base)
    video = base / "videos"
    (video / "Native.m").rename(video / "Application.m")
    for source in (base / "eval").glob("*.h"):
        shutil.copyfile(source, video / source.name)
    shutil.copyfile(root / "eval/macos/Visual.h", video / "Visual.h")
    code = (base / "eval/Player.m").read_text().replace('#import "Resize.h"', '#import "Resize.h"\n#import "Visual.h"')
    code = code.replace('    videoMuted = YES;', '    videoMuted = YES;\n    if ([scenario isEqual:@"visual"]) [self visualFixtures];')
    (video / "Native.m").write_text(code)
    baseline = work / "Classic"
    env.update(BLOOD_DB=str(work / "db"), XDG_CACHE_HOME=str(work / "cache"))
    subprocess.run(["blood", "build", "-o", baseline], cwd=video, env=env, check=True)
    desktop = root / env.get("BT_DESKTOP_OUTPUT", "out/desktop") / "BloodTubeDesktopEval.app/Contents/MacOS/BloodTubeDesktopEval"
    for name, exe in (("classic", baseline), ("desktop", desktop)):
        directory = report / name
        directory.mkdir()
        env["BT_SNAPSHOTS"] = str(directory)
        env.pop("BT_EVAL_DESKTOP", None)
        if name == "desktop":
            env["BT_EVAL_DESKTOP"] = "1"
        subprocess.run([exe, "visual"], env=env, check=True, timeout=20)
    failed = []
    for screen in ("Featured", "Favorites", "History", "Subscriptions", "Search", "Channel", "Guide", "Player", "Live"):
        a, b = [report / name / (screen + ".raw") for name in ("classic", "desktop")]
        pixels = a.read_bytes()
        other = b.read_bytes()
        if len(set(pixels)) < 32 or pixels != other:
            failed.append(screen)
        else:
            print(screen, "pixel match")
        a.unlink()
        b.unlink()
    if failed:
        sys.exit("Visual differences: " + ", ".join(failed))
