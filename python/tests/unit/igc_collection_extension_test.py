import os
from multiprocessing import Pool

import geocal_swig
import numpy.testing as npt
import pytest
import scipy
import scipy.optimize
from fixtures.require_check import geocal_test_data

from geocal import (
    Ecr,
    FrameCoordinate,
    Geodetic,
    IgcArray,
    IgcCollectionRollingShutter,
    IgcSimulated,
    ImageCoordinate,
    KeplerOrbit,
    OrbitOffsetCorrection,
    QuaternionCamera,
    RollingShutterConstantTimeTable,
    Rpc,
    SimpleDem,
    VicarImageGroundConnection,
    VicarLiteDem,
    VicarLiteRasterImage,
    VicarRasterImage,
    distance,
    quat_rot,
    read_shelve,
    write_shelve,
)

# Some test data we have on pistol, along with a point of
# "interesting features"
raster_source = "/data/smyth/LADem/12SEP-01_proj.img"
raster_aoi_pt = Geodetic(34.10426496, -117.929771)


def test_connection_igc(stereo_unit_test_data):
    """Note that this also tests the inheritance in python of a C++ class
    ImageGroundConnection, and passing this back to C++ (the generate_rpc
    command)"""
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    igc3 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-3.img"), demin
    )
    igc_coll = IgcArray([igc1, igc2, igc3])
    igc = igc_coll.image_ground_connection(2)
    ic = ImageCoordinate(100, 200)
    gp = igc3.ground_coordinate(ic)
    assert distance(gp, igc.ground_coordinate(ic)) < 0.01
    ic = igc3.image_coordinate(gp)
    npt.assert_almost_equal(igc.image_coordinate(gp).line, ic.line, 2)
    npt.assert_almost_equal(igc.image_coordinate(gp).sample, ic.sample, 2)
    rpc = Rpc.generate_rpc(igc, -100, 100)
    npt.assert_almost_equal(rpc.image_coordinate(gp).line, ic.line, 2)
    npt.assert_almost_equal(rpc.image_coordinate(gp).sample, ic.sample, 2)


def test_time(stereo_unit_test_data):
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    igc3 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-3.img"), demin
    )
    igc_coll = IgcArray([igc1, igc2, igc3])
    ic = ImageCoordinate(100, 200)
    gp = igc_coll.ground_coordinate(2, ic)
    for i in range(100000):
        _ = igc_coll.image_coordinate(2, gp)


def test_igc_array(stereo_unit_test_data):
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    t = [False] * 20
    t[0] = True
    igc1.rpc.fit_line_numerator = t
    igc1.rpc.fit_sample_numerator = t
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    igc2.rpc.fit_line_numerator = t
    igc2.rpc.fit_sample_numerator = t
    igc3 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-3.img"), demin
    )
    igc3.rpc.fit_line_numerator = t
    igc3.rpc.fit_sample_numerator = t
    igc_coll = IgcArray([igc1, igc2, igc3])
    assert igc_coll.number_image == 3
    npt.assert_almost_equal(igc_coll.parameter_subset[0], igc1.parameter_subset[0], 10)
    npt.assert_almost_equal(igc_coll.parameter_subset[3], igc2.parameter_subset[1], 10)
    ic = ImageCoordinate(100, 200)
    gp = igc3.ground_coordinate(ic)
    assert abs(igc_coll.image_coordinate(2, gp).line - ic.line) < 0.1
    assert abs(igc_coll.image_coordinate(2, gp).sample - ic.sample) < 0.1
    assert (
        abs(
            igc_coll.image_coordinate_jac_cf(2, Ecr(gp))
            - igc3.image_coordinate_jac_cf(Ecr(gp))
        ).max()
        < 1e-6
    )
    igc_coll.parameter_subset = [1, 2, 3, 4, 5, 6]
    npt.assert_almost_equal(igc1.parameter_subset[0], 1, 10)
    npt.assert_almost_equal(igc2.parameter_subset[1], 4, 10)
    if False:
        """This is just to compare with the Jacobian from 
        test_igc_array_with_igc_collection below. We manually ran this 
        and compared the results"""
        jac = scipy.sparse.lil_matrix(
            (len(igc_coll.parameter_subset), len(igc_coll.parameter_subset))
        )
        igc_coll.image_coordinate_jac_parm_sparse(2, gp, jac, 0, 0)
        print(jac)


