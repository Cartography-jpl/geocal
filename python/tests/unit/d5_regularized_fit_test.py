# Decision D5 of the Phase 11 fix plan (claude_notes/bug_hunt_fix_plan_2.md):
# the RPC and RSM rational polynomial fits are ridge regularized on the
# denominator coefficients (Tao and Hu 2001, regularizing the denominator only;
# the experiment, its review and the decisions are in
# claude_notes/d5_regularized_fit_experiment.md). These tests check the fits
# between the fit points (random points that are not fit points), the RPC00B
# TRE round trip, the error fields, and record where a single rational fit
# breaks down (the edges the maintainer asked for: igc_staring, igc_staring2,
# a frame camera, a small chip). The numbers in the comments are from
# frenchpeas, 2026-11-30.
import math

import numpy as np
import pytest
from fixtures.require_check import require_pynitf

import geocal
from geocal import (
    AircraftOrbitData,
    Ecr,
    FrameCoordinate,
    Geodetic,
    GeodeticRadianConverter,
    ImageCoordinate,
    LocalRcConverter,
    LocalRcParameter,
    MemoryRasterImage,
    OffsetImageGroundConnection,
    OrbitDataImageGroundConnection,
    Quaternion_double,
    QuaternionCamera,
    Rpc,
    Rsm,
    RsmGrid,
    RsmMultiSection,
    RsmRationalPolynomial,
    RsmRpPlusGrid,
    SimpleDem,
    Time,
)

try:
    import pynitf
except ImportError:
    pass


def random_points(igc, hmin, hmax, n=600, seed=1):
    """Image points and heights at random (not fit points), with their ground
    points from the image ground connection."""
    rng = np.random.default_rng(seed)
    res = []
    for _ in range(n):
        ln = rng.uniform(0, igc.number_line - 1)
        smp = rng.uniform(0, igc.number_sample - 1)
        h = rng.uniform(hmin, hmax)
        res.append(
            (ln, smp, igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h))
        )
    return res


def rpc_error(rpc, pts):
    """Largest line or sample error in pixels at the points"""
    worst = 0.0
    for ln, smp, gp in pts:
        ic = rpc.image_coordinate(gp)
        worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
    return worst


def rsm_error(rsm, pts):
    worst = 0.0
    for ln, smp, gp in pts:
        ic, _ = rsm.image_coordinate(gp)
        worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
    return worst


def frame_igc():
    """The frame camera of problem_rsm_test.py"""
    cam = QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        2000,
        2000,
        9.7e-7,
        9.7e-7,
        1,
        FrameCoordinate(1000, 1000),
    )
    od = AircraftOrbitData(
        Time.parse_time("2012-06-12T03:30:00Z"),
        Ecr(Geodetic(40, 125, 520e3)),
        [-1600, 5000, -5500],
        0,
        0,
        -101,
    )
    return OrbitDataImageGroundConnection(
        od, cam, SimpleDem(), MemoryRasterImage(2000, 2000)
    )


def round_trip_rpc00b(rpc, fname):
    f = pynitf.NitfFile()
    img = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
    img.subheader.idlvl = 1
    f.image_segment.append(pynitf.NitfImageSegment(img))
    f.image_segment[0].rpc = rpc
    f.write(fname)
    return pynitf.NitfFile(fname).image_segment[0].rpc


# --- RPC ---


@require_pynitf
def test_push_broom_rpc(isolated_dir, igc_two_meter_pushbroom):
    # The 2 m push broom (1025 x 1024, 0 to 2000 m): the unregularized fit had
    # a pole in the image (P7 refused it); before P7 it was 0.015 px between
    # the fit points, and 0.088 px after the RPC00B TRE's 7 digits. Now 0.0005
    # px, and the same through the TRE.
    igc = igc_two_meter_pushbroom
    rpc = Rpc.generate_rpc(igc, 0, 2000)
    pts = random_points(igc, 0, 2000)
    assert rpc_error(rpc, pts) < 0.002
    rpc2 = round_trip_rpc00b(rpc, "rpc.ntf")
    assert rpc_error(rpc2, pts) < 0.002
    # The validation error, in meters (2 m pixels): well under the TRE's
    # 0.01 m resolution here
    assert 0 <= rpc.error_bias < 0.01
    assert 0 < rpc.error_random < 0.01
    assert rpc2.error_bias == pytest.approx(0.0)
    # The default maximum error (1 pixel) passes; a tighter one refuses
    with pytest.raises(RuntimeError, match="Max_error"):
        Rpc.generate_rpc(igc, 0, 2000, Max_error=1e-6)
    Rpc.generate_rpc(igc, 0, 2000, Max_error=0.01)


