# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P2: real values read as
# integers (D6): findings 52, 53, 118, 136, 152, 183, 184, and (beside it, from
# the final review) 84 and 143. Each test is a strict xfail until the fix of its
# finding removes the mark, in the same commit. Finding 51 is a documentation
# fix (no test), 186's RpcImage copies are C++ only (RpcImage is not bound).
# The finder's programs are in script/bug_hunt/findings and
# script/bug_hunt/candidates (f130, f142, f169, f222, f258, k80, k81, k83,
# full_disk.py).
import math
import subprocess
import sys
import textwrap

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal
from geocal import (
    GdalRasterImage,
    ImageCoordinate,
    MapInfo,
    MapReprojectedImage,
    MemoryRasterImage,
    MemoryRasterImageFloat,
    RasterSubSample,
    Time,
)


def float_tif(name, data, mi=None):
    """Write a Float32 GeoTIFF (with a map if given) and open it again."""
    data = np.asarray(data, dtype=np.float64)
    if mi is None:
        f = GdalRasterImage(
            name, "GTiff", data.shape[0], data.shape[1], 1, GdalRasterImage.Float32
        )
    else:
        f = GdalRasterImage(name, "GTiff", mi, 1, GdalRasterImage.Float32)
    f.write(0, 0, data)
    f.close()
    return GdalRasterImage(name)


# --- 52: read_all_bands of a floating point file ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 52: read_all_bands float bands read_double truncated to int",
)
def test_f52_read_all_bands_read_double(isolated_dir):
    d = np.array([[1.5, -2.25], [100.75, 3.125]])
    mb = geocal.GdalMultiBand("f32.tif", "GTiff", 2, 2, 2, GdalRasterImage.Float32)
    for b in range(2):
        mb.raster_image(b).write(0, 0, d)
        mb.raster_image(b).close()
    del mb
    one = GdalRasterImage("f32.tif", 1).read_double(0, 0, 2, 2)
    assert np.allclose(one, d)  # one band at a time is right
    r = GdalRasterImage.read_all_bands("f32.tif")
    for b in range(2):
        assert np.allclose(r[b].read_double(0, 0, 2, 2), d)


# --- 53: RasterSubSample, MapReprojectedImage read_double ---


def float_map_image(n=20):
    mi = MapInfo(geocal.GeodeticConverter(), -118.0, 35.0, -117.9, 34.9, n, n)
    data = np.arange(n * n, dtype=np.float64).reshape(n, n) / 8 + 0.3
    return float_tif("f53.tif", data, mi), mi, data


@pytest.mark.xfail(
    strict=True, reason="finding 53: RasterSubSample.read_double truncated to int"
)
def test_f53_raster_sub_sample_read_double(isolated_dir):
    im, _, _ = float_map_image()
    s = RasterSubSample(im, 2, 2)
    expect = s.unchecked_read_double(1, 1)
    assert expect != math.floor(expect)  # a fraction to lose
    assert s.read_double(1, 1, 1, 1)[0, 0] == pytest.approx(expect)


@pytest.mark.xfail(
    strict=True, reason="finding 53: MapReprojectedImage.read_double truncated to int"
)
def test_f53_map_reprojected_image_read_double(isolated_dir):
    im, mi, data = float_map_image()
    r = MapReprojectedImage(im, mi)
    expect = r.unchecked_read_double(3, 4)
    assert expect == pytest.approx(data[3, 4], abs=1e-4)
    assert expect != math.floor(expect)
    assert r.read_double(3, 4, 1, 1)[0, 0] == pytest.approx(expect)


# --- 118: the in-memory copies of IgcMapProjected, IgcSimulated and
# RasterAveraged keep fractions ---


def make_igc(image):
    t = Time.parse_time("2015-02-03T10:00:00Z")
    ns = 64
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, ns / 2),
    )
    td = 7.5e-5
    tt = geocal.ConstantSpacingTimeTable(t, t + td * 64, td)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return geocal.IpiImageGroundConnection(
        ipi, geocal.SimpleDem(100.0), image(tt.max_line + 1, ns), "truth"
    )


def constant_float_image(value):
    def mk(nl, ns):
        img = MemoryRasterImageFloat(nl, ns)
        img.write(0, 0, np.full((nl, ns), value))
        return img

    return mk


