# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P5: geometry and
# derivatives. One test per finding, written to the decided behavior; each is a
# strict xfail until the fix removes the mark (in the commit that fixes it). The
# finder's programs are in script/bug_hunt/findings and script/bug_hunt/candidates.
# Findings 38 (look vector direction, D7b) and 154 (D9) are written to the decision.
import pickle

import numpy as np
import pytest

import geocal
from geocal import (
    ArgusCamera,
    ArrayAd_double_1,
    AutoDerivativeDouble,
    FrameCoordinate,
    FrameCoordinateWithDerivative,
    GdalDem,
    GdalRasterImage,
    Geocentric,
    Geodetic,
    IgcArray,
    ImageCoordinate,
    ImageGroundConnectionCopy,
    IpiImageGroundConnection,
    KeplerOrbit,
    MapInfo,
    MemoryDem,
    OffsetImageGroundConnection,
    SimpleDatum,
    SimpleDem,
    Time,
    TimeWithDerivative,
    distance,
    read_shelve,
)


def golden_obj(unit_test_data, name):
    """A golden object (the xml in unit_test_data holds a @GEOCAL_TEST_DATA@
    place holder). Written in the test's directory, so use isolated_dir."""
    src = (unit_test_data / name).read_text()
    src = src.replace("@GEOCAL_TEST_DATA@/", str(unit_test_data) + "/")
    with open("a.xml", "w") as fh:
        fh.write(src)
    return read_shelve("a.xml")


def framelet_igc():
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        4,
        50,
        2e-3,
        2e-3,
        700.0,
        FrameCoordinate(1.5, 25),
    )
    tt = geocal.ConstantSpacingFrameletTimeTable(t, t + 1.0, 4, 1e-2)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return IpiImageGroundConnection(ipi, SimpleDem(), None), tt


def line_time_igc():
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        700.0,
        FrameCoordinate(0, 50),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return IpiImageGroundConnection(ipi, SimpleDem(), None), t


# --- 34: ArrayAd_double_1.cols reads the second extent of a rank 1 array ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 34: ArrayAd_double_1.cols returns garbage for a rank 1 array",
)
def test_f034_array_ad_1_has_no_cols():
    a = ArrayAd_double_1(np.array([1.0, 2.0]), np.zeros((2, 3)))
    assert a.rows == 2
    # Fix: only the extents of the rank are bound
    assert not hasattr(a, "cols")


# --- 36, 37: derivatives and the principal point ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 36: CameraRadialDistortion derivatives drop the distortion's gradient",
)
def test_f036_radial_distortion_derivative(isolated_dir, unit_test_data):
    c = golden_obj(unit_test_data, "golden/cxx/CameraRadialDistortion.xml")

    def lv(line, sample):
        fc = FrameCoordinateWithDerivative(
            AutoDerivativeDouble(line, 0, 2), AutoDerivativeDouble(sample, 1, 2)
        )
        d = c.sc_look_vector_with_derivative(fc, 0).direction
        return np.array([x.value for x in d]), np.array([x.gradient[1] for x in d])

    _, an = lv(0.0, 10.0)
    h = 1e-3
    fd = (lv(0.0, 10.0 + h)[0] - lv(0.0, 10.0 - h)[0]) / (2 * h)
    assert an[1] == pytest.approx(fd[1], rel=1e-4)


@pytest.mark.xfail(
    strict=True,
    reason="finding 37: ArgusCamera.frame_coordinate ignores the principal point",
)
def test_f037_argus_frame_coordinate_principal_point():
    c = ArgusCamera()
    fc = FrameCoordinate(100, 200)
    p = c.principal_point(0)
    c.principal_point(0, FrameCoordinate(p.line + 10, p.sample + 10))
    b = c.frame_coordinate(c.sc_look_vector(fc, 0), 0)
    assert b.line == pytest.approx(100, abs=1e-6)
    assert b.sample == pytest.approx(200, abs=1e-6)


# --- 38: the RPC look vector (D7b: it points from the sensor to the ground) ---


