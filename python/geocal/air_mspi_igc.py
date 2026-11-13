from __future__ import annotations
from geocal_swig import (  # type: ignore
    ImageCoordinate,
    SimpleDem,
    Ecr,
    CartesianFixedLookVector,
    SubRasterImage,
    GdalRasterImage,
    GroundMaskImage,
    ImageMaskImage,
    ScaleImage,
    ImageGroundConnection,
    HdfFile,
)
import math
import numpy as np
import scipy.optimize
import typing
from typing import Any

if typing.TYPE_CHECKING:
    from geocal_swig import RasterImage, GroundCoordinate, Dem

try:
    # Depending on the options used when building, this class might
    # be available
    HdfFile
    have_hdf = True
except NameError:
    have_hdf = False


class AirMspiIgc(ImageGroundConnection):
    """This is an AirMSPI Ellipsoid projected file as a ImageGroundConnection.
    We scale the data from a float (range 0 to 1.0) to a 16 bit integer
    (range 0 to 32767).

    This class is in python, and is fairly slow. We typically start with
    this class, but then fit a RPC to this to speed up the processing."""

    def __init__(
        self,
        fname: str,
        title: str = "Image",
        ellipsoid_height: float = 0,
        group_name: str = "555nm_band",
        data_field: str = "I",
        data_scale: float = 32767.0,
    ) -> None:
        if not have_hdf:
            raise RuntimeError("Must have HDF installed to use this class")
        super().__init__()
        # Save initial state, so we can pickle this.
        self.fname = fname
        self.group_name = group_name
        self.data_field = data_field
        self.data_scale = data_scale

        # Read in the full image mask, to figure out how we will subset
        # the rest of the data.

        # There are 2 formats, HDF 4 and HDF 5. We try 4 first, and if
        # it fails we then try the HDF 5 format. We can tell which by
        # using our HdfFile.is_hdf, which returns True only for HDF 5 files.
        if HdfFile.is_hdf(fname):
            self.gdal_base = 'HDF5:"%s"://HDFEOS/GRIDS/%s/Data_Fields/' % (
                fname,
                group_name,
            )
        else:
            self.gdal_base = "HDF4_EOS:EOS_GRID:%s:%s:" % (fname, group_name)
        im = ImageMaskImage(GdalRasterImage(self.gdal_base + "I.mask"))
        self.bounding_box = im.unmasked_bounding_box()
        # Now read in the reset of the data
        self.image = ScaleImage(self.__gdal_data(self.data_field), self.data_scale)
        self.image_mask = ImageMaskImage(self.__gdal_data("I.mask"))
        self.ground_mask = GroundMaskImage(self.__gdal_data("I.mask"))
        self.vzen = self.__gdal_data("View_zenith")
        self.vaz = self.__gdal_data("View_azimuth")
        self.dem = SimpleDem(ellipsoid_height)
        self.title = title

    def __gdal_data(self, name: str) -> RasterImage:
        """Short cut for reading data with GDAL, and subsetting"""
        t = GdalRasterImage(self.gdal_base + name)
        return SubRasterImage(t, *self.bounding_box)

    def __getstate__(self) -> dict[str, Any]:
        return {
            "fname": self.fname,
            "title": self.title,
            "data_field": self.data_field,
            "data_scale": self.data_scale,
            "ellipsoid_height": self.dem.h,
            "group_name": self.group_name,
        }

    def __setstate__(self, d: dict[str, Any]) -> None:
        self.__init__(  # type: ignore[misc]
            d["fname"],
            d["title"],
            d["ellipsoid_height"],
            d["group_name"],
            d["data_field"],
            d["data_scale"],
        )

    def __to_lc(self, ic: ImageCoordinate) -> np.ndarray:
        """Determine matrix that takes us to local coordinates for the given
        image location. This maps ECR direction to local coordinates."""
        gc = self.image.ground_coordinate(ic)
        slat = math.sin(math.radians(gc.latitude))
        clat = math.cos(math.radians(gc.latitude))
        slon = math.sin(math.radians(gc.longitude))
        clon = math.cos(math.radians(gc.longitude))
        return np.array(
            [
                [-clon * slat, -slon * slat, clat],
                [-slon, clon, 0],
                [-clon * clat, -slon * clat, -slat],
            ]
        )

    def __from_lc(self, ic: ImageCoordinate) -> np.ndarray:
        """Determine matrix that takes us from local coordinates for the
        given location. This maps local coordinate to ECR direction."""
        return np.transpose(self.__to_lc(ic))

    def view_zenith(self, ic: ImageCoordinate) -> float:
        """Return view zenith as degrees. This interpolates the underlying
        data. Returns -999 if the data is masked"""
        if self.image_mask.mask_ic(ic):
            return -999
        return self.vzen.interpolate(ic)

    def view_azimuth(self, ic: ImageCoordinate) -> float:
        """Return view azimuth as degrees. This interpolates the underlying
        data. Returns -999 if the data is masked"""
        if self.image_mask.mask_ic(ic):
            return -999
        ln = int(math.floor(ic.line))
        smp = int(math.floor(ic.sample))
        dln = ic.line - ln
        dsmp = ic.sample - smp
        pt = self.vaz.read_double(ln, smp, 2, 2).flatten()
        # Special handling near the transition
        if pt[0] > 300:
            for i in range(len(pt)):
                if pt[i] < 60:
                    pt[i] += 360
        else:
            for i in range(len(pt)):
                if pt[i] > 300:
                    pt[i] -= 360
        # pt is (ln, smp), (ln, smp + 1), (ln + 1, smp), (ln + 1, smp + 1).
        # (This used to swap the line and sample weights of pt[1] and pt[2].)
        res = (
            pt[0] * (1 - dln) * (1 - dsmp)
            + pt[1] * (1 - dln) * dsmp
            + pt[2] * dln * (1 - dsmp)
            + pt[3] * dln * dsmp
        )
        if res < 0:
            res += 360
        if res > 360:
            res -= 360
        return res

    def cf_look_vector_lv(self, ic: ImageCoordinate) -> CartesianFixedLookVector:
        """Return look vector."""
        if self.image_mask.mask_ic(ic):
            raise RuntimeError("Masked data at (%f, %f)" % (ic.line, ic.sample))
        az = self.view_azimuth(ic)
        zen = self.view_zenith(ic)
        lc = [
            -math.cos(math.radians(az)) * math.sin(math.radians(180 - zen)),
            -math.sin(math.radians(az)) * math.sin(math.radians(180 - zen)),
            -math.cos(math.radians(180 - zen)),
        ]
        return CartesianFixedLookVector(self.__from_lc(ic).dot(lc))

    def cf_look_vector_pos(self, ic: ImageCoordinate) -> GroundCoordinate:
        """Return point along the look vector."""
        return Ecr(self.image.ground_coordinate(ic, self.dem))

    def ground_coordinate_dem(self, ic: ImageCoordinate, d: Dem) -> GroundCoordinate:
        """Determine what ground coordinate is seen the given DEM for the
        given ImageCoordinate"""
        lv, p = self.cf_look_vector(ic)
        resolution = 1.0
        return d.intersect(p, lv, resolution)

    def image_coordinate(self, gc: GroundCoordinate) -> ImageCoordinate:
        def func(x: np.ndarray, self: AirMspiIgc, gc: GroundCoordinate) -> list[float]:
            ic = ImageCoordinate(x[0], x[1])
            gc2 = self.ground_coordinate_dem(ic, SimpleDem(gc.height_reference_surface))
            return [gc.latitude - gc2.latitude, gc.longitude - gc2.longitude]

        xsol = scipy.optimize.root(
            func,
            [self.number_line / 2.0, self.number_sample / 2.0],
            args=(self, gc),
            tol=0.01,
        )
        if not xsol["success"]:
            raise RuntimeError("Couldn't find solution")
        return ImageCoordinate(xsol["x"][0], xsol["x"][1])

    def __str__(self) -> str:
        return """AirMspiIgc:
  File name:        %s
  Group name:       %s
  Data field:       %s
  Data scale:       %f
  Title:            %s
  Ellipsoid Height: %f""" % (
            self.fname,
            self.group_name,
            self.data_field,
            self.data_scale,
            self.title,
            self.dem.h,
        )


__all__ = ["AirMspiIgc"]
