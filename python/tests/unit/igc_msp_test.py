import pytest
from fixtures.require_check import require_msp

from geocal import GdalRasterImage, IgcMsp, ImageCoordinate, SimpleDem, Time, distance
from geocal.igc_msp import have_msp, nitf_image_size


@pytest.mark.skipif(have_msp, reason="checks the case without MSP")
def test_plugin_list_without_msp():
    # Sphinx (numpydoc) reads these class properties when documenting
    # IgcMsp, so they must work without MSP.
    assert IgcMsp.plugin_list == []
    assert IgcMsp.model_dict == {}


@require_msp
def test_igc_msp(unit_test_data):
    IgcMsp.print_plugin_list()
    print(IgcMsp.plugin_list)
    print(IgcMsp.model_dict)
    igc = IgcMsp(str(unit_test_data / "rpc.ntf"))
    assert igc.file_name == str(unit_test_data / "rpc.ntf")
    assert igc.image_index == 0
    assert igc.family == "GeometricRaster"
    # This values are probably dependent on the specific MSP library we have,
    # so just print them out.
    print(igc.version)
    print(igc.model_name)
    print(igc.pedigree)
    print(igc.image_identifer)
    print(igc.sensor_identifer)
    print(igc.platform_identifer)
    print(igc.collection_identifer)
    print(igc.trajectory_identifer)
    print(igc.sensor_type)
    print(igc.sensor_mode)
    print(igc.reference_date_time)

    # This isn't support by RPC
    if False:
        print(igc.sensor_velocity(ImageCoordinate(10, 20)))

    # Compare calculations from MSP to direct calculations with the rpc
    rpc = GdalRasterImage(str(unit_test_data / "rpc.ntf")).rpc
    for i in range(10):
        for j in range(10):
            gp1 = igc.ground_coordinate(ImageCoordinate(i, j))
            gp2 = rpc.ground_coordinate(ImageCoordinate(i, j), 0)
            assert distance(gp1, gp2) < 0.01

    for i in range(10):
        for j in range(10):
            gp1 = igc.ground_coordinate_approx_height(ImageCoordinate(i, j), 100)
            gp2 = rpc.ground_coordinate(ImageCoordinate(i, j), 100)
            assert distance(gp1, gp2) < 0.01

    for i in range(10):
        for j in range(10):
            ic1 = ImageCoordinate(i, j)
            gp1 = igc.ground_coordinate(ic1)
            ic2 = igc.image_coordinate(gp1)
            assert ic2.line == pytest.approx(ic1.line, abs=0.01)
            assert ic2.sample == pytest.approx(ic1.sample, abs=0.01)

    assert igc.has_time
    texpect = Time.parse_time("2002-12-16T15:16:29.000000Z")
    assert abs(igc.pixel_time(ImageCoordinate(10, 10)) - texpect) < 1e-6


@require_msp
def test_igc_msp_ground_coordinate_dem(unit_test_data):
    """Phase 10 finding 20: ground_coordinate ignored the DEM it was
    given and used igc.dem."""
    igc = IgcMsp(str(unit_test_data / "rpc.ntf"))
    rpc = GdalRasterImage(str(unit_test_data / "rpc.ntf")).rpc
    ic = ImageCoordinate(5, 5)
    gp = igc.ground_coordinate(ic, SimpleDem(100))
    assert distance(gp, rpc.ground_coordinate(ic, 100)) < 0.01
    assert distance(gp, igc.ground_coordinate(ic)) > 1
    # Without a DEM, igc.dem as before
    assert distance(igc.ground_coordinate(ic), rpc.ground_coordinate(ic, 0)) < 0.01


@require_msp
def test_msp_model_list_unknown_plugin():
    """Finding 186: msp_model_list with a plugin MSP doesn't know
    crashed (a null findPlugin result was used)."""
    from msp_cxx import Msp

    with pytest.raises(RuntimeError, match="NoSuchPlugin"):
        Msp.msp_model_list("NoSuchPlugin")


def test_nitf_image_size(unit_test_data):
    """Finding 211: IgcMsp takes its size from the NITF image subheader."""
    assert nitf_image_size(unit_test_data / "rpc.ntf") == (10, 10)
    img = GdalRasterImage(str(unit_test_data / "rpc.ntf"))
    assert nitf_image_size(str(unit_test_data / "rpc.ntf"), 0) == (
        img.number_line,
        img.number_sample,
    )
    # Not a NITF file, or no such image segment
    assert nitf_image_size(unit_test_data / "mspi_camera_test.config") is None
    assert nitf_image_size(unit_test_data / "rpc.ntf", 5) is None


@require_msp
def test_igc_msp_size(unit_test_data):
    """Finding 211: the size is NROWS x NCOLS, not the CSM model's image
    size (MSP's GENERIC_RPC gives offset + scale)."""
    igc = IgcMsp(unit_test_data / "rpc.ntf")
    assert (igc.number_line, igc.number_sample) == (10, 10)
