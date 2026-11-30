from __future__ import annotations

import typing

import geocal_cxx
import matplotlib.pyplot as plt
import numpy as np

from . import shape_file as _shape_file
from .shape_file import have_shape_file

if typing.TYPE_CHECKING:
    from osgeo import ogr

# Add some useful functions to RasterImage


def _display(
    self: geocal_cxx.RasterImage,
    ic: geocal_cxx.ImageCoordinate,
    sz: int,
    cross_hair: bool = True,
) -> None:
    """This executes plt.imshow for the image centered as the given
    image coordinate, with the given number of lines and samples. It
    is ok if this goes past the end of the image data, we just fill
    with 0's in that case.

    You can optionally put a crosshairs at ic. The default is to do this"""

    nline = sz
    nsamp = sz
    ln = int(round(ic.line)) - nline // 2
    smp = int(round(ic.sample)) - nsamp // 2
    d = self.read_with_pad(ln, smp, nline, nsamp)
    max = np.max(d)
    if max > 0:
        min = np.min(d[d > 0])
    else:
        min = 0
    if cross_hair:
        plt.plot(ic.sample, ic.line, "r+", markersize=20, markeredgewidth=1.0)
    plt.imshow(
        d,
        cmap="gray",
        vmin=min,
        vmax=max,
        extent=(smp, smp + nsamp, ln + nline, ln),
    )


geocal_cxx.RasterImage.display = _display  # type: ignore[method-assign]


def _read_all(self: geocal_cxx.RasterImage) -> np.ndarray:
    """Do a read for the whole image. We do this often enough that it is
    nice to have a function for this."""
    return self.read(0, 0, self.number_line, self.number_sample)


geocal_cxx.RasterImage.read_all = _read_all  # type: ignore[method-assign]


def _read_all2(self: geocal_cxx.RasterImageMultiBand) -> np.ndarray:
    """Do a read for the whole image. We do this often enough that it is
    nice to have a function for this."""
    return self.read(
        0, 0, self.raster_image(0).number_line, self.raster_image(0).number_sample
    )


geocal_cxx.RasterImageMultiBand.read_all = _read_all2  # type: ignore[method-assign]


def _read_all_double(self: geocal_cxx.RasterImage) -> np.ndarray:
    """Do a read for the whole image. We do this often enough that it is
    nice to have a function for this."""
    return self.read_double(0, 0, self.number_line, self.number_sample)


geocal_cxx.RasterImage.read_all_double = _read_all_double  # type: ignore[method-assign]


def _read_all_double2(self: geocal_cxx.RasterImageMultiBand) -> np.ndarray:
    """Do a read for the whole image. We do this often enough that it is
    nice to have a function for this."""
    return self.read_double(
        0, 0, self.raster_image(0).number_line, self.raster_image(0).number_sample
    )


geocal_cxx.RasterImageMultiBand.read_all_double = _read_all_double2  # type: ignore[method-assign]


def _read_all_byte_scale(
    self: geocal_cxx.RasterImage | geocal_cxx.RasterImageMultiBand,
) -> np.ndarray:
    """OpenCV has some functions that only work with byte data. This function
    reads all the data, and then scaled this to byte. Right now we just scale
    by the maximum value - we may want to do something more sophisticated in
    the future if we find that we need to."""
    d = self.read_all_double()
    return (d / float(d.max()) * 255).round().astype(np.uint8)


geocal_cxx.RasterImage.read_all_byte_scale = _read_all_byte_scale  # type: ignore[method-assign]
geocal_cxx.RasterImageMultiBand.read_all_byte_scale = _read_all_byte_scale  # type: ignore[method-assign]


def _footprint_geometry(
    self: geocal_cxx.RasterImage,
    cconver: geocal_cxx.CoordinateConverter = geocal_cxx.GeodeticConverter(),
) -> ogr.Geometry:
    """Return a ogr Geometry object describing the footprint of the
    RasterImage. This includes the 4 corners of the image.

    You can supply the coordinates to use, the default it Geodetic
    longitude and latitude.

    This can then be used to write information to a ShapeFile.

    The corners are the outer corners of the corner pixels, image
    coordinates -0.5 and number - 0.5 (pixel i covers i - 0.5 to i + 0.5,
    see RasterImage)."""
    corners = []
    nl = self.number_line - 0.5
    ns = self.number_sample - 0.5
    for pt in [
        geocal_cxx.ImageCoordinate(-0.5, -0.5),
        geocal_cxx.ImageCoordinate(nl, -0.5),
        geocal_cxx.ImageCoordinate(nl, ns),
        geocal_cxx.ImageCoordinate(-0.5, ns),
    ]:
        x, y, _z = cconver.convert_to_coordinate(self.ground_coordinate(pt))
        corners.append((x, y))
    # ShapeLayer exists only with the GDAL python bindings (osgeo).
    return _shape_file.ShapeLayer.polygon_2d(corners)


if have_shape_file:
    geocal_cxx.RasterImage.footprint_geometry = _footprint_geometry  # type: ignore[method-assign]

__all__ = []
