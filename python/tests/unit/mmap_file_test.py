import os
import pickle

import numpy as np
import pytest
from fixtures.require_check import require_vicar

from geocal import GeodeticConverter, MapInfo, mmap_file


@require_vicar
def test_read_write(isolated_dir):
    """Basic read and write test."""
    # Nothing special about this data, it is just a reasonable size for
    # stepping through
    # Dummy MapInfo
    ulc_x = 50
    ulc_y = 60
    x_pixel_res = 0.25
    y_pixel_res = -0.50
    number_x_pixel = 100
    number_y_pixel = 200
    mi = MapInfo(
        GeodeticConverter(),
        ulc_x,
        ulc_y,
        ulc_x + x_pixel_res * number_x_pixel,
        ulc_y + y_pixel_res * number_y_pixel,
        number_x_pixel,
        number_y_pixel,
    )
    f = mmap_file("mmap_file_test.img", mi, dtype=np.float64)
    assert f.shape[0] == 200
    assert f.shape[1] == 100
    for i in range(200):
        for j in range(100):
            f[i, j] = (i * 200 + j * 100) / 4.0
    f = None
    f2 = mmap_file("mmap_file_test.img")
    assert f2.shape[0] == 200
    assert f2.shape[1] == 100
    for i in range(200):
        for j in range(100):
            assert f2[i, j] == pytest.approx((i * 200 + j * 100) / 4.0)
    t = pickle.dumps(f2, pickle.HIGHEST_PROTOCOL)
    # Make sure we aren't just dumping all the data (20000 values). The
    # pickle holds the absolute file name, whose length depends on where
    # the test runs.
    assert len(t) < 200 + len(os.getcwd())
    f3 = pickle.loads(t)
    assert f3.shape[0] == 200
    assert f3.shape[1] == 100
    for i in range(200):
        for j in range(100):
            assert f3[i, j] == pytest.approx((i * 200 + j * 100) / 4.0)
    # A slice isn't the whole file: it pickles its data, as a plain array.
    s = pickle.loads(pickle.dumps(f2[10:12, 20:23]))
    assert type(s) is np.ndarray
    assert s.shape == (2, 3)
    assert s[1, 2] == pytest.approx((11 * 200 + 22 * 100) / 4.0)
    # A file name given as filename= is saved too.
    f4 = type(f2)(
        filename="mmap_file_test.img",
        dtype=np.float64,
        offset=f2.offset,
        shape=(200, 100),
        mode="r",
    )
    f5 = pickle.loads(pickle.dumps(f4))
    assert f5[3, 4] == pytest.approx((3 * 200 + 4 * 100) / 4.0)
    assert f5._memmap_wrap__fname.resolved == os.path.abspath("mmap_file_test.img")