@pytest.mark.xfail(
    strict=True, reason="finding 38: RpcImageGroundConnection's look vector points up"
)
def test_f038_rpc_look_vector_points_down(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "golden/cxx/RpcImageGroundConnection.xml")
    ic = ImageCoordinate(5, 5)
    lv, pos = igc.cf_look_vector(ic)[:2]
    gc = igc.ground_coordinate(ic).convert_to_cf()
    up = np.array(gc.position) / np.linalg.norm(gc.position)
    d = np.array([lv.direction[i] for i in range(3)])
    assert np.dot(d, up) / np.linalg.norm(d) < -0.5
    # And a DEM intersection along it finds the ground point
    p = igc.dem.intersect(pos, lv, 1.0)
    assert distance(p, gc) < 5.0


# --- 39: the root tolerance of ground_coordinate(ic, height) ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 39: Rpc.ground_coordinate stops at 0.1 pixel, the comment says 0.01",
)
def test_f039_rpc_ground_coordinate_round_trip(isolated_dir, unit_test_data):
    rpc = golden_obj(unit_test_data, "golden/cxx/RpcImageGroundConnection.xml").rpc
    worst = 0.0
    for h in (0.0, 500.0, 1000.0, 1500.0):
        ic = rpc.image_coordinate(rpc.ground_coordinate(ImageCoordinate(5, 5), h))
        worst = max(worst, abs(ic.line - 5), abs(ic.sample - 5))
    assert worst < 0.01


# --- 40: IgcRollingShutter round trip ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 40a: IgcRollingShutter.image_coordinate fails for line 0 ground points",
)
def test_f040a_rolling_shutter_first_line(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "golden/cxx/IgcRollingShutter.xml")
    ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(0, 100)))
    assert ic.line == pytest.approx(0, abs=0.02)
    assert ic.sample == pytest.approx(100, abs=0.02)


@pytest.mark.xfail(
    strict=True,
    reason="finding 40b: IgcRollingShutter's time tolerance is 0.01 line time, 0.2 pixel in sample",
)
def test_f040b_rolling_shutter_sample_tolerance(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "golden/cxx/IgcRollingShutter.xml")
    for ln in (1687, 3372):
        ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(ln, 100)))
        assert ic.sample == pytest.approx(100, abs=0.02)
        assert ic.line == pytest.approx(ln, abs=0.02)


# --- 41: the default image_coordinate_jac_cf ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 41: default image_coordinate_jac_cf is a one sided 0.1 m difference",
)
def test_f041_jac_cf_against_central_difference(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "igc_refraction_glas.xml")
    cf = igc.ground_coordinate(ImageCoordinate(1024, 1024)).convert_to_cf()
    an = np.array(igc.image_coordinate_jac_cf(cf))
    fd = np.zeros((2, 3))
    for k in range(3):
        p = np.array(cf.position)
        p[k] += 10
        a = igc.image_coordinate(cf.create(p))
        p[k] -= 20
        b = igc.image_coordinate(cf.create(p))
        fd[:, k] = [(a.line - b.line) / 20, (a.sample - b.sample) / 20]
    assert np.abs((an - fd) / np.abs(fd).max()).max() < 0.02


# --- 43: six orbits drop the derivatives of orbit_data(TimeWithDerivative) ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 43: orbit_data(TimeWithDerivative) of six orbit classes has no gradient",
)
@pytest.mark.parametrize(
    "name", ["OrbitTimeShift", "OrbitScCoorOffset", "SpiceKeplerOrbit", "TleOrbit"]
)
def test_f043_orbit_data_time_derivative(isolated_dir, unit_test_data, name):
    o = golden_obj(unit_test_data, f"golden/cxx/{name}.xml")
    t = (
        Time.parse_time("2015-10-26T22:00:00Z")
        if name == "TleOrbit"
        else o.min_time + 250
    )
    od = o.orbit_data(TimeWithDerivative.time_pgs(AutoDerivativeDouble(t.pgs, 0, 1)))
    j = np.array(od.position_ci_with_derivative.jacobian)
    # d position / d time is the velocity, 7.5 km/s in low earth orbit
    assert j.size > 0
    assert 6.5e3 < np.linalg.norm(j) < 8.5e3


# --- 46: x ** 0 at 0 ---


