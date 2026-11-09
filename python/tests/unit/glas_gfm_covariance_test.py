try:
    import pynitf
except ImportError:
    pass

import numpy as np
import pytest
from fixtures.require_check import require_pynitf

from geocal import (
    GlasGfmCoreSet,
    GlasGfmCoreSetList,
    GlasGfmCovariance,
    GlasGfmGroup,
    GlasGfmGroupList,
    GlasGfmSpdcf,
    GlasGfmSpdcfComposite,
    GlasGfmSpdcfCsm,
    GlasGfmSpdcfDampedCosine,
    GlasGfmSpdcfList,
    GlasGfmSpdcfPiecwiseLinear,
    Time,
)

if False:
    pynitf.nitf_field.DEBUG = True
    pynitf.nitf_des.DEBUG = True


@require_pynitf
def test_rip_glas_covariance(nitf_sample_rip):
    """Test reading the covariance part of the NITF RIP sample"""
    f = pynitf.NitfFile(nitf_sample_rip)
    # Index for the image segment that has GLAS data.
    iseg_index = 1
    iseg = f.image_segment[iseg_index]
    d = iseg.glas_gfm.find_one_des("CSCSDB")
    print(d)
    print(GlasGfmCovariance.read_des(d))


@require_pynitf
def test_create_cov():
    cov = GlasGfmCovariance()
    cov.cov_version_date = "20211019"
    cov.core_set.append(
        GlasGfmCoreSet(GlasGfmCoreSet.ORBITAL_FRAME, GlasGfmCoreSet.SENSOR_FRAME)
    )
    glist = cov.core_set[0].sensor_error_parameter_group
    cov_m = np.array([[1, 0, 0], [0, 2, 0], [0, 0, 3]])
    post_cov_m = np.array([[5, 0, 0], [0, 6, 0], [0, 0, 7]])
    glist.append(
        GlasGfmGroup(
            corr_ref_t=Time.parse_time("2021-10-19T12:00:00Z"),
            adjustable_parameter=[1, 2, 3],
            errcov_c1=cov_m,
            sr_spdcf_id=1,
            post_sub_alloc=True,
            post_start_t=Time.parse_time("2021-10-19T12:01:00Z"),
            post_delta=10.0,
            num_post=3,
            post_interp=GlasGfmGroup.POST_INTERP_LINEAR,
            errcov_c2=post_cov_m,
            post_sr_spdcf_id=2,
        )
    )
    unmodeled_cov = np.empty((2, 3, 2, 2))
    unmodeled_cov[0, 0, :, :] = np.array([[1, 2], [2, 3]])
    unmodeled_cov[0, 1, :, :] = np.array([[1, 2], [2, 3]])
    unmodeled_cov[0, 2, :, :] = np.array([[1, 2], [2, 3]])
    unmodeled_cov[1, 0, :, :] = np.array([[1, 2], [2, 3]])
    unmodeled_cov[1, 1, :, :] = np.array([[1, 2], [2, 3]])
    unmodeled_cov[1, 2, :, :] = np.array([[1, 2], [2, 3]])
    cov.unmodeled_error.cov = unmodeled_cov
    cov.unmodeled_error.line_spdcf_id = 3
    cov.unmodeled_error.sample_spdcf_id = 4

    # SPDCFs
    cov.spdcf.append(GlasGfmSpdcfCsm(1.0, 2.0, 3.0, 4.0, id_number=1))
    cov.spdcf.append(GlasGfmSpdcfPiecwiseLinear([1.0, 0.5], [0, 10.0], id_number=2))
    cov.spdcf.append(GlasGfmSpdcfDampedCosine(0.5, 10.0, 5, id_number=3))
    cov.spdcf.append(
        GlasGfmSpdcfComposite(
            [
                GlasGfmSpdcfCsm(1.0, 2.0, 3.0, 4.0, weight=0.5),
                GlasGfmSpdcfPiecwiseLinear([1.0, 0.5], [0, 10.0], weight=0.25),
                GlasGfmSpdcfDampedCosine(0.5, 10.0, 5, weight=0.25),
            ],
            id_number=4,
        )
    )
    print(cov)
    d = cov.create_des()
    cov2 = GlasGfmCovariance.read_des(d)
    print(cov2)
    print(d)


