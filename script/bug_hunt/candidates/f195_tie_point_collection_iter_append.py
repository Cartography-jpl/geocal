"""Candidate F195: appending to a TiePointCollection while iterating over it
reads freed memory; extend(self) is that case.

Run: py.sh python candidates/f195_tie_point_collection_iter_append.py
For certainty: asan.sh python FILE (reports heap-use-after-free in
nanobind's make_iterator, from tie_point_nb.cc:169).

TiePointCollection.__iter__ (tie_point_nb.cc:169) is nb::make_iterator over
the std::vector's begin() and end(), taken once. append (push_back) can
reallocate the vector, and the iterator then walks freed memory. The
python extend (tie_point_extension.py:456) is "for tp in tparr:
self.append(tp)", so tpcol.extend(tpcol) (doubling a collection) loops
over the collection while appending to it. A python list gives the
defined answer: iteration sees the appended items, and l.extend(l)
doubles l. Here the ordinary build stops at the old end (by luck: the
freed memory still holds the old elements); the sanitizer build stops at
the first next() after a reallocation. Each case runs in a subprocess.
"""

import subprocess
import sys

CASES = {
    "iterate and append": """
import geocal
t = geocal.TiePointCollection()
for i in range(3):
    t.append(geocal.TiePoint(2))
n = 0
for tp in t:
    n += 1
    if n == 1:
        for k in range(100):
            t.append(geocal.TiePoint(2))
    if n > 200:
        break
print("items seen", n, "(a list would see 103), len", len(t))
""",
    "extend(self)": """
import geocal
t = geocal.TiePointCollection()
for i in range(3):
    t.append(geocal.TiePoint(2))
t.extend(t)
print("len after extend(self)", len(t), "(a list gives 6)")
""",
}

for name, code in CASES.items():
    r = subprocess.run(
        [sys.executable, "-c", code], check=False, capture_output=True, text=True
    )
    err = [x for x in r.stderr.splitlines() if "RDRND" not in x]
    msg = r.stdout.strip() or (err[0] if err else "")
    print(f"{name}: exit {r.returncode}: {msg[:160]}")
