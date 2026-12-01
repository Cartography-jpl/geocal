# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P12: invalid input
# from outside (findings 91, 92, 79, 77, 76 and the TRE parts of 56). Each
# test is a strict xfail until its fix removes the mark; the assertion is the
# right answer (a python exception for a damaged input). Calls that can crash
# or read past a buffer run in a subprocess, so a crash is an ordinary test
# failure and doesn't take pytest down.
import io
import subprocess
import sys

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal


def run_py(code: str) -> subprocess.CompletedProcess:
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=300,
    )


def assert_ok(r: subprocess.CompletedProcess) -> None:
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-1500:]}"
    )


# --- 91: the interpolation type of a CSEPHB or CSATTB DES isn't checked ---


def des_bytes(cls):
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t, t + 10)
    o = cls(k, 1.0, cls.LINEAR, cls.NO_LAGRANGE)
    f = io.BytesIO()
    o.des_write(f)
    return f.getvalue()


@pytest.mark.xfail(
    strict=True, reason="finding 91: PosCsephb DES with a bad interpolation type"
)
@pytest.mark.parametrize("digit", [b"5", b"9"])
def test_f91_pos_csephb_interpolation_type(digit):
    s = des_bytes(geocal.PosCsephb)
    assert s[1:2] == b"1"  # the interpolation type, linear here
    bad = s[:1] + digit + s[2:]
    with pytest.raises(RuntimeError):
        geocal.PosCsephb.des_read(io.BytesIO(bad))


@pytest.mark.xfail(
    strict=True, reason="finding 91: AttCsattb DES with a bad interpolation type"
)
@pytest.mark.parametrize("digit", [b"5", b"9"])
def test_f91_att_csattb_interpolation_type(digit):
    s = des_bytes(geocal.AttCsattb)
    assert s[1:2] == b"1"
    bad = s[:1] + digit + s[2:]
    with pytest.raises(RuntimeError):
        geocal.AttCsattb.des_read(io.BytesIO(bad))


# --- 92: RSM TRE numbers to int, unchecked ---


@pytest.mark.xfail(
    strict=True, reason="finding 92: RsmMultiSection TRE section size to int"
)
def test_f92_rsm_multi_section_huge_section_size():
    proto = geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)
    ms = geocal.RsmMultiSection(256, 256, 2, 2, proto)
    s = ms.tre_string()
    # The last two fields are the lines and samples per section (21 each)
    assert s[-42:] == "+1.28000000000000E+02+1.28000000000000E+02"
    bad = s[:-42] + "+4.00000000000000E+12+1.28000000000000E+02"
    r = run_py(
        "import sys\n"
        f"bad = {bad!r}\n"
        "try:\n"
        "    RsmMultiSection.read_tre_string(bad)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('READ')\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout


# --- 79: VICAR RECSIZE larger than the line ---


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 79: VICAR RECSIZE against NS isn't compared on open"
)
def test_f79_vicar_recsize_larger_than_line(isolated_dir):
    f = geocal.VicarRasterImage("r.img", "BYTE", 10, 10)
    f.write(0, 0, np.full((10, 10), 3, dtype=np.int32))
    f.close()
    with open("r.img", "rb") as fh:
        raw = fh.read()
    assert b"RECSIZE=10 " in raw
    with open("bad.img", "wb") as fh:
        fh.write(raw.replace(b"RECSIZE=10 ", b"RECSIZE=50 ", 1))
    r = run_py(
        "try:\n"
        "    img = VicarRasterImage('bad.img')\n"
        "    img.read(0, 0, 10, 10)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('READ')\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout


# --- 77: GeoTIFF tags in a VICAR label parsed unchecked ---

GEO = (
    "PROPERTY='GEOTIFF'  GTMODELTYPEGEOKEY='2(ModelTypeGeographic)'  "
    "GTRASTERTYPEGEOKEY='1(RasterPixelIsArea)'  "
    "GEOGANGULARUNITSGEOKEY='9102(Angular_Degree)'  "
    "GEOGRAPHICTYPEGEOKEY='4326(GCS_WGS_84)'  {tags}  "
)


def write_vicar(fname, prop):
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
    ],
)
@pytest.mark.xfail(
    strict=True,
    reason="finding 77: a non number GeoTIFF tag gives a MapInfo from stack",
)
def test_f77_lite_geotiff_tag_not_a_number(isolated_dir, tags):
    write_vicar("t.img", GEO.format(tags=tags))
    # Lite must refuse it, not make a map from memory
    with pytest.raises(RuntimeError):
        geocal.VicarLiteRasterImage("t.img").map_info  # noqa: B018


@pytest.mark.xfail(
    strict=True, reason="finding 77: the transformation matrix tag isn't checked"
)
def test_f77_lite_transformation_tag_not_a_number(isolated_dir):
    tag = "MODELTRANSFORMATIONTAG='(0.5,0,0,X,0,-0.25,0,20,0,0,0,0,0,0,0,1)'"
    write_vicar("t.img", GEO.format(tags=tag))
    with pytest.raises(RuntimeError):
        geocal.VicarLiteRasterImage("t.img").map_info  # noqa: B018


# --- 76: an XML archive that lost its closing object tag ends the process ---


@pytest.mark.xfail(
    strict=True, reason="finding 76: XML archive without its closing tag aborts"
)
def test_f76_xml_archive_lost_closing_tag():
    r = run_py(
        "s = serialize_write_string(Ecr(7e6, 1e5, -2e5))\n"
        "if isinstance(s, bytes):\n"
        "    s = s.decode()\n"
        "tag = '</geocal_object>'\n"
        "i = s.index(tag)\n"
        "bad = s[:i] + s[i + len(tag) + 1:]\n"
        "try:\n"
        "    serialize_read_generic_string(bad)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('READ')\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout


# --- 56 (the TRE parts): RsmAdjustableParameterB's NPARM against the powers ---


# Passes since decision D5: the read already raised (P7's sizes check, findings
# 140 and 163), but the degree 3 RSM fit above raised for a pole first, which
# kept this an xfail
def test_f56_rsm_adjustable_parameter_b_nparm_mismatch():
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
        "i = s.index('06IR')\n"
        "# NPARM says 3 where the powers make 6 parameters\n"
        "bad = s[:i] + '03' + s[i + 2:]\n"
        "try:\n"
        "    a = RsmAdjustableParameterB.read_tre_string(bad)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('READ', a.number_parameter, len(a.parameter))\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout
