# HdfFile reads datasets of any shape into arrays. Use a small file made with
# h5py.
import numpy as np
import pytest
from fixtures.require_check import require_hdf5

import geocal

h5py = pytest.importorskip("h5py")


@pytest.fixture
def hdf_name(tmp_path):
    fname = str(tmp_path / "t.h5")
    with h5py.File(fname, "w") as f:
        f["d1"] = np.arange(5, dtype=np.float64) * 0.5
        f["d2"] = np.arange(12, dtype=np.float64).reshape(3, 4)
        f["d3"] = np.arange(24, dtype=np.float64).reshape(2, 3, 4)
        f["d4"] = np.arange(48, dtype=np.float64).reshape(2, 3, 2, 4)
        f["i1"] = np.arange(5, dtype=np.int32) - 2
        f["i2"] = np.arange(12, dtype=np.int32).reshape(3, 4)
        f["i3"] = np.arange(24, dtype=np.int32).reshape(2, 3, 4)
        f["i4"] = np.arange(48, dtype=np.int32).reshape(2, 3, 2, 4)
    return fname


@require_hdf5
def test_hdf_file_read_double(hdf_name):
    h = geocal.HdfFile(hdf_name)
    for rank, shape in ((1, (5,)), (2, (3, 4)), (3, (2, 3, 4)), (4, (2, 3, 2, 4))):
        d = getattr(h, f"read_double_{rank}d")(f"d{rank}")
        n = int(np.prod(shape))
        expected = (np.arange(n, dtype=float) * (0.5 if rank == 1 else 1.0)).reshape(
            shape
        )
        assert np.asarray(d).shape == shape
        assert np.asarray(d) == pytest.approx(expected)
    h.close()


@require_hdf5
def test_hdf_file_read_int(hdf_name):
    h = geocal.HdfFile(hdf_name)
    for rank, shape in ((1, (5,)), (2, (3, 4)), (3, (2, 3, 4)), (4, (2, 3, 2, 4))):
        d = np.asarray(getattr(h, f"read_int_{rank}d")(f"i{rank}"))
        assert d.shape == shape
        n = int(np.prod(shape))
        expected = np.arange(n).reshape(shape) - (2 if rank == 1 else 0)
        assert (d == expected).all()
    h.close()


@require_hdf5
def test_hdf_file_missing_dataset(hdf_name):
    h = geocal.HdfFile(hdf_name)
    with pytest.raises(RuntimeError):
        h.read_double_1d("no_such_dataset")
    h.close()
