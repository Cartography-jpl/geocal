"""Candidate K4: QuickBirdTimeTable.time refuses lines inside the first pixel.

Run: py.sh python candidates/k04_quickbird_time_first_pixel.py

Pixel 0 of an image covers lines -0.5 to 0.5. QuickBirdTimeTable::time checks
min_line <= line < max_line + 0.5 (quickbird_time_table.cc:144), so line -0.3
is refused, where ConstantSpacingTimeTable answers lines down to min_line - 1.
Printed: time() for lines round both ends, for both classes built with the
same first line time and line spacing, and the round trip through
image_coordinate().
"""

import os

import geocal

fname = (
    os.environ["BH_REPO"]
    + "/unit_test_data/06JAN06033849-P1BS-005545519120_01_P001.IMD"
)
qb = geocal.QuickBirdTimeTable(fname)
t0 = qb.min_time
dt = (qb.max_time - qb.min_time) / (qb.max_line - qb.min_line)
cs = geocal.ConstantSpacingTimeTable(t0, qb.max_time, dt)
print(
    f"QuickBird: min_line {qb.min_line} max_line {qb.max_line} (the image has"
    f" 29224 lines, 0 to 29223); line spacing {dt * 1e6:.3f} us"
)
print(f"ConstantSpacing: min_line {cs.min_line} max_line {cs.max_line}")


def tm(tt, line):
    try:
        t, _ = tt.time(geocal.ImageCoordinate(line, 10))
        return f"{(t - t0) / dt:10.3f}"
    except RuntimeError:
        return "   refused"


def ic(tt, tline):
    try:
        return f"{tt.image_coordinate(t0 + tline * dt, geocal.FrameCoordinate(0, 10)).line:10.3f}"
    except RuntimeError:
        return "   refused"


m = qb.max_line
print(
    "line        time()/dt: QuickBird  ConstantSpacing | image_coordinate() of that time"
)
for line in (
    -0.5,
    -0.3,
    -1e-9,
    0.0,
    0.3,
    m - 1.0,
    m - 0.7,
    m - 0.5,
    m - 1e-6,
    m,
    m + 0.3,
    m + 0.5,
):
    print(
        f"{line:12.4f}       {tm(qb, line)}  {tm(cs, line)}     | {ic(qb, line)}  {ic(cs, line)}"
    )
