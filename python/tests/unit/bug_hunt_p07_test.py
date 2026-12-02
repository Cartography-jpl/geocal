# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P7: RSM and RPC. One
# test per finding (or part), written to the decided behavior (they were strict
# xfails until P7 fixed them). The finder's programs are in
# script/bug_hunt/findings and script/bug_hunt/candidates.
#
# The RSM rational polynomials fitted here have denominators of degree 3. With
# decision D5 (finding 205) a fit whose denominator changes sign or comes close
# to 0 over the image and height range raises; the fits are regularized
# (claude_notes/d5_regularized_fit_experiment.md), so this small push broom
# image fits without a pole.
#
# Finding 162 (check_zero_crossing) has its test in bug_hunt_p05_test.py, which
# serves both steps; 143 and 84 are P2's.
import subprocess
import sys

import numpy as np
import pytest

import geocal
from geocal import (
    FrameCoordinate,
    ImageCoordinate,
    IpiImageGroundConnection,
    KeplerOrbit,
    MemoryRasterImage,
    Rpc,
    Rsm,
    SimpleDem,
    Time,
)

T0 = "2015-02-03T10:00:00Z"
RSM_TIME_LIMIT = 300


def run_py(code: str) -> subprocess.CompletedProcess:
    """Run code after "import numpy as np; from geocal import *" in a new
    python process."""
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=RSM_TIME_LIMIT,
    )


def check_no_crash(code: str) -> None:
    """The code ends normally (a python exception it catches itself is fine),
    with no crash."""
    r = run_py(code)
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-2000:]}"
    )


def push_broom_igc(nl=257, ns=256, tol_line=None):
    t = Time.parse_time(T0)
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, ns / 2),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * (nl - 1), 7.5e-5)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return IpiImageGroundConnection(ipi, SimpleDem(), MemoryRasterImage(nl, ns))


def true_rpc():
    """The RPC of the python test fixture (python/tests/fixtures/misc_fixture.py)"""
    r = Rpc()
    r.rpc_type = Rpc.RPC_B
    r.line_offset, r.line_scale = 2881, 2921
    r.sample_offset, r.sample_scale = 13763, 14238
    r.latitude_offset, r.latitude_scale = 35.8606, 0.0209
    r.longitude_offset, r.longitude_scale = 44.9534, 0.1239
    r.height_offset, r.height_scale = 1017, 634
    return r


# --- 68, 72: the fit grid of generate_rpc ---


class RecordingIgc(geocal.ImageGroundConnection):
    """An igc that forwards to another one and records the points that
    ground_coordinate_approx_height was asked for."""

    def __init__(self, igc):
        self._igc = igc
        self.calls = []
        super().__init__(SimpleDem(), igc.image, None, "recording")

    def ground_coordinate_dem(self, ic, dem):
        return self._igc.ground_coordinate_dem(ic, dem)

    def ground_coordinate_approx_height(self, ic, h):
        self.calls.append((ic.line, ic.sample, h))
        return self._igc.ground_coordinate_approx_height(ic, h)

    def image_coordinate(self, gc):
        return self._igc.image_coordinate(gc)


def recorded_fit_grid(nl, ns, hmin, hmax):
    base = geocal.RpcImageGroundConnection(
        true_rpc_with_rest(), SimpleDem(), geocal.ConstantRasterImage(nl, ns, 0)
    )
    igc = RecordingIgc(base)
    # These small corners of the fixture RPC give an RPC with a pole, which
    # generate_rpc refuses (D5, finding 158); the grid is recorded before that
    try:
        Rpc.generate_rpc(igc, hmin, hmax)
    except RuntimeError as e:
        assert "pole" in str(e)
    return np.array(igc.calls)


def true_rpc_with_rest():
    """The fixture RPC, with its coefficients (a real, nonlinear one)."""
    import ast
    import os

    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "..", "fixtures", "misc_fixture.py")) as fh:
        src = fh.read()
    fn = next(
        n
        for n in ast.walk(ast.parse(src))
        if isinstance(n, ast.FunctionDef) and n.name == "rpc"
    )
    fn.decorator_list = []
    ns = {"Rpc": Rpc}
    exec(compile(ast.Module([fn], []), "misc_fixture", "exec"), ns)  # noqa: S102
    return ns["rpc"]()


@pytest.mark.parametrize("nl", [39, 19, 1019])
def test_f068_generate_rpc_grid_spans_the_image(nl):
    pts = recorded_fit_grid(nl, 1000, 500.0, 1500.0)
    lines = np.unique(pts[:, 0])
    # The grid reaches the last line and has no gap over a grid step (nl - 1) / 20
    assert lines.max() == nl - 1
    assert np.diff(lines).max() <= (nl - 1) / 20 + 1e-9


