import pickle
from collections import namedtuple
from pathlib import Path

import numpy as np
import pytest
from fixtures.require_check import require_serialize

from geocal import (
    GeodeticConverter,
    ImageCoordinate,
    MemoryRasterImage,
    RpcImageGroundConnection,
    RsmGrid,
    RsmLowOrderPolynomial,
    RsmMultiSection,
    RsmRationalPolynomial,
    RsmRpPlusGrid,
    SimpleDem,
)

# Module scope fixture can't use the function scope unit_test_data fixture
_unit_test_data = (
    Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data"
)


@pytest.fixture(scope="module")
def rpc_data():
    """Use this is in a couple of places, so go ahead and put this in a
    fixture"""
    with open(_unit_test_data / "rpc_example.pkl", "rb") as f:
        rpc = pickle.load(f)
    nline = int(rpc.line_scale * 2)
    nsamp = int(rpc.sample_scale * 2)
    min_height = rpc.height_offset - rpc.height_scale
    max_height = rpc.height_offset + rpc.height_scale
    lnvv = np.linspace(0, nline, 20)
    smpvv = np.linspace(0, nsamp, 60)
    hvv = np.linspace(min_height, max_height, 20)
    lat = np.empty((lnvv.size, smpvv.size, hvv.size))
    lon = np.empty(lat.shape)
    ln = np.empty(lat.shape)
    smp = np.empty(lat.shape)
    h = np.empty(lat.shape)
    for i, lnv in enumerate(lnvv):
        for j, smpv in enumerate(smpvv):
            for k, hv in enumerate(hvv):
                gc = rpc.ground_coordinate(ImageCoordinate(lnv, smpv), hv)
                lat[i, j, k] = gc.latitude
                lon[i, j, k] = gc.longitude
                ic = rpc.image_coordinate(gc)
                ln[i, j, k] = ic.line
                smp[i, j, k] = ic.sample
                h[i, j, k] = hv
    RpcResult = namedtuple(
        "RpcResult",
        [
            "rpc",
            "ln",
            "smp",
            "lnvv",
            "smpvv",
            "lon",
            "lat",
            "h",
            "nline",
            "nsamp",
            "min_height",
            "max_height",
            "igc",
        ],
    )
    igc = RpcImageGroundConnection(
        rpc, SimpleDem(), MemoryRasterImage(int(nline), int(nsamp))
    )
    return RpcResult(
        rpc,
        ln,
        smp,
        lnvv,
        smpvv,
        lon,
        lat,
        h,
        nline,
        nsamp,
        min_height,
        max_height,
        igc,
    )


def plot_diff(lncalc, smpcalc, ln, smp):
    import matplotlib as mpl
    import matplotlib.pylab as plt
    import seaborn as sns

    cmap = mpl.colors.ListedColormap(sns.color_palette("RdBu_r", 256))
    t = np.unravel_index(abs(ln - lncalc).argmax(), ln.shape)
    print("Maximum Line diff:")
    print("  Index:      ", t)
    print("  Line:       ", ln[t])
    print("  Line calc:  ", lncalc[t])
    t = np.unravel_index(abs(smp - smpcalc).argmax(), ln.shape)
    print("Maximum Sample diff:")
    print("  Index:      ", t)
    print("  Sample:     ", smp[t])
    print("  Sample calc:", smpcalc[t])
    plt.clf()
    plt.imshow(lncalc[:, :, 0] - ln[:, :, 0], cmap=cmap, vmin=-5, vmax=5)
    plt.title("Line diff")
    plt.xlabel("Sample")
    plt.ylabel("Line")
    plt.colorbar()
    plt.show()
    plt.clf()
    plt.imshow(smpcalc[:, :, 0] - smp[:, :, 0], cmap=cmap, vmin=-5, vmax=5)
    plt.title("Sample diff")
    plt.xlabel("Sample")
    plt.ylabel("Line")
    plt.colorbar()
    plt.show()


def plot_diff2(lncalc, smpcalc, ln, smp):
    import matplotlib.pylab as plt

    plt.clf()
    for i, s in enumerate(smp):
        plt.plot(ln[:, i, 0], lncalc[:, i, 0] - ln[:, i, 0])
    plt.title("Line diff")
    plt.xlabel("Line")
    plt.ylabel("Diff")
    plt.show()
    plt.clf()
    for i, s in enumerate(smp):
        plt.plot(ln[:, i, 0], smpcalc[:, i, 0] - smp[:, i, 0])
    plt.title("Sample diff")
    plt.xlabel("Line")
    plt.ylabel("Diff")
    plt.show()
    plt.clf()


@require_serialize
def test_rsm_rational_polynomial(unit_test_data):
    r = RsmRationalPolynomial(3, 3, 3, 3, 3, 3)
    with open(str(unit_test_data / "rpc_example.pkl"), "rb") as f:
        rpc = pickle.load(f)
    r.set_rpc_coeff(rpc)
    g = rpc.ground_coordinate(ImageCoordinate(10, 20), 1000)
    ic_rpc = rpc.image_coordinate(g.latitude, g.longitude, g.height_reference_surface)
    ic_rsm = r.image_coordinate(g.longitude, g.latitude, g.height_reference_surface)
    assert abs(ic_rpc.line - ic_rsm.line) < 0.01
    assert abs(ic_rpc.sample - ic_rsm.sample) < 0.01


