import shutil
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pytest
from conftest import manual
from fixtures.require_check import require_serialize

from geocal import (
    Ecr,
    ForstnerFeatureDetector,
    Geodetic,
    IgcArray,
    IgcMapProjected,
    IgcMultiplePass,
    ImageCoordinate,
    LnLookVector,
    RayIntersect2,
    TiePoint,
    TiePointCollection,
    VicarImageGroundConnection,
    VicarLiteDem,
    VicarLiteRasterImage,
    distance,
    read_shelve,
    write_shelve,
)


def test_basic():
    """Basic test of tiepoint"""
    t = TiePoint(5)
    assert t.number_image == 5


def test_old_mspi_format(isolated_dir, mspi_unit_test_data):
    """Test for reading the old MSPI format."""
    fname = mspi_unit_test_data / "old_tie_point/tie_point_211051000.dat"
    tp = TiePoint.read_old_mspi_format(fname)
    assert tp.id == 211051000
    assert not tp.is_gcp
    assert (
        distance(
            tp.ground_location,
            Ecr(
                -2.47279636204959126e06, -4.61999558631069399e06, 3.62513840793766454e06
            ),
        )
        < 1
    )
    assert tp.number_image_location == 3
    tpcol = TiePointCollection.read_old_mspi_format(
        mspi_unit_test_data / "old_tie_point"
    )
    assert len(tpcol) == 165
    assert tpcol.number_gcp == 18
    try:
        shutil.rmtree("old_mpsi_tp")
    except OSError:
        pass
    tpcol.write_old_mspi_format("old_mspi_tp")


@require_serialize
def test_create_multiple_pass(geocal_test_tpcol, geocal_test_igc):
    """Test create_multiple_pass"""
    tpcol1 = read_shelve(geocal_test_tpcol)
    igccol1 = read_shelve(geocal_test_igc)
    tpcol2 = read_shelve(geocal_test_tpcol)
    igccol2 = read_shelve(geocal_test_igc)
    igccol = IgcMultiplePass()
    igccol.add_igc(igccol1)
    igccol.add_igc(igccol2)
    tpcol = TiePointCollection.create_multiple_pass(tpcol1, tpcol2)
    assert igccol.number_image == tpcol[0].number_image


@require_serialize
def test_tie_point(geocal_test_igc, geocal_test_tpcol):
    """Further testing of tiepoint, requires access to the geocal_test_data"""
    igccol = read_shelve(geocal_test_igc)
    tpcol = read_shelve(geocal_test_tpcol)
    tp = tpcol[0]
    print(tp.ic)
    tp.image_coordinate(5, None)
    print(tp.ic)
    print(tp.ic_sigma)
    print(tp.ic_pred(igccol))
    print(tp.ic_diff(igccol))
    print(tpcol.data_frame(igccol, 0))
    print(tpcol.data_frame2())


# Only run by hand, this regenerates the simulated test data in geocal_test_data
@manual
def test_generate_tie_point_collection(
    geocal_test_igc, geocal_test_tpcol, geocal_test_igc_sim_error
):
    """This creates a "simulated" version of the igccol_rolling_shutter.xml.
    We generate tiepoints based on the "truth".
    """
    igccol = read_shelve(geocal_test_igc)
    igccol_original = read_shelve(geocal_test_igc)
    igccol.orbit.fit_yaw = False
    igccol.parameter_subset = [
        1.0,
        0.5,
        1,
        0.5,
        1,
        -0.5,
        -1,
        -0.5,
        1.2,
        -0.4,
        -0.9,
        0.3,
        0.8,
        0.4,
        0.7,
        0.3,
        0.8,
        1.4,
        1.0,
        0.2,
    ]
    # We pretend that igccol_original is the "truth", and igccol has
    # uncorrected errors
    write_shelve(geocal_test_igc_sim_error, igccol)
    # Collect tiepoints. We don't actually bother with doing image matching
    # here, we have other tests for that. But go ahead and locate interest
    # points, so when we test visualizing the data we have something to clearly
    # see.

    nimg = np.array(
        [
            igccol_original.image_ground_connection(i).view_angle()[0]
            for i in range(igccol.number_image)
        ]
    ).argmin()
    nimg = int(nimg)
    fd = ForstnerFeatureDetector()
    iplist = fd.interest_point_grid(igccol_original.image(nimg), 20, 20)
    tpcol = TiePointCollection()
    ri = RayIntersect2(igccol, max_ground_covariance=200 * 200)
    for i, ip in enumerate(iplist):
        tp = TiePoint(igccol_original.number_image)
        tp.id = i
        gc = igccol_original.ground_coordinate(nimg, ip)
        for i in range(igccol_original.number_image):
            tp.image_coordinate(i, igccol_original.image_coordinate(i, gc))
        tp = ri.ray_intersect(tp)
        if tp:
            tpcol.append(tp)
    write_shelve(geocal_test_tpcol, tpcol)


