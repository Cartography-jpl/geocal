# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P10: crashes on valid
# input (findings 32, 74, 75, 83, 116, 127, 151, 155, 170). Each test is a
# strict xfail until its fix removes the mark; the assertion is the right
# answer. Every call that can crash or read freed memory runs in a subprocess,
# so a crash is an ordinary test failure and doesn't take pytest down.
import os
import shutil
import subprocess
import sys

import pytest
from fixtures.require_check import require_vicar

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


# --- 32: a band of a MemoryMultiBand after the MemoryMultiBand is gone ---


@pytest.mark.xfail(
    strict=True, reason="finding 32: MemoryMultiBand bands don't keep its array alive"
)
def test_f32_memory_multi_band_band_outlives_parent():
    r = run_py(
        "import gc\n"
        "def img():\n"
        "    m = MemoryRasterImage(200, 300)\n"
        "    m.write(0, 0, np.full((200, 300), 7, dtype=np.int32))\n"
        "    return m\n"
        "b = MemoryMultiBand(RasterImageMultiBandVariable([img(), img()])).raster_image(0)\n"
        "gc.collect()\n"
        "junk = [np.full(60000, 3, dtype=np.int32) for _ in range(200)]\n"
        "print('VALUES', np.unique(b.read_all()).tolist())\n"
    )
    assert_ok(r)
    assert "VALUES [7]" in r.stdout, r.stdout


# --- 74: a refused write on a VicarRasterImage ends the process later ---


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 74: refused write is rewritten in the destructor"
)
@pytest.mark.parametrize("access", ["UPDATE", "READ"])
def test_f74_refused_write_then_destroy(isolated_dir, access):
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
    assert "still alive" in r.stdout
    # The file is untouched
    assert geocal.VicarRasterImage("f74.img").read(0, 0, 1, 1)[0, 0] == 1


# --- 75: write on a VicarLiteRasterImage opened for reading ---


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 75: lite write to a read only map is a segfault"
)
def test_f75_lite_write_read_only(isolated_dir):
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


# --- 83: closing a VICAR or IBIS file fails, the destructor closes it again ---


def strace_run(code: str, fname: str, when: int) -> subprocess.CompletedProcess:
    strace = shutil.which("strace")
    if strace is None:
        pytest.skip("strace not available")
    with open("prog.py", "w") as fh:
        fh.write("import numpy as np\nfrom geocal import *\n" + code)
    r = subprocess.run(
        [
            strace, "-f", "-o", "trace.txt", "-P", fname,
            "-P", os.path.realpath(fname),
            "-e", "trace=write,close,ftruncate,openat",
            "-e", f"inject=write:error=ENOSPC:when={when}",
            sys.executable, "prog.py",
        ],
        check=False, capture_output=True, text=True, timeout=300,
    )  # fmt: skip
    if r.returncode != 0 and "ptrace" in r.stderr:
        pytest.skip("strace can't trace here: " + r.stderr[-200:])
    with open("trace.txt") as fh:
        assert "INJECTED" in fh.read(), "no call was made to fail"
    return r


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 83: failed close of a VICAR file closes it twice"
)
def test_f83_vicar_close_fails(isolated_dir):
    r = strace_run(
        "mi = MapInfo(GeodeticConverter(), 10, 20, 15, 15, 10, 10)\n"
        'f = VicarRasterImage("f83.img", mi, "BYTE")\n'
        "try:\n"
        "    f.write(0, 0, 5)\n"
        "    f.close()\n"
        "except RuntimeError:\n"
        "    print('close raised', flush=True)\n"
        "del f\n"
        "print('still alive', flush=True)\n",
        "f83.img",
        1,
    )
    assert_ok(r)
    assert "still alive" in r.stdout


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 83: failed close of an IBIS file closes it twice"
)
def test_f83_ibis_close_fails(isolated_dir):
    r = strace_run(
        'f = IbisFile("f83.img", 10, ["FULL", "DOUB"])\n'
        "try:\n"
        "    f.close()\n"
        "except RuntimeError:\n"
        "    print('close raised', flush=True)\n"
        "del f\n"
        "print('still alive', flush=True)\n",
        "f83.img",
        2,
    )
    assert_ok(r)
    assert "still alive" in r.stdout


