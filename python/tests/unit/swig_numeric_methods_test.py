# Calls of wrapped methods of cameras, coordinate converters, orbit
# corrections and similar numeric classes that the table driven smoke test
# doesn't reach.
import numpy as np
import pytest
from swig_smoke_table import mk_camera, mk_igc, mk_time, mk_time_table

import geocal
from geocal import (
    AutoDerivativeDouble as AD,
)
from geocal import (
    FrameCoordinate,
    Geodetic,
    ImageCoordinate,
    KeplerOrbit,
    ScLookVector,
    SimpleDem,
)


# ---------------------------------------------------------------------
# QuaternionCamera
# ---------------------------------------------------------------------
def test_quaternion_camera_focal_plane():
    cam = mk_camera()
    fc = FrameCoordinate(0, 100)
    xfp, yfp = cam.fc_to_focal_plane(fc, 0)
    # Pixels are 2e-3 mm, the principal point is at sample 128, so sample 100
    # is 28 pixels to one side (units are mm)
    assert abs(yfp) == pytest.approx(28 * 2e-3, rel=1e-6)
    assert xfp == pytest.approx(0.0, abs=1e-9)
    back = cam.focal_plane_to_fc(0, xfp, yfp)
    assert (back.line, back.sample) == pytest.approx((0.0, 100.0), abs=1e-9)
    # With derivatives
    backd = cam.focal_plane_to_fc(0, AD(xfp, 0, 2), AD(yfp, 1, 2))
    assert backd.sample.value == pytest.approx(100.0)
    assert list(backd.sample.gradient)[1] == pytest.approx(-1 / 2e-3, rel=1e-6) or abs(
        backd.sample.gradient[1]
    ) == pytest.approx(1 / 2e-3, rel=1e-6)
    # DCS quaternion form
    dcs = cam.focal_plane_to_dcs(0, xfp, yfp)
    assert cam.dcs_to_focal_plane(0, dcs) == pytest.approx([xfp, yfp], abs=1e-9)
    dcsd = cam.focal_plane_to_dcs(0, AD(xfp, 0, 2), AD(yfp, 1, 2))
    assert dcsd.R_component_4.value == pytest.approx(dcs.R_component_4)


def test_quaternion_camera_dcs_look_vector():
    cam = mk_camera()
    sl = ScLookVector(0.001, 0.002, 1.0)
    d = cam.dcs_look_vector(sl)
    # The camera is aligned with the spacecraft, so the vector is the same
    assert d.look_vector == pytest.approx(sl.look_vector, rel=1e-9)
    # From a frame coordinate: the vector length is the focal length (mm)
    d2 = cam.dcs_look_vector(FrameCoordinate(0, 100), 0)
    assert np.linalg.norm(d2.look_vector) == pytest.approx(2850.0, rel=1e-3)
    # and the sample direction matches the focal plane position
    assert d2.look_vector[1] == pytest.approx(
        cam.fc_to_focal_plane(FrameCoordinate(0, 100), 0)[1]
    )


# principal_point_with_derivative(band) used to return garbage (the .i file
# declared it as returning a FrameCoordinate, not a
# FrameCoordinateWithDerivative)
def test_quaternion_camera_principal_point_with_derivative():
    cam = mk_camera()
    pp = cam.principal_point_with_derivative(0)
    assert pp.sample.value == pytest.approx(128.0)
    assert pp.line.value == pytest.approx(cam.principal_point(0).line)


# ---------------------------------------------------------------------
# Orbit corrections
# ---------------------------------------------------------------------
def orb_corr():
    return geocal.OrbitOffsetCorrection(KeplerOrbit(mk_time(), mk_time() + 1000.0))


