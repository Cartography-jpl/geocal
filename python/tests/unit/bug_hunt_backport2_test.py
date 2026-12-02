# Backport batch 8, part 1: the fixes of geocal 2.0 Phase 11 steps P2 to P9
# (claude_notes/bug_hunt_fix_plan_2.md on develop_2_0, section 8) that don't
# change a result a user gets from valid input (decision D13): crashes and
# errors become clear exceptions, a missing check is added, a leak is
# plugged, a NaN where the value is well defined. Adapted from 2.0's
# bug_hunt_p02_test.py to bug_hunt_p09_test.py. (isolated_dir changes into a
# scratch directory.) Calls that could crash the process run in a
# subprocess, so a crash is an ordinary test failure.
import os
import re
import shutil
import subprocess
import sys
import textwrap
import time

import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar

import geocal
from geocal import (
    FrameCoordinate,
    ImageCoordinate,
    IpiImageGroundConnection,
    KeplerOrbit,
    MemoryRasterImage,
    Rsm,
    SimpleDem,
    Time,
)

T0 = "2015-02-03T10:00:00Z"


def run_py(code, env=None, timeout=300):
    """Run code after "import numpy as np; from geocal import *" in a new
    python process."""
    pre = "import numpy as np\nfrom geocal import *\n"
    e = None
    if env is not None:
        e = dict(os.environ)
        e.update(env)
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=timeout,
        env=e,
    )


def check_no_crash(code):
    """The code ends normally (a python exception it catches itself is fine),
    with no crash."""
    r = run_py(code)
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-2000:]}"
    )


def push_broom_igc(nl=257, ns=256):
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


# --- 46: the gradient of x ** 0 at 0 ---


def test_f046_pow_zero_exponent_at_zero():
    x = geocal.AutoDerivativeDouble(0.0, 0, 1)
    r = x**0
    assert r.value == 1.0
    assert not np.isnan(r.gradient).any()
    assert r.gradient[0] == 0.0


# --- 145: KeplerOrbit velocity at perigee ---


def test_f145_kepler_orbit_velocity_at_perigee():
    t = Time.parse_time(T0)
    for e in (0.00128162, 0.0):
        orb = KeplerOrbit(t - 100, t + 6000, t, 7086930, e, 98.2, 255.3, 69.0, 0.0)
        v = np.array(orb.orbit_data(t).velocity_ci)
        assert np.isfinite(v).all()
        pp = np.array(orb.position_ci(t + 1.0).position)
        pm = np.array(orb.position_ci(t - 1.0).position)
        assert np.abs((pp - pm) / 2.0 - v).max() < 1e-2


# --- 49: OffsetImageGroundConnection.parameter_with_derivative ---


def test_f049_offset_igc_parameter_with_derivative():
    # An inner connection with no parameters: sized from it alone, this raised
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 10.1, 19.9, 100, 100)
    inner = geocal.MapInfoImageGroundConnection(MemoryRasterImage(mi), SimpleDem())
    assert len(inner.parameter) == 0
    o = geocal.OffsetImageGroundConnection(inner, 1.5, 2.5)
    o.add_identity_gradient()
    p = o.parameter_with_derivative
    assert np.array(p.jacobian).shape == (2, 2)
    assert list(p.value) == [1.5, 2.5]
    assert np.array(p.jacobian).tolist() == [[1.0, 0.0], [0.0, 1.0]]


# --- 98: an observer added on every save ---


def qcam(focal):
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        focal,
        geocal.FrameCoordinate(0, 50),
    )


