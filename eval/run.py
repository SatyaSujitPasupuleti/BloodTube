"""Launch one nonactivating, muted app window, monitor steady state and save one record per case."""

import argparse
import json
import os
import pathlib
import selectors
import subprocess
import sys
import tempfile
import time

p = argparse.ArgumentParser()
p.add_argument("--client", choices=["classic", "desktop"], default="classic")
p.add_argument("--space", type=int, required=True)
p.add_argument("--output", required=True)
p.add_argument("cases", nargs="*", default=[])
a = p.parse_args()
os.chdir(pathlib.Path(__file__).resolve().parents[1])
allowed = {
    "resize",
    "resize4k",
    "fullscreen",
    "live",
    "clicks",
    "language",
    "home",
    "guide",
    "browse",
    "360",
    "720",
    "1080",
    "1440",
    "2160",
    "pip",
    "pip1080",
}
if set(a.cases) - allowed or len(a.cases) != len(set(a.cases)):
    p.error("Unknown or duplicate case")
if a.space is not None:
    if a.space <= 0:
        p.error("Space must be positive")
    os.environ["BT_EVAL_SPACE"] = str(a.space)
exe = pathlib.Path("out/eval/BloodTubeEval.app/Contents/MacOS/BloodTubeEval")
if a.client == "desktop":
    exe = pathlib.Path("out/desktop/BloodTubeDesktopEval.app/Contents/MacOS/BloodTubeDesktopEval")
    os.environ["BT_EVAL_DESKTOP"] = "1"
else:
    os.environ.pop("BT_EVAL_DESKTOP", None)
if not exe.exists():
    build = "python3 desktop/build.py --eval-player" if a.client == "desktop" else "./eval/check.sh --player"
    p.error(f"Run {build} first")
if pathlib.Path(a.output).exists() and pathlib.Path(a.output).stat().st_size:
    p.error("Use an empty output file")
bad = []
for case in a.cases or ["browse", "360", "720", "1080", "1440", "2160", "pip"]:
    if case in ("pip1080", "resize", "resize4k", "fullscreen", "live", "clicks", "language"):
        result = subprocess.run([str(exe), case], timeout=80, check=False)
        if result.returncode in (34, 35, 36):
            sys.exit("Inactive desktop unavailable. Stopping.")
        row = {
            "app": "bloodtube",
            "scenario": case,
            "passed": result.returncode == 0,
            "code": result.returncode,
        }
        if result.returncode:
            bad.append(case)
        row["client"] = a.client
        print(row, flush=True)
        with open(a.output, "a") as f:
            f.write(json.dumps(row) + "\n")
        continue
    with tempfile.TemporaryDirectory() as tmp:
        proc = subprocess.Popen(
            [str(exe), case],
            stderr=subprocess.PIPE,
            bufsize=0,
            stdout=subprocess.DEVNULL,
        )
        try:
            sel = selectors.DefaultSelector()
            sel.register(proc.stderr, selectors.EVENT_READ)
            deadline = time.monotonic() + 70

            def event(proc=proc, sel=sel, deadline=deadline):
                while time.monotonic() < deadline:
                    if not sel.select(1):
                        continue
                    line = proc.stderr.readline()
                    if not line:
                        code = proc.wait(timeout=3)
                        if code in (34, 35, 36):
                            sys.exit("Inactive desktop unavailable. Stopping.")
                        raise RuntimeError(f"App exited {code}")
                    if line.startswith(b"BTMEASURE "):
                        return json.loads(line[10:])
                raise RuntimeError("missing telemetry")

            start = event()
            measured = json.loads(
                subprocess.check_output(
                    [
                        sys.executable,
                        "eval/sample.py",
                        "bloodtube",
                        case,
                        "--pid",
                        str(proc.pid),
                        "--output",
                        tmp + "/sample",
                    ]
                )
            )
            end = event()
            good = (
                end["results"] > 0 and end["engine"] == case
                if case in ("browse", "home", "guide")
                else (
                    end["time"] - start["time"] >= 9.0
                    and end["min_h"]
                    == end["max_h"]
                    == int(2160 if case == "pip" else case)
                )
            )
            if not good and case.isdigit():
                print(f"{case}p observed height {end['min_h']}–{end['max_h']} "
                      f"over {end['time'] - start['time']:.2f}s of media", flush=True)
            if case in ("1440", "2160", "pip"):
                measured["fps"] = round(
                    (end["frames"] - start["frames"])
                    / (end["time"] - start["time"] or 1),
                    1,
                )
                good = (
                    good
                    and end["engine"] == "libmpv"
                    and end["audio_hz"] > 0
                    and end["display"] == 1
                    and measured["fps"] >= 54
                    and end["drops"] - start["drops"] <= 33
                )
                good = (
                    good
                    and end["decoder_drops"] - start["decoder_drops"] <= 33
                    and end["pool_misses"] == start["pool_misses"]
                    and end["backpressure"] == start["backpressure"]
                )
                if case != "1440":
                    good = good and end["width"] == 3840
                if case == "pip":
                    good = good and start["pip"] and end["pip"] and end["results"] > 0
                    for sample in (start, end):
                        good = (
                            good
                            and sample["buffer_width"] == 3840
                            and sample["buffer_height"] == 2160
                            and sample["buffer_width"] * 9
                            == sample["buffer_height"] * 16
                        )
                        good = (
                            good
                            and sample["layer_height"] > 0
                            and abs(
                                sample["layer_width"] - sample["layer_height"] * 16 / 9
                            )
                            < 1
                        )
            if a.space:
                good = good and all(
                    s["space"] == a.space and not s["active_space"]
                    for s in (start, end)
                )
            measured.update(start=start, end=end, passed=good)
            if not good:
                bad.append(case)
        except (
            RuntimeError,
            OSError,
            ValueError,
            KeyError,
            subprocess.SubprocessError,
        ) as e:
            measured = {
                "app": "bloodtube",
                "scenario": case,
                "passed": False,
                "error": str(e),
            }
            bad.append(case)
        finally:
            sel.close()
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
        measured["client"] = a.client
        print(measured, flush=True)
        with open(a.output, "a") as f:
            f.write(json.dumps(measured) + "\n")
if bad:
    sys.exit("Unmet targets: " + ", ".join(bad))
