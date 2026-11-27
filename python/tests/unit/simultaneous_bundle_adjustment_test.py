import logging
import pickle
from pathlib import Path

import numpy as np
import pytest
import scipy.optimize

from geocal import (
    FrameCoordinate,
    HdfOrbit_EciTod_TimeAcs,
    IgcArray,
    IgcCollectionOrbitData,
    ImageCoordinate,
    KeplerOrbit,
    OrbitOffsetCorrection,
    Quaternion_double,
    QuaternionCamera,
    SimpleDem,
    SimultaneousBundleAdjustment,
    ThreadPool,
    ThreadSafety,
    TiePoint,
    TiePointCollect,
    TiePointCollection,
    Time,
    VicarImageGroundConnection,
    VicarLiteDem,
    VicarLiteRasterImage,
    distance,
    lm_optimize,
    thread_safety,
)

# This is really verbose, so we don't in general want to see this
log_python = logging.getLogger("geocal-python")
log_python.setLevel(logging.INFO)
log_optimize = logging.getLogger("geocal-python.lm_optimize")
log_optimize.setLevel(logging.WARNING)

# Module scope fixture can't use the function scope unit_test_data fixtures
_stereo = (
    Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data/Stereo"
)


@pytest.fixture(scope="module")
def sba_data():
    demin = VicarLiteDem(str(_stereo / "nevada_elv_aoi.img"), True)
    t = [False] * 20
    t[0] = True
    igcs = []
    for n in (1, 2, 3):
        igc = VicarImageGroundConnection(str(_stereo / f"10MAY21-{n}.img"), demin)
        igc.rpc.fit_line_numerator = t
        igc.rpc.fit_sample_numerator = t
        igcs.append(igc)
    gaoi = VicarLiteRasterImage(str(_stereo / "aoi.img")).map_info
    igc_coll = IgcArray(igcs)
    tp_collect = TiePointCollect(igc_coll)
    tpcol, _ = tp_collect.tie_point_grid(10, 10, aoi=gaoi, dem=demin)
    # Arbitrarily pick 2 points and pretend like they are GCPs
    tpcol[0].is_gcp = True
    tpcol[5].is_gcp = True
    sba = SimultaneousBundleAdjustment(igc_coll, tpcol, demin)
    sba_constant_gcp = SimultaneousBundleAdjustment(
        igc_coll, tpcol, demin, hold_gcp_fixed=True
    )
    return {
        "igcs": igcs,
        "sba": sba,
        "sba_constant_gcp": sba_constant_gcp,
        "parm0": sba.parameter,
        "parm0_constant_gcp": sba_constant_gcp.parameter,
    }


@pytest.fixture(scope="function")
def sba(sba_data):
    sba_data["sba"].parameter = sba_data["parm0"]
    sba_data["sba_constant_gcp"].parameter = sba_data["parm0_constant_gcp"]
    return sba_data["sba"]


@pytest.fixture(scope="function")
def sba_constant_gcp(sba, sba_data):
    return sba_data["sba_constant_gcp"]


@pytest.fixture(scope="function")
def igc3(sba, sba_data):
    return sba_data["igcs"][2]


def test_parameter(sba, igc3):
    p = sba.parameter
    assert len(p) == 291
    assert p[-1] == pytest.approx(0.0003422494, abs=1e-6)
    p[-1] = 5
    sba.parameter = p
    assert sba.parameter[-1] == pytest.approx(5)
    assert igc3.rpc.sample_numerator[0] == pytest.approx(5)


def test_parameter_constant_gcp(sba_constant_gcp):
    p = sba_constant_gcp.parameter
    assert len(p) == 291 - 3 * 2


def test_ground_location(sba):
    gp = sba.ground_location(10)
    p = sba.parameter
    p[10 * 3] += 20
    sba.parameter = p
    gp2 = sba.ground_location(10)
    assert distance(gp, gp2) == pytest.approx(20, abs=1e-6)


def test_ground_location_constant_gcp(sba_constant_gcp):
    gp = sba_constant_gcp.ground_location(10)
    p = sba_constant_gcp.parameter
    p[(10 - 2) * 3] += 20
    sba_constant_gcp.parameter = p
    gp2 = sba_constant_gcp.ground_location(10)
    assert distance(gp, gp2) == pytest.approx(20, abs=1e-6)


def test_sba_eq(sba, isolated_dir):
    assert len(sba.surface_constraint()) == 95
    assert len(sba.gcp_constraint()) == 6
    assert len(sba.collinearity_constraint()) == 548
    assert len(sba.parameter_constraint()) == 6
    assert len(sba.sba_eq(sba.parameter)) == 95 + 6 + 548 + 6
    # Can save results if we are diagnosing an issue
    if False:
        np.save(
            "simultaneous_bundle_adjustment_test_eq_expect.npy",
            sba.sba_eq(sba.parameter),
        )
    # Can compare results if we are diagnosing issue
    if False:
        rexpect = np.load("simultaneous_bundle_adjustment_test_eq_expect.npy")
        np.testing.assert_almost_equal(sba.sba_eq(sba.parameter), rexpect)


