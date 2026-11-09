import numpy as np
import pytest

from geocal import (
    MemoryRasterImage,
    RasterImageMultiBandVariable,
    parallel_process_image,
    read_shelve,
)


def _image(nline=7, nsamp=5, scale=1):
    img = MemoryRasterImage(nline, nsamp)
    for i in range(nline):
        for j in range(nsamp):
            img.write(i, j, (i * nsamp + j) * scale)
    return img


@pytest.mark.parametrize("dtype", [np.int32, np.float64, np.float32])
def test_parallel_process_single(dtype):
    img = _image()
    out = np.full((7, 5), -1, dtype=dtype)
    # Tiles don't divide the image evenly
    njob = parallel_process_image(img, out, 3, 2, 1)
    assert njob == 3 * 3
    assert np.array_equal(out, img.read(0, 0, 7, 5).astype(dtype))


def test_parallel_process_pool():
    # Output isn't shared with pool processes unless mmap, so just check
    # we run through the pool without error.
    img = _image()
    out = np.zeros((7, 5), dtype=np.int32)
    assert parallel_process_image(img, out, 4, 5, 2) == 2


def test_parallel_process_multiband():
    img = RasterImageMultiBandVariable([_image(), _image(scale=2)])
    out = [np.zeros((7, 5), dtype=np.int32), np.zeros((7, 5), dtype=np.float64)]
    njob = parallel_process_image(img, out, 4, 3, 1)
    assert njob == 4
    assert np.array_equal(out[0], img.raster_image(0).read(0, 0, 7, 5))
    assert np.array_equal(out[1], img.raster_image(1).read_double(0, 0, 7, 5))


def test_parallel_process_shelve(isolated_dir):
    img = _image()
    out = np.zeros((7, 5), dtype=np.int32)
    njob = parallel_process_image(img, out, 4, 5, 1, shelve_name="jobs.db")
    assert njob == 2
    # Jobs are stored, not run
    assert np.all(out == 0)
    job = read_shelve("jobs.db:job_1")
    job()
    # The stored job has its own (unpickled) copy of the output array
    out2 = job.args[-1]
    assert np.array_equal(out2[4:, :], img.read(4, 0, 3, 5))
    assert np.all(out2[:4, :] == 0)