# --- 116: a TiePointCollection appended to while iterated ---


@pytest.mark.xfail(
    strict=True, reason="finding 116: iterator of a TiePointCollection after append"
)
def test_f116_tie_point_collection_iterate_and_append():
    # A list sees the appended items (103); the other defined answer is a
    # python error from the iterator. Never freed memory or a wrong count.
    r = run_py(
        "t = TiePointCollection()\n"
        "for i in range(3):\n"
        "    t.append(TiePoint(2))\n"
        "n = 0\n"
        "try:\n"
        "    for tp in t:\n"
        "        n += 1\n"
        "        if n == 1:\n"
        "            for k in range(100):\n"
        "                t.append(TiePoint(2))\n"
        "        if n > 200:\n"
        "            break\n"
        "except (RuntimeError, ValueError):\n"
        "    n = 'error'\n"
        "print('SEEN', n)\n"
    )
    assert_ok(r)
    assert "SEEN 103" in r.stdout or "SEEN error" in r.stdout, r.stdout


# --- 127: int product for a buffer size in read_all_bands ---


@pytest.mark.xfail(
    strict=True, reason="finding 127: read_all_bands sizes its buffer with an int"
)
def test_f127_read_all_bands_int_product(isolated_dir):
    from osgeo import gdal

    gdal.UseExceptions()
    # 46341 x 46341 values: the int product wraps negative, and the buffer is
    # refused with "max_size" every time. (65537 x 65536 wraps to a small
    # buffer and usually crashes, but that depends on the heap, so a strict
    # xfail could pass by chance.) Once fixed this reads about 2 GB: the fixer
    # may want a cheaper check, such as a size limit with a clear error.
    gdal.GetDriverByName("GTiff").Create(
        "big.tif", 46341, 46341, 1, gdal.GDT_Byte, ["SPARSE_OK=TRUE", "TILED=YES"]
    )
    r = run_py(
        "try:\n"
        "    b = GdalRasterImage.read_all_bands('big.tif')\n"
        "except (RuntimeError, MemoryError) as e:\n"
        "    print('ERROR', str(e).split('\\n')[0])\n"
        "else:\n"
        "    print('IMAGES', len(b), b[0].number_line, b[0].number_sample)\n"
    )
    assert_ok(r)
    # Either the image, or an error that isn't the wrapped size
    assert "IMAGES 1 46341 46341" in r.stdout or (
        "ERROR" in r.stdout and "max_size" not in r.stdout
    ), r.stdout


# --- 151: atan2 with one constant operand ---

AD_CHILD = r"""
import math
AD = AutoDerivativeDouble
x0, y0, z0 = 0.3, 0.4, 0.8
def az(x, y):
    return math.degrees(math.atan2(x, y)) + 180.0
h = 1e-6
dx = (az(x0 + h, y0) - az(x0 - h, y0)) / (2 * h)
dy = (az(x0, y0 + h) - az(x0, y0 - h)) / (2 * h)
if CASE == "x_var":
    lv = LnLookVectorWithDerivative(AD(x0, 0, 2), AD(y0), AD(z0))
    want = [dx, 0.0]
else:
    lv = LnLookVectorWithDerivative(AD(x0), AD(y0, 1, 2), AD(z0))
    want = [0.0, dy]
v = lv.view_azimuth
print("VALUE", v.value, "GRAD", [float(g) for g in v.gradient], "WANT", want)
"""


