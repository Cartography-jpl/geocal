# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P1: the findings new in
# 2.0 (112, 113, 114, 117, 93, 159, 87, 169). Each test is a strict xfail until
# the fix of its finding removes the mark, in the same commit (the finder's
# programs are in script/bug_hunt/findings and script/bug_hunt/candidates).
# Not tested here: 88 and 94 (the build: a configure without HDF5 and
# `make dist`), 30 (rest) (no bound method of the five RSM files was found to
# lack its text: see the report of this step).
import pickle
import subprocess
import sys
import textwrap

import numpy as np
import pytest

import geocal
from geocal import (
    AutoDerivativeDouble,
    FrameCoordinate,
    FrameCoordinateWithDerivative,
    ImageCoordinate,
    ImageCoordinateWithDerivative,
    InterestPoint,
    KeplerOrbit,
    MapInfo,
    MemoryRasterImage,
    OrbitCorrection,
    QuaternionCamera,
    RsmAdjustableParameterA,
    Time,
)

TM = Time.parse_time("2015-02-03T10:00:00Z")


def quat_camera():
    return QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        1024,
        1e-3,
        1e-3,
        100.0,
        FrameCoordinate(0, 512),
    )


# --- 112: a value read from a property must not change when the property is
# set later (D3: a copy for value types) ---


@pytest.mark.xfail(
    strict=True, reason="finding 112: KeplerOrbit.epoch is a view of the member"
)
def test_f112_orbit_epoch_is_a_copy():
    orb = KeplerOrbit(TM, TM + 100)
    t0 = orb.epoch
    orb.epoch = t0 + 10
    assert t0 - TM == pytest.approx(0.0, abs=1e-9)
    assert orb.epoch - t0 == pytest.approx(10.0, abs=1e-9)


@pytest.mark.xfail(
    strict=True,
    reason="finding 112: focal_length_with_derivative is a view of the member",
)
def test_f112_camera_focal_length_is_a_copy():
    c = quat_camera()
    f = c.focal_length_with_derivative
    c.focal_length = 200.0
    assert f.value == pytest.approx(100.0)
    assert c.focal_length == pytest.approx(200.0)


@pytest.mark.xfail(
    strict=True, reason="finding 112: f *= 2 on the property writes into the camera"
)
def test_f112_camera_focal_length_inplace_does_not_write_through():
    c = quat_camera()
    f = c.focal_length_with_derivative
    f *= 2
    assert c.focal_length == pytest.approx(100.0)


@pytest.mark.xfail(
    strict=True, reason="finding 112: InterestPoint.image_coordinate is a view"
)
def test_f112_interest_point_image_coordinate_is_a_copy():
    ip = InterestPoint(ImageCoordinate(1, 2), 5.0)
    ic = ip.image_coordinate
    ip.image_coordinate = ImageCoordinate(7, 8)
    assert ic.line == pytest.approx(1.0)
    assert ip.image_coordinate.line == pytest.approx(7.0)


@pytest.mark.xfail(
    strict=True,
    reason="finding 112: FrameCoordinateWithDerivative.line is a view",
)
def test_f112_frame_coordinate_with_derivative_line_is_a_copy():
    fc = FrameCoordinateWithDerivative(
        AutoDerivativeDouble(1.0), AutoDerivativeDouble(2.0)
    )
    ln = fc.line
    fc.line = AutoDerivativeDouble(10.0)
    assert ln.value == pytest.approx(1.0)
    assert fc.line.value == pytest.approx(10.0)


@pytest.mark.xfail(
    strict=True,
    reason="finding 112: ImageCoordinateWithDerivative.line is a view",
)
def test_f112_image_coordinate_with_derivative_line_is_a_copy():
    ic = ImageCoordinateWithDerivative(
        AutoDerivativeDouble(1.0), AutoDerivativeDouble(2.0)
    )
    ln = ic.line
    ln += 5
    assert ic.line.value == pytest.approx(1.0)


