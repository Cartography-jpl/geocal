"""Candidate K5: the two getzvl overloads of PhaseCorrelationMatcher at the
edge of the array (phase_correlation_matcher.cc:566 and :610).

Run: py.sh python candidates/k05_getzvl_edge.py

getzvl isn't bound in python and nothing in the library calls it (only
phase_correlation_matcher_test.cc), so it can't be run from here. This
program (1) shows that python can't reach it, and (2) runs a line by line
transcription of the two overloads (the only difference: the range test,
`ilu > n` in the std::vector overload, `ilu >= a.rows()` in the blitz one,
the same for columns) on a 10 x 10 array of 4, the array of the C++ test,
and prints where they disagree. A transcription, not the C++ code: by
reading.
"""

import geocal
import numpy as np

m = geocal.PhaseCorrelationMatcher(32, 32)
print("getzvl reachable from python:", hasattr(m, "getzvl"))


def getzvl(a, line, sample, nw, nr, vector_overload):
    n_rows, n_cols = a.shape
    iline = int(line - 0.5)
    isamp = int(sample - 0.5)
    ill = iline - nw // 2
    jsl = isamp - nw // 2
    flu = line - iline - 0.5
    fsu = sample - isamp - 0.5
    fll = 1.0 - flu
    fsl = 1.0 - fsu
    ilu = ill + nw
    jsu = jsl + nw
    if vector_overload:
        if ill < 0 or ilu > n_rows or jsl < 0 or jsu > n_cols:
            return 0.0
    else:
        if ill < 0 or ilu >= n_rows or jsl < 0 or jsu >= n_cols:
            return 0.0
    ire = 0
    s = 0.0
    for i in range(ill, ilu):
        for j in range(jsl, jsu):
            val = a[i, j]
            if val < 0.5:
                ire += 1
            if i == ill:
                val *= fll
            if i == ilu - 1:
                val *= flu
            if j == jsl:
                val *= fsl
            if j == jsu - 1:
                val *= fsu
            s += val
    return s / ((nw - 1) * (nw - 1)) if ire <= nr else -9999.0


a = np.full((10, 10), 4.0)
print("coord (line, sample), nw 3: vector overload | blitz overload")
diff = []
for ln in np.arange(0.5, 10.5, 0.25):
    for smp in (5.5, 8.75):
        v = getzvl(a, ln, smp, 3, 0, True)
        b = getzvl(a, ln, smp, 3, 0, False)
        if v != b:
            diff.append((float(ln), smp, v, b))
for ln, smp, v, b in diff[:2] + diff[-6:]:
    print(f"  ({ln}, {smp}): {v} | {b}")
print(f"{len(diff)} of 80 coordinates differ; in all of them the window ends")
print("on the last row or column (index 9), inside the array")
