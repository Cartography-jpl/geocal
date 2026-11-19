#! /usr/bin/env python
"""Rank the source files by how likely they are to hold an unfound bug.

Usage: risk_map.py [coverage dir] > risk_map.md
(default coverage dir: $GEOCAL_BUILD_ROOT/build-coverage/coverage, from `make coverage`)

Per file of lib/, cxx_python_rules/ and python/geocal, python/bin:

* lines: executable lines (C++, from gcovr) or statements (python);
* uncov: of those, not run by any test (C++ and python tests together);
* churn: lines added or removed since the tag swig-final, without the
  commits that touched more than 150 files (the mechanical conversions:
  the pointer change, clang-format, clang-tidy fixes);
* found: how many of the review documents and the triage name the file;
* down: 1 if the ECOSTRESS C++ library includes the header.

score = uncov + churn / 4 + 15 * found, and half as much again for a file
downstream uses. The weights are a judgment, not a measurement: the
score orders the reading steps (F3, F10, F11), it decides nothing else.
A binding file (_nb.cc) is listed with its class's source file.
"""

from __future__ import annotations

import collections
import glob
import json
import os
import pathlib
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILD = os.environ.get("GEOCAL_BUILD_ROOT") or os.path.join(
    os.path.dirname(REPO), "geocal-build"
)
COV = (
    sys.argv[1]
    if len(sys.argv) > 1
    else os.path.join(BUILD, "build-coverage", "coverage")
)
MECHANICAL = 150
DOCS = [
    "bug_triage_2026-11.md",
    "code_review_pass1_2026-11-14.md",
    "code_review_pass2_2026-11-18.md",
    "code_review_pass2_rereview_2026-11-18.md",
]


def git(*a: str) -> str:
    return subprocess.run(
        ["git", "-C", REPO, *a], capture_output=True, text=True, check=True
    ).stdout


def unit(f: str) -> str:
    """The unit a file belongs to: foo.h, foo.cc and foo_nb.cc are one."""
    b = re.sub(r"(_nb)?\.(cc|h)$", "", f)
    return b if b != f else f


def main() -> None:
    lines: dict[str, int] = collections.Counter()
    uncov: dict[str, int] = collections.Counter()
    seen: dict[str, dict[int, bool]] = collections.defaultdict(dict)
    for name in ("combined.json", "bindings.json"):
        p = os.path.join(COV, name)
        if not os.path.exists(p):
            continue
        with open(p) as fh:
            cov = json.load(fh)
        for f in cov["files"]:
            if f["file"].startswith("/") or "_test." in f["file"]:
                continue
            d = seen[f["file"]]
            for ln in f["lines"]:
                d[ln["line_number"]] = (
                    d.get(ln["line_number"], False) or ln["count"] > 0
                )
    for f, d in seen.items():
        lines[unit(f)] += len(d)
        uncov[unit(f)] += sum(1 for v in d.values() if not v)
    p = os.path.join(COV, "py.json")
    if os.path.exists(p):
        with open(p) as fh:
            pycov = json.load(fh)
        for f, d in pycov["files"].items():
            f = "python/" + f if not f.startswith("python/") else f
            if os.path.exists(os.path.join(REPO, f)):
                lines[f] += d["summary"]["num_statements"]
                uncov[f] += d["summary"]["missing_lines"]

    files = git(
        "ls-files", "lib", "cxx_python_rules", "python/geocal", "python/bin"
    ).split()
    # The converter and the stub tools in cxx_python_rules/nanobind run at build time only.
    files = [f for f in files if not re.match(r"cxx_python_rules/nanobind/.*\.py$", f)]
    units = sorted(
        {
            unit(f)
            for f in files
            if "_test." not in f and re.search(r"\.(cc|h|py)$|^python/bin/[^.]+$", f)
        }
    )
    unitset = set(units)

    churn: dict[str, int] = collections.Counter()
    log = git(
        "log",
        "--numstat",
        "--format=@%H",
        "swig-final..HEAD",
        "--",
        "lib",
        "cxx_python_rules",
        "python/geocal",
        "python/bin",
    )
    for block in log.split("@")[1:]:
        rows = [r.split("\t") for r in block.splitlines()[1:] if r.count("\t") == 2]
        if len(rows) > MECHANICAL:
            continue
        for a, b, f in rows:
            if a == "-" or "_test." in f or "=>" in f:
                continue
            if unit(f) in unitset:
                churn[unit(f)] += int(a) + int(b)

    found: dict[str, int] = collections.Counter()
    text = "".join(pathlib.Path(REPO, "claude_notes", d).read_text() for d in DOCS)
    words = collections.Counter(re.findall(r"[A-Za-z_][A-Za-z0-9_]+", text))
    for u in units:
        stem = os.path.basename(u).replace(".py", "")
        # The documents name a file (rsm_grid.cc) or its class (RsmGrid).
        camel = "".join(w.capitalize() for w in stem.split("_"))
        n = words.get(stem, 0) + (words.get(camel, 0) if camel != stem else 0)
        if len(stem) > 4 and n:
            found[u] = n

    eco = os.path.join(os.path.dirname(REPO), "ecostress-level1", "lib")
    down = set()
    if os.path.isdir(eco):
        inc = set()
        for f in glob.glob(eco + "/*.cc") + glob.glob(eco + "/*.h"):
            inc |= set(
                re.findall(
                    r'#include\s+"([a-z0-9_]+)\.h"',
                    pathlib.Path(f).read_text(errors="replace"),
                )
            )
        down = {u for u in units if os.path.basename(u) in inc}

    rows = []
    for u in units:
        s = uncov[u] + churn[u] / 4 + 15 * min(found[u], 6)
        if u in down:
            s *= 1.5
        rows.append((s, u))
    rows.sort(reverse=True)
    print("| # | File | Lines | Uncovered | Churn | Found | Downstream | Score |")
    print("|---|---|---|---|---|---|---|---|")
    for i, (s, u) in enumerate(rows):
        if s <= 0:
            break
        d = "yes" if u in down else ""
        print(
            f"| {i + 1} | `{u}` | {lines[u]} | {uncov[u]} | {churn[u]} | {found[u]} | {d} | {s:.0f} |"
        )


if __name__ == "__main__":
    main()
