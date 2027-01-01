"""Count nonblank, non-comment source lines in active client code."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def counts():
    # The native headers contain implementation code and must be counted.
    totals = {name: [0, 0] for name in ("Shared core", "Mac entry + adapter", "Portable client")}
    for folder, group in (("core", "Shared core"), ("desktop/mac", "Mac entry + adapter"),
                          ("videos", "Mac entry + adapter"), ("desktop/portable", "Portable client")):
        for path in (ROOT / folder).rglob("*"):
            if path.suffix not in {".blood", ".m", ".h", ".c"} or path.name in {"package.blood", "tests.blood", "Host.m"}:
                continue
            if path.name.endswith("_test.blood") or any(part.startswith(".") for part in path.relative_to(ROOT).parts):
                continue
            lines = path.read_text().splitlines()
            totals[group][int(path.suffix != ".blood")] += sum(
                bool(line.strip()) and not line.lstrip().startswith("//") for line in lines
            )
    return totals


if __name__ == "__main__":
    totals = counts()
    print(f'{"Scope":24} {"Blood":>7} {"Obj-C/C":>8} {"Blood %":>9}')
    mac = [totals["Shared core"], totals["Mac entry + adapter"]]
    summary = {"macOS with core": list(map(sum, zip(*mac))),
               "All clients": list(map(sum, zip(*totals.values())))}
    for label, (blood, native) in {**totals, **summary}.items():
        print(f"{label:24} {blood:7} {native:8} {blood/(blood+native):9.2%}")
