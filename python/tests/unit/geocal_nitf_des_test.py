import numpy as np
import numpy.testing as npt
import pytest
from fixtures.require_check import require_pynitf

from geocal import (
    AttCsattb,
    FrameCoordinate,
    GlasGfmCamera,
    KeplerOrbit,
    OrbitDes,
    PosCsephb,
    ScLookVector,
    Time,
    distance,
)

try:
    import pynitf

    pynitf.nitf_des.DEBUG = True
except ImportError:
    pass


@require_pynitf
def test_poscsephb(isolated_dir):
    """Create a file, and write out a DesCSEPHB."""
    f = pynitf.NitfFile()
    t = Time.parse_time("1998-06-30T10:51:28.32Z")
    p = PosCsephb(KeplerOrbit(t, t + 100.0), 1.0)
    att = AttCsattb(KeplerOrbit(t, t + 100.0), 1.0)
    des = pynitf.DesCSEPHB()
    des.pos_csephb = p
    f.des_segment.append(pynitf.NitfDesSegment(des))
    f.write("nitf_des.ntf")
    # Report raw data, and also the class data
    f2 = pynitf.NitfFile("nitf_des.ntf")
    f2.report_raw = True
    print(f2)
    f2.report_raw = False
    print(f2)
    p2 = f2.des_segment[0].des.pos_csephb
    assert p.is_cf == p2.is_cf
    assert str(p.min_time) == str(p2.min_time)
    assert str(p.max_time) == str(p2.max_time)
    npt.assert_almost_equal(p.time_step, p2.time_step)
    assert p.interpolation_type == p2.interpolation_type
    assert p.ephemeris_data_quality == p2.ephemeris_data_quality
    assert p.ephemeris_source == p2.ephemeris_source
    assert p.lagrange_order == p2.lagrange_order
    orb1 = OrbitDes(p, att)
    orb2 = OrbitDes(p2, att)
    for t in np.linspace(0, 100.0, 200):
        assert (
            distance(
                orb1.position_cf(orb1.min_time + t), orb2.position_cf(orb2.min_time + t)
            )
            < 0.01
        )


@require_pynitf
def test_attcsattb(isolated_dir):
    """Create a file, and write out a DesCSATTB."""
    f = pynitf.NitfFile()
    t = Time.parse_time("1998-06-30T10:51:28.32Z")
    att = AttCsattb(KeplerOrbit(t, t + 100.0), 1.0)
    des = pynitf.DesCSATTB()
    des.att_csattb = att
    f.des_segment.append(pynitf.NitfDesSegment(des))
    f.write("nitf_des.ntf")
    # Report raw data, and also the class data
    f2 = pynitf.NitfFile("nitf_des.ntf")
    f2.report_raw = True
    print(f2)
    f2.report_raw = False
    print(f2)
    att2 = f2.des_segment[0].des.att_csattb
    assert att.is_cf == att2.is_cf
    assert str(att.min_time) == str(att2.min_time)
    assert str(att.max_time) == str(att2.max_time)
    npt.assert_almost_equal(att.time_step, att2.time_step)
    assert att.interpolation_type == att2.interpolation_type
    assert att.attitude_data_quality == att2.attitude_data_quality
    assert att.attitude_source == att2.attitude_source
    assert att.lagrange_order == att2.lagrange_order
    # orb1 = OrbitDes(p)
    # orb2 = OrbitDes(p2)
    # for t in np.linspace(0, 100.0, 200):
    #    assert distance(orb1.position_cf(orb1.min_time+t),
    #                    orb2.position_cf(orb2.min_time+t)) < 0.01


@require_pynitf
def test_camera_glass_gfm_read(nitf_sample_rip):
    # Index for the image segment that has GLAS data.
    iseg_index = 1
    f = pynitf.NitfFile(nitf_sample_rip)
    cam = f.image_segment[iseg_index].camera_glas_gfm
    print(cam)


@require_pynitf
def test_camera_gfm(isolated_dir):
    """Test of reading a writing a frame camera"""
    tdata = Time.parse_time("2003-01-01T11:11:00Z")
    orb = KeplerOrbit()
    porb = PosCsephb(
        orb,
        tdata - 10.0,
        tdata + 10.0,
        0.5,
        PosCsephb.LAGRANGE,
        PosCsephb.LAGRANGE_7,
        PosCsephb.EPHEMERIS_QUALITY_GOOD,
        PosCsephb.ACTUAL,
        PosCsephb.CARTESIAN_FIXED,
    )
    aorb = AttCsattb(
        orb,
        tdata - 10.0,
        tdata + 10.0,
        0.5,
        AttCsattb.LAGRANGE,
        AttCsattb.LAGRANGE_7,
        AttCsattb.ATTITUDE_QUALITY_GOOD,
        AttCsattb.ACTUAL,
        AttCsattb.CARTESIAN_FIXED,
    )
    orb = OrbitDes(porb, aorb)
    cam = GlasGfmCamera(2048, 2048)
    cam.focal_length = 123.8e-3
    cam.focal_length_time = orb.min_time
    cam.first_line_block = [0]
    cam.first_sample_block = [0]
    cam.delta_line_block = [2048]
    cam.delta_sample_block = [2048]
    fa = np.empty((1, 1, 2, 2, 2))
    fa[0, 0, :, 0, 0] = -1024 * 21e-6
    fa[0, 0, :, 1, 0] = 1024 * 21e-6
    fa[0, 0, 0, :, 1] = 1024 * 21e-6
    fa[0, 0, 1, :, 1] = -1024 * 21e-6
    cam.field_alignment_block(0, fa)
    des = pynitf.DesCSSFAB()
    des.camera = cam
    f = pynitf.NitfFile()
    f.des_segment.append(pynitf.NitfDesSegment(des))
    f.write("nitf_des.ntf")
    f2 = pynitf.NitfFile("nitf_des.ntf")
    print(f2)
    cam = f2.des_segment[0].des.camera


