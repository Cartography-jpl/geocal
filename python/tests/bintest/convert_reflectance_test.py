import numpy as np
import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

import geocal


@pytest.fixture
def dn_image(isolated_dir):
    dn = np.array([[100, 200, 300], [400, 500, 600]], dtype=np.int32)
    img = geocal.MemoryRasterImage(2, 3, 0)
    img.write(0, 0, dn)
    geocal.write_shelve("sqlite_shelf.db:dn", img)
    return dn


@require_serialize
def test_convert_reflectance_wv2_pan(dn_image, unit_test_data):
    imd = unit_test_data / "10MAY07185751-P1BS-052360785020_01_P001.IMD"
    run_bin(
        "convert_reflectance",
        f"--wv2-pan={imd}",
        "sqlite_shelf.db:dn",
        "sqlite_shelf.db:refl",
    )
    refl = geocal.read_shelve("sqlite_shelf.db:refl")
    res = refl.read_double(0, 0, 2, 3)
    assert res.shape == (2, 3)
    # Reflectance is linear in DN, and should be physically reasonable
    # for DN of a few hundred (reflectance 0 to 1).
    assert np.all(res > 0)
    assert np.all(res < 1)
    assert np.allclose(res / dn_image, (res / dn_image)[0, 0], rtol=1e-10)
    # And is what the WorldView2Reflectance class calculates for the pan
    wv2 = geocal.WorldView2Reflectance(None, imd)
    assert np.allclose(res, wv2.dn2TOAReflectance(dn_image, wv2.pan_band()), rtol=1e-6)


@require_serialize
def test_convert_reflectance_no_type(dn_image):
    r = run_bin(
        "convert_reflectance", "sqlite_shelf.db:dn", "sqlite_shelf.db:refl", check=False
    )
    assert r.returncode != 0
    assert "Need to select a image type" in r.stderr
