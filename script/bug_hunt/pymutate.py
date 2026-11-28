"""Step F10.5 for python/geocal: mutation testing of a sample.

Usage: python pymutate.py COPY COV.json OUT.tsv N FILE...   (inside the pixi env,
                                                             set up as for pytest)

COPY is a directory holding a copy of python/geocal (never the source
tree); it is put first on PYTHONPATH, so the tests of the source tree run
against the copy. COV.json is the coverage.py report of the python tests
(coverage/py.json of the coverage build): only lines a test runs are
changed, an unrun line would survive without saying anything new. For
each FILE (geocal/NAME.py), N such lines are picked with a fixed seed and
changed one at a time: a comparison turned, + and - swapped, `and` and
`or` swapped, True and False swapped, 0.5 made 0.0, an added or
subtracted 1 made 2. The python tests then run, stopping at the first
failure. A line of OUT.tsv per change: file, line, the change, the line,
and KILLED with the first failing test, SURVIVED or TIMEOUT. With N = 0
and no FILE only the unchanged copy is tested (it has to pass).
"""

import json
import os
import random
import re
import subprocess
import sys

copy, cov, out, n = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
files = sys.argv[5:]
repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RULES = [
    (re.compile(r" <= "), " < "),
    (re.compile(r" >= "), " > "),
    (re.compile(r" < "), " <= "),
    (re.compile(r" > "), " >= "),
    (re.compile(r" == "), " != "),
    (re.compile(r" != "), " == "),
    (re.compile(r" and "), " or "),
    (re.compile(r" or "), " and "),
    (re.compile(r"(?<=[\w)\]]) \+ (?=[\w(])"), " - "),
    (re.compile(r"(?<=[\w)\]]) - (?=[\w(])"), " + "),
    (re.compile(r"\bTrue\b"), "False"),
    (re.compile(r"\bFalse\b"), "True"),
    (re.compile(r"\b0\.5\b"), "0.0"),
    (re.compile(r"(?<=[+-] )1\b(?!\.)"), "2"),
]
SKIP = re.compile(
    r"^\s*(#|import |from |def |class |raise |print\(|logger\.|@|assert )"
)


def candidates(text, executed):
    r = []
    for i, ln in enumerate(text.splitlines()):
        code = ln.split("#")[0]
        if i + 1 not in executed or SKIP.match(ln) or '"' in code or "'" in code:
            continue
        for k, (pat, rep) in enumerate(RULES):
            m = pat.search(code)
            if m:
                r.append((i, k, m.start(), m.end(), rep))
    return r


def run_tests():
    """The python tests against the copy: (result, first failing test)."""
    env = dict(os.environ, PYTHONPATH=copy + ":" + os.environ.get("PYTHONPATH", ""))
    tmp = os.path.join(copy, "tmp")
    cmd = (
        "timeout -k 20 2400 pytest -p no:cacheprovider -p no:randomly -x -q "
        f"-n {os.environ.get('BH_JOBS', '6')} --basetemp={tmp} {repo}/python/tests"
    )
    p = subprocess.run(
        cmd, shell=True, cwd=copy, env=env, capture_output=True, text=True, check=False
    )
    with open(os.path.join(copy, "last.log"), "w") as fh:
        fh.write(p.stdout + p.stderr)
    if p.returncode in (124, 137):
        return "TIMEOUT"
    if p.returncode == 0:
        return "SURVIVED"
    m = re.search(r"^(?:FAILED|ERROR) (\S+)", p.stdout, re.MULTILINE)
    return "KILLED " + (m.group(1).replace(repo + "/python/tests/", "") if m else "?")


with open(cov) as fh:
    covered = json.load(fh)["files"]
if not files:
    print(run_tests())
    sys.exit(0)
rng = random.Random(20261128)
with open(out, "a") as log:
    for f in files:
        p = os.path.join(copy, f)
        with open(p) as fh:
            orig = fh.read()
        with open(os.path.join(repo, "python", f)) as fh:
            if fh.read() != orig:
                sys.exit(f"{p} is not the same as the source file")
        cands = candidates(orig, set(covered[f]["executed_lines"]))
        rng.shuffle(cands)
        seen, pick = set(), []
        for c in cands:  # one change per line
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
                res = run_tests()
            finally:
                with open(p, "w") as fh:
                    fh.write(orig)
            log.write(
                f"{f}\t{i + 1}\t{old[a:b].strip()} -> {rep.strip()}\t{old.strip()[:110]}\t{res}\n"
            )
            log.flush()
print("done")
