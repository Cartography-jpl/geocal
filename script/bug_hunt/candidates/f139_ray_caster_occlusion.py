"""F139: IgcRayCaster's start guess, forward and aft looking, over ridges
steep enough to hide ground.

Run: py.sh python candidates/f139_ray_caster_occlusion.py

IgcRayCaster starts each ray's search at the distance to the intersection of
the neighbouring rays of the line before (igc_ray_caster.cc:244 to :264), and
Dem::intersect_start_length (dem.cc:76) then walks forward if that point is
above the ground and backward if below. The class comment says the guess is
above the surface because the next line's rays lie above the last line's for
a forward looking camera, and it goes through the lines backwards for an aft
looking one. The camera here looks 25 degrees forward, 25 degrees aft, and
straight down, at ridges across the track (40 m apart, 5 m or 30 m high: the
30 m ones hide ground from a ray 25 degrees off nadir). Each ray caster point
(one sub pixel, one integration step) is compared with
ImageGroundConnection.ground_coordinate of the pixel, which searches every
ray from above the highest ground (200 m, in 0.02 m steps: the connection is
made with that resolution, as the caster's intersection resolution is 0.05 m).
"""

import geocal
import numpy as np

LAT0 = -21.4822
H = 100.0


def make_igc(pitch, dem):
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    ns = 256
    cam = geocal.QuaternionCamera(
        geocal.quat_rot("y", np.radians(pitch)),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, ns / 2),
    )
    td = 7.5e-5
    tt = geocal.ConstantSpacingTimeTable(t, t + td * 256, td)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    # The reference: a 0.02 m search from 200 m (the default is a 30 m step
    # from 9000 m, too coarse for 40 m ridges).
    return geocal.IpiImageGroundConnection(
        ipi, dem, geocal.MemoryRasterImage(tt.max_line + 1, ns), "f139", 0.02, 200.0
    )


def ridge_dem(pitch, amp):
    flat = make_igc(pitch, geocal.SimpleDem(H))
    mi = flat.cover(geocal.cib01_mapinfo(1.0))
    mi = mi.subset(-300, -300, mi.number_x_pixel + 600, mi.number_y_pixel + 600)
    g00, g01 = mi.ground_coordinate(0, 0), mi.ground_coordinate(0, 1)
    y = np.arange(mi.number_y_pixel) * (g01.latitude - g00.latitude) * 110574.0
    h = H + amp * (1 + np.cos(2 * np.pi * y / 40.0)) / 2
    dem = geocal.MemoryDem(geocal.SimpleDatum(0), mi)
    dem.set_elevation_data(np.tile(h[:, None], (1, mi.number_x_pixel)))
    return dem


for amp in (5.0, 30.0):
    for pitch in (25.0, -25.0, 0.0):
        igc = make_igc(pitch, ridge_dem(pitch, amp))
        rc = geocal.IgcRayCaster(igc, 1, 0, -1, 1, 100.0, 10e3, 0, -1, False, 0.05)
        first = None
        d = []
        while not rc.last_position:
            p = rc.next_position()
            ln = rc.current_position
            if first is None:
                first = ln
            for sm in (0, 128, 255):
                g = igc.ground_coordinate(geocal.ImageCoordinate(ln, sm))
                e = np.array(geocal.Ecr(g).position)
                d.append((np.linalg.norm(p[0, sm, 0, 0, 0, :] - e), ln, sm))
        d.sort(reverse=True)
        nbad = sum(1 for x in d if x[0] > 1.0)
        print(
            f"ridges {amp:4.0f} m, pitch {pitch:+5.0f}: first line cast {first:3d};"
            f" {len(d)} rays, {nbad} more than 1 m from ground_coordinate;"
            f" largest {d[0][0]:8.2f} m at line {d[0][1]}, sample {d[0][2]}"
            + ("   WRONG" if nbad else "")
        )
