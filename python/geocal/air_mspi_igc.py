from __future__ import annotations

import math
import re
import typing
from typing import Any

import numpy as np
import scipy.optimize
from geocal_cxx import (
    ArchivePath,
    CartesianFixedLookVector,
    Ecr,
    GdalRasterImage,
    Geodetic,
    GroundMaskImage,
    HdfFile,
    ImageCoordinate,
    ImageGroundConnection,
    ImageMaskImage,
    ScaleImage,
    SimpleDem,
    SubRasterImage,
)

if typing.TYPE_CHECKING:
    from geocal_cxx import CartesianFixed, Dem, GroundCoordinate, RasterImage

try:
    # Depending on the options used when building, this class might
    # be available
    HdfFile  # noqa: B018
    have_hdf = True
except NameError:
    have_hdf = False


def _hdfeos5_grid_vrt_options(fname: str, grid_name: str) -> str:
    """vrt:// options (a_srs and a_ullr) that georeference the given grid
    of a HDF-EOS 5 file, or an empty string if we can't.

    HDF-EOS 5 stores the structure metadata in strings of at most 32000
    characters, continuing in StructMetadata.1, StructMetadata.2 and so on.
    GDAL only reads StructMetadata.0, so it fails to parse the metadata of
    files with many grids (e.g., AirMSPI GRP files with 8 grids). We join
    all the pieces. Only UTM grids are handled, which is what AirMSPI uses."""
    import h5py

    with h5py.File(fname, "r") as f:
        if "HDFEOS INFORMATION" not in f:
            return ""
        g = f["HDFEOS INFORMATION"]
        pieces = sorted(
            (k for k in g if re.fullmatch(r"StructMetadata\.\d+", k)),
            key=lambda k: int(k.split(".")[1]),
        )
        meta = b"".join(bytes(g[k][()]).rstrip(b"\0") for k in pieces).decode(
            "ascii", "replace"
        )
    # Only needed for an HDF-EOS 5 file (the GDAL python bindings).
    from osgeo import osr

    for grp in re.findall(r"GROUP=GRID_\d+(.*?)END_GROUP=GRID_\d+", meta, re.DOTALL):
        if not re.search(rf'GridName="{re.escape(grid_name)}"', grp):
            continue
        v = dict(re.findall(r"^\s*(\w+)=(.*?)\s*$", grp, re.MULTILINE))
        ulc = v.get("UpperLeftPointMtrs")
        lrc = v.get("LowerRightMtrs")
        zone = v.get("ZoneCode")
        if (
            v.get("Projection") != "HE5_GCTP_UTM"
            or v.get("GridOrigin", "HE5_HDFE_GD_UL") != "HE5_HDFE_GD_UL"
            or ulc is None
            or lrc is None
            or zone is None
        ):
            return ""
        ulc_x, ulc_y = (float(x) for x in ulc.strip("()").split(","))
        lrc_x, lrc_y = (float(x) for x in lrc.strip("()").split(","))
        srs = osr.SpatialReference()
        # The GCTP projection code for UTM is 1. A missing SphereCode is
        # Clarke 1866 (0), the GCTP default.
        srs.ImportFromUSGS(1, int(zone), [0.0] * 15, int(v.get("SphereCode", 0)))
        # The corners are the outside edges of the corner pixels.
        return (
            f"a_srs={srs.ExportToProj4().strip()}"
            f"&a_ullr={ulc_x!r},{ulc_y!r},{lrc_x!r},{lrc_y!r}"
        )
    return ""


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
        # Resolved now (against the directory of an archive being read, or
        # the current directory) and opened by that name: the HDF 4 GDAL
        # name below isn't one GDAL classes resolve themselves. Saved
        # relative to the archive being written (see ArchivePath).
        self._fname_path = ArchivePath(fname, True)
        fname = self._fname_path.resolved
        self.group_name = group_name
        self.data_field = data_field
        self.data_scale = data_scale

        # Read in the full image mask, to figure out how we will subset
        # the rest of the data.

        # There are 2 formats, HDF 4 and HDF 5. We try 4 first, and if
        # it fails we then try the HDF 5 format. We can tell which by
        # using our HdfFile.is_hdf, which returns True only for HDF 5 files.
        if HdfFile.is_hdf(fname):
            self.gdal_base = f'HDF5:"{fname}"://HDFEOS/GRIDS/{group_name}/Data_Fields/'
        else:
            self.gdal_base = f"HDF4_EOS:EOS_GRID:{fname}:{group_name}:"
        # GDAL only reads StructMetadata.0, so when the HDF-EOS 5 structure
        # metadata continues in StructMetadata.1 it can't georeference the
        # grid. In that case we read the grid ourselves, and assign the
        # projection through a vrt:// connection string.
        self.vrt_options = ""
        mask = GdalRasterImage(self.gdal_base + "I.mask")
        if HdfFile.is_hdf(fname) and not mask.has_map_info:
            self.vrt_options = _hdfeos5_grid_vrt_options(fname, group_name)
            if self.vrt_options:
                mask = GdalRasterImage(self.__gdal_name("I.mask"))
        im = ImageMaskImage(mask)
        self.bounding_box = im.unmasked_bounding_box()
        # Now read in the reset of the data
        self.image = ScaleImage(self.__gdal_data(self.data_field), self.data_scale)
        self.image_mask = ImageMaskImage(self.__gdal_data("I.mask"))
        self.ground_mask = GroundMaskImage(self.__gdal_data("I.mask"))
        self.vzen = self.__gdal_data("View_zenith")
        self.vaz = self.__gdal_data("View_azimuth")
        # dem has a setter, but the swig generated code puts another
        # definition between the getter and setter, so mypy misses it.
        self.dem = SimpleDem(ellipsoid_height)
        self.title = title

    def __gdal_name(self, name: str) -> str:
        """GDAL name for the given data field"""
        if self.vrt_options:
            return f"vrt://{self.gdal_base}{name}?{self.vrt_options}"
        return self.gdal_base + name

    def __gdal_data(self, name: str) -> RasterImage:
        """Short cut for reading data with GDAL, and subsetting"""
        t = GdalRasterImage(self.__gdal_name(name))
        return SubRasterImage(t, *self.bounding_box)

    def __getstate__(self) -> dict[str, Any]:
        return {
            "fname": self._fname_path.save_name(),
            "title": self.title,
            "data_field": self.data_field,
            "data_scale": self.data_scale,
            "ellipsoid_height": typing.cast(SimpleDem, self.dem).h,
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
        # pt is (ln, smp), (ln, smp + 1), (ln + 1, smp), (ln + 1, smp + 1)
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
            raise RuntimeError(f"Masked data at ({ic.line:f}, {ic.sample:f})")
        az = self.view_azimuth(ic)
        zen = self.view_zenith(ic)
        lc = [
            -math.cos(math.radians(az)) * math.sin(math.radians(180 - zen)),
            -math.sin(math.radians(az)) * math.sin(math.radians(180 - zen)),
            -math.cos(math.radians(180 - zen)),
        ]
        return CartesianFixedLookVector(self.__from_lc(ic).dot(lc))

    def cf_look_vector_pos(self, ic: ImageCoordinate) -> CartesianFixed:
        """Return point along the look vector."""
        return Ecr(self.image.ground_coordinate(ic, self.dem))

    def ground_coordinate_dem(self, ic: ImageCoordinate, d: Dem) -> GroundCoordinate:
        """Determine what ground coordinate is seen the given DEM for the
        given ImageCoordinate"""
        lv, p = self.cf_look_vector(ic)
        resolution = 1.0
        return d.intersect(p, lv, resolution)

    def image_coordinate(self, gc: GroundCoordinate) -> ImageCoordinate:
        # The geodetic latitude, whatever class gc is (a Geocentric's own
        # latitude is geocentric)
        gc = Geodetic(gc)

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
        return f"""AirMspiIgc:
  File name:        {self.fname}
  Group name:       {self.group_name}
  Data field:       {self.data_field}
  Data scale:       {self.data_scale:f}
  Title:            {self.title}
  Ellipsoid Height: {typing.cast(SimpleDem, self.dem).h:f}"""


__all__ = ["AirMspiIgc"]
