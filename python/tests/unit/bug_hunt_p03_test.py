# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P3: Fortran order
# arrays taken for C order (finding 115, D4, fixed upstream in
# cxx_python_rules). Each test is a strict xfail until the fix removes the mark,
# in the same commit. The finder's programs: script/bug_hunt/candidates/f193
# and f194.
import pickle

import numpy as np
import pytest

import geocal
from geocal import MemoryRasterImage, RasterImageMultiBandVariable


def multiband_write(v):
    mb = RasterImageMultiBandVariable()
    for _ in range(2):
        mb.add_raster_image(MemoryRasterImage(3, 4))
    mb.write(0, 0, v)
    return np.array(mb.read(0, 0, 3, 4))


DATA = np.round(np.random.default_rng(5).uniform(1, 100, (2, 3, 4)))


@pytest.mark.xfail(
    strict=True, reason="finding 115: RasterImageMultiBand.write of a Fortran array"
)
def test_f115_multiband_write_fortran_float64():
    assert np.array_equal(multiband_write(DATA), DATA)  # C order is right
    assert np.array_equal(multiband_write(np.asfortranarray(DATA)), DATA)


@pytest.mark.xfail(
    strict=True, reason="finding 115: RasterImageMultiBand.write of a Fortran int32"
)
def test_f115_multiband_write_fortran_int32():
    d = DATA.astype(np.int32)
    assert np.array_equal(multiband_write(d), d)
    assert np.array_equal(multiband_write(np.asfortranarray(d)), d)


@pytest.mark.xfail(
    strict=True, reason="finding 115: RasterImageMultiBand.write of a transposed view"
)
def test_f115_multiband_write_transposed_view():
    # A C order array of shape (2, 4, 3), seen through .T (shape (3, 4, 2)),
    # and so on: the layout is not C order. Write the (2, 3, 4) data as the
    # transpose of a (4, 3, 2) C array.
    base = np.ascontiguousarray(DATA.T)  # shape (4, 3, 2), C order
    assert np.array_equal(multiband_write(base.T), DATA)


def camera(kinv):
    # 3 rows (line and sample numerators, a common denominator) and 6
    # columns (x^2, xy, y^2, x, y, 1): the identity plus a little
    rng = np.random.default_rng(5)
    k = rng.uniform(-1e-4, 1e-4, (3, 6))
    k[0, 3] += 1
    k[1, 4] += 1
    k[2, 5] += 1
    return geocal.CameraRationalPolyomial(
        2048, 1024, 2e-06, 1023.5, 511.5, geocal.Quaternion_double(1, 0, 0, 0), k, kinv
    )


@pytest.mark.xfail(
    strict=True,
    reason="finding 115: a camera built from a Fortran array pickles transposed",
)
def test_f115_camera_rational_polynomial_pickle_fortran():
    rng = np.random.default_rng(6)
    kinv = rng.uniform(-1e-4, 1e-4, (3, 6))
    kinv[0, 3] += 1
    kinv[1, 4] += 1
    kinv[2, 5] += 1
    kinv[0, 0] = 0.1
    kinv[1, 1] = 0.05
    c_order = camera(kinv.copy())
    f_order = camera(np.asfortranarray(kinv))
    assert np.allclose(f_order.kappa_inverse, kinv)
    p_c = pickle.loads(pickle.dumps(c_order))
    p_f = pickle.loads(pickle.dumps(f_order))
    assert np.allclose(p_c.kappa_inverse, kinv)
    assert np.allclose(p_f.kappa_inverse, kinv)
    sc = geocal.ScLookVector(0.001, 0.002, 1.0)
    fc_c = p_c.frame_coordinate(sc, 0)
    fc_f = p_f.frame_coordinate(sc, 0)
    assert fc_f.line == pytest.approx(fc_c.line)
    assert fc_f.sample == pytest.approx(fc_c.sample)