# Synthetic tie points on the Stereo test data. The image coordinates come
# from projecting a known ground point into each igc, so the residuals
# against the igcs are zero by construction.
_dr = (
    Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data" / "Stereo"
)
_dem = VicarLiteDem(str(_dr / "nevada_elv_aoi.img"), True)
_igccol = IgcArray(
    [VicarImageGroundConnection(str(_dr / f"10MAY21-{i}.img"), _dem) for i in (1, 2, 3)]
)
_aoi = VicarLiteRasterImage(str(_dr / "aoi.img")).map_info
_ref_image = VicarLiteRasterImage(str(_dr / "nevada_doq_aoi.img"))


def _tpcol(n=6, missing_in_image=None):
    """Make n tiepoints on a diagonal, optionally missing in an image."""
    tpcol = TiePointCollection()
    for k in range(n):
        gp = _dem.surface_point(_aoi.ground_coordinate(300 + 100 * k, 300 + 80 * k))
        tp = TiePoint(3)
        tp.id = 10 + k
        tp.ground_location = gp.convert_to_cf()
        # Make the last point a GCP
        tp.is_gcp = k == n - 1
        for i in range(3):
            if missing_in_image == (k, i):
                continue
            tp.image_coordinate(i, _igccol.image_coordinate(i, gp), 0.1 + i, 0.2 + i)
        tpcol.append(tp)
    return tpcol


def test_extend():
    tpcol = TiePointCollection()
    tps = [TiePoint(3) for _ in range(4)]
    tpcol.extend(tps)
    assert len(tpcol) == 4


def test_tp_info():
    tpcol = _tpcol(missing_in_image=(2, 1))
    df, cols = tpcol.tp_info()
    assert len(df) == 6
    assert list(df.index) == [10, 11, 12, 13, 14, 15]
    assert list(df["Is GCP"]) == [False] * 5 + [True]
    assert list(df["Number Image Location"]) == [3, 3, 2, 3, 3, 3]
    assert "Line View 3" in cols
    assert len(cols) == 2 + 3 * 2
    for k, tp in enumerate(tpcol):
        assert df["Line View 1"].iloc[k] == tp.image_coordinate(0).line
        assert df["Sample View 3"].iloc[k] == tp.image_coordinate(2).sample
    assert np.isnan(df["Line View 2"].iloc[2])


def test_tp_res():
    tpcol = _tpcol(missing_in_image=(2, 1))
    df, cols = tpcol.tp_res(_igccol)
    assert "Max Residual" in cols
    assert np.all(df["Max Residual"] < 1e-3)
    assert np.isnan(df["Line Res 2"].iloc[2])
    assert not np.isnan(df["Line Res 2"].iloc[3])
    # Move one tiepoint location by a known amount
    tp = tpcol[3]
    ic = tp.image_coordinate(0)
    tp.image_coordinate(0, ImageCoordinate(ic.line + 2.0, ic.sample - 3.0), 1, 1)
    df, _ = tpcol.tp_res(_igccol)
    assert df["Line Res 1"].iloc[3] == pytest.approx(2.0, abs=1e-3)
    assert df["Samp Res 1"].iloc[3] == pytest.approx(-3.0, abs=1e-3)
    assert df["Max Residual"].iloc[3] == pytest.approx(3.0, abs=1e-3)


