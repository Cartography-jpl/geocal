import io
import logging
import pickle
from multiprocessing import Pool
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pytest
from conftest import manual
from fixtures.require_check import require_serialize

from geocal import (
    Geodetic,
    IgcArray,
    ImageCoordinate,
    ThreadPool,
    TiePoint,
    TiePointCollect,
    TiePointCollectFM,
    VicarImageGroundConnection,
    VicarLiteDem,
    VicarLiteRasterImage,
    distance,
    have_cv2,
    read_shelve,
)
from geocal.tie_point_collect import (
    TiePointDiagnostic,
    TiePointWrap,
    outlier_reject_ransac,
)

dr = Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data" / "Stereo"
demin = VicarLiteDem(str(dr / "nevada_elv_aoi.img"), True)
igc1 = VicarImageGroundConnection(str(dr / "10MAY21-1.img"), demin)
igc2 = VicarImageGroundConnection(str(dr / "10MAY21-2.img"), demin)
igc3 = VicarImageGroundConnection(str(dr / "10MAY21-3.img"), demin)
igc_coll = IgcArray([igc1, igc2, igc3])
gaoi = VicarLiteRasterImage(str(dr / "aoi.img")).map_info
ref_img = VicarLiteRasterImage(str(dr / "nevada_doq_aoi.img"))

tp_collect = TiePointCollect(igc_coll)


def test_tp():
    ic = igc1.image_coordinate(demin.surface_point(gaoi.ground_coordinate(550, 550)))
    ic.line = round(ic.line)
    ic.sample = round(ic.sample)
    tp, _diag = tp_collect.tie_point(ic)
    assert (
        distance(
            tp.ground_location, Geodetic(36.7731575234, -116.116743146, 1276.36490196)
        )
        < 0.1
    )


@require_serialize
def test_tie_point_grid():
    with Pool() as pool:
        tpcol, diag = tp_collect.tie_point_grid(10, 10, aoi=gaoi, dem=demin, pool=pool)
    print(tpcol)
    diag.print_report()
    assert len(tpcol) == 95


@require_serialize
def test_pickle():
    _ = pickle.dumps(tp_collect)


@manual  # interactive display (plt.show)
def test_show_image():
    tp, _diag = tp_collect.tie_point(ImageCoordinate(500, 500))
    tp.display(igc_coll)
    plt.show()


# Data is way too big to check into source, so we put it here. This means
# we can only tests that depend on this on pistol. We may fold this into
# the afids data area at some point.
# This takes about 2 minutes to run. This isn't that long, but is a bit too
# long for a unit test. So normally skip this.
@pytest.mark.skip(
    reason="Takes about 2 minutes and needs geocal_test_data (/data/geocal_test_data), so can't be verified on machines without it; the parallel part is noted as not working"
)
@require_serialize
def test_fm(geocal_test_igc, geocal_test_data):
    """Test tiepoint generation using feature matching."""
    if not have_cv2:
        pytest.skip("Need opencv2")
    igccol = read_shelve(geocal_test_igc)
    ref_image = VicarLiteRasterImage(str(geocal_test_data / "ref.img"))
    tp_collect = TiePointCollectFM(
        igccol, ref_image=ref_image, max_ground_covariance=200**2
    )
    # Parallel doesn't work yet.
    pool = None
    tpcol = tp_collect.tie_point_list(pool=pool)
    print(tpcol)


def _ic_at(col, line=550, samp=550):
    """Image coordinate in image 0 of a point on the surface at the given
    pixel of the aoi."""
    ic = col.image_coordinate(
        0, demin.surface_point(gaoi.ground_coordinate(samp, line))
    )
    ic.line = round(ic.line)
    ic.sample = round(ic.sample)
    return ic


