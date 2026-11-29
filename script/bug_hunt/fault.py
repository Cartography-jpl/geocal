"""Step F9.1: system calls that fail under the existing C++ tests.

Usage: py.sh python fault.py [suite ...]             (all suites by default)
       python fault.py --report DIR [--all]

strace makes one system call on one file fail, with no change to the code.
Each suite first runs once under strace to list the files it writes (in its
scratch directory) and the test data files it reads, with the number of
calls of each kind on each file. Then it runs again once per experiment:

  a written file:  the first, a middle and the last write fail (ENOSPC), the
                   first write fails (EIO), the open fails (EACCES, EMFILE),
                   the close fails (EIO), and where the file is used that
                   way a pwrite64, ftruncate, fsync, rename or mmap fails
  a file read:     the open fails (EMFILE), the first and a middle read fail
                   (EIO), and a pread64 or mmap where used

At most BH_FILES (8) written and BH_RFILES (4) read files per suite. The
right result is an exception that names the file. A line per experiment in
$BH_WORK/fault/SUITE.jsonl:

  EXC        an exception reached the test (the text is kept)
  CHECKFAIL  the test failed on its checks with no exception: the library
             went on with a file that isn't what it should be
  PASS       the suite passed although the call failed: the error was
             dropped (by the library under geocal, by geocal, or the test
             doesn't look at the file)
  CRASH      a signal or an abort
  HANG       over the time limit
  NOTHIT     the call wasn't reached this time

CHECKFAIL, PASS, CRASH and HANG are for reading. BH_BUILD is the build
directory (default build-pixi), BH_JOBS the number of suites at a time (4).
"""

import concurrent.futures as cf
import glob
import json
import os
import re
import shutil
import subprocess
import sys

STRACE = "/usr/bin/strace"
CALLS = (
    "openat,write,pwrite64,writev,read,pread64,rename,renameat,renameat2,"
    "mmap,ftruncate,fsync,fdatasync,close"
)
NFILES = int(os.environ.get("BH_FILES", "8"))
NRFILES = int(os.environ.get("BH_RFILES", "4"))
JOBS = int(os.environ.get("BH_JOBS", "4"))


def paths():
    root = os.environ["GEOCAL_BUILD_ROOT"]
    build = os.environ.get("BH_BUILD", root + "/build-pixi")
    out = os.environ["BH_WORK"] + "/fault"
    return build, out, os.environ["BH_REPO"]


def run(suite, d, extra, limit):
    """One run of the suite under strace in directory d."""
    build, _, _ = paths()
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    cmd = [
        "timeout",
        "-k",
        "10",
        str(limit),
        STRACE,
        "-f",
        "-y",
        "--seccomp-bpf",
        "-s",
        "0",
        "-o",
        "trace.txt",
        "-e",
        "trace=" + CALLS,
        *extra,
        build + "/geocal_test_all",
        "--run_test=" + suite,
        "--color_output=no",
    ]
    env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
    p = subprocess.run(cmd, cwd=d, env=env, capture_output=True, text=True, check=False)
    return p.returncode, p.stdout + p.stderr


LINE = re.compile(r"^\d+ +(\w+)\((.*)$")
FD = re.compile(r"^(?:AT_FDCWD(?:<[^>]*>)?, )?(?:\d+<([^>]*)>|\"([^\"]*)\")")