def test_f072_generate_rpc_grid_reaches_max_height():
    pts = recorded_fit_grid(1000, 1000, 500.0, 1500.0)
    heights = np.unique(pts[:, 2])
    assert heights.min() == pytest.approx(500.0)
    assert heights.max() == pytest.approx(1500.0)


# Passes since P5 (finding 39): with the ground points solved to 0.01 pixel,
# the generated RPC reproduces this connection to 0.002 pixel (it was 31 and
# 165 pixels off). The check of D5 (a pole inside the domain raises) is still
# P7's: the denominators' z terms here are -2.03 and -1.55.
def test_f158_generate_rpc_pole_in_image():
    # D5: after the grid is reworked, an RPC with a pole raises (not silent);
    # one that doesn't must reproduce the connection
    igc = geocal.RpcImageGroundConnection(
        true_rpc_with_rest(), SimpleDem(), geocal.ConstantRasterImage(1001, 1001, 0)
    )
    try:
        rg = Rpc.generate_rpc(igc, 500.0, 1500.0)
    except RuntimeError:
        return
    worst = 0.0
    for h in (500.0, 1000.0, 1500.0):
        for ln in np.linspace(0, 1000, 41):
            for smp in np.linspace(0, 1000, 41):
                gp = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h)
                ic = rg.image_coordinate(gp)
                worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
    assert worst < 0.5


# --- 103: Rsm.ground_coordinate with a planet converter and PlanetSimpleDem ---


def test_f103_rsm_planet_simple_dem():
    check_no_crash(
        """
r = Rpc()
r.rpc_type = Rpc.RPC_B
r.line_offset, r.line_scale = 2881, 2921
r.sample_offset, r.sample_scale = 13763, 14238
r.latitude_offset, r.latitude_scale = 35.8606, 0.0209
r.longitude_offset, r.longitude_scale = 44.9534, 0.1239
r.height_offset, r.height_scale = 1017, 634
r.line_numerator = [0.0, 0.0, -1.0] + [0.0] * 17
r.line_denominator = [1.0] + [0.0] * 19
r.sample_numerator = [0.0, 1.0] + [0.0] * 18
r.sample_denominator = [1.0] + [0.0] * 19
rp = RsmRationalPolynomial(3, 3, 3, 3, 3, 3)
rp.set_rpc_coeff(r)
ic = ImageCoordinate(1000, 2000)
rsm = Rsm(rp, PlanetocentricConverter(499))
want = rsm.ground_coordinate_z(ic, 1000)
got = rsm.ground_coordinate(ic, PlanetSimpleDem(1000, 499))
assert distance(want, got) < 1e-3, distance(want, got)
"""
    )


# --- 104: a single section RsmGrid read from its TRE ---


def from_tre(rsm, cls):
    """As geocal_nitf_rsm.py after_read_hook does it."""
    r = Rsm(geocal.RsmId.read_tre_string(rsm.rsm_id.tre_string()))
    r.rsm_base = cls.read_tre_string(rsm.rsm_base.tre_string())
    return r


def test_f104_rsm_grid_from_tre_valid_range():
    igc = push_broom_igc()
    rsm = Rsm(geocal.RsmGrid(20, 20, 5), geocal.GeodeticRadianConverter())
    rsm.fit(igc, 0.0, 1000.0)
    rsm2 = from_tre(rsm, geocal.RsmGrid)
    b = rsm2.rsm_base
    assert (b.min_line, b.max_line) == (rsm.rsm_base.min_line, rsm.rsm_base.max_line)
    assert (b.min_sample, b.max_sample) == (
        rsm.rsm_base.min_sample,
        rsm.rsm_base.max_sample,
    )
    img = igc.image
    for ln, smp in ((10.0, 20.0), (128.0, 128.0), (250.0, 250.0)):
        gp = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 500)
        ic, valid = rsm2.image_coordinate(gp)
        assert valid
        ic0, _ = rsm.image_coordinate(gp)
        assert ic.line == pytest.approx(ic0.line, abs=0.05)
        assert ic.sample == pytest.approx(ic0.sample, abs=0.05)
        rigc = geocal.RsmImageGroundConnection(rsm2, SimpleDem(500), img)
        ic2 = rigc.image_coordinate(gp)
        assert ic2.line == pytest.approx(ln, abs=0.1)


# --- 105: RsmGrid.tre_string and the int overflow ---


def test_f105_rsm_grid_tre_string_overflow():
    nl, nfrac = 257, 7
    igc = push_broom_igc(nl, 256)
    g = geocal.RsmGrid(8, 8, 3, False, 11, 11, nfrac, nfrac)
    g.fit(igc, geocal.GeodeticRadianConverter(), 0.0, 1000.0, 0, nl - 1, 0, 255)
    try:
        s = g.tre_string()
    except RuntimeError:
        return  # refusing is a right answer; so is writing it correctly
    g2 = geocal.RsmGrid.read_tre_string(s)
    assert np.nanmax(np.abs(g.line_grid - g2.line_grid)) < 1e-5
    assert np.nanmax(np.abs(g.sample_grid - g2.sample_grid)) < 1e-5


