"""One app window at a time. Collect only aggregate process counters."""

import argparse
import json
import statistics
import subprocess
import sys
import time

p = argparse.ArgumentParser()
p.add_argument("app", choices=["chrome", "bloodtube"])
p.add_argument("scenario")
p.add_argument("--pid", type=int)
p.add_argument("--seconds", type=int, default=10)
p.add_argument("--output", required=True)
p.add_argument("--top", action="store_true")
a = p.parse_args()


def snapshot():
    records = {}
    text = subprocess.check_output(
        ["ps", "-axo", "pid=,ppid=,time=,rss=,comm="], text=True
    )
    for line in text.splitlines():
        fields = line.strip().split(None, 4)
        if len(fields) != 5:
            continue
        pid, parent, cpu, rss, path = fields
        elapsed = sum(
            float(part) * 60**i
            for i, part in enumerate(reversed(cpu.replace("-", ":").split(":")))
        )
        records[int(pid)] = (int(parent), elapsed, int(rss) / 1024, path)
    root = a.pid
    if root is None:
        suffix = (
            "/Google Chrome.app/Contents/MacOS/Google Chrome"
            if a.app == "chrome"
            else "/BloodTube.app/Contents/MacOS/BloodTube"
        )
        roots = [pid for pid, r in records.items() if r[3].endswith(suffix)]
        if len(roots) != 1:
            sys.exit("Need exactly one app process or specify --pid")
        root = roots[0]
    if root not in records:
        sys.exit("Process stopped")
    ids = {root}
    while True:
        found = {pid for pid, r in records.items() if r[0] in ids}
        if found <= ids:
            break
        ids.update(found)
    return {i: records[i][1] for i in ids}, sum(records[i][2] for i in ids)


last, rss = snapshot()
if a.top:
    top = subprocess.Popen(
        ["top", "-l", "2", "-s", str(a.seconds), "-stats", "pid,cpu"]
        + [arg for pid in last for arg in ("-pid", str(pid))],
        stdout=subprocess.PIPE,
        text=True,
    )
start = time.monotonic()
mem = [rss]
cpu = 0
for i in range(a.seconds):
    time.sleep(max(0, start + i + 1 - time.monotonic()))
    now, rss = snapshot()
    cpu += sum(max(0, t - last.get(pid, 0)) for pid, t in now.items())
    mem.append(rss)
    last = now
duration = time.monotonic() - start
row = {
    "app": a.app,
    "scenario": a.scenario,
    "seconds": round(duration, 2),
    "cpu_pct": round(cpu * 100 / duration, 1),
    "rss_mib": round(statistics.median(mem)),
    "peak_mib": round(max(mem)),
    "samples": len(mem),
}
if a.top:
    out = top.communicate(timeout=10)[0].split("PID")[-1]
    values = {
        int(pair[0]): float(pair[1])
        for line in out.splitlines()
        if len(pair := line.split()) == 2 and pair[0].isdigit()
    }
    if not values or top.returncode:
        sys.exit("top failed")
    row.update(
        top_cpu_pct=round(sum(values.values()), 1),
        top_processes=len(values),
        end_processes=len(last),
    )
print(json.dumps(row), flush=True)
with open(a.output, "a") as f:
    f.write(json.dumps(row) + "\n")