# --- 113: MapInfo.coordinate_to_index with arrays returns the arrays ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 113: coordinate_to_index with arrays returns None, results lost",
)
def test_f113_coordinate_to_index_arrays():
    mi = MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 19, 100, 100)
    x = np.array([10.1, 10.2, 10.3])
    y = np.array([19.9, 19.8, 19.7])
    expect = np.array([mi.coordinate_to_index(a, b) for a, b in zip(x, y)])
    r = mi.coordinate_to_index(x, y)
    assert r is not None
    xi, yi = r
    assert np.allclose(xi, expect[:, 0])
    assert np.allclose(yi, expect[:, 1])
    assert np.abs(expect).max() > 1  # the values are not all 0
    # A wrong size is refused, not silently half done
    with pytest.raises((RuntimeError, ValueError)):
        mi.coordinate_to_index(x, y[:2])


@pytest.mark.xfail(
    strict=True,
    reason="finding 113: coordinate_to_index with 2d arrays returns None",
)
def test_f113_coordinate_to_index_2d_arrays():
    mi = MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 19, 100, 100)
    x = np.array([[10.1, 10.2, 10.3], [10.4, 10.5, 10.6]])
    y = np.array([[19.9, 19.8, 19.7], [19.6, 19.5, 19.4]])
    r = mi.coordinate_to_index(x, y)
    assert r is not None
    xi, yi = r
    assert np.shape(xi) == x.shape
    for i in range(2):
        for j in range(3):
            e = mi.coordinate_to_index(x[i, j], y[i, j])
            assert xi[i, j] == pytest.approx(e[0])
            assert yi[i, j] == pytest.approx(e[1])


# --- 114: initial_guess and adjustment return their results ---


@pytest.mark.xfail(
    strict=True, reason="finding 114: RsmBase.initial_guess loses its results"
)
def test_f114_initial_guess_returns_the_guess(rsm_rational_polynomial):
    rp = rsm_rational_polynomial
    # The guess of a rational polynomial is its x and y offset
    assert abs(rp.x_offset) + abs(rp.y_offset) > 0
    r = rp.initial_guess(10.0, 20.0, 0.0)
    assert r is not None
    assert r[0] == pytest.approx(rp.x_offset)
    assert r[1] == pytest.approx(rp.y_offset)


@pytest.mark.xfail(
    strict=True,
    reason="finding 114: RsmAdjustableParameterA.adjustment loses its results",
)
def test_f114_adjustment_returns_the_adjustment(igc_rpc, rsm_rational_polynomial):
    rsm_id = geocal.RsmId(rsm_rational_polynomial, geocal.GeodeticRadianConverter())
    ap = RsmAdjustableParameterA(igc_rpc, rsm_id, "triang-id")
    ap.activate_image_correction()
    p = np.zeros(len(ap.parameter))
    p[0] = 0.5  # the line constant
    p[10] = 0.25  # the sample constant
    ap.parameter = p
    assert ap.parameter_name[0] == "Image row constant"
    assert ap.parameter_name[10] == "Image col constant"
    gc = geocal.Geodetic(
        rsm_rational_polynomial.y_offset, rsm_rational_polynomial.x_offset, 0.0
    )
    r = ap.adjustment(gc)
    assert r is not None
    gc_adjusted, lndelta, smpdelta = r
    assert lndelta == pytest.approx(0.5)
    assert smpdelta == pytest.approx(0.25)
    assert gc_adjusted is not None


# --- 117: WithParameterNested and WithParameterShare pickle ---


@pytest.mark.xfail(
    strict=True, reason="finding 117: WithParameterNested/Share don't pickle"
)
@pytest.mark.parametrize("cls", [geocal.WithParameterNested, geocal.WithParameterShare])
def test_f117_with_parameter_pickles(cls):
    w = cls()
    w.add_object(quat_camera())
    w2 = pickle.loads(pickle.dumps(w))
    assert list(w2.parameter) == list(w.parameter)
    assert len(w2.parameter) > 0


# --- 93: a python subclass of OrbitCorrection can be given its orbit ---


@pytest.mark.xfail(strict=True, reason="finding 93: OrbitCorrection(orb) isn't bound")
def test_f93_orbit_correction_subclass_with_orbit():
    orb = KeplerOrbit(TM - 100, TM + 100)

    class MyCorrection(OrbitCorrection):
        def __init__(self, o):
            super().__init__(o)

    c = MyCorrection(orb)
    assert c.orbit_uncorrected is not None
    assert c.min_time - orb.min_time == pytest.approx(0.0)
    assert c.max_time - orb.max_time == pytest.approx(0.0)


