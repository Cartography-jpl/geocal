#!/usr/bin/env python3
"""Compare golden archives numerically with their committed versions.

    script/golden_numeric_diff.py [--rev REV] [FILE ...]

After "make golden-update" rewrites unit_test_data/golden/cxx, this compares
each changed file (or the FILEs given) with its version at REV (default
HEAD). The two files are split into tokens; tokens that are numbers on both
sides are compared as numbers, everything else must be identical. For each
file it prints the number of numbers that differ and the largest absolute
and relative difference, or the first non-numeric difference.

Used when a phase changes a numerical method (e.g. Phase 3 of
claude_notes/cpp_modernization_and_library_plan.md, GSL replaced by Eigen):
the archives of objects that come out of a fit differ in the last digits,
which is fine, while any structural difference is not.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys

TOKEN = re.compile(r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?|[^\s<>\"=]+|[<>\"=]")
NUMBER = re.compile(r"^[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?$")


def compare(old: str, new: str) -> tuple[int, float, float, str | None]:
    """Return (number differing, max abs diff, max rel diff, first
    structural difference or None)."""
    a = TOKEN.findall(old)
    b = TOKEN.findall(new)
    if len(a) != len(b):
        return 0, 0.0, 0.0, f"different number of tokens ({len(a)} vs {len(b)})"
    ndiff = 0
    max_abs = 0.0
    max_rel = 0.0
    for x, y in zip(a, b):
        if x == y:
            continue
        if NUMBER.match(x) and NUMBER.match(y):
            fx, fy = float(x), float(y)
            d = abs(fx - fy)
            scale = max(abs(fx), abs(fy))
            ndiff += 1
            max_abs = max(max_abs, d)
            if scale > 0:
                max_rel = max(max_rel, d / scale)
        else:
            return ndiff, max_abs, max_rel, f"{x!r} vs {y!r}"
    return ndiff, max_abs, max_rel, None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--rev", default="HEAD")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    top = subprocess.run(
        ["git", "rev-parse", "--show-toplevel"],
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()
    files = args.files or subprocess.run(
        ["git", "diff", "--name-only", args.rev, "--", "unit_test_data/golden"],
        check=True,
        capture_output=True,
        text=True,
        cwd=top,
    ).stdout.split()
    status = 0
    for f in files:
        f = f.removeprefix(top + "/")
        old = subprocess.run(
            ["git", "show", f"{args.rev}:{f}"],
            check=True,
            capture_output=True,
            text=True,
            cwd=top,
        ).stdout
        with open(f"{top}/{f}") as fh:
            new = fh.read()
        ndiff, max_abs, max_rel, structural = compare(old, new)
        if structural:
            print(f"{f}: STRUCTURAL difference: {structural}")
            status = 1
        else:
            print(
                f"{f}: {ndiff} numbers differ, max abs {max_abs:.3g}, "
                f"max rel {max_rel:.3g}"
            )
    return status


if __name__ == "__main__":
    sys.exit(main())