@pytest.mark.xfail(
    strict=True, reason="finding 46: the gradient of x ** 0 at x = 0 is NaN"
)
def test_f046_pow_zero_exponent_at_zero():
    x = AutoDerivativeDouble(0.0, 0, 1)
    r = x**0
    assert r.value == 1.0
    assert r.gradient[0] == 0.0


# --- 47 and 59: callers that read latitude of a GroundCoordinate (D7a) ---
# D7a: Geocentric stays as it is (each class returns its own latitude); the
# callers that need a geodetic latitude from any GroundCoordinate convert first.


@pytest.mark.xfail(
    strict=True,
    reason="finding 59: Rpc.image_coordinate of a Geocentric point reads its geocentric latitude",
)
def test_f047_f059_rpc_image_coordinate_geocentric(isolated_dir, unit_test_data):
    rpc = golden_obj(unit_test_data, "golden/cxx/RpcImageGroundConnection.xml").rpc
    gd = rpc.ground_coordinate(ImageCoordinate(5, 5), 1000.0)
    a = rpc.image_coordinate(gd)
    b = rpc.image_coordinate(Geocentric(gd))
    assert b.line == pytest.approx(a.line, abs=1e-3)
    assert b.sample == pytest.approx(a.sample, abs=1e-3)


@pytest.mark.xfail(
    strict=True,
    reason="finding 59: RpcImageGroundConnection.image_coordinate of a Geocentric point",
)
def test_f047_f059_rpc_igc_image_coordinate_geocentric(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "golden/cxx/RpcImageGroundConnection.xml")
    gd = igc.ground_coordinate(ImageCoordinate(5, 5))
    a = igc.image_coordinate(gd)
    b = igc.image_coordinate(Geocentric(gd))
    assert b.line == pytest.approx(a.line, abs=1e-3)
    assert b.sample == pytest.approx(a.sample, abs=1e-3)


@pytest.mark.xfail(
    strict=True,
    reason="finding 59: LnLookVector.enu_to_cf of a Geocentric point reads its geocentric latitude",
)
def test_f047_f059_enu_to_cf_geocentric():
    gd = Geodetic(45.0, 10.0, 700e3)
    a = geocal.LnLookVector.enu_to_cf(gd)
    b = geocal.LnLookVector.enu_to_cf(Geocentric(gd))
    qa = np.array([a.R_component_1, a.R_component_2, a.R_component_3, a.R_component_4])
    qb = np.array([b.R_component_1, b.R_component_2, b.R_component_3, b.R_component_4])
    assert np.allclose(qa, qb, atol=1e-6)


# --- 49, 50: parameter derivatives ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 49: OffsetImageGroundConnection.parameter_with_derivative sized from the inner igc",
)
def test_f049_offset_igc_parameter_with_derivative(isolated_dir, unit_test_data):
    o = golden_obj(unit_test_data, "golden/cxx/OffsetImageGroundConnection.xml")
    assert len(o.original_image_ground_connection.parameter) == 0
    o.add_identity_gradient()
    assert np.array(o.parameter_with_derivative.jacobian).shape == (2, 2)
    o.add_identity_gradient()
    assert np.array(o.parameter_with_derivative.jacobian).shape == (2, 2)