def survey(suite, d):
    """The files of a suite: path -> {call: count}, and the open strings."""
    _, _, repo = paths()
    wr, rd, names = {}, {}, {}
    data = os.path.realpath(repo + "/unit_test_data")
    with open(d + "/trace.txt", errors="replace") as fh:
        for ln in fh:
            m = LINE.match(ln)
            if not m or "unfinished" in ln:
                continue
            call, rest = m.group(1), m.group(2)
            f = FD.match(rest)
            if not f:
                continue
            p = f.group(1) or f.group(2)
            if call == "mmap":
                mm = re.search(r", (\d+)<([^>]*)>, ", rest)
                if not mm:
                    continue
                p = mm.group(2)
            if call == "openat":
                if " = -1" in ln:
                    continue
                r = re.search(r"= \d+<([^>]*)>", ln)
                if not r:
                    continue
                names.setdefault(r.group(1), set()).add(p)
                p = r.group(1)
                call = (
                    "openat_w"
                    if re.search(r"O_WRONLY|O_RDWR|O_CREAT", ln)
                    else "openat"
                )
            if not p.startswith("/"):
                continue
            if p.startswith(d + "/") and not p.endswith("trace.txt"):
                t = wr
            elif p.startswith(data + "/"):
                t = rd
            else:
                continue
            c = t.setdefault(p, {})
            c[call] = c.get(call, 0) + 1
    # A scratch file only read is of no interest; a data file is.
    wr = {
        p: c
        for p, c in wr.items()
        if any(k in c for k in ("write", "pwrite64", "writev", "openat_w", "ftruncate"))
    }
    return wr, rd, names


