import os
import pickle

import numpy.testing as npt
import pytest
from fixtures.require_check import require_serialize

from geocal import (
    GdalImageGroundConnection,
    ImageCoordinate,
    RpcImageGroundConnection,
    SimpleDem,
    VicarImageGroundConnection,
    VicarLiteRasterImage,
    distance,
    have_shape_file,
)

dem = SimpleDem()


@require_serialize
def test_rpc_image_ground_pickle(stereo_unit_test_data):
    img = VicarLiteRasterImage(str(stereo_unit_test_data / "10MAY21-1.img"))
    ig = RpcImageGroundConnection(img.rpc, dem, img)
    t = pickle.dumps(ig.rpc)
    t = pickle.dumps(ig.dem)
    t = pickle.dumps(ig.title)
    t = pickle.dumps(img)
    t = pickle.dumps(ig.image)
    t = pickle.dumps(ig)
    ig2 = pickle.loads(t)
    print(ig2)


@require_serialize
def test_vicar_image_ground_connection(stereo_unit_test_data):
    igc1 = VicarImageGroundConnection(str(stereo_unit_test_data / "10MAY21-1.img"), dem)
    t = [False] * 20
    t[0] = True
    igc1.rpc.fit_line_numerator = t
    igc1.rpc.fit_sample_numerator = t
    t = pickle.dumps(igc1)
    igc2 = pickle.loads(t)
    npt.assert_almost_equal(igc2.parameter_subset[0], 0.003954957)
    npt.assert_almost_equal(igc2.parameter_subset[1], 0.0007519057)
    npt.assert_almost_equal(igc2.rpc.line_numerator[0], 0.003954957)
    npt.assert_almost_equal(igc2.rpc.sample_numerator[0], 0.0007519057)
    igc2.parameter_subset = [1, 2]
    npt.assert_almost_equal(igc2.parameter_subset[0], 1)
    npt.assert_almost_equal(igc2.parameter_subset[1], 2)
    npt.assert_almost_equal(igc2.rpc.line_numerator[0], 1)
    npt.assert_almost_equal(igc2.rpc.sample_numerator[0], 2)


@require_serialize
def test_gdal_image_ground_connection(stereo_unit_test_data):
    igc1 = GdalImageGroundConnection(str(stereo_unit_test_data / "10MAY21-1.tif"), dem)
    t = pickle.dumps(igc1)
    igc2 = pickle.loads(t)
    print(igc2)


def p_view_zenith(igc, ic):
    """Independent calculation of view angles, using pyorbital. Not
    identical to our calculation, but shoule be pretty close."""
    import datetime

    import pyorbital.orbital

    gp = igc.ground_coordinate(ic)
    pos = igc.cf_look_vector_pos(ic)
    # Couple of notes here. This takes an array only, so we pass one value
    # through. The height is in km, not meter, so scale here.
    # The datetime is a required argument, although it isn't actually used
    # for anything. We just pass "now" as a convenient date time object
    az, alt = pyorbital.orbital.get_observer_look(
        [pos.longitude],
        [pos.latitude],
        [pos.height_reference_surface / 1000],
        datetime.datetime.now(),
        [gp.longitude],
        [gp.latitude],
        [gp.height_reference_surface / 1000],
    )
    return 90 - alt[0], az[0]


def test_view_angle(stereo_unit_test_data):
    igc1 = VicarImageGroundConnection(str(stereo_unit_test_data / "10MAY21-1.img"), dem)
    ic = ImageCoordinate(igc1.image.number_line / 2.0, igc1.image.number_sample / 2.0)
    zen, azm = igc1.view_angle(ic)
    npt.assert_almost_equal(zen, 33.2911, 2)
    npt.assert_almost_equal(azm, 7.2390, 2)
    try:
        # It is ok if we don't have pyorbital, we just skip this test.
        # The only place we use this is here for doing this comparison
        p_zen, p_azm = p_view_zenith(igc1, ic)
        # verify that we get almost the same answer
        npt.assert_almost_equal(zen, p_zen, 2)
        npt.assert_almost_equal(azm, p_azm, 2)
        print(f"Ours {zen}, pyorbital {p_zen}")
        print(f"Ours {azm}, pyorbital {p_azm}")
    except ImportError:
        print("Skipping comparison with pyorbital because that isn't installed")


