# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P8: files and readers
# (findings 129, 130, 134, 135, 121, 125, 85, 89, 99, 182, 180). Each test is a
# strict xfail until its fix removes the mark; the assertion is the right
# answer. Finding 84 is in P2's file. Calls that can crash or that need a
# changed environment run in a subprocess.
import gc
import os
import re
import shutil
import struct
import subprocess
import sys

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal


def run_py(code: str, env: dict | None = None) -> subprocess.CompletedProcess:
    pre = "import numpy as np\nfrom geocal import *\n"
    e = dict(os.environ)
    if env:
        e.update(env)
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=300,
        env=e,
    )


# --- a VICAR file written byte by byte, so no reader of ours made it ---

NL, NS = 4, 5
GEO = (
    "PROPERTY='GEOTIFF'  GTMODELTYPEGEOKEY='2(ModelTypeGeographic)'  "
    "GTRASTERTYPEGEOKEY='{rt}'  GEOGANGULARUNITSGEOKEY='9102(Angular_Degree)'  "
    "GEOGRAPHICTYPEGEOKEY='4326(GCS_WGS_84)'  {tags}  "
)
POINT = "2(RasterPixelIsPoint)"
MAT = "MODELTRANSFORMATIONTAG='({a},{b},0,{x},{c},{d},0,{y},0,0,0,0,0,0,0,1)'"