# --- 159: a tie point sigma of 0 raises, not infinite residuals ---


@pytest.mark.xfail(
    strict=True, reason="finding 159: sigma 0 gives infinite residuals, no error"
)
def test_f159_zero_sigma_raises():
    orb = KeplerOrbit(TM - 100, TM + 100)
    dem = geocal.SimpleDem(100)
    igcs = [
        geocal.OrbitDataImageGroundConnection(
            orb.orbit_data(TM + dt),
            QuaternionCamera(
                geocal.Quaternion_double(1, 0, 0, 0),
                1024,
                1024,
                2e-3,
                2e-3,
                2.85e3,
                FrameCoordinate(512, 512),
            ),
            dem,
            MemoryRasterImage(1024, 1024),
        )
        for dt in (0.0, 0.5)
    ]
    igccol = geocal.IgcArray(igcs)
    gp = igcs[0].ground_coordinate(ImageCoordinate(300.25, 400.75))

    def build(sigma):
        tp = geocal.TiePoint(2)
        tp.ground_location = geocal.Ecr(gp)
        for i in range(2):
            ic = igcs[i].image_coordinate(gp)
            tp.image_coordinate(i, ImageCoordinate(ic.line + 0.5, ic.sample), sigma)
        tpcol = geocal.TiePointCollection()
        tpcol.append(tp)
        sba = geocal.SimultaneousBundleAdjustment(igccol, tpcol, dem)
        return sba, sba.sba_eq(sba.parameter)

    # A sigma > 0 works and the residual is finite (the test is on the right
    # setup)
    _, eq = build(0.1)
    assert np.all(np.isfinite(eq))
    with pytest.raises((RuntimeError, ValueError)):
        build(0.0)


# --- 87: a forked child that outlives its parent can use SPICE ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 87: the forked child needs the parent's removed SPICEDATA link",
)
def test_f87_forked_child_after_parent_exit(isolated_dir, tmp_path):
    code = textwrap.dedent(
        """
        import os, sys, time
        real = os.path.realpath(os.environ["SPICEDATA"])
        long_dir = os.path.join(os.getcwd(), "L" * 120, "M" * 120)
        os.makedirs(long_dir, exist_ok=True)
        lnk = os.path.join(long_dir, "spice")
        os.symlink(real, lnk)
        os.environ["SPICEDATA"] = lnk
        import geocal
        # The parent's first call makes the kernel directory link
        geocal.Time.parse_time("2015-02-03T10:00:00Z")
        parent = os.getpid()
        if os.fork() == 0:
            t = time.time()
            while os.getppid() == parent and time.time() - t < 30:
                time.sleep(0.05)
            try:
                geocal.Time.parse_time("2016-02-03T10:00:00Z")
                x = geocal.Ecr(7e6, 0, 0).convert_to_ci(geocal.Time.time_pgs(1e8))
                print("CHILD OK", x)
            except RuntimeError as e:
                print("CHILD RAISED", " ".join(str(e).split())[:300])
            sys.stdout.flush()
            os._exit(0)
        sys.stdout.flush()
        sys.exit(0)
        """
    )
    r = subprocess.run(
        [sys.executable, "-c", code],
        capture_output=True,
        text=True,
        timeout=120,
        check=False,
    )
    assert "CHILD OK" in r.stdout, f"stdout:\n{r.stdout}\nstderr:\n{r.stderr[-1500:]}"


# --- 169: AutoDerivativeDouble.gradient is not a view that later changes ---


@pytest.mark.xfail(
    strict=True, reason="finding 169: AutoDerivativeDouble.gradient is a view"
)
def test_f169_gradient_is_not_changed_by_inplace_arithmetic():
    x = AutoDerivativeDouble(2.0, np.array([1.0, 2.0]))
    y = AutoDerivativeDouble(5.0, np.array([10.0, 20.0]))
    g = x.gradient
    x *= 3
    assert np.allclose(g, [1.0, 2.0])
    assert np.allclose(x.gradient, [3.0, 6.0])
    g = x.gradient
    x += y
    assert np.allclose(g, [3.0, 6.0])
    assert np.allclose(x.gradient, [13.0, 26.0])
