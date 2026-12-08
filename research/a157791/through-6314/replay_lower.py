"""Compile and replay the finite lower-bound searches used through side 6314."""

import argparse
import hashlib
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent


def build(directory, name, source, options):
    binary = Path(directory) / name
    compiler = "cc" if source.endswith(".c") else "c++"
    subprocess.run([compiler, "-O3", *options, str(HERE / source), "-o", str(binary)], check=True)
    return binary


def run(binary, *arguments, expected=0):
    print("Running", Path(binary).name, *arguments, flush=True)
    result = subprocess.run([binary, *map(str, arguments)], stdout=subprocess.PIPE, text=True)
    if result.returncode != expected:
        raise RuntimeError(f"Exit {result.returncode}, expected {expected}: {result.stdout[-1000:]}")
    lines = result.stdout.splitlines()
    print("\n".join(lines[-3:]), flush=True)
    return lines


def short(directory):
    binary = build(directory, "lcover", "lcover.c", [])
    for lo, hi, k in [(3, 4, 1), (5, 10, 2), (11, 25, 3), (26, 162, 4),
                      (163, 202, 5), (203, 210, 6)]:
        run(binary, lo, hi, k, expected=20)


def seven(directory):
    binary = build(directory, "seven_range", "seven_range.cpp", ["-std=c++17"])
    for lo, hi, partition in [
        (805, 830, ["COVERED 805..805", "EXCLUDED 806..829", "COVERED 830..830"]),
        (831, 900, ["COVERED 831..836", "EXCLUDED 837..900"]),
        (901, 1000, ["EXCLUDED 901..1000"]),
    ]:
        lines = run(binary, lo, hi, "--classify")
        if [line for line in lines if line.startswith(("COVERED ", "EXCLUDED "))] != partition:
            raise ValueError(f"Unexpected classification on {lo}..{hi}")
    for lo, hi in [(1001, 1150), (1151, 1250), (1250, 1450), (1451, 2145)]:
        run(binary, lo, hi, expected=20)
    run(sys.executable, HERE / "verify_lower_eight.py")


def eight_interval(directory):
    for lo, hi, options, count, digest in [
        (3136, 3801, [], 37, "16093b34ccc74d7bf3f7d0bc6c5b91044dfa900f625663a5a505f1c541604731"),
        (3802, 5201, ["-DEIGHT_WIDE"], 0, "a2862e1e776c53245f448b810e0b7ae61d8f911c6eb7d10d9eadfa3f566946a7"),
    ]:
        binary = build(directory, "eight_interval", "eight_interval_search.cpp", ["-std=c++17", *options])
        lines = run(binary, lo, hi)
        witnesses = [line.split() for line in lines if line.startswith("WITNESS ")]
        sorted_output = "".join(line + "\n" for line in sorted(lines)).encode()
        if (lines[-1] != f"COMPLETE {lo} {hi} profiles 1296 witnesses {count}"
                or len(witnesses) != count or any(int(row[2]) > 3302 for row in witnesses)
                or hashlib.sha256(sorted_output).hexdigest() != digest):
            raise ValueError(f"Unexpected eight-observer transcript on {lo}..{hi}")


def eight_bounded(directory):
    binary = build(directory, "eight_bound", "eight_profile_bound.cpp", ["-std=c++17"])
    for lo, hi in [(5202, 5500), (5500, 5900), (5900, 6500)]:
        lines = run(binary, lo, "--upper", hi, expected=20)
        if "anchor 1: EXCLUDED" not in lines or "anchor 6: EXCLUDED" not in lines:
            raise ValueError(f"A possible anchor survived on {lo}..{hi}")


def main():
    groups = {"short": short, "seven": seven, "eight-interval": eight_interval,
              "eight-bounded": eight_bounded}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("group", nargs="?", default="all", choices=["all", *groups])
    args = parser.parse_args()
    with TemporaryDirectory() as directory:
        for name, replay in groups.items():
            if args.group in ("all", name):
                replay(directory)
                print(f"Verified lower-bound group {name}.", flush=True)


if __name__ == "__main__":
    main()
