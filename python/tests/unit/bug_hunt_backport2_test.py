# Backport batch 8, part 1: the fixes of geocal 2.0 Phase 11 steps P2 to P9
# (claude_notes/bug_hunt_fix_plan_2.md on develop_2_0, section 8) that don't
# change a result a user gets from valid input (decision D13): crashes and
# errors become clear exceptions, a missing check is added, a leak is
# plugged, a NaN where the value is well defined. Adapted from 2.0's
# bug_hunt_p02_test.py to bug_hunt_p09_test.py. (isolated_dir changes into a
# scratch directory.) Calls that could crash the process run in a
# subprocess, so a crash is an ordinary test failure.
import io
import os
import re
import shutil
import subprocess
import sys
import textwrap
import time

import numpy as np
import pytest
from fixtures.require_check import require_hdf5, require_serialize, require_vicar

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


# ---------------------------------------------------------------------------
# Backport batch 8, part 2: the fixes of geocal 2.0 Phase 11 steps P10 to
# P13, 159's two old siblings, and the P15 and P16 fixes that don't change a
# result for valid input (decision D13). Adapted from 2.0's
# bug_hunt_p10_test.py to bug_hunt_p16_test.py.
# ---------------------------------------------------------------------------


def assert_ok(r):
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-1500:]}"
    )


def raises_code(call, setup=""):
    return (
        setup
        + "try:\n"
        + "".join(f"    {ln}\n" for ln in call.splitlines())
        + "except (RuntimeError, ValueError, TypeError, IndexError):\n"
        + "    print('RAISED')\n"
        + "else:\n"
        + "    print('NO ERROR')\n"
    )


def assert_raises_cleanly(r):
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout


# --- 32: a band of a MemoryMultiBand after the MemoryMultiBand is gone ---


def test_f032_memory_multi_band_band_outlives_parent():
    r = run_py(
        "import gc\n"
        "def img():\n"
        "    m = MemoryRasterImage(200, 300)\n"
        "    m.write(0, 0, np.full((200, 300), 7, dtype=np.int32))\n"
        "    return m\n"
        "b = MemoryMultiBand(RasterImageMultiBandVariable([img(), img()]))"
        ".raster_image(0)\n"
        "gc.collect()\n"
        "junk = [np.full(60000, 3, dtype=np.int32) for _ in range(200)]\n"
        "print('VALUES', np.unique(b.read_all()).tolist())\n"
    )
    assert_ok(r)
    assert "VALUES [7]" in r.stdout, r.stdout


# --- 74: a refused write on a VicarRasterImage ended the process later ---


@require_vicar
@pytest.mark.parametrize("access", ["UPDATE", "READ"])
def test_f074_refused_write_then_destroy(isolated_dir, access):
    r = run_py(
        'f = VicarRasterImage("f74.img", "BYTE", 10, 10)\n'
        "f.write(0, 0, 1)\n"
        "f.close()\n"
        f'f = VicarRasterImage("f74.img", 1, VicarFile.{access})\n'
        "try:\n"
        "    f.write(0, 0, 5)\n"
        "except RuntimeError:\n"
        "    print('refused')\n"
        "del f\n"
        "print('still alive')\n"
    )
    assert_ok(r)
    assert "refused" in r.stdout and "still alive" in r.stdout
    assert geocal.VicarRasterImage("f74.img").read(0, 0, 1, 1)[0, 0] == 1


# --- 75: a write on a VicarLiteRasterImage opened for reading ---


@require_vicar
def test_f075_lite_write_read_only(isolated_dir):
    f = geocal.VicarRasterImage("f75.img", "BYTE", 10, 10)
    f.write(0, 0, 1)
    f.close()
    r = run_py(
        'o = VicarLiteRasterImage("f75.img")\n'
        "try:\n"
        "    o.write(0, 0, 5)\n"
        "except RuntimeError:\n"
        "    print('refused')\n"
        "else:\n"
        "    print('accepted')\n"
    )
    assert_ok(r)
    assert "refused" in r.stdout, r.stdout


# --- 116: tpcol.extend(tpcol) ---


def test_f116_tie_point_collection_extend_self():
    t = geocal.TiePointCollection()
    for i in range(3):
        t.append(geocal.TiePoint(2))
    t.extend(t)
    assert len(t) == 6


# --- 155: TiePoint.ic_pred with no ground location ---


@require_vicar
@pytest.mark.parametrize("call", ["ic_pred", "ic_diff"])
def test_f155_ic_pred_no_ground_location(stereo_unit_test_data, call):
    d = str(stereo_unit_test_data)
    r = run_py(
        "dem = SimpleDem(1291)\n"
        f"igc1 = VicarImageGroundConnection({d + '/10MAY21-1.img'!r}, dem)\n"
        f"igc2 = VicarImageGroundConnection({d + '/10MAY21-2.img'!r}, dem)\n"
        "igccol = IgcArray([igc1, igc2])\n"
        "tp = TiePoint(2)\n"
        "tp.image_coordinate(0, ImageCoordinate(550, 550))\n"
        "tp.image_coordinate(1, ImageCoordinate(553.659, 553.99))\n"
        + raises_code(f"tp.{call}(igccol)")
    )
    assert_raises_cleanly(r)


