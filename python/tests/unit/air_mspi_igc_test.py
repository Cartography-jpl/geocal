import os
import pickle

import numpy.testing as npt
import pytest
from fixtures.require_check import require_hdf5, require_osgeo

from geocal import AirMspiIgc, ImageCoordinate

# The nadir view of the same Hanford granule that test_hanford_v005 uses (that
# one is the 28.6 degree forward view). HDF 5, like all AirMSPI files now (the
# older HDF 4 files were regenerated). Pickling isn't checked here, see
# test_synthetic_pickle (it fails on the title, bug triage #59).
hanford_nadir_name = (
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_174953Z_CA-Hanford_000N_F01_V005.hdf"
)


@require_hdf5
def test_air_mspi_igc(airmspi_test_data):
    igc = AirMspiIgc(str(airmspi_test_data / hanford_nadir_name))
    assert igc.image.has_map_info
    assert igc.bounding_box == (1089, 790, 1454, 1355)
    npt.assert_almost_equal(
        igc.view_zenith(ImageCoordinate(500, 600)), 3.77543044090271, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 266.25732421875, 4
    )
    for ln, smp in [(500, 600), (300, 300)]:
        ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(ln, smp)))
        npt.assert_almost_equal(ic.line, ln, 1)
        npt.assert_almost_equal(ic.sample, smp, 1)


# Synthetic AirMSPI like HDF 5 file. GDAL doesn't georeference the HDF-EOS 5
# grid we create (real files are read through the HDF 4 driver or have more
# metadata), so the tests replace the image with a georeferenced
# MemoryRasterImage where the ground location matters.
_NL = 40
_NS = 50


@pytest.fixture
def synthetic_hdf(isolated_dir):
    h5py = pytest.importorskip("h5py")
    import numpy as np

    rng = np.random.default_rng(1)
    fname = os.path.abspath("airmspi_synth.h5")
    with h5py.File(fname, "w") as f:
        g = f.create_group("HDFEOS/GRIDS/555nm_band/Data_Fields")
        g.create_dataset("I", data=rng.random((_NL, _NS)).astype("f4"))
        mask = np.ones((_NL, _NS), dtype="u1")
        # Mask the first 5 lines and 3 samples (0 is masked)
        mask[0:5, :] = 0
        mask[:, 0:3] = 0
        g.create_dataset("I.mask", data=mask)
        g.create_dataset("View_zenith", data=np.full((_NL, _NS), 30.0, dtype="f4"))
        az = np.full((_NL, _NS), 326.0, dtype="f4")
        # A ramp across the 0/360 degree boundary in lines 20-23
        az[20:24, :] = np.array([350.0, 355.0, 5.0, 10.0], dtype="f4")[:, None]
        g.create_dataset("View_azimuth", data=az)
    return fname


@require_hdf5
def test_synthetic_basic(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf, title="Test", ellipsoid_height=12.0)
    # Subset to the unmasked region
    assert igc.bounding_box == (5, 3, _NL - 5, _NS - 3)
    assert igc.number_line == _NL - 5
    assert igc.number_sample == _NS - 3
    assert igc.title == "Test"
    assert igc.dem.h == 12.0
    s = str(igc)
    assert "AirMspiIgc" in s
    assert "Group name:       555nm_band" in s
    assert "Ellipsoid Height: 12.000000" in s
    # Data is scaled to 16 bit
    ic = ImageCoordinate(2, 2)
    v = igc.image.interpolate(ic)
    assert 0 <= v <= 32767


@require_hdf5
def test_synthetic_view_angles(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    npt.assert_almost_equal(igc.view_zenith(ImageCoordinate(3, 4)), 30.0, 5)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(3, 4)), 326.0, 4)
    # Subset starts at line 5, so file line 20 is image line 15. The ramp
    # crosses 0/360 (lines 20-23 hold 350, 355, 5, 10 in the file)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15, 4)), 350.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(16, 4)), 355.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(17, 4)), 5.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(18, 4)), 10.0, 3)
    # Masked data (the mask is not inside the subset, but the data outside
    # gets -999 through the image mask)
    assert igc.view_zenith(ImageCoordinate(-2, 4)) == -999
    assert igc.view_azimuth(ImageCoordinate(-2, 4)) == -999