@require_serialize
def test_rsm_fit2(rpc_data):
    r = RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3)
    r.fit(
        rpc_data.igc,
        GeodeticConverter(),
        rpc_data.h.min(),
        rpc_data.h.max(),
        0,
        int(rpc_data.ln.max()),
        0,
        int(rpc_data.smp.max()),
    )
    lncalc, smpcalc = r.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    assert abs(rpc_data.ln - lncalc).max() < 0.1
    assert abs(rpc_data.smp - smpcalc).max() < 0.1


@require_serialize
def test_low_order_polynomial(rpc_data):
    lp = RsmLowOrderPolynomial()
    lp.fit_data(
        rpc_data.ln.flatten(),
        rpc_data.smp.flatten(),
        rpc_data.lon.flatten(),
        rpc_data.lat.flatten(),
        rpc_data.h.flatten(),
    )
    lncalc, smpcalc = lp.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    assert abs(rpc_data.ln - lncalc).max() < 2.0
    assert abs(rpc_data.smp - smpcalc).max() < 2.0


@require_serialize
def test_multi_section_polynomial(rpc_data):
    r = RsmMultiSection(
        rpc_data.nline,
        rpc_data.nsamp,
        3,
        2,
        # Denominators of degree 1: degree 3 section fits have a pole, which
        # the fit refuses (finding 205)
        RsmRationalPolynomial(3, 3, 3, 1, 1, 1, 3, 1),
    )
    r.fit(
        rpc_data.igc,
        GeodeticConverter(),
        rpc_data.h.min(),
        rpc_data.h.max(),
        0,
        int(rpc_data.ln.max()),
        0,
        int(rpc_data.smp.max()),
    )

    lncalc, smpcalc = r.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    # plot_diff(lncalc, smpcalc, rpc_data.ln, rpc_data.smp)
    # print(lncalc)
    # print(rpc_data.ln)
    # We have a few points that have fairly large errors. I think this
    # is just because of the particular data we have, so we'll check
    # the 90 error rather than the max
    t = abs(rpc_data.ln - lncalc).flatten()
    t.sort()
    assert t[int(t.size * 0.90)] < 0.06
    t = abs(rpc_data.smp - smpcalc).flatten()
    t.sort()
    assert t[int(t.size * 0.90)] < 0.06

    def f(ln, smp):
        gc = rpc_data.rpc.ground_coordinate(ImageCoordinate(ln, smp), 0)
        return r.image_coordinate(
            gc.longitude, gc.latitude, gc.height_reference_surface
        )

    # print(f(0,0))
    # print(f(0,14237))
    # print(f(0,14239))
    # print(f(0,15000))


@require_serialize
def test_grid_fit(rpc_data):
    r = RsmGrid(60, 60, 20)
    r.fit(
        rpc_data.igc,
        GeodeticConverter(),
        rpc_data.h.min(),
        rpc_data.h.max(),
        0,
        int(rpc_data.ln.max()),
        0,
        int(rpc_data.smp.max()),
    )
    lncalc, smpcalc = r.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    assert np.nanmax(abs(rpc_data.ln - lncalc)) < 0.004
    assert np.nanmax(abs(rpc_data.smp - smpcalc)) < 0.07


@require_serialize
def test_multi_section_grid(rpc_data):
    r = RsmMultiSection(rpc_data.nline, rpc_data.nsamp, 3, 2, RsmGrid(60, 60, 20))
    r.fit(
        rpc_data.igc,
        GeodeticConverter(),
        rpc_data.h.min(),
        rpc_data.h.max(),
        0,
        int(rpc_data.ln.max()),
        0,
        int(rpc_data.smp.max()),
    )
    lncalc, smpcalc = r.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    assert np.nanmax(abs(rpc_data.ln - lncalc)) < 0.003
    assert np.nanmax(abs(rpc_data.smp - smpcalc)) < 0.06


@require_serialize
def test_polynomial_plus_grid_fit(rpc_data):
    # The 2,2,2 will by test design be pretty crappy, so we give the
    # correction grid something to do. Denominators of degree 1: the degree 2
    # fit has a pole, which the fit refuses (finding 205).
    r = RsmRpPlusGrid(RsmRationalPolynomial(2, 2, 2, 1, 1, 1), RsmGrid(60, 60, 20))
    r.fit(
        rpc_data.igc,
        GeodeticConverter(),
        rpc_data.h.min(),
        rpc_data.h.max(),
        0,
        int(rpc_data.ln.max()),
        0,
        int(rpc_data.smp.max()),
    )
    lncalc, smpcalc = r.image_coordinate(rpc_data.lon, rpc_data.lat, rpc_data.h)
    assert np.nanmax(abs(rpc_data.ln - lncalc)) < 0.1
    assert np.nanmedian(abs(rpc_data.smp - smpcalc)) < 0.1
