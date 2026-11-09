# Calls of wrapped methods in assorted classes (DEM slope, GDAL base, Geotiff,
# IBIS columns, SPICE helper, masks, quickbird files, ...) that the table
# driven smoke test doesn't reach.
import math

import pytest
from fixtures.require_check import require_spice
from swig_smoke_table import mk_mapinfo, mk_time

import geocal
from geocal import (
    GdalRasterImage,
    ImageCoordinate,
    MemoryRasterImage,
    SimpleDem,
)


# ---------------------------------------------------------------------
# DEM
# ---------------------------------------------------------------------
@pytest.fixture
def hilly_dem(unit_test_data):
    return geocal.VicarLiteDem(str(unit_test_data / "Stereo/nevada_elv_aoi.img"))


def test_dem_map_info_slope(hilly_dem):
    d = hilly_dem
    y, x = 20, 30
    grad = d.gradient(y, x)
    rr = d.slope_riserun(y, x)
    # rise over run is the magnitude of the gradient
    assert rr == pytest.approx(math.hypot(*grad), rel=1e-9)
    assert d.slope_percentage(y, x) == pytest.approx(100.0 * rr)
    assert d.slope_radian(y, x) == pytest.approx(math.atan(rr))
    assert d.slope_degree(y, x) == pytest.approx(math.degrees(math.atan(rr)))
    asp = d.aspect(y, x)
    assert 0 <= asp < 360
    # Aspect is the direction of steepest descent, north is 0
    assert rr > 0
    gc = d.map_info.ground_coordinate(x, y)
    slope, aspect = d.slope_and_aspect(gc)
    assert slope == pytest.approx(d.slope_degree(y, x), rel=0.2, abs=0.5)
    assert 0 <= aspect < 360
    slope2, aspect2 = d.slope_and_aspect_nearest_neighbor(gc)
    assert slope2 == pytest.approx(d.slope_degree(y, x), abs=0.1)
    assert aspect2 == pytest.approx(asp, abs=0.1)
    # Height relative to the datum
    assert d.height_datum(gc) == pytest.approx(d.height_reference_surface(gc), abs=200)


def test_dem_map_info_change_to_geodetic_fails_for_projected(unit_test_data):
    dem = geocal.GdalDem(str(unit_test_data / "dem_foot.tif"))
    # The coordinate system is already something else than geodetic
    with pytest.raises(RuntimeError, match="GeodeticConverter"):
        dem.change_to_geodetic()
    with pytest.raises(RuntimeError, match="Geodetic360Converter"):
        dem.change_to_geodetic360()
    assert dem.slope_riserun(10, 10) == 0.0  # the test DEM is flat there


def test_memory_dem_elevation():
    mi = mk_mapinfo()
    dem = geocal.MemoryDem(geocal.SimpleDatum(), mi, False)
    # All zero to start with. Index order is (y, x), that is (line, sample)
    assert dem.elevation(2, 3) == 0.0
    gc = mi.ground_coordinate(3, 2)
    assert dem.height_reference_surface(gc) == pytest.approx(dem.elevation(2, 3))


def test_map_info_igc_look_vector():
    mi = mk_mapinfo()
    igc = geocal.MapInfoImageGroundConnection(MemoryRasterImage(mi), SimpleDem())
    with pytest.raises(RuntimeError, match="Look vector isn't defined"):
        igc.cf_look_vector(ImageCoordinate(3, 4))


# ---------------------------------------------------------------------
# GDAL
# ---------------------------------------------------------------------
def test_gdal_drivers():
    n = geocal.GdalBase.driver_count()
    assert n > 10
    names = [geocal.GdalBase.driver_short_name(i) for i in range(n)]
    assert "GTiff" in names
    i = names.index("GTiff")
    assert "GeoTIFF" in geocal.GdalBase.driver_long_name(i)
    assert geocal.GdalBase.driver_help_url(i).endswith(".html")
    assert "CreationOptionList" in geocal.GdalBase.driver_option_list(i)


def test_gdal_driver_name(unit_test_data):
    assert geocal.gdal_driver_name(str(unit_test_data / "dem_foot.tif")) == "GTiff"
    with pytest.raises(RuntimeError, match="failed"):
        geocal.gdal_driver_name("/no/such/file.tif")


def test_gdal_base_properties(unit_test_data):
    # These are inherited, so call the GdalBase versions on a derived object
    f = GdalRasterImage(str(unit_test_data / "dem_foot.tif"))
    assert not geocal.GdalBase.is_closed.fget(f)
    mi = geocal.GdalBase.map_info.fget(f)
    assert mi.number_x_pixel == f.map_info.number_x_pixel
    with pytest.raises(RuntimeError, match="Does not appear"):
        geocal.GdalBase.rpc.fget(f)
    geocal.GdalBase.flush(f)
    geocal.GdalBase.close(f)
    assert geocal.GdalBase.is_closed.fget(f)


# Bug: the linear_unit_name and linear_unit_scale properties call methods that
# don't exist in the wrapper (for example _v_linear_unit_name, _v_raster_band), like number_file_read
@pytest.mark.xfail(strict=True, reason="GdalBase.linear_unit_scale etc. are broken")
@pytest.mark.parametrize(
    "prop", ["linear_unit_scale", "linear_unit_name", "raster_band"]
)
def test_gdal_linear_unit(unit_test_data, prop):
    f = GdalRasterImage(str(unit_test_data / "dem_foot.tif"))
    assert getattr(f, prop) is not None


