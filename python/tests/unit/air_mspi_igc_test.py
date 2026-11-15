from geocal import AirMspiIgc, ImageCoordinate
from fixtures.require_check import require_raid, require_hdf5
import pickle
import numpy.testing as npt
import pytest
import os

test_data = "/raid3/test_data/AirMSPI_ER2_Hanford_GRP_ELLIPSOID_20130118_174900Z_286F_F01_V001.hdf"


@require_raid
@require_hdf5
def test_air_mspi_igc():
    # We can  only do this if data is available. If it isn't, just skip
    # the test.
    if not os.path.exists(test_data):
        pytest.skip("Don't have test data for air_mspi_igc")
    igc = AirMspiIgc(test_data)
    t = pickle.dumps(igc)
    igc2 = pickle.loads(t)
    npt.assert_almost_equal(
        igc.view_zenith(ImageCoordinate(500, 600)), 30.021980285644531, 5
    )
    npt.assert_almost_equal(
        igc2.view_zenith(ImageCoordinate(500, 600)), 30.021980285644531, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 326.30319213867188, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 326.30319213867188, 5
    )
    ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(500, 600)))
    npt.assert_almost_equal(ic.line, 500, 1)
    npt.assert_almost_equal(ic.sample, 600, 1)


# Synthetic AirMSPI like HDF 5 file.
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


# view_azimuth used to swap the line and sample weights when interpolating
@require_hdf5
def test_synthetic_view_azimuth_interpolation(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    # Halfway between 355 and 5 degrees (across 0/360) in the line direction
    a = igc.view_azimuth(ImageCoordinate(16.5, 4))
    npt.assert_almost_equal((a + 180) % 360 - 180, 0.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15.5, 4)), 352.5, 3)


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


@require_hdf5
def test_hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf):
    from geocal.air_mspi_igc import _hdfeos5_grid_vrt_options

    opt = _hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf, "555nm_band")
    assert "+proj=utm +zone=11" in opt
    assert f"a_ullr=250740.0,4036060.0,{250740.0 + 10 * _NS!r}," in opt
    assert _hdfeos5_grid_vrt_options(synthetic_split_metadata_hdf, "nope") == ""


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
# 32000 characters, which GDAL can't parse. Only on rifle.
hanford_v005 = (
    "/home/smyth/Local/afids-test-data/"
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_174900Z_CA-Hanford_286F_F01_V005.hdf"
)


@require_hdf5
@pytest.mark.skipif(
    not os.path.exists(hanford_v005), reason="need the AirMSPI Hanford V005 file"
)
def test_hanford_v005():
    from geocal import GdalRasterImage, Geodetic, distance

    igc = AirMspiIgc(hanford_v005)
    assert igc.image.has_map_info
    assert igc.bounding_box == [1050, 745, 1569, 1510]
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
