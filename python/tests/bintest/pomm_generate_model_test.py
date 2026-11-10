import os
import subprocess

import numpy.testing as npt
from conftest import long_test
from fixtures.require_check import require_isis, require_vicar

import geocal

# pomm_generate_model needs ISIS (to import and spiceinit the PDS image, which
# can download kernels), plus the CTX sample image in
# /bigdata/smyth/MiplMarsTest. Not available on all machines, and these tests
# haven't been verified on a machine that has them.

_SUBSET = (3000, 100, 400, 300)
_FNAME = "P16_007388_2049_XI_24N020W.IMG"


def _compare_to_igc(igc_ref, igc, nline, nsamp, tol):
    """The model we generate should agree with the full image ground
    connection it approximates."""
    dem = geocal.PlanetSimpleDem(-3000.0, geocal.PlanetConstant.MARS_NAIF_CODE)
    for line, samp in [(10, 10), (nline / 2, nsamp / 2), (nline - 10, nsamp - 10)]:
        ic = geocal.ImageCoordinate(line, samp)
        gp = igc_ref.ground_coordinate_dem(ic, dem)
        ic2 = igc.image_coordinate(gp)
        if isinstance(ic2, (list, tuple)):
            ic2 = ic2[0]
        npt.assert_allclose(ic2.line, line, atol=tol)
        npt.assert_allclose(ic2.sample, samp, atol=tol)


@long_test
@require_vicar
@require_isis
def test_pomm_generate_model_glas_gfm(mars_test_data, isolated_dir):
    subprocess.check_call(
        [
            "pomm_generate_model",
            f"--subset={_SUBSET}",
            "--full-igc=full_igc.xml",
            str(mars_test_data / _FNAME),
            "ctx",
        ]
    )
    assert os.path.exists("ctx.cub")
    f = geocal.VicarRasterImage("ctx.img")
    assert f.number_line == _SUBSET[2]
    assert f.number_sample == _SUBSET[3]
    assert f.has_igc_glas_gfm
    assert not f.has_rsm
    _compare_to_igc(
        geocal.read_shelve("full_igc.xml"),
        f.igc_glas_gfm,
        _SUBSET[2],
        _SUBSET[3],
        0.5,
    )


@long_test
@require_vicar
@require_isis
def test_pomm_generate_model_rsm(mars_test_data, isolated_dir):
    subprocess.check_call(
        [
            "pomm_generate_model",
            "--rsm",
            f"--subset={_SUBSET}",
            str(mars_test_data / _FNAME),
            "ctx",
        ]
    )
    f = geocal.VicarRasterImage("ctx.img")
    assert f.number_line == _SUBSET[2]
    assert f.number_sample == _SUBSET[3]
    assert f.has_rsm
    assert not f.has_igc_glas_gfm