# --- 106: RsmMultiSection section size ---


def truncating_size():
    return next(
        (n, k) for n in range(300, 20001) for k in range(2, 8) if int(n / k * k) != n
    )


def test_f106_multi_section_fit_start_last_line():
    n, k = truncating_size()
    igc = push_broom_igc(n, n)
    conv = geocal.GeodeticRadianConverter()
    proto = geocal.RsmRationalPolynomial(2, 2, 2, 1, 1, 1, -1, -1, 10, 10, 5, 0)
    ms = geocal.RsmMultiSection(n, n, k, k, proto)
    rsm = Rsm(ms, conv)
    data = rsm.generate_data(igc, 0.0, 1000.0, 60, 60, 5, 0)
    ms.fit_start(data)
    assert ms.max_line == n - 1
    assert ms.max_sample == n - 1


def test_f106_multi_section_clone_section_size():
    n, k = truncating_size()
    proto = geocal.RsmRationalPolynomial(2, 2, 2, 1, 1, 1, -1, -1, 10, 10, 5, 0)
    ms = geocal.RsmMultiSection(n, n, k, k, proto)
    c = ms.clone()
    assert c.number_line_per_section == pytest.approx(ms.number_line_per_section)
    assert c.number_sample_per_section == pytest.approx(ms.number_sample_per_section)


# --- 107: Rsm.fill_in_ground_domain_vertex ---


def rsm_with_domain(conv_name):
    # A frame camera with fixed orbit data in Ecr. (The push broom's
    # KeplerOrbit goes through the Eci to Ecr conversion, which depends on
    # whether SPICE is set up; with it, as in make installcheck, the image's
    # footprint is rotated so that Rsm.fill_in_ground_domain_vertex's corner
    # ordering falls back to the bounding box, a limitation of its own.)
    t = Time.time_pgs(100)
    od = geocal.QuaternionOrbitData(
        t + 50.0,
        geocal.Ecr(6340038.96377099, -3153209.32145001, -371293.463374568),
        [-7414.2, 1101.67, -7485.97],
        geocal.Quaternion_double(0.167454, 0.528917, -0.440527, -0.705791),
    )
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        300,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(150, 128),
    )
    igc = geocal.OrbitDataImageGroundConnection(
        od, cam, SimpleDem(), MemoryRasterImage(300, 256)
    )
    if conv_name == "geodetic":
        conv = geocal.GeodeticRadianConverter()
    else:
        conv = geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
    rsm = Rsm(geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3), conv)
    rsm.fit(igc, 100.3, 900.7)
    return igc, rsm, conv


def test_f107_rsm_id_full_size():
    igc, rsm, _ = rsm_with_domain("geodetic")
    assert rsm.rsm_id.full_number_line == igc.number_line
    assert rsm.rsm_id.full_number_sample == igc.number_sample


def test_f107_rsm_id_ground_domain_not_bounding_box():
    _, rsm, conv = rsm_with_domain("geodetic")
    b = rsm.rsm_base
    v = np.array(
        [
            np.array(conv.convert_to_coordinate(g))
            for g in rsm.rsm_id.ground_domain_vertex
        ]
    )
    box = np.array(
        [
            [x, y, z]
            for z in (b.min_z, b.max_z)
            for y in (b.min_y, b.max_y)
            for x in (b.min_x, b.max_x)
        ]
    )
    assert not np.allclose(v, box, rtol=1e-12, atol=1e-9)


def test_f107_local_z_dem_keeps_fraction():
    _, _, conv = rsm_with_domain("local")
    assert geocal.LocalZDem(conv, 100.5).z == pytest.approx(100.5)


# --- 108: the grid fit at the image edge ---


def fit_points(igc, nl, ns, h0, h1):
    lines = [0, 0.5, 17.3, nl / 2 + 0.37, nl - 1.5, nl - 1]
    samples = [0, 0.5, 23.7, ns / 2 + 0.41, ns - 1.5, ns - 1]
    heights = [h0, h0 + 1, (h0 + h1) / 2 + 3.3, h1 - 1, h1]
    return [
        (ln, smp, h, igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h))
        for ln in lines
        for smp in samples
        for h in heights
    ]


def test_f108_rsm_grid_fit_at_image_edge():
    nl, ns = 300, 256
    igc = push_broom_igc(nl, ns)
    rsm = Rsm(geocal.RsmGrid(30, 30, 5), geocal.GeodeticRadianConverter())
    rsm.fit(igc, 0.0, 1000.0)
    worst = 0.0
    for ln, smp, _, gp in fit_points(igc, nl, ns, 0.0, 1000.0):
        ic, valid = rsm.image_coordinate(gp)
        if valid and not np.isnan(ic.line):
            worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
    assert worst < 0.1


