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
    """Read an image with NitfImageGdal, and copy it back out again."""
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


@require_pynitf
def test_nitf_image_gdal_failure_paths(isolated_dir):
    import numpy as np
    import pytest

    from geocal.geocal_nitf_image import NitfImageGdal

    data = np.zeros((1, 4, 4), dtype=np.uint8)
    _make_nitf("t.ntf", data)
    f = pynitf.NitfFile("t.ntf")
    seg = f.image_segment[0]
    g = NitfImageGdal(seg)
    with open("t.ntf", "rb") as fh:
        # No segment index, or a segment GDAL can't find
        assert not g.read_from_file(fh, None)
        assert not g.read_from_file(fh, 5)
    # Writing is only supported for a image we read
    with pytest.raises(NotImplementedError), open("o.bin", "wb") as fo:
        g.write_to_file(fo)


@require_pynitf
def test_nitf_gdal_raster_image(isolated_dir):
    import numpy as np
    import pytest

    data = np.arange(120, dtype=np.uint8).reshape(1, 10, 12)
    _make_nitf("t.ntf", data)
    f = pynitf.NitfFile("t.ntf")
    seg = f.image_segment[0]
    assert seg.raster_image_multi_band.number_band == 1
    ri = seg.raster_image
    assert (ri.number_line, ri.number_sample) == (10, 12)
    assert np.array_equal(ri.read_all(), data[0])
    # Errors when the segment has no file
    f2 = pynitf.NitfFile()
    img = pynitf.NitfImageWriteNumpy(4, 4, np.uint8)
    seg2 = pynitf.NitfImageSegment(img)
    f2.image_segment.append(seg2)
    with pytest.raises(RuntimeError, match="Need nitf_file.file_name"):
        _ = seg2.raster_image_multi_band
    seg3 = pynitf.NitfImageSegment(img)
    with pytest.raises(RuntimeError, match="Need nitf_file to"):
        _ = seg3.raster_image_multi_band


@require_pynitf
def test_nitf_image_gdal_diff(isolated_dir):
    import logging

    import numpy as np

    from geocal.geocal_nitf_image import ImageGdalDiff, NitfImageGdal

    data = np.arange(16, dtype=np.uint8).reshape(1, 4, 4)
    _make_nitf("t1.ntf", data)
    _make_nitf("t2.ntf", data)
    _make_nitf("t3.ntf", data + 1)

    def read(fname):
        f = pynitf.NitfFile(fname)
        seg = f.image_segment[0]
        g = NitfImageGdal(seg)
        with open(fname, "rb") as fh:
            fh.seek(seg.data.data_start)
            assert g.read_from_file(fh, 0)
        return g

    g1, g2, g3 = read("t1.ntf"), read("t2.ntf"), read("t3.ntf")
    h = ImageGdalDiff()
    assert h.handle_diff(g1, g2, None) == (True, True)
    # pynitf adds a "difference" level to its logger; make sure it exists
    if not hasattr(logging.getLogger("nitf_diff"), "difference"):
        return
    assert h.handle_diff(g1, g3, None) == (True, False)
    # Not ours
    assert h.handle_diff(1, 2, None) == (False, None)
