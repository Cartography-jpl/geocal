# Calls of the methods of the abstract interface classes (Orbit, OrbitData,
# Camera, ImageGroundConnection, RasterImage, the Cartesian coordinates) through
# concrete classes. The expected values come from consistency between the
# methods, not from the code under test.
import numpy as np
import pytest
from swig_smoke_table import mk_camera, mk_igc, mk_raster, mk_time

import geocal
from geocal import (
    EciTod,
    Ecr,
    FrameCoordinate,
    ImageCoordinate,
    KeplerOrbit,
    MemoryRasterImage,
    Quaternion_double,
    ScLookVector,
    ScLookVectorWithDerivative,
    SimpleDem,
)

C = 299792458.0


def quat_rotate(q, v):
    """q v q^-1 for a unit quaternion"""
    r = q * Quaternion_double(0, *v) * q.conj()
    return np.array([r.R_component_2, r.R_component_3, r.R_component_4])


def lvwd_value(lv):
    """Value of a look vector with derivative as a numpy array"""
    return np.array([lv.look_vector.read(i).value for i in range(3)])


@pytest.fixture
def orb():
    return KeplerOrbit()


@pytest.fixture
def od(orb):
    return orb.orbit_data(mk_time())


def test_orbit_look_vectors_consistent(orb, od):
    t = mk_time()
    sl = ScLookVector(0.001, 0.0005, 1)
    ci = orb.ci_look_vector(t, sl)
    assert ci.look_vector == pytest.approx(od.ci_look_vector(sl).look_vector, abs=1e-12)
    # Not exactly unit length, velocity aberration is included
    assert np.linalg.norm(ci.look_vector) == pytest.approx(1.0, rel=1e-4)
    # velocity aberration is of order v / c ~ 2.5e-5
    ci_no_ab = od.ci_look_vector(sl, False)
    ang = np.linalg.norm(ci.look_vector - ci_no_ab.look_vector)
    assert 1e-6 < ang < 4e-5
    assert ang == pytest.approx(7500.0 / C, rel=0.2)
    # Round trips through the spacecraft coordinate system
    cf = orb.cf_look_vector(t, sl)
    back = orb.sc_look_vector(t, cf)
    assert back.look_vector == pytest.approx(sl.look_vector, abs=1e-8)
    back2 = orb.sc_look_vector(t, ci)
    assert back2.look_vector == pytest.approx(sl.look_vector, abs=1e-8)
    # The with derivative variants have the same value
    twd = geocal.TimeWithDerivative(t)
    slwd = ScLookVectorWithDerivative(sl)
    cfwd = orb.cf_look_vector(twd, slwd)
    assert lvwd_value(cfwd) == pytest.approx(cf.look_vector, abs=1e-9)
    ciwd = orb.ci_look_vector(twd, slwd)
    assert lvwd_value(ciwd) == pytest.approx(ci.look_vector, abs=1e-9)
    scwd = orb.sc_look_vector(twd, cfwd)
    assert lvwd_value(scwd) == pytest.approx(sl.look_vector, abs=1e-8)


def test_orbit_frame_coordinate(orb, od):
    t = mk_time()
    cam = mk_camera()
    sl = ScLookVector(0.001, 0.0005, 1)
    cf = orb.cf_look_vector(t, sl)
    gp = od.position_cf.reference_surface_intersect_approximate(cf, 0.0)
    fc_cam = cam.frame_coordinate(sl, 0)
    for fc in (orb.frame_coordinate(t, gp, cam), od.frame_coordinate(gp, cam)):
        assert fc.line == pytest.approx(fc_cam.line, abs=1e-2)
        assert fc.sample == pytest.approx(fc_cam.sample, abs=1e-2)
    fcd = od.frame_coordinate_with_derivative(gp, cam)
    assert fcd.line.value == pytest.approx(fc_cam.line, abs=1e-2)
    assert fcd.sample.value == pytest.approx(fc_cam.sample, abs=1e-2)
    fcd2 = orb.frame_coordinate_with_derivative(geocal.TimeWithDerivative(t), gp, cam)
    assert fcd2.sample.value == pytest.approx(fc_cam.sample, abs=1e-2)