# --- 170: PosCsephb and AttCsattb with one record ---

ORB170 = (
    "t = Time.parse_time('2015-02-03T10:00:00Z')\n"
    "orb = KeplerOrbit(t, t + 10)\n"
    "od = orb.orbit_data(t)\n"
)


@pytest.mark.parametrize(
    "itype,order",
    [
        ("NEAREST_NEIGHBOR", "NO_LAGRANGE"),
        ("LINEAR", "NO_LAGRANGE"),
        ("LAGRANGE", "LAGRANGE_5"),
    ],
)
def test_f170_pos_csephb_one_record(itype, order):
    # A step longer than the orbit gives one record: the velocity needs two
    r = run_py(
        ORB170
        + f"p = PosCsephb(orb, 30.0, PosCsephb.{itype}, PosCsephb.{order})\n"
        + raises_code("p.pos_vel(t)")
    )
    assert_raises_cleanly(r)


@pytest.mark.parametrize(
    "itype,order",
    [
        ("NEAREST_NEIGHBOR", "NO_LAGRANGE"),
        ("LINEAR", "NO_LAGRANGE"),
        ("LAGRANGE", "LAGRANGE_5"),
    ],
)
def test_f170_att_csattb_one_record(itype, order):
    r = run_py(
        ORB170
        + f"a = AttCsattb(orb, 30.0, AttCsattb.{itype}, AttCsattb.{order})\n"
        "q = a.att_q(t)\n"
        "q = np.array([q.R_component_1, q.R_component_2, q.R_component_3,\n"
        "    q.R_component_4])\n"
        "e = od.sc_to_ci\n"
        "e = np.array([e.R_component_1, e.R_component_2, e.R_component_3,\n"
        "    e.R_component_4])\n"
        "ok = np.allclose(q, e, atol=1e-6) or np.allclose(q, -e, atol=1e-6)\n"
        "print('RIGHT' if ok else 'WRONG', q, e)\n"
    )
    assert_ok(r)
    assert "RIGHT" in r.stdout, r.stdout


# --- 82: bare "iostream error" from four readers; IkonosReflectance ---


def error_text(f, *a):
    with pytest.raises(Exception) as ei:
        f(*a)
    return str(ei.value)


def test_f082_quickbird_time_table_names_file(isolated_dir, unit_test_data):
    src = unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.IMD"
    txt = src.read_bytes()
    for n in (200, txt.index(b"TLCList") + 20):
        with open("damaged.IMD", "wb") as fh:
            fh.write(txt[:n])
        assert "damaged.IMD" in error_text(geocal.QuickBirdTimeTable, "damaged.IMD")
    # The whole file still reads
    tt = geocal.QuickBirdTimeTable(str(src))
    assert tt.min_line < tt.max_line


def test_f082_argus_orbit_names_file(isolated_dir, unit_test_data):
    lines = (unit_test_data / "argus.csv").read_text().splitlines()
    with open("damaged.csv", "w") as fh:
        fh.write("\n".join(lines[:4]) + "\n" + lines[4][:30])
    t = error_text(geocal.ArgusOrbit, "damaged.csv")
    assert "damaged.csv" in t and "line number 5" in t, t
    # A last line with no line break is read
    with open("no_newline.csv", "w") as fh:
        fh.write("\n".join(lines[:5]))
    orb = geocal.ArgusOrbit("no_newline.csv")
    assert orb.min_time < orb.max_time
    # The whole file gives what it gave before
    full = geocal.ArgusOrbit(str(unit_test_data / "argus.csv"))
    assert full.min_time < full.max_time


def test_f082_ikonos_reflectance_missing_field(isolated_dir, unit_test_data):
    lines = (unit_test_data / "418524_meta.txt").read_text().splitlines()
    kept = [x for x in lines if "Acquisition Date/Time:" not in x]
    assert len(kept) < len(lines)
    with open("meta.txt", "w") as fh:
        fh.write("\n".join(kept) + "\n")
    with pytest.raises(ValueError) as ei:
        geocal.IkonosReflectance("meta.txt")
    assert "meta.txt" in str(ei.value)


# --- 86: a read error in a SPICE binary kernel gives a NaN state ---