def test_sba_eq_constant_gcp(sba_constant_gcp):
    s = sba_constant_gcp
    assert len(s.surface_constraint()) == 95 - 2
    assert len(s.gcp_constraint()) == 0
    assert len(s.collinearity_constraint()) == 548
    assert len(s.parameter_constraint()) == 6
    assert len(s.sba_eq(s.parameter)) == 95 - 2 + 6 + 548 + 6 - 3 * 2


def test_sba_jacobian(sba):
    t = sba.sba_jacobian(sba.parameter)
    assert t.shape[0] == 95 + 6 + 548 + 6
    assert t.shape[1] == 291


def _solve_lm(s):
    # For this test, want to see lm_optimize diagnostic messages
    log_optimize = logging.getLogger("geocal-python.lm_optimize")
    log_optimize.setLevel(logging.INFO)
    try:
        v = s.sba_eq(s.parameter)
        chisq = np.inner(v, v) / (len(v) - len(s.parameter))
        assert chisq > 50
        print("Chisq", chisq)
        parm = lm_optimize(s.sba_eq, s.parameter, s.sba_jacobian)
        s.parameter = parm
        v = s.sba_eq(s.parameter)
        chisq = np.inner(v, v) / (len(v) - len(s.parameter))
        print("Chisq", chisq)
        assert chisq < 2
    finally:
        log_optimize.setLevel(logging.WARNING)


def test_solve_lm(sba):
    _solve_lm(sba)


def test_solve_lm_constant_gcp(sba_constant_gcp):
    _solve_lm(sba_constant_gcp)


# Much slower than the lm_solve we have above
def test_solve(sba, sba_data, isolated_dir):
    v = sba.sba_eq(sba.parameter)
    chisq = np.inner(v, v) / (len(v) - len(sba.parameter))
    print("Chisq", chisq)
    assert chisq > 50
    parm, _ = scipy.optimize.leastsq(
        sba.sba_eq, sba.parameter, Dfun=lambda x: sba.sba_jacobian(x).todense()
    )
    sba.parameter = parm
    v = sba.sba_eq(sba.parameter)
    chisq = np.inner(v, v) / (len(v) - len(sba.parameter))
    print("Chisq", chisq)
    assert chisq < 2
    with open("rpc_sba.pkl", "wb") as out:
        for igc in sba_data["igcs"]:
            pickle.dump(igc.rpc, out, pickle.HIGHEST_PROTOCOL)


def _kepler_sba_data(
    hdf_orbit: bool = False,
) -> tuple[IgcCollectionOrbitData, TiePointCollection, SimpleDem]:
    """A frame camera collection on a KeplerOrbit (marked thread safe), or
    with hdf_orbit the HdfOrbit in sample_orbit.h5 (not marked), with an
    attitude correction per image, and tie points seen in several
    images."""
    t1 = Time.time_acs(215077459.472)
    if hdf_orbit:
        orb = OrbitOffsetCorrection(
            HdfOrbit_EciTod_TimeAcs(str(_stereo.parent / "sample_orbit.h5"))
        )
    else:
        orb = OrbitOffsetCorrection(KeplerOrbit(t1 - 100, t1 + 100))
    cam = QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        3375,
        3648,
        1.0 / 2500000,
        1.0 / 2500000,
        1.0,
        FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera.LINE_IS_Y,
    )
    for f in (
        "fit_epsilon",
        "fit_beta",
        "fit_delta",
        "fit_line_pitch",
        "fit_sample_pitch",
        "fit_focal_length",
    ):
        setattr(cam, f, False)
    cam.fit_principal_point_line(False, 0)
    cam.fit_principal_point_sample(False, 0)
    dem = SimpleDem()
    orb.insert_position_time_point(t1)
    nimg = 6
    igc_coll = IgcCollectionOrbitData(orb, cam, dem)
    ptrue = [0.0, 0.0, 0.0]
    for i in range(nimg):
        tm = t1 + i * 0.2
        igc_coll.add_image(None, tm, f"Image {i}")
        igc_coll.orbit.insert_attitude_time_point(tm)
        ptrue.extend([100, 4 + 0.1 * i, 3 - 0.1 * i])
    pstart = igc_coll.parameter
    igc_coll.orbit.parameter = ptrue
    tps = []
    for base in (2, 4):
        for ln in range(100, 3275, 400):
            for smp in range(100, 3548, 400):
                gp = igc_coll.ground_coordinate(base, ImageCoordinate(ln, smp))
                tp = TiePoint(nimg)
                for i in range(base - 2, min(base + 2, nimg)):
                    tp.image_coordinate(i, igc_coll.image_coordinate(i, gp), 0.05, 0.05)
                tp.ground_location = gp
                tps.append(tp)
    igc_coll.parameter = pstart
    tpcol = TiePointCollection(tps)
    tpcol[0].is_gcp = True
    return igc_coll, tpcol, dem