# We don't support this anymore. I don't think we actually need this, but
# leave the test in place in case we need to come back to this.
@pytest.mark.xfail(
    strict=True,
    raises=TypeError,
    reason="IgcArray deliberately no longer accepts an IgcCollection as an entry",
)
def test_igc_array_with_igc_collection(stereo_unit_test_data):
    """Test a IgcArray when one of the entries is a IgcCollection."""
    demin = VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc1 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), demin
    )
    t = [False] * 20
    t[0] = True
    igc1.rpc.fit_line_numerator = t
    igc1.rpc.fit_sample_numerator = t
    igc2 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-2.img"), demin
    )
    igc2.rpc.fit_line_numerator = t
    igc2.rpc.fit_sample_numerator = t
    igc3 = VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-3.img"), demin
    )
    igc3.rpc.fit_line_numerator = t
    igc3.rpc.fit_sample_numerator = t
    igc_coll_sub = IgcArray([igc2, igc3])
    igc_coll = IgcArray([igc1, igc_coll_sub])
    assert igc_coll.number_image == 3
    npt.assert_almost_equal(igc_coll.parameter_subset[0], igc1.parameter_subset[0], 10)
    npt.assert_almost_equal(igc_coll.parameter_subset[3], igc2.parameter_subset[1], 10)
    ic = ImageCoordinate(100, 200)
    gp = igc3.ground_coordinate(ic)
    assert abs(igc_coll.image_coordinate(2, gp).line - ic.line) < 0.1
    assert abs(igc_coll.image_coordinate(2, gp).sample - ic.sample) < 0.1
    assert (
        abs(
            igc_coll.image_coordinate_jac_cf(2, Ecr(gp))
            - igc3.image_coordinate_jac_cf(Ecr(gp))
        ).max()
        < 1e-6
    )
    igc_coll.parameter_subset = [1, 2, 3, 4, 5, 6]
    npt.assert_almost_equal(igc1.parameter_subset[0], 1, 10)
    npt.assert_almost_equal(igc2.parameter_subset[1], 4, 10)
    assert igc_coll.title(0) == "10MAY21-1.img"
    assert igc_coll.title(1) == "10MAY21-2.img"
    assert igc_coll.title(2) == "10MAY21-3.img"
    assert os.path.basename(igc_coll.image(0).file.file_name) == "10MAY21-1.img"
    assert os.path.basename(igc_coll.image(1).file.file_name) == "10MAY21-2.img"
    assert os.path.basename(igc_coll.image(2).file.file_name) == "10MAY21-3.img"
    assert (
        os.path.basename(igc_coll.image_ground_connection(0).image.file.file_name)
        == "10MAY21-1.img"
    )
    assert (
        os.path.basename(igc_coll.image_ground_connection(1).image.file.file_name)
        == "10MAY21-2.img"
    )
    assert (
        os.path.basename(igc_coll.image_ground_connection(2).image.file.file_name)
        == "10MAY21-3.img"
    )
    jac = scipy.sparse.lil_matrix(
        (len(igc_coll.parameter_subset), len(igc_coll.parameter_subset))
    )
    igc_coll.image_coordinate_jac_parm_sparse(2, gp, jac, 0, 0)
    # We got the result we expect from running the igc_array test above
    npt.assert_almost_equal(jac[0, 4], 15387.7492279, 2)
    npt.assert_almost_equal(jac[1, 5], 17633.137014, 2)


def kepler_orbit_over_point(pt, cam, fc):
    """We create a KeplerOrbit that sees a particular point"""
    orb = KeplerOrbit()

    def f(t):
        return (
            orb.reference_surface_intersect_approximate(orb.epoch + t, cam, fc).latitude
            - pt.latitude
        )

    def f2(ra):
        orb.right_ascension = ra
        tpass = scipy.optimize.brentq(f, orb.period / 4.0, orb.period * 3 / 4)
        return (
            orb.reference_surface_intersect_approximate(
                orb.epoch + tpass, cam, fc
            ).longitude
            - pt.longitude
        )

    ra = scipy.optimize.brentq(f2, 90, 180)
    orb.right_ascension = ra
    tpass = scipy.optimize.brentq(f, orb.period / 4.0, orb.period * 3 / 4)
    return orb, tpass + orb.epoch