def experiments(wr, rd):
    """(path, call, error, when) for one suite."""
    r = []

    def pick(files, n):
        # One file per extension first, then the rest, for variety.
        seen, a, b = set(), [], []
        for p in sorted(files):
            e = os.path.splitext(p)[1]
            (b if e in seen else a).append(p)
            seen.add(e)
        return (a + b)[:n]

    for p in pick(wr, NFILES):
        c = wr[p]
        for call in ("write", "pwrite64", "writev"):
            n = c.get(call, 0)
            if n:
                r.append((p, call, "ENOSPC", 1))
                r.append((p, call, "EIO", 1))
            if n > 2:
                r.append((p, call, "ENOSPC", n // 2 + 1))
            if n > 1:
                r.append((p, call, "ENOSPC", n))
        if c.get("openat_w"):
            r.append((p, "openat", "EACCES", 1))
            r.append((p, "openat", "EMFILE", 1))
        if c.get("close"):
            r.append((p, "close", "EIO", 1))
        for call, err in (
            ("ftruncate", "ENOSPC"),
            ("fsync", "EIO"),
            ("fdatasync", "EIO"),
            ("mmap", "ENOMEM"),
        ):
            if c.get(call):
                r.append((p, call, err, 1))
    for p in pick(rd, NRFILES):
        c = rd[p]
        r.append((p, "openat", "EMFILE", 1))
        for call in ("read", "pread64"):
            n = c.get(call, 0)
            if n:
                r.append((p, call, "EIO", 1))
            if n > 2:
                r.append((p, call, "EIO", n // 2 + 1))
        if c.get("mmap"):
            r.append((p, "mmap", "ENOMEM", 1))
    return r


def classify(rc, log, d):
    with open(d + "/trace.txt", errors="replace") as fh:
        hit = "(INJECTED)" in fh.read()
    if not hit:
        return "NOTHIT", ""
    if rc in (124, 137):
        return "HANG", ""
    m = re.search(
        r"(memory access violation[^\n]*|signal: [^\n]*|terminate called[^\n]*|"
        r"Segmentation fault|Aborted|double free[^\n]*|free\(\): [^\n]*)",
        log,
    )
    # 200 and 201 are Boost.Test's own exit statuses.
    if m or rc < 0 or 128 < rc < 200:
        return "CRASH", (m.group(1) if m else f"exit {rc}")
    if rc == 0:
        return "PASS", ""
    m = re.search(
        r"(?:fatal error|error): in \"[^\"]*\": ((?:std::|GeoCal::|boost::|unknown type|"
        r"[\w:]*[Ee]xception)[^\n]*(?:\n(?!\S*\(\d+\): )[^\n]*){0,3})",
        log,
    )
    if m or "exception thrown" in log or "unexpected exception" in log:
        return "EXC", (m.group(1) if m else "exception thrown")[:400]
    m = re.search(r"error: in [^\n]*", log)
    return "CHECKFAIL", (m.group(0) if m else log[-300:])[:400]


def suite_run(suite):
    _, out, _ = paths()
    top = f"{out}/run/{suite}"
    base = top + "/base"
    rc, log = run(suite, base, [], 600)
    res = []
    if rc != 0:
        res.append({"suite": suite, "out": "BASEFAIL", "detail": log[-300:]})
        wr, rd, names = {}, {}, {}
    else:
        wr, rd, names = survey(suite, base)
    for k, (p, call, err, when) in enumerate(experiments(wr, rd)):
        d = f"{top}/e{k}"
        # The same file in this run's directory, by its full name and by
        # the names the program opened it with.
        full = p.replace(base + "/", d + "/")
        pp = [full] + sorted(n for n in names.get(p, ()) if not n.startswith("/"))
        extra = []
        for x in pp:
            extra += ["-P", x]
        extra += ["-e", f"inject={call}:error={err}:when={when}"]
        rc, log = run(suite, d, extra, 300)
        o, detail = classify(rc, log, d)
        short = os.path.relpath(full, d) if full.startswith(d) else os.path.basename(p)
        res.append(
            {
                "suite": suite,
                "file": short,
                "kind": "write" if p in wr else "read",
                "call": call,
                "err": err,
                "when": when,
                "out": o,
                "detail": detail,
                "named": os.path.basename(p) in detail,
            }
        )
        if o in ("EXC", "NOTHIT"):
            shutil.rmtree(d, ignore_errors=True)
        else:
            with open(d + "/log.txt", "w") as fh:
                fh.write(log)
    shutil.rmtree(base, ignore_errors=True)
    with open(f"{out}/{suite}.jsonl", "w") as fh:
        fh.writelines(json.dumps(r) + "\n" for r in res)
    return suite, len(res)


def report(d):
    rows = []
    for f in sorted(glob.glob(d + "/*.jsonl")):
        with open(f) as fh:
            rows += [json.loads(x) for x in fh if x.strip()]
    cnt = {}
    for r in rows:
        k = (r.get("kind", "-"), r.get("call", "-"), r["out"])
        cnt[k] = cnt.get(k, 0) + 1
    outs = ["EXC", "CHECKFAIL", "PASS", "CRASH", "HANG", "NOTHIT", "BASEFAIL"]
    print(f"{'file':6}{'call':11}" + "".join(f"{o:>10}" for o in outs))
    for kc in sorted({k[:2] for k in cnt}):
        print(
            f"{kc[0]:6}{kc[1]:11}" + "".join(f"{cnt.get((*kc, o), 0):10}" for o in outs)
        )
    exc = [r for r in rows if r["out"] == "EXC"]
    print(
        f"\n{len(rows)} experiments in {len({r['suite'] for r in rows})} suites;"
        f" {sum(1 for r in exc if r['named'])} of {len(exc)} exceptions name the file"
    )
    show = ("CHECKFAIL", "PASS", "CRASH", "HANG", "BASEFAIL")
    if "--all" in sys.argv:
        show += ("EXC",)
    for o in show:
        print(f"\n{o}:")
        for r in rows:
            if r["out"] == o:
                print(
                    f"  {r['suite']} {r.get('file', '')} {r.get('call', '')} "
                    f"{r.get('err', '')} #{r.get('when', '')}: {r['detail'][:160]!r}"
                )


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["--report"]:
        report(a[1])
        sys.exit(0)
    _, out, repo = paths()
    os.makedirs(out, exist_ok=True)
    if not a:
        with open(repo + "/lib/test_suites.am") as fh:
            a = re.findall(r"cxx_test/(.*)\.cxxtest", fh.read())
    with cf.ThreadPoolExecutor(JOBS) as ex:
        for fut in cf.as_completed([ex.submit(suite_run, s) for s in a]):
            print(*fut.result(), flush=True)