@require_serialize
def test_f098_save_doesnt_add_observers():
    t = Time.parse_time(T0)
    orb = geocal.OrbitOffsetCorrection(KeplerOrbit(t, t + 1000.0))
    orb.insert_position_time_point(t + 10)
    igc = geocal.OrbitDataImageGroundConnection(
        orb, t + 10, qcam(2.85e3), SimpleDem(), MemoryRasterImage(1, 100), "T"
    )

    def update_time():
        p = np.array(orb.parameter)
        best = 1e9
        for _ in range(3):
            t0 = time.perf_counter()
            for i in range(10):
                p[0] = 5.0 + i * 1e-3
                orb.parameter = p
            best = min(best, (time.perf_counter() - t0) / 10)
        return best

    e0 = update_time()
    for _ in range(300):
        geocal.serialize_write_string(igc)
    e1 = update_time()
    # Not a function of the number of saves
    assert e1 < 10 * e0 + 1e-4
    # And the loaded object still observes its orbit
    igc2 = geocal.serialize_read_generic_string(geocal.serialize_write_string(igc))
    g1 = igc2.ground_coordinate(ImageCoordinate(0, 50))
    o2 = igc2.orbit
    p = np.array(o2.parameter)
    p[0] += 100.0
    o2.parameter = p
    g2 = igc2.ground_coordinate(ImageCoordinate(0, 50))
    assert geocal.distance(g1, g2) > 10.0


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


def test_f104_rsm_grid_from_tre_valid_range():
    igc = push_broom_igc()
    rsm = Rsm(geocal.RsmGrid(20, 20, 5), geocal.GeodeticRadianConverter())
    rsm.fit(igc, 0.0, 1000.0)
    # As geocal_nitf_rsm.py reads it
    rsm2 = Rsm(geocal.RsmId.read_tre_string(rsm.rsm_id.tre_string()))
    rsm2.rsm_base = geocal.RsmGrid.read_tre_string(rsm.rsm_base.tre_string())
    b = rsm2.rsm_base
    assert (b.min_line, b.max_line) == (rsm.rsm_id.min_line, rsm.rsm_id.max_line)
    assert (b.min_sample, b.max_sample) == (
        rsm.rsm_id.min_sample,
        rsm.rsm_id.max_sample,
    )
    for ln, smp in ((10.0, 20.0), (128.0, 128.0), (250.0, 250.0)):
        gp = igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 500)
        ic, valid = rsm2.image_coordinate(gp)
        assert valid
        ic0, _ = rsm.image_coordinate(gp)
        assert ic.line == pytest.approx(ic0.line, abs=0.05)
        assert ic.sample == pytest.approx(ic0.sample, abs=0.05)
        rigc = geocal.RsmImageGroundConnection(rsm2, SimpleDem(500), igc.image)
        ic2 = rigc.image_coordinate(gp)
        assert ic2.line == pytest.approx(ln, abs=0.1)


# --- 105: RsmGrid.tre_string and the int overflow ---


def test_f105_rsm_grid_tre_string_overflow():
    nl, nfrac = 257, 7
    igc = push_broom_igc(nl, 256)
    g = geocal.RsmGrid(8, 8, 3, False, 11, 11, nfrac, nfrac)
    g.fit(igc, geocal.GeodeticRadianConverter(), 0.0, 1000.0, 0, nl - 1, 0, 255)
    # It wrote garbage (472 pixels off); refusing is the right answer here
    with pytest.raises(RuntimeError, match="too large to write"):
        g.tre_string()
    # The default number of digits still writes and reads back
    g = geocal.RsmGrid(8, 8, 3)
    g.fit(igc, geocal.GeodeticRadianConverter(), 0.0, 1000.0, 0, nl - 1, 0, 255)
    g2 = geocal.RsmGrid.read_tre_string(g.tre_string())
    assert np.nanmax(np.abs(g.line_grid - g2.line_grid)) < 0.01


# --- 109: a point a round off outside the ends of the fitted range ---


def test_f109_rsm_ground_range_round_off():
    igc = push_broom_igc(300, 256)
    for base in (
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        geocal.RsmGrid(30, 30, 5),
    ):
        rsm = Rsm(base, geocal.GeodeticRadianConverter())
        rsm.fit(igc, 0.0, 1000.0)
        b = rsm.rsm_base
        for h in (b.min_z, b.max_z):
            g = igc.ground_coordinate_approx_height(ImageCoordinate(150.3, 128.3), h)
            # A round off outside the range, as an Ecr gives it
            for dh in (-1e-9 * (b.max_z - b.min_z), 1e-9 * (b.max_z - b.min_z)):
                if (h == b.min_z and dh > 0) or (h == b.max_z and dh < 0):
                    continue
                gp = geocal.Geodetic(g.latitude, g.longitude, h + dh * 0.5)
                ic, valid = rsm.image_coordinate(gp)
                assert valid, (type(base).__name__, h, dh)
                assert not np.isnan(ic.line)
                assert ic.line == pytest.approx(150.3, abs=0.5)