def test_f086_spice_read_error(isolated_dir, unit_test_data):
    strace = shutil.which("strace")
    if strace is None:
        pytest.skip("strace not available")
    bsp = str(unit_test_data / "iss_kernel" / "spk" / "iss_2015.bsp")
    ker = str(unit_test_data / "iss_kernel" / "iss.ker")
    if not os.path.exists(bsp):
        pytest.skip("no ISS kernel")
    prog = (
        "import numpy as np\nimport geocal\n"
        f"orb = geocal.SpiceOrbit(geocal.SpiceOrbit.ISS_ID, {ker!r})\n"
        "t = geocal.Time.parse_time('2015-10-27T00:05:09Z')\n"
        "try:\n"
        "    p = orb.position_cf(t)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('POSITION', p.position)\n"
    )
    with open("prog.py", "w") as fh:
        fh.write(prog)
    r = subprocess.run(
        [
            strace, "-f", "-o", "trace.txt", "-P", bsp,
            "-e", "trace=read,pread64,openat,close",
            "-e", "inject=read:error=EIO:when=10",
            sys.executable, "prog.py",
        ],
        check=False, capture_output=True, text=True, timeout=300,
    )  # fmt: skip
    if r.returncode != 0 and "ptrace" in r.stderr:
        pytest.skip("strace can't trace here: " + r.stderr[-200:])
    with open("trace.txt") as fh:
        if "INJECTED" not in fh.read():
            pytest.skip("the read wasn't made to fail")
    # Right: an error, or the position, never a NaN state
    assert "RAISED" in r.stdout or (
        "POSITION" in r.stdout and "nan" not in r.stdout
    ), r.stdout + r.stderr[-1500:]


# --- 150: a failed kernel broke forked children ---


def test_f150_failed_kernel_forked_child(isolated_dir):
    r = run_py(
        "import os, sys\n"
        "S = SpiceHelper\n"
        "with open('good.tk', 'w') as f:\n"
        "    f.write('\\\\begindata\\nGEOCAL_F150_VALUE = 42.5\\n\\\\begintext\\n')\n"
        "Time.parse_time('2015-02-03T10:00:00Z')\n"
        "try:\n"
        "    S.add_kernel(os.path.abspath('missing.bsp'))\n"
        "except RuntimeError:\n"
        "    pass\n"
        "S.add_kernel(os.path.abspath('good.tk'))\n"
        "print('PARENT', S.kernel_data_double('GEOCAL_F150_VALUE'), flush=True)\n"
        "pid = os.fork()\n"
        "if pid == 0:\n"
        "    for i in range(2):\n"
        "        try:\n"
        "            v = S.kernel_data_double('GEOCAL_F150_VALUE')\n"
        "            print('CHILD', i, v, flush=True)\n"
        "        except RuntimeError:\n"
        "            print('CHILD', i, 'error', flush=True)\n"
        "    os._exit(0)\n"
        "os.waitpid(pid, 0)\n"
    )
    assert_ok(r)
    assert "PARENT 42.5" in r.stdout
    assert "CHILD 0 42.5" in r.stdout and "CHILD 1 42.5" in r.stdout, r.stdout


# --- 132: AirMspiOrbit refused the last interval ---


@require_hdf5
def test_f132_air_mspi_orbit_last_interval(unit_test_data):
    fname = str(unit_test_data / "airmspi_orbit_file_test.hdf")
    orb = geocal.AirMspiOrbit(
        fname, geocal.MspiGimbal(0, 0, 0), geocal.SimpleDatum(-26)
    )
    t = orb.max_time - 0.5 * orb.time_spacing
    assert orb.min_time <= t < orb.max_time
    orb.orbit_data(t)
    orb.position_cf(t)
    orb.orbit_data(geocal.TimeWithDerivative(t))
    # Earlier intervals as before: the forward difference
    t2 = orb.min_time + 1.5 * orb.time_spacing
    p = np.array(orb.position_cf(t2).position)
    assert np.isfinite(p).all()


# --- 146: OrbitOffsetCorrection refused its first time point ---


def test_f146_orbit_offset_correction_first_point():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t - 100, t + 100)
    oc = geocal.OrbitOffsetCorrection(k, True)
    oc.insert_position_time_point(t)
    oc.insert_position_time_point(t + 10)
    oc.insert_attitude_time_point(t)
    oc.insert_attitude_time_point(t + 10)
    for dt in (0.0, 1e-6, 5.0, 10.0):
        oc.orbit_data(t + dt)
    oc.orbit_data(geocal.TimeWithDerivative(t))
    oc.orbit_data(geocal.TimeWithDerivative(t + 10))
    with pytest.raises(RuntimeError):
        oc.orbit_data(t - 1)


# --- 147: OrbitDes.convert_to_cf with attitude past the positions ---


def test_f147_orbit_des_convert_steps():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t, t + 10)
    p = geocal.PosCsephb(k, 3.0)
    a = geocal.AttCsattb(k, 1.0)
    od = geocal.OrbitDes(p, a)
    pos_before = np.array(od.position_cf(t + 5).position)
    od.convert_to_cf()
    assert od.pos_csephb.is_cf
    assert od.att_csattb.is_cf
    assert np.allclose(np.array(od.position_cf(t + 5).position), pos_before,
                       atol=1e-3)


# --- 160: CameraRadialDistortion with 0, 1 or 2 coefficients ---


def radial_cam(k):
    return geocal.CameraRadialDistortion(
        geocal.Quaternion_double(1, 0, 0, 0),
        np.array(k, dtype=float),
        1024,
        1024,
        1e-2,
        1e-2,
        100.0,
        geocal.FrameCoordinate(512, 512),
    )


