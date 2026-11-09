import pickle
from multiprocessing import Pool
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import numpy.testing as npt
import pytest
from conftest import manual
from fixtures.require_check import require_serialize

from geocal import (
    DemGenerate,
    DemGenerateMB,
    GdalRasterImage,
    Geodetic,
    ImageCoordinate,
    SubRasterImage,
    VicarImageGroundConnection,
    VicarLiteDem,
    VicarLiteRasterImage,
)


@pytest.fixture(scope="function")
def dem_generate(stereo_unit_test_data):
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    # We are working with raw WV2 data which hasn't been corrected yet for
    # misregistration. We'll eventually code and test an SBA, but for the
    # purpose of these tests just correct the RPC to coregister the data.
    igc2.rpc.line_offset -= -0.949821385786
    igc2.rpc.sample_offset -= -0.97417620076
    gaoi = VicarLiteRasterImage(str(stereo_unit_test_data / "aoi.img"))
    gaoi = SubRasterImage(gaoi, 0, 0, 100, 100)
    dgen = DemGenerate(igc1, igc2, gaoi.map_info)
    simg1 = GdalRasterImage(str(stereo_unit_test_data / "10MAY21-1_projected.tif"))
    simg2 = GdalRasterImage(str(stereo_unit_test_data / "10MAY21-2_projected.tif"))
    dgen_surf = DemGenerate(
        igc1, igc2, gaoi.map_info, surface_image1=simg1, surface_image2=simg2
    )
    return dgen, dgen_surf


def test_range_img1(dem_generate):
    dgen, _ = dem_generate
    lstart, sstart, lend, send = dgen.range_image1()
    assert lstart == 498
    assert lend == 581
    assert sstart == 500
    assert send == 577


@require_serialize
def test_height_grid(dem_generate):
    dgen, _ = dem_generate
    pool = Pool()
    #    pool = None
    print(dgen.height_grid(pool=pool))


#    dgen.plot_res()


@require_serialize
def test_height_grid_surf(dem_generate):
    _, dgen_surf = dem_generate
    pool = Pool()
    #    pool = None
    print(dgen_surf.height_grid(pool=pool))


#    dgen.plot_res()


@require_serialize
def test_pickle(dem_generate):
    dgen, _ = dem_generate
    t = pickle.dumps(dgen)
    dgen2 = pickle.loads(t)
    r = dgen2.surface_point(550, 550, 551, 551, False)
    npt.assert_almost_equal(r[0][0], 36.77545375201947, 3)
    npt.assert_almost_equal(r[0][1], -116.11898159763552, 3)
    npt.assert_almost_equal(r[0][2], 1294.49, 1)


# Interactive/debugging only, not normally run
@manual
def test_plot(dem_generate):
    dgen, _ = dem_generate
    pool = Pool()
    dgen.height_grid(pool=pool)
    # dgen.plot_res(gaoi)


_stereo_dir = (
    Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data" / "Stereo"
)


