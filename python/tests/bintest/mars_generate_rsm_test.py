import subprocess

import numpy.testing as npt
from conftest import long_test
from fixtures.require_check import require_mars_spice, require_spice, require_vicar

import geocal

# The deprecated mars_generate_rsm needs the Mars SPICE kernels (MARS_KERNEL)
# and the CTX/HRSC sample PDS images in /bigdata/smyth/MiplMarsTest, which
# aren't available on all machines. Run on rifle 2026-11-09 (with --run-long).

_SUBSET = (3000, 100, 400, 300)


def _check_output(base, nline, nsamp, igc_file, min_height, max_height):
    f = geocal.VicarLiteRasterImage(f"{base}.img")
    assert f.number_line == nline
    assert f.number_sample == nsamp
    assert f.has_rsm
    rsm = f.rsm
    # The program also writes out the PDS label
    with open(f"{base}.lbl", "rb") as fh:
        assert len(fh.read()) > 0
    # Compare the RSM to the full image ground connection it approximates
    igc = geocal.read_shelve(igc_file)
    assert igc.number_line == nline
    assert igc.number_sample == nsamp
    h = 0.5 * (min_height + max_height)
    dem = geocal.PlanetSimpleDem(h, geocal.PlanetConstant.MARS_NAIF_CODE)
    for line, samp in [(10, 10), (nline / 2, nsamp / 2), (nline - 10, nsamp - 10)]:
        ic = geocal.ImageCoordinate(line, samp)
        gp = igc.ground_coordinate_dem(ic, dem)
        ic2, _ = rsm.image_coordinate(gp)
        npt.assert_allclose(ic2.line, line, atol=0.5)
        npt.assert_allclose(ic2.sample, samp, atol=0.5)


@long_test
@require_vicar
@require_spice
@require_mars_spice
def test_mars_generate_rsm_ctx(mars_test_data, isolated_dir):
    subprocess.check_call(
        [
            "mars_generate_rsm",
            f"--subset={_SUBSET}",
            "--full-igc=full_igc.xml",
            str(mars_test_data / "P16_007388_2049_XI_24N020W.IMG"),
            "ctx",
        ]
    )
    # igc_mro_context only applies the line part of the subset: the camera
    # model covers the whole CCD, so we get all 5000 samples (the image's 5056
    # less the left and right masks)
    _check_output("ctx", _SUBSET[2], 5000, "full_igc.xml", -5000.0, -1500.0)


@long_test
@require_vicar
@require_spice
@require_mars_spice
def test_mars_generate_rsm_hrsc(mars_test_data, isolated_dir):
    subprocess.check_call(
        [
            "mars_generate_rsm",
            "--subset=(1000, 100, 400, 300)",
            "--full-igc=full_igc.xml",
            str(mars_test_data / "h1326_0000_nd2.img"),
            "hrsc",
        ]
    )
    _check_output("hrsc", 400, 300, "full_igc.xml", -5000.0, -1500.0)


@long_test
@require_vicar
@require_spice
@require_mars_spice
def test_mars_generate_rsm_hrsc_two_images(mars_test_data, isolated_dir):
    """Only one image can be supplied for CTX and HRSC."""
    res = subprocess.run(
        [
            "mars_generate_rsm",
            str(mars_test_data / "h1326_0000_nd2.img"),
            str(mars_test_data / "h1326_0000_nd2.img"),
            "hrsc",
        ],
        capture_output=True,
        check=False,
    )
    assert res.returncode != 0
    assert b"Only supply one image for HRSC images" in res.stderr
