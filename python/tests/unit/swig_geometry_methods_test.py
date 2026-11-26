# Calls of wrapped methods in the coordinate, aberration/refraction, matcher and
# misc support wrappers that the table driven smoke test doesn't reach.
import math

import numpy as np
import pytest
from fixtures.require_check import require_spice

import geocal
from geocal import (
    CcorrLsmMatcher,
    CcorrMatcher,
    EciTod,
    Ecr,
    Geodetic,
    ImageCoordinate,
    MemoryRasterImage,
    NoVelocityAberration,
    PhaseCorrelationMatcher,
    RefractionSdp,
    Time,
    VelocityAberrationExact,
    VelocityAberrationFirstOrder,
)

AU = 149597870700.0


def tm():
    return Time.parse_time("2015-02-03T10:00:00Z")


def test_ecr_convert_to_geodetic():
    gd = Geodetic(35.0, -118.0, 250.0)
    gd2 = Ecr(gd).convert_to_geodetic()
    assert gd2.latitude == pytest.approx(35.0, abs=1e-9)
    assert gd2.longitude == pytest.approx(-118.0, abs=1e-9)
    assert gd2.height_reference_surface == pytest.approx(250.0, abs=1e-5)


def test_ecr_sun():
    t = tm()
    # Earth is near perihelion in early Feb, so a bit under 1 AU
    assert 0.98 < Ecr.solar_distance(t) < 0.99
    p = Ecr.sub_solar_point(t)
    gd = p.convert_to_geodetic()
    # sub solar latitude is the solar declination, about -16.5 deg on Feb 3
    assert gd.latitude == pytest.approx(-16.5, abs=1.5)
    assert abs(gd.height_reference_surface) < 1.0
    # The vector to the sun is nearly along the sub solar point direction
    # (geodetic vs geocentric latitude differ by < 0.2 degree)
    # Sun is 1 AU away, so sub solar point is on the day side: later in the
    # day the longitude moves west by 15 deg/hour
    p2 = Ecr.sub_solar_point(t + 3600.0)
    lon_change = p2.convert_to_geodetic().longitude - gd.longitude
    assert lon_change == pytest.approx(-15.0, abs=0.2)


@require_spice
def test_ecr_moon():
    t = tm()
    # Moon is 356000 to 407000 km from the earth
    d = Ecr.body_distance(301, t) * AU
    assert 3.5e8 < d < 4.1e8
    p = Ecr.sub_body_point(301, t)
    assert abs(p.convert_to_geodetic().latitude) < 30.0


def test_eci_tod_to_eci():
    t = tm()
    e = EciTod(7e6, 1e5, -2e5)
    e2 = e.to_eci(t)
    # A rotation, so lengths are preserved
    assert np.linalg.norm(e2.position) == pytest.approx(np.linalg.norm(e.position))
    # precession and nutation between TOD and J2000 is small (< 0.5 degree)
    ang = np.arccos(
        np.dot(e.position, e2.position)
        / (np.linalg.norm(e.position) * np.linalg.norm(e2.position))
    )
    assert 0 < ang < np.radians(0.5)


def test_eci_surface_intersect_approximate():
    t = tm()
    ec = Ecr(Geodetic(10.0, 20.0, 700e3)).position
    eci = geocal.Eci(Ecr(Geodetic(10.0, 20.0, 700e3)), t)
    # Look straight down. CartesianInertialLookVector in inertial coordinates
    cl = geocal.CartesianInertialLookVector(
        -eci.position[0], -eci.position[1], -eci.position[2]
    )
    pt = eci.reference_surface_intersect_approximate(cl, 0.0)
    # Intersection with the ellipsoid is at a distance of about 700 km - the
    # earth's surface is at ~6370 km radius
    assert np.linalg.norm(pt.position) == pytest.approx(
        np.linalg.norm(ec) - 700e3, rel=2e-2
    )


def test_exception_what():
    # A short message used to come back with garbage appended ("hiah",
    # dangling pointer from a temporary std::string), fixed in Phase 1
    assert geocal.GeoCalException("hi").what() == "hi"
    e = geocal.GeoCalException("a longer message here")
    assert e.what() == "a longer message here"