# --- 109: the ends of the fitted height range (D2: closed) ---


def test_f109_rational_polynomial_max_height_valid():
    nl, ns = 300, 256
    igc = push_broom_igc(nl, ns)
    rsm = Rsm(
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        geocal.GeodeticRadianConverter(),
    )
    rsm.fit(igc, 0.0, 1000.0)
    rigc = geocal.RsmImageGroundConnection(rsm, SimpleDem(1000.0), igc.image)
    for ln in np.linspace(10.3, nl - 11.3, 5):
        for smp in np.linspace(10.3, ns - 11.3, 5):
            g = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 1000.0)
            gp = geocal.Geodetic(g.latitude, g.longitude, 1000.0)
            _ic, valid = rsm.image_coordinate(gp)
            assert valid
            ic2 = rigc.image_coordinate(gp)
            assert ic2.line == pytest.approx(ln, abs=0.1)


def test_f109_grid_min_height_not_nan():
    nl, ns = 300, 256
    igc = push_broom_igc(nl, ns)
    rsm = Rsm(geocal.RsmGrid(30, 30, 5), geocal.GeodeticRadianConverter())
    rsm.fit(igc, 0.0, 1000.0)
    base = rsm.rsm_base
    base.extrapolate_y_direction()
    base.extrapolate_x_direction()
    base.extrapolate_z_direction()
    n_nan = 0
    for ln in np.linspace(10.3, nl - 11.3, 10):
        for smp in np.linspace(10.3, ns - 11.3, 10):
            g = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 0.0)
            gp = geocal.Ecr(geocal.Geodetic(g.latitude, g.longitude, 0.0))
            ic, _ = rsm.image_coordinate(gp)
            n_nan += bool(np.isnan(ic.line))
    assert n_nan == 0


# --- 110: a section fit keeps points from outside the section ---


def test_f110_rational_polynomial_section_fit():
    nl, ns = 300, 256
    h0, h1 = 0.0, 1000.0
    igc = push_broom_igc(nl, ns)
    conv = geocal.GeodeticRadianConverter()

    def rp():
        return geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3)

    def err(p, l0, l1, s0, s1):
        worst = 0.0
        for ln in np.linspace(l0 + 0.37, l1 - 0.41, 9):
            for smp in np.linspace(s0 + 0.29, s1 - 0.33, 9):
                for h in (h0 + 1, 503.3, h1 - 1):
                    gp = igc.ground_coordinate_approx_height(
                        ImageCoordinate(ln, smp), h
                    )
                    x, y, z = conv.convert_to_coordinate(gp)
                    ic = p.image_coordinate(x, y, z)
                    worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
        return worst

    rsm = Rsm(rp(), conv)
    # The section of finding 110 where the difference is largest (0.15 pixel
    # against 0.009); the first section's (0.021 against 0.007) is too close
    # to the factor 2 for a strict xfail.
    l0, l1, s0, s1 = 195, 299, 0, 133
    a = rp()
    a.fit(igc, conv, h0, h1, l0, l1, s0, s1)
    data = rsm.generate_data(igc, h0, h1, 20, 20, 20, 20, l0, l1, s0, s1)
    b = rp()
    b.fit_data(data, l0, l1, s0, s1)
    # fit is said to be the same algorithm as fit_data(generate_data). Since
    # D5's fit (P7) both are about 0.0012 pixel here, so this no longer tells
    # the old fit from the new: test_f110_section_fit_ignores_outside does
    # (P16 S56).
    assert err(a, l0, l1, s0, s1) < 2 * err(b, l0, l1, s0, s1) + 1e-3


class _WrongOutsideSection(geocal.ImageGroundConnection):
    """A connection that is push_broom_igc inside lines l0 to l1, and moves
    every image coordinate outside them 40 lines further away. A section fit
    over l0 to l1 that uses only points in the section doesn't see the
    difference; one that keeps points from outside it (finding 110) fits
    the wrong lines too."""

    def __init__(self, igc, l0, l1):
        super().__init__(igc.dem, igc.image, None, "wrong outside", None, None)
        self.igc = igc
        self.l0 = l0
        self.l1 = l1

    def ground_coordinate_dem(self, ic, dem):
        return self.igc.ground_coordinate_dem(ic, dem)

    def ground_coordinate_approx_height(self, ic, h):
        return self.igc.ground_coordinate_approx_height(ic, h)

    def image_coordinate(self, gc):
        ic = self.igc.image_coordinate(gc)
        if ic.line < self.l0:
            ic.line -= 40
        elif ic.line > self.l1:
            ic.line += 40
        return ic