def test_data_frame():
    tpcol = _tpcol(missing_in_image=(2, 1))
    tp = tpcol[3]
    ic = tp.image_coordinate(1)
    tp.image_coordinate(1, ImageCoordinate(ic.line + 1.5, ic.sample + 0.5), 0.3, 0.4)
    df = tpcol.data_frame(_igccol, 1)
    assert len(df) == 6
    assert np.isnan(df["line"].iloc[2])
    assert df["line"].iloc[3] == pytest.approx(ic.line + 1.5)
    assert df["line_sigma"].iloc[3] == pytest.approx(0.3)
    assert df["samp_sigma"].iloc[3] == pytest.approx(0.4)
    assert df["line_residual"].iloc[3] == pytest.approx(1.5, abs=1e-3)
    assert df["samp_residual"].iloc[3] == pytest.approx(0.5, abs=1e-3)
    assert df["line_residual"].iloc[0] == pytest.approx(0.0, abs=1e-3)
    assert list(df["number_image_location"]) == [3, 3, 2, 3, 3, 3]
    assert bool(df["is_gcp"].iloc[5])
    # Ground distance for unmoved points should be small, for the moved
    # point it's roughly a few pixels of ground resolution.
    assert df["ground_2d_distance"].iloc[0] < 1.0
    assert df["ground_2d_distance"].iloc[3] > df["ground_2d_distance"].iloc[0]


def test_data_frame2():
    tpcol = _tpcol(missing_in_image=(2, 1))
    df = tpcol.data_frame2()
    assert len(df) == 6
    assert df.columns[0] == "ID"
    assert "Sample Sigma Image 3" in df.columns
    assert list(df["ID"]) == [10, 11, 12, 13, 14, 15]
    assert list(df["Is_GCP"]) == [0] * 5 + [1]
    assert df["Line Image 1"].iloc[1] == pytest.approx(
        tpcol[1].image_coordinate(0).line
    )
    assert df["Line Sigma Image 3"].iloc[1] == pytest.approx(2.1)
    assert np.isnan(df["Line Image 2"].iloc[2])
    g = Geodetic(tpcol[0].ground_location)
    assert df["Longitude (deg)"].iloc[0] == pytest.approx(g.longitude, abs=1e-8)
    assert df["Latitude (deg)"].iloc[0] == pytest.approx(g.latitude, abs=1e-8)
    # With a reference image we get the line and sample in the reference
    df = tpcol.data_frame2(_ref_image)
    assert "Reference Line" in df.columns
    ic = _ref_image.coordinate(tpcol[0].ground_location)
    assert df["Reference Line"].iloc[0] == pytest.approx(ic.line, abs=1e-6)
    assert df["Reference Sample"].iloc[0] == pytest.approx(ic.sample, abs=1e-6)


def test_gcp_diff():
    tp1 = _tpcol()
    tp2 = _tpcol()
    # Move the GCP 3 m east, 4 m north, 12 m up
    gp = tp1[5].ground_location
    lv = LnLookVector(3.0, 4.0, 12.0)
    tp2[5].ground_location = _move(gp, lv)
    df = tp1.gcp_diff(tp2)
    assert len(df) == 1
    assert list(df.index) == [15]
    assert df["e_diff"].iloc[0] == pytest.approx(3.0, abs=1e-3)
    assert df["n_diff"].iloc[0] == pytest.approx(4.0, abs=1e-3)
    assert df["u_diff"].iloc[0] == pytest.approx(12.0, abs=1e-3)
    assert df["move_distance"].iloc[0] == pytest.approx(13.0, abs=1e-3)
    assert df["latitude"].iloc[0] == pytest.approx(Geodetic(gp).latitude)


def _move(gp, lv):
    """Move a ground point by a local north look vector"""
    clv = lv.to_cf(gp)
    p = np.array(gp.convert_to_cf().position) + np.array(clv.look_vector)
    return Ecr(*p)