@require_pynitf
def test_spdcf_list():
    lis = GlasGfmSpdcfList()
    lis.append(GlasGfmSpdcfCsm(1.0, 2.0, 3.0, 4.0, id_number=1))
    lis.append(GlasGfmSpdcfPiecwiseLinear([1.0, 0.5], [0, 10.0], id_number=2))
    lis.append(GlasGfmSpdcfDampedCosine(0.5, 10.0, 5, id_number=3))
    lis.append(
        GlasGfmSpdcfComposite(
            [
                GlasGfmSpdcfCsm(1.0, 2.0, 3.0, 4.0, weight=0.5),
                GlasGfmSpdcfPiecwiseLinear([1.0, 0.5], [0, 10.0], weight=0.25),
                GlasGfmSpdcfDampedCosine(0.5, 10.0, 5, weight=0.25),
            ],
            id_number=4,
        )
    )
    d_write = pynitf.DesCSCSDB()
    lis.write_des(d_write)
    print(d_write)
    lis2 = GlasGfmSpdcfList.read_des(d_write)
    print(lis2)


@require_pynitf
def test_per_post_cov():
    """Round trip of a group that has a separate covariance for each post
    (errcov_c2 num_post x num_adj_parm x num_adj_parm), rather than one
    common covariance for all the posts."""
    cov = GlasGfmCovariance()
    cov.cov_version_date = "20211019"
    cov.core_set.append(
        GlasGfmCoreSet(GlasGfmCoreSet.ORBITAL_FRAME, GlasGfmCoreSet.SENSOR_FRAME)
    )
    post_cov_m = np.zeros((3, 3, 3))
    for k in range(3):
        post_cov_m[k, :, :] = np.diag([5.0 + k, 6, 7])
    cov.core_set[0].sensor_error_parameter_group.append(
        GlasGfmGroup(
            corr_ref_t=Time.parse_time("2021-10-19T12:00:00Z"),
            adjustable_parameter=[1, 2, 3],
            errcov_c1=np.diag([1.0, 2, 3]),
            post_sub_alloc=True,
            post_start_t=Time.parse_time("2021-10-19T12:01:00Z"),
            post_delta=10.0,
            num_post=3,
            errcov_c2=post_cov_m,
        )
    )
    cov2 = GlasGfmCovariance.read_des(cov.create_des())
    g = cov2.core_set[0].sensor_error_parameter_group[0]
    assert g.errcov_c2.shape == (3, 3, 3)
    np.testing.assert_allclose(g.errcov_c2, post_cov_m)


def _simple_cov(**group_kwargs):
    cov = GlasGfmCovariance()
    cov.cov_version_date = "20211019"
    cov.core_set.append(
        GlasGfmCoreSet(GlasGfmCoreSet.ORBITAL_FRAME, GlasGfmCoreSet.SENSOR_FRAME)
    )
    kw = {
        "corr_ref_t": Time.parse_time("2021-10-19T12:00:00Z"),
        "adjustable_parameter": [1, 2, 3],
        "errcov_c1": np.diag([1.0, 2, 3]),
    }
    kw.update(group_kwargs)
    cov.core_set[0].sensor_error_parameter_group.append(GlasGfmGroup(**kw))
    return cov