def _reproject_error(tp, igccol):
    """Largest distance in pixels between the tiepoint image coordinates and
    the projection of its ground location. Independent of how the tiepoint
    was found."""
    err = 0.0
    for i in range(tp.number_image):
        ic = tp.image_coordinate(i)
        if ic is None:
            continue
        ic2 = igccol.image_coordinate(i, tp.ground_location)
        err = max(err, abs(ic.line - ic2.line), abs(ic.sample - ic2.sample))
    return err


def test_tie_point_diagnostic():
    d = TiePointDiagnostic(3)
    d.add_tp_diag(np.array([-1, 0, 4, 0]))
    d.add_tp_diag(np.array([-1, 0, 1, 2]))
    assert d.image_match_diagnostic.shape[0] == 3
    # Image 0 was skipped (-1)
    assert d.image_match_diagnostic[0].sum() == 0
    assert d.image_match_diagnostic[1, 0] == 2
    assert d.image_match_diagnostic[2, 4] == 1
    assert d.image_match_diagnostic[2, 1] == 1
    assert d.tp_diagnostic[0] == 1
    assert d.tp_diagnostic[2] == 1
    fh = io.StringIO()
    d.print_report(fh)
    txt = fh.getvalue()
    assert "Good Match" in txt
    assert "RANSAC outlier" in txt
    # Report to a logger instead of a file
    records = []

    class Handler(logging.Handler):
        def emit(self, record):
            records.append(record.getMessage())

    log = logging.getLogger("tie_point_collect_test")
    log.setLevel(logging.INFO)
    log.addHandler(Handler())
    d.print_report(log=log)
    assert any("Good Match" in r for r in records)


def test_tie_point_consistent():
    """Tie point found by image matching should project back to the points
    it was matched at."""
    ic = _ic_at(igc_coll)
    tp, diag = tp_collect.tie_point(ic)
    assert tp is not None
    assert tp.number_image_location == 3
    assert not tp.is_gcp
    assert list(diag) == [-1, 0, 0, 0]
    assert _reproject_error(tp, igc_coll) < 2.0


def test_tie_point_map_info_avg_level():
    """Use a surface projection and an image pyramid."""
    tc = TiePointCollect(igc_coll, map_info=gaoi, avg_level=1)
    tp, _diag = tc.tie_point(_ic_at(igc_coll))
    assert tp is not None
    assert tp.number_image_location == 3
    assert _reproject_error(tp, igc_coll) < 2.0
    # Should agree with the full resolution answer to a few meters
    tp2, _ = tp_collect.tie_point(_ic_at(igc_coll))
    assert distance(tp.ground_location, tp2.ground_location) < 5.0


def test_tie_point_ref_image():
    """With a reference image we create a GCP."""
    tc = TiePointCollect(igc_coll, ref_image=ref_img)
    assert tc.number_image == 3
    ic = _ic_at(igc_coll)
    tp, _diag = tc.tie_point(ic)
    assert tp is not None
    assert tp.is_gcp
    # The GCP location is where the reference image says it is, which should
    # be close to what the image to image matching says
    tp2, _ = tp_collect.tie_point(ic)
    d = distance(tp.ground_location, tp2.ground_location)
    assert d < 30.0
    # Pickle round trip gives same result
    tc2 = pickle.loads(pickle.dumps(tc))
    tp3, _ = tc2.tie_point(ic)
    assert tp3.is_gcp
    assert distance(tp.ground_location, tp3.ground_location) < 1e-3


def test_tie_point_grid_ref_image():
    tc = TiePointCollect(igc_coll, ref_image=ref_img)
    tpcol, diag = tc.tie_point_grid(4, 4, aoi=gaoi, dem=demin)
    assert len(tpcol) > 5
    assert tpcol.number_gcp > 0
    assert diag.tp_diagnostic[0] == len(tpcol)
    # Passing in an existing diagnostic accumulates into it
    n0 = diag.tp_diagnostic.sum()
    _tpcol2, diag2 = tc.tie_point_grid(4, 4, aoi=gaoi, dem=demin, diagnostic=diag)
    assert diag2 is diag
    assert diag.tp_diagnostic.sum() == 2 * n0


