#! /usr/bin/env python
"""Summarize the output of script/coverage.sh.

Usage: coverage_summary.py <source dir> <coverage output dir>

Writes summary.md (the tables in test_expansion_plan.md §3) and uncovered/,
one file per C++ source file with the line ranges the C++ tests don't run.

Line coverage counts distinct executable lines: gcovr counts a line once per
template instantiation, so a line is covered here if any instantiation ran.
"""

from __future__ import annotations

import json
import os
import re
import sys
from collections import defaultdict

AREAS = [
    "lib/GeoCalCore/Support",
    "lib/GeoCalCore/Interface",
    "lib/GeoCalCore/Implementation",
    "lib/CartLab",
    "lib/Mspi",
    "lib/Msp",
    "lib/Oco3",
    "cxx_python_rules/lib",
]


def line_coverage(fname: str) -> dict[str, dict[int, bool]]:
    """Map file -> {line: covered} from a gcovr JSON file."""
    res: dict[str, dict[int, bool]] = defaultdict(dict)
    with open(fname) as fh:
        d = json.load(fh)
    for f in d["files"]:
        # Files outside the source tree (compiler and library headers).
        if f["file"].startswith("/"):
            continue
        lines = res[f["file"]]
        for ln in f["lines"]:
            if ln.get("gcovr/noncode"):
                continue
            n = ln["line_number"]
            lines[n] = lines.get(n, False) or ln["count"] > 0
    return res


def functions(fname: str) -> list[tuple[str, str, int]]:
    """List of (file, demangled function name, execution count)."""
    with open(fname) as fh:
        d = json.load(fh)
    return [
        (f["file"], fn.get("demangled_name", fn["name"]), fn["execution_count"])
        for f in d["files"]
        for fn in f["functions"]
    ]


def merge(
    a: dict[str, dict[int, bool]], b: dict[str, dict[int, bool]]
) -> dict[str, dict[int, bool]]:
    res: dict[str, dict[int, bool]] = defaultdict(dict)
    for cov in (a, b):
        for f, lines in cov.items():
            for n, c in lines.items():
                res[f][n] = res[f].get(n, False) or c
    return res


def area(f: str) -> str:
    for a in AREAS:
        if f.startswith(a + "/"):
            return a
    return "other"


def totals(cov: dict[str, dict[int, bool]]) -> tuple[int, int]:
    n = sum(len(v) for v in cov.values())
    c = sum(sum(v.values()) for v in cov.values())
    return c, n


def pct(c: int, n: int) -> str:
    return f"{100.0 * c / n:.1f}%" if n else "-"


def ranges(lines: list[int]) -> str:
    """Compress sorted line numbers into "a-b, c, ..."."""
    res = []
    start = prev = None
    for n in lines:
        if start is None:
            start = prev = n
        elif n == prev + 1:
            prev = n
        else:
            res.append(f"{start}-{prev}" if start != prev else f"{start}")
            start = prev = n
    if start is not None:
        res.append(f"{start}-{prev}" if start != prev else f"{start}")
    return ", ".join(res)


SERIALIZE_RE = re.compile(
    r"^(?:void )?(?:GeoCal::)?([\w:]+(?:<.*?>)?)::(serialize|save|load)<"
)


def serialize_classes(
    funcs: list[tuple[str, str, int]],
) -> tuple[set[str], set[str]]:
    """Classes with serialize/save/load code, and those whose code ran."""
    have, ran = set(), set()
    for _, name, count in funcs:
        m = SERIALIZE_RE.match(name)
        if not m or "boost::" in m.group(1):
            continue
        cls = m.group(1)
        have.add(cls)
        if count > 0:
            ran.add(cls)
    return have, ran


# SWIG plumbing that every module repeats, left out of the binding numbers.
WRAP_SKIP = re.compile(
    r"SwigPyIterator|_wrap_(new|delete|disown)_|swigregister|swiginit|"
    r"___str__|__getstate__|__setstate__|__reduce__|_swig_|_SWIG_"
)


