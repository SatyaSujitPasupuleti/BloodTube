"""Exercise the downloaded release without the compiler or build workspace."""
import ctypes as c
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time


def decode(library, clip):
    mpv = c.CDLL(str(library))
    handle = c.c_void_p
    text = c.c_char_p
    mpv.mpv_create.restype = handle
    mpv.mpv_set_option_string.argtypes = [handle, text, text]
    mpv.mpv_initialize.argtypes = [handle]
    mpv.mpv_command.argtypes = [handle, c.POINTER(text)]
    mpv.mpv_get_property.argtypes = [handle, text, c.c_int, handle]
    mpv.mpv_terminate_destroy.argtypes = [handle]
    mpv.mpv_terminate_destroy.restype = None
    h = mpv.mpv_create()
    if not h:
        raise RuntimeError("mpv_create failed")
    try:
        for name, value in [(b"config", b"no"), (b"vo", b"null"), (b"ao", b"null")]:
            if mpv.mpv_set_option_string(h, name, value) < 0:
                raise RuntimeError(name)
        if mpv.mpv_initialize(h) < 0:
            raise RuntimeError("mpv_initialize failed")
        clip.write_bytes(b"YUV4MPEG2 W64 H48 F24:1 Ip A1:1 C420jpeg\n" +
                         b"".join(b"FRAME\n" + bytes([i+32])*3072 + bytes([128])*1536 for i in range(96)))
        if mpv.mpv_command(h, (text * 3)(b"loadfile", str(clip).encode(), None)) < 0:
            raise RuntimeError("mpv loadfile failed")
        pos, height = c.c_double(), c.c_int64()
        for _ in range(100):
            if (mpv.mpv_get_property(h, b"time-pos", 5, c.byref(pos)) == 0 and pos.value >= 0.25
                    and mpv.mpv_get_property(h, b"height", 4, c.byref(height)) == 0 and height.value == 48):
                print("Packaged decoder advanced", pos.value, "seconds")
                return
            time.sleep(0.05)
        raise RuntimeError("Packaged decoder did not advance")
    finally:
        mpv.mpv_terminate_destroy(h)


def retry_setup(app, blocker):
    """Target only the deliberately blocked setup in the disposable runner."""
    title = "BloodTube Setup — Retry"
    if sys.platform == "win32":
        user = c.windll.user32
        user.FindWindowW.restype = user.FindWindowExW.restype = c.c_void_p
        hwnd = c.c_void_p(user.FindWindowW(None, title))
        owner = c.c_ulong()
        user.GetWindowThreadProcessId(hwnd, c.byref(owner))
        if owner.value != app.pid:
            return False
        button = c.c_void_p(user.FindWindowExW(hwnd, None, None, "Retry"))
        if not button:
            return False
        blocker.unlink()
        if not user.PostMessageW(button, 0xF5, 0, 0):  # BM_CLICK
            raise RuntimeError("Retry click failed")
    else:
        result = subprocess.run(["xdotool", "search", "--onlyvisible", "--pid", str(app.pid),
                                 "--all", "--name", "^" + title + "$"], capture_output=True, text=True)
        if result.returncode:
            return False
        blocker.unlink()
        target = result.stdout.splitlines()[0]
        subprocess.run(["xdotool", "windowfocus", "--sync", target, "key", "Return"], check=True, timeout=8)
    print("Pressed Retry in the native setup window", flush=True)
    return True


def select_topic(app, hwnd):
    """Exercise real controls in a disposable first-run profile at 960 x 680."""
    if sys.platform == "win32":
        root = Path(os.environ["LOCALAPPDATA"])
        user = c.windll.user32
        user.SetForegroundWindow(hwnd)

        def click(x, y):
            point = x | (y << 16)
            for message, state in [(0x200, 0), (0x201, 1), (0x202, 0)]:
                if not user.PostMessageW(hwnd, message, state, point):
                    raise RuntimeError("Could not click the BloodTube window")
                time.sleep(0.08)
    else:
        root = Path(os.environ["XDG_DATA_HOME"])
        target = subprocess.check_output(["xdotool", "search", "--onlyvisible", "--all",
                                          "--pid", str(app.pid), "--name", "^BloodTube$"],
                                         text=True).splitlines()[0]

        def click(x, y):
            subprocess.run(["xdotool", "windowfocus", target, "mousemove", "--window", target,
                            str(x), str(y), "click", "1"], timeout=5, check=True)

    saved = root / ".bloodtube/topics.json"
    if saved.exists():
        raise RuntimeError("Expected a clean onboarding profile")
    click(130, 178)  # Wild encounters
    time.sleep(1)
    click(860, 640)  # Show Videos
    for _ in range(40):
        if app.poll() is not None:
            raise RuntimeError("BloodTube exited during onboarding")
        if saved.is_file():
            if json.loads(saved.read_text(encoding="utf-8")) != ["Wild encounters"]:
                raise RuntimeError("The first topic was not saved correctly")
            print("Onboarding accepted and saved the selected topic", flush=True)
            return
        time.sleep(0.25)
    raise RuntimeError("Onboarding did not respond to topic selection and confirmation")