def test_tie_point_grid_no_aoi():
    """Without an aoi we use feature detection on the first image."""
    tpcol, _diag = tp_collect.tie_point_grid(4, 4, border=200)
    assert len(tpcol) > 0
    # The raw images are misregistered by about a pixel (the RPC offsets
    # surface_image_to_image_match_test corrects are 0.95 and 0.97), so a
    # tie point seen in only two of the images can have a residual over
    # 1 pixel: since CcorrMatcher's fixes (Phase 11 finding 90) one such
    # point is found, with 1.42.
    for tp in tpcol:
        assert _reproject_error(tp, igc_coll) < 1.5


def test_tie_point_grid_need_dem():
    with pytest.raises(RuntimeError, match="dem"):
        tp_collect.tie_point_grid(4, 4, aoi=gaoi)


def test_tie_point_start_end_index():
    """Only match against image 1."""
    tc = TiePointCollect(igc_coll, start_image_index=1, end_image_index=2)
    tp, diag = tc.tie_point(_ic_at(igc_coll))
    assert diag[2] == -1
    assert diag[1] == 0
    assert tp.image_coordinate(2) is None


def test_single_image_collection():
    tc = TiePointCollect(IgcArray([igc1]))
    tp, diag = tc.tie_point(_ic_at(igc_coll))
    assert tp is None
    assert list(diag) == [-1, 0]


def test_outlier_reject_ransac():
    if not have_cv2:
        pytest.skip("Need opencv2")
    tpcol, _diag = tp_collect.tie_point_grid(5, 5, aoi=gaoi, dem=demin)
    n = len(tpcol)
    assert n > 10
    # Good data should lose very little
    diag2 = TiePointDiagnostic(3)
    res = outlier_reject_ransac(tpcol, diagnostic=diag2)
    assert n - 5 <= len(res) <= n
    assert diag2.tp_diagnostic[3] == n - len(res)
    # Add some gross blunders (random offsets, so they don't agree with
    # each other), which should be removed
    rng = np.random.default_rng(42)
    bad = []
    for tp in list(tpcol)[:10]:
        t = TiePoint(3)
        for i in range(3):
            ic = tp.image_coordinate(i)
            if i == 1:
                dl, ds = rng.uniform(60, 150, 2) * rng.choice([-1, 1], 2)
                ic = ImageCoordinate(ic.line + dl, ic.sample + ds)
            t.image_coordinate(i, ic, 1, 1)
        t.ground_location = tp.ground_location
        bad.append(t)
    col2 = type(tpcol)()
    col2.extend(list(tpcol) + bad)
    res2 = outlier_reject_ransac(col2)
    nbad_left = sum(1 for t in res2 if any(t is b for b in bad))
    assert len(res2) < len(col2)
    assert len(res2) - nbad_left >= n - 6
    assert nbad_left <= 3


def test_outlier_reject_ransac_ref_and_igc():
    if not have_cv2:
        pytest.skip("Need opencv2")
    tc = TiePointCollect(igc_coll, ref_image=ref_img)
    tpcol, _ = tc.tie_point_grid(5, 5, aoi=gaoi, dem=demin)
    assert tpcol.number_gcp > 0
    # Project to the surface first, using the reference image as the surface
    res = outlier_reject_ransac(tpcol, ref_image=ref_img, igccol=igc_coll)
    assert 0 < len(res) <= len(tpcol)
    # Without the reference image, a map projected image is made on the fly
    res = outlier_reject_ransac(tpcol, igccol=igc_coll)
    assert 0 < len(res) <= len(tpcol)
    # Without igccol, but with ref_image
    res = outlier_reject_ransac(tpcol, ref_image=ref_img)
    assert len(res) <= len(tpcol)