def test_footprint_geometry(stereo_unit_test_data):
    igc1 = VicarImageGroundConnection(str(stereo_unit_test_data / "10MAY21-1.img"), dem)
    # Depends on options used in build, we might not have this available
    if not have_shape_file:
        pytest.skip("Need shape file support for tests")
    g = igc1.footprint_geometry()
    assert g.IsValid()


def test_gsd(stereo_unit_test_data):
    igc1 = VicarImageGroundConnection(str(stereo_unit_test_data / "10MAY21-1.img"), dem)
    gsd_row, gsd_col, gsd_mean = igc1.gsd_values()
    assert gsd_row == pytest.approx(0.65, abs=0.01)
    assert gsd_col == pytest.approx(0.55, abs=0.01)
    assert gsd_mean == pytest.approx(0.60, abs=0.01)


def test_vicar_igc_multi_band(stereo_unit_test_data, isolated_dir):
    """A file name of the form base1:3.img reads multiple files as bands"""
    src = stereo_unit_test_data / "10MAY21-1.img"
    for i in (1, 2, 3):
        os.symlink(src, f"band{i}.img")
    # The pattern is base + first:last + end. Here that is "band", 1, 3, ".img"
    igc = VicarImageGroundConnection("band1:3.img", SimpleDem())
    assert igc.number_band == 3
    assert igc.title == "band1:3.img"
    single = VicarImageGroundConnection(str(src), SimpleDem())
    # Same file in every band, so same geometry and same data
    assert igc.number_line == single.number_line
    assert igc.number_sample == single.number_sample
    ic = ImageCoordinate(300, 400)
    assert distance(igc.ground_coordinate(ic), single.ground_coordinate(ic)) < 1e-6
    for b in range(3):
        d = igc.image_multi_band.raster_image(b).read(300, 400, 2, 2)
        assert (d == single.image.read(300, 400, 2, 2)).all()
    assert VicarImageGroundConnection.is_vicar_file("band1:3.img")
    assert VicarImageGroundConnection.is_vicar_file(str(src))
    assert not VicarImageGroundConnection.is_vicar_file("band1:3.nothing")
    assert not VicarImageGroundConnection.is_vicar_file("nonexistent.img")


@require_serialize
def test_vicar_igc_title_and_pickle(stereo_unit_test_data):
    fname = str(stereo_unit_test_data / "10MAY21-1.img")
    igc = VicarImageGroundConnection(fname, SimpleDem(), title="My Title")
    assert igc.title == "My Title"
    igc2 = VicarImageGroundConnection(fname, SimpleDem())
    assert igc2.title == "10MAY21-1.img"
    igc3 = pickle.loads(pickle.dumps(igc))
    assert igc3.title == "My Title"
    ic = ImageCoordinate(100, 200)
    assert distance(igc.ground_coordinate(ic), igc3.ground_coordinate(ic)) < 1e-6


def test_vicar_igc_pickle_version_check(stereo_unit_test_data):
    from geocal.image_ground_connection import _new_from_init

    with pytest.raises(RuntimeError, match="expecting a pickled object"):
        _new_from_init(
            VicarImageGroundConnection,
            VicarImageGroundConnection.pickle_format_version() + 1,
        )


def test_vicar_igc_old_pickle_version(stereo_unit_test_data):
    """Version 1 pickles didn't have fit_height_offset"""
    from geocal.image_ground_connection import _new_from_init

    fname = str(stereo_unit_test_data / "10MAY21-1.img")
    igc = VicarImageGroundConnection(fname, SimpleDem())
    igc2 = _new_from_init(
        VicarImageGroundConnection,
        1,
        fname,
        igc.dem,
        igc.rpc,
        igc.title,
    )
    ic = ImageCoordinate(100, 200)
    assert distance(igc.ground_coordinate(ic), igc2.ground_coordinate(ic)) < 1e-6
