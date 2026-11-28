"""Step F10.5: mutation testing of a sample of the C++ library.

Usage: python mutate.py SRC BUILD OUT.tsv N FILE...      (inside the build's pixi env)

SRC is a scratch worktree (never the main tree), BUILD its own build
directory, already built with geocal_test_all. For each FILE (a path under
SRC), N lines are picked with a fixed seed among those where a small change
can be made: a comparison turned (< to <=, > to >=, == to !=, and back), a
+ or - swapped, && and || swapped, a constant changed (0.5 to 0.0, 1 to 2
in an index or offset). One change at a time: the file is changed, the
library and the test program are built, `make check` is run, the file is
put back. A line of OUT.tsv per change: file, line, the change, and
KILLED (a test failed), SURVIVED (all tests passed: nothing pins the
behaviour of that line down), NOBUILD (it didn't compile) or TIMEOUT.
The survivors are the list to read.
"""

import os
import random
import re
import subprocess
import sys

src, build, out, n = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
files = sys.argv[5:]
RULES = [
    (re.compile(r"(?<![<>=!-])<=(?!=)"), "<"),
    (re.compile(r"(?<![<>=!-])>=(?!=)"), ">"),
    (re.compile(r"(?<![<>=!\-\w:,(] )(?<![<\w:,(])<(?![<=\w:>])"), "<="),
    (re.compile(r"(?<![<>=!\-])(?<=\s)>(?=\s)(?![>=])"), ">="),
    (re.compile(r"=="), "!="),
    (re.compile(r"!="), "=="),
    (re.compile(r"&&"), "||"),
    (re.compile(r"\|\|"), "&&"),
    (re.compile(r"(?<=[\w)\]]) \+ (?=[\w(])"), " - "),
    (re.compile(r"(?<=[\w)\]]) - (?=[\w(])"), " + "),
    (re.compile(r"\b0\.5\b"), "0.0"),
    (re.compile(r"(?<=[+-] )1\b(?!\.)"), "2"),
]


def candidates(text):
    r = []
    for i, ln in enumerate(text.splitlines()):
        s = ln.strip()
        if (
            s.startswith(("//", "#", "*", "/*"))
            or "Exception" in ln
            or "<<" in ln
            or "range_check" in ln
            or "template" in ln
            or "#include" in ln
            or "for(" in ln
            and "size_t" in ln
        ):
            continue
        code = ln.split("//")[0]
        if '"' in code:
            continue
        for k, (pat, rep) in enumerate(RULES):
            m = pat.search(code)
            if m:
                r.append((i, k, m.start(), m.end(), rep))
    return r


def sh(cmd, timeout):
    try:
        # timeout(1) kills the whole process group, so a test a change
        # sends into an endless loop doesn't outlive its make.
        p = subprocess.run(
            f"timeout -k 20 {timeout} sh -c '{cmd}'",
            shell=True,
            cwd=build,
            capture_output=True,
            text=True,
            timeout=timeout + 60,
            check=False,
        )
        return "TIMEOUT" if p.returncode in (124, 137) else p.returncode
    except subprocess.TimeoutExpired:
        return "TIMEOUT"


rng = random.Random(20261128)
with open(out, "a") as log:
    for f in files:
        p = os.path.join(src, f)
        with open(p) as fh:
            orig = fh.read()
        cands = candidates(orig)
        rng.shuffle(cands)
        # one change per line
        seen, pick = set(), []
        for c in cands:
            if c[0] not in seen:
                seen.add(c[0])
                pick.append(c)
            if len(pick) >= n:
                break
        for i, _, a, b, rep in pick:
            lines = orig.split("\n")
            old = lines[i]
            lines[i] = old[:a] + rep + old[b:]
            try:
                with open(p, "w") as fh:
                    fh.write("\n".join(lines))
                if (
                    sh("make -j 12 all > mut_build.log 2>&1", 1200) != 0
                    or sh("make -j 12 geocal_test_all >> mut_build.log 2>&1", 1200) != 0
                ):
                    res = "NOBUILD"
                else:
                    rc = sh("make -j 12 check > mut_check.log 2>&1", 900)
                    res = (
                        "TIMEOUT"
                        if rc == "TIMEOUT"
                        else ("SURVIVED" if rc == 0 else "KILLED")
                    )
                    if res == "KILLED":
                        with open(os.path.join(build, "mut_check.log")) as fh:
                            failed = re.findall(
                                r"^FAIL: (\S+)", fh.read(), re.MULTILINE
                            )
                        res += " " + ",".join(sorted(set(failed))[:4])
            finally:
                with open(p, "w") as fh:
                    fh.write(orig)
            log.write(
                f"{f}\t{i + 1}\t{old[a:b]} -> {rep}\t{old.strip()[:110]}\t{res}\n"
            )
            log.flush()
        # leave the tree built from the original for the next file
    sh(
        "make -j 12 all > mut_build.log 2>&1 && make -j 12 geocal_test_all >> mut_build.log 2>&1",
        2400,
    )
print("done")