def test_orbit_correction_identity():
    # With no correction parameters set, results are the uncorrected ones
    oc = orb_corr()
    orb = oc.orbit_uncorrected
    t = mk_time() + 10.0
    od = orb.orbit_data(t)
    pos = od.position_cf
    p = oc.pcorr(t, pos)
    assert [p[i] for i in range(3)] == [0.0, 0.0, 0.0]
    q = oc.acorr(t)
    assert (q.R_component_1, q.R_component_2) == (1.0, 0.0)
    pd = oc.pcorr_with_derivative(geocal.TimeWithDerivative(t), pos)
    assert [pd[i].value for i in range(3)] == [0.0, 0.0, 0.0]
    adc = oc.acorr_with_derivative(geocal.TimeWithDerivative(t))
    assert adc.R_component_1.value == pytest.approx(1.0)
    sl = ScLookVector(0.001, 0.0005, 1)
    assert oc.ci_look_vector(t, sl).look_vector == pytest.approx(
        orb.ci_look_vector(t, sl).look_vector, abs=1e-9
    )
    assert oc.cf_look_vector(t, sl).look_vector == pytest.approx(
        orb.cf_look_vector(t, sl).look_vector, abs=1e-9
    )
    cf = oc.cf_look_vector(t, sl)
    assert oc.sc_look_vector(t, cf).look_vector == pytest.approx(
        sl.look_vector, abs=1e-8
    )
    assert isinstance(oc.desc(), str)


def test_orbit_correction_shifts_position():
    oc = orb_corr()
    t = mk_time() + 10.0
    pos0 = oc.orbit_data(t).position_cf.position
    # Shift by 100 m in x with a single position time point
    oc.insert_position_time_point(t)
    assert len(oc.parameter) == 3
    oc.parameter = np.array([100.0, 0.0, 0.0])
    pos1 = oc.orbit_data(t).position_cf.position
    assert np.linalg.norm(pos1 - pos0) == pytest.approx(100.0, rel=1e-3)
    p = oc.pcorr(t, oc.orbit_uncorrected.orbit_data(t).position_cf)
    assert np.linalg.norm([p[0], p[1], p[2]]) == pytest.approx(100.0, rel=1e-3)


# ---------------------------------------------------------------------
# Coordinate converters
# ---------------------------------------------------------------------
def test_planet_constants_earth():
    pc = geocal.PlanetConstant
    a, b = pc.a(399), pc.b(399)
    assert a == pytest.approx(6378136.6, abs=0.1)
    assert pc.name(399) == "EARTH"
    # flattening and eccentricity from the radii
    assert pc.flattening(399) == pytest.approx((a - b) / a, rel=1e-6)
    assert pc.inverse_flattening(399) == pytest.approx(a / (a - b), rel=1e-6)
    assert pc.esq(399) == pytest.approx(1 - (b / a) ** 2, rel=1e-6)


def test_planetocentric_converter():
    c = geocal.PlanetocentricConverter(399)
    p = c.convert_from_coordinate(10.0, 20.0, 5.0)
    assert "Planetocentric" in str(p)
    assert p.latitude == pytest.approx(20.0)
    assert p.longitude == pytest.approx(10.0)
    assert p.height_reference_surface == pytest.approx(5.0)


def test_coordinate_converter_base_methods():
    gc = geocal.GeodeticConverter()
    g = gc.convert_from_coordinate(10.0, 20.0, 3.0)
    assert (g.longitude, g.latitude, g.height_reference_surface) == pytest.approx(
        (10.0, 20.0, 3.0)
    )
    created = gc.create(Geodetic(1, 2, 3))
    assert created.latitude == pytest.approx(1.0)
    assert gc.is_same(geocal.GeodeticConverter())
    assert not gc.is_same(geocal.GeodeticRadianConverter())
    # Generic entry points, called through the base class
    gg = geocal.CoordinateConverter.convert_from_coordinate(gc, 10.0, 20.0, 3.0)
    assert gg.latitude == pytest.approx(20.0)
    assert geocal.CoordinateConverter.is_same(gc, geocal.GeodeticConverter())
    assert geocal.CoordinateConverter.create(gc, Geodetic(1, 2, 3)).latitude == 1.0
    r = geocal.GeodeticRadianConverter().convert_from_coordinate(0.1, 0.2, 3.0)
    assert r.longitude == pytest.approx(np.degrees(0.1))
    assert r.latitude == pytest.approx(np.degrees(0.2))
    g360 = geocal.Geodetic360Converter().convert_from_coordinate(200.0, 20.0, 3.0)
    # Note the longitude attribute is wrapped to -180 to 180 even for a
    # Geodetic360 (only the printed form shows 200)
    assert g360.longitude % 360.0 == pytest.approx(200.0)
    assert "Geodetic360" in str(g360)
    g2p = geocal.GeodeticRadian2piConverter().convert_from_coordinate(3.5, 0.2, 3.0)
    # 3.5 radians east is past 180 degrees, so west of the dateline
    assert g2p.longitude == pytest.approx(np.degrees(3.5) - 360.0)


