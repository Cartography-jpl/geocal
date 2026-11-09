import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

import geocal

# Multispectral is 4x4 averaged panchromatic. It has an offset relative to
# the pan: ms pixel (line, sample) is pan pixel (4 * line + 1.5 - OFF_LINE,
# 4 * sample + 1.5 - OFF_SAMPLE) (this is the center of the 4x4 block of
# pan pixels).
OFF_LINE = -3.0
OFF_SAMPLE = -2.0
NPAN = 256


def make_pan():
    orb = geocal.KeplerOrbit()
    tm = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        NPAN,
        2e-3,
        2e-3,
        2.85e3 / 4,
        geocal.FrameCoordinate(0, NPAN / 2),
    )
    tdelta = 7.5e-5 * 4
    tt = geocal.ConstantSpacingTimeTable(tm, tm + tdelta * NPAN, tdelta)
    ipi = geocal.Ipi(orb, cam, 0, tt.min_time, tt.max_time, tt)
    img = geocal.MemoryRasterImage(NPAN, NPAN, 0)
    return geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img)


def make_ms(pan):
    ms = geocal.ImageGroundConnectionCopy(
        geocal.AveragedImageGroundConnection(
            geocal.OffsetImageGroundConnection(pan, OFF_LINE, OFF_SAMPLE), 4, 4
        )
    )
    ms.image = None
    nms = NPAN // 4
    ms.image_multi_band = geocal.RasterImageMultiBandVariable(
        [geocal.MemoryRasterImage(nms, nms, 0) for _ in range(2)]
    )
    ms.title = "MS igc"
    return ms


@pytest.fixture
def pan_ms(isolated_dir):
    pan = make_pan()
    ms = make_ms(pan)
    # The "corrected" pan is shifted from the initial one
    pan_final = geocal.OffsetImageGroundConnection(pan, 1.5, 0.5)
    geocal.write_shelve("sqlite_shelf.db:pan_init", pan)
    geocal.write_shelve("sqlite_shelf.db:pan_final", pan_final)
    geocal.write_shelve("sqlite_shelf.db:ms", ms)
    # The original and final index are different. The first of the final
    # collection is something else that must not be used.
    decoy = geocal.OffsetImageGroundConnection(pan, 9.0, 9.0)
    geocal.write_shelve("sqlite_shelf.db:pan_init_col", geocal.IgcArray([pan, decoy]))
    geocal.write_shelve(
        "sqlite_shelf.db:pan_final_col", geocal.IgcArray([decoy, pan_final])
    )
    return pan, pan_final, ms


def check_ms_igc(msigc, pan_final, ms):
    """The final ms igc should match the final pan in the same way the
    initial ms matched the initial pan."""
    assert msigc.title == "MS igc"
    assert msigc.image_multi_band.number_band == 2
    assert msigc.image_multi_band.raster_image(0).number_line == NPAN // 4
    for ln, smp in ((0, 0), (10.5, 20.25), (63, 63), (30, 5)):
        pan_ic = geocal.ImageCoordinate(
            4 * ln + 1.5 - OFF_LINE, 4 * smp + 1.5 - OFF_SAMPLE
        )
        expect = pan_final.ground_coordinate(pan_ic)
        res = msigc.ground_coordinate(geocal.ImageCoordinate(ln, smp))
        assert geocal.distance(res, expect) < 1e-3
    # And this is not the same as the initial ms
    gc_ms = ms.ground_coordinate(geocal.ImageCoordinate(30, 30))
    gc_final = msigc.ground_coordinate(geocal.ImageCoordinate(30, 30))
    assert geocal.distance(gc_ms, gc_final) > 1.0


@require_serialize
def test_pan_to_ms_igc(pan_ms):
    _pan, pan_final, ms = pan_ms
    run_bin(
        "pan_to_ms_igc",
        "sqlite_shelf.db:pan_init",
        "sqlite_shelf.db:pan_final",
        "sqlite_shelf.db:ms",
        "sqlite_shelf.db:msigc",
    )
    check_ms_igc(geocal.read_shelve("sqlite_shelf.db:msigc"), pan_final, ms)


@require_serialize
def test_pan_to_ms_igc_collection(pan_ms):
    """Same as test_pan_to_ms_igc, but the pan igc are in collections, with
    different indices for the original and final."""
    _pan, pan_final, ms = pan_ms
    run_bin(
        "pan_to_ms_igc",
        "sqlite_shelf.db:pan_init_col",
        "0",
        "sqlite_shelf.db:pan_final_col",
        "1",
        "sqlite_shelf.db:ms",
        "sqlite_shelf.db:msigc",
    )
    check_ms_igc(geocal.read_shelve("sqlite_shelf.db:msigc"), pan_final, ms)
