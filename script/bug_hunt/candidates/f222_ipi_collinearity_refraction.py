"""Candidate F222: IpiImageGroundConnection.collinearity_residual (and its
jacobian) leave out the refraction and the velocity aberration that
image_coordinate uses, so the residual isn't 0 where image_coordinate says
the point is.

Run: py.sh python candidates/f222_ipi_collinearity_refraction.py

Ipi::time solves with orb->sc_look_vector(t, p, ref, vabb) (ipi.cc:274),
but collinearity_residual calls orbit()->frame_coordinate(t, Gc, cam, band)
with no Refraction and no VelocityAberration (ipi_image_ground_connection.cc
:171), and collinearity_residual_jacobian the same (:187). The base class
contract (image_ground_connection.cc:124): "this should return [0, 0] if
we exactly predict the location of Ic_actual for Ground_coor".
SimultaneousBundleAdjustment minimizes this residual. IgcRollingShutter
ignores its refraction everywhere (by reading: refraction_ is only stored
and printed, igc_rolling_shutter.cc).

The residual is in frame pixels; here a frame pixel and an image pixel are
about the same size (line time matched to the ground pixel).
"""

import math

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
# Looking 30 degrees off nadir, where refraction is about 2 m
cam = geocal.QuaternionCamera(
    geocal.quat_rot("x", math.radians(30)),
    1,
    1000,
    2e-3,
    2e-3,
    700.0,
    geocal.FrameCoordinate(0, 500),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 3e-4)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
ic0 = geocal.ImageCoordinate(1000, 900)
gc0 = igc.ground_coordinate(ic0)
print(
    f"pixel size {igc.resolution_meter(ic0):.2f} m, view zenith {igc.view_angle(ic0)[0]:.2f} deg"
)


def show(label):
    gc = igc.ground_coordinate(ic0)
    ic = igc.image_coordinate(gc)
    r = igc.collinearity_residual(gc, ic)
    print(
        f"{label:12s} image_coordinate ({ic.line:.5f}, {ic.sample:.5f}) "
        f"collinearity_residual [{r[0]:.4f}, {r[1]:.4f}]"
    )


show("none")
igc.ipi.refraction = geocal.RefractionSdp(0, gc0.latitude)
show("refraction")
igc.ipi.refraction = None
igc.ipi.velocity_aberration = geocal.VelocityAberrationExact()
show("vabb exact")
print("Right answer: residual about [0, 0] in every case (as for 'none')")