def test_push_broom_rpc_conditioning(igc_two_meter_pushbroom):
    # The unregularized fit has 9 flat directions in each of the line and
    # sample fits (the near common factor of numerator and denominator); with
    # the starting regularization none
    igc = igc_two_meter_pushbroom
    rpc = Rpc.generate_rpc(igc, 0, 2000)
    ln, smp, lat, lon, h = [], [], [], [], []
    for i in np.linspace(0, igc.number_line - 1, 11):
        for j in np.linspace(0, igc.number_sample - 1, 11):
            for hv in np.linspace(0, 2000, 10):
                g = Geodetic(
                    igc.ground_coordinate_approx_height(ImageCoordinate(i, j), hv)
                )
                ln.append(i)
                smp.append(j)
                lat.append(g.latitude)
                lon.append(g.longitude)
                h.append(g.height_reference_surface)
    c0 = rpc.fit_conditioning(ln, smp, lat, lon, h)
    assert c0[0].number_flat_denominator > 5
    assert c0[1].number_flat_denominator > 5
    c1 = rpc.fit_conditioning(ln, smp, lat, lon, h, True)
    for c in c1:
        assert c.number_flat_denominator == 0
        assert c.number_flat == 0
        assert c.smallest_pixel > 0.01
        assert c.ridge_lambda == pytest.approx(
            geocal.rational_fit_lambda_start(512.0), rel=0.01
        )
    assert "FitConditioning" in str(c1[0])


def test_chip_rpc(igc_two_meter_pushbroom):
    # A 100 x 100 chip of the push broom with 0 to 2000 m (0.076 px between
    # the fit points with a pole before): 0.0004 px. (The subset needs an image
    # on the original connection to take its size.)
    igc = igc_two_meter_pushbroom
    igc.image = MemoryRasterImage(igc.number_line, igc.number_sample, 0)
    chip = OffsetImageGroundConnection(igc, 0, 0, 100, 100)
    rpc = Rpc.generate_rpc(chip, 0, 2000)
    assert rpc_error(rpc, random_points(chip, 0, 2000)) < 0.002


def test_frame_camera_rpc():
    # A frame camera is exactly rational: the regularization costs 5e-8 px
    igc = frame_igc()
    rpc = Rpc.generate_rpc(igc, -1000, 1000)
    assert rpc_error(rpc, random_points(igc, -1000, 1000, n=200)) < 1e-5


def test_real_rpc_rpc(rpc):
    # The RPC of a real RPC (the test fixture's): the denominator is needed
    # (a degree 1 denominator gives 0.28 px, none 0.15 px); 0.008 px
    igc = geocal.RpcImageGroundConnection(
        rpc,
        SimpleDem(),
        MemoryRasterImage(int(rpc.line_offset * 2), int(rpc.sample_offset * 2), 0),
    )
    r = Rpc.generate_rpc(igc, 383, 1651)
    assert rpc_error(r, random_points(igc, 383, 1651, n=300)) < 0.02


def test_staring_rpc_edges(igc_staring, igc_staring2):
    # The edges: igc_staring2 (a push broom staring near a point) as one RPC is
    # 3 px off between the fit points, as it was in 1.x; igc_staring (+-66
    # degrees) has no usable rational fit at all: the regularized search ends
    # pole free as a near polynomial, 1900 px off. With the default Max_error
    # of 1 pixel generate_rpc refuses both (it returned them, decided
    # 2026-11-30); Max_error=None returns them.
    for igc in (igc_staring2, igc_staring):
        with pytest.raises(RuntimeError, match="Max_error = 1 pixels") as e:
            Rpc.generate_rpc(igc, -100, 100)
        assert "Max_error=None" in str(e.value)
        assert "GLAS/GFM" in str(e.value)
    r2 = Rpc.generate_rpc(igc_staring2, -100, 100, Max_error=None)
    e2 = rpc_error(r2, random_points(igc_staring2, -100, 100, n=300))
    assert 0.5 < e2 < 10
    Rpc.generate_rpc(igc_staring2, -100, 100, Max_error=10)
    r = Rpc.generate_rpc(igc_staring, -100, 100, Max_error=None)
    assert rpc_error(r, random_points(igc_staring, -100, 100, n=300)) > 100
    assert r.error_random > 10


# --- RSM, the real fit path (with the second pass) ---