# view_azimuth used to swap the line and sample weights when interpolating
@require_hdf5
def test_synthetic_view_azimuth_interpolation(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    # Halfway between 355 and 5 degrees (across 0/360) in the line direction
    a = igc.view_azimuth(ImageCoordinate(16.5, 4))
    npt.assert_almost_equal((a + 180) % 360 - 180, 0.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15.5, 4)), 352.5, 3)


# Triage #59: under SWIG this failed in __getstate__ (SWIG's _v_title called
# on the Python derived object).
@require_hdf5
def test_synthetic_pickle(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf, title="Pickled", ellipsoid_height=3.0)
    igc2 = pickle.loads(pickle.dumps(igc))
    assert igc2.title == "Pickled"
    assert igc2.dem.h == 3.0
    assert igc2.number_line == igc.number_line
    assert igc2.group_name == igc.group_name
    assert igc2.data_scale == igc.data_scale


@require_hdf5
def test_synthetic_look_vector_and_round_trip(synthetic_hdf):
    """With a georeferenced image, check the look vector direction and
    ground_coordinate/image_coordinate consistency"""
    import math

    import numpy as np

    from geocal import Ecr, Geodetic, GeodeticConverter, MapInfo, MemoryRasterImage

    igc = AirMspiIgc(synthetic_hdf, ellipsoid_height=0.0)
    mi = MapInfo(GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, _NS - 3, _NL - 5)
    igc.image = MemoryRasterImage(mi)
    ic = ImageCoordinate(20, 30)
    gp = igc.ground_coordinate(ic)
    gp2 = igc.image.ground_coordinate(ic)
    assert gp.latitude == pytest.approx(gp2.latitude, abs=1e-8)
    assert gp.longitude == pytest.approx(gp2.longitude, abs=1e-8)
    # Look vector: points from the satellite down. In local north, east, down
    # coordinates it has down component cos(zenith) and horizontal component
    # of sin(zenith), pointing away from the direction of the satellite
    # (azimuth 326 here is where the satellite is, seen from the ground).
    lv = igc.cf_look_vector_lv(ic).look_vector
    lat = math.radians(gp.latitude)
    lon = math.radians(gp.longitude)
    e = np.array([-math.sin(lon), math.cos(lon), 0])
    n = np.array(
        [
            -math.sin(lat) * math.cos(lon),
            -math.sin(lat) * math.sin(lon),
            math.cos(lat),
        ]
    )
    u = np.array(
        [
            math.cos(lat) * math.cos(lon),
            math.cos(lat) * math.sin(lon),
            math.sin(lat),
        ]
    )
    lv = np.array(lv) / np.linalg.norm(lv)
    zen = math.radians(30.0)
    az = math.radians(326.0)
    assert lv.dot(u) == pytest.approx(-math.cos(zen), abs=1e-6)
    assert lv.dot(n) == pytest.approx(-math.sin(zen) * math.cos(az), abs=1e-6)
    assert lv.dot(e) == pytest.approx(-math.sin(zen) * math.sin(az), abs=1e-6)
    # Position is the point on the surface
    assert isinstance(igc.cf_look_vector_pos(ic), Ecr)
    # Round trip
    ic2 = igc.image_coordinate(igc.ground_coordinate(ic))
    assert ic2.line == pytest.approx(20, abs=0.1)
    assert ic2.sample == pytest.approx(30, abs=0.1)
    # Masked pixels have no look vector
    with pytest.raises(RuntimeError, match="Masked data"):
        igc.cf_look_vector_lv(ImageCoordinate(-2, 4))
    # A point we can't find raises
    with pytest.raises(RuntimeError):
        igc.image_coordinate(Geodetic(-30.0, 100.0, 0.0))


@require_hdf5
def test_synthetic_ground_coordinate_dem(synthetic_hdf):
    """Intersecting with a DEM at a different height than the igc surface"""
    from geocal import GeodeticConverter, MapInfo, MemoryRasterImage, SimpleDem

    igc = AirMspiIgc(synthetic_hdf)
    mi = MapInfo(GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, _NS - 3, _NL - 5)
    igc.image = MemoryRasterImage(mi)
    ic = ImageCoordinate(20, 30)
    g0 = igc.ground_coordinate_dem(ic, SimpleDem(0.0))
    assert g0.height_reference_surface == pytest.approx(0.0, abs=1e-3)
    g1 = igc.ground_coordinate_dem(ic, SimpleDem(500.0))
    assert g1.height_reference_surface == pytest.approx(500.0, abs=1e-3)