def test_image_point_display(tmp_path):
    fname = str(tmp_path / "ipd.tif")
    ipd = geocal.ImagePointDisplay(fname, "GTiff", 10, 10, GdalRasterImage.Byte)
    ipd.image_point(ImageCoordinate(3, 4), 1)
    ipd.image_point(ImageCoordinate(6, 7), 2)
    del ipd
    img = GdalRasterImage(fname)
    d = img.read_all()
    assert d[3, 4] != 0 and d[6, 7] != 0
    assert d[3, 4] != d[6, 7]
    assert (d != 0).sum() >= 2


def test_geotiff_file(unit_test_data):
    g = geocal.GeotiffFile(str(unit_test_data / "dem_foot.tif"), "r")
    k = geocal.GeotiffFile.ProjectedCSTypeGeoKey
    assert g.has_key(k) or g.has_key(geocal.GeotiffFile.GTModelTypeGeoKey)
    assert g.key_name(geocal.GeotiffFile.GTRasterTypeGeoKey) == "GTRasterTypeGeoKey"
    assert (
        g.key_name_uppercase(geocal.GeotiffFile.GTRasterTypeGeoKey)
        == "GTRASTERTYPEGEOKEY"
    )
    assert g.has_tiftag(geocal.GeotiffFile.TIFFTAG_IMAGEWIDTH)
    assert (
        g.key_type(geocal.GeotiffFile.GTRasterTypeGeoKey)
        == geocal.GeotiffFile.TYPE_SHORT
    )
    assert g.geotiff_tag_double() is not None
    assert g.geotiff_tag_ascii() is not None
    assert g.geotiff_tag_short() is not None
    assert isinstance(g.value_name(geocal.GeotiffFile.GTRasterTypeGeoKey, 1), str)


def test_geotiff_write(tmp_path):
    fname = str(tmp_path / "g.tif")
    g = geocal.GeotiffFile(fname, "w")
    g.set_tiftag(geocal.GeotiffFile.TIFFTAG_IMAGEWIDTH, 1)
    g.set_tiftag(geocal.GeotiffFile.TIFFTAG_IMAGELENGTH, 1)
    g.set_key(geocal.GeotiffFile.GTCitationGeoKey, "a citation")
    g.set_key(geocal.GeotiffFile.GTRasterTypeGeoKey, 1)
    g.write_key()
    g.write_1x1_file()
    del g
    r = geocal.GeotiffFile(fname, "r")
    assert r.has_key(geocal.GeotiffFile.GTCitationGeoKey)


# ---------------------------------------------------------------------
# IBIS columns
# ---------------------------------------------------------------------
def test_ibis_columns(tmp_path):
    fmt = ["FULL", "HALF", "BYTE", "REAL", "DOUB", "A10"]
    f = geocal.IbisFile(str(tmp_path / "t.ibis"), 4, fmt)
    getters = [
        f.column_full,
        f.column_half,
        f.column_byte,
        f.column_float,
        f.column_double,
        f.column_string,
    ]
    sizes = [4, 2, 1, 4, 8, 11]
    for i, (g, sz) in enumerate(zip(getters, sizes, strict=True)):
        c = g(i)
        assert c.column_index == i
        assert c.size_byte == sz
        assert c.ibis_file is not None
        assert c.update is True
        assert c.data_size >= 0 if hasattr(c, "data_size") else True
    f.flush()
    f.mark_updated()
    f.mark_updated(1)
    # Format is already fixed, so this doesn't change anything
    f.set_column_type(0, geocal.IbisFile.VICAR_HALF)
    assert f.column_data_type(0) == geocal.IbisFile.VICAR_FULL


# ---------------------------------------------------------------------
# SPICE
# ---------------------------------------------------------------------
@require_spice
def test_spice_helper():
    sh = geocal.SpiceHelper
    assert sh.spice_available()
    sh.spice_setup()
    assert sh.name_to_body("EARTH") == 399
    assert sh.body_name(399) == "EARTH"
    assert sh.name_to_body(sh.body_name(301)) == 301
    assert isinstance(sh.fixed_frame_name(399), str)
    assert not sh.kernel_loaded("/no/such/kernel.ker")
    # The earth radii in the kernel pool, km, and the matching WGS84 values
    radii = sh.kernel_data_array_double("BODY399_RADII")
    assert radii[0] == pytest.approx(geocal.Ecr(0, 0, 0).position[0] + 6378.1366)
    assert sh.kernel_data_double("BODY399_RADII") == pytest.approx(radii[0])
    # Rotation from J2000 to earth fixed is a unit quaternion
    q = sh.conversion_quaternion("J2000", sh.fixed_frame_name(399), mk_time())
    n = sum(
        c * c
        for c in (q.R_component_1, q.R_component_2, q.R_component_3, q.R_component_4)
    )
    assert n == pytest.approx(1.0)
    # Agrees with the Eci/Ecr conversion within the precession/nutation and polar
    # motion model differences
    e = geocal.Eci(geocal.Ecr(1e6, 2e6, 3e6), mk_time())
    assert e.position[2] == pytest.approx(3e6, rel=0.05)
