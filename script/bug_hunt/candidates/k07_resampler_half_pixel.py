"""Candidate K7: the Resampler's two rules for a point on a pixel edge.

Run: py.sh python candidates/k07_resampler_half_pixel.py

The constructor places a point with std::rint (half to even,
resampler.cc:825); determine_range, which says what part of a swath falls in
a MapInfo (so the rest can be skipped), tests -0.5 < index < n - 0.5 (:978).
A 10 x 10 map of exact 1 degree pixels, and a 4 x 4 swath whose columns are
at x index -3.5, -2.5, -1.5 and -0.5: only the last column touches the map,
exactly on its left edge. Printed: where the Resampler puts the swath's data
(Exactly_match_mi) and the range determine_range gives for the same input.
Then the same at the right edge (x index 9.5 on, and with 9 pixels 8.5 on).
"""

import geocal
import numpy as np


def run(nx, lon0):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 0.0, 10.0, float(nx), 0.0, nx, 10)
    lon = np.tile(lon0 + np.arange(4.0), (4, 1))
    lat = np.tile((8.5 - np.arange(4.0))[:, None], (1, 4))
    xi = [mi.coordinate_to_index(v, 8.5)[0] for v in lon[0]]
    r = geocal.Resampler(lon, lat, mi, 1, True)
    data = 100.0 + np.arange(16.0).reshape(4, 4)
    out = r.resample_field(data, 1.0, False, -1.0)
    filled = np.argwhere(out != -1.0)
    ls, le, ss, se = geocal.Resampler.determine_range(lon, lat, mi, 1)
    print(f"map {nx} x 10, swath x indexes {xi}")
    print(
        f"  Resampler: empty_resample {r.empty_resample()}, map pixels filled"
        f" {len(filled)}: lines {sorted(set(filled[:, 0].tolist()))},"
        f" samples {sorted(set(filled[:, 1].tolist()))}"
    )
    print(
        f"  determine_range: lines {ls}..{le}, samples {ss}..{se}"
        f"  ({'empty: nothing of the swath is in the map' if le < ls else 'not empty'})"
    )


run(10, -3.0)
run(10, 10.0)
run(9, 9.0)