@pytest.mark.xfail(
    strict=True,
    reason="finding 118: IgcMapProjected's in-memory copy of a float image is int",
)
def test_f118_igc_map_projected_float_defaults():
    igc = make_igc(constant_float_image(0.5))
    mi = igc.cover(geocal.cib01_mapinfo(0.5))
    # Without the copy it is right (the control, and where the map has data)
    ref = geocal.IgcMapProjected(mi, igc, 1, -1, False)
    covered = ref.read_double(0, 0, ref.number_line, ref.number_sample) != 0
    mp = geocal.IgcMapProjected(mi, igc)  # all defaults: Read_into_memory
    r = mp.read_double(0, 0, mp.number_line, mp.number_sample)
    assert covered.sum() > 100  # the map has pixels with data
    assert np.allclose(r[covered], 0.5, atol=1e-6)


@pytest.mark.xfail(
    strict=True,
    reason="finding 118: IgcSimulated's in-memory copy of a float image is int",
)
def test_f118_igc_simulated_float_defaults():
    igc = make_igc(constant_float_image(0.5))
    mi = igc.cover(geocal.cib01_mapinfo(0.5))
    mimg = MemoryRasterImageFloat(mi)
    mimg.write(0, 0, np.full((mi.number_y_pixel, mi.number_x_pixel), 0.5))
    ref = geocal.IgcSimulated(igc, mimg, -1, False)
    covered = ref.read_double(0, 0, ref.number_line, ref.number_sample) != 0
    s = geocal.IgcSimulated(igc, mimg)
    r = s.read_double(0, 0, s.number_line, s.number_sample)
    assert covered.sum() > 100
    assert np.allclose(r[covered], 0.5, atol=1e-6)


@pytest.mark.xfail(
    strict=True,
    reason="finding 118: AveragedImageGroundConnection In_memory of a float image is int",
)
def test_f118_averaged_igc_in_memory_float():
    igc = make_igc(constant_float_image(0.5))
    a = geocal.AveragedImageGroundConnection(igc, 2, 2, True).image
    r = a.read_double(0, 0, a.number_line, a.number_sample)
    assert np.allclose(r, 0.5, atol=1e-6)


@pytest.mark.xfail(
    strict=True,
    reason="finding 118: the in-memory average of an int image is truncated",
)
def test_f118_averaged_igc_in_memory_int_average():
    igc = make_igc(MemoryRasterImage)
    nl, ns = igc.number_line, igc.number_sample
    # Every 2 x 2 block is [[15, 5], [5, 5]]: the mean is 7.5
    d = np.full((nl, ns), 5, dtype=np.int32)
    d[0::2, 0::2] = 15
    igc.image.write(0, 0, d)
    for in_memory in (False, True):
        a = geocal.AveragedImageGroundConnection(igc, 2, 2, in_memory).image
        r = a.read_double(0, 0, a.number_line, a.number_sample)
        assert np.allclose(r, 7.5, atol=1e-6), f"In_memory {in_memory}"


# --- 136: multifile DEMs and RasterMultifile.read_double ---


def make_copernicus_tiles(d, tiles=((0, 123.75), (1, -4.75))):
    for lat, value in tiles:
        # The reference map of CopernicusDemData: 3600 pixels a degree
        mi = MapInfo(
            geocal.GeodeticConverter(), 100, lat + 1, 101, lat, 3600, 3600
        ).subset(0, 0, 20, 20)
        f = GdalRasterImage(
            str(d / f"n{lat}e100_cop_v1_L2.tif"),
            "GTiff",
            mi,
            1,
            GdalRasterImage.Float32,
        )
        f.write(0, 0, np.full((20, 20), value))
        f.close()
    return geocal.CopernicusDemData(str(d))


@pytest.mark.xfail(
    strict=True, reason="finding 136: CopernicusDem reads heights as integers"
)
def test_f136_copernicus_dem_height(tmp_path):
    make_copernicus_tiles(tmp_path)
    dem = geocal.CopernicusDem(str(tmp_path), True, geocal.SimpleDatum(0))
    assert dem.height_reference_surface(geocal.Geodetic(0.999, 100.001)) == (
        pytest.approx(123.75)
    )
    assert dem.height_reference_surface(geocal.Geodetic(1.999, 100.001)) == (
        pytest.approx(-4.75)
    )


@pytest.mark.xfail(
    strict=True, reason="finding 136: RasterMultifile.read_double is the int read"
)
def test_f136_raster_multifile_read_double(tmp_path):
    data = make_copernicus_tiles(tmp_path)
    ic = data.coordinate(geocal.Geodetic(0.999, 100.001))
    ln, smp = round(ic.line), round(ic.sample)
    assert data.unchecked_read_double(ln, smp) == pytest.approx(123.75)
    assert data.read_double(ln, smp, 1, 1)[0, 0] == pytest.approx(123.75)