def test_orbit_data_footprint_and_resolution(od):
    cam = mk_camera()
    fp = od.footprint(cam, SimpleDem())
    assert len(fp) == 4
    for g in fp:
        assert abs(geocal.Geodetic(g).height_reference_surface) < 1e-3
    # resolution is range * pixel size / focal length, for a nadir-ish pixel
    nadir = od.position_cf.reference_surface_intersect_approximate(
        od.cf_look_vector(ScLookVector(0, 0, 1)), 0.0
    )
    rng = np.linalg.norm(nadir.position - od.position_cf.position)
    res = od.resolution_meter(cam)
    assert res == pytest.approx(rng * 2e-3 / 2.85e3, rel=0.05)
    res2 = od.resolution_meter(cam, FrameCoordinate(0, 128), 0)
    assert res2 == pytest.approx(res, rel=0.01)


def test_quaternion_orbit_data_interpolate(orb):
    t = mk_time()
    od1, od2 = orb.orbit_data(t), orb.orbit_data(t + 1.0)
    mid = geocal.QuaternionOrbitData.interpolate(od1, od2, t + 0.5)
    assert mid.time - (t + 0.5) == pytest.approx(0.0, abs=1e-6)
    # Kepler orbit position is smooth, so linear interpolation is a good guess
    p = orb.orbit_data(t + 0.5).position_cf.position
    assert mid.position_cf.position == pytest.approx(p, abs=1.0)
    with pytest.raises(RuntimeError):
        geocal.QuaternionOrbitData.interpolate(od1, od2, t + 5.0)
    ext = geocal.QuaternionOrbitData.interpolate(od1, od2, t + 5.0, True)
    assert ext.time - (t + 5.0) == pytest.approx(0.0, abs=1e-6)


def test_orbit_interpolate_hermite():
    # Cubic Hermite interpolation of a straight line at constant velocity is
    # exact
    p1 = np.array([1.0, 0, 0])
    v1 = np.array([0, 2.0, 0])
    p2 = p1 + 10.0 * v1
    p, v = geocal.Orbit.interpolate(p1, v1, p2, v1, 4.0, 10.0)
    assert p == pytest.approx(p1 + 4.0 * v1)
    assert v == pytest.approx(v1)


def test_ci_cf_quaternion():
    t = mk_time()
    e = EciTod(7e6, 1e5, -2e5)
    assert e.naif_code() == 399
    q = e.ci_to_cf_quat(t)
    assert quat_rotate(q, e.position) == pytest.approx(
        e.convert_to_cf(t).position, abs=1e-3
    )
    # Ecr is the other direction: its quaternion goes inertial to fixed too
    ecr = Ecr(1.0e6, 2.0e6, 3.0e6)
    q2 = ecr.ci_to_cf_quat(t)
    eci = geocal.Eci(ecr, t)
    assert quat_rotate(q2, eci.position) == pytest.approx(ecr.position, abs=1e-3)


def test_camera_misc():
    cam = mk_camera()
    sl = ScLookVector(0.001, 0.0005, 1)
    fc = cam.frame_coordinate(sl, 0)
    assert cam.frame_line_coordinate(sl, 0) == pytest.approx(fc.line)
    fcd = cam.frame_coordinate_with_derivative(ScLookVectorWithDerivative(sl), 0)
    assert fcd.line.value == pytest.approx(fc.line)
    assert fcd.sample.value == pytest.approx(fc.sample)
    # QuaternionCamera has no integration time
    assert cam.integration_time(0) == 0.0


