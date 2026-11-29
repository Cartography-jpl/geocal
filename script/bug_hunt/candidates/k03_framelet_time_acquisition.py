"""Candidate K3: ConstantSpacingFrameletTimeTable.time_acquisition and the
half line that time() adds.

Run: py.sh python candidates/k03_framelet_time_acquisition.py

time() puts image line L in framelet floor((L + 0.5) / framelet_size);
time_acquisition() (time_table.cc:423) uses floor(L / framelet_size). The
contract of time_acquisition is "the framelet times surrounding the given
time", smaller line first. Printed for lines round a framelet border, in
units of the time spacing from the first framelet: the framelet time() gives,
T1 and T2 of time_acquisition, and whether T1 <= T <= T2.
"""

import geocal

FS, DT = 10, 40.8e-3
t0 = geocal.Time.parse_time("2015-02-03T10:00:00Z")
tt = geocal.ConstantSpacingFrameletTimeTable(t0, t0 + 100 * DT, FS, DT)
print("image line   T/dt    time(): framelet, frame line   T1/dt  T2/dt  surrounds T")
nbad = 0
for line in (395.0, 399.0, 399.4, 399.5, 399.6, 399.99, 400.0, 400.4, 404.0):
    # A time and frame line 0 that image_coordinate maps to this image line.
    t = t0 + line / FS * DT
    ic = tt.image_coordinate(t, geocal.FrameCoordinate(0, 5))
    tf, fc = tt.time(ic)
    t1, t2 = tt.time_acquisition(t, geocal.FrameCoordinate(0, 5))
    ok = t1 - 1e-9 <= t <= t2 + 1e-9
    nbad += not ok
    print(
        f"{ic.line:9.2f}  {(t - t0) / DT:7.3f}   {(tf - t0) / DT:8.3f}  {fc.line:8.2f}"
        f"        {(t1 - t0) / DT:7.3f} {(t2 - t0) / DT:6.3f}  {ok}"
    )
print("times not surrounded by (T1, T2):", nbad)
print("The same image line reached with a frame line of -0.4 at a framelet time:")
tk = t0 + 40 * DT
t1, t2 = tt.time_acquisition(tk, geocal.FrameCoordinate(-0.4, 5))
print(
    f"  T/dt=40, frame line -0.4: T1/dt={(t1 - t0) / DT:.3f} T2/dt={(t2 - t0) / DT:.3f}"
)
t1, t2 = tt.time_acquisition(tk, geocal.FrameCoordinate(0.0, 5))
print(
    f"  T/dt=40, frame line  0.0: T1/dt={(t1 - t0) / DT:.3f} T2/dt={(t2 - t0) / DT:.3f}"
)