def test_push_broom_rsm_single_section(igc_two_meter_pushbroom):
    # Degree 3 denominators, single section: 0.0004 px between the fit points,
    # and the recorded fit error is the RMS at the cell centres
    igc = igc_two_meter_pushbroom
    rp = RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3)
    rsm = Rsm(rp, GeodeticRadianConverter())
    rsm.fit(igc, 0, 2000)
    assert rsm_error(rsm, random_points(igc, 0, 2000)) < 0.002
    assert 0 < rp.line_fit_error < 0.001
    assert 0 < rp.sample_fit_error < 0.001


def test_push_broom_rsm_multi_section(igc_two_meter_pushbroom):
    # 3 x 2 sections (each had a pole unregularized, up to 0.47 px between
    # the fit points): 0.0005 px
    igc = igc_two_meter_pushbroom
    ms = RsmMultiSection(
        igc.number_line,
        igc.number_sample,
        3,
        2,
        RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
    )
    rsm = Rsm(ms, GeodeticRadianConverter())
    rsm.fit(igc, 0, 2000)
    assert rsm_error(rsm, random_points(igc, 0, 2000)) < 0.002
    for i in range(3):
        for j in range(2):
            assert ms.section(i, j).line_fit_error < 0.001


def test_frame_camera_rsm():
    # The frame camera in local rc coordinates (a pole unregularized): 1.5e-5
    # px, the regularization's cost for an exactly rational case
    igc = frame_igc()
    rsm = Rsm(
        RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        LocalRcConverter(LocalRcParameter(igc)),
    )
    rsm.fit(igc, -1000, 1000)
    assert rsm_error(rsm, random_points(igc, -1000, 1000, n=200)) < 1e-3


def test_staring_rsm_edges(igc_staring, igc_staring2):
    # igc_staring2 as one section is 0.8 px off between the fit points; in
    # 3 x 2 sections 0.4 px at worst (0.03 px RMS). igc_staring (+-66
    # degrees) is 1400 px off as one rational polynomial: it needs a grid (or
    # many sections). The recorded fit errors show it, and the default
    # Max_error (1 pixel) refuses it; Max_error=None keeps the fit.
    def fit(igc, nsec, max_error=1.0):
        p = LocalRcParameter(igc, 0, -1, -1, LocalRcParameter.FOLLOW_LINE_FULL)
        rp = RsmRationalPolynomial(4, 4, 3, 3, 3, 3, 4, 3)
        base = (
            rp
            if nsec == (1, 1)
            else RsmMultiSection(
                igc.number_line, igc.number_sample, nsec[0], nsec[1], rp
            )
        )
        rsm = Rsm(base, LocalRcConverter(p))
        rsm.fit(igc, -100, 100, max_error)
        return rsm, base

    pts2 = random_points(igc_staring2, -100, 100, n=300)
    rsm, base = fit(igc_staring2, (1, 1))
    e1 = rsm_error(rsm, pts2)
    assert 0.2 < e1 < 3
    assert base.line_fit_error > 0.01
    rsm, _ = fit(igc_staring2, (3, 2))
    assert rsm_error(rsm, pts2) < e1
    with pytest.raises(RuntimeError, match="Max_error = 1 pixels") as e:
        fit(igc_staring, (1, 1))
    assert "Max_error=None" in str(e.value)
    assert "row section 1, column section 1" in str(e.value)
    rsm, base = fit(igc_staring, (1, 1), None)
    assert rsm_error(rsm, random_points(igc_staring, -100, 100, n=300)) > 100
    assert math.hypot(base.line_fit_error, base.sample_fit_error) > 10


def test_max_error_whole_model_only(igc_staring):
    # The default Max_error (1 pixel) is for a rational polynomial that is
    # the whole model: each section of a RsmMultiSection is checked (and the
    # message names it), RsmRpPlusGrid's rational polynomial is not (its grid
    # corrects it), whatever Max_error says.
    p = LocalRcParameter(igc_staring, 0, -1, -1, LocalRcParameter.FOLLOW_LINE_FULL)

    def rp():
        return RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3, 10, 10, 5, 10)

    ms = RsmMultiSection(igc_staring.number_line, igc_staring.number_sample, 2, 1, rp())
    rsm = Rsm(ms, LocalRcConverter(p))
    with pytest.raises(RuntimeError, match="Max_error = 1 pixels"):
        rsm.fit(igc_staring, -100, 100)
    rsm.fit(igc_staring, -100, 100, None)
    with pytest.raises(RuntimeError, match=r"row section \d, column section 1"):
        ms.fit_section(0, 0, igc_staring, LocalRcConverter(p), -100, 100, 1e-6)
    rsm = Rsm(RsmRpPlusGrid(rp(), RsmGrid(10, 10, 5)), LocalRcConverter(p))
    rsm.fit(igc_staring, -100, 100)
    rsm.fit(igc_staring, -100, 100, 1e-6)
