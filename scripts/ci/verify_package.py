"""Exercise the downloaded release without the compiler or build workspace."""
import ctypes as c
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


def window(exe, folder, helper, offline=False):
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
    app = subprocess.Popen([str(exe)], cwd=folder, env=env)
    try:
        for _ in range(45):
            time.sleep(1)
            if app.poll() is not None:
                raise RuntimeError(f"App exited with {app.returncode}")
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
                ready = subprocess.run([folder / "probe", str(app.pid)]).returncode == 0
            else:
                ready = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", "^BloodTube$"]).returncode == 0
            if ready and helper.is_file() and helper.stat().st_size > 7:
                time.sleep(3)
                if app.poll() is None:
                    print("Packaged window opened", exe)
                    return
        raise RuntimeError("No visible app window")
    finally:
        if app.poll() is None:
            if sys.platform == "win32":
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
            helper = contents / "Resources/bdlp"
            lib = contents / "Frameworks/libmpv.2.dylib"
            for image in [exe, *lib.parent.iterdir()]:
                for line in subprocess.check_output(["otool", "-L", image], text=True).splitlines()[1:]:
                    ref = line.strip().split(" (compatibility")[0]
                    if ref.startswith(("/usr/lib/", "/System/Library/")):
                        continue
                    if not ref.startswith("@loader_path/") or not (image.parent / ref[13:]).is_file():
                        raise RuntimeError(f"External dependency {ref}")
        elif sys.platform == "win32":
            shutil.unpack_archive(archive, folder)
            exe, helper = root / "BloodTube.exe", root / "bdlp.exe"
            lib = next(root.glob("*mpv*.dll"))
        else:
            print("Extracting", archive, flush=True)
            subprocess.run(["tar", "-xzf", archive, "-C", folder], check=True, timeout=90)
            exe, helper = root / "BloodTube", root / "bin/bdlp"
            lib = next((root / "lib").glob("libmpv.so.*"))
            env["LD_LIBRARY_PATH"] = str(lib.parent)
            env["PATH"] = str(root / "bin") + os.pathsep + env["PATH"]
            curl = root / "bin/curl"
            for image in [root / "bin/BloodTube", curl]:
                print("Checking libraries for", image, flush=True)
                links = subprocess.check_output(["ldd", image], env=env, text=True, timeout=20)
                if "not found" in links:
                    raise RuntimeError(links)
        if helper.exists() or any(f.name.lower() in ("bdlp", "bdlp.exe") for f in folder.rglob("*")):
            raise RuntimeError("Unexpected bundled helper")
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

        # Release the library handle before deleting the Windows package.
        print("Testing decoder", lib, flush=True)
        subprocess.run([sys.executable, __file__, "--decode", lib, folder / "clip.y4m"], env=env, check=True, timeout=30)
        print("Testing application window", flush=True)
        window(exe, folder, helper)
        installed = helper.stat().st_mtime_ns
        window(exe, folder, helper, offline=True)
        if helper.stat().st_mtime_ns != installed:
            raise RuntimeError("Valid cached helper unexpectedly replaced")
        helper.write_bytes(b"invalid")
        window(exe, folder, helper)
        subprocess.run([helper, "--version"], cwd=folder, env=env, check=True, timeout=15)


if __name__ == "__main__":
    if sys.argv[1] == "--decode":
        decode(Path(sys.argv[2]), Path(sys.argv[3]))
    else:
        main()
