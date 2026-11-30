"""Candidate K47: cf_look_vector of IpiImageGroundConnection and
OrbitDataImageGroundConnection leaves out refraction and the velocity
aberration model that ground_coordinate uses.

Run: py.sh python candidates/k47_cf_look_vector_refraction.py

ipi_image_ground_connection.h:74 and orbit_data_image_ground_connection.h:94
build the look vector with the orbit's own first order aberration and no
refraction; ground_coordinate and image_coordinate use the connection's
refraction and velocity_aberration objects. The interface documents part
of this (image_ground_connection.h:131: "these look vectors are *before*
the Refraction correction"), nothing about the aberration model.

Printed: for a camera looking 30 degrees off nadir, the distance between
the point where the cf_look_vector ray meets height 0 and
ground_coordinate_approx_height(ic, 0), with: nothing set (control),
VelocityAberrationExact, NoVelocityAberration, RefractionSdp.
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
q = geocal.quat_rot("x", geocal.deg_to_rad * 30)
cam = geocal.QuaternionCamera(
    q, 1, 256, 2e-3, 2e-3, 2.85e3, geocal.FrameCoordinate(0, 128)
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
orb = geocal.KeplerOrbit()


def gap(igc):
    w = 0.0
    for ln, smp in ((10, 10), (128, 128), (250, 245)):
        ic = geocal.ImageCoordinate(ln, smp)
        lv = igc.cf_look_vector_lv(ic)
        pos = igc.cf_look_vector_pos(ic)
        p1 = pos.reference_surface_intersect_approximate(lv, 0)
        p2 = igc.ground_coordinate_approx_height(ic, 0)
        w = max(w, geocal.distance(p1, p2))
    return w


for kind in ("Ipi", "OrbitData"):
    for name in (
        "nothing set",
        "VelocityAberrationExact",
        "NoVelocityAberration",
        "RefractionSdp",
    ):
        if kind == "Ipi":
            # a new Ipi each time: the connection's setters change the Ipi
            ipi = geocal.Ipi(orb, cam, 0, tt.min_time, tt.max_time, tt)
            igc = geocal.IpiImageGroundConnection(
                ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
            )
        else:
            igc = geocal.OrbitDataImageGroundConnection(
                orb.orbit_data(t),
                cam,
                geocal.SimpleDem(),
                geocal.MemoryRasterImage(1, 256),
            )
        if name == "VelocityAberrationExact":
            igc.velocity_aberration = geocal.VelocityAberrationExact()
        elif name == "NoVelocityAberration":
            igc.velocity_aberration = geocal.NoVelocityAberration()
        elif name == "RefractionSdp":
            igc.refraction = geocal.RefractionSdp(0.0, 0.0)
        print(
            f"{kind:9s} {name:24s}: cf_look_vector ray against ground_coordinate {gap(igc):8.3f} m"
        )