@pytest.mark.parametrize("k", [[1e-3], [1e-3, 2e-5]])
def test_f160_k_distort_short(k):
    fc = geocal.FrameCoordinate(300.25, 700.75)
    padded = (list(k) + [0.0, 0.0])[:3]
    want = radial_cam(padded).sc_look_vector(fc, 0).look_vector
    got = radial_cam(k).sc_look_vector(fc, 0).look_vector
    assert np.allclose(got, want, rtol=1e-12)


def test_f160_k_distort_empty():
    with pytest.raises(RuntimeError):
        radial_cam([])


# --- 102: K8 and K10 ---


def test_f102_orbit_quaternion_list_one_point():
    r = run_py(
        "t = Time.parse_time('2015-02-03T10:00:00Z')\n"
        "korb = KeplerOrbit(t - 100, t + 100)\n"
        "orb = OrbitQuaternionList([korb.orbit_data(t)])\n"
        "p = np.array(orb.orbit_data(t).position_cf.position)\n"
        "p2 = np.array(orb.position_cf(t).position)\n"
        "want = np.array(korb.position_cf(t).position)\n"
        "ok = np.allclose(p, want) and np.allclose(p2, want)\n"
        "print('RIGHT' if ok else 'WRONG', p, want)\n"
    )
    assert_ok(r)
    assert "RIGHT" in r.stdout, r.stdout


def test_f102_calc_raster_multi_band_out_of_range_empty():
    bands = []
    for b in range(2):
        img = geocal.MemoryRasterImage(6, 8)
        img.write(0, 0, np.arange(48, dtype=np.int32).reshape(6, 8) + 100 * b)
        bands.append(img)
    mb = geocal.ScaleImageMultiBand(geocal.RasterImageMultiBandVariable(bands), 2.0)
    mb.read_double(1, 2, 3, 4)
    with pytest.raises(RuntimeError):
        mb.read_double(-1, -1, 0, 0)
    mb = geocal.ScaleImageMultiBand(geocal.RasterImageMultiBandVariable(bands), 2.0)
    with pytest.raises(RuntimeError):
        mb.read_double(-1, -1, 0, 0)


# --- 91: the codes of a CSEPHB or CSATTB DES weren't checked ---


def des_bytes(cls):
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t, t + 10)
    o = cls(k, 1.0, cls.LINEAR, cls.NO_LAGRANGE)
    f = io.BytesIO()
    o.des_write(f)
    return f.getvalue()


@pytest.mark.parametrize("cls_name", ["PosCsephb", "AttCsattb"])
@pytest.mark.parametrize("digit", [b"5", b"9"])
def test_f091_des_interpolation_type(cls_name, digit):
    cls = getattr(geocal, cls_name)
    s = des_bytes(cls)
    assert s[1:2] == b"1"  # the interpolation type, linear here
    # The DES as written reads
    cls.des_read(io.BytesIO(s))
    bad = s[:1] + digit + s[2:]
    with pytest.raises(RuntimeError):
        cls.des_read(io.BytesIO(bad))


# --- 79: VICAR RECSIZE larger than the line ---


@require_vicar
def test_f079_vicar_recsize_larger_than_line(isolated_dir):
    f = geocal.VicarRasterImage("r.img", "BYTE", 10, 10)
    f.write(0, 0, np.full((10, 10), 3, dtype=np.int32))
    f.close()
    assert geocal.VicarRasterImage("r.img").read(0, 0, 10, 10)[5, 5] == 3
    with open("r.img", "rb") as fh:
        raw = fh.read()
    assert b"RECSIZE=10 " in raw
    with open("bad.img", "wb") as fh:
        fh.write(raw.replace(b"RECSIZE=10 ", b"RECSIZE=50 ", 1))
    r = run_py(
        raises_code("img = VicarRasterImage('bad.img')\nimg.read(0, 0, 10, 10)")
    )
    assert_raises_cleanly(r)


# --- 77: GeoTIFF tags in a VICAR label parsed unchecked ---

GEO77 = (
    "PROPERTY='GEOTIFF'  GTMODELTYPEGEOKEY='2(ModelTypeGeographic)'  "
    "GTRASTERTYPEGEOKEY='1(RasterPixelIsArea)'  "
    "GEOGANGULARUNITSGEOKEY='9102(Angular_Degree)'  "
    "GEOGRAPHICTYPEGEOKEY='4326(GCS_WGS_84)'  {tags}  "
)