def _struct_metadata(grid_names, nl, ns):
    """HDF-EOS 5 StructMetadata text for UTM grids, like AirMSPI GRP files"""
    grids = "".join(
        f"""\tGROUP=GRID_{i + 1}
\t\tGridName="{name}"
\t\tXDim={ns}
\t\tYDim={nl}
\t\tUpperLeftPointMtrs=(250740.000000,4036060.000000)
\t\tLowerRightMtrs=({250740 + 10 * ns:f},{4036060 - 10 * nl:f})
\t\tProjection=HE5_GCTP_UTM
\t\tZoneCode=11
\t\tSphereCode=8
\t\tGridOrigin=HE5_HDFE_GD_UL
\t\tPixelRegistration=HE5_HDFE_CENTER
\t\tGROUP=DataField
"""
        + "".join(
            f"""\t\t\tOBJECT=DataField_{j}
\t\t\t\tDataFieldName="Field_{j}_with_a_long_name_to_fill_space"
\t\t\t\tDataType=H5T_NATIVE_FLOAT
\t\t\t\tDimList=("YDim","XDim")
\t\t\tEND_OBJECT=DataField_{j}
"""
            for j in range(40)
        )
        + f"""\t\tEND_GROUP=DataField
\tEND_GROUP=GRID_{i + 1}
"""
        for i, name in enumerate(grid_names)
    )
    return f"""GROUP=SwathStructure
END_GROUP=SwathStructure
GROUP=GridStructure
{grids}END_GROUP=GridStructure
END
"""


@pytest.fixture
def synthetic_split_metadata_hdf(synthetic_hdf):
    """Add HDF-EOS 5 structure metadata longer than 32000 characters, so
    it is split into StructMetadata.0 and StructMetadata.1 the way the
    HDF-EOS library writes it. GDAL only reads StructMetadata.0, so it
    can't georeference this grid itself."""
    h5py = pytest.importorskip("h5py")
    import numpy as np

    # 555nm_band is the last grid, so its entry is in StructMetadata.1
    meta = _struct_metadata(
        ["Ancillary", "355nm_band", "380nm_band", "445nm_band", "555nm_band"],
        _NL,
        _NS,
    ).encode()
    assert len(meta) > 32000
    with h5py.File(synthetic_hdf, "a") as f:
        g = f.create_group("HDFEOS INFORMATION")
        for i in range(0, len(meta), 32000):
            g.create_dataset(
                f"StructMetadata.{i // 32000}",
                data=np.array(meta[i : i + 32000], dtype="S32000"),
            )
    return synthetic_hdf


@require_osgeo
@require_hdf5
def test_hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf):
    from geocal.air_mspi_igc import _hdfeos5_grid_vrt_options

    opt = _hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf, "555nm_band")
    assert "+proj=utm +zone=11" in opt
    assert f"a_ullr=250740.0,4036060.0,{250740.0 + 10 * _NS!r}," in opt
    assert _hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf, "nope") == ""


@require_osgeo
@require_hdf5
def test_split_struct_metadata(synthetic_split_metadata_hdf):
    """GDAL can't parse split StructMetadata, so AirMspiIgc georeferences
    the grid itself"""
    from geocal import GdalRasterImage

    raw = GdalRasterImage(
        f'HDF5:"{synthetic_split_metadata_hdf}"://HDFEOS/GRIDS/555nm_band/Data_Fields/I'
    )
    assert not raw.has_map_info
    igc = AirMspiIgc(synthetic_split_metadata_hdf)
    assert igc.image.has_map_info
    assert igc.number_line == _NL - 5
    assert igc.number_sample == _NS - 3
    # 10 m UTM pixels, and the image is the subset starting at line 5,
    # sample 3. Pixel centers are half a pixel in from the grid corner.
    mi = igc.image.map_info
    assert mi.resolution_meter == pytest.approx(10.0, rel=1e-2)
    gc = mi.coordinate_converter.convert_to_coordinate(
        igc.image.ground_coordinate(ImageCoordinate(0, 0))
    )
    assert gc[0] == pytest.approx(250740 + 10 * 3 + 5, abs=1e-3)
    assert gc[1] == pytest.approx(4036060 - 10 * 5 - 5, abs=1e-3)
    # Round trip at several points across the image, not just one.
    for ln, smp in [(2, 2), (10, 30), (20, 25), (30, 40)]:
        ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(ln, smp)))
        assert ic.line == pytest.approx(ln, abs=0.05)
        assert ic.sample == pytest.approx(smp, abs=0.05)