@require_pynitf
def test_poscsepha(nitf_sample_wv2):
    f = pynitf.NitfFile(nitf_sample_wv2)
    print(f.image_segment[0].pos_csepha)


def _orbit_des(t=None):
    t = t or Time.parse_time("2003-01-01T11:11:00Z")
    orb = KeplerOrbit()
    porb = PosCsephb(
        orb,
        t - 10.0,
        t + 10.0,
        0.5,
        PosCsephb.LAGRANGE,
        PosCsephb.LAGRANGE_7,
        PosCsephb.EPHEMERIS_QUALITY_GOOD,
        PosCsephb.ACTUAL,
        PosCsephb.CARTESIAN_FIXED,
    )
    aorb = AttCsattb(
        orb,
        t - 10.0,
        t + 10.0,
        0.5,
        AttCsattb.LAGRANGE,
        AttCsattb.LAGRANGE_7,
        AttCsattb.ATTITUDE_QUALITY_GOOD,
        AttCsattb.ACTUAL,
        AttCsattb.CARTESIAN_FIXED,
    )
    return OrbitDes(porb, aorb), orb


def _file_with_image(nseg=1):
    f = pynitf.NitfFile()
    for i in range(nseg):
        img = pynitf.NitfImageWriteNumpy(9, 10, np.uint8, idlvl=i + 2)
        f.image_segment.append(pynitf.NitfImageSegment(img))
    return f


@require_pynitf
def test_image_segment_orbit_des(isolated_dir):
    """Orbit DES attached to an image segment, round trip through a file"""
    f = _file_with_image()
    iseg = f.image_segment[0]
    assert iseg.pos_csephb is None
    assert iseg.att_csattb is None
    assert iseg.orbit_des is None
    orb, kepler = _orbit_des()
    iseg.orbit_des = orb
    assert iseg.orbit_des is not None
    f.write("orb.ntf")
    f2 = pynitf.NitfFile("orb.ntf")
    orb2 = f2.image_segment[0].orbit_des
    assert orb2.min_time == orb.min_time
    t = orb.min_time + 10.0
    assert distance(orb.position_cf(t), orb2.position_cf(t)) < 0.01
    assert distance(kepler.position_cf(t), orb2.position_cf(t)) < 0.1
    assert f2.image_segment[0].pos_csephb is not None
    assert f2.image_segment[0].att_csattb is not None


@require_pynitf
def test_orbit_des_shared_between_segments(isolated_dir):
    """Two image segments can use the same DES, which gets both display
    levels"""
    f = _file_with_image(2)
    orb, _ = _orbit_des()
    f.image_segment[0].orbit_des = orb
    f.image_segment[1].orbit_des = orb
    assert len(f.des_segment) == 2
    f.write("orb2.ntf")
    f2 = pynitf.NitfFile("orb2.ntf")
    assert f2.image_segment[0].pos_csephb is not None
    assert f2.image_segment[1].pos_csephb is not None
    assert len(f2.des_segment) == 2


@require_pynitf
def test_orbit_des_errors(isolated_dir):
    orb, _ = _orbit_des()
    # Image segment not in a file
    iseg = pynitf.NitfImageSegment(pynitf.NitfImageWriteNumpy(9, 10, np.uint8, idlvl=2))
    for prop in ("pos_csephb", "att_csattb", "camera_glas_gfm"):
        with pytest.raises(RuntimeError, match="nitf_file"):
            _ = getattr(iseg, prop)
    with pytest.raises(RuntimeError, match="NitfFile"):
        iseg.pos_csephb = orb.pos_csephb
    with pytest.raises(RuntimeError, match="NitfFile"):
        iseg.att_csattb = orb.att_csattb
    with pytest.raises(RuntimeError, match="NitfFile"):
        iseg.camera_glas_gfm = GlasGfmCamera(1, 10)
    # Two DESs for the same image segment
    f = _file_with_image()
    iseg = f.image_segment[0]
    iseg.pos_csephb = orb.pos_csephb
    orb2, _ = _orbit_des()
    iseg.pos_csephb = orb2.pos_csephb
    iseg.att_csattb = orb.att_csattb
    orb3, _ = _orbit_des()
    iseg.att_csattb = orb3.att_csattb
    with pytest.raises(RuntimeError, match="more than one"):
        _ = iseg.pos_csephb
    with pytest.raises(RuntimeError, match="more than one"):
        _ = iseg.att_csattb
    # Camera
    cam = GlasGfmCamera(1, 10)
    cam2 = GlasGfmCamera(1, 10)
    for c in (cam, cam2):
        c.focal_length = 1.0
        c.focal_length_time = orb.min_time
        c.field_alignment = np.zeros((10, 4))
    iseg.camera_glas_gfm = cam
    iseg.camera_glas_gfm = cam2
    with pytest.raises(RuntimeError, match="more than one"):
        _ = iseg.camera_glas_gfm