@pytest.mark.xfail(
    strict=True,
    reason="finding 50: IgcArray.image_coordinate_jac_parm has the image's columns, not the collection's",
)
def test_f050_igc_array_jac_parm_columns(isolated_dir, unit_test_data):
    a = golden_obj(unit_test_data, "golden/cxx/IgcRollingShutter.xml")
    b = golden_obj(unit_test_data, "golden/cxx/IgcRollingShutter.xml")
    c = IgcArray([a, b])
    c.add_identity_gradient()
    gc = b.ground_coordinate(ImageCoordinate(1000, 1000)).convert_to_cf()
    n = len(c.parameter_subset)
    an = np.array(c.image_coordinate_jac_parm(1, gc))
    fd = np.array(c.image_coordinate_jac_parm_fd(1, gc, np.full(n, 1e-3)))
    assert an.shape == fd.shape == (2, n)
    # Image 1's own parameters are the second half of the collection's
    assert np.allclose(an[:, : n // 2], 0.0)
    assert np.allclose(an[:, n // 2 :], fd[:, n // 2 :], rtol=1e-2, atol=1e-6)


# --- 57, 62: DemMapInfo.height_range ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 57: DemMapInfo.height_range swaps x and y for the datum",
)
def test_f057_height_range_datum_x_y():
    mi = MapInfo(geocal.GeodeticConverter(), -120.0, 40.0, -80.0, 39.9, 4000, 10)
    d = MemoryDem(geocal.DatumGeoid96(), mi)
    ulc, lrc = mi.ground_coordinate(3000.0, 2.0), mi.ground_coordinate(3900.0, 8.0)
    u = [
        geocal.DatumGeoid96().undulation(mi.ground_coordinate(float(x), float(y)))
        for x in range(3000, 3901, 20)
        for y in (2, 5, 8)
    ]
    r = d.height_range(ulc, lrc, 0.0)
    assert min(u) - 0.5 <= r[0] <= max(u) + 0.5
    assert min(u) - 0.5 <= r[1] <= max(u) + 0.5
    assert r[1] == pytest.approx(max(u), abs=0.5)


@pytest.mark.xfail(
    strict=True,
    reason="finding 62: DemMapInfo.height_range starts its maximum at numeric_limits::min()",
)
def test_f062_height_range_below_ellipsoid(isolated_dir):
    G = GdalRasterImage
    mi = MapInfo(geocal.GeodeticConverter(), -118.0, 35.0, -117.9, 34.9, 10, 10)
    im = G("neg.tif", "GTiff", mi, 1, G.Int16)
    im.write(0, 0, np.full((10, 10), -50, dtype=np.int32))
    im.close()
    d = GdalDem("neg.tif", SimpleDatum(0.0))
    r = d.height_range(
        mi.ground_coordinate(2.0, 2.0), mi.ground_coordinate(7.0, 7.0), 0.0
    )
    assert r[0] == pytest.approx(-50.0)
    assert r[1] == pytest.approx(-50.0)


# --- 141: IpiImageGroundConnection.cf_look_vector_arr's frame line ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 141: Ipi cf_look_vector_arr takes the frame line from the loop index",
)
def test_f141_ipi_cf_look_vector_arr_framelet():
    igc, _ = framelet_igc()
    pix = 2e-3 / 700.0
    cp = ImageGroundConnectionCopy(igc)  # the per pixel path, the base class

    def angle_pixel(a, b):
        a = a / np.linalg.norm(a)
        b = b / np.linalg.norm(b)
        return np.arccos(min(1.0, float(np.dot(a, b)))) / pix

    worst = 0.0
    a = igc.cf_look_vector_arr(1, 0, 4, 1)
    b = cp.cf_look_vector_arr(1, 0, 4, 1)
    for i in range(4):
        worst = max(worst, angle_pixel(a[i, 0, 0, 0, 0, 1, :], b[i, 0, 0, 0, 0, 1, :]))
    for ln in range(4):
        a1 = igc.cf_look_vector_arr(ln, 0, 1, 1)
        b1 = cp.cf_look_vector_arr(ln, 0, 1, 1)
        worst = max(
            worst, angle_pixel(a1[0, 0, 0, 0, 0, 1, :], b1[0, 0, 0, 0, 0, 1, :])
        )
    assert worst < 0.01


# --- 144: wrappers forward sizes and time ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 144: ImageGroundConnectionCopy and Offset don't forward number_line and number_sample",
)
def test_f144_copy_and_offset_forward_sizes():
    igc, _ = line_time_igc()
    for g in (
        ImageGroundConnectionCopy(igc),
        OffsetImageGroundConnection(igc, 0.0, 0.0),
    ):
        assert g.number_line == igc.number_line
        assert g.number_sample == igc.number_sample
    assert igc.number_sample == 100  # sizes come from the camera: not 0


@pytest.mark.xfail(
    strict=True,
    reason="finding 144: OffsetImageGroundConnection doesn't forward has_time and pixel_time",
)
def test_f144_offset_forwards_time():
    igc, t = line_time_igc()
    off = OffsetImageGroundConnection(igc, 0.0, 0.0)
    assert off.has_time
    ic = ImageCoordinate(10, 5)
    assert off.pixel_time(ic) - igc.pixel_time(ic) == pytest.approx(0.0, abs=1e-9)
    assert igc.pixel_time(ic) - t == pytest.approx(0.1, abs=1e-6)


# --- 145: KeplerOrbit at the epoch ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 145: KeplerOrbit velocity is NaN where the eccentric anomaly is 0",
)
@pytest.mark.parametrize("ecc", [0.00128162, 0.0])
def test_f145_kepler_orbit_epoch_velocity(ecc):
    t = Time.parse_time("2015-02-03T10:00:00Z")
    k = KeplerOrbit(t - 100, t + 6000, t, 7086930, ecc, 98.2, 255.3, 69.0, 0.0)
    od = k.orbit_data(t)
    v = np.array(od.velocity_cf)
    assert np.all(np.isfinite(v))
    od2 = k.orbit_data(t + 1e-3)
    assert np.allclose(v, np.array(od2.velocity_cf), atol=0.1)
    # and the derivative form
    vd = k.orbit_data(TimeWithDerivative(t)).velocity_cf_with_derivative
    assert all(np.isfinite(x.value) for x in vd)