def write_vicar77(fname, prop):
    ns = nl = 5
    lbl = (
        "FORMAT='BYTE'  TYPE='IMAGE'  BUFSIZ=20480  DIM=3  EOL=0  "
        f"RECSIZE={ns}  ORG='BSQ'  NL={nl}  NS={ns}  NB=1  N1={ns}  "
        f"N2={nl}  N3=1  N4=0  NBB=0  NLB=0  HOST='X86-LINUX'  "
        "INTFMT='LOW'  REALFMT='RIEEE'  BHOST='VAX-VMS'  "
        f"BINTFMT='LOW'  BREALFMT='VAX'  BLTYPE=''  {prop}"
        "TASK='P12'  USER='x'  DAT_TIM='Sun Nov 29 10:00:00 2026'  "
    )
    lblsize = ((len(lbl) + 24) // ns + 1) * ns
    lbl = f"LBLSIZE={lblsize}".ljust(24) + lbl
    with open(fname, "wb") as f:
        f.write(lbl.encode().ljust(lblsize, b"\0") + bytes(nl * ns))


@pytest.mark.parametrize(
    "tags",
    [
        "MODELTIEPOINTTAG='(0,0,0,A,20,0)'  MODELPIXELSCALETAG='(0.5,0.25,0)'",
        "MODELTIEPOINTTAG='(0,0,0,10,20,0)'  MODELPIXELSCALETAG='(0.5,B,0)'",
        "MODELTIEPOINTTAG='(0,0,0,10,20,0)'  MODELPIXELSCALETAG='(0.5)'",
        "MODELTRANSFORMATIONTAG='(0.5,0,0,X,0,-0.25,0,20,0,0,0,0,0,0,0,1)'",
    ],
)
def test_f077_lite_geotiff_tag_not_a_number(isolated_dir, tags):
    write_vicar77("t.img", GEO77.format(tags=tags))
    img = geocal.VicarLiteRasterImage("t.img")
    assert not img.has_map_info
    with pytest.raises(RuntimeError):
        img.map_info  # noqa: B018


def test_f077_lite_geotiff_tag_good(isolated_dir):
    tags = "MODELTIEPOINTTAG='(0,0,0,10,20,0)'  MODELPIXELSCALETAG='(0.5,0.25,0)'"
    write_vicar77("t.img", GEO77.format(tags=tags))
    mi = geocal.VicarLiteRasterImage("t.img").map_info
    assert mi.ulc_x == pytest.approx(10)
    assert mi.ulc_y == pytest.approx(20)
    assert mi.lrc_x == pytest.approx(12.5)
    assert mi.lrc_y == pytest.approx(18.75)


# --- 76: an XML archive that lost its closing object tag ended the process ---


@require_serialize
def test_f076_xml_archive_lost_closing_tag(isolated_dir):
    r = run_py(
        "s = serialize_write_string(Ecr(7e6, 1e5, -2e5))\n"
        "if isinstance(s, bytes):\n"
        "    s = s.decode()\n"
        "print('GOOD', serialize_read_generic_string(s).position[0])\n"
        "tag = '</geocal_object>'\n"
        "i = s.index(tag)\n"
        "bad = s[:i] + s[i + len(tag) + 1:]\n"
        "with open('bad.xml', 'w') as f:\n"
        "    f.write(bad)\n"
        + raises_code("serialize_read_generic_string(bad)")
        + raises_code("serialize_read_generic('bad.xml')")
    )
    assert_ok(r)
    assert "GOOD 7000000.0" in r.stdout, r.stdout
    assert r.stdout.count("RAISED") == 2, r.stdout


# --- 56 (the TRE parts): RSMAPB NISAP ---


def test_f056_rsm_adjustable_parameter_b_nisap():
    r = run_py(
        "t = Time.parse_time('2015-02-03T10:00:00Z')\n"
        "cam = QuaternionCamera(Quaternion_double(1, 0, 0, 0), 1, 256, 2e-3, 2e-3,\n"
        "    2.85e3, FrameCoordinate(0, 128))\n"
        "tt = ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)\n"
        "ipi = Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)\n"
        "igc = IpiImageGroundConnection(ipi, SimpleDem(), MemoryRasterImage(257, 256))\n"
        "rsm = Rsm(RsmRationalPolynomial(3, 3, 3, 3, 3, 3), GeodeticRadianConverter())\n"
        "rsm.fit(igc, 0, 1000)\n"
        "adj = RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)\n"
        "adj.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)\n"
        "adj.col_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)\n"
        "adj.parameter = np.zeros(6)\n"
        "s = adj.tre_string()\n"
        "a = RsmAdjustableParameterB.read_tre_string(s)\n"
        "print('READ', a.number_parameter)\n"
        "i = s.index('N0603000')\n"
        "bad = s[:i + 1] + '05' + s[i + 3:]\n"
        + raises_code("RsmAdjustableParameterB.read_tre_string(bad)")
    )
    assert_ok(r)
    assert "READ 6" in r.stdout and "RAISED" in r.stdout, r.stdout


# --- 33: area_any_masked with no lines ---


def test_f033_area_any_masked_no_lines():
    m = geocal.MemoryRasterImage(10, 10)
    m.write(0, 0, np.zeros((10, 10), dtype=np.int32))
    mask = geocal.ImageMaskImage(m)
    assert mask.area_any_masked(0, 0, 0, 1) is False
    with pytest.raises(RuntimeError):
        mask.area_any_masked(0, 0, -1, 1)


# --- 35: Dem.intersect with a resolution of 0 never returned ---


@pytest.mark.parametrize("res", ["0.0", "float('nan')"])
def test_f035_dem_intersect_resolution(res):
    setup = (
        "cf = Geodetic(45, 15, 700e3).convert_to_cf()\n"
        "p = np.array(cf.position)\n"
        "lv = CartesianFixedLookVector(*(-p / np.linalg.norm(p)))\n"
        "assert abs(SimpleDem(100).intersect(cf, lv, 30)"
        ".height_reference_surface - 100) < 1\n"
    )
    r = run_py(raises_code(f"SimpleDem(100).intersect(cf, lv, {res})", setup),
               timeout=30)
    assert_raises_cleanly(r)


# --- 45: SubRasterImage and VicarLiteRasterImage reads unchecked ---


@pytest.mark.parametrize("args", [(4, 0, 1, 1), (-1, -1, 1, 1), (0, 4, 1, 1)])
def test_f045_sub_raster_image_read_outside(args):
    m = geocal.MemoryRasterImage(20, 20)
    m.write(0, 0, np.arange(400, dtype=np.int32).reshape(20, 20))
    s = geocal.SubRasterImage(m, 5, 5, 4, 4)
    assert s.read_double(0, 0, 4, 4)[0, 0] == 105
    with pytest.raises(RuntimeError):
        s.read_double(*args)


@require_vicar
def test_f045_vicar_lite_read_outside(isolated_dir):
    f = geocal.VicarRasterImage("v.img", "BYTE", 10, 10)
    f.write(0, 0, np.zeros((10, 10), dtype=np.int32))
    f.close()
    img = geocal.VicarLiteRasterImage("v.img")
    img.read_double(9, 9, 1, 1)
    with pytest.raises(RuntimeError):
        img.read_double(10, 0, 1, 1)
    with pytest.raises(RuntimeError):
        img.read_double(0, 10, 1, 1)


# --- 56: the sizes and shapes ---


def test_f056_sub_raster_image_negative_size():
    m = geocal.MemoryRasterImage(20, 20)
    with pytest.raises(RuntimeError):
        geocal.SubRasterImage(m, 5, 5, -3, 4)


@require_vicar
def test_f056_gdal_copy_missing_band(isolated_dir, unit_test_data):
    r = run_py(
        raises_code(
            f"src = GdalRasterImage({str(unit_test_data / 'cib_sample.img')!r})\n"
            "GdalRasterImage('copy.tif', 'GTiff', src, '', False, 5)"
        )
    )
    assert_raises_cleanly(r)
    assert not os.path.exists("copy.tif")


# --- 140: a percentile of 100 ---


def test_f140_bad_pixel_percentile_100():
    rng = np.random.default_rng(1)
    img = rng.normal(1000, 5, (40, 50))
    for ln, sm in ((5, 7), (20, 20), (33, 41)):
        img[ln, sm] += 500
    res = geocal.linear_gradient_bad_pixel_detection(img, 7, 100.0)
    assert res.shape == img.shape
    with pytest.raises(RuntimeError):
        geocal.linear_gradient_bad_pixel_detection(img[:1, :], 7, 50.0)


# --- 156: AutoDerivative gradients of different sizes ---

AD156 = {
    "add_2_3": "AD(1.0, 0, 2) + AD(2.0, 2, 3)",
    "add_3_2": "AD(1.0, 2, 3) + AD(2.0, 0, 2)",
    "sub_3_2": "AD(1.0, 2, 3) - AD(2.0, 0, 2)",
    "mul_3_2": "AD(1.0, 2, 3) * AD(2.0, 0, 2)",
    "div_2_3": "AD(1.0, 0, 2) / AD(2.0, 2, 3)",
}


@pytest.mark.parametrize("case", sorted(AD156))
def test_f156_mixed_variable_counts(case):
    r = run_py(raises_code(AD156[case], setup="AD = AutoDerivativeDouble\n"))
    assert_raises_cleanly(r)


def test_f156_constant_combines():
    AD = geocal.AutoDerivativeDouble
    v = AD(1.0, 0, 2) + AD(2.0)
    assert list(v.gradient) == [1.0, 0.0]


# --- 186: MaterialDetect indexed three arrays by the largest size ---


@require_vicar
def test_f186_material_detect_array_sizes(isolated_dir):
    ib = geocal.IbisFile("md.ibis", 10, ["FULL", "FULL"] + ["DOUB"] * 8)
    for i in range(10):
        ib[i, 0] = 1
        ib[i, 1] = 2
    ib.close()

    def mk():
        m = geocal.MemoryRasterImage(20, 30)
        m.write(0, 0, np.add.outer(np.arange(20), np.arange(30)).astype(np.int32))
        return m

    mul = geocal.RasterImageMultiBandVariable([mk(), mk()])
    with pytest.raises(RuntimeError):
        geocal.MaterialDetect(
            mk(),
            mk(),
            mul,
            np.array([1.0, 1.0]),
            np.array([1.0, 1.0]),
            np.array([1], dtype=np.int32),
            "md.ibis",
            1.0,
        )


# --- 159's two old siblings: a sigma of 0 ---


def test_f159_rpc_fit_sigma_zero():
    r = run_py(
        "rpc = Rpc()\n"
        + raises_code(
            "rpc.fit([Geodetic(10, 20, 0)] * 3, [ImageCoordinate(1, 2)] * 3,\n"
            "    [1.0, 0.0, 1.0], [1.0, 1.0, 1.0], set(), [], 0.1, False)"
        )
    )
    assert_raises_cleanly(r)


@pytest.mark.parametrize(
    "kw", [{"gcp_sigma": 0.0}, {"dem_sigma": 0.0}, {"tp_sigma": -1.0}]
)
def test_f159_sba_sigma_zero(kw):
    with pytest.raises(ValueError):
        geocal.SimultaneousBundleAdjustment(None, None, None, **kw)


# --- P15 157: find_isis_kernel_file with a failed download ---


@pytest.fixture
def isis_dirs(isolated_dir, monkeypatch):
    os.makedirs("isisdata")
    with open("isisdata/rclone.conf", "w") as fh:
        fh.write("")
    monkeypatch.setenv("ISISROOT", os.getcwd())
    monkeypatch.setenv("ISISDATA", os.getcwd() + "/isisdata")
    monkeypatch.setenv("SPICECACHE", os.getcwd() + "/cache")


def fake_isis_run(curl_status, curl_writes):
    """subprocess.run stand-in: mkdir runs, rclone gets nothing, curl writes
    (or not) the output file and returns curl_status."""
    real_run = subprocess.run
    calls = []

    def run(cmd, *a, **k):
        calls.append(cmd)
        if cmd[0] == "mkdir":
            return real_run(cmd, *a, **k)
        if cmd[0] == "curl":
            assert "-f" in cmd[1] or "-f" in cmd, cmd
            if curl_writes:
                with open(cmd[cmd.index("-o") + 1], "w") as fh:
                    fh.write("<html>404 Not Found</html>")
            return subprocess.CompletedProcess(cmd, curl_status)
        return subprocess.CompletedProcess(cmd, 0)

    return run, calls


def test_f157_find_isis_kernel_file_http_error(isis_dirs, monkeypatch):
    import geocal.isis_support as isis_support

    run, calls = fake_isis_run(22, True)
    monkeypatch.setattr(isis_support.subprocess, "run", run)
    with pytest.raises(RuntimeError, match="downloading"):
        geocal.find_isis_kernel_file("$mro/kernels/spk/missing.bsp")
    assert not os.path.exists("cache/mro/kernels/spk/missing.bsp")
    assert any(c[0] == "curl" for c in calls)


def test_f157_find_isis_kernel_file_download_ok(isis_dirs, monkeypatch):
    import geocal.isis_support as isis_support

    run, _ = fake_isis_run(0, True)
    monkeypatch.setattr(isis_support.subprocess, "run", run)
    f = geocal.find_isis_kernel_file("$mro/kernels/spk/there.bsp")
    assert f == os.getcwd() + "/cache/mro/kernels/spk/there.bsp"
    assert os.path.exists(f)


# --- P15 207: an MspiCamera file in the old format says so ---


def test_f207_mspi_camera_old_format_message(isolated_dir, unit_test_data):
    src = unit_test_data / "mspi_camera_test.config"
    if not src.exists():
        pytest.skip("no MSPI camera test file")
    lines = src.read_text().splitlines()
    kept = [x for x in lines if not x.strip().endswith(": row_numbers")]
    assert len(kept) < len(lines)
    with open("old.config", "w") as fh:
        fh.write("\n".join(kept) + "\n")
    geocal.MspiCamera(str(src))
    with pytest.raises(RuntimeError, match="row_numbers.*old camera model"):
        geocal.MspiCamera("old.config")


# --- P15 210: Rpc.generate_rpc of a connection with no image ---


def test_f210_generate_rpc_empty_image():
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 10.1, 19.9, 100, 100)
    igc = geocal.MapInfoImageGroundConnection(MemoryRasterImage(0, 0), SimpleDem())
    with pytest.raises(RuntimeError, match="nothing to fit"):
        geocal.Rpc.generate_rpc(igc, 0, 100)
    igc = geocal.MapInfoImageGroundConnection(MemoryRasterImage(mi), SimpleDem())
    rpc = geocal.Rpc.generate_rpc(igc, 0, 100)
    assert rpc.line_scale > 0


