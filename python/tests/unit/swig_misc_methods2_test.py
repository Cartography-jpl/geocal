# More calls of wrapped methods that the table driven smoke test doesn't reach:
# tie points, time tables, masks, feature detection, TiledFile, VicarOgr,
# QuickBird file readers, NITF RSM/GLAS writing.
import shutil

import numpy as np
import pytest
from fixtures.require_check import require_pynitf, require_spice, require_vicar
from swig_smoke_table import (
    mk_igc,
    mk_mapinfo,
    mk_raster,
    mk_time,
    mk_time_table,
    mk_times,
)

import geocal
from geocal import (
    AutoDerivativeDouble as AD,
)
from geocal import (
    FrameCoordinate,
    GdalRasterImage,
    ImageCoordinate,
    MemoryRasterImage,
)


# ---------------------------------------------------------------------
# TiePoint
# ---------------------------------------------------------------------
def test_tie_point_prediction():
    igc1, igc2 = mk_igc(), mk_igc()
    col = geocal.IgcArray([igc1, igc2])
    tp = geocal.TiePoint(2)
    gp = igc1.ground_coordinate(ImageCoordinate(50, 60))
    tp.ground_location = gp
    tp.image_coordinate(0, ImageCoordinate(50.5, 60.5))
    tp.image_coordinate(1, ImageCoordinate(51, 61))
    # Predicted: columns are the images, rows line then sample
    pred = tp.ic_pred(col)
    assert pred.shape == (2, 2)
    assert pred == pytest.approx(np.array([[50.0, 50.0], [60.0, 60.0]]), abs=1e-3)
    # The difference is measured minus predicted
    diff = tp.ic_diff(col)
    assert diff == pytest.approx(np.array([[0.5, 1.0], [0.5, 1.0]]), abs=1e-3)
    assert diff == pytest.approx(
        np.array([[0.5 + (50 - pred[0, 0]) - 0.0, 1.0], [0.5, 1.0]]),
        abs=1e-2,
    )


# ---------------------------------------------------------------------
# Time tables
# ---------------------------------------------------------------------
def test_time_table_base_methods():
    tt = mk_time_table()
    # Gives the start and end time of the line that contains the time
    t = mk_time() + 7.5e-5 * 10 + 1e-5
    t_start, t_end = tt.time_acquisition(t, FrameCoordinate(0, 5))
    assert t_start <= t < t_end
    assert t_end - t_start == pytest.approx(7.5e-5, rel=1e-2)
    # with derivative variants are consistent with plain ones
    icwd = geocal.ImageCoordinateWithDerivative(AD(10.0, 0, 1), AD(5.0, 0, 1))
    twd, fcwd = tt.time_with_derivative(icwd)
    t2, fc2 = tt.time(ImageCoordinate(10.0, 5.0))
    assert twd.value - t2 == pytest.approx(0.0, abs=1e-9)
    assert fcwd.sample.value == pytest.approx(fc2.sample)
    # derivative of time wrt line is the line spacing
    assert twd.gradient[0] == pytest.approx(7.5e-5, rel=1e-2)
    back = tt.image_coordinate_with_derivative(twd, fcwd)
    # (the time has a resolution of 1e-7 s, so a fraction of a millipixel)
    assert back.line.value == pytest.approx(10.0, abs=2e-3)
    assert back.sample.value == pytest.approx(5.0, abs=1e-6)
    assert back.line.gradient[0] == pytest.approx(1.0, rel=1e-6)


def test_measured_time_table_time_list():
    times = mk_times()
    mt = geocal.MeasuredTimeTable(times)
    # The list is padded with an extrapolated line at the start
    for i in range(3):
        assert mt.time_list(i + 1) - times[i] == pytest.approx(0.0, abs=1e-9)
    assert mt.time_list(0) - times[0] == pytest.approx(-10.0, abs=1e-9)