@pytest.mark.parametrize("hold_gcp_fixed", [False, True])
def test_collinearity_threads(hold_gcp_fixed):
    """The collinearity equations and jacobian are calculated in C++, in
    threads when the collection is thread safe, with the same answer as
    one location at a time."""
    igc_coll, tpcol, dem = _kepler_sba_data()
    assert thread_safety(igc_coll) == ThreadSafety.THREAD_SAFE
    tpool = ThreadPool.thread_pool()
    nthread = tpool.number_thread
    try:
        tpool.number_thread = 4
        sba1 = SimultaneousBundleAdjustment(
            igc_coll, tpcol, dem, hold_gcp_fixed=hold_gcp_fixed
        )
        p = sba1.parameter + 0.01 * np.sin(np.arange(len(sba1.parameter)))
        eq1 = sba1.sba_eq(p)
        jac1 = sba1.sba_jacobian(p).toarray()
        nserial = ThreadPool.serial_run_count()
        sba2 = SimultaneousBundleAdjustment(
            igc_coll, tpcol, dem, hold_gcp_fixed=hold_gcp_fixed, number_task=-1
        )
        sba2.p0 = sba1.p0
        assert np.array_equal(sba2.sba_eq(p), eq1)
        assert np.array_equal(sba2.sba_jacobian(p).toarray(), jac1)
        assert ThreadPool.serial_run_count() == nserial
    finally:
        tpool.number_thread = nthread
    # One location at a time, as the python loop did before.
    sba1.parameter = p
    cslice = sba1.collinearity_constraint_slice
    eq = eq1[cslice]
    igc_coll.add_identity_gradient()
    ind = 0
    for i, tp in enumerate(tpcol):
        gp = sba1.ground_location(i)
        for j in range(tp.number_image):
            ic = tp.image_coordinate(j)
            if ic:
                w = np.array([1.0 / tp.line_sigma(j), 1.0 / tp.sample_sigma(j)])
                r = igc_coll.collinearity_residual(j, gp, ic) * w
                assert np.array_equal(eq[ind : ind + 2], r)
                jac = igc_coll.collinearity_residual_jacobian(j, gp, ic) * w[:, None]
                rows = slice(cslice.start + ind, cslice.start + ind + 2)
                ps = sba1.igc_coll_param_slice
                assert np.array_equal(jac1[rows, ps], jac[:, :-3])
                ts = sba1.tp_slice[i]
                if ts is not None:
                    assert np.array_equal(jac1[rows, ts], jac[:, -3:])
                ind += 2
    assert ind == len(eq)


def test_collinearity_serial_when_not_thread_safe():
    """HdfOrbit isn't marked thread safe, so asking for threads runs
    serially (counted), with the same answer."""
    igc_coll, tpcol, dem = _kepler_sba_data(hdf_orbit=True)
    assert thread_safety(igc_coll) != ThreadSafety.THREAD_SAFE
    sba = SimultaneousBundleAdjustment(igc_coll, tpcol, dem)
    eq1 = sba.sba_eq(sba.parameter)
    sba.number_task = -1
    tpool = ThreadPool.thread_pool()
    nthread = tpool.number_thread
    try:
        tpool.number_thread = 4
        nserial = ThreadPool.serial_run_count()
        assert np.array_equal(sba.sba_eq(sba.parameter), eq1)
        assert ThreadPool.serial_run_count() > nserial
    finally:
        tpool.number_thread = nthread


def test_collinearity_threads_rpc(sba):
    """The RPC connections of the sba fixture are thread safe, so this runs
    in threads, with the same answer."""
    assert thread_safety(sba.igc_coll) == ThreadSafety.THREAD_SAFE
    eq1 = sba.sba_eq(sba.parameter)
    jac1 = sba.sba_jacobian(sba.parameter).toarray()
    sba.number_task = -1
    tpool = ThreadPool.thread_pool()
    nthread = tpool.number_thread
    try:
        tpool.number_thread = 4
        nserial = ThreadPool.serial_run_count()
        assert np.array_equal(sba.sba_eq(sba.parameter), eq1)
        assert np.array_equal(sba.sba_jacobian(sba.parameter).toarray(), jac1)
        assert ThreadPool.serial_run_count() == nserial
    finally:
        tpool.number_thread = nthread
        sba.number_task = 1
