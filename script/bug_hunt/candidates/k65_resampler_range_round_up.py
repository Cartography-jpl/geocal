"""Candidate K65: Resampler.determine_range rounds an inclusive end up.

Run: py.sh python candidates/k65_resampler_range_round_up.py

range_in_mi (resampler.cc:930) finds the last subpixel row and column
inside the MapInfo (inclusive), then rounds them up to a multiple of
Num_sub_pixel (resampler.cc:1002). The caller then takes
x[ls : le + nsub] (python/tests/unit/resampler_test.py:229), so when the
last row inside is the second subpixel of a pixel, le is the start of the
next pixel and one whole pixel past the data is included. The question is
whether that changes anything.

Shown: a 2 subpixel swath whose last subpixel row inside the map is odd,
and one where it is even; the range returned, the slice the caller takes,
and the resample of that slice against the resample of the tight slice
(last pixel inside only). Right answer: the same resample.
"""

import geocal
import numpy as np

nsub = 2
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.2, 10.8, 20, 20)
for y0 in (10.78, 10.7815):
    jj, ii = np.meshgrid(np.arange(60 * nsub), np.arange(60 * nsub))
    x = 10.05 + (jj + 0.5) / nsub * 0.003
    y = y0 + (ii + 0.5) / nsub * 0.003
    y = y[::-1].copy()  # north to south
    ls, le, ss, se = geocal.Resampler.determine_range(x, y, mi, nsub)
    inside = np.nonzero(
        ((y - 11.0) / -0.01 - 0.5 > -0.5) & ((y - 11.0) / -0.01 - 0.5 < 19.5)
    )[0]
    last = inside.max()
    tight = (last // nsub) * nsub
    d = ((np.arange(60)[:, None] * 37 + np.arange(60)[None, :] * 101) % 997).astype(
        float
    ) + 0.25

    def res(lend: int, x=x, y=y, d=d, ls=ls, ss=ss, se=se) -> np.ndarray:
        r = geocal.Resampler(
            x[ls : lend + nsub, ss : se + nsub],
            y[ls : lend + nsub, ss : se + nsub],
            mi,
            nsub,
            True,
        )
        return r.resample_field(
            d[ls // nsub : (lend + nsub) // nsub, ss // nsub : (se + nsub) // nsub],
            1.0,
            False,
            -9999.0,
        )

    a = res(le)
    b = res(tight)
    print(
        f"last subpixel row inside {last} ({'odd' if last % 2 else 'even'}): "
        f"le = {le}, caller's rows {ls}..{le + nsub - 1}, tight rows "
        f"{ls}..{tight + nsub - 1}; resample identical: {np.array_equal(a, b)}"
    )
print("Right answer: identical (the extra pixel's subpixels are all outside)")