@require_pynitf
def test_find_des_by_uuid():
    f = pynitf.NitfFile()
    assert f.find_des_by_uuid("") is None
    assert f.find_des_by_uuid("not-there") is None
    orb, _ = _orbit_des()
    f2 = _file_with_image()
    f2.image_segment[0].orbit_des = orb
    d = f2.find_des_by_uuid(orb.pos_csephb.id)
    assert d is not None
    assert d.id == orb.pos_csephb.id


@require_pynitf
def test_pos_csepha_placeholder(isolated_dir):
    f = _file_with_image()
    assert f.image_segment[0].pos_csepha is None
    with pytest.raises(NotImplementedError):
        f.image_segment[0].pos_csepha = "x"


@require_pynitf
def test_des_handle_diff():
    orb, _ = _orbit_des()
    orb2, _ = _orbit_des()
    d1 = pynitf.DesCSEPHB()
    d1.pos_csephb = orb.pos_csephb
    d2 = pynitf.DesCSEPHB()
    d2.pos_csephb = orb2.pos_csephb
    assert d1.handle_diff(d2)
    t = orb.min_time + 5
    orb3 = OrbitDes(
        PosCsephb(
            KeplerOrbit(t, t + 20),
            t,
            t + 20.0,
            0.5,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_7,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        ),
        orb.att_csattb,
    )
    d3 = pynitf.DesCSEPHB()
    d3.pos_csephb = orb3.pos_csephb
    assert not d1.handle_diff(d3)
    a1 = pynitf.DesCSATTB()
    a1.att_csattb = orb.att_csattb
    a2 = pynitf.DesCSATTB()
    a2.att_csattb = orb2.att_csattb
    assert a1.handle_diff(a2)
    a3 = pynitf.DesCSATTB()
    a3.att_csattb = AttCsattb(KeplerOrbit(t, t + 20), t, t + 20.0, 1.0)
    assert not a1.handle_diff(a3)


@require_pynitf
def test_camera_pushbroom_round_trip(isolated_dir):
    """Pushbroom (line) camera round trip through a CSSFAB DES"""
    t = Time.parse_time("2003-01-01T11:11:00Z")
    slv = [ScLookVector(x, 1e-5 * x, 1.0) for x in np.linspace(-1e-3, 1e-3, 20)]
    cam = GlasGfmCamera.create_glas_from_sc_look_vector(
        slv,
        focal_length=0.5,
        focal_length_time=t,
        delta_sample_pair=1,
        band_wavelength=0.7,
    )
    des = pynitf.DesCSSFAB()
    des.camera = cam
    f = pynitf.NitfFile()
    f.des_segment.append(pynitf.NitfDesSegment(des))
    f.write("cam.ntf")
    cam2 = pynitf.NitfFile("cam.ntf").des_segment[0].des.camera
    assert cam2.number_line(0) == 1
    assert cam2.number_sample(0) == 20
    assert cam2.focal_length == pytest.approx(0.5)
    assert cam2.band_wavelength == pytest.approx(0.7, abs=1e-4)
    for smp in (0, 7, 19):
        lv1 = np.array(cam.sc_look_vector(FrameCoordinate(0, smp), 0).look_vector)
        lv2 = np.array(cam2.sc_look_vector(FrameCoordinate(0, smp), 0).look_vector)
        assert np.allclose(
            lv1 / np.linalg.norm(lv1), lv2 / np.linalg.norm(lv2), atol=1e-6
        )


@require_pynitf
def test_camera_image_segment_property(isolated_dir):
    f = _file_with_image()
    iseg = f.image_segment[0]
    assert iseg.camera_glas_gfm is None
    t = Time.parse_time("2003-01-01T11:11:00Z")
    slv = [ScLookVector(x, 0.0, 1.0) for x in np.linspace(-1e-3, 1e-3, 10)]
    cam = GlasGfmCamera.create_glas_from_sc_look_vector(
        slv, focal_length=0.5, focal_length_time=t, delta_sample_pair=1
    )
    iseg.camera_glas_gfm = cam
    f.write("cam2.ntf")
    f2 = pynitf.NitfFile("cam2.ntf")
    cam2 = f2.image_segment[0].camera_glas_gfm
    assert cam2.number_sample(0) == 10
    assert cam2.focal_length == pytest.approx(0.5)