@pytest.mark.xfail(
    strict=True, reason="finding 151: atan2 with one constant operand is a segfault"
)
@pytest.mark.parametrize("case", ["x_var", "y_var"])
def test_f151_atan2_one_constant(case):
    r = run_py(f"CASE = {case!r}\n" + AD_CHILD)
    assert_ok(r)
    line = next(x for x in r.stdout.splitlines() if x.startswith("VALUE"))
    grad = eval(line.split("GRAD")[1].split("WANT")[0])
    want = eval(line.split("WANT")[1])
    assert grad == pytest.approx(want, rel=1e-4, abs=1e-6)


@pytest.mark.xfail(
    strict=True, reason="finding 151: QuaternionCamera.euler_with_derivative crashes"
)
def test_f151_euler_with_derivative_constant_component():
    r = run_py(
        "AD = AutoDerivativeDouble\n"
        "cam = QuaternionCamera(Quaternion_double(1, 0, 0, 0), 10, 10, 1e-3, 1e-3,\n"
        "    100.0, FrameCoordinate(5, 5))\n"
        "cam.frame_to_sc_with_derivative = quat_rot_z(AD(0.3, 0, 1))\n"
        "e = cam.euler_with_derivative\n"
        "print('EPS', e[0].value, [float(g) for g in e[0].gradient])\n"
    )
    assert_ok(r)
    line = next(x for x in r.stdout.splitlines() if x.startswith("EPS"))
    assert line.startswith("EPS 0.3 [1.0]") or "[1.0]" in line, line


# --- 155: TiePoint.ic_pred with no ground location ---


@require_vicar
@pytest.mark.xfail(
    strict=True,
    reason="finding 155: ic_pred without a ground location ends the process",
)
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
        "try:\n"
        f"    tp.{call}(igccol)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('RETURNED')\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout, r.stdout


# --- 170: PosCsephb and AttCsattb with one record ---

ORB = (
    "t = Time.parse_time('2015-02-03T10:00:00Z')\n"
    "orb = KeplerOrbit(t, t + 10)\n"
    "od = orb.orbit_data(t)\n"
)


@pytest.mark.xfail(
    strict=True, reason="finding 170: PosCsephb of one record reads row -1"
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
    # A step longer than the orbit gives one record: the position at it, or
    # an error; never row -1.
    r = run_py(
        ORB + f"p = PosCsephb(orb, 30.0, PosCsephb.{itype}, PosCsephb.{order})\n"
        "try:\n"
        "    pv = np.array(p.pos_vel(t))\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    truth = np.concatenate([np.array(od.position_ci.position),\n"
        "        np.array(od.velocity_ci)])\n"
        "    ok = np.allclose(pv[:3], truth[:3], rtol=1e-6) and np.allclose(\n"
        "        pv[3:], truth[3:], rtol=1e-3, atol=1e-3)\n"
        "    print('RIGHT' if ok else 'WRONG', pv, truth)\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout or "RIGHT" in r.stdout, r.stdout


# Passes since P4's fix of finding 63 (nearest neighbour takes the nearest
# sample, clamped to the records there are)
@pytest.mark.parametrize("itype,order", [("NEAREST_NEIGHBOR", "NO_LAGRANGE")])
def test_f170_att_csattb_one_record(itype, order):
    r = run_py(
        ORB + f"a = AttCsattb(orb, 30.0, AttCsattb.{itype}, AttCsattb.{order})\n"
        "try:\n"
        "    q = a.att_q(t)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    q = np.array([q.R_component_1, q.R_component_2, q.R_component_3,\n"
        "        q.R_component_4])\n"
        "    e = od.sc_to_ci\n"
        "    e = np.array([e.R_component_1, e.R_component_2, e.R_component_3,\n"
        "        e.R_component_4])\n"
        "    ok = np.allclose(q, e, atol=1e-6) or np.allclose(q, -e, atol=1e-6)\n"
        "    print('RIGHT' if ok else 'WRONG', q, e)\n"
    )
    assert_ok(r)
    assert "RAISED" in r.stdout or "RIGHT" in r.stdout, r.stdout