@require_pynitf
def test_cov_round_trip_values():
    """Values survive a write and read of the DES."""
    cov = _simple_cov(
        sr_spdcf_id=1,
        post_sub_alloc=True,
        post_start_t=Time.parse_time("2021-10-19T12:01:00Z"),
        post_delta=10.0,
        num_post=3,
        post_interp=GlasGfmGroup.POST_INTERP_LINEAR,
        errcov_c2=np.diag([5.0, 6, 7]),
        post_sr_spdcf_id=2,
        post_corr_only=False,
    )
    cov.spdcf.append(GlasGfmSpdcfCsm(1.0, 2.0, 3.0, 4.0, id_number=1))
    cov.spdcf.append(GlasGfmSpdcfDampedCosine(0.5, 10.0, 5, id_number=2))
    cov2 = GlasGfmCovariance.read_des(cov.create_des())
    assert cov2.cov_version_date == "20211019"
    cs = cov2.core_set[0]
    assert cs.ref_frame_position == GlasGfmCoreSet.ORBITAL_FRAME
    assert cs.ref_frame_attitude == GlasGfmCoreSet.SENSOR_FRAME
    g = cs.sensor_error_parameter_group[0]
    assert list(g.adjustable_parameter) == [1, 2, 3]
    np.testing.assert_allclose(g.errcov_c1, np.diag([1.0, 2, 3]))
    np.testing.assert_allclose(g.errcov_c2, np.diag([5.0, 6, 7]))
    assert g.sr_spdcf_id == 1
    assert g.post_sr_spdcf_id == 2
    assert g.num_post == 3
    assert g.post_delta == pytest.approx(10.0)
    assert g.post_interp == GlasGfmGroup.POST_INTERP_LINEAR
    assert not g.post_corr_only
    assert abs(g.post_start_t - Time.parse_time("2021-10-19T12:01:00Z")) < 1e-6
    assert abs(g.corr_ref_t - Time.parse_time("2021-10-19T12:00:00Z")) < 1e-6
    assert len(cov2.spdcf) == 2
    assert isinstance(cov2.spdcf[0], GlasGfmSpdcfCsm)
    assert isinstance(cov2.spdcf[1], GlasGfmSpdcfDampedCosine)
    assert cov2.spdcf[1].id_number == 2


@require_pynitf
def test_cov_str_variants():
    # No SPDCFs, nearest neighbor interpolation
    cov = _simple_cov(
        post_sub_alloc=True,
        post_start_t=Time.parse_time("2021-10-19T12:01:00Z"),
        post_delta=10.0,
        num_post=3,
        errcov_c2=np.diag([5.0, 6, 7]),
    )
    txt = str(cov)
    assert "No Sensor type SPDCF" in txt
    assert "No Post Sensor type SPDCF" in txt
    assert "Post interpolation: Nearest Neighbor" in txt
    assert "Empty GlasGfmSpdcfList" in txt
    g = cov.core_set[0].sensor_error_parameter_group[0]
    g.post_interp = 99
    assert "Unknown type 99" in str(cov)
    g.post_interp = GlasGfmGroup.POST_INTERP_LINEAR
    g.sr_spdcf_id = 4
    g.post_sr_spdcf_id = 5
    txt = str(cov)
    assert "Post interpolation: Linear" in txt
    assert "Sensor type SPDCF id: 4" in txt
    assert "Post Sensor type SPDCF id: 5" in txt
    cs = cov.core_set[0]
    assert "ORBITAL_FRAME" in str(cs)
    assert "SENSOR_FRAME" in str(cs)
    for frame, name in [
        (GlasGfmCoreSet.ECF, "ECF"),
        (GlasGfmCoreSet.TARGET_CENTERED_EARTH_FIXED, "TARGET_CENTERED_EARTH_FIXED"),
        (GlasGfmCoreSet.ECI, "ECI"),
        (GlasGfmCoreSet.SENSOR_CENTERED_EARTH_FIXED, "SENSOR_CENTERED_EARTH_FIXED"),
        (77, "Unknown, ID=77"),
    ]:
        assert name in cs._frame_id_to_name(frame)
    assert "Empty GlasGfmGroupList" in str(GlasGfmGroupList())
    assert "Empty GlasGfmCoreSetList" in str(GlasGfmCoreSetList())


