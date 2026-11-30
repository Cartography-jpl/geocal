# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P11: errors, leaks and
# the rest on valid input (findings 82, 86, 150, 132, 146, 147, 160, 102, 156,
# and 185's small ones that python reaches). Each test is a strict xfail until
# its fix removes the mark; the assertion is the right answer. Calls that can
# crash, or that need a forked child or a failing system call, run in a
# subprocess.
import os
import shutil
import subprocess
import sys

import numpy as np
import pytest

import geocal


def run_py(code: str, *args: str) -> subprocess.CompletedProcess:
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code, *args],
        check=False,
        capture_output=True,
        text=True,
        timeout=300,
    )


def assert_ok(r: subprocess.CompletedProcess) -> None:
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-1500:]}"
    )


# --- 82: bare "iostream error" from four readers; IkonosReflectance ---


def error_text(f, *a) -> str:
    with pytest.raises(Exception) as ei:
        f(*a)
    return str(ei.value)


@pytest.mark.xfail(
    strict=True, reason="finding 82: QuickBirdEphemeris gives a bare iostream error"
)
def test_f82_quickbird_ephemeris_names_file(isolated_dir, unit_test_data):
    src = unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.EPH"
    with open("damaged.EPH", "wb") as fh:
        fh.write(src.read_bytes()[:200])
    assert "damaged.EPH" in error_text(geocal.QuickBirdEphemeris, "damaged.EPH")


@pytest.mark.xfail(
    strict=True, reason="finding 82: QuickBirdAttitude gives a bare iostream error"
)
def test_f82_quickbird_attitude_names_file(isolated_dir, unit_test_data):
    src = unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.ATT"
    with open("damaged.ATT", "wb") as fh:
        fh.write(src.read_bytes()[:200])
    assert "damaged.ATT" in error_text(geocal.QuickBirdAttitude, "damaged.ATT")


@pytest.mark.xfail(
    strict=True, reason="finding 82: QuickBirdTimeTable gives a bare iostream error"
)
def test_f82_quickbird_time_table_names_file(isolated_dir, unit_test_data):
    src = unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.IMD"
    with open("damaged.IMD", "wb") as fh:
        fh.write(src.read_bytes()[:200])
    assert "damaged.IMD" in error_text(geocal.QuickBirdTimeTable, "damaged.IMD")


@pytest.mark.xfail(
    strict=True, reason="finding 82: ArgusOrbit gives a bare iostream error"
)
def test_f82_argus_orbit_names_file(isolated_dir, unit_test_data):
    lines = (unit_test_data / "argus.csv").read_text().splitlines()
    with open("damaged.csv", "w") as fh:
        fh.write("\n".join(lines[:4]) + "\n" + lines[4][:30])
    assert "damaged.csv" in error_text(geocal.ArgusOrbit, "damaged.csv")


@pytest.mark.xfail(
    strict=True, reason="finding 82: IkonosReflectance with a field missing"
)
def test_f82_ikonos_reflectance_missing_field(isolated_dir, unit_test_data):
    lines = (unit_test_data / "418524_meta.txt").read_text().splitlines()
    kept = [x for x in lines if "Acquisition Date/Time:" not in x]
    assert len(kept) < len(lines)
    with open("meta.txt", "w") as fh:
        fh.write("\n".join(kept) + "\n")
    with pytest.raises(Exception) as ei:
        geocal.IkonosReflectance("meta.txt")
    # An error that names the file or the field, not "no attribute 'year'"
    assert not isinstance(ei.value, AttributeError)
    assert "meta.txt" in str(ei.value) or "Acquisition" in str(ei.value)


# --- 86: a read error in a SPICE binary kernel gives a NaN state ---


@pytest.mark.xfail(
    strict=True, reason="finding 86: a failed read of a SPICE kernel gives NaN"
)
def test_f86_spice_read_error(isolated_dir, unit_test_data):
    strace = shutil.which("strace")
    if strace is None:
        pytest.skip("strace not available")
    bsp = str(unit_test_data / "iss_kernel" / "spk" / "iss_2015.bsp")
    ker = str(unit_test_data / "iss_kernel" / "iss.ker")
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
        assert "INJECTED" in fh.read(), "the read wasn't made to fail"
    # Right: an error, or at least never a NaN position
    assert "RAISED" in r.stdout, r.stdout


# --- 150: a failed kernel breaks forked children ---


