# There is also a test in tie_point_collect_picmtch_test that exercises this
# function with tie points found by image matching. This test uses tie points
# computed from the ground truth (igc projection), so we can check the output
# image independently.
import subprocess

import numpy as np
import pytest
from fixtures.require_check import (
    require_vicar,
    require_vicar_gdalplugin,
    require_vicarb,
)

from geocal import (
    ImageCoordinate,
    TiePoint,
    TiePointCollection,
    VicarLiteRasterImage,
    read_shelve,
    warp_image,
)

# AFIDS's gtproj2 (used inside gtwarpxd) reads IbisColumn.data, which the
# GeoCal 2.0 wrapper doesn't have, so the VICAR run fails in this environment.
_gtproj2_xfail = pytest.mark.xfail(
    reason="AFIDS gtproj2 uses IbisColumn.data, not available in GeoCal 2.0",
    strict=False,
)


def _projected_input(stereo_dir):
    """gtwarpxd needs map projected input, so use the surface projected
    version of the first stereo image (converted to VICAR)."""
    subprocess.check_call(
        [
            "gdal_translate",
            "-q",
            "-of",
            "VICAR",
            str(stereo_dir / "10MAY21-1_projected.tif"),
            "proj1.img",
        ]
    )
    return VicarLiteRasterImage("proj1.img")


def _tpcol(inp, ref):
    """Tie points on a grid of the reference image, with image coordinates
    in the input image from its map info (the 'truth')."""
    tpcol = TiePointCollection()
    n = 0
    for line in range(60, ref.number_line - 40, 80):
        for samp in range(60, ref.number_sample - 40, 80):
            gp = ref.ground_coordinate(ImageCoordinate(line, samp))
            tp = TiePoint(1)
            tp.id = n
            n += 1
            tp.ground_location = gp.convert_to_cf()
            tp.is_gcp = True
            tp.image_coordinate(0, inp.coordinate(gp), 0.1, 0.1)
            tpcol.append(tp)
    return tpcol


# While gtproj2 is broken (see _gtproj2_xfail) the output is constant, so
# corrcoef divides by a zero standard deviation.
@pytest.mark.filterwarnings("ignore:invalid value encountered in divide:RuntimeWarning")
@_gtproj2_xfail
@require_vicarb
@require_vicar_gdalplugin
@require_vicar
def test_warp_image(isolated_dir, stereo_unit_test_data):
    d = stereo_unit_test_data
    inp = _projected_input(d)
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(inp, ref)
    assert len(tpcol) > 20
    warp_image(
        "proj1.img",
        "warped.img",
        str(d / "aoi.img"),
        tpcol,
        nah=20,
        nav=20,
        tpgrid_out="grid.xml",
        interp="bilin",
        log_file="warp.log",
        run_dir_name="warp_run",
    )
    out = VicarLiteRasterImage("warped.img")
    assert out.number_line == ref.number_line
    assert out.number_sample == ref.number_sample
    got = []
    expect = []
    for line in range(150, ref.number_line - 150, 41):
        for samp in range(150, ref.number_sample - 150, 41):
            gp = ref.ground_coordinate(ImageCoordinate(line, samp))
            expect.append(inp.interpolate(inp.coordinate(gp)))
            got.append(float(out.read(line, samp, 1, 1)[0, 0]))
    assert len(got) > 50
    # The tie points are exact, so the warp should reproduce the input image
    # at the same ground location, apart from interpolation differences.
    got = np.array(got)
    expect = np.array(expect)
    assert np.corrcoef(got, expect)[0, 1] > 0.95
    assert np.mean(np.abs(got - expect)) < 0.1 * np.std(expect)
    # Grid output is a tie point collection
    grid = read_shelve("grid.xml")
    assert len(grid) > 0