def test_local_rc_converter():
    igc = mk_igc()
    p = geocal.LocalRcParameter(igc)
    p.check_rc_assumption(igc)
    conv = geocal.LocalRcConverter(p)
    gc = conv.convert_from_coordinate(10.0, 20.0, 1.0)
    assert "LocalRectangularCoordinate" in str(gc)
    # With derivative variant gives the same position, and its jacobian is
    # the rotation, so orthonormal
    arr = conv.convert_to_cf(AD(10.0, 0, 3), AD(20.0, 1, 3), AD(1.0, 2, 3))
    cf = geocal.Ecr(gc)
    assert [arr.read(i).value for i in range(3)] == pytest.approx(
        list(cf.position), abs=1e-3
    )
    jac = np.array([list(arr.read(i).gradient) for i in range(3)])
    assert jac @ jac.T == pytest.approx(np.eye(3), abs=1e-9)


def test_local_rectangular_coordinate_setters():
    igc = mk_igc()
    p = geocal.LocalRcParameter(igc)
    lrc = geocal.LocalRectangularCoordinate(p, 1.0, 2.0, 3.0)
    assert [lrc.position[i] for i in range(3)] == [1.0, 2.0, 3.0]
    # A std::array member: a numpy copy out, anything numpy converts in
    lrc.position = [4.0, 5.0, 6.0]
    assert isinstance(lrc.position, np.ndarray)
    assert list(lrc.position) == [4.0, 5.0, 6.0]
    lrc.position = np.array([7.0, 8.0, 9.0])
    assert list(lrc.position) == [7.0, 8.0, 9.0]
    lrc.position = [4.0, 5.0, 6.0]
    # The wrong length raises ValueError, and leaves the value alone
    with pytest.raises(ValueError):
        lrc.position = [1.0, 2.0]
    assert list(lrc.position) == [4.0, 5.0, 6.0]
    # The parameter can be replaced by another one
    p2 = geocal.LocalRcParameter(mk_igc())
    lrc.parameter = p2
    assert [lrc.position[i] for i in range(3)] == [4.0, 5.0, 6.0]
    off = p.cf_offset
    assert np.linalg.norm([off[i] for i in range(3)]) > 6.3e6
    p.cf_offset = off + 1.0
    assert p.cf_offset == pytest.approx(off + 1.0)


def test_ogr_coordinate():
    u = geocal.OgrCoordinate.to_utm(Geodetic(35.0, -118.0, 0))
    assert "+proj=utm +zone=11" in u.to_proj4()
    # UTM zone 11 central meridian is -117, and 500000 m false easting
    assert u.x == pytest.approx(408747, abs=1)
    assert u.y == pytest.approx(3873500, abs=500)
    u.x = 500000.0
    u.y = 4000000.0
    u.z = 10.0
    assert (u.x, u.y, u.z) == (500000.0, 4000000.0, 10.0)
    w = geocal.OgrWrapper.from_proj4("+proj=utm +zone=11 +datum=WGS84")
    assert w is not None
    w2 = geocal.OgrWrapper.from_proj4("+proj=utm +zone=11 +datum=WGS84", False)
    assert w2 is not None
    with pytest.raises(RuntimeError):
        geocal.OgrWrapper.from_proj4("this is not proj4")


