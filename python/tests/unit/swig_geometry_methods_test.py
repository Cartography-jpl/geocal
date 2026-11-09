# Calls of wrapped methods in the coordinate, aberration/refraction, matcher and
# misc support wrappers that the table driven smoke test doesn't reach.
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
    # Note: a short message like "hi" comes back with garbage appended (dangling
    # pointer from a temporary std::string), so use a longer one
    e = geocal.Exception("a longer message here")
    assert e.what() == "a longer message here"


def test_no_gsl_abort():
    geocal.no_gsl_abort()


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
    if cls is VelocityAberrationExact:
        # Documented as not implemented; see aberration_calc for the reverse
        with pytest.raises(RuntimeError, match="Not implemented"):
            va.velocity_aberration_reverse(sat, gc, vel)
        return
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
    # The reverse calculation is not implemented
    with pytest.raises(RuntimeError, match="Not implemented"):
        va.aberration_calc(sat, gc, vel, False)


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


# Bug: when a match fails, the returned ImageCoordinate is uninitialized
# memory (for example LsmMatcher or PyramidImageMatcher fail on the test image
# above, and the location comes back as 6.9e-310). Only success/diagnostic can
# be relied on in that case.
def test_image_matcher_failure_flag():
    ref, new = _shifted_images()
    far = ImageCoordinate(5, 5)  # target window runs off the image
    *_, success, diag = CcorrMatcher().match(ref, new, far, far)
    assert not success
    assert diag != 0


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
    if cls is VelocityAberrationExact:
        with pytest.raises(RuntimeError, match="Not implemented"):
            geocal.VelocityAberration.velocity_aberration_reverse(va, sat, gc, vel)
    else:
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
    # members, so calling them from outside gives an error
    s = geocal.ScaleImage(MemoryRasterImage(5, 5), 2.0)
    with pytest.raises(RuntimeError, match="protected"):
        s.desc()
    with pytest.raises(RuntimeError, match="protected"):
        s.calc(0, 0)
    pc = geocal.PaintClass(
        MemoryRasterImage(5, 5),
        MemoryRasterImage(5, 5),
        np.zeros((3, 3), dtype=np.int32),
        1,
    )
    with pytest.raises(RuntimeError, match="protected"):
        pc.desc()