# --- 140 (second half), 163: RsmAdjustableParameterB sizes and powers ---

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
    # It was a segmentation fault: now an exception
    check_no_crash(
        ADJ_SETUP
        + SET_POWERS
        + "rsm.rsm_adjustable_parameter = adj\n"
        + "try:\n    rsm.image_coordinate(gp)\n"
        + "except RuntimeError as e:\n    assert 'parameters' in str(e)\n"
        + "else:\n    raise AssertionError('no exception')\n"
    )


def test_f140_adjustable_parameter_b_no_parameters_tre():
    check_no_crash(
        ADJ_SETUP
        + SET_POWERS
        + "try:\n    adj.tre_string()\n"
        + "except RuntimeError as e:\n    assert 'parameters' in str(e)\n"
        + "else:\n    raise AssertionError('no exception')\n"
    )


def test_f163_power_out_of_range():
    check_no_crash(
        ADJ_SETUP
        + "for pw in ([10, 0, 0], [0, -1, 0]):\n"
        + "    try:\n"
        + "        adj.row_power = np.array([pw], dtype=int)\n"
        + "    except RuntimeError as e:\n"
        + "        assert '0 to 9' in str(e)\n"
        + "    else:\n"
        + "        raise AssertionError('no exception')\n"
    )


def test_f163_power_beyond_the_old_table():
    # Powers 6 to 9 read past a table of 6 rows; now the term p * x^6
    check_no_crash(
        ADJ_SETUP
        + """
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
got = dline([6, 0, 0])
want = x3 * x3
assert abs(got - want) <= 1e-6 * abs(want) + 1e-12, (got, want)
got = dline([0, 0, 7])
want = dline([0, 0, 1]) ** 7
assert abs(got - want) <= 1e-6 * abs(want) + 1e-12, (got, want)
"""
    )


# --- 99: MemoryMapArray leaves its descriptor open when it throws (in the
# C++ test memory_map_array/closes_file_on_throw); through DidDatum ---


def test_f099_did_datum_short_file_no_leak(isolated_dir):
    with open("short.half", "wb") as fh:
        fh.write(b"\0" * 100)

    def nfd():
        return len(os.listdir("/proc/self/fd"))

    n0 = nfd()
    for _ in range(20):
        with pytest.raises(RuntimeError):
            geocal.DidDatum("short.half")
    assert nfd() == n0


# --- 135: vicar_open chose VicarLiteFile for big endian reals it can't read ---


def big_endian_real(src, dst):
    with open(src, "rb") as fh:
        raw = fh.read()
    lblsize = int(re.match(rb"LBLSIZE=(\d+)", raw).group(1))
    lbl = raw[:lblsize].decode("latin-1")
    lbl = lbl.replace("INTFMT='LOW' ", "INTFMT='HIGH'")
    lbl = lbl.replace("REALFMT='RIEEE'", "REALFMT='IEEE' ")
    lbl = lbl.replace("HOST='X86-LINUX'", "HOST='SUN-SOLR' ")
    assert len(lbl) == lblsize and "INTFMT='HIGH'" in lbl
    data = np.frombuffer(raw[lblsize:], dtype="<f4")
    with open(dst, "wb") as f:
        f.write(lbl.encode("latin-1") + data.astype(">f4").tobytes())


@require_vicar
def test_f135_big_endian_real_vicar_open(isolated_dir):
    f = geocal.VicarRasterImage("little.img", "REAL", 3, 4)
    a = np.array([[10 * i + j + 0.25 for j in range(4)] for i in range(3)])
    f.write(0, 0, a)
    f.close()
    big_endian_real("little.img", "big.img")
    assert geocal.VicarRasterImage("big.img").read_double(1, 2, 1, 1)[0, 0] == 12.25
    img = geocal.vicar_open("big.img")
    assert img.read_double(1, 2, 1, 1)[0, 0] == 12.25
    # A little endian file still opens with VicarLiteFile
    assert isinstance(geocal.vicar_open("little.img"), geocal.VicarLiteRasterImage)