# --- P16 E5: zero, not uninitialized ---


def test_e5_memory_raster_image_float_zero():
    for _ in range(3):
        m = geocal.MemoryRasterImageFloat(50, 60)
        assert (m.read_double(0, 0, 50, 60) == 0).all()


# --- P16 S30: a failed VICAR open frees its unit ---


@require_vicar
def test_s30_failed_vicar_open_frees_unit(isolated_dir):
    with open("not_vicar.img", "w") as fh:
        fh.write("this isn't a VICAR file\n" * 100)
    r = run_py(
        "n = 0\n"
        "for i in range(1100):\n"
        "    try:\n"
        "        VicarFile('not_vicar.img')\n"
        "    except RuntimeError:\n"
        "        n += 1\n"
        "f = VicarRasterImage('good.img', 'BYTE', 10, 10)\n"
        "f.write(0, 0, 1)\n"
        "f.close()\n"
        "print('FAILED', n, 'READ', VicarRasterImage('good.img').read(0, 0))\n",
        timeout=600,
    )
    assert_ok(r)
    assert "FAILED 1100 READ 1" in r.stdout, r.stdout


# --- P16 S33: a short GEOTIFF tag label names the tag and the file ---


@require_vicar
def test_s33_vicar_short_tag(isolated_dir):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
    vf = geocal.VicarFile("short.img", 10, 10, "BYTE")
    vf.map_info = mi
    vf.close()
    vf = geocal.VicarFile("short.img", geocal.VicarFile.UPDATE)
    vf.label_set("MODELPIXELSCALETAG", "(0.02,0.02)", "GEOTIFF")
    vf.close()
    with pytest.raises(RuntimeError, match="MODELPIXELSCALETAG.*short.img"):
        geocal.VicarOgr().vicar_to_gtiff(geocal.VicarFile("short.img"), "short.tif")