def test_f110_section_fit_ignores_outside():
    """S56: a case that tells the section fit of finding 110 from the old
    one. The old fit kept the second pass points outside the section, here
    40 lines wrong, and was off by pixels; the fit of the section alone
    is as good as the one of the plain connection."""
    l0, l1, s0, s1 = 100, 160, 0, 255
    pb = push_broom_igc(257, 256)
    igc = _WrongOutsideSection(pb, l0, l1)
    conv = geocal.GeodeticRadianConverter()
    # The second pass grid has points outside the section (lines from
    # about 99 to 161), which the fit must leave out
    p = geocal.RsmRationalPolynomial(3, 3, 3, 1, 1, 1, 3, 1)
    p.fit(igc, conv, 0.0, 1000.0, l0, l1, s0, s1)
    pref = geocal.RsmRationalPolynomial(3, 3, 3, 1, 1, 1, 3, 1)
    pref.fit(pb, conv, 0.0, 1000.0, l0, l1, s0, s1)
    worst = 0.0
    for ln in np.linspace(l0 + 0.37, l1 - 0.41, 9):
        for smp in np.linspace(s0 + 0.29, s1 - 0.33, 9):
            for h in (1.0, 503.3, 999.0):
                gp = pb.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h)
                x, y, z = conv.convert_to_coordinate(gp)
                ic = p.image_coordinate(x, y, z)
                icref = pref.image_coordinate(x, y, z)
                worst = max(
                    worst, abs(ic.line - icref.line), abs(ic.sample - icref.sample)
                )
    assert worst < 1e-6


# --- 111: RsmDirectCovarianceA and NPART ---


def test_f111_direct_covariance_a_add_image():
    igc = push_broom_igc()
    rsm = Rsm(
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        geocal.GeodeticRadianConverter(),
    )
    rsm.fit(igc, 0.0, 1000.0)
    d = geocal.RsmDirectCovarianceA(igc, rsm.rsm_id, "", False, True)
    cov = np.diag(np.arange(1.0, 8.0))
    d.add_image("image 1", 3)
    d.add_image("image 2", 4)
    d.covariance = cov
    s = d.tre_string()
    d2 = geocal.RsmDirectCovarianceA.read_tre_string(s)
    assert np.allclose(d2.covariance, cov)


# --- 140 (second half): RsmAdjustableParameterB with powers and no parameters ---

ADJ_SETUP = """
t = Time.parse_time("2015-02-03T10:00:00Z")
cam = QuaternionCamera(Quaternion_double(1, 0, 0, 0), 1, 256, 2e-3, 2e-3, 2.85e3,
                       FrameCoordinate(0, 128))
tt = ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = IpiImageGroundConnection(ipi, SimpleDem(), MemoryRasterImage(257, 256))
rsm = Rsm(RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3), GeodeticRadianConverter())
rsm.fit(igc, 0, 1000)
adj = RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
gp = igc.ground_coordinate_approx_height(ImageCoordinate(100, 100), 500)
"""

SET_POWERS = """
adj.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
adj.col_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
"""


def test_f140_adjustable_parameter_b_no_parameters_image_coordinate():
    # A python exception is the right answer (the sizes are checked); a crash is not
    code = (
        ADJ_SETUP
        + "try:\n"
        + "".join("    " + ln + "\n" for ln in SET_POWERS.strip().splitlines())
        + "    rsm.rsm_adjustable_parameter = adj\n    rsm.image_coordinate(gp)\n"
        + "except RuntimeError:\n    pass\n"
    )
    check_no_crash(code)


def test_f140_adjustable_parameter_b_no_parameters_tre():
    # Either the size is checked (an exception before the TRE is written), or
    # what is written reads back
    code = (
        ADJ_SETUP
        + "try:\n"
        + "".join("    " + ln + "\n" for ln in SET_POWERS.strip().splitlines())
        + "    s = adj.tre_string()\n"
        + "except RuntimeError:\n    raise SystemExit(0)\n"
        + "a2 = RsmAdjustableParameterB.read_tre_string(s)\n"
        + "assert a2.number_parameter == adj.number_parameter\n"
    )
    check_no_crash(code)


# --- 163: RsmBParameterDesc power table ---

POWER_SETUP = """
t = Time.parse_time("2015-02-03T10:00:00Z")
cam = QuaternionCamera(Quaternion_double(1, 0, 0, 0), 1, 256, 2e-3, 2e-3, 2.85e3,
                       FrameCoordinate(0, 128))
tt = ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = IpiImageGroundConnection(ipi, SimpleDem(), MemoryRasterImage(257, 256))
rsm = Rsm(RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3), GeodeticRadianConverter())
rsm.fit(igc, 0, 1000)
gp = igc.ground_coordinate_approx_height(ImageCoordinate(230, 240), 900)
ic0, _ = rsm.image_coordinate(gp)
def dline(pw):
    adj = RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
    adj.row_power = np.array([pw], dtype=int)
    adj.col_power = np.array([[0, 0, 0]], dtype=int)
    adj.parameter = np.array([1.0, 0.0])
    rsm.rsm_adjustable_parameter = adj
    ic, _ = rsm.image_coordinate(gp)
    return ic.line - ic0.line
x3 = dline([3, 0, 0])
"""