# --- 152: copying a MemoryRasterImageFloat ---


def fraction_image():
    img = MemoryRasterImageFloat(3, 4)
    img.write(0, 0, np.array([[1.75, -2.5, 0.25, 7.125]] * 3))
    return img


@pytest.mark.xfail(
    strict=True, reason="finding 152: copy_raster of a MemoryRasterImageFloat is int"
)
def test_f152_copy_raster_memory_float():
    src = fraction_image()
    out = MemoryRasterImageFloat(3, 4)
    geocal.copy_raster(src, out)
    assert np.allclose(out.read_double(0, 0, 3, 4), src.read_double(0, 0, 3, 4))
    assert out.read_double(0, 0, 1, 1)[0, 0] == pytest.approx(1.75)


@pytest.mark.xfail(
    strict=True, reason="finding 152: GdalRasterImage.save of a float image is int"
)
def test_f152_save_float32(isolated_dir):
    src = fraction_image()
    GdalRasterImage.save("f152.tif", "GTiff", src, GdalRasterImage.Float32)
    r = GdalRasterImage("f152.tif").read_double(0, 0, 3, 4)
    assert np.allclose(r, src.read_double(0, 0, 3, 4))


@pytest.mark.xfail(
    strict=True,
    reason="finding 152: copy of the read_all_bands float bands is int",
)
def test_f152_copy_read_all_bands_band(isolated_dir):
    d = np.array([[1.75, -2.5], [0.25, 7.125]])
    float_tif("f152b.tif", d)
    band = GdalRasterImage.read_all_bands("f152b.tif")[0]
    out = MemoryRasterImageFloat(2, 2)
    geocal.copy_raster(band, out)
    assert np.allclose(out.read_double(0, 0, 2, 2), d)


# --- 183: MapReprojectedImage and RasterMultifile copy through int ---


@pytest.mark.xfail(
    strict=True, reason="finding 183: copy of a MapReprojectedImage truncates"
)
def test_f183_map_reprojected_image_copy(isolated_dir):
    n = 6
    mi = MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.06, 10.94, n, n)
    ii, jj = np.meshgrid(np.arange(n), np.arange(n), indexing="ij")
    src = float_tif("f183.tif", 1.75 + 0.01 * (ii + jj), mi)
    r = MapReprojectedImage(src, mi)
    out = MemoryRasterImageFloat(n, n)
    geocal.copy_raster(r, out)
    for j in range(1, 5):
        assert out.unchecked_read_double(2, j) == pytest.approx(
            r.unchecked_read_double(2, j), abs=1e-4
        )
    assert out.unchecked_read_double(2, 2) == pytest.approx(1.79, abs=1e-3)


@pytest.mark.xfail(
    strict=True, reason="finding 183: copy of a RasterMultifile subset truncates"
)
def test_f183_raster_multifile_copy(tmp_path):
    data = make_copernicus_tiles(tmp_path, tiles=((0, 123.75),))
    ic = data.coordinate(geocal.Geodetic(0.999, 100.001))
    ln, smp = round(ic.line), round(ic.sample)
    sub = geocal.SubRasterImage(data, ln, smp, 4, 4)
    out = MemoryRasterImageFloat(4, 4)
    geocal.copy_raster(sub, out)
    assert np.allclose(out.read_double(0, 0, 4, 4), 123.75)


# --- 184: QuickMosaic with a NaN fill value ---


@pytest.mark.xfail(
    strict=True, reason="finding 184: QuickMosaic with NaN fill copies no pixel"
)
def test_f184_quick_mosaic_nan_fill():
    n = 10
    mi = MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, n, n)
    img = MemoryRasterImageFloat(mi)
    img.write(0, 0, np.full((n, n), 1.5))
    for fill in (-9999.0, float("nan")):
        q = geocal.QuickMosaic(mi, [img], -1, -1, fill)
        v = q.read_double(0, 0, n, n)
        assert np.allclose(v, 1.5), f"fill {fill}"


# --- 84: a write error on a GDAL file is not silent ---


def run_limited(code):
    """Run code in a process whose files can't grow past 4096 bytes (as a full
    disk fails a write): SIGXFSZ ignored, so the write fails with EFBIG. The
    code prints RAISED if the library reports an error."""
    pre = textwrap.dedent(
        """
        import resource, signal
        import numpy as np
        import geocal
        from geocal import GdalRasterImage
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        def limit():
            resource.setrlimit(resource.RLIMIT_FSIZE, (4096, resource.RLIM_INFINITY))
        def failing(f):
            try:
                f()
            except RuntimeError:
                print("RAISED")
        """
    )
    r = subprocess.run(
        [sys.executable, "-c", pre + textwrap.dedent(code)],
        capture_output=True,
        text=True,
        timeout=120,
        check=False,
    )
    return r


