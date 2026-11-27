import numpy as np
import numpy.testing as npt
import pandas as pd
import pytest
from fixtures.require_check import require_isis, require_pynitf

from geocal import (
    ImageCoordinate,
    IsisIgc,
    SubCamera,
    VicarRasterImage,
    copy_raster,
    distance,
    isis_to_igc,
    pds_to_isis,
    write_shelve,
)

# The tests marked manual need large ISIS cubes or PDS images that are only on
# a few machines (hard coded paths, /raid*, /bigdata). They are kept for when we
# pick up ISIS again, but don't run regularly. Use --run-manual to run them. They use the saved ISIS cubes
# (see the isis_cube fixture), --recreate-isis-test-data creates them from the PDS
# data instead.


def check_igc(
    fname,
    check_time=False,
    check_camera=False,
    check_isis=False,
    check_spice=False,
    check_glas_rsm=True,
    check_glas=False,
    check_create_nitf=False,
    band=None,
):
    """Compare a IGC with the same ISIS calculation. This tends to be
    common for different instruments, so collect the generic part of
    what we check here."""
    keyword = {}
    if band:
        keyword["band"] = band
    igc = isis_to_igc(fname, **keyword)
    igc_isis = IsisIgc(fname)
    # Check every 100th line time
    if check_time:
        for ln in range(0, igc.number_line, 100):
            ic = ImageCoordinate(ln, igc.number_sample / 2)
            if ln % 1000 == 0:
                print(f"Checking line {ln}")
            npt.assert_almost_equal(
                igc.pixel_time(ic).j2000, igc_isis.pixel_time(ic).j2000, decimal=6
            )

    if check_camera:
        cam = igc.ipi.camera
        if isinstance(cam, SubCamera):
            focal_length = cam.full_camera.focal_length
        else:
            focal_length = cam.focal_length
        if cam.number_line(0) == 1:
            gcam = igc_isis.glas_cam_model(focal_length)
        else:
            gcam = igc_isis.gfm_cam_model(focal_length, cam.number_line(0))
        write_shelve("cam.xml", cam)
        write_shelve("gcam.xml", gcam)
        # This shows we agree pretty well between the 2 cameras.
        t = gcam.compare_camera(cam, 0)
        print(f"Camera compare {t}")
        # GLAS doesn't really capture the line direction, so ignore this
        # in our comparison. But check for GFM
        if gcam.number_line(0) != 1:
            assert t[0] < 1e-2
        assert t[1] < 1e-2
    if check_isis:
        igc_match_isis = isis_to_igc(fname, match_isis=True, **keyword)
        dlist = []
        for ln in range(0, igc.number_line, 1000):
            if ln > 0:
                print(f"Looking at line {ln}. max dist: {max(dlist)}")
            for smp in range(0, igc.number_sample, 100):
                ic = ImageCoordinate(ln, smp)
                # print(ic)
                # Skip for now, doesn't work the WAC and NAC, which
                # is probably an issue. We'll want to come back to
                # this
                # assert distance(igc_match_isis.cf_look_vector_pos(ic),
                #                igc_isis.cf_look_vector_pos(ic)) < 10
                gc = igc_isis.ground_coordinate(ic)
                # We don't currently have no aberration working with
                # sc_look_vector in orbit, so IPI can't have aberration turned
                # off. So look at distance instead
                # ic2 = igc_match_isis.image_coordinate(gc)
                gc2 = igc_match_isis.ground_coordinate_approx_height(
                    ic, gc.height_reference_surface
                )
                dlist.append(distance(gc, gc2))
        print("ISIS diff")
        print(pd.DataFrame(dlist).describe())
    if check_spice:
        igc_spice = isis_to_igc(fname, spice_igc=True, **keyword)
        igc_match_isis = isis_to_igc(fname, match_isis=True, **keyword)
        d = []
        for ln in range(0, igc.number_line, 1000):
            for smp in range(0, igc.number_sample, 100):
                ic = ImageCoordinate(ln, smp)
                gc = igc_spice.ground_coordinate(ic)
                gc2 = igc_match_isis.ground_coordinate(ic)
                d.append(distance(gc, gc2))
                ic2 = igc.image_coordinate(gc)
                assert abs(ic.line - ic2.line) < 0.1
                assert abs(ic.sample - ic2.sample) < 0.1
        print("Difference ISIS vs SPICE")
        print(pd.DataFrame(d).describe())
    if check_glas_rsm or check_glas:
        if check_glas_rsm:
            igc_glas, rsm = isis_to_igc(fname, glas_gfm=True, rsm=True, **keyword)
            print(rsm)
        else:
            igc_glas = isis_to_igc(fname, glas_gfm=True, **keyword)
        pxdist = []
        res = igc.resolution_meter()
        for ln in range(0, igc.number_line, 1000):
            if ln > 0 and len(pxdist) > 0:
                print(f"Looking at line {ln}. {max(pxdist)}")
            for smp in range(0, igc.number_sample, 100):
                ic = ImageCoordinate(ln, smp)
                # We may have some locations seen multiple times on the
                # ground. So look at distance we get on the ground
                # from round tripping
                gc = igc_glas.ground_coordinate(ic)
                ic2 = igc.image_coordinate(gc)
                gc2 = igc_glas.ground_coordinate(ic2)
                pxdist.append(distance(gc, gc2) / res)
                gc = igc.ground_coordinate(ic)
                ic2 = igc_glas.image_coordinate(gc)
                gc2 = igc.ground_coordinate(ic2)
                pxdist.append(distance(gc, gc2) / res)
                if pxdist[-2] > 1 or pxdist[-1] > 1:
                    print(ic)
        print("GLAS diff")
        print(pd.DataFrame(pxdist).describe())
    if check_create_nitf:
        import pynitf

        igc_glas = isis_to_igc(fname, glas_gfm=True, **keyword)
        f = pynitf.NitfFile()
        img = pynitf.NitfImageWriteNumpy(9, 10, np.uint8, idlvl=2)
        for i in range(9):
            for j in range(10):
                img[0, i, j] = i * 10 + j
        f.image_segment.append(pynitf.NitfImageSegment(img))
        f.image_segment[0].create_glas_gfm(igc_glas)
        f.write("gfm_test.ntf")
        f2 = pynitf.NitfFile("gfm_test.ntf")
        print(f2.image_segment[0].glas_gfm)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_ctx_to_igc(isis_cube):
    fname = isis_cube("ctx.cub")
    check_igc(fname)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_hrsc_to_igc(mars_test_data, isolated_dir):
    # Note, this doesn't work yet. This is a placeholder for when we develop this.
    return
    if True:
        # While developing, skip import by using hard coded path
        fname = "/home/smyth/Local/geocal-repo/python/hrsc.cub"
    else:
        pds_to_isis(
            "/bigdata/tllogan30/isis/hrsc_testcase/pds_data/h5235_0000_nd2.img",
            "hrsc.cub",
        )
        fname = "hrsc.cub"
    check_igc(fname)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_ctx_sample_first_to_igc(isis_cube):
    """A case Tom had where the sample_first isn't 0"""
    fname = isis_cube("tom_problem.cub")
    check_igc(fname)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_hirise_to_igc(isis_cube):
    fname = isis_cube("hirise.cub")
    check_igc(fname)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