@pytest.mark.parametrize(
    "power,expected",
    [
        ("[6, 0, 0]", "x3 * x3"),
        ("[9, 0, 0]", "x3**3"),
        ("[0, 0, 7]", "dline([0, 0, 1]) ** 7"),
    ],
)
def test_f163_power_beyond_the_table(power, expected):
    # The term p * x^6 (or an error for a power the TRE can't hold)
    check_no_crash(
        POWER_SETUP
        + f"try:\n    got = dline({power})\nexcept RuntimeError:\n    got = None\n"
        + f"want = {expected}\n"
        + "assert got is None or abs(got - want) <= 1e-6 * abs(want) + 1e-12, (got, want)\n"
    )


# --- 164: RsmBUnmodeledCovariance with a size other than 2 x 2 ---


@pytest.mark.parametrize("n", [3, 1])
def test_f164_unmodeled_covariance_size(n):
    igc = push_broom_igc()
    rsm = Rsm(
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        geocal.GeodeticRadianConverter(),
    )
    rsm.fit(igc, 0.0, 1000.0)
    cov = geocal.RsmIndirectCovarianceB(igc, 0, 1000, rsm.rsm_id, "t")
    c = np.diag(np.arange(1.0, n + 1)) + 0.1
    # Only 2 x 2 (line and sample) is meaningful: an error for the others, at
    # the constructor, the assignment or the TRE
    with pytest.raises(RuntimeError):
        u = geocal.RsmBUnmodeledCovariance(c, 1, 0, 0, 10, 2, 0.1, 0.2, 11)
        cov.unmodeled_covariance = u
        cov.tre_string()


# --- 168: Rpc.fit from python ---


def test_f168_rpc_fit_with_a_python_set():
    # The fixture RPC and its image (generate_rpc of the small push broom
    # has a pole since P7, D5), with its line offset moved by 2 lines
    true = true_rpc_with_rest()
    igc = geocal.RpcImageGroundConnection(
        true, SimpleDem(), geocal.ConstantRasterImage(5762, 27526, 0)
    )
    rpc = Rpc(true)
    rpc.line_offset = rpc.line_offset + 2
    gcs, ics = [], []
    for i in range(30):
        ln, smp = 190.0 * i + 5, 900.0 * ((i * 7) % 30) + 10
        ic = ImageCoordinate(ln, smp)
        gcs.append(igc.ground_coordinate_approx_height(ic, 500.0 + 100.0 * (i % 9)))
        ics.append(ic)
    test_ic = ImageCoordinate(2000, 13000)
    test_gc = igc.ground_coordinate_approx_height(test_ic, 1000)
    assert abs(rpc.image_coordinate(test_gc).line - test_ic.line) > 1.0
    rpc.fit_line_numerator = [True] + [False] * 19
    rpc.fit_sample_numerator = [True] + [False] * 19
    blunder: set[int] = {99}
    res = rpc.fit(gcs, ics, [0.1] * len(ics), [0.1] * len(ics), blunder)
    assert abs(rpc.image_coordinate(test_gc).line - test_ic.line) < 0.01
    # The set is filled in place (here: no blunders) and returned
    assert blunder == set()
    assert res is blunder
    # It can be left out
    assert rpc.fit(gcs, ics, [0.1] * len(ics), [0.1] * len(ics)) == set()


# --- 202, 207: NGA's RSM samples (on frenchpeas and rifle only) ---


def nga_sample(name):
    import os

    for d in (
        os.environ.get("BH_SAMPLERSM", ""),
        "/data2/smythdata/SampleRsm",
        "/bigdata/smyth/SampleRsm",
    ):
        if d and os.path.exists(os.path.join(d, name)):
            return os.path.join(d, name)
    pytest.skip(f"NGA's RSM sample {name} isn't here")


def test_f202_f207_nga_multi_section_grid_offsets():
    # i_6130e: a rational polynomial plus a 3 section grid, whose RSMGGA
    # planes have nonzero x offsets and different numbers of points
    pynitf = pytest.importorskip("pynitf")
    f = pynitf.NitfFile(nga_sample("i_6130e.ntf"))
    rsm = f.image_segment[0].rsm
    assert isinstance(rsm.rsm_base, geocal.RsmRpPlusGrid)
    assert isinstance(rsm.rsm_base.correction_grid, geocal.RsmMultiSection)
    # Round trip in geocal's own evaluation
    ic = ImageCoordinate(5000, 4000)
    gp = rsm.ground_coordinate_z(ic, 0)
    ic2, _ = rsm.image_coordinate(gp)
    assert ic2.line == pytest.approx(ic.line, abs=0.01)
    assert ic2.sample == pytest.approx(ic.sample, abs=0.01)