def binding_summary(fname: str) -> list[str]:
    funcs = [
        (f, n.split("(")[0], c)
        for f, n, c in functions(fname)
        if n.startswith("_wrap_")
    ]
    meth = [(f, n, c) for f, n, c in funcs if not WRAP_SKIP.search(n)]
    called = [x for x in meth if x[2] > 0]
    # Classes with a constructor, and those constructed (any overload).
    ctor: dict[str, bool] = {}
    for _, n, c in funcs:
        if n.startswith("_wrap_new_"):
            cls = re.sub(r"__SWIG_\d+$", "", n[len("_wrap_new_") :])
            ctor[cls] = ctor.get(cls, False) or c > 0
    mod_called = defaultdict(int)
    mods = set()
    for f, _, c in meth:
        mods.add(f)
        if c > 0:
            mod_called[f] += 1
    return [
        (
            f"* wrapped methods and functions: {len(called)} of {len(meth)} "
            f"called ({pct(len(called), len(meth))})"
        ),
        (
            f"* classes with a Python constructor: {len(ctor)}; constructed in a "
            f"test: {sum(ctor.values())}"
        ),
        (
            f"* modules with none of their own methods called: "
            f"{len(mods) - len(mod_called)} of {len(mods)}"
        ),
    ]


def program_summary(srcdir: str) -> list[str]:
    bindir = os.path.join(srcdir, "python", "bin")
    progs = sorted(
        p
        for p in os.listdir(bindir)
        if not p.endswith((".pdf", ".am")) and os.path.isfile(os.path.join(bindir, p))
    )
    text = ""
    for root, _, files in os.walk(os.path.join(srcdir, "python", "tests")):
        for f in files:
            if f.endswith(".py"):
                with open(os.path.join(root, f), errors="replace") as fh:
                    text += fh.read()
    for root, _, files in os.walk(os.path.join(srcdir, "lib")):
        for f in files:
            if f.endswith("_test.cc"):
                with open(os.path.join(root, f), errors="replace") as fh:
                    text += fh.read()
    named = [p for p in progs if re.search(r"\b" + re.escape(p) + r"\b", text)]
    never = [p for p in progs if p not in named]
    return [
        f"* {len(named)} of {len(progs)} programs in `python/bin` are named in a test",
        "* never named: " + ", ".join(f"`{p}`" for p in never),
    ]


