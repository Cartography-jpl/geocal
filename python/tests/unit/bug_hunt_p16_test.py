# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P16 batch A: the
# regressions found by the P16 end checks (E1 to E7) and the rows of
# claude_notes/bug_hunt_p16_seen_not_fixed.md that show in python.
import pickle

import numpy as np
import pytest
from fixtures.require_check import require_osgeo, require_vicar

import geocal
from geocal import (
    ImageCoordinate,
    read_shelve,
)


@require_osgeo
@pytest.mark.parametrize("name", ["IgcRollingShutter", "IpiImageGroundConnection"])
def test_e1_footprint_geometry_time_table(unit_test_data, name):
    """E1: footprint_geometry asks for the outer corners (-0.5 and
    number - 0.5, finding 174). Connections with a time table refused line
    -0.5 (the rolling shutter time table started at line 0; the Ipi golden
    object's orbit starts at line 0's time) and the footprint raised."""
    igc = read_shelve(str(unit_test_data / "golden" / "cxx" / f"{name}.xml"))
    g = igc.footprint_geometry()
    assert g.GetGeometryName() == "POLYGON"
    assert g.GetArea() > 0


def test_e1_rolling_shutter_time_table_outer_half_pixel():
    """E1: the rolling shutter time table takes one line beyond each end, as
    the other time tables do (it refused lines before 0)."""
    t0 = geocal.Time.parse_time("2020-01-01T00:00:00Z")
    tt = geocal.RollingShutterConstantTimeTable(t0, t0 + 10 * 0.1, 0.1)
    t, f = tt.time(ImageCoordinate(-0.5, 3))
    assert t - t0 == pytest.approx(-0.05)
    assert f.line == pytest.approx(-0.5)
    t, f = tt.time(ImageCoordinate(10.5, 3))
    assert t - t0 == pytest.approx(1.05)
    with pytest.raises(RuntimeError):
        tt.time(ImageCoordinate(-1.5, 3))


# --- S1: MemoryMultiBand keeps real values ---


def test_s1_memory_multi_band_real():
    bands = []
    for b in range(2):
        m = geocal.MemoryRasterImageFloat(3, 4)
        m.write(0, 0, np.full((3, 4), 1.25 + b))
        bands.append(m)
    mb = geocal.MemoryMultiBand(geocal.RasterImageMultiBandVariable(bands))
    assert mb.is_real
    assert mb.data.dtype == np.float64
    assert mb.data[1, 2, 3] == pytest.approx(2.25)
    ib = geocal.MemoryMultiBand(
        geocal.RasterImageMultiBandVariable([geocal.MemoryRasterImage(3, 4, 7)])
    )
    assert not ib.is_real
    assert ib.data.dtype == np.int32
    assert ib.data_double.dtype == np.float64


# --- S27: the Vector_* classes pickle ---


@pytest.mark.parametrize(
    "mk",
    [
        lambda: geocal.Vector_ImageCoordinate(
            [ImageCoordinate(1, 2), ImageCoordinate(3, 4)]
        ),
        lambda: geocal.Vector_GroundCoordinate(
            [geocal.Geodetic(10, 20), geocal.Geodetic(11, 21, 5)]
        ),
        lambda: geocal.Vector_RasterImage([geocal.MemoryRasterImage(2, 3, 4)]),
        lambda: geocal.vector_auto_derivative([geocal.AutoDerivativeDouble(1.5)]),
    ],
)
def test_s27_vector_pickle(mk):
    v = mk()
    v2 = pickle.loads(pickle.dumps(v))
    assert type(v2) is type(v)
    assert len(v2) == len(v)
    assert str(v2[0]) == str(v[0])


# --- S33: a short GEOTIFF tag label names the tag and the file ---


@require_vicar
def test_s33_vicar_short_tag(isolated_dir):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
    vf = geocal.VicarFile("short.img", 10, 10, "BYTE")
    vf.map_info = mi
    vf.close()
    vf = geocal.VicarFile("short.img", geocal.VicarFile.UPDATE)
    vf.label_set("MODELPIXELSCALETAG", "(0.02,0.02)", "GEOTIFF")
    vf.close()
    # VicarFile.map_info reports a bad map as no map; the conversion itself
    # says why
    with pytest.raises(RuntimeError, match="MODELPIXELSCALETAG.*short.img"):
        geocal.VicarOgr().vicar_to_gtiff(geocal.VicarFile("short.img"), "short.tif")


# --- S43: no debug prints in the python bad pixel detection ---


def test_s43_bad_pixel_detection_quiet(capsys):
    img = np.random.default_rng(1).random((40, 50))
    det = geocal.LinearGradientBadPixelDetection()
    det._bad_pixel_detection_python(img)
    assert capsys.readouterr().out == ""