# --- P16 S37: OrbitArray with ranges that don't overlap ---


def test_s37_orbit_array_no_overlap():
    r = run_py(
        raises_code(
            "o = OrbitArray_EciTod_TimeJ2000(np.array([0.0, 1.0]),\n"
            "    np.zeros((2, 3)) + 7e6, np.zeros((2, 3)),\n"
            "    np.array([10.0, 11.0]), np.array([[1.0, 0, 0, 0]] * 2))"
        )
    )
    assert_raises_cleanly(r)


# --- P16 S38: CameraRadialDistortionAndTransform copies its arrays ---


def test_s38_camera_radial_distortion_and_transform_copies():
    off = np.array([1.0, 2.0])
    cen = np.array([3.0, 4.0])
    cam = geocal.CameraRadialDistortionAndTransform(
        geocal.Quaternion_double(1, 0, 0, 0), np.array([0.0, 0.0, 0.0]),
        100, 100, 1e-2, 1e-2, 100.0, 1, off, cen, np.zeros(2), np.eye(2),
        np.zeros(2), np.eye(2))
    off[:] = 99
    cen[:] = 99
    assert list(cam.ccd_off) == [1.0, 2.0]
    assert list(cam.ccd_cen) == [3.0, 4.0]
    with pytest.raises(RuntimeError):
        geocal.CameraRadialDistortionAndTransform(
            geocal.Quaternion_double(1, 0, 0, 0), np.array([0.0, 0.0, 0.0]),
            100, 100, 1e-2, 1e-2, 100.0, 0, off, cen, np.zeros(2), np.eye(2),
            np.zeros(2), np.eye(2))
    with pytest.raises(RuntimeError):
        geocal.CameraRadialDistortionAndTransform(
            geocal.Quaternion_double(1, 0, 0, 0), np.array([0.0, 0.0, 0.0]),
            100, 100, 1e-2, 1e-2, 100.0, 1, np.zeros(3), cen, np.zeros(2),
            np.eye(2), np.zeros(2), np.eye(2))