# --- 149: parse_time fractions ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 149: parse_time takes the first .ddd as a fraction of a second",
)
@pytest.mark.parametrize(
    "s,ref,add",
    [
        ("JD 2457056.5", "2015-02-03T00:00:00Z", 0.0),
        ("JD 2457056.75", "2015-02-03T06:00:00Z", 0.0),
        ("2015-02-03 10:30.5 UTC", "2015-02-03T10:30:30Z", 0.0),
    ],
)
def test_f149_parse_time_fraction(s, ref, add):
    assert Time.parse_time(s) - Time.parse_time(ref) == pytest.approx(add, abs=1e-3)


# --- 154: WithParameterShare reads the objects' masks live (D9) ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 154: WithParameterShare copies its first object's mask once",
)
def test_f154_with_parameter_share_mask_live():
    def cam():
        return geocal.QuaternionCamera(
            geocal.Quaternion_double(1, 0, 0, 0),
            10,
            10,
            1e-3,
            1e-3,
            100.0,
            FrameCoordinate(5, 5),
        )

    c1, c2 = cam(), cam()
    share = geocal.WithParameterShare()
    share.add_object(c1)
    share.add_object(c2)
    c1.fit_focal_length = False
    assert list(share.parameter_mask) == list(c1.parameter_mask)


# --- 162: check_zero_crossing assumes a constant term of 1 (also P7: 158) ---
# This test serves P5 and P7 (finding 162 is listed in both; it is fixed once).


@pytest.mark.xfail(
    strict=True,
    reason="finding 162: RsmPolynomial.check_zero_crossing assumes a constant term of 1",
)
@pytest.mark.parametrize("c0,c1", [(0.5, 0.8), (0.25, 0.5)])
def test_f162_check_zero_crossing_constant(c0, c1):
    p = geocal.RsmPolynomial(1, 0, 0, False)
    p.fitted_coefficent = np.array([c0, c1])
    xs = np.linspace(-1, 1, 2001)
    vals = np.array([p(x, 0.0, 0.0) for x in xs])
    assert p.check_zero_crossing() == bool(vals.min() < 0 < vals.max())
    # The zeros don't move when the polynomial is scaled
    q = geocal.RsmPolynomial(1, 0, 0, False)
    q.fitted_coefficent = np.array([3 * c0, 3 * c1])
    assert q.check_zero_crossing() == p.check_zero_crossing()


# --- 165: Rsm.image_coordinate_jacobian with an adjustable parameter ---


def rsm_with_adjustment(kind):
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, 128),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    igc = IpiImageGroundConnection(ipi, SimpleDem(), geocal.MemoryRasterImage(257, 256))
    rsm = geocal.Rsm(
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3), geocal.GeodeticRadianConverter()
    )
    rsm.fit(igc, 0, 1000)
    gp = igc.ground_coordinate_approx_height(ImageCoordinate(130, 120), 500)
    xyz = rsm.coordinate_converter.convert_to_coordinate(gp)
    if kind == "B":
        adj = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
        adj.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
        adj.col_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
        adj.parameter = np.array([0.5, 20.0, -10.0, 0.25, 15.0, 30.0])
    else:
        adj = geocal.RsmAdjustableParameterA(igc, rsm.rsm_id, "t")
        adj.activate_ground_rotation()
        adj.activate_image_correction()
        p = np.zeros(len(list(adj.parameter_name)))
        for i, n in enumerate(adj.parameter_name):
            if "otation" in n:
                p[i] = 1e-3
            elif n.startswith("Image") and n.endswith((" X", " Y")):
                p[i] = 0.05
        adj.parameter = p
    rsm.rsm_adjustable_parameter = adj
    return rsm, xyz


