"""Candidate K49: SubCamera doesn't forward the parameters of its camera.

Run: py.sh python candidates/k49_sub_camera_parameters.py

SubCamera (camera.h, class SubCamera) forwards the look vector functions
to the full camera but not parameter, parameter_with_derivative,
parameter_mask or parameter_name (Camera's defaults: none). spice_camera.py
:157 makes one for a CTX sample subset. The contract (a wrapper that
behaves as the camera it wraps; ImageGroundConnectionCopy and the orbit
wrappers forward their parameters): the full camera's parameters, so a
bundle adjustment can fit them.

Camera parameters reach a bundle adjustment by igccol.add_object(cam) on
the IgcArray (a WithParameterNested). Printed: the parameter names of a
QuaternionCamera with fit_focal_length set and of a SubCamera of it; then
for an IgcArray over an Ipi connection with the SubCamera, after
add_object(sub) and after add_object(sub.full_camera): the parameter
names and image_coordinate_jac_parm (control: the connection over the
QuaternionCamera itself).
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")


def new_cams():
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, 128),
    )
    cam.fit_focal_length = True
    return cam, geocal.SubCamera(cam, 0, 28, 1, 200)


cam, sub = new_cams()
for name, c in (("QuaternionCamera", cam), ("SubCamera", sub)):
    print(
        f"{name}: parameter_name_subset {list(c.parameter_name_subset)},"
        f" parameter_subset {np.array(c.parameter_subset)}"
    )

tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
for what in ("cam (control: no SubCamera)", "sub", "sub.full_camera"):
    cam, sub = new_cams()  # fresh ones: gradients stay on a camera
    c = cam if what.startswith("cam") else sub
    ipi = geocal.Ipi(geocal.KeplerOrbit(), c, 0, tt.min_time, tt.max_time, tt)
    igc = geocal.IpiImageGroundConnection(
        ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, c.number_sample(0))
    )
    igccol = geocal.IgcArray([igc], False)  # a shared camera: not independent
    igccol.add_object({"sub": sub}.get(what, cam))
    igccol.add_identity_gradient()
    gp = igc.ground_coordinate(geocal.ImageCoordinate(100, 50))
    jac = np.array(igccol.image_coordinate_jac_parm(0, gp))
    print(
        f"IgcArray, add_object({what}): parameter_name_subset"
        f" {list(igccol.parameter_name_subset)}; jac_parm {np.round(jac, 4).tolist()}"
    )
