import os
from pathlib import Path

import numpy as np
import numpy.testing as npt
import pytest
from fixtures.require_check import require_serialize, require_vicar, require_vicarb
from fixtures.vicar_func import vicarb_run

from geocal import (
    Geodetic,
    IbisFile,
    ImageCoordinate,
    SimpleDem,
    VicarFile,
    VicarRasterImage,
)

# Use the programs from the source tree, rather than relying on them being
# installed.
bin_dir = Path(__file__).parent.parent.parent / "bin"


@pytest.fixture
def rpcorrsmfwd_env(vicarb_env):
    os.environ["TAE_PATH"] = str(bin_dir) + ":" + os.environ["TAE_PATH"]


def _points(igc, ics):
    """Ground points (lon, lat, height) for the given image coordinates and
    heights, found from the RPC"""
    res = []
    for (line, samp), h in ics:
        gp = igc.ground_coordinate_dem(ImageCoordinate(line, samp), SimpleDem(h))
        res.append([gp.longitude, gp.latitude, gp.height_reference_surface])
    return np.array(res)


_ics = [((100.0, 200.0), 1000.0), ((1500.0, 700.0), 800.0), ((2800.0, 1300.0), 1200.0)]


def _make_ibis(pts):
    d = np.zeros((pts.shape[0], 8))
    d[:, 0:3] = pts
    d[:, 5] = 1
    IbisFile.create("t.ibis", d)


def _image(nl, ns):
    out = VicarRasterImage("rsm.img", "BYTE", nl, ns, 1)
    out.write(0, 0, np.zeros((nl, ns), dtype=np.uint8))
    return out


@require_vicarb
@require_vicar
@require_serialize
def test_rpcorrsmfwd_rsm(rpcorrsmfwd_env, igc_rpc, rsm):
    """File with a RSM. The result is the RSM line and sample, in 1 based
    coordinates, which should also agree with the RPC the RSM was fit to."""
    out = _image(igc_rpc.number_line, igc_rpc.number_sample)
    out.set_rsm(rsm, VicarFile.RSM_XML_FILE)
    out.close()
    pts = _points(igc_rpc, _ics)
    _make_ibis(pts)
    vicarb_run("rpcorrsmfwd (t.ibis,rsm.img) cols=(1,2,3,4,5)")
    res = np.array(IbisFile("t.ibis")[:, :])
    # Input columns unchanged
    npt.assert_allclose(res[:, 0:3], pts)
    for i, ((line, samp), h) in enumerate(_ics):
        ic, _ = rsm.image_coordinate(Geodetic(pts[i, 1], pts[i, 0], h))
        # Output is 1 based
        npt.assert_allclose(res[i, 3], ic.line + 1, atol=1e-4)
        npt.assert_allclose(res[i, 4], ic.sample + 1, atol=1e-4)
        # And agrees with the original data the RSM was fit to. This is
        # a fit, so only accurate to a fraction of a pixel.
        npt.assert_allclose(res[i, 3], line + 1, atol=0.1)
        npt.assert_allclose(res[i, 4], samp + 1, atol=0.1)
    # Columns not listed in cols aren't touched
    assert np.all(res[:, 5] == 1)
    assert np.all(res[:, 6:] == 0)


@require_vicarb
@require_vicar
def test_rpcorrsmfwd_rpc(rpcorrsmfwd_env, igc_rpc, rpc):
    """File with a RPC rather than RSM, and the columns for results are
    given in a different order. Here the expected result is the RPC
    forward calculation."""
    out = _image(igc_rpc.number_line, igc_rpc.number_sample)
    out.rpc = rpc
    out.close()
    pts = _points(igc_rpc, _ics)
    # Put the results in columns 7, 6 rather than the default order
    d = np.zeros((len(_ics), 8))
    d[:, 0:3] = pts
    IbisFile.create("t.ibis", d)
    vicarb_run("rpcorrsmfwd (t.ibis,rsm.img) cols=(1,2,3,7,6)")
    res = np.array(IbisFile("t.ibis")[:, :])
    for i, (_, h) in enumerate(_ics):
        # (The RPC inverse is only approximate, so compare to the forward
        # calculation rather than the line and sample we started with.)
        ic = rpc.image_coordinate(Geodetic(pts[i, 1], pts[i, 0], h))
        npt.assert_allclose(res[i, 6], ic.line + 1, atol=1e-3)
        npt.assert_allclose(res[i, 5], ic.sample + 1, atol=1e-3)