def test_f202_unreadable_rsm_tre_error():
    # i_6130d's RSMGGA TREs are damaged (k92): a clear error, not a bare
    # AttributeError
    pynitf = pytest.importorskip("pynitf")
    fname = nga_sample("i_6130d.ntf")
    with pytest.warns(Warning), pytest.raises(RuntimeError, match="RSMGGA"):
        pynitf.NitfFile(fname).image_segment[0].rsm  # noqa: B018


def test_p7_north_up_ground_domain_vertex():
    # A regression of P7 found in P8: for an exactly north up image the
    # lower left corner search of fill_in_ground_domain_vertex(igc, ...)
    # stopped at the upper left corner (its neighbours tie in x and y), so
    # the vertices broke the RSMIDA order (V1X < V2X, V1Y < V3Y) and the
    # TRE writer refused them. The vertices are the image's own corners.
    r = geocal.Rpc()
    r.rpc_type = geocal.Rpc.RPC_B
    r.line_offset, r.line_scale = 50, 50
    r.sample_offset, r.sample_scale = 50, 50
    r.latitude_offset, r.latitude_scale = 35, 0.1
    r.longitude_offset, r.longitude_scale = -118, 0.1
    r.height_offset, r.height_scale = 100, 500
    ln, ld, sn, sd = ([0.0] * 20 for _ in range(4))
    ln[2], sn[1], ld[0], sd[0] = -1.0, 1.0, 1.0, 1.0
    r.line_numerator, r.line_denominator = ln, ld
    r.sample_numerator, r.sample_denominator = sn, sd
    igc = geocal.RpcImageGroundConnection(
        r, geocal.SimpleDem(), geocal.MemoryRasterImage(100, 100, 0)
    )
    rp = geocal.RsmRationalPolynomial(2, 2, 2, 2, 2, 2, 2, 2)
    conv = geocal.GeodeticRadianConverter()
    rp.fit(igc, conv, -400, 600, 0, 100, 0, 100)
    rsm = geocal.Rsm(rp, conv)
    rsm.fill_in_ground_domain_vertex(igc, -400, 600)
    v = [conv.convert_to_coordinate(g) for g in rsm.rsm_id.ground_domain_vertex]
    assert v[0][0] < v[1][0] and v[0][1] < v[2][1] and v[0][2] < v[4][2]
    # Not the bounding cube: the lower left corner is the image's
    # (line 99.5 is the bottom edge, latitude about 35 - 0.1)
    assert v[0][1] == pytest.approx(np.deg2rad(35 - 0.1 * 49.5 / 50), rel=1e-4)
    rsm.rsm_id.tre_string()  # the TRE writer accepts the order


# --- 206, 208: the RSMGGA interpolation order ---


def _fitted_grid(r, order=None):
    from geocal import GeodeticRadianConverter, RpcImageGroundConnection

    igc = RpcImageGroundConnection(
        r,
        SimpleDem(),
        MemoryRasterImage(int(r.line_offset * 2), int(r.sample_offset * 2), 0),
    )
    g = geocal.RsmGrid(15, 15, 6, False, 8, 8)
    if order is not None:
        g.interpolation_order = order
    rsm = Rsm(g, GeodeticRadianConverter())
    hmin = r.height_offset - r.height_scale
    hmax = r.height_offset + r.height_scale
    rsm.fit(igc, hmin, hmax)
    return igc, rsm, (hmin, hmax)


def test_f206_grid_tre_writes_its_order(rpc):
    # INTORD (offset 168 of the TRE string) was always "1", whatever the
    # interpolation; it is the grid's order now, and is read back
    g = geocal.RsmGrid(5, 6, 4)
    assert g.interpolation_order == 3
    _, rsm, _ = _fitted_grid(rpc)
    g = rsm.rsm_base
    assert g.interpolation_order == 3
    for order in (1, 2, 3):
        g.interpolation_order = order
        t = g.tre_string()
        assert t[168] == str(order)
        assert geocal.RsmGrid.read_tre_string(t).interpolation_order == order
    t = g.tre_string()
    with pytest.raises(RuntimeError, match="interpolation order"):
        geocal.RsmGrid.read_tre_string(t[:168] + "0" + t[169:])
    with pytest.raises(RuntimeError, match="interpolation order"):
        g.interpolation_order = 4
    # The order is pickled
    import pickle

    g.interpolation_order = 1
    assert pickle.loads(pickle.dumps(g)).interpolation_order == 1


def test_f206_nitf_round_trip_keeps_order(isolated_dir, rpc):
    pynitf = pytest.importorskip("pynitf")
    import geocal.geocal_nitf_rsm  # noqa: F401

    igc, rsm, _ = _fitted_grid(rpc, order=2)
    rsm.fill_in_ground_domain_vertex(igc, 400, 1600)
    f = pynitf.NitfFile()
    img = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
    for i in range(9):
        for j in range(10):
            img[0, i, j] = i * 10 + j
    f.image_segment.append(pynitf.NitfImageSegment(img))
    f.image_segment[0].rsm = rsm
    f.write("grid_order.ntf")
    r2 = pynitf.NitfFile("grid_order.ntf").image_segment[0].rsm
    assert r2.rsm_base.interpolation_order == 2