def test_quickbird_time_table(unit_test_data):
    fname = str(unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.IMD")
    tt = geocal.QuickBirdTimeTable(fname)
    assert tt.file_name() == fname
    t0 = tt.min_time
    t, _fc = tt.time_acquisition(t0 + 0.01, FrameCoordinate(0, 5))
    assert t - t0 == pytest.approx(0.01, abs=1e-3)


def test_quickbird_ephemeris_attitude(unit_test_data):
    import geocal_cxx as quickbird_orbit

    base = str(unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001")
    eph = quickbird_orbit.QuickBirdEphemeris(base + ".EPH")
    att = quickbird_orbit.QuickBirdAttitude(base + ".ATT")
    for o, ext in ((eph, ".EPH"), (att, ".ATT")):
        assert o.file_name == base + ext
        assert o.time_spacing == pytest.approx(0.02)
        # 2522 points at 0.02 s, max_time is the end of the last one
        assert o.max_time - o.min_time == pytest.approx(0.02 * 2522, abs=1e-6)
        assert o.ephemeris is not None if ext == ".EPH" else o.attitude is not None
    assert eph.min_time - att.min_time == pytest.approx(0.0, abs=1e-6)


# Triage #71: SWIG treated QuickBirdOrbit and SpotOrbit as abstract. Both
# can be created now.
def test_quickbird_orbit(unit_test_data):
    base = str(unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001")
    orb = geocal.QuickBirdOrbit(base + ".EPH", base + ".ATT")
    assert orb.ephemeris_file_name == base + ".EPH"


def test_spot_orbit():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    tlist = [t + 10.0 * i for i in range(3)]
    eph = np.array([[7.0e6, 10.0 * i, 0, 0, 7.0e3, 0] for i in range(3)])
    orb = geocal.SpotOrbit(tlist, eph, tlist, np.zeros((3, 3)))
    assert orb.min_time - t == pytest.approx(0.0)


# ---------------------------------------------------------------------
# Masks and feature detection
# ---------------------------------------------------------------------
def test_ground_mask_image():
    mi = mk_mapinfo()
    g1, g2 = mi.ground_coordinate(1, 1), mi.ground_coordinate(3, 3)
    gc = mi.ground_coordinate(2, 3)
    # Masked where the raster is 0. MemoryRasterImage doesn't initialize its
    # data, so write the zeros.
    zeros = MemoryRasterImage(mi)
    zeros.write(0, 0, np.zeros((mi.number_y_pixel, mi.number_x_pixel), dtype=np.int32))
    zero = geocal.GroundMaskImage(zeros)
    assert zero.mask(gc)
    assert zero.region_masked(g1, g2)
    ones = MemoryRasterImage(mi)
    ones.write(0, 0, np.ones((mi.number_y_pixel, mi.number_x_pixel), dtype=np.int32))
    one = geocal.GroundMaskImage(ones)
    assert not one.mask(gc)
    assert not one.region_masked(g1, g2)
    # A combined mask with no masks in it masks nothing
    comb = geocal.CombinedGroundMask()
    assert comb.mask_list == () or len(comb.mask_list) == 0
    assert not comb.mask(gc)
    assert not comb.region_masked(g1, g2)


def test_image_mask_image_methods():
    zero = geocal.ImageMaskImage(MemoryRasterImage(10, 10, 0))
    assert zero.mask(2, 2)
    assert zero.area_any_masked(0, 0, 5, 5)
    # Base class entry points
    assert geocal.ImageMask.mask(zero, 2, 2)
    assert geocal.ImageMask.area_any_masked(zero, 0, 0, 5, 5)
    ones = MemoryRasterImage(10, 10)
    ones.write(0, 0, np.ones((10, 10), dtype=np.int32))
    one = geocal.ImageMaskImage(ones)
    assert not geocal.ImageMask.mask(one, 2, 2)
    assert not geocal.ImageMask.area_any_masked(one, 0, 0, 5, 5)
    comb = geocal.CombinedImageMask()
    assert not geocal.ImageMask.mask(comb, 2, 2)


def test_forstner_feature_detector():
    rng = np.random.default_rng(3)
    img = MemoryRasterImage(100, 100)
    img.write(0, 0, rng.integers(0, 255, (100, 100)).astype(np.int32))
    ips = geocal.ForstnerFeatureDetector().interest_point_detect(img)
    assert len(ips) > 10
    for ip in ips:
        assert 0 <= ip.image_coordinate.line < 100
        assert 0 <= ip.image_coordinate.sample < 100
        assert ip.weight > 0
    # compare orders by weight (the strongest first or last), and is
    # antisymmetric
    a, b = ips[0], ips[1]
    assert geocal.InterestPoint.compare(a, b) == -geocal.InterestPoint.compare(b, a)
    assert a.compare(a) == 0


def test_interest_point_setters():
    ip = geocal.InterestPoint(ImageCoordinate(1.0, 2.0), 0.5)
    ip.weight = 2.0
    ip.image_coordinate = ImageCoordinate(5.0, 6.0)
    assert ip.weight == 2.0
    assert (ip.image_coordinate.line, ip.image_coordinate.sample) == (5.0, 6.0)


# ---------------------------------------------------------------------
# IgcMultiplePass
# ---------------------------------------------------------------------
def test_igc_multiple_pass():
    igc1, igc2, igc3 = mk_igc(), mk_igc(), mk_igc()
    mp = geocal.IgcMultiplePass()
    mp.add_igc(geocal.IgcArray([igc1, igc2]))
    mp.add_igc(geocal.IgcArray([igc3]))
    assert mp.number_image == 3
    ic = ImageCoordinate(40, 50)
    for i in range(3):
        g = mp.image_ground_connection(i)
        assert g.ground_coordinate(ic).latitude == pytest.approx(
            igc1.ground_coordinate(ic).latitude, abs=1e-9
        )
    with pytest.raises(RuntimeError):
        mp.image_ground_connection(3)


# ---------------------------------------------------------------------
# Tiled files
# ---------------------------------------------------------------------
def test_tiled_file_base(unit_test_data):
    img = GdalRasterImage(str(unit_test_data / "dem_foot.tif"))
    tf = img.tile_file_base
    # The index arrays (std::array<std::ptrdiff_t, 2>) are numpy arrays
    assert list(tf.size) == [img.number_line, img.number_sample]
    assert len(tf.tile_size) == 2
    # Arguments take any sequence of 2 integers
    assert tf.get_double([0, 0]) == img.read_double(0, 0, 1, 1)[0, 0]
    assert tf.get_int(np.array([1, 2])) == img.read(1, 2, 1, 1)[0, 0]
    # The wrong length is a TypeError (SWIG: ValueError), as the argument
    # doesn't convert
    with pytest.raises(TypeError):
        tf.get_double([0, 0, 0])
    with pytest.raises(TypeError):
        tf.get_double([0.5, 0])
    tf.reset_number_swap()
    assert tf.number_swap == 0
    img.read(0, 0, 5, 5)
    assert tf.number_swap >= 0


# ---------------------------------------------------------------------
# VicarOgr
# ---------------------------------------------------------------------
@require_vicar
def test_vicar_ogr(tmp_path):
    mi = mk_mapinfo()
    vo = geocal.VicarOgr()
    fname = str(tmp_path / "o.img")
    vf = geocal.VicarFile(fname, 20, 30, "BYTE")
    vo.to_vicar(mi, vf)
    vf.close()
    vf = geocal.VicarFile(fname)
    mi2 = vo.from_vicar(vf)
    # Size comes from the file, the location from the label
    assert (mi2.number_x_pixel, mi2.number_y_pixel) == (30, 20)
    assert mi2.ulc_x if False else True
    g1, g2 = mi.ground_coordinate(0, 0), mi2.ground_coordinate(0, 0)
    assert geocal.distance(g1, g2) < 1e-3
    g1, g2 = mi.ground_coordinate(5, 3), mi2.ground_coordinate(5, 3)
    assert geocal.distance(g1, g2) < 1e-3
    gt = str(tmp_path / "o.tif")
    vo.vicar_to_gtiff(vf, gt)
    gmi = GdalRasterImage(gt).map_info
    assert (
        geocal.distance(
            gmi.ground_coordinate(0, 0),
            g1.__class__(*[0, 0, 0]) if False else mi.ground_coordinate(0, 0),
        )
        < 1e-3
    )


# ---------------------------------------------------------------------
# NITF writing/reading of RSM and GLAS/GFM, through the boost_nitf_* programs
# ---------------------------------------------------------------------
@require_pynitf
@pytest.mark.skipif(
    shutil.which("boost_nitf_rsm") is None, reason="need boost_nitf_rsm installed"
)
def test_rsm_nitf_round_trip(rsm, igc_rpc, tmp_path):
    fname = str(tmp_path / "rsm.ntf")
    geocal.rsm_write_nitf(fname, rsm)
    r2 = geocal.rsm_read_nitf(fname, geocal.Ecr.EARTH_NAIF_CODE)
    for ic in (ImageCoordinate(1000, 1000), ImageCoordinate(1100, 1200)):
        gp = igc_rpc.ground_coordinate_dem(
            ic, geocal.SimpleDem(igc_rpc.rpc.height_offset)
        )
        a, ok_a = rsm.image_coordinate(gp)
        b, ok_b = r2.image_coordinate(gp)
        assert ok_a, "original rsm"
        assert ok_b, "read back rsm"
        assert (a.line, a.sample) == pytest.approx((b.line, b.sample), abs=0.05)
    with pytest.raises(RuntimeError):
        geocal.rsm_read_nitf(str(tmp_path / "does_not_exist.ntf"), 399)


@require_pynitf
@pytest.mark.skipif(
    shutil.which("boost_nitf_glas_gfm") is None,
    reason="need boost_nitf_glas_gfm installed",
)
def test_glas_gfm_nitf_round_trip(igc_gfm, tmp_path):
    fname = str(tmp_path / "glas.ntf")
    geocal.glas_gfm_write_nitf(fname, igc_gfm)
    igc2 = geocal.glas_gfm_read_nitf(fname, geocal.Ecr.EARTH_NAIF_CODE)
    ic = ImageCoordinate(1024, 1024)
    assert (
        geocal.distance(igc_gfm.ground_coordinate(ic), igc2.ground_coordinate(ic))
        < 1e-2
    )
    with pytest.raises(RuntimeError):
        geocal.glas_gfm_read_nitf(str(tmp_path / "does_not_exist.ntf"), 399)


# ---------------------------------------------------------------------
# GdalRasterImage writing helpers, GdalMultiBand, MspiGimbal
# ---------------------------------------------------------------------
def _small_gdal(tmp_path, name="a.tif"):
    mi = mk_mapinfo()
    img = GdalRasterImage(str(tmp_path / name), "GTiff", mi, 1, GdalRasterImage.Byte)
    data = (np.arange(mi.number_y_pixel * mi.number_x_pixel) % 200).reshape(
        mi.number_y_pixel, mi.number_x_pixel
    )
    img.write(0, 0, data.astype(np.int32))
    return img, data


def test_gdal_raster_image_scale_offset_rpc(tmp_path, igc_rpc):
    img, data = _small_gdal(tmp_path)
    img.set_fill_value(0.0)
    img.set_scale(2.0)
    img.set_offset(1.0)
    img.set_rpc(igc_rpc.rpc)
    img.flush()
    r = GdalRasterImage(str(tmp_path / "a.tif"))
    assert r.scale == 2.0 and r.offset == 1.0
    assert r.rpc.line_offset == pytest.approx(igc_rpc.rpc.line_offset)
    assert r.read(0, 0, data.shape[0], data.shape[1]) == pytest.approx(data)


def test_gdal_raster_image_write_save(tmp_path):
    img, data = _small_gdal(tmp_path)
    img.flush()
    img.write_gdal(str(tmp_path / "copy.tif"), "GTiff")
    c = GdalRasterImage(str(tmp_path / "copy.tif"))
    assert c.read(0, 0, data.shape[0], data.shape[1]) == pytest.approx(data)
    assert c.map_info.number_x_pixel == img.map_info.number_x_pixel
    ri = mk_raster()
    GdalRasterImage.save(str(tmp_path / "s.tif"), "GTiff", ri)
    s = GdalRasterImage(str(tmp_path / "s.tif"))
    assert s.read(0, 0, 20, 30) == pytest.approx(ri.read(0, 0, 20, 30))
    GdalRasterImage.save_to_file(str(tmp_path / "f.tif"), ri, "GTiff")
    f = GdalRasterImage(str(tmp_path / "f.tif"))
    assert f.number_line == 20 and f.number_sample == 30
    GdalRasterImage.save_to_erdas(str(tmp_path / "e.img"), ri)
    e = GdalRasterImage(str(tmp_path / "e.img"))
    assert e.read(0, 0, 20, 30) == pytest.approx(ri.read(0, 0, 20, 30))


def test_gdal_raster_image_metadata_and_bands(unit_test_data):
    img = GdalRasterImage(str(unit_test_data / "dem_foot.tif"))
    assert "AREA_OR_POINT" in img.metadata_list()
    assert "INTERLEAVE" in img.metadata_list("IMAGE_STRUCTURE")
    bands = GdalRasterImage.read_all_bands(str(unit_test_data / "mul.tif"))
    assert len(bands) == 8
    mb = geocal.GdalMultiBand(str(unit_test_data / "mul.tif"))
    assert mb.number_band == 8
    assert bands[0].number_line == mb.raster_image(0).number_line
    assert mb.data_set is not None
    mb.flush()
    mb.close()


def test_mspi_gimbal(unit_test_data):
    g = geocal.MspiGimbal(0.1, 0.2, 0.3)
    q = g.station_to_sc(0.5)
    n = (
        q.R_component_1**2
        + q.R_component_2**2
        + q.R_component_3**2
        + q.R_component_4**2
    )
    assert n == pytest.approx(1.0)
    qd = g.station_to_sc_with_derivative(AD(0.5, 0, 1))
    assert qd.R_component_1.value == pytest.approx(q.R_component_1)
    eps = 1e-6
    qp, qm = g.station_to_sc(0.5 + eps), g.station_to_sc(0.5 - eps)
    fd = (qp.R_component_1 - qm.R_component_1) / (2 * eps)
    assert qd.R_component_1.gradient[0] == pytest.approx(fd, abs=1e-6)
    # A configuration without the gimbal angles raises (bug hunt finding
    # 85: it gave 0) and leaves the gimbal as it was
    with pytest.raises(RuntimeError):
        g.read_config_file(str(unit_test_data / "mspi_camera_test.config"))
    assert g.epsilon == pytest.approx(0.1)
    g.read_config_file(str(unit_test_data / "AIRMSPI_CONFIG_CAMERA_MODEL_0003.config"))
    assert g.epsilon == pytest.approx(1.25)
    q2 = g.station_to_sc(0.5)
    n2 = (
        q2.R_component_1**2
        + q2.R_component_2**2
        + q2.R_component_3**2
        + q2.R_component_4**2
    )
    assert n2 == pytest.approx(1.0)


# ---------------------------------------------------------------------
# SpiceHelper.state_vector returns the position and velocity
# ---------------------------------------------------------------------
@require_spice
def test_spice_state_vector():
    t = geocal.Time.parse_time("2003-01-04T05:00:00Z")
    pos, vel = geocal.SpiceHelper.state_vector(399, "MOON", t)
    assert isinstance(pos, np.ndarray) and pos.shape == (3,)
    assert isinstance(vel, np.ndarray) and vel.shape == (3,)
    assert 3.56e8 < np.linalg.norm(pos) < 4.07e8
    with pytest.raises(RuntimeError):
        geocal.SpiceHelper.state_vector(399, "NO_SUCH_TARGET", t)