@_gtproj2_xfail
@require_vicarb
@require_vicar_gdalplugin
@require_vicar
def test_warp_image_polyfit(isolated_dir, stereo_unit_test_data):
    d = stereo_unit_test_data
    inp = _projected_input(d)
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(inp, ref)
    warp_image(
        "proj1.img",
        "warped2.img",
        str(d / "aoi.img"),
        tpcol,
        nah=10,
        nav=10,
        polyfit="quad",
        interp="noin",
    )
    out = VicarLiteRasterImage("warped2.img")
    assert out.number_line == ref.number_line
    assert out.number_sample == ref.number_sample
    # Not all zero
    assert out.read_all().max() > 0


class _FakeInput:
    """Stand in for a map projected input image, we only need coordinate"""

    def __init__(self, ref):
        self.ref = ref

    def coordinate(self, gp):
        # Shift by a known offset from the reference image coordinates
        ic = self.ref.coordinate(gp)
        return ImageCoordinate(ic.line + 7.0, ic.sample - 3.0)


@require_vicar
def test_warp_setup_without_running(isolated_dir, stereo_unit_test_data, monkeypatch):
    """Check the command and distortion table that we hand to gtwarpxd, without
    actually running VICAR."""
    from geocal import IbisFile, VicarImageCoordinate
    from geocal.vicar_interface import VicarInterface

    d = stereo_unit_test_data
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(_FakeInput(ref), ref)
    # A tiepoint missing in the image we are warping isn't included
    tpcol[2].image_coordinate(0, None)

    captured = {}

    def fake_run(self):
        # Run in the directory vicar_run would use, so distort.ibis ends up
        # somewhere we can look at it
        self.pre_run()
        captured["cmd"] = self.cmd
        captured["obj"] = self

    monkeypatch.setattr(VicarInterface, "vicar_run", fake_run)
    warp_image(
        "in.img",
        "out.img",
        str(d / "aoi.img"),
        tpcol,
        nah=30,
        nav=40,
        polyfit="linear",
        interp="cubcon",
        run_dir_name="rundir",
        quiet=False,
    )
    cmd = captured["cmd"]
    assert 'let img_in="in.img"' in cmd
    assert 'let ref_img="aoi.img"' in cmd
    assert 'let img_out="out.img"' in cmd
    assert "let nah=30" in cmd
    assert "let nav=40" in cmd
    assert 'let polyfit="linear"' in cmd
    assert 'let interp="cubcon"' in cmd
    assert "gtwarpxd" in cmd
    w = captured["obj"]
    assert w.print_output
    assert w.keep_run_dir
    assert w.tpgrid_out is None
    f = IbisFile("distort.ibis")
    assert f.shape == (len(tpcol) - 1, 4)
    # Columns: reference line, sample, then input line, sample, VICAR
    # one based coordinates
    ids = [tp.id for tp in tpcol if tp.id != 2]
    for row, tid in enumerate(ids):
        tp = tpcol[tid]
        ic_ref = VicarImageCoordinate(ref.coordinate(tp.ground_location))
        ic_in = VicarImageCoordinate(tp.image_coordinate(0))
        assert f[row, 0] == pytest.approx(ic_ref.line)
        assert f[row, 1] == pytest.approx(ic_ref.sample)
        assert f[row, 2] == pytest.approx(ic_in.line)
        assert f[row, 3] == pytest.approx(ic_in.sample)
        # Input is offset by (7, -3) from the reference in this setup
        assert f[row, 2] - f[row, 0] == pytest.approx(7.0)
        assert f[row, 3] - f[row, 1] == pytest.approx(-3.0)


@require_vicar
def test_warp_defaults(isolated_dir, stereo_unit_test_data, monkeypatch):
    from geocal.vicar_interface import VicarInterface

    d = stereo_unit_test_data
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(_FakeInput(ref), ref)
    cmds = []
    monkeypatch.setattr(VicarInterface, "vicar_run", lambda self: cmds.append(self))
    warp_image("in.img", "out.img", str(d / "aoi.img"), tpcol, tpgrid_out="g.xml")
    w = cmds[0]
    assert 'let polyfit=""' in w.cmd
    assert 'let interp="bilin"' in w.cmd
    assert "let nah=100" in w.cmd
    assert not w.print_output
    assert w.tpgrid_out is not None
    assert w.tpgrid_out.name == "g.xml"
    assert w.log_file is None
    assert w.run_dir_name is None