def test_f208_order3_at_least_as_accurate_as_order2(rpc):
    # A grid fitted to the real RPC fixture on a coarse grid, evaluated at
    # random points against the RPC: the default order 3 is at least as
    # good as 2 and much better than 1 (gridorder.py: max 0.0097, 0.015 and
    # 1.45 pixel)
    from geocal import GeodeticRadianConverter

    igc, rsm, hr = _fitted_grid(rpc)
    g = rsm.rsm_base
    conv = GeodeticRadianConverter()
    rng = np.random.default_rng(1)
    pts = []
    for _ in range(400):
        ln = rng.uniform(0, igc.number_line - 1)
        smp = rng.uniform(0, igc.number_sample - 1)
        h = rng.uniform(*hr)
        gc = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h)
        pts.append((ln, smp, *conv.convert_to_coordinate(gc)))
    err = {}
    for order in (1, 2, 3):
        g.interpolation_order = order
        e = []
        for ln, smp, x, y, z in pts:
            ic = g.image_coordinate(x, y, z)
            e.append(max(abs(ic.line - ln), abs(ic.sample - smp)))
        err[order] = (max(e), np.sqrt(np.mean(np.square(e))))
    assert err[3][0] <= err[2][0]
    assert err[3][1] <= err[2][1]
    assert err[3][0] < 0.02
    assert err[1][0] > 0.5


def _independent():
    import os

    d = os.path.join(os.path.dirname(__file__), "..", "..", "..", "script", "bug_hunt")
    if not os.path.exists(os.path.join(d, "rsm_samples_independent.py")):
        pytest.skip("script/bug_hunt/rsm_samples_independent.py isn't here")
    sys.path.insert(0, os.path.abspath(d))
    try:
        import rsm_samples_independent
    finally:
        sys.path.pop(0)
    return rsm_samples_independent


@pytest.mark.parametrize("case", [4, 5])
def test_f208_nga_order3_grids_agree_with_independent(case):
    # NGA's order 3 grids (case 4 from Case4_parsed.txt, its NITF is
    # damaged; case 5 i_6130e) evaluated by geocal and by the independent
    # numpy evaluator of the TREs, at points anywhere in the grid: the
    # cells at its edges, past its last node, and next to and outside of
    # the extent of each plane included (the planes have per plane
    # offsets and sizes; geocal shifts its window inside each plane's
    # extent, as the evaluator does). geocal was a 3 point interpolation
    # (0.17 pixel off on case 4), then fell back to a lower order at the
    # edges of the planes (1.09 pixel at case 4's outside corner). A point
    # far outside of a plane is a long extrapolation (case 4's x offsets
    # run 0 to -11): values to 4e4 pixel, where the two differ by round
    # off, 1e-9 of the value.
    ind = _independent()
    if case == 4:
        tres = ind.read_tres_parsed(nga_sample("Case4_parsed.txt"))
    else:
        tres = ind.read_tres(nga_sample("i_6130e.ntf"))
    rng = np.random.default_rng(case)
    nchecked = 0
    nedge = 0
    nplane_edge = 0
    worst = 0.0
    for tag, s in tres:
        if tag != "RSMGGA":
            continue
        ig = ind.Grid(s)
        assert ig.intord == 3
        g = geocal.RsmGrid.read_tre_string(s)
        assert g.interpolation_order == 3
        lg = np.array(g.line_grid)
        nx, ny, nz = lg.shape
        for _ in range(600):
            u, v, w = (
                rng.uniform(0, nx - 0.1),
                rng.uniform(0, ny - 0.1),
                rng.uniform(0, nz - 0.1),
            )
            win = np.ix_(
                ind.window(u, 3, nx), ind.window(v, 3, ny), ind.window(w, 3, nz)
            )
            if np.isnan(lg[win]).any():
                nplane_edge += 1
            i, j, k = int(u), int(v), int(w)
            if min(i, j, k) < 1 or i > nx - 3 or j > ny - 3 or k > nz - 3:
                nedge += 1
            x = g.x_start + g.x_delta * u
            y = g.y_start + g.y_delta * v
            z = g.z_start + g.z_delta * w
            ic = g.image_coordinate(x, y, z)
            r, c = ig(x, y, z)
            d = max(abs(ic.line - r), abs(ic.sample - c))
            worst = max(worst, d / max(1.0, 1e-3 * max(abs(r), abs(c))))
            nchecked += 1
    assert nchecked == 1800
    assert nedge > 50
    assert nplane_edge > 300
    assert worst < 1e-6