@pytest.mark.xfail(
    strict=True,
    reason="finding 165: Rsm.image_coordinate_jacobian leaves out the adjustment's derivative",
)
@pytest.mark.parametrize("kind", ["A", "B"])
def test_f165_rsm_jacobian_with_adjustment(kind):
    rsm, (X, Y, Z) = rsm_with_adjustment(kind)
    j = np.array(rsm.image_coordinate_jacobian(X, Y, Z))
    jn = np.zeros((2, 3))
    steps = (1e-7, 1e-7, 1.0)  # radians, radians, meters
    for k in range(3):
        p = [X, Y, Z]
        m = [X, Y, Z]
        p[k] += steps[k]
        m[k] -= steps[k]
        icp, _ = rsm.image_coordinate(*p)
        icm, _ = rsm.image_coordinate(*m)
        jn[0, k] = (icp.line - icm.line) / (2 * steps[k])
        jn[1, k] = (icp.sample - icm.sample) / (2 * steps[k])
    assert np.abs(j - jn).max() / np.abs(jn).max() < 1e-3


# --- 166: MapInfo.rotated_map keeps the resolution ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 166: MapInfo.rotated_map scales over a fixed box at latitude 15",
)
def test_f166_rotated_map_keeps_resolution():
    from geocal.map_info_extension import _rotated_map_gc

    lat, lon, d = 60.0, 10.0, 1e-4
    mi = MapInfo(geocal.GeodeticConverter(), lon, lat + d, lon + d, lat, 10, 10)
    mi = mi.scale(0.5 / mi.resolution_meter, 0.5 / mi.resolution_meter)
    dlat = 2000.0 / 111000.0
    gc1 = Geodetic(lat, lon)
    gc2 = Geodetic(
        lat + dlat * np.cos(np.radians(13)),
        lon + dlat * np.sin(np.radians(13)) / np.cos(np.radians(lat)),
    )
    out = _rotated_map_gc(mi, gc1, gc2).cover([gc1, gc2])
    assert out.resolution_meter == pytest.approx(0.5, rel=0.01)


# --- 167: TLE years before 2000 ---


@pytest.mark.xfail(
    strict=True, reason="finding 167: orbit_from_tle reads every TLE year as 20yy"
)
def test_f167_tle_year_1998():
    line2 = "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"
    line1 = "1 25544U 98067A   98264.51782528 -.00002182  00000-0 -11606-4 0  2927"
    orb = KeplerOrbit.orbit_from_tle(line1 + "\n" + line2)
    assert str(orb.epoch).startswith("1998-09-21")


# --- 172: IgcRollingShutter's time_table setter and the time tolerance ---


def make_rolling_shutter(tspace):
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1024,
        1024,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(512, 512),
    )
    tt = geocal.RollingShutterConstantTimeTable(t, t + 1024 * tspace, tspace)
    return geocal.IgcRollingShutter(
        KeplerOrbit(t - 100, t + 2000),
        tt,
        cam,
        SimpleDem(),
        geocal.MemoryRasterImage(1024, 1024),
        geocal.IgcRollingShutter.ROLL_LINE_DIRECTION,
        "test",
    ), t


@pytest.mark.xfail(
    strict=True,
    reason="finding 172: IgcRollingShutter's time_table setter keeps the old time tolerance",
)
def test_f172_rolling_shutter_time_table_setter():
    igc, t = make_rolling_shutter(1.0)
    igc.time_table = geocal.RollingShutterConstantTimeTable(t, t + 1024 * 1e-5, 1e-5)
    rng = np.random.default_rng(1)
    worst = 0.0
    for _ in range(20):
        ic = ImageCoordinate(rng.uniform(10, 1010), rng.uniform(10, 1010))
        ic2 = igc.image_coordinate(igc.ground_coordinate(ic))
        worst = max(worst, abs(ic2.line - ic.line), abs(ic2.sample - ic.sample))
    assert worst < 0.05
    again = pickle.loads(pickle.dumps(igc))
    ic = ImageCoordinate(500.3, 400.7)
    ic2 = again.image_coordinate(again.ground_coordinate(ic))
    assert abs(ic2.line - ic.line) < 0.05
    assert abs(ic2.sample - ic.sample) < 0.05