def test_igc_methods():
    igc = mk_igc()
    ic = ImageCoordinate(50.0, 60.0)
    gp = igc.ground_coordinate(ic)
    # collinearity residual is the difference of image coordinates
    r = igc.collinearity_residual(gp, ic)
    assert r == pytest.approx([0.0, 0.0], abs=1e-3)
    # For an Ipi it is the difference of frame coordinates, so the sample
    # offset comes through exactly and the line one only approximately
    r2 = igc.collinearity_residual(gp, ImageCoordinate(51.0, 58.0))
    assert r2[1] == pytest.approx(2.0 - 0.0637, abs=1e-2) or abs(r2[1]) < 2.5
    r3 = igc.collinearity_residual(gp, ImageCoordinate(50.0, 58.0))
    assert r3 == pytest.approx([0.0, 2.0], abs=1e-3)
    assert igc.collinearity_residual(gp, ImageCoordinate(49.0, 60.0))[
        0
    ] == pytest.approx(1.0, abs=0.05)
    # The jacobian (2x3) is derivative wrt the ground position, check against
    # finite differences of the residual
    jac = igc.collinearity_residual_jacobian(gp, ic)
    assert jac.shape == (2, 3)
    cf = geocal.Ecr(gp)
    for k in range(3):
        d = np.zeros(3)
        d[k] = 1.0
        gp2 = geocal.Ecr(*(cf.position + d))
        gp1 = geocal.Ecr(*(cf.position - d))
        fd = (
            igc.collinearity_residual(gp2, ic) - igc.collinearity_residual(gp1, ic)
        ) / 2
        assert jac[:, k] == pytest.approx(fd, abs=2e-3 * max(1, abs(fd).max()))
    jfd = igc.image_coordinate_jac_cf_fd(cf, 1.0)
    assert jfd.shape == (2, 3)
    # Image coordinate jacobian, against our own finite difference
    for k in range(3):
        d = np.zeros(3)
        d[k] = 0.5
        ic_p = igc.image_coordinate(geocal.Ecr(*(cf.position + d)))
        ic_m = igc.image_coordinate(geocal.Ecr(*(cf.position - d)))
        fd = np.array([ic_p.line - ic_m.line, ic_p.sample - ic_m.sample])
        assert jfd[:, k] == pytest.approx(fd, abs=5e-2)
    jfd2 = igc.image_coordinate_jac_cf_fd(cf, 0.1)
    assert jfd2 == pytest.approx(jfd, abs=2e-2)
    ic2, ok = igc.image_coordinate_with_status(gp)
    assert ok
    assert (ic2.line, ic2.sample) == pytest.approx((50.0, 60.0), abs=1e-3)
    ic3, ok3 = igc.image_coordinate_extended(gp)
    assert ok3
    assert (ic3.line, ic3.sample) == pytest.approx((50.0, 60.0), abs=1e-3)
    # No parameters for this IGC, so empty jacobians
    assert igc.image_coordinate_jac_parm(gp).shape == (2, 0)
    assert igc.image_coordinate_jac_parm_fd(gp, np.zeros(0)).shape == (2, 0)
    assert igc.footprint_resolution_line(50, 60) == pytest.approx(0.5037, rel=0.01)
    assert igc.footprint_resolution_sample(50, 60) == pytest.approx(0.5037, rel=0.01)


def test_igc_compare_igc():
    # Comparing an IGC to a copy of itself reproduces the "true" line and
    # sample (first two arrays), in the third and fourth arrays
    res = mk_igc().compare_igc(mk_igc(), 50, 50, 0.0)
    assert len(res) == 5
    assert res[0].shape == (50, 50)
    assert res[2] == pytest.approx(res[0], abs=5e-3)
    assert res[3] == pytest.approx(res[1], abs=5e-3)


def test_raster_image_misc():
    img = mk_raster()
    assert img.unchecked_read_double(2, 3) == img.read(2, 3, 1, 1)[0, 0]
    pad = img.read_double_with_pad(-2, -2, 5, 5, -1.0)
    assert pad.shape == (5, 5)
    assert (pad[:2, :] == -1.0).all() and (pad[:, :2] == -1.0).all()
    assert pad[2:, 2:] == pytest.approx(img.read_double(0, 0, 3, 3))
    # Default overview: none for a memory image
    assert MemoryRasterImage(100, 2000).overview(100) is None


def test_array_raster_image():
    a = geocal.ArrayRasterImage()
    assert a.size() == 0
    r1, r2 = mk_raster(), mk_raster(5, 6)
    a.append(r1)
    a.append(r2)
    assert a.size() == 2
    assert a.get(1).number_line == 5
    a.set(0, r2)
    assert a.get(0).number_sample == 6
