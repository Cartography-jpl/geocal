"""Candidate K25: four boundaries no test reaches.

Run: py.sh python candidates/k25_untested_boundaries.py

(a) MeasuredTimeTable of two times: time() and image_coordinate() over its
whole range, padded ends included (time_table.cc:296, :351), against the
straight line through the two times.
(b) MapInfo.change_to_geodetic360 with the left edge at exactly 0, below 0,
and a map across the date line: where a known longitude lands.
(c) Ipi's Max_frame_extend (ipi.cc:346): which samples outside the camera
are accepted, for an extension of 10.
(d) CameraRadialDistortion beyond its maximum radius, where the distortion
is clamped (camera_radial_distortion.cc:135): frame coordinate -> look
vector -> frame coordinate, inside and outside the detector.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
print("(a) MeasuredTimeTable([t, t + 2 s]); expect time = 2 * line, and line back")
tt = geocal.MeasuredTimeTable(geocal.Vector_Time([t, t + 2.0]))
print(
    f"   min_line {tt.min_line} max_line {tt.max_line} min_time {tt.min_time - t:+.1f} max_time {tt.max_time - t:+.1f}"
)
for ln in (-1.0, -0.5, 0.0, 0.5, 1.0, 1.5, 2.0):
    tm, _ = tt.time(geocal.ImageCoordinate(ln, 3))
    back = tt.image_coordinate(tm, geocal.FrameCoordinate(0, 3)).line
    print(
        f"   line {ln:+.1f}: time {tm - t:+.4f} (expect {2 * ln:+.4f}), back to line {back:+.4f}"
    )

print("(b) change_to_geodetic360: x index of a longitude before and after")
for ulc, lrc, lon in (
    (0.0, 20.0, 5.0),
    (-10.0, 10.0, 5.0),
    (-10.0, 10.0, -5.0),
    (170.0, 190.0, -175.0),
    (-190.0, -170.0, 175.0),
):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), ulc, 10.0, lrc, 0.0, 20, 10)
    gc = geocal.Geodetic(5.0, lon)
    x0 = mi.coordinate(gc)[0]
    try:
        mi.change_to_geodetic360()
    except RuntimeError as e:
        # Since fix plan 2 P4 (finding 101, D7c) a map across 0 raises.
        print(f"   map {ulc:+6.0f}..{lrc:+6.0f}: raises ({str(e).splitlines()[0]})")
        continue
    x1 = mi.coordinate(gc)[0]
    print(
        f"   map {ulc:+6.0f}..{lrc:+6.0f}, longitude {lon:+6.0f}: x index {x0:8.2f} -> {x1:8.2f}"
        f"   (map is 0..19; new left edge {mi.ulc_x:.0f})"
    )

print("(c) Ipi with Max_frame_extend 10, camera of 256 samples")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
orb = geocal.KeplerOrbit(t - 10, t + 10)
ctt = geocal.ConstantSpacingTimeTable(t, t + 1e-3 * 255, 1e-3)
ipi = geocal.Ipi(
    orb, cam, 0, ctt.min_time, ctt.max_time, ctt, None, None, 5.0, 30.0, 1e-6, 10.0
)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(256, 256)
)
res = []
for smp in (-10.5, -9.5, -0.6, 0.0, 255.0, 255.6, 264.5, 265.5, 266.5):
    gc = igc.ground_coordinate(geocal.ImageCoordinate(100, smp))
    _, _, ok = ipi.time(gc)
    res.append(f"{smp}:{'yes' if ok else 'no'}")
print("   sample:accepted ", "  ".join(res))
print("   (the detector is samples -0.5 to 255.5; the code accepts -10 to 256 + 10)")

print("(d) CameraRadialDistortion, 2048 x 2048, k = [0, 1e-4, 0] (2.1% at the corner)")
crd = geocal.CameraRadialDistortion(
    geocal.Quaternion_double(1, 0, 0, 0),
    np.array([0, 1e-4, 0]),
    2048,
    2048,
    0.01,
    0.01,
    100.0,
    geocal.FrameCoordinate(1024, 1024),
)
prev = None
for d in (1024.0, 100.0, 1.0, 0.0, -1.0, -100.0, -1000.0, -5000.0):
    fc = geocal.FrameCoordinate(d, d)
    lv = crd.sc_look_vector(fc, 0)
    back = crd.frame_coordinate(lv, 0)
    ang = np.degrees(
        np.arctan2(np.hypot(lv.look_vector[0], lv.look_vector[1]), lv.look_vector[2])
    )
    print(
        f"   frame ({d:8.1f}, {d:8.1f}): off axis {ang:9.5f} deg; round trip error"
        f" {back.line - d:+.2e}, {back.sample - d:+.2e} pixel"
    )
