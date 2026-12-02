from __future__ import annotations

import math
import os.path
import re
import typing
from typing import Any

import geocal_cxx
import numpy as np

from . import shape_file as _shape_file
from .binding_extension import add_to_virtual_base
from .shape_file import have_shape_file

if typing.TYPE_CHECKING:
    from osgeo import ogr


def _new_from_init(cls: Any, version: int, *args: Any) -> Any:
    """Handle older versions"""
    if cls.pickle_format_version() < version:
        raise RuntimeError(
            f"Class is expecting a pickled object with version number {cls.pickle_format_version():d}, but we found {version:d}"
        )
    inst = cls.__new__(cls)
    # Added Fit_height_offset in version 2. For version 1, just set this to
    # False
    if version == 1:
        inst.__init__(args[0], args[1], args[2], args[3], None, None, False)
    else:
        inst.__init__(*args)
    return inst


_IGC_EXTRA_STATE = (
    "platform_id",
    "payload_id",
    "sensor_id",
    "dynamic_range",
    "glas_gfm_covariance_des",
)


def _igc_extra_state(igc: geocal_cxx.ImageGroundConnection) -> dict[str, Any]:
    """The ImageGroundConnection values that a pickle of the constructor
    arguments leaves out: the GLAS/GFM ids, dynamic range and covariance.
    Used as the pickle state of GdalImageGroundConnection,
    VicarImageGroundConnection and MapInfoImageGroundConnection."""
    return {k: getattr(igc, k) for k in _IGC_EXTRA_STATE}


def _igc_set_extra_state(
    igc: geocal_cxx.ImageGroundConnection, state: dict[str, Any]
) -> None:
    """Set the values of _igc_extra_state (the keys it has)."""
    for k in _IGC_EXTRA_STATE:
        if k in state:
            setattr(igc, k, state[k])


class GdalImageGroundConnection(geocal_cxx.RpcImageGroundConnection):
    """This is a convenience class that both reads a GDAL image, and
    creates a RPC based ground connection. Note that you can edit
    the RPC if desired, just change the values of the attribute
    rpc"""

    def __init__(
        self,
        fname: str,
        dem: geocal_cxx.Dem,
        rpc: geocal_cxx.Rpc | None = None,
        title: str | None = None,
        image_mask: geocal_cxx.ImageMask | None = None,
        ground_mask: geocal_cxx.GroundMask | None = None,
        fit_height_offset: bool = False,
    ) -> None:
        self.fname = fname
        # Resolved now, against the directory of an archive being read or
        # the current directory, and saved relative to the archive being
        # written (see ArchivePath). The images resolve fname the same way.
        self._fname_path = geocal_cxx.ArchivePath(fname)
        mb = geocal_cxx.GdalMultiBand(fname)
        if not rpc:
            rpc = mb.gdal_raster_image(0).rpc
        # A single band file is used as a GdalRasterImage
        img: geocal_cxx.GdalMultiBand | geocal_cxx.GdalRasterImage = (
            mb.gdal_raster_image(0) if mb.number_band == 1 else mb
        )
        if not title:
            title = os.path.basename(fname)
        geocal_cxx.RpcImageGroundConnection.__init__(
            self, rpc, dem, img, title, image_mask, ground_mask, fit_height_offset
        )

    @classmethod
    def pickle_format_version(cls) -> int:
        return 2

    def __reduce__(self) -> tuple[Any, ...]:
        """Base class RpcImageGroundConnection can be pickled, but the
        init function for this class is different. Give a simple reduce
        to handle this."""
        return (
            _new_from_init,
            (
                self.__class__,
                self.__class__.pickle_format_version(),
                self._fname_path.save_name(),
                self.dem,
                self.rpc,
                self.title,
                self.image_mask,
                self.ground_mask,
                self.fit_height_offset,
            ),
            _igc_extra_state(self),
        )

    def __setstate__(self, state: dict[str, Any]) -> None:
        _igc_set_extra_state(self, state)


