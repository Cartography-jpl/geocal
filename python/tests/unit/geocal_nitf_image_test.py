try:
    import pynitf
except ImportError:
    pass
from fixtures.require_check import require_pynitf


# This requires hard coded data, so don't normally run.
@require_pynitf
def test_nitf_gdal_image(nitf_sample_rip):
    """Try reading SNIP data using GDAL"""
    f = pynitf.NitfFile(nitf_sample_rip)
    print(nitf_sample_rip)
    print(f.image_segment[1].data[:, :, :])
    print(f.image_segment[1].data[:, :, :].max())
    print(f.image_segment[0].raster_image_multi_band)
    print(f.image_segment[1].raster_image)


def _make_nitf(fname, data):
    f = pynitf.NitfFile()
    img = pynitf.NitfImageWriteNumpy(data.shape[1], data.shape[2], data.dtype)
    img[:, :, :] = data
    f.image_segment.append(pynitf.NitfImageSegment(img))
    f.write(fname)


@require_pynitf
def test_nitf_image_gdal_read_write(isolated_dir):
    """Read an image with NitfImageGdal, and copy it back out again.
    write_to_file failed for an image read with GDAL (data_size was never
    set). Backport of the develop_2_0 fix."""
    import numpy as np

    from geocal.geocal_nitf_image import NitfImageGdal

    data = np.arange(120, dtype=np.uint8).reshape(1, 10, 12)
    _make_nitf("t.ntf", data)
    f = pynitf.NitfFile("t.ntf")
    seg = f.image_segment[0]
    with open("t.ntf", "rb") as fh:
        fh.seek(seg.data.data_start)
        g = NitfImageGdal(seg)
        assert str(g) == "Gdal image"
        assert g.read_from_file(fh, 0)
        # File position is moved past the image data
        assert fh.tell() == seg.data.data_start + seg.data_size
    assert np.array_equal(g[:, :, :], data)
    assert np.array_equal(g[0, 2:4, 3:6], data[0, 2:4, 3:6])
    # We can copy a read image to a new file
    with open("copy.bin", "wb") as fo:
        g.write_to_file(fo)
    with open("t.ntf", "rb") as fi:
        fi.seek(seg.data.data_start)
        with open("copy.bin", "rb") as fc:
            assert fc.read() == fi.read(seg.data_size)