def window(exe, folder, helper, offline=False, blocker=None):
    if sys.platform == "darwin":
        probe = folder / "window.swift"
        probe.write_text("""
import CoreGraphics
import Foundation
let pid = Int(CommandLine.arguments[1])!
let windows = CGWindowListCopyWindowInfo(.optionOnScreenOnly,kCGNullWindowID) as! [[String:Any]]
let found = windows.contains { row in
    (row[kCGWindowOwnerPID as String] as? Int) == pid && (row[kCGWindowLayer as String] as? Int) == 0
}
exit(found ? 0 : 1)
""")
        subprocess.run(["swiftc", probe, "-o", folder / "probe"], check=True)
    env = os.environ.copy()
    if offline:
        env["https_proxy"] = env["HTTPS_PROXY"] = "http://127.0.0.1:1"
    onboarding = blocker is not None
    hwnd = None
    client = None
    app = subprocess.Popen([str(exe)], cwd=folder, env=env)
    try:
        for _ in range(220):
            time.sleep(1)
            if app.poll() is not None:
                raise RuntimeError(f"App exited with {app.returncode}")
            if blocker is not None:
                if retry_setup(app, blocker):
                    blocker = None
                continue
            if sys.platform == "win32":
                user = c.windll.user32
                user.FindWindowW.restype = c.c_void_p
                hwnd = c.c_void_p(user.FindWindowW(None, "BloodTube"))
                owner = c.c_ulong()
                user.GetWindowThreadProcessId(hwnd, c.byref(owner))
                ready = False
                if owner.value and user.IsWindowVisible(hwnd) and not user.IsHungAppWindow(hwnd):
                    image = c.create_unicode_buffer(32768)
                    kernel = c.windll.kernel32
                    kernel.OpenProcess.restype = c.c_void_p
                    handle = c.c_void_p(kernel.OpenProcess(0x1000, False, owner.value))
                    try:
                        if kernel.QueryFullProcessImageNameW(handle, 0, image, c.byref(c.c_ulong(len(image)))):
                            ready = Path(image.value) == exe.with_name("BloodTubeClient.exe")
                    finally:
                        kernel.CloseHandle(handle)
            elif sys.platform == "darwin":
                process = subprocess.check_output(["ps", "-p", str(app.pid), "-o", "comm="], text=True)
                ready = (process.strip().endswith("BloodTubeClient") and
                         subprocess.run([folder / "probe", str(app.pid)]).returncode == 0)
            else:
                ready = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", "^BloodTube$"]).returncode == 0
            if ready and helper.is_file() and helper.stat().st_size > 7:
                client = hwnd
                time.sleep(3)
                if app.poll() is None:
                    if onboarding:
                        select_topic(app, hwnd)
                    print("Packaged window opened", exe)
                    return
        raise RuntimeError("No visible app window")
    finally:
        if app.poll() is None:
            if sys.platform == "win32":
                # Close the verified window normally. Force-killing a tree while
                # thumbnail helpers are exiting can race their process handles.
                if client and user.PostMessageW(client, 0x0010, 0, 0):  # WM_CLOSE
                    try:
                        code = app.wait(timeout=60)
                        if code:
                            raise RuntimeError(f"Packaged client exited with {code}")
                    except subprocess.TimeoutExpired:
                        subprocess.run(["taskkill", "/F", "/T", "/PID", str(app.pid)], check=True)
                        raise RuntimeError("BloodTube did not finish closing") from None
                elif app.poll() is None:
                    subprocess.run(["taskkill", "/F", "/T", "/PID", str(app.pid)], check=True)
            else:
                app.kill()
        app.wait()


