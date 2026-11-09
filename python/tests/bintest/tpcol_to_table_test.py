import pickle

import numpy as np
import pandas as pd
import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import make_stereo_shelf, make_stereo_tpcol, run_bin

import geocal


@pytest.fixture
def stereo_tpcol(isolated_dir, stereo_unit_test_data):
    make_stereo_shelf(stereo_unit_test_data)
    dem = geocal.read_shelve("sqlite_shelf.db:dem_initial")
    igccol = geocal.read_shelve("sqlite_shelf.db:igc")
    tpcol = make_stereo_tpcol(igccol, dem, gcp=(1, 3))
    geocal.write_shelve("sqlite_shelf.db:tpcol", tpcol)
    return tpcol


@require_serialize
def test_tpcol_to_table(stereo_tpcol):
    run_bin("tpcol_to_table", "sqlite_shelf.db:tpcol", "table.csv")
    df = pd.read_csv("table.csv")
    assert len(df) == len(stereo_tpcol)
    assert "Reference Line" not in df.columns
    assert list(df["ID"]) == [tp.id for tp in stereo_tpcol]
    assert list(df["Is_GCP"]) == [0, 1, 0, 1]
    for k, tp in enumerate(stereo_tpcol):
        gp = tp.ground_location
        assert df["Longitude (deg)"][k] == pytest.approx(gp.longitude, abs=1e-8)
        assert df["Latitude (deg)"][k] == pytest.approx(gp.latitude, abs=1e-8)
        assert df["Height (m)"][k] == pytest.approx(gp.height_reference_surface)
        for i in range(tp.number_image):
            ic = tp.image_coordinate(i)
            assert df[f"Line Image {i + 1}"][k] == pytest.approx(ic.line)
            assert df[f"Sample Image {i + 1}"][k] == pytest.approx(ic.sample)
            assert df[f"Line Sigma Image {i + 1}"][k] == pytest.approx(0.1)
            assert df[f"Sample Sigma Image {i + 1}"][k] == pytest.approx(0.2)


@require_serialize
def test_tpcol_to_table_ref_image(stereo_tpcol, stereo_unit_test_data):
    ref_fname = stereo_unit_test_data / "nevada_doq_aoi.img"
    run_bin("tpcol_to_table", "sqlite_shelf.db:tpcol", ref_fname, "table.csv")
    df = pd.read_csv("table.csv")
    ref = geocal.VicarLiteRasterImage(str(ref_fname))
    for k, tp in enumerate(stereo_tpcol):
        ic = ref.coordinate(tp.ground_location)
        assert df["Reference Line"][k] == pytest.approx(ic.line, abs=1e-4)
        assert df["Reference Sample"][k] == pytest.approx(ic.sample, abs=1e-4)


@require_serialize
@pytest.mark.parametrize("ext", ["gz", "bz2", "xz", "zip"])
def test_tpcol_to_table_compressed(stereo_tpcol, ext):
    """Compression is picked from the file extension"""
    run_bin("tpcol_to_table", "sqlite_shelf.db:tpcol", f"table.csv.{ext}")
    df = pd.read_csv(f"table.csv.{ext}")
    assert len(df) == len(stereo_tpcol)
    assert list(df["ID"]) == [tp.id for tp in stereo_tpcol]


@require_serialize
def test_tpcol_to_table_use_original_image(stereo_tpcol, stereo_unit_test_data):
    """The tie points are relative to the matched (reprojected) image
    img_res2, but we want them relative to the original image img_fixed. Make
    the original a subset of the matched image, so we know the line and
    sample shift."""
    res2 = stereo_unit_test_data / "nevada_doq_aoi.img"
    img_res2 = geocal.VicarLiteRasterImage(str(res2))
    nline, nsamp = 50, 60
    line0, samp0 = 3, 7
    mi = img_res2.map_info.subset(samp0, line0, nsamp, nline)
    orig = geocal.GdalRasterImage(
        "orig.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Byte
    )
    orig.write(0, 0, np.zeros((nline, nsamp), dtype=np.int32))
    orig.flush()
    orig = None
    with open("sqlite_shelf.db:tpcol.aux", "wb") as fh:
        pickle.dump({"img_res2": str(res2), "img_fixed": "orig.tif"}, fh)
    # The program reads the pickle from args.tpcol + ".aux", i.e., a file
    # literally named "sqlite_shelf.db:tpcol.aux".
    run_bin(
        "tpcol_to_table",
        "--use-original-image",
        "sqlite_shelf.db:tpcol",
        "table.csv",
    )
    df = pd.read_csv("table.csv")
    df0 = stereo_tpcol.data_frame2()
    # The image 1 line and sample are moved by the offset of the subset. All
    # other columns are unchanged.
    assert np.allclose(df["Line Image 1"], df0["Line Image 1"] - line0, atol=1e-3)
    assert np.allclose(df["Sample Image 1"], df0["Sample Image 1"] - samp0, atol=1e-3)
    assert np.allclose(df["Line Image 2"], df0["Line Image 2"])