# ---------------------------------------------------------------------
# IgcCollection, Ipi
# ---------------------------------------------------------------------
def test_igc_collection_methods():
    igc1, igc2 = mk_igc(), mk_igc()
    col = geocal.IgcArray([igc1, igc2])
    ic = ImageCoordinate(50, 60)
    assert col.number_image == 2
    assert col.subset([1]).number_image == 1
    assert col.subset(geocal.vector_int([0, 1])).number_image == 2
    g = col.image_ground_connection(1)
    assert g.number_line == igc2.number_line
    gp = col.ground_coordinate_dem(0, ic, SimpleDem())
    assert geocal.distance(gp, igc1.ground_coordinate_dem(ic, SimpleDem())) < 1e-6
    cf = geocal.Ecr(gp)
    assert col.image_coordinate_jac_parm(0, cf).shape == (2, 0)
    assert col.image_coordinate_jac_parm_fd(0, cf, np.zeros(0)).shape == (2, 0)
    jac = col.image_coordinate_jac_cf_fd(1, cf, 1.0)
    assert jac == pytest.approx(igc2.image_coordinate_jac_cf_fd(cf, 1.0))
    assert isinstance(col.desc(), str)
    with pytest.raises(RuntimeError):
        col.image_ground_connection(5)


def test_ipi_methods():
    igc = mk_igc()
    ipi = igc.ipi
    gp = igc.ground_coordinate(ImageCoordinate(50, 60))
    fp = ipi.footprint(SimpleDem())
    # Corners of both ends of the image, at the DEM height
    assert len(fp) == 8
    for g in fp:
        assert abs(geocal.Geodetic(g).height_reference_surface) < 1e-3
    t, fc, ok = ipi.time(gp)
    assert ok
    # The time is that of line 50, and the frame coordinate has the sample
    # The time is the time table's time for the image line
    ic0 = igc.image_coordinate(gp)
    tt_time = mk_time_table().time(ic0)[0]
    assert t - tt_time == pytest.approx(0.0, abs=1e-6)
    ic = igc.image_coordinate(gp)
    assert fc.sample == pytest.approx(ic.sample, abs=1e-3)
    td, fcd, okd = ipi.time_with_derivative(gp)
    assert okd
    assert td.value - t == pytest.approx(0.0, abs=1e-7)
    assert fcd.sample.value == pytest.approx(fc.sample, abs=1e-6)


# ---------------------------------------------------------------------
# Geometric tie points and models
# ---------------------------------------------------------------------
def test_geometric_tie_points_and_model():
    gtp = geocal.GeometricTiePoints()
    assert gtp.number_point == 0
    # Resampled (line, sample) -> original, which is shifted by (2, 3)
    for line in range(0, 40, 10):
        for samp in range(0, 40, 10):
            gtp.add_point(
                ImageCoordinate(line, samp), ImageCoordinate(line + 2, samp + 3)
            )
    assert gtp.number_point == 16
    gtp.remove_point(0)
    assert gtp.number_point == 15
    gtp.start_replacing()
    gtp.add_point(ImageCoordinate(5, 5), ImageCoordinate(7, 8))
    assert gtp.number_point >= 1
    # A model fit to pure shifts reproduces the shift
    gtp2 = geocal.GeometricTiePoints()
    for line in range(0, 40, 10):
        for samp in range(0, 40, 10):
            gtp2.add_point(
                ImageCoordinate(line, samp), ImageCoordinate(line + 2, samp + 3)
            )
    qm = geocal.QuadraticGeometricModel(gtp2, 4)
    qm.fit_transformation(gtp2)
    for line, samp in ((5.5, 6.5), (33.0, 12.0)):
        o = qm.original_image_coordinate(ImageCoordinate(line, samp))
        assert (o.line, o.sample) == pytest.approx((line + 2, samp + 3), abs=1e-6)
        r = qm.resampled_image_coordinate(ImageCoordinate(line + 2, samp + 3))
        assert (r.line, r.sample) == pytest.approx((line, samp), abs=1e-6)
    # Base class entry points
    o = geocal.GeometricModel.original_image_coordinate(qm, ImageCoordinate(5.5, 6.5))
    assert (o.line, o.sample) == pytest.approx((7.5, 9.5), abs=1e-6)
    r = geocal.GeometricModel.resampled_image_coordinate(qm, ImageCoordinate(7.5, 9.5))
    assert (r.line, r.sample) == pytest.approx((5.5, 6.5), abs=1e-6)