def test_is_geodetic_360_no_map_info():
    # Used to segfault (null MapInfo)
    assert not geocal.MemoryRasterImage(10, 12).is_geodetic_360


def test_calc_raster_data_on_cxx_class():
    # The data property on a C++ CalcRaster (not derived in python) used to
    # segfault. It is the array a python subclass's calc fills, during the
    # call; a C++ class fills the array calc is given, so data stays empty.
    img = geocal.MemoryRasterImage(10, 12)
    s = geocal.ScaleImage(img, 2.0)
    assert s.data.shape == (0, 0)
    s.read(0, 0, 2, 3)
    assert s.data.shape == (0, 0)
    # Same for CalcRasterMultiBand
    mb = geocal.RasterImageMultiBandVariable()
    mb.add_raster_image(img)
    smb = geocal.ScaleImageMultiBand(mb, 2.0)
    assert smb.data.shape == (0, 0, 0)


class _NestedCalc(geocal.CalcRaster):
    """A python CalcRaster whose calc reads another area of itself first."""

    def __init__(self) -> None:
        super().__init__(20, 20, 5, 5)

    def calc(self, lstart: int, sstart: int) -> None:
        if lstart > 0:
            # A nested calc of another area (it uses data too).
            self.read_double(0, 0, 2, 2)
        nl, ns = self.data.shape
        for i in range(nl):
            for j in range(ns):
                self.data[i, j] = (lstart + i) * 100 + sstart + j


def test_calc_raster_python_nested_calc():
    # A calc that reads its own object (a nested calc of the same
    # object) is refused by nanobind, which guards an override against
    # calling itself through the trampoline: an error, not wrong data.
    # data is put back on the way out, and the object still reads.
    c = _NestedCalc()
    with pytest.raises(RuntimeError, match="pure virtual"):
        c.read_double(10, 3, 4, 5)
    assert c.data.shape == (0, 0)
    d = c.read_double(0, 3, 4, 5)
    for i in range(4):
        for j in range(5):
            assert d[i, j] == i * 100 + 3 + j
    assert c.data.shape == (0, 0)


def test_memory_dem_elevation_data():
    # elevation_data used to be an opaque boost::multi_array pointer
    # (unusable, and heap corruption)
    mi = geocal.MapInfo(geocal.GeodeticConverter(), -120, 35, -119.9, 34.9, 10, 12)
    d = geocal.MemoryDem(geocal.SimpleDatum(), mi)
    a = d.elevation_data.copy()
    assert a.shape == (12, 10)
    a[3, 4] = 7.5
    d.elevation_data = a
    assert d.elevation(3, 4) == 7.5
    assert d.elevation_data[3, 4] == 7.5
    with pytest.raises(RuntimeError, match="needs to be 12 x 10"):
        d.elevation_data = np.ones((3, 4))


def test_thread_pool():
    tp = geocal.ThreadPool.thread_pool()
    assert tp is not None
    assert tp.number_thread >= 1
    tp.wait_tasks_finish()
    assert geocal.ThreadPool.thread_pool().number_thread == tp.number_thread


def sat_and_gc():
    return Ecr(Geodetic(0, 0, 700e3)), Geodetic(0.5, 0.5, 0)


def test_no_velocity_aberration():
    sat, gc = sat_and_gc()
    vel = np.array([0, 7000.0, 0])
    lv = NoVelocityAberration().velocity_aberration_apply(sat, gc, vel)
    # No aberration, so it is the look vector from the satellite to the ground
    assert lv.look_vector == pytest.approx(Ecr(gc).position - sat.position, abs=1e-4)
    lv2 = NoVelocityAberration().velocity_aberration_reverse(sat, gc, vel)
    assert lv2.look_vector == pytest.approx(lv.look_vector, abs=1e-4)