@require_pynitf
def test_lunar_wac_to_igc(isis_cube):
    fname = isis_cube("wac.cub")
    if False:
        igc = isis_to_igc(fname, band=3)
        write_shelve("igc.xml", igc)
    # Try writing raster data
    if False:
        igc = isis_to_igc(fname, band=3, radiance_scale=None)
        f = VicarRasterImage("wac.img", "DOUB", igc.number_line, igc.number_sample)
        copy_raster(igc.image, f, True, -1, igc.number_sample)
        return
    check_igc(
        fname,
        band=3,
        check_glas_rsm=False,
        check_time=False,
        check_camera=False,
        check_isis=True,
        check_spice=False,
        check_glas=True,
        check_create_nitf=True,
    )


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_lunar_nac_to_igc(isis_cube):
    lfname = isis_cube("lnac.cub")
    rfname = isis_cube("rnac.cub")
    for fname in (lfname, rfname):
        check_igc(
            fname,
            check_glas_rsm=False,
            check_time=False,
            check_camera=False,
            check_isis=True,
            check_spice=False,
            check_glas=False,
            check_create_nitf=False,
        )


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_lunar_nac_to_igc2(isis_cube):
    """Second NAC test were the sampling factor is 1 instead of 2"""
    lfname = isis_cube("lnac2.cub")
    for fname in (lfname,):
        check_igc(
            fname,
            check_glas_rsm=False,
            check_time=False,
            check_camera=False,
            check_isis=True,
            check_spice=False,
            check_glas=False,
            check_create_nitf=False,
        )
