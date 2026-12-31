"""Compare one complete run against the performance budget or a local reference."""

import argparse
import json
import math
import pathlib
import sys


def valid_number(value):
    return type(value) in (int, float) and math.isfinite(value) and value >= 0


def records(path):
    result = {}
    for line in pathlib.Path(path).read_text().splitlines():
        row = json.loads(line)
        case = row["scenario"]
        if case in result:
            sys.exit(f"Duplicate {case} in {path}. Use a fresh output file.")
        result[case] = row
    return result


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("report")
parser.add_argument("reference", nargs="?")
parser.add_argument("--client", choices=["classic", "desktop"])
parser.add_argument("--require", nargs="+", default=[])
args = parser.parse_args()
reference = (
    records(args.reference)
    if args.reference
    else json.loads((pathlib.Path(__file__).parent / "budget.json").read_text())
)
current = records(args.report)
errors = [f"{name} failed" for name, row in current.items() if row.get("passed") is not True]
if args.client:
    for case, row in current.items():
        if row.get("client") != args.client:
            errors.append(f"{case} did not run in {args.client}")
for case in args.require:
    if current.get(case, {}).get("app") != "bloodtube":
        errors.append(f"{case} missing or wrong app")
for case in ("browse", "360", "720", "1080", "1440", "2160", "pip"):
    row = current.get(case, {})
    if row.get("passed") is not True or row.get("app") != "bloodtube":
        errors.append(f"{case} missing or failed")
        continue
    if case in ("1440", "2160", "pip"):
        start = row.get("start", {}).get("drops")
        end = row.get("end", {}).get("drops")
        if not valid_number(row.get("fps")):
            errors.append(f"{case} invalid fps")
        elif not valid_number(start) or not valid_number(end) or end < start:
            errors.append(f"{case} invalid drop counters")
        elif row["fps"] < 54 or end - start > 33:
            errors.append(f"{case} frame delivery degraded")
    for metric, margin in [("cpu_pct", 10), ("rss_mib", 64)]:
        base = reference.get(case, {}).get(metric)
        if not valid_number(base) or not valid_number(row.get(metric)):
            errors.append(f"{case} invalid {metric}")
            continue
        if row[metric] > base + max(margin, base * 0.35):
            errors.append(f"{case} {metric} increased from {base} to {row[metric]}")
if errors:
    sys.exit("\n".join(errors))
print(f"All {len(current)} BloodTube cases passed")
