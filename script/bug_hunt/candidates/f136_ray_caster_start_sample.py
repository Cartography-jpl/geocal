"""F136: RayCasterResampler with an IgcRayCaster that starts at a sample
other than 0.

Run: py.sh python candidates/f136_ray_caster_start_sample.py

IgcRayCaster takes Start_sample and Number_sample ("for larger images, it
might be more convenient to pass in start sample and number of samples to
process"), and its result is indexed from 0 for sample Start_sample.
RayCasterResampler::final_rad_step (ray_caster_resampler.cc:163, :197) reads
Input_img(i, j) with that index j, so it takes the radiance of sample j for
the ground point of sample Start_sample + j. (Lines are handled: the result
row is i + current_position.) The image here holds 10 * sample, so the
projected value at a map pixel says which sample it came from. Printed, for
map pixels along the middle of the swath: the sample the value came from, and
the sample that really sees that ground point (image_coordinate).
"""

import os
import sys

import geocal
import numpy as np

sys.path.insert(0, os.environ["BH_REPO"] + "/script/bug_hunt")
import resample_truth as rt

igc = rt.make_igc()
nl, ns = igc.number_line, igc.number_sample
img = geocal.MemoryRasterImage(nl, ns)
img.write(0, 0, np.tile(np.arange(ns) * 10, (nl, 1)).astype(np.int32))
igc.image = img
mi = igc.cover(geocal.cib01_mapinfo(1.0))

for start, num in ((0, ns), (100, 50)):
    rc = geocal.IgcRayCaster(igc, 1, 0, -1, 1, 1.0, 10e3, start, num)
    rs = geocal.RayCasterResampler(rc, mi)
    cast = np.zeros(
        (nl, rc.shape(1), rc.shape(2), rc.shape(3), rc.shape(4), 2), np.int32
    )
    rs.ray_cast_step(cast)
    for label, fn, dt in (
        ("final_rad_step", rs.final_rad_step, np.int32),
        ("final_rad_step_double", rs.final_rad_step_double, np.float64),
    ):
        rad = np.zeros((mi.number_y_pixel, mi.number_x_pixel), dt)
        cnt = np.zeros(rad.shape, np.int32)
        fn(igc.image, cast, rad, cnt)
        diff = []
        show = []
        for y, x in zip(*np.nonzero(cnt)):
            try:
                ic = igc.image_coordinate(mi.ground_coordinate(float(x), float(y)))
            except RuntimeError:
                continue  # A map pixel whose centre is just off the image
            diff.append(rad[y, x] / 10.0 - ic.sample)
            if y == mi.number_y_pixel // 2 and len(show) < 4:
                show.append(f"{rad[y, x] / 10.0:.1f}/{ic.sample:.1f}")
        diff = np.array(diff)
        print(
            f"Start_sample {start:3d}, {num:3d} samples, {label:22s}: {len(diff)} map"
            f" pixels; sample the value is from / sample that sees the point: "
            + " ".join(show)
            + f"; mean difference {diff.mean():+.1f} samples"
            + ("   WRONG" if abs(diff.mean()) > 2 else "")
        )