# --- 173: cf_look_vector of the Ipi and orbit data connections ---


def look_vector_gap(igc):
    w = 0.0
    for ln, smp in ((10, 10), (128, 128), (250, 245)):
        ic = ImageCoordinate(ln, smp)
        lv = igc.cf_look_vector_lv(ic)
        pos = igc.cf_look_vector_pos(ic)
        p1 = pos.reference_surface_intersect_approximate(lv, 0)
        p2 = igc.ground_coordinate_approx_height(ic, 0)
        w = max(w, distance(p1, p2))
    return w


@pytest.mark.xfail(
    strict=True,
    reason="finding 173: cf_look_vector leaves out the connection's velocity aberration and refraction",
)
@pytest.mark.parametrize("kind", ["Ipi", "OrbitData"])
@pytest.mark.parametrize("name", ["exact", "none", "refraction"])
def test_f173_cf_look_vector_matches_ground_coordinate(kind, name):
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.quat_rot("x", geocal.deg_to_rad * 30),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, 128),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
    orb = KeplerOrbit()
    if kind == "Ipi":
        ipi = geocal.Ipi(orb, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(
            ipi, SimpleDem(), geocal.MemoryRasterImage(257, 256)
        )
    else:
        igc = geocal.OrbitDataImageGroundConnection(
            orb.orbit_data(t), cam, SimpleDem(), geocal.MemoryRasterImage(1, 256)
        )
    if name == "exact":
        igc.velocity_aberration = geocal.VelocityAberrationExact()
    elif name == "none":
        igc.velocity_aberration = geocal.NoVelocityAberration()
    else:
        igc.refraction = geocal.RefractionSdp(0.0, 0.0)
    assert look_vector_gap(igc) < 0.05


# --- 175: SubCamera forwards its camera's parameters ---


@pytest.mark.xfail(
    strict=True, reason="finding 175: SubCamera doesn't forward the camera's parameters"
)
def test_f175_sub_camera_parameters():
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, 128),
    )
    cam.fit_focal_length = True
    sub = geocal.SubCamera(cam, 0, 28, 1, 200)
    assert list(sub.parameter_name_subset) == list(cam.parameter_name_subset)
    assert len(cam.parameter_subset) > 0
    assert np.allclose(np.array(sub.parameter_subset), np.array(cam.parameter_subset))


# --- 177: GdalDem's height unit (recommended in the plan's section 12) ---
# Take the height unit from the band's unit type when it has one, otherwise
# metres, never the horizontal unit of the projection.


def gdal_dem_file(fn, epsg, gt, unit):
    from osgeo import gdal, osr

    gdal.UseExceptions()
    ds = gdal.GetDriverByName("GTiff").Create(fn, 10, 10, 1, gdal.GDT_Float32)
    srs = osr.SpatialReference()
    srs.ImportFromEPSG(epsg)
    ds.SetProjection(srs.ExportToWkt())
    ds.SetGeoTransform(gt)
    b = ds.GetRasterBand(1)
    b.WriteArray(np.full((10, 10), 100.0, dtype=np.float32))
    if unit:
        b.SetUnitType(unit)
    ds = None
    return GdalDem(fn, SimpleDatum(0))


@pytest.mark.xfail(
    strict=True,
    reason="finding 177: GdalDem scales heights by the projection's horizontal unit",
)
@pytest.mark.parametrize("unit", ["m", ""])
def test_f177_gdal_dem_height_unit(isolated_dir, unit):
    # US foot state plane: a height of 100 with unit "m" (or none: metres) is 100 m
    d = gdal_dem_file("ft.tif", 2229, (6400000.0, 100.0, 0, 1900000.0, 0, -100.0), unit)
    assert d.elevation(5, 5) == pytest.approx(100.0)