def test_tie_point_collect_fm():
    if not have_cv2:
        pytest.skip("Need opencv2")
    fm = TiePointCollectFM(igc_coll)
    tpcol = fm.tie_point_list()
    assert len(tpcol) > 10
    # Feature matching has blunders, but most should be consistent
    errs = [_reproject_error(tp, igc_coll) for tp in tpcol]
    assert np.median(errs) < 2.0


def test_tie_point_collect_fm_ref():
    if not have_cv2:
        pytest.skip("Need opencv2")
    fm = TiePointCollectFM(igc_coll, ref_image=ref_img, skip_ray_intersect=True)
    tpcol = fm.tie_point_list()
    assert tpcol.number_gcp > 0
    # GCPs are on the surface of the reference image: check against the image
    # coordinate they were found at
    for tp in tpcol:
        if tp.is_gcp:
            ic = igc1.image_coordinate(tp.ground_location)
            assert ic is not None
            break
    with pytest.raises(RuntimeError, match="reference"):
        TiePointCollectFM(igc_coll).detect_and_compute_ref(
            logging.getLogger("tie_point_collect_test")
        )


def _same_tie_points(tpcol1, tpcol2) -> None:
    assert len(tpcol1) == len(tpcol2)
    for tp1, tp2 in zip(tpcol1, tpcol2):
        assert tp1.is_gcp == tp2.is_gcp
        assert distance(tp1.ground_location, tp2.ground_location) == 0.0
        assert tp1.number_image == tp2.number_image
        for i in range(tp1.number_image):
            ic1 = tp1.image_coordinate(i)
            ic2 = tp2.image_coordinate(i)
            assert (ic1 is None) == (ic2 is None)
            if ic1 is not None:
                assert ic1.line == ic2.line and ic1.sample == ic2.sample
                assert tp1.line_sigma(i) == tp2.line_sigma(i)
                assert tp1.sample_sigma(i) == tp2.sample_sigma(i)


@pytest.mark.parametrize("use_ref", [False, True])
def test_tie_point_grid_threads(use_ref):
    """The matching is done in C++, in threads with number_task, giving
    the tie points (and diagnostics) tie_point gives one point at a
    time."""
    tc = TiePointCollect(igc_coll, ref_image=ref_img if use_ref else None)
    tpool = ThreadPool.thread_pool()
    nthread = tpool.number_thread
    try:
        tpool.number_thread = 4
        tpcol1, diag1 = tc.tie_point_grid(8, 8, aoi=gaoi, dem=demin)
        nserial = ThreadPool.serial_run_count()
        tpcol2, diag2 = tc.tie_point_grid(8, 8, aoi=gaoi, dem=demin, number_task=-1)
        assert ThreadPool.serial_run_count() == nserial
    finally:
        tpool.number_thread = nthread
    assert len(tpcol1) > 30
    _same_tie_points(tpcol1, tpcol2)
    assert np.array_equal(diag1.tp_diagnostic, diag2.tp_diagnostic)
    assert np.array_equal(diag1.image_match_diagnostic, diag2.image_match_diagnostic)
    # One point at a time, as tie_point_grid did before.
    tc_old = TiePointCollect(igc_coll, ref_image=ref_img if use_ref else None)
    iplist = []
    nline, nsamp = gaoi.number_y_pixel, gaoi.number_x_pixel
    step_line = max((nline - 200) // 8, 1)
    step_samp = max((nsamp - 200) // 8, 1)
    for ln in range(100, nline - 100, step_line):
        for smp in range(100, nsamp - 100, step_samp):
            gp = demin.surface_point(gaoi.ground_coordinate(smp, ln))
            try:
                ic = igc_coll.image_coordinate(0, gp)
            except RuntimeError:
                continue
            ic.line = round(ic.line)
            ic.sample = round(ic.sample)
            iplist.append(ic)
    tpcol3 = [tp for tp, _ in map(TiePointWrap(tc_old), iplist) if tp is not None]
    _same_tie_points(tpcol1, tpcol3)