def main() -> None:
    srcdir, outdir = sys.argv[1:3]
    out: list[str] = ["# Coverage summary", ""]
    cpp_f = os.path.join(outdir, "cpp_only.json")
    py_f = os.path.join(outdir, "py_cpp.json")
    cpp = line_coverage(cpp_f) if os.path.exists(cpp_f) else {}
    pyc = line_coverage(py_f) if os.path.exists(py_f) else {}
    both = merge(cpp, pyc)

    if cpp or pyc:
        out += [
            "## C++ library by area (distinct executable lines)",
            "",
            "| Area | Files | Files at 0% | Lines | C++ tests alone | C++ + Python |",
            "|---|---|---|---|---|---|",
        ]
        by_area: dict[str, list[str]] = defaultdict(list)
        for f in both:
            by_area[area(f)].append(f)
        for a in AREAS + ["other"]:
            fl = by_area.get(a)
            if not fl:
                continue
            ca, n = totals({f: cpp.get(f, {k: False for k in both[f]}) for f in fl})
            cb, _ = totals({f: both[f] for f in fl})
            zero = sum(1 for f in fl if not any(cpp.get(f, {}).values()))
            out.append(
                f"| `{a}` | {len(fl)} | {zero} | {n:,} | {pct(ca, n)} | {pct(cb, n)} |"
            )
        ca, n = totals({f: cpp.get(f, {k: False for k in both[f]}) for f in both})
        cb, _ = totals(both)
        zero = sum(1 for f in both if not any(cpp.get(f, {}).values()))
        out += [
            (
                f"| **Total** | **{len(both)}** | **{zero}** | **{n:,}** | "
                f"**{pct(ca, n)}** ({ca:,}) | **{pct(cb, n)}** ({cb:,}) |"
            ),
            "",
        ]

        # Lines by how well their file is covered, C++ tests alone.
        buckets = {"0%": 0, "<50%": 0, "50-80%": 0, ">=80%": 0}
        rows = []
        for f in both:
            lines = cpp.get(f, {k: False for k in both[f]})
            c, n = sum(lines.values()), len(lines)
            p = c / n if n else 1
            key = (
                "0%"
                if c == 0
                else "<50%"
                if p < 0.5
                else "50-80%"
                if p < 0.8
                else ">=80%"
            )
            buckets[key] += n
            rows.append((n - c, n, p, f))
        out += [
            "Lines by file coverage (C++ tests alone): "
            + ", ".join(f"{v:,} in files at {k}" for k, v in buckets.items()),
            "",
            "## Largest C++ gaps (C++ tests alone)",
            "",
            "| Uncovered / lines | Covered | C++ + Python | File |",
            "|---|---|---|---|",
        ]
        rows.sort(reverse=True)
        for u, n, p, f in rows[:40]:
            out.append(
                f"| {u} / {n} | {100 * p:.0f}% | "
                f"{100 * sum(both[f].values()) / n:.0f}% | `{f}` |"
            )
        out += [
            "",
            "Files at 0% (C++ tests alone): "
            + ", ".join(f"`{f}`" for u, n, p, f in rows if p == 0),
            "",
            "Files over 50 lines below 50% (C++ tests alone): "
            + ", ".join(f"`{f}`" for u, n, p, f in rows if n > 50 and p < 0.5),
            "",
        ]

        # Per file uncovered lines, for writing tests.
        udir = os.path.join(outdir, "uncovered")
        os.makedirs(udir, exist_ok=True)
        for u, n, p, f in rows:
            if u == 0:
                continue
            lines = cpp.get(f, {k: False for k in both[f]})
            miss = sorted(k for k, v in lines.items() if not v)
            miss_both = sorted(k for k, v in both[f].items() if not v)
            with open(os.path.join(udir, f.replace("/", "__") + ".txt"), "w") as fh:
                print(f"{f}: {u} of {n} lines not run by the C++ tests", file=fh)
                print(f"Not run by C++ tests: {ranges(miss)}", file=fh)
                print(f"Not run by C++ or Python tests: {ranges(miss_both)}", file=fh)

    if os.path.exists(cpp_f):
        have, ran = serialize_classes(functions(cpp_f))
        out += [
            "## Serialization (C++ tests alone)",
            "",
            (
                f"Classes with serialize/save/load code that was compiled: {len(have)}; "
                f"run by a C++ test: {len(ran)}."
            ),
            "",
            "Not run: " + ", ".join(f"`{c}`" for c in sorted(have - ran)),
            "",
        ]

    py_json = os.path.join(outdir, "py.json")
    if os.path.exists(py_json):
        with open(py_json) as fh:
            d = json.load(fh)
        t = d["totals"]
        out += [
            "## Python package `geocal`",
            "",
            (
                f"{t['percent_covered']:.1f}% ({t['covered_lines']:,} of "
                f"{t['num_statements']:,} statements)."
            ),
            "",
            "| Missed / statements | Covered | Module |",
            "|---|---|---|",
        ]
        mods = []
        for f, v in d["files"].items():
            s = v["summary"]
            mods.append(
                (s["missing_lines"], s["num_statements"], s["percent_covered"], f)
            )
        mods.sort(reverse=True)
        for m, n, p, f in mods[:30]:
            out.append(f"| {m} / {n} | {p:.0f}% | `{os.path.basename(f)}` |")
        out.append("")

    b_json = os.path.join(outdir, "bindings.json")
    if os.path.exists(b_json):
        out += (
            ["## Python bindings (Python tests)", ""] + binding_summary(b_json) + [""]
        )

    out += ["## Programs", ""] + program_summary(srcdir) + [""]
    with open(os.path.join(outdir, "summary.md"), "w") as fh:
        fh.write("\n".join(out))


if __name__ == "__main__":
    main()