def main():
    archive = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="Clean machine ") as name:
        folder = Path(name)
        root = folder / "BloodTube"
        env = os.environ.copy()
        curl = "curl.exe" if sys.platform == "win32" else "curl"
        if sys.platform == "darwin":
            subprocess.run(["ditto", "-x", "-k", archive, folder], check=True)
            app = folder / "BloodTube.app"
            subprocess.run(["codesign", "--verify", "--strict", "--deep", app], check=True)
            contents = app / "Contents"
            exe = contents / "MacOS/BloodTube"
            lib = Path.home() / "Library/Application Support/BloodTube/iina-1.5.2/libmpv.2.dylib"
            env["DYLD_LIBRARY_PATH"] = str(lib.parent)
            for image in [exe, exe.with_name("BloodTubeClient")]:
                for line in subprocess.check_output(["otool", "-L", image], text=True).splitlines()[1:]:
                    ref = line.strip().split(" (compatibility")[0]
                    if ref.startswith(("/usr/lib/", "/System/Library/")) or ref == "@rpath/libmpv.2.dylib":
                        continue
                    raise RuntimeError(f"Unexpected dependency {ref}")
        elif sys.platform == "win32":
            shutil.unpack_archive(archive, folder)
            exe = root / "BloodTube.exe"
            lib = Path(os.environ["LOCALAPPDATA"]) / "BloodTube/v0.4.0/libmpv-2.dll"
        else:
            subprocess.run(["dpkg-deb", "-x", archive, folder], check=True)
            exe = Path("/usr/bin/bloodtube")
            lib = Path("/usr/lib/x86_64-linux-gnu/libmpv.so.2")
        files = [f for f in folder.rglob("*") if f.is_file()]
        for f in files:
            if f.name.lower() in ("bdlp", "bdlp.exe") or f.suffix in (".dll", ".dylib", ".so") or ".so." in f.name:
                raise RuntimeError(f"Unexpected bundled dependency {f}")
        notices = next(f.parent for f in files if f.name == "README.txt")
        for name in ("LICENSE", "Blood/LICENSE", "Blood/UNICODE-LICENSE.txt", "Blood/THIRD-PARTY-NOTICES.md"):
            if not (notices / name).stat().st_size:
                raise RuntimeError("Missing notice " + name)
        if sys.platform == "darwin":
            helper = Path.home() / "Library/Application Support/BloodTube/v0.4.0/bdlp"
        elif sys.platform == "win32":
            helper = Path(os.environ["LOCALAPPDATA"]) / "BloodTube/v0.4.0/bdlp.exe"
        else:
            os.environ["XDG_DATA_HOME"] = str(folder / "data")
            helper = folder / "data/bloodtube/v0.4.0/bdlp"
        if helper.exists():
            raise RuntimeError("Expected a clean runner without a cached helper")
        print("Checking curl", flush=True)
        subprocess.run([curl, "--version"], cwd=folder, env=env, check=True, timeout=15)

        print("Testing application window", flush=True)
        blocker = None
        if sys.platform != "darwin" and os.environ.get("GITHUB_ACTIONS") == "true":
            blocker = helper.parent
            blocker.parent.mkdir(parents=True, exist_ok=True)
            blocker.touch(exist_ok=False)
        try:
            window(exe, folder, helper, blocker=blocker)
        finally:
            if blocker and blocker.is_file():
                blocker.unlink()
        # Release the library handle before deleting the Windows package.
        print("Testing decoder", lib, flush=True)
        subprocess.run([sys.executable, __file__, "--decode", lib, folder / "clip.y4m"], env=env, check=True, timeout=30)
        installed = helper.stat().st_mtime_ns
        window(exe, folder, helper, offline=True)
        if helper.stat().st_mtime_ns != installed:
            raise RuntimeError("Valid cached helper unexpectedly replaced")
        # A search started by onboarding may still hold the old executable.
        # Replace the directory entry instead of writing into a running binary.
        corrupt = helper.with_name("invalid-test-helper")
        corrupt.write_bytes(b"invalid")
        corrupt.replace(helper)
        window(exe, folder, helper)
        subprocess.run([helper, "--version"], cwd=folder, env=env, check=True, timeout=15)


if __name__ == "__main__":
    if sys.argv[1] == "--decode":
        decode(Path(sys.argv[2]), Path(sys.argv[3]))
    else:
        main()