@pytest.mark.xfail(
    strict=True, reason="finding 150: a kernel that failed to load is reloaded in forks"
)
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


# --- 132: AirMspiOrbit refuses the last interval ---


@pytest.mark.xfail(
    strict=True, reason="finding 132: AirMspiOrbit refuses the last interval"
)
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


# --- 146: OrbitOffsetCorrection refuses its first time point ---


@pytest.mark.xfail(
    strict=True, reason="finding 146: OrbitOffsetCorrection refuses its first point"
)
def test_f146_orbit_offset_correction_first_point():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t - 100, t + 100)
    oc = geocal.OrbitOffsetCorrection(k, True)
    oc.insert_position_time_point(t)
    oc.insert_position_time_point(t + 10)
    oc.insert_attitude_time_point(t)
    oc.insert_attitude_time_point(t + 10)
    # Both ends of [first, last] are accepted
    for dt in (0.0, 1e-6, 5.0, 10.0):
        oc.orbit_data(t + dt)
    oc.orbit_data(geocal.TimeWithDerivative(t))
    oc.orbit_data(geocal.TimeWithDerivative(t + 10))


# --- 147: OrbitDes.convert_to_cf with attitude past the positions ---


@pytest.mark.xfail(
    strict=True, reason="finding 147: convert_to_cf with attitude past the positions"
)
def test_f147_orbit_des_convert_steps():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    k = geocal.KeplerOrbit(t, t + 10)
    p = geocal.PosCsephb(k, 3.0)
    a = geocal.AttCsattb(k, 1.0)
    od = geocal.OrbitDes(p, a)
    od.orbit_data(t + 5)
    od.convert_to_cf()
    assert od.pos_csephb.is_cf
    assert od.att_csattb.is_cf


# --- 160: CameraRadialDistortion k_distort sizes; Ipi extended ---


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


@pytest.mark.xfail(
    strict=True, reason="finding 160: k_distort of size 1 or 2 raises at every use"
)
@pytest.mark.parametrize("k", [[1e-3], [1e-3, 2e-5]])
def test_f160_k_distort_short(k):
    fc = geocal.FrameCoordinate(300.25, 700.75)
    padded = (list(k) + [0.0, 0.0])[:3]
    want = radial_cam(padded).sc_look_vector(fc, 0).look_vector
    got = radial_cam(k).sc_look_vector(fc, 0).look_vector
    assert np.allclose(got, want, rtol=1e-12)
    back = radial_cam(k).frame_coordinate(radial_cam(k).sc_look_vector(fc, 0), 0)
    assert back.line == pytest.approx(300.25, abs=1e-6)
    assert back.sample == pytest.approx(700.75, abs=1e-6)


@pytest.mark.xfail(
    strict=True, reason="finding 160: k_distort of size 0 is accepted then fails"
)
def test_f160_k_distort_empty():
    # Refused in the constructor (not at every use), or usable
    try:
        cam = radial_cam([])
    except (RuntimeError, ValueError):
        return
    cam.sc_look_vector(geocal.FrameCoordinate(300.25, 700.75), 0)


@pytest.mark.xfail(
    strict=True, reason="finding 160: Ipi.image_coordinate_extended isn't bound"
)
def test_f160_ipi_image_coordinate_extended_bound():
    assert hasattr(geocal.Ipi, "image_coordinate_extended")


# --- 102: K8 and K10 (K11 is C++ only; K4 and K7 are in P4) ---


@pytest.mark.xfail(
    strict=True, reason="finding 102 (K8): OrbitQuaternionList of one point"
)
def test_f102_orbit_quaternion_list_one_point():
    r = run_py(
        "t = Time.parse_time('2015-02-03T10:00:00Z')\n"
        "korb = KeplerOrbit(t - 100, t + 100)\n"
        "orb = OrbitQuaternionList([korb.orbit_data(t)])\n"
        "try:\n"
        "    p = np.array(orb.orbit_data(t).position_cf.position)\n"
        "except RuntimeError as e:\n"
        "    print('ERROR', str(e).split('\\n')[0])\n"
        "else:\n"
        "    want = np.array(korb.position_cf(t).position)\n"
        "    print('RIGHT' if np.allclose(p, want) else 'WRONG', p, want)\n"
    )
    assert_ok(r)
    # The one time the orbit covers gives the point itself
    assert "RIGHT" in r.stdout, r.stdout