class VicarImageGroundConnection(geocal_cxx.RpcImageGroundConnection):
    """This is a convenience class that both reads a VICAR image, and
    creates a RPC based ground connection. Note that you can edit
    the RPC if desired, just change the values of the attribute
    rpc"""

    def __init__(
        self,
        fname: str,
        dem: geocal_cxx.Dem,
        rpc: geocal_cxx.Rpc | None = None,
        title: str | None = None,
        image_mask: geocal_cxx.ImageMask | None = None,
        ground_mask: geocal_cxx.GroundMask | None = None,
        fit_height_offset: bool = False,
    ) -> None:
        self.fname = fname
        # As GdalImageGroundConnection. Always a path: "base1:3.img" names
        # files base1.img to base3.img.
        self._fname_path = geocal_cxx.ArchivePath(fname, True)
        # Check for multiple bands
        m = re.match(r"(.*?)(\d+):(\d+)([^/]*)$", fname)
        img: geocal_cxx.RasterImage | geocal_cxx.RasterImageMultiBand
        if m:
            base = m.group(1)
            baseend = m.group(4)
            mb = geocal_cxx.RasterImageMultiBandVariable()
            for i in range(int(m.group(2)), int(m.group(3)) + 1):
                mb.add_raster_image(
                    geocal_cxx.VicarLiteRasterImage(f"{base}{i:d}{baseend}")
                )
            if not rpc:
                rpc = mb.raster_image(0).rpc
            img = mb
        else:
            vimg = geocal_cxx.VicarLiteRasterImage(fname)
            if not rpc:
                rpc = vimg.rpc
            img = vimg
        if not title:
            title = os.path.basename(fname)
        geocal_cxx.RpcImageGroundConnection.__init__(
            self, rpc, dem, img, title, image_mask, ground_mask, fit_height_offset
        )

    @classmethod
    def is_vicar_file(cls, fname: str) -> bool:
        """Return true if file is a vicar file"""
        m = re.match(r"(.*?)(\d+):(\d+)([^/]*)$", fname)
        if m:
            base = m.group(1)
            baseend = m.group(4)
            i = int(m.group(2))
            return geocal_cxx.VicarLiteFile.is_vicar_file(f"{base}{i:d}{baseend}")
        else:
            return geocal_cxx.VicarLiteFile.is_vicar_file(fname)

    @classmethod
    def pickle_format_version(cls) -> int:
        return 2

    def __reduce__(self) -> tuple[Any, ...]:
        """Base class RpcImageGroundConnection can be pickled, but the
        init function for this class is different. Give a simple reduce
        to handle this."""
        return (
            _new_from_init,
            (
                self.__class__,
                self.__class__.pickle_format_version(),
                self._fname_path.save_name(),
                self.dem,
                self.rpc,
                self.title,
                self.image_mask,
                self.ground_mask,
                self.fit_height_offset,
            ),
            _igc_extra_state(self),
        )

    def __setstate__(self, state: dict[str, Any]) -> None:
        _igc_set_extra_state(self, state)


def _view_angle(
    self: geocal_cxx.ImageGroundConnection,
    image_coordinate: geocal_cxx.ImageCoordinate | None = None,
    delta_h: float = 100,
) -> tuple[float, float]:
    """This return the zenith and azimuth view angles for a particular
    image coordinate as seen on the surface.

    This uses the equations and definitions as given in "Level 1
    Georectification and Registration Algorithm Theoretical Basis" JPL
    D-11532, Rev. B section 6.3.1.

    We determine the view angle by intersecting with the surface and a
    second surface delta_h above the dem. We then take the difference of
    the two to give the look angle. You can optionally supply the delta_h
    to use. For the look vector to be a useful concept it needs to be
    close to a straight line, meaning that in most cases the size of delta_h
    shouldn't change the results much.

    The center of the image is used if you don't supply image coordinates.

    The zenith and azimuth angles are return in that order, in degrees.
    """
    if image_coordinate is None:
        image_coordinate = geocal_cxx.ImageCoordinate(
            self.number_line / 2.0, self.number_sample / 2.0
        )
    gc1 = self.ground_coordinate(image_coordinate)
    h = gc1.height_reference_surface
    d = geocal_cxx.SimpleDem(h + delta_h)
    gc2 = self.ground_coordinate_dem(image_coordinate, d)
    e1 = gc1.convert_to_cf()
    e2 = gc2.convert_to_cf()
    # The CartesianFixed latitude is the geodetic one (planetocentric for a
    # planet), whatever class gc1 is
    slat = math.sin(math.radians(e1.latitude))
    clat = math.cos(math.radians(e1.latitude))
    slon = math.sin(math.radians(e1.longitude))
    clon = math.cos(math.radians(e1.longitude))
    # Matrix used to change to local coordinates, with local up as z
    # and local north as x
    to_lc = np.array(
        [
            [-clon * slat, -slon * slat, clat],
            [-slon, clon, 0],
            [-clon * clat, -slon * clat, -slat],
        ]
    )
    lv = np.array(
        [
            e2.position[0] - e1.position[0],
            e2.position[1] - e1.position[1],
            e2.position[2] - e1.position[2],
        ]
    )
    lv = lv / math.sqrt(np.dot(lv, lv))
    lc_dir = to_lc.dot(lv)
    az = math.degrees(math.atan2(lc_dir[1], lc_dir[0]))
    if az < 0:
        az += 360
    zen = 180 - math.degrees(math.acos(lc_dir[2] / math.sqrt(np.dot(lc_dir, lc_dir))))
    return zen, az