def test_create_multiple_pass_synthetic():
    tp1 = _tpcol(4)
    tp2 = _tpcol(3, missing_in_image=(1, 2))
    tpcol = TiePointCollection.create_multiple_pass(tp1, tp2)
    assert len(tpcol) == 7
    assert tpcol[0].number_image == 6
    assert [tp.id for tp in tpcol] == list(range(1, 8))
    # First set keeps its image numbers, second is shifted by 3
    for k in range(4):
        for i in range(3):
            assert tpcol[k].image_coordinate(i).line == tp1[k].image_coordinate(i).line
            assert tpcol[k].image_coordinate(i + 3) is None
    for k in range(3):
        for i in range(3):
            a = tpcol[4 + k].image_coordinate(i + 3)
            b = tp2[k].image_coordinate(i)
            if b is None:
                assert a is None
            else:
                assert a.line == b.line
                assert a.sample == b.sample
                assert tpcol[4 + k].line_sigma(i + 3) == tp2[k].line_sigma(i)
            assert tpcol[4 + k].image_coordinate(i) is None
    assert tpcol[3].is_gcp
    assert tpcol[3].ground_location is not None


def test_old_mspi_format_round_trip(isolated_dir):
    tpcol = _tpcol(missing_in_image=(2, 1))
    tpcol.write_old_mspi_format("old_rt", gcp_sigma=7)
    tpcol2 = TiePointCollection.read_old_mspi_format("old_rt")
    assert len(tpcol2) == len(tpcol)
    assert tpcol2.number_gcp == 1
    d1 = {tp.id: tp for tp in tpcol}
    for tp2 in tpcol2:
        tp1 = d1[tp2.id]
        assert tp2.is_gcp == tp1.is_gcp
        assert distance(tp1.ground_location, tp2.ground_location) < 1e-6
        assert tp2.number_image_location == tp1.number_image_location
        for i in range(3):
            ic1 = tp1.image_coordinate(i)
            ic2 = tp2.image_coordinate(i)
            if ic1 is None:
                assert ic2 is None
            else:
                assert ic2.line == pytest.approx(ic1.line, rel=1e-12)
                assert ic2.sample == pytest.approx(ic1.sample, rel=1e-12)
                assert tp2.line_sigma(i) == pytest.approx(tp1.line_sigma(i))
                assert tp2.sample_sigma(i) == pytest.approx(tp1.sample_sigma(i))


def test_read_old_mspi_format_bad_file(isolated_dir):
    with open("bad.dat", "w") as fh:
        fh.write("this is not a tiepoint file\n")
    with pytest.raises(RuntimeError, match="Trouble reading"):
        TiePoint.read_old_mspi_format("bad.dat")


@pytest.fixture
def agg_backend():
    import matplotlib

    old = matplotlib.get_backend()
    matplotlib.use("Agg")
    yield
    plt.close("all")
    matplotlib.use(old)


def test_display(agg_backend):
    """Run the various display options, checking the number of panels."""
    tpcol = _tpcol(missing_in_image=(2, 1))
    tp = tpcol[0]
    tp.display(_igccol, sz=100)
    assert len(plt.gcf().axes) == 3
    # Missing image gets a blank panel
    tpcol[2].display(_igccol, sz=100)
    assert len(plt.gcf().axes) == 3
    # With reference image, GCP and non GCP
    tpcol[0].display(_igccol, sz=100, ref_image=_ref_image, number_row=1)
    assert len(plt.gcf().axes) == 4
    tpcol[5].display(_igccol, sz=100, ref_image=_ref_image)
    assert len(plt.gcf().axes) == 4
    # Surface projected
    tp.display(_igccol, sz=100, map_info=_aoi)
    assert len(plt.gcf().axes) == 3
    surf = [IgcMapProjected(_aoi, _igccol.image_ground_connection(i)) for i in range(3)]
    tp.display(_igccol, sz=100, surface_image=surf)
    assert len(plt.gcf().axes) == 3