@pytest.mark.xfail(
    strict=True,
    reason="finding 84, GTiff: GDAL 3.13 itself doesn't see the write error "
    "(libtiff prints it, FlushCache and Close return CE_None); a geocal "
    "workaround is the maintainer's decision",
)
def test_f84_gdal_new_file_write_error(isolated_dir):
    r = run_limited(
        """
        def w():
            limit()
            f = GdalRasterImage("fd.tif", "GTiff", 200, 200, 1, GdalRasterImage.Byte)
            f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
            f.flush()
            f.close()
            del f
        failing(w)
        """
    )
    assert "RAISED" in r.stdout, f"no error; stderr: {r.stderr[-500:]}"


@pytest.mark.xfail(
    strict=True,
    reason="finding 84, GTiff: GDAL 3.13 itself doesn't see the write error "
    "(libtiff prints it, FlushCache and Close return CE_None); a geocal "
    "workaround is the maintainer's decision",
)
def test_f84_gdal_copy_write_error(isolated_dir):
    r = run_limited(
        """
        def w():
            src = GdalRasterImage("fd_src.tif", "GTiff", 200, 200, 1, GdalRasterImage.Byte)
            src.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
            src.flush()
            limit()
            f = GdalRasterImage("fd_copy.tif", "GTiff", src)
            f.close()
            del f
        failing(w)
        """
    )
    assert "RAISED" in r.stdout, f"no error; stderr: {r.stderr[-500:]}"


@require_vicar
def test_f84_gdal_vicar_write_error(isolated_dir):
    r = run_limited(
        """
        def w():
            limit()
            f = GdalRasterImage("fd_g.img", "VICAR", 200, 200, 1, GdalRasterImage.Byte)
            f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
            f.close()
            del f
        failing(w)
        """
    )
    assert "RAISED" in r.stdout, f"no error; stderr: {r.stderr[-500:]}"


# --- 143: IpiImageGroundConnection.collinearity_residual with refraction and
# velocity aberration ---


def off_nadir_igc():
    t = Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.quat_rot("x", math.radians(30)),
        1,
        1000,
        2e-3,
        2e-3,
        700.0,
        geocal.FrameCoordinate(0, 500),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 3e-4)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)


def residual_at_own_point(igc):
    gc = igc.ground_coordinate(ImageCoordinate(1000, 900))
    ic = igc.image_coordinate(gc)
    return np.array(igc.collinearity_residual(gc, ic))


def test_f143_control_no_correction():
    # The setup is right: without a correction the residual is 0
    assert np.abs(residual_at_own_point(off_nadir_igc())).max() < 1e-3


def test_f143_collinearity_residual_refraction():
    igc = off_nadir_igc()
    gc0 = igc.ground_coordinate(ImageCoordinate(1000, 900))
    igc.ipi.refraction = geocal.RefractionSdp(0, gc0.latitude)
    assert np.abs(residual_at_own_point(igc)).max() < 1e-3


def test_f143_collinearity_residual_velocity_aberration():
    igc = off_nadir_igc()
    igc.ipi.velocity_aberration = geocal.VelocityAberrationExact()
    assert np.abs(residual_at_own_point(igc)).max() < 1e-3


def test_f143_collinearity_residual_jacobian_with_refraction():
    # The ground part of the jacobian (the last 3 columns) against a
    # finite difference of the residual, with both corrections
    igc = off_nadir_igc()
    gc0 = igc.ground_coordinate(ImageCoordinate(1000, 900))
    igc.ipi.refraction = geocal.RefractionSdp(0, gc0.latitude)
    igc.ipi.velocity_aberration = geocal.VelocityAberrationExact()
    ic = igc.image_coordinate(gc0)
    jac = np.array(igc.collinearity_residual_jacobian(gc0, ic))
    p = np.array(gc0.convert_to_cf().position)
    eps = 2.0
    for i in range(3):
        dp = np.zeros(3)
        dp[i] = eps
        rp = np.array(igc.collinearity_residual(geocal.Ecr(*(p + dp)), ic))
        rm = np.array(igc.collinearity_residual(geocal.Ecr(*(p - dp)), ic))
        fd = (rp - rm) / (2 * eps)
        assert jac[:, -3 + i] == pytest.approx(fd, rel=1e-4, abs=1e-8)