def create_image_data(index):
    """Creates the image data going with igc"""
    igccol = read_shelve(geocal_test_data + "igccol_rolling_shutter_temp.xml")
    f = VicarLiteRasterImage(raster_source)
    ras = IgcSimulated(igccol.image_ground_connection(index), f, -1, False)
    fout = VicarRasterImage(
        geocal_test_data + f"igc_rolling_shutter_image{index:d}.img",
        "HALF",
        ras.number_line,
        ras.number_sample,
    )
    geocal_swig.copy(ras, fout, True)


def create_image_data_all():
    """This generates all the image data needed by create_igc_collection_rolling_shutter"""
    pool = Pool(20)
    v = [i for i in range(20)]
    _ = pool.map(create_image_data, v)


def create_igc_collection_rolling_shutter():
    """Create a IgcCollectionRollingShutter that we can use for testing.
    Note this takes about 40 minutes to generate on pistol using 20
    processors"""
    dem = SimpleDem()
    cam = QuaternionCamera(
        quat_rot("zyx", 0.1, 0.2, 0.3),
        3375,
        3648,
        1.0 / 2500000,
        1.0 / 2500000,
        1.0,
        FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera.LINE_IS_Y,
    )
    cam.fit_epsilon = False
    cam.fit_beta = False
    cam.fit_delta = False
    cam.fit_line_pitch = False
    cam.fit_sample_pitch = False
    cam.fit_focal_length = False
    cam.fit_principal_point_line(False, 0)
    cam.fit_principal_point_sample(False, 0)
    orb, tnadir = kepler_orbit_over_point(
        raster_aoi_pt,
        cam,
        FrameCoordinate(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0),
    )
    tmin = tnadir - 10 * 10 - 0.5
    igccol = IgcCollectionRollingShutter(orb, cam, dem)
    for i in range(20):
        t = tmin + 10 * i
        tspace = 1.0 / cam.number_line(0)
        tt = RollingShutterConstantTimeTable(t, t + cam.number_line(0) * tspace, tspace)
        title = f"Image {i + 1:d}"
        igccol.add_image(None, tt, title)
    ic = ImageCoordinate(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0)
    igccol.determine_orbit_to_match(ic, 10)
    orb = OrbitOffsetCorrection(igccol.orbit)
    for i in range(10):
        tm, _fc = igccol.image_ground_connection(i).time_table.time(ic)
        orb.insert_attitude_time_point(tm)
    igccol.orbit = orb
    write_shelve(geocal_test_data + "igccol_rolling_shutter_temp.xml", igccol)
    create_image_data_all()
    igccol_final = IgcCollectionRollingShutter(orb, cam, dem)
    for i in range(20):
        tt = igccol.image_ground_connection(i).time_table
        title = igccol.image_ground_connection(i).title
        ras = VicarLiteRasterImage(
            geocal_test_data + f"igc_rolling_shutter_image{i:d}.img"
        )
        igccol_final.add_image(ras, tt, title)
    write_shelve(geocal_test_data + "igccol_rolling_shutter.xml", igccol_final)
    print("""You should manually edit igccol_rolling_shutter.xml to use 
relative paths. You can just edit the text file in emacs.
""")


def test_igc_collection_rolling_shutter():
    """Test IgcCollectionRollingShutter."""
    dem = SimpleDem()
    cam = QuaternionCamera(
        quat_rot("zyx", 0.1, 0.2, 0.3),
        3375,
        3648,
        1.0 / 2500000,
        1.0 / 2500000,
        1.0,
        FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera.LINE_IS_Y,
    )
    orb, tnadir = kepler_orbit_over_point(
        raster_aoi_pt,
        cam,
        FrameCoordinate(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0),
    )
    tmin = tnadir - 10 * 10 - 0.5
    igccol = IgcCollectionRollingShutter(orb, cam, dem)
    for i in range(10):
        t = tmin + 10 * i
        tspace = 1.0 / cam.number_line(0)
        tt = RollingShutterConstantTimeTable(t, t + cam.number_line(0) * tspace, tspace)
        title = f"Image {i + 1:d}"
        igccol.add_image(None, tt, title)
    ic = ImageCoordinate(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0)
    igccol.determine_orbit_to_match(ic, 4)
    gp = igccol.ground_coordinate(4, ic)
    for i in range(10):
        assert abs(igccol.image_coordinate(i, gp).line - ic.line) < 0.5
        assert abs(igccol.image_coordinate(i, gp).sample - ic.sample) < 25