@pytest.mark.parametrize("cls", [VelocityAberrationFirstOrder, VelocityAberrationExact])
def test_velocity_aberration(cls):
    sat, gc = sat_and_gc()
    vel = np.array([0, 7000.0, 0])
    va = cls()
    lv = va.velocity_aberration_apply(sat, gc, vel)
    lv0 = NoVelocityAberration().velocity_aberration_apply(sat, gc, vel)
    u = lv.look_vector / np.linalg.norm(lv.look_vector)
    u0 = lv0.look_vector / np.linalg.norm(lv0.look_vector)
    # Aberration angle is about v/c = 2.3e-5 rad, along velocity
    ang = np.arccos(np.clip(np.dot(u, u0), -1, 1))
    assert ang == pytest.approx(7000.0 / 299792458.0, rel=0.1) or ang < 3e-5
    assert ang > 1e-6
    # reverse takes the point with aberration back to without
    gc_ab = Ecr(sat.position + lv.look_vector)
    lvr = va.velocity_aberration_reverse(sat, gc_ab, vel)
    ur = lvr.look_vector / np.linalg.norm(lvr.look_vector)
    assert np.arccos(np.clip(np.dot(ur, u0), -1, 1)) < 5e-6


def test_velocity_aberration_exact_calc():
    sat, gc = sat_and_gc()
    vel = np.array([0, 7000.0, 0])
    va = VelocityAberrationExact()
    f = va.aberration_calc(sat, gc, vel, True)
    assert f.look_vector == pytest.approx(
        va.velocity_aberration_apply(sat, gc, vel).look_vector, abs=1e-12
    )
    # The reverse calculation (it used to raise "Not implemented")
    r = va.aberration_calc(sat, gc, vel, False)
    assert r.look_vector == pytest.approx(
        va.velocity_aberration_reverse(sat, gc, vel).look_vector, abs=1e-12
    )


def test_refraction_sdp():
    sat, gc = sat_and_gc()
    r = RefractionSdp(1000.0, 35.0)
    lv = r.refraction_apply(sat, gc)
    lv0 = Ecr(gc).position - sat.position
    # Refraction bends the look vector by a small amount
    diff = np.linalg.norm(lv.look_vector - lv0)
    assert 0 < diff < 100.0
    # reverse gives a close approximation to the inverse
    gc_ref = Ecr(sat.position + lv.look_vector)
    lvr = r.refraction_reverse(sat, gc_ref)
    assert np.linalg.norm(lvr.look_vector - lv0) < diff * 0.2


def _shifted_images():
    rng = np.random.default_rng(1)
    a = rng.integers(0, 200, (200, 200)).astype(np.int32)
    ref = MemoryRasterImage(200, 200)
    ref.write(0, 0, a)
    new = MemoryRasterImage(200, 200)
    # new[i + 2, j + 3] = ref[i, j]
    new.write(0, 0, np.roll(a, (2, 3), (0, 1)))
    return ref, new


@pytest.mark.parametrize(
    "matcher,tol",
    [(CcorrMatcher(), 0.1), (CcorrLsmMatcher(), 0.1), (PhaseCorrelationMatcher(), 0.1)],
    ids=["ccorr", "ccorr_lsm", "phase"],
)
def test_image_matcher_match(matcher, tol):
    ref, new = _shifted_images()
    loc, lsigma, ssigma, success, _diag = matcher.match(
        ref, new, ImageCoordinate(100, 100), ImageCoordinate(99, 99)
    )
    assert success
    assert loc.line == pytest.approx(102, abs=tol)
    assert loc.sample == pytest.approx(103, abs=tol)
    assert lsigma >= 0 and ssigma >= 0


@pytest.mark.parametrize("matcher", [CcorrMatcher(), CcorrLsmMatcher()])
def test_image_matcher_match_mask(matcher):
    ref, new = _shifted_images()
    # ImageMaskImage masks points where the image has the value 0
    ones = MemoryRasterImage(200, 200)
    ones.write(0, 0, np.ones((200, 200), dtype=np.int32))
    nomask = geocal.ImageMaskImage(ones)
    loc, _, _, success, _ = matcher.match_mask(
        ref, nomask, new, nomask, ImageCoordinate(100, 100), ImageCoordinate(99, 99)
    )
    assert success
    assert loc.line == pytest.approx(102, abs=0.1)
    assert loc.sample == pytest.approx(103, abs=0.1)


# When a match fails, the location and sigmas are NaN (they used to be
# uninitialized memory).
@pytest.mark.parametrize("matcher", [CcorrMatcher(), CcorrLsmMatcher()])
def test_image_matcher_failure_flag(matcher):
    ref, new = _shifted_images()
    far = ImageCoordinate(5, 5)  # target window runs off the image
    loc, lsig, ssig, success, diag = matcher.match(ref, new, far, far)
    assert not success
    assert diag != 0
    assert math.isnan(loc.line) and math.isnan(loc.sample)
    assert math.isnan(lsig) and math.isnan(ssig)