@require_pynitf
def test_cov_write_errors():
    # Post allocation without covariance
    cov = _simple_cov(
        post_sub_alloc=True,
        post_start_t=Time.parse_time("2021-10-19T12:01:00Z"),
        post_delta=10.0,
        num_post=3,
    )
    with pytest.raises(RuntimeError, match="Need errcov_c2"):
        cov.create_des()
    # Wrong shape for per post covariance
    g = cov.core_set[0].sensor_error_parameter_group[0]
    g.errcov_c2 = np.zeros((2, 3, 3))
    with pytest.raises(RuntimeError, match="first dim of num_post"):
        cov.create_des()
    g.errcov_c2 = np.zeros(3)
    with pytest.raises(RuntimeError, match="first dim of num_post"):
        cov.create_des()
    # Covariance doesn't match the number of adjustable parameters
    cov = _simple_cov(errcov_c1=np.diag([1.0, 2]))
    with pytest.raises(RuntimeError, match="Matrix needs to be"):
        cov.create_des()


@require_pynitf
def test_unsupported_sections_warn():
    """Pieces of the DES we don't handle give a warning when read"""
    cov = _simple_cov()
    d = cov.create_des()
    d.io_cal_ap = 1
    with pytest.warns(UserWarning, match="IO section"):
        GlasGfmCovariance.read_des(d)
    d = cov.create_des()
    d.direct_covariance_flag = 1
    with pytest.warns(UserWarning, match="Direct Covariance"):
        GlasGfmCovariance.read_des(d)
    d = cov.create_des()
    d.ts_cal_ap = 1
    with pytest.warns(UserWarning, match="TS section"):
        GlasGfmCovariance.read_des(d)
    for flag in ("basic_pf_flag", "basic_pl_flag"):
        d = cov.create_des()
        getattr(d, flag)[0, 0] = 1
        with pytest.warns(UserWarning, match="section of group"):
            GlasGfmCovariance.read_des(d)


def test_spdcf_base_class():
    s = GlasGfmSpdcf()
    assert s.number_constituent_spdcf() == 1
    assert str(s) == "GlasGfmSpdcf"
    with pytest.raises(NotImplementedError):
        s.scalar_value(1.0)
    with pytest.raises(NotImplementedError):
        s._write_des(None, 0)
    assert "Empty GlasGfmSpdcfList" in str(GlasGfmSpdcfList())


@require_pynitf
def test_empty_spdcf_list_writes_flag_off():
    d = pynitf.DesCSCSDB()
    GlasGfmSpdcfList().write_des(d)
    assert d.spdcf_flag == 0
    assert len(GlasGfmSpdcfList.read_des(d)) == 0


@require_pynitf
def test_image_segment_covariance(isolated_dir):
    """Attach covariance to image segments of a NITF file, round trip, and
    search for it by display level"""
    cov = _simple_cov()
    f = pynitf.NitfFile()
    for lvl in (1, 2):
        img = pynitf.NitfImageWriteNumpy(4, 4, np.uint8, idlvl=lvl)
        f.image_segment.append(pynitf.NitfImageSegment(img))
    # Not in a file
    lone = pynitf.NitfImageSegment(pynitf.NitfImageWriteNumpy(4, 4, np.uint8))
    with pytest.raises(RuntimeError, match="nitf_file"):
        _ = lone.glas_gfm_covariance
    with pytest.raises(RuntimeError, match="add NitfImageSegment to a NitfFile"):
        lone.glas_gfm_covariance = cov
    # No covariance yet
    assert f.image_segment[0].glas_gfm_covariance is None
    f.image_segment[0].glas_gfm_covariance = cov
    f.write("cov.ntf")
    f2 = pynitf.NitfFile("cov.ntf")
    c2 = f2.image_segment[0].glas_gfm_covariance
    assert c2 is not None
    g = c2.core_set[0].sensor_error_parameter_group[0]
    np.testing.assert_allclose(g.errcov_c1, np.diag([1.0, 2, 3]))
    # Second segment isn't covered by the DES
    assert f2.image_segment[1].glas_gfm_covariance is None
    # A second covariance for the same segment is ambiguous
    f2.image_segment[0].glas_gfm_covariance = _simple_cov()
    with pytest.raises(RuntimeError, match="more than one"):
        _ = f2.image_segment[0].glas_gfm_covariance