# --- 121: a planetocentric map written to a GDAL file ---


def test_f121_planetocentric_map_gdal(isolated_dir):
    mi = geocal.MapInfo(
        geocal.PlanetocentricConverter(499), 10.0, 20.0, 10.1, 19.9, 100, 100
    )
    f = geocal.GdalRasterImage("m.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Byte)
    f.close()
    back = geocal.GdalRasterImage("m.tif")
    assert back.has_map_info
    assert isinstance(
        back.map_info.coordinate_converter, geocal.PlanetocentricConverter
    )


# --- 89: an RPC set on a GDAL file lost with the auxiliary files off ---

RPC_CODE = """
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
"""


def test_f089_rpc_lost_without_pam(isolated_dir):
    r = run_py(
        RPC_CODE
        + "out = GdalRasterImage('f89.ntf', 'NITF', 16, 24, 1, GdalRasterImage.UInt16)\n"
        "out.write(0, 0, np.ones((16, 24), dtype=np.int32))\n"
        "try:\n"
        "    out.set_rpc(r)\n"
        "    out.close()\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('HAS_RPC', GdalRasterImage('f89.ntf').has_rpc)\n",
        env={"GDAL_PAM_ENABLED": "NO"},
    )
    assert r.returncode == 0, r.stderr[-1000:]
    # Right: the RPC is kept, or the loss is an error; never a silent loss
    assert "RAISED" in r.stdout or "HAS_RPC True" in r.stdout, r.stdout


def test_f089_rpc_gtiff_without_pam(isolated_dir):
    # GTiff keeps the RPC in the file
    r = run_py(
        RPC_CODE
        + "out = GdalRasterImage('f89.tif', 'GTiff', 16, 24, 1, GdalRasterImage.Byte)\n"
        "out.set_rpc(r)\n"
        "out.close()\n"
        "print('HAS_RPC', GdalRasterImage('f89.tif').has_rpc)\n",
        env={"GDAL_PAM_ENABLED": "NO"},
    )
    assert r.returncode == 0, r.stderr[-1000:]
    assert "HAS_RPC True" in r.stdout, r.stdout


# --- 84: a GDAL write error raises (where GDAL reports it). (The VICAR
# plugin of the 1.28 env ends the process on a write error, an exception
# through GDAL's C code, not geocal's; GTiff never reports one, see 2.0's
# claude_notes/gdal_gtiff_write_error_silent.md. ENVI reports it.) ---


def test_f084_gdal_envi_write_error(isolated_dir):
    code = textwrap.dedent(
        """
        import resource, signal
        import numpy as np
        from geocal import GdalRasterImage
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        try:
            resource.setrlimit(resource.RLIMIT_FSIZE, (4096, resource.RLIM_INFINITY))
            f = GdalRasterImage("fd.img", "ENVI", 200, 200, 1, GdalRasterImage.Byte)
            f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
            f.close()
        except RuntimeError as e:
            print("RAISED", e)
        """
    )
    r = subprocess.run(
        [sys.executable, "-c", code],
        capture_output=True,
        text=True,
        timeout=120,
        check=False,
    )
    assert "RAISED" in r.stdout, f"no error; stderr: {r.stderr[-500:]}"
    assert "fd.img" in r.stdout


def test_f084_gdal_write_no_error(isolated_dir):
    # An ordinary write and close don't raise
    f = geocal.GdalRasterImage("ok.tif", "GTiff", 20, 20, 1, geocal.GdalRasterImage.Byte)
    f.write(0, 0, np.full((20, 20), 7, dtype=np.int32))
    f.flush()
    f.close()
    assert geocal.GdalRasterImage("ok.tif").read(0, 0, 1, 1)[0, 0] == 7


# --- 85: a read error in an MSPI configuration file ---


def test_f085_mspi_config_read_error(isolated_dir):
    strace = shutil.which("strace")
    if strace is None:
        pytest.skip("strace not available")
    with open("g.config", "w") as fh:
        fh.write("1.25 : gimbal_epsilon\n0.0 : gimbal_psi\n0.059 : gimbal_theta\n")
    fname = os.path.abspath("g.config")
    prog = (
        "import geocal\n"
        "try:\n"
        f"    c = geocal.MspiConfigFile({fname!r})\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('KEYS', c.have_key('gimbal_epsilon'))\n"
    )
    with open("prog.py", "w") as fh:
        fh.write(prog)
    r = subprocess.run(
        [
            strace, "-f", "-o", "trace.txt", "-P", fname,
            "-e", "trace=read,pread64,openat,close",
            "-e", "inject=read:error=EIO:when=1",
            sys.executable, "prog.py",
        ],
        check=False, capture_output=True, text=True, timeout=300,
    )  # fmt: skip
    if r.returncode != 0 and "ptrace" in r.stderr:
        pytest.skip("strace can't trace here: " + r.stderr[-200:])
    with open("trace.txt") as fh:
        assert "INJECTED" in fh.read(), "the read wasn't made to fail"
    # A failed read must raise, not give an empty configuration
    assert "RAISED" in r.stdout, r.stdout
    # Without the error it reads
    c = geocal.MspiConfigFile(fname)
    assert c.value_double("gimbal_epsilon") == 1.25


# --- 55: shelve_image --multi-band of a GDAL file ---


@require_serialize
def test_f055_shelve_image_multi_band_gdal(isolated_dir):
    f = geocal.GdalRasterImage("mul.tif", "GTiff", 10, 12, 2, geocal.GdalRasterImage.Byte)
    f.write(0, 0, np.full((10, 12), 7, dtype=np.int32))
    f.close()
    r = subprocess.run(
        ["shelve_image", "--multi-band", "mul.tif", "mb.xml"],
        check=False,
        capture_output=True,
        text=True,
    )
    assert r.returncode == 0, r.stderr[-500:]
    mb = geocal.read_shelve("mb.xml")
    assert mb.number_band == 2
    assert mb.raster_image(0).number_line == 10
    assert mb.raster_image(1).number_sample == 12
    assert mb.raster_image(0).read(0, 0, 1, 1)[0, 0] == 7
    # The bands share one dataset again
    assert isinstance(mb, geocal.GdalMultiBand)


# --- 153: vicar_update_glas(f, f) deleted the file ---


def test_f153_vicar_update_glas_in_place(isolated_dir):
    from geocal.mars_igc import vicar_update_glas

    fn = os.path.abspath("glas.img")
    with open(fn, "wb") as f:
        f.write(b"stand in for a VICAR file with a GLAS label\n")
    try:
        vicar_update_glas(fn, fn, None)
    except Exception:  # noqa: BLE001, S110 (an error is fine, losing the file isn't)
        pass
    assert os.path.exists(fn)


# --- 69: an IbisFile column indexed out of range from python ---


@require_vicar
def test_f069_ibis_column_index_error(isolated_dir):
    r = run_py(
        'f = IbisFile("t.ibis", 3, ["FULL"])\n'
        "c = f.column(0)\n"
        "for k in range(3):\n"
        "    c[k] = 10 + k\n"
        "res = []\n"
        "for i in (3, 1000000, -4):\n"
        "    try:\n"
        "        c[i]\n"
        "    except IndexError:\n"
        "        res.append('IndexError')\n"
        "    except Exception as e:\n"
        "        res.append(type(e).__name__)\n"
        "    else:\n"
        "        res.append('returned')\n"
        "print(res)\n"
        "print(c[-1], list(c), len(c))\n"
    )
    assert r.returncode == 0, f"exit {r.returncode}\n{r.stderr[-1500:]}"
    assert "['IndexError', 'IndexError', 'IndexError']" in r.stdout, r.stdout
    # Python's own rule: -1 is the last, and a for loop ends by IndexError
    assert "12 [10, 11, 12] 3" in r.stdout, r.stdout


# --- 131: IbisFile.set_column_type ---


@require_vicar
def test_f131_ibis_set_column_type(isolated_dir):
    f = geocal.IbisFile("t.ibis", 3, ["HALF", "FULL"])
    for k in range(3):
        f[k, 0] = 100 + k
    f.close()
    f = geocal.IbisFile("t.ibis", geocal.IbisFile.UPDATE)
    f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)
    assert f.column_data_type(0) == geocal.IbisFile.VICAR_DOUBLE
    assert f[1, 0] == pytest.approx(101.0)