# ---------------------------------------------------------------------
# Base class entry points. A derived class that overrides a method has its own
# wrapper, so call the base class version explicitly on a derived object.
# ---------------------------------------------------------------------
def test_refraction_base_methods():
    sat, gc = sat_and_gc()
    r = RefractionSdp(1000.0, 35.0)
    lv = geocal.Refraction.refraction_apply(r, sat, gc)
    assert lv.look_vector == pytest.approx(
        r.refraction_apply(sat, gc).look_vector, abs=1e-9
    )
    lvr = geocal.Refraction.refraction_reverse(r, sat, gc)
    assert lvr.look_vector == pytest.approx(
        r.refraction_reverse(sat, gc).look_vector, abs=1e-9
    )


@pytest.mark.parametrize(
    "cls", [NoVelocityAberration, VelocityAberrationFirstOrder, VelocityAberrationExact]
)
def test_velocity_aberration_base_methods(cls):
    sat, gc = sat_and_gc()
    vel = np.array([0, 7000.0, 0])
    va = cls()
    lv = geocal.VelocityAberration.velocity_aberration_apply(va, sat, gc, vel)
    assert lv.look_vector == pytest.approx(
        va.velocity_aberration_apply(sat, gc, vel).look_vector, abs=1e-9
    )
    lvr = geocal.VelocityAberration.velocity_aberration_reverse(va, sat, gc, vel)
    assert lvr.look_vector == pytest.approx(
        va.velocity_aberration_reverse(sat, gc, vel).look_vector, abs=1e-9
    )


def test_image_matcher_base_methods():
    ref, new = _shifted_images()
    m = CcorrMatcher()
    loc, _, _, success, _ = geocal.ImageMatcher.match(
        m, ref, new, ImageCoordinate(100, 100), ImageCoordinate(99, 99)
    )
    assert success
    assert (loc.line, loc.sample) == pytest.approx((102, 103), abs=0.1)
    ones = MemoryRasterImage(200, 200)
    ones.write(0, 0, np.ones((200, 200), dtype=np.int32))
    nomask = geocal.ImageMaskImage(ones)
    loc, _, _, success, _ = geocal.ImageMatcher.match_mask(
        m, ref, nomask, new, nomask, ImageCoordinate(100, 100), ImageCoordinate(99, 99)
    )
    assert success
    assert (loc.line, loc.sample) == pytest.approx((102, 103), abs=0.1)


def test_calc_raster_protected_members():
    # The calculation entry points of the CalcRaster classes are protected
    # members. SWIG bound them and raised RuntimeError when called; the
    # nanobind bindings don't bind them.
    s = geocal.ScaleImage(MemoryRasterImage(5, 5), 2.0)
    with pytest.raises(AttributeError):
        s.desc()
    with pytest.raises(AttributeError):
        s.calc(0, 0)


# ---------------------------------------------------------------------
# convert_position_and_velocity (double): returns the converted position
# and velocity; a round trip gives back what we started with
# ---------------------------------------------------------------------
def test_convert_position_and_velocity():
    t = geocal.Time.parse_time("2003-01-01T11:11:00Z")
    cf = Ecr(-1788014.0, -5000000.0, 4300000.0)
    vel_cf = np.array([1000.0, -2000.0, 3000.0])
    ci, vel_ci = geocal.convert_position_and_velocity(t, cf, vel_cf)
    assert isinstance(ci, geocal.CartesianInertial)
    assert isinstance(vel_ci, np.ndarray) and vel_ci.shape == (3,)
    cf2, vel_cf2 = geocal.convert_position_and_velocity(t, ci, vel_ci)
    assert cf2.position == pytest.approx(cf.position, abs=1e-3)
    assert vel_cf2 == pytest.approx(vel_cf, abs=1e-6)
    # The overload dispatch rejects the wrong length as a wrong type
    with pytest.raises((TypeError, ValueError)):
        geocal.convert_position_and_velocity(t, cf, [1.0, 2.0])