# --- P16 S39: the missing keyword is named ---


def test_s39_mspi_config_missing_keyword(isolated_dir):
    with open("c.cfg", "w") as f:
        f.write("5 : count\n")
    c = geocal.MspiConfigFile("c.cfg")
    with pytest.raises(RuntimeError, match='"name"'):
        c.value_string("name")


# --- P16 S43: no debug prints in the python bad pixel detection ---


def test_s43_bad_pixel_detection_quiet(capsys):
    img = np.random.default_rng(1).random((40, 50))
    det = geocal.LinearGradientBadPixelDetection()
    det._bad_pixel_detection_python(img)
    assert capsys.readouterr().out == ""


# --- P16 S16: set_map_info through an overview ---


def test_s16_set_map_info_overview(isolated_dir):
    from osgeo import gdal

    gdal.UseExceptions()
    ds = gdal.GetDriverByName("GTiff").Create("o.tif", 64, 64, 1, gdal.GDT_Byte)
    ds.SetGeoTransform([10, 0.1, 0, 20, 0, -0.1])
    from osgeo import osr

    srs = osr.SpatialReference()
    srs.ImportFromEPSG(4326)
    ds.SetProjection(srs.ExportToWkt())
    ds.BuildOverviews("NEAREST", [2])
    ds = None
    img = geocal.GdalRasterImage("o.tif", 1, 4, True)
    ov = img.overview(31)
    if ov is None or ov.number_line == img.number_line:
        pytest.skip("no overview made")
    mi = img.map_info
    with pytest.raises(RuntimeError, match="overview"):
        ov.set_map_info(mi)
    img.set_map_info(mi)


# --- P16 F5: an IbisFile open for writing is flushed before it is saved ---


@require_serialize
@require_vicar
def test_f5_ibis_file_saved_while_writing(isolated_dir):
    f = geocal.IbisFile("w.ibis", 3, ["FULL"])
    for k in range(3):
        f[k, 0] = 10 + k
    s = geocal.serialize_write_string(f)
    f2 = geocal.serialize_read_generic_string(s)
    assert [f2[k, 0] for k in range(3)] == [10, 11, 12]