# Real AirMSPI GRP file. Its 8 grids make the StructMetadata longer than
# 32000 characters, which GDAL can't parse. Only on rifle (the airmspi_test_data
# fixture skips the test if the afids data isn't there).
hanford_v005_name = (
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_174900Z_CA-Hanford_286F_F01_V005.hdf"
)


@require_hdf5
def test_hanford_v005(airmspi_test_data):
    from geocal import GdalRasterImage, Geodetic, distance

    hanford_v005 = str(airmspi_test_data / hanford_v005_name)
    igc = AirMspiIgc(hanford_v005)
    assert igc.image.has_map_info
    assert igc.bounding_box == (1050, 745, 1569, 1510)
    npt.assert_almost_equal(
        igc.view_zenith(ImageCoordinate(500, 600)), 30.008272171020508, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 326.755615234375, 4
    )
    # Compare with the latitude/longitude GDAL gives as GCPs (pixel
    # centers at x.5), over the whole image. This checks the grid corners
    # and the projection, not just one point.
    raw = GdalRasterImage(
        f'HDF5:"{hanford_v005}"://HDFEOS/GRIDS/555nm_band/Data_Fields/I'
    )
    full = AirMspiIgc(hanford_v005)
    ln0, smp0 = igc.bounding_box[0], igc.bounding_box[1]
    gcps = raw.gcps
    dmax = 0.0
    for r in gcps[:: max(1, len(gcps) // 200)]:
        ln, smp = r[0] - 0.5 - ln0, r[1] - 0.5 - smp0
        if not (0 <= ln < full.number_line and 0 <= smp < full.number_sample):
            continue
        gc = full.image.ground_coordinate(ImageCoordinate(ln, smp))
        dmax = max(dmax, distance(gc, Geodetic(r[3], r[2])))
    assert dmax < 1.0
    # The swath is rotated in the grid, so these are points inside it.
    for ln, smp in [(300, 500), (500, 600), (800, 1300), (1300, 600)]:
        ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(ln, smp)))
        assert ic.line == pytest.approx(ln, abs=0.1)
        assert ic.sample == pytest.approx(smp, abs=0.1)


def test_requires_hdf(monkeypatch):
    import sys

    mod = sys.modules["geocal.air_mspi_igc"]
    monkeypatch.setattr(mod, "have_hdf", False)
    with pytest.raises(RuntimeError, match="HDF"):
        AirMspiIgc("nothing.h5")


# The HDF 4 (HDF-EOS 2) path of AirMspiIgc. Real AirMSPI files are all HDF 5
# now, but the HDF 4 reader stays. unit_test_data/airmspi_synth_hdf4.hdf is a
# small synthetic file with the same layout as the HDF 5 one in synthetic_hdf
# (script/make_airmspi_synth_hdf4.c makes it), georeferenced (-120, 37) to
# (-119, 36).
@require_osgeo
@require_hdf5
def test_synthetic_hdf4(unit_test_data):
    from osgeo import gdal

    if gdal.GetDriverByName("HDF4") is None:
        pytest.skip("this GDAL has no HDF4 driver")
    fname = str(unit_test_data / "airmspi_synth_hdf4.hdf")
    igc = AirMspiIgc(fname, title="HDF4", ellipsoid_height=0.0)
    assert igc.gdal_base.startswith("HDF4_EOS:EOS_GRID:")
    assert igc.image.has_map_info
    # First 5 lines and 3 samples are masked
    assert igc.bounding_box == (5, 3, 35, 47)
    npt.assert_almost_equal(igc.view_zenith(ImageCoordinate(3, 4)), 30.0, 5)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(3, 4)), 326.0, 4)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15, 4)), 350.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(17, 4)), 5.0, 3)
    ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(10, 20)))
    npt.assert_almost_equal(ic.line, 10, 1)
    npt.assert_almost_equal(ic.sample, 20, 1)