@pytest.fixture(scope="module")
def dgen_result():
    """DemGenerate for a small area, along with the height grid. Calculating
    this takes a few seconds, so share it between tests (the tests here
    don't modify it)."""
    d = _stereo_dir
    demin = VicarLiteDem(str(d / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(str(d / "10MAY21-1.img"), demin)
    igc2 = VicarImageGroundConnection(str(d / "10MAY21-2.img"), demin)
    igc2.rpc.line_offset -= -0.949821385786
    igc2.rpc.sample_offset -= -0.97417620076
    gaoi = SubRasterImage(VicarLiteRasterImage(str(d / "aoi.img")), 0, 0, 100, 100)
    dgen = DemGenerate(igc1, igc2, gaoi.map_info)
    h, img1_h, img2_h = dgen.height_grid(include_image=True)
    return dgen, gaoi, h, img1_h, img2_h


def test_height_grid_values(dgen_result):
    """Heights found by matching should be close to the DEM that the igc
    uses (the images are orthorectified to this DEM) and fill the grid
    cells that have retrievals."""
    dgen, _gaoi, h, img1_h, img2_h = dgen_result
    assert h.shape == (100, 100)
    assert img1_h.shape == (dgen.igc1.number_line, dgen.igc1.number_sample)
    assert img2_h.shape == (dgen.igc2.number_line, dgen.igc2.number_sample)
    good = h > -9000
    assert good.sum() > 1000
    # Cells without a height get the fill value
    assert np.all(h[~good] == -9999.0)
    dorig = dgen.dem_orig()
    assert dorig.shape == h.shape
    assert np.abs(h[good] - dorig[good]).mean() < 10.0
    assert np.abs(h[good] - dorig[good]).max() < 50.0
    # Every retrieval that landed in the image grids is a height
    assert (img1_h > -9000).sum() > 1000
    assert (img2_h > -9000).sum() > 1000
    # The filled version covers more than the sparse one
    assert dgen.h_fill.shape == h.shape
    assert (dgen.h_fill > -9000).sum() >= good.sum()


def test_dem_orig(dgen_result):
    dgen, gaoi, _h, _i1, _i2 = dgen_result
    dorig = dgen.dem_orig()
    for line, samp in [(0, 0), (10, 90), (99, 99), (50, 25)]:
        assert dorig[line, samp] == pytest.approx(
            dgen.initial_dem.height_reference_surface(
                gaoi.map_info.ground_coordinate(samp, line)
            )
        )


def test_surface_point_rows(dgen_result):
    """r is rows of lat, lon, height, then image coordinates"""
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    r = dgen.r
    assert r.shape[1] == 7
    # Check a few against a direct projection into both images
    for k in range(0, r.shape[0], r.shape[0] // 7):
        gp = Geodetic(r[k, 0], r[k, 1], r[k, 2])
        ic1 = dgen.igc1.image_coordinate(gp)
        ic2 = dgen.igc2.image_coordinate(gp)
        assert ic1.line == pytest.approx(r[k, 3], abs=1.0)
        assert ic1.sample == pytest.approx(r[k, 4], abs=1.0)
        assert ic2.line == pytest.approx(r[k, 5], abs=1.0)
        assert ic2.sample == pytest.approx(r[k, 6], abs=1.0)


def test_surface_point_bad_args(dgen_result):
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    with pytest.raises(RuntimeError, match="Wrong number"):
        dgen.surface_point(1, 2, 3)


def test_match_and_intersection(dgen_result):
    """Match a point and check the intersection is consistent with the dem"""
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    ic1, ic2 = dgen.match(550, 550)
    assert ic1 is not None
    assert ic1.line == 550
    gp = dgen.find_intersection(ic1, ic2)
    # Projecting the intersection back into the images gets us (almost)
    # to the matched points
    p1 = dgen.igc1.image_coordinate(gp)
    p2 = dgen.igc2.image_coordinate(gp)
    assert abs(p1.line - ic1.line) < 1.0
    assert abs(p1.sample - ic1.sample) < 1.0
    assert abs(p2.line - ic2.line) < 1.0
    assert abs(p2.sample - ic2.sample) < 1.0
    # Height is that of the original dem, within a few meters
    assert gp.height_reference_surface == pytest.approx(
        dgen.initial_dem.height_reference_surface(gp), abs=20.0
    )


def test_find_intersection_epipolar_failure(dgen_result):
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    ic1 = ImageCoordinate(550, 550)
    with pytest.raises(ValueError, match="epipolar"):
        dgen.find_intersection(ic1, ImageCoordinate(300, 900))


def test_match_failure(dgen_result):
    """Matching in a point off the image fails and gives None"""
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    assert dgen.match(1, 1) == [None, None]


def test_write_ply(dgen_result, isolated_dir):
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    # write_ply wants only lat, lon, height columns (no include_image)
    dgen = pickle.loads(pickle.dumps(dgen))
    dgen.r = dgen.r[:, :3]
    dgen.write_ply("dem.ply", scale_z=2.0)
    with open("dem.ply", "rb") as fh:
        header = fh.read(400).decode("latin1")
    assert header.startswith("ply")
    assert f"element vertex {dgen.r.shape[0]}" in header


def test_write_ply_no_data(stereo_unit_test_data, isolated_dir):
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    gaoi = VicarLiteRasterImage(str(stereo_unit_test_data / "aoi.img"))
    dgen = DemGenerate(igc1, igc1, gaoi.map_info)
    with pytest.raises(RuntimeError, match="self.r"):
        dgen.write_ply("dem.ply")


# plot_res calls plt.show, which warns on the non-interactive Agg backend.
@pytest.mark.filterwarnings("ignore:FigureCanvasAgg is non-interactive:UserWarning")
def test_plot_res(dgen_result):
    import matplotlib

    old = matplotlib.get_backend()
    matplotlib.use("Agg")
    try:
        dgen, gaoi, _h, _i1, _i2 = dgen_result
        dgen.plot_res()
        dgen.plot_res(gaoi)
    finally:
        plt.close("all")
        matplotlib.use(old)


def test_pickle_keeps_results(dgen_result):
    dgen, _gaoi, h, _i1, _i2 = dgen_result
    dgen2 = pickle.loads(pickle.dumps(dgen))
    npt.assert_allclose(dgen2.h, h)
    npt.assert_allclose(dgen2.r, dgen.r)
    assert dgen2.stride == dgen.stride


def test_height_all_all_image():
    """With all_image the full first image is searched (this used to pass
    the DemGenerate itself as the sample end). Don't actually do the
    matching, it would take very long."""
    d = _stereo_dir
    demin = VicarLiteDem(str(d / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(str(d / "10MAY21-1.img"), demin)
    gaoi = VicarLiteRasterImage(str(d / "aoi.img"))
    dgen = DemGenerate(igc1, igc1, gaoi.map_info, all_image=True)
    calls = []
    dgen.surface_point = lambda *a: calls.append(a) or np.zeros((0, 7))
    dgen.height_all(include_image=True)
    assert calls == [(0, 0, igc1.number_line, igc1.number_sample, True)]


def test_height_all_pool_less_buffer(dgen_result):
    """Buffer size changes the range searched"""
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    calls = []
    orig = dgen.surface_point
    dgen.surface_point = lambda *a: calls.append(a) or np.zeros((0, 7))
    try:
        dgen.height_all(buffer_size=0)
        dgen.height_all(buffer_size=3)
    finally:
        dgen.surface_point = orig
    ls, ss, le, se = dgen.range_image1()
    assert calls[0][:4] == (ls, ss, le, se)
    assert calls[1][:4] == (ls - 3, ss - 3, le + 3, se + 3)


@pytest.mark.long_test
@require_serialize
def test_height_all_pool(dgen_result):
    """Using a pool gives the same points as not, just in different order"""
    dgen, _gaoi, _h, _i1, _i2 = dgen_result
    with Pool(2) as pool:
        r = dgen.height_all(pool=pool)
    assert r.shape[1] == 3
    # Tiles overlap at most by the points on the edges, so should be close
    assert abs(r.shape[0] - dgen.r.shape[0]) < 0.1 * dgen.r.shape[0]


@pytest.mark.long_test
def test_dem_generate_mb(stereo_unit_test_data):
    """DemGenerateMB as a CalcRasterMultiBand."""
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    igc2.rpc.line_offset -= -0.949821385786
    igc2.rpc.sample_offset -= -0.97417620076
    gaoi = SubRasterImage(
        VicarLiteRasterImage(str(stereo_unit_test_data / "aoi.img")), 20, 20, 60, 60
    )
    mb = DemGenerateMB(igc1, igc2, gaoi.map_info, buffer_size=2)
    assert mb.number_band == 2
    mb2 = pickle.loads(pickle.dumps(mb))
    assert mb2.buffer_size == 2
    assert mb2.interpolate_method == "linear"
    data = mb.read_double(0, 0, 60, 60)
    assert data.shape == (2, 60, 60)
    # Band 0 is the sparse height, band 1 the filled
    good = data[0] > -9000
    assert good.sum() > 100
    # Linear interpolation fills in more than the sparse height
    assert (data[1] > -9000).sum() >= good.sum()
    # Heights are near the original dem
    dem = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    diffs = []
    for line, samp in zip(*np.nonzero(good)):
        gp = gaoi.map_info.ground_coordinate(float(samp), float(line))
        diffs.append(abs(data[0, line, samp] - dem.height_reference_surface(gp)))
    assert max(diffs) < 50.0
    assert np.mean(diffs) < 10.0


def test_new_from_init_version_check():
    from geocal.dem_generate import _new_from_init

    with pytest.raises(RuntimeError, match="expecting a pickled object"):
        _new_from_init(DemGenerateMB, DemGenerateMB.pickle_format_version() + 1)