add_to_virtual_base(geocal_cxx.ImageGroundConnection, "view_angle", _view_angle)


def _footprint_geometry(
    self: geocal_cxx.ImageGroundConnection,
    cconver: geocal_cxx.CoordinateConverter = geocal_cxx.GeodeticConverter(),
) -> ogr.Geometry:
    """Return a ogr Geometry object describing the footprint of the
    ImageGroundConnection. This includes the 4 corners of the image
    projected to the surface.

    You can supply the coordinates to use, the default it Geodetic
    longitude and latitude.

    This can then be used to write information to a ShapeFile.

    The corners are the outer corners of the corner pixels, image
    coordinates -0.5 and number - 0.5 (pixel i covers i - 0.5 to i + 0.5,
    see RasterImage). The size is the connection's, so it doesn't need an
    image.

    A connection can refuse the outer half pixel, for example one whose
    orbit or time table ends at the first or last line's time. For such a
    corner the corner pixel's centre (0 or number - 1) is used instead, so
    the footprint is then up to half a pixel smaller on that side."""
    corners = []
    nl = self.number_line
    ns = self.number_sample
    for (ln, smp), (ln_c, smp_c) in [
        ((-0.5, -0.5), (0, 0)),
        ((nl - 0.5, -0.5), (nl - 1, 0)),
        ((nl - 0.5, ns - 0.5), (nl - 1, ns - 1)),
        ((-0.5, ns - 0.5), (0, ns - 1)),
    ]:
        try:
            gc = self.ground_coordinate(geocal_cxx.ImageCoordinate(ln, smp))
        except RuntimeError:
            # ImageGroundConnectionFailed, or a time table or orbit range
            # error; a second failure is raised.
            gc = self.ground_coordinate(geocal_cxx.ImageCoordinate(ln_c, smp_c))
        x, y, _z = cconver.convert_to_coordinate(gc)
        corners.append((x, y))
    # ShapeLayer exists only with the GDAL python bindings (osgeo), which a
    # pip install of the geocal wheel may not have; this is only added to
    # ImageGroundConnection when they are there (below).
    return _shape_file.ShapeLayer.polygon_2d(corners)


if have_shape_file:
    add_to_virtual_base(
        geocal_cxx.ImageGroundConnection, "footprint_geometry", _footprint_geometry
    )


def _gsd_values(
    self: geocal_cxx.ImageGroundConnection,
    image_coordinate: geocal_cxx.ImageCoordinate | None = None,
    height: float | None = None,
) -> tuple[float, float, float]:
    """This return the row/along track, column/cross track, and mean
    Ground Sampling Distance, in meters.

    The GSD actually varies over the image. You can provide the image
    coordinates to use, or if not supplied we use the image center.
    image coordinate as seen on the surface.

    The mean is the geometric mean, which is the sqrt(row gsd x col gsd).

    Note that the GSD is calculated at a constant height above the reference
    surface - we don't want to include the changes in the DEM in the GSD
    calculation. You can supply a height to use, or we default to the median
    value of the 9 pixels +-1 form image_coordinate (just as a robust
    estimate to toss out any weird heights).
    """
    if image_coordinate is None:
        image_coordinate = geocal_cxx.ImageCoordinate(
            self.number_line // 2, self.number_sample // 2
        )
    if height is None:
        hlist = []
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                ic = geocal_cxx.ImageCoordinate(
                    image_coordinate.line + i, image_coordinate.sample + j
                )
                hlist.append(self.ground_coordinate(ic).height_reference_surface)
        height = np.median(hlist)
    gc = self.ground_coordinate_approx_height(image_coordinate, height)
    gc2 = self.ground_coordinate_approx_height(
        geocal_cxx.ImageCoordinate(image_coordinate.line + 1, image_coordinate.sample),
        height,
    )
    gc3 = self.ground_coordinate_approx_height(
        geocal_cxx.ImageCoordinate(image_coordinate.line, image_coordinate.sample + 1),
        height,
    )
    gsd_row = geocal_cxx.distance(gc, gc2)
    gsd_col = geocal_cxx.distance(gc, gc3)
    gsd_mean = math.sqrt(gsd_row * gsd_col)
    return gsd_row, gsd_col, gsd_mean


add_to_virtual_base(geocal_cxx.ImageGroundConnection, "gsd_values", _gsd_values)

__all__ = ["GdalImageGroundConnection", "VicarImageGroundConnection"]
