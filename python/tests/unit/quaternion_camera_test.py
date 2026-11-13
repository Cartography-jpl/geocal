import pytest

from geocal import FrameCoordinate, QuaternionCamera, Quaternion_double


def mk_camera(nsamp=256):
    return QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        1,
        nsamp,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, nsamp / 2),
    )


# principal_point_with_derivative(band) used to return garbage (the .i file
# declared it as returning a FrameCoordinate, not a
# FrameCoordinateWithDerivative)
def test_quaternion_camera_principal_point_with_derivative():
    cam = mk_camera()
    pp = cam.principal_point_with_derivative(0)
    assert pp.sample.value == pytest.approx(128.0)
    assert pp.line.value == pytest.approx(cam.principal_point(0).line)