def write_vicar(fname, typ="BYTE", prop="", intfmt="LOW", realfmt="RIEEE", data=None):
    """One band, NL x NS, of BYTE (value 10 line + s) or REAL; data is the
    raw bytes of the image if given."""
    size = {"BYTE": 1, "REAL": 4}[typ]
    recsize = NS * size
    lbl = (
        f"FORMAT='{typ}'  TYPE='IMAGE'  BUFSIZ=20480  DIM=3  EOL=0  "
        f"RECSIZE={recsize}  ORG='BSQ'  NL={NL}  NS={NS}  NB=1  N1={NS}  "
        f"N2={NL}  N3=1  N4=0  NBB=0  NLB=0  HOST='X86-LINUX'  "
        f"INTFMT='{intfmt}'  REALFMT='{realfmt}'  BHOST='VAX-VMS'  "
        f"BINTFMT='LOW'  BREALFMT='VAX'  BLTYPE=''  {prop}"
        f"TASK='P08'  USER='x'  DAT_TIM='Sun Nov 29 10:00:00 2026'  "
    )
    lblsize = ((len(lbl) + 24) // recsize + 1) * recsize
    lbl = f"LBLSIZE={lblsize}".ljust(24) + lbl
    out = lbl.encode().ljust(lblsize, b"\0")
    if data is None:
        data = bytes(10 * ln + s for ln in range(NL) for s in range(NS))
    with open(fname, "wb") as f:
        f.write(out + data)


# --- 129: VicarLiteFile reads a pixel is point map half a pixel off ---


@require_vicar
def test_f129_lite_pixel_is_point_map(isolated_dir):
    prop = GEO.format(rt=POINT, tags=MAT.format(a=0.5, b=0, c=0, d=-0.25, x=10, y=20))
    write_vicar("p.img", prop=prop)
    img = geocal.VicarLiteRasterImage("p.img")
    # Pixel is point: the tie point is the centre of pixel (0, 0)
    g = img.ground_coordinate(geocal.ImageCoordinate(0, 0))
    assert g.longitude == pytest.approx(10.0, abs=1e-6)
    assert g.latitude == pytest.approx(20.0, abs=1e-6)
    g = img.ground_coordinate(geocal.ImageCoordinate(NL - 1, NS - 1))
    assert g.longitude == pytest.approx(12.0, abs=1e-6)
    assert g.latitude == pytest.approx(19.25, abs=1e-6)


def make_rpc():
    rpc = geocal.Rpc()
    rpc.rpc_type = geocal.Rpc.RPC_B
    rpc.error_bias = 3.5
    rpc.error_random = 1.25
    rpc.line_offset, rpc.line_scale = 50, 50
    rpc.sample_offset, rpc.sample_scale = 50, 50
    rpc.latitude_offset, rpc.latitude_scale = 35, 0.1
    rpc.longitude_offset, rpc.longitude_scale = -118, 0.1
    rpc.height_offset, rpc.height_scale = 100, 500
    ln, ld, sn, sd = ([0.0] * 20 for _ in range(4))
    ln[2], sn[1], ld[0], sd[0] = 1.0, 1.0, 1.0, 1.0
    rpc.line_numerator, rpc.line_denominator = ln, ld
    rpc.sample_numerator, rpc.sample_denominator = sn, sd
    return rpc


@require_vicar
def test_f129_lite_rpc_error_terms(isolated_dir):
    f = geocal.VicarRasterImage("rpc.img", "BYTE", 100, 100)
    f.set_rpc(make_rpc())
    f.write(0, 0, np.zeros((100, 100), dtype=np.int32))
    f.close()
    assert geocal.VicarRasterImage("rpc.img").rpc.error_bias == 3.5
    for img in (geocal.VicarLiteRasterImage("rpc.img"), geocal.vicar_open("rpc.img")):
        assert img.rpc.error_bias == 3.5
        assert img.rpc.error_random == 1.25


# --- 130: VICAR map labels, two round trip problems ---


def corners(img_or_map, ncol=8, nrow=6):
    r = []
    for ln, s in ((0, 0), (nrow - 1, ncol - 1)):
        if isinstance(img_or_map, geocal.MapInfo):
            g = img_or_map.ground_coordinate(s, ln)
        else:
            g = img_or_map.ground_coordinate(geocal.ImageCoordinate(ln, s))
        r.append((g.longitude, g.latitude))
    return r


@require_vicar
def test_f130_map_across_date_line(isolated_dir):
    m = geocal.MapInfo(geocal.GeodeticConverter(), 179, 20, 181, 18.5, 8, 6)
    f = geocal.VicarRasterImage("d.img", m, "BYTE")
    f.write(0, 0, np.zeros((6, 8), dtype=np.int32))
    f.close()
    img = geocal.VicarRasterImage("d.img")
    # (179.125, 19.875) to (-179.125, 18.625), as GDAL and lite read it
    (lon0, lat0), (lon1, lat1) = corners(img)
    assert lon0 == pytest.approx(179.125, abs=1e-6)
    assert lat0 == pytest.approx(19.875, abs=1e-6)
    assert lon1 == pytest.approx(-179.125, abs=1e-6)
    assert lat1 == pytest.approx(18.625, abs=1e-6)


@require_vicar
def test_f130_set_map_info_deletes_old_tags(isolated_dir):
    gc_ = geocal.GeodeticConverter()
    north_up = geocal.MapInfo(gc_, 10, 20, 14, 18.5, 8, 6)
    rotated = geocal.MapInfo(gc_, np.array([10.0, 0.5, 0.1, 20.0, 0.2, -0.25]), 8, 6)
    f = geocal.VicarRasterImage("b.img", north_up, "BYTE")
    f.write(0, 0, np.zeros((6, 8), dtype=np.int32))
    f.close()
    f = geocal.VicarRasterImage("b.img", 1, geocal.VicarFile.UPDATE)
    f.set_map_info(rotated)
    f.close()
    right = corners(rotated)
    for img in (
        geocal.VicarRasterImage("b.img"),
        geocal.VicarLiteRasterImage("b.img"),
        geocal.GdalRasterImage("b.img"),
    ):
        got = corners(img)
        assert np.allclose(got, right, atol=1e-6), type(img).__name__


# --- 134: VicarFile::rsm doesn't delete the other kind of RSM label ---


def make_rsm(line_offset):
    r = geocal.Rpc()
    r.rpc_type = geocal.Rpc.RPC_B
    r.line_offset, r.line_scale = line_offset, 50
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
    return rsm, igc


@require_vicar
def test_f134_rsm_other_kind_deleted(isolated_dir):
    rsm1, igc = make_rsm(50)
    rsm2, _ = make_rsm(60)
    g = igc.ground_coordinate(geocal.ImageCoordinate(10, 10))
    assert rsm1.image_coordinate(g)[0].line == pytest.approx(10.0, abs=1e-3)
    assert rsm2.image_coordinate(g)[0].line == pytest.approx(20.0, abs=1e-3)
    f = geocal.VicarRasterImage("r.img", "BYTE", 100, 100)
    f.write(0, 0, np.zeros((100, 100), dtype=np.int32))
    f.set_rsm(rsm1, geocal.VicarFile.RSM_NITF_FILE)
    f.close()
    f = geocal.VicarRasterImage("r.img", 1, geocal.VicarFile.UPDATE)
    f.set_rsm(rsm2, geocal.VicarFile.RSM_XML_FILE)
    f.close()
    for img in (
        geocal.VicarRasterImage("r.img"),
        geocal.VicarLiteRasterImage("r.img"),
    ):
        line = img.rsm.image_coordinate(g)[0].line
        assert line == pytest.approx(20.0, abs=1e-3), type(img).__name__


# --- 135: VicarLiteFile opens files it can't read ---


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


@require_vicar
def test_f135_geoid_compressed_file(isolated_dir):
    ref = geocal.DatumGeoid96()
    src = geocal.VicarLiteRasterImage(ref.file_name)
    f = geocal.VicarRasterImage(
        "geoid_basic.hlf", src.map_info, "HALF", 1, "BSQ", 100, geocal.VicarFile.BASIC
    )
    for ln in range(0, src.number_line, 100):
        n = min(100, src.number_line - ln)
        f.write(ln, 0, src.read(ln, 0, n, src.number_sample))
    f.close()
    assert geocal.VicarFile("geoid_basic.hlf")["COMPRESS"][0] == "BASIC"
    g = geocal.Geodetic(34.2, -118.0)
    d = geocal.DatumGeoid96("geoid_basic.hlf")
    assert d.undulation(g) == pytest.approx(ref.undulation(g), abs=1e-6)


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


# --- 125: a NaN no data value is never recognized ---


def test_f125_dem_nan_no_data(isolated_dir):
    from osgeo import gdal

    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, 10, 10)
    f = geocal.GdalRasterImage("d.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Float32)
    a = np.full((10, 10), 100.0)
    a[5, 5] = np.nan
    f.write(0, 0, a)
    f.close()
    ds = gdal.Open("d.tif", gdal.GA_Update)
    ds.GetRasterBand(1).SetNoDataValue(float("nan"))
    ds = None
    d = geocal.GdalDem("d.tif", geocal.SimpleDatum(0), 1, False)
    assert d.elevation(0, 0) == pytest.approx(100.0)
    # Documented: a no data pixel gives 0 m
    assert d.elevation(5, 5) == 0.0
    h = d.height_reference_surface(mi.ground_coordinate(5.25, 5.25))
    assert not np.isnan(h)
    d = geocal.GdalDem("d.tif", geocal.SimpleDatum(0), 1, True)
    with pytest.raises(RuntimeError):
        d.elevation(5, 5)


# --- 85: a read error in an MSPI configuration file ---


def test_f85_mspi_config_read_error(isolated_dir, unit_test_data):
    strace = shutil.which("strace")
    if strace is None:
        pytest.skip("strace not available")
    fname = str(unit_test_data / "AIRMSPI_CONFIG_CAMERA_MODEL_0003.config")
    prog = (
        "import geocal\n"
        "try:\n"
        f"    g = geocal.MspiGimbal({fname!r})\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('VALUES', g.epsilon, g.psi, g.theta)\n"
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
    # The file says 1.25, 0, 0.059: a failed read must raise, not give 0
    assert "RAISED" in r.stdout, r.stdout


# --- 89: an RPC set on a GDAL file lost with the auxiliary files off ---


def test_f89_rpc_lost_without_pam(isolated_dir, unit_test_data):
    rpcfile = str(unit_test_data / "golden" / "cxx" / "Rpc.xml")
    r = run_py(
        f"rpc = read_shelve({rpcfile!r})\n"
        "out = GdalRasterImage('f89.ntf', 'NITF', 16, 24, 1, GdalRasterImage.UInt16)\n"
        "out.write(0, 0, np.ones((16, 24), dtype=np.int32))\n"
        "try:\n"
        "    out.set_rpc(rpc)\n"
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


def test_f89_rpc_vicar_without_pam(isolated_dir, unit_test_data):
    # The VICAR driver keeps the RPC in the file's label, so an RPC written to
    # a new VICAR file with GDAL's auxiliary files off reads back.
    from osgeo import gdal

    if gdal.GetDriverByName("VICAR") is None:
        pytest.skip("no GDAL VICAR driver")
    rpcfile = str(unit_test_data / "golden" / "cxx" / "Rpc.xml")
    r = run_py(
        f"rpc = read_shelve({rpcfile!r})\n"
        "out = GdalRasterImage('f89.img', 'VICAR', 16, 24, 1, GdalRasterImage.Byte)\n"
        "out.write(0, 0, np.ones((16, 24), dtype=np.int32))\n"
        "out.set_rpc(rpc)\n"
        "out.close()\n"
        "r = GdalRasterImage('f89.img', 1, 'VICAR', '', '', 4, False).rpc\n"
        "for a in ('line_offset', 'sample_scale', 'height_offset', 'latitude_scale'):\n"
        "    assert getattr(r, a) == getattr(rpc, a), a\n"
        "for a in ('line_numerator', 'sample_denominator'):\n"
        "    assert np.allclose(getattr(r, a), getattr(rpc, a), rtol=1e-14, atol=0), a\n"
        "print('OK')\n",
        env={"GDAL_PAM_ENABLED": "NO"},
    )
    assert r.returncode == 0, r.stderr[-1000:]
    assert "OK" in r.stdout, r.stdout
    assert not [f for f in os.listdir(".") if f.endswith(".aux.xml")]


# --- 99: MemoryMapArray leaves its descriptor open when it throws ---


def test_f99_memory_map_array_closes_on_throw(isolated_dir):
    with open("small.half", "wb") as fh:
        fh.write(b"\0" * 1000)

    def nopen():
        # Descriptors open on the file (a count of all of them can move
        # with other descriptors of the process)
        n = 0
        for fd in os.listdir("/proc/self/fd"):
            try:
                if os.readlink(f"/proc/self/fd/{fd}").endswith("small.half"):
                    n += 1
            except OSError:
                pass
        return n

    for _ in range(20):
        with pytest.raises(RuntimeError):
            geocal.DidDatum("small.half")
    gc.collect()
    assert nopen() == 0


# --- 182: VicarLiteFile takes the byte order of real data from INTFMT ---


@require_vicar
def test_f182_lite_realfmt(isolated_dir):
    vals = np.array([[1.5, -2.25, 3.0, 4.0, 5.0], [0, 0, 0, 0, 0]] * 2)
    data = struct.pack(">" + "f" * (NL * NS), *vals.ravel()[: NL * NS])
    write_vicar("r.img", typ="REAL", intfmt="LOW", realfmt="IEEE", data=data)
    rtl = geocal.VicarRasterImage("r.img").read_double(0, 0, 1, 3)[0]
    assert rtl.tolist() == [1.5, -2.25, 3.0]
    lite = geocal.VicarLiteRasterImage("r.img").read_double(0, 0, 1, 3)[0]
    assert lite.tolist() == [1.5, -2.25, 3.0]


# --- 180: ArgusOrbit and its frame files disagree on a duplicate record ---

ARGUS_CSV = """File,Camera,Time,Lat,Lon,Alt,Roll,Pitch,Heading
2009-05-31 00:00:00
a.JPG,CAM01,100.0,12.5,-7.95,9156.0,0.0,0.0,10.0
b.JPG,CAM01,100.1,12.5,-7.95,9156.0,0.0,0.0,20.0
c.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,30.0
d.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,40.0
e.JPG,CAM01,110.0,12.6,-7.94,9156.0,0.0,0.0,50.0
"""


def test_f180_argus_orbit_duplicate_record(isolated_dir):
    with open("nav.csv", "w") as fh:
        fh.write(ARGUS_CSV)
    orb = geocal.ArgusOrbit("nav.csv")
    # The warning says "Using the second file"
    assert orb.nav(0, 1).file_name == "b.JPG"
    n2 = orb.nav(0, 2)
    assert n2.file_name == "d.JPG"
    # and nav and the orbit agree on the record
    od = orb.orbit_data(n2.time)

    def comp(q):
        return np.array(
            [q.R_component_1, q.R_component_2, q.R_component_3, q.R_component_4]
        )

    assert np.allclose(comp(od.sc_to_cf), comp(n2.sc_to_cf), atol=1e-9)