@pytest.mark.xfail(
    strict=True, reason="finding 102 (K10): CalcRasterMultiBand out of range, empty"
)
def test_f102_calc_raster_multi_band_out_of_range_empty():
    bands = []
    for b in range(2):
        img = geocal.MemoryRasterImage(6, 8)
        img.write(0, 0, np.arange(48, dtype=np.int32).reshape(6, 8) + 100 * b)
        bands.append(img)
    mb = geocal.ScaleImageMultiBand(geocal.RasterImageMultiBandVariable(bands), 2.0)
    # The same request raises once a good read has been made
    mb.read_double(1, 2, 3, 4)
    with pytest.raises(RuntimeError):
        mb.read_double(-1, -1, 0, 0)
    mb = geocal.ScaleImageMultiBand(geocal.RasterImageMultiBandVariable(bands), 2.0)
    with pytest.raises(RuntimeError):
        mb.read_double(-1, -1, 0, 0)


# --- 156: OgrWrapper takes any "mars" GEOGCS for Mars ---


@pytest.mark.xfail(
    strict=True, reason="finding 156: OgrWrapper takes Marshall Islands for Mars"
)
def test_f156_ogr_wrapper_marshall_islands():
    w = geocal.OgrWrapper.from_epsg(4732)
    assert w.naif_code == 399
    assert geocal.OgrWrapper.from_epsg(4326).naif_code == 399
    c = geocal.OgrCoordinate(w, 169.0, 7.0, 0.0)
    assert c.latitude == pytest.approx(7.0, abs=0.01)
    assert c.longitude == pytest.approx(169.0, abs=0.01)


# --- 185: the small ones that python reaches (see also P13's tests) ---


@pytest.mark.xfail(
    strict=True, reason="finding 185: kernel_data_array_double stops at 1000 values"
)
def test_f185_kernel_data_array_1000(isolated_dir):
    n = 1500
    with open("big.tk", "w") as f:
        f.write("\\begindata\nGEOCAL_K51_ARRAY = (\n")
        f.write(",\n".join(str(i + 0.5) for i in range(n)))
        f.write("\n)\n\\begintext\n")
    geocal.Time.parse_time("2015-02-03T10:00:00Z")
    geocal.SpiceHelper.add_kernel(os.path.abspath("big.tk"))
    try:
        v = geocal.SpiceHelper.kernel_data_array_double("GEOCAL_K51_ARRAY")
    except RuntimeError:
        return
    assert len(v) == n
    assert v[-1] == n - 1 + 0.5


@pytest.mark.xfail(
    strict=True, reason="finding 185: TiePointCollection.data_array drops images"
)
def test_f185_tie_point_collection_data_array_images():
    tp1 = geocal.TiePoint(2)
    tp1.image_coordinate(0, geocal.ImageCoordinate(10, 20))
    tp2 = geocal.TiePoint(3)
    tp2.image_coordinate(0, geocal.ImageCoordinate(11, 21))
    tp2.image_coordinate(2, geocal.ImageCoordinate(12, 22))
    tc = geocal.TiePointCollection([tp1, tp2])
    try:
        a = tc.data_array(None)
    except RuntimeError:
        return
    # The image count comes from the largest tie point, so the third image
    # of the second one is kept
    assert 12.0 in a[1] and 22.0 in a[1], a.tolist()


@pytest.mark.xfail(
    strict=True, reason="finding 185: QuickBirdOrbit builds the .ATT name wrongly"
)
def test_f185_quickbird_orbit_att_name(isolated_dir, unit_test_data):
    base = "06JAN06033849-P1BS-005545519120_01_P001"
    shutil.copy(unit_test_data / (base + ".EPH"), "qb.EPH.txt")
    shutil.copy(unit_test_data / (base + ".ATT"), "qb.ATT.txt")
    orb = geocal.QuickBirdOrbit("qb.EPH.txt")
    assert orb.min_time < orb.max_time


@pytest.mark.xfail(
    strict=True, reason="finding 185: IfstreamCs strips # inside quoted values"
)
def test_f185_ifstream_cs_hash_in_quotes(isolated_dir):
    with open("c.cfg", "w") as f:
        f.write('# a comment\n"band #1" : name\n5 : count\n')
    c = geocal.MspiConfigFile("c.cfg")
    assert c.have_key("name")
    assert c.value_string("name") == "band #1"
    assert c.value_string("count") == "5"
