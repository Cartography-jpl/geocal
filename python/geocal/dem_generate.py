from __future__ import annotations

import logging
import math
import multiprocessing
import os
import re
from multiprocessing.pool import Pool
from typing import Any

import geocal_cxx
import matplotlib.pyplot as plt
import numpy as np
import scipy.interpolate
from geocal_cxx import (
    CalcRasterMultiBand,
    CcorrLsmMatcher,
    CoordinateConverter,
    DemMatch,
    GeodeticConverter,
    GroundCoordinate,
    IgcImageToImageMatch,
    ImageCoordinate,
    ImageGroundConnection,
    ImageMatcher,
    ImageToImageMatch,
    MapInfo,
    PlanetocentricConverter,
    RasterImage,
    SurfaceImageToImageMatch,
)

from .ply_file import PlyFile
from .ray_intersect import RayIntersect


def _new_from_init(cls: Any, version: int, *args: Any) -> Any:
    if cls.pickle_format_version() < version:
        raise RuntimeError(
            f"Class is expecting a pickled object with version number {cls.pickle_format_version():d}, but we found {version:d}"
        )
    inst = cls.__new__(cls)
    inst.__init__(*args)
    return inst


class DemGenerateMB(geocal_cxx.CalcRasterMultiBand):
    """This is an adapter than makes the more complicated DemGenerate
    class look like just a CalcRasterMultiBand. We may eventually just
    merge this functionality into DemGenerate, but for now keeping this
    separate seems to be cleaner.
    """

    def __init__(
        self,
        igc1: ImageGroundConnection,
        igc2: ImageGroundConnection,
        mi: MapInfo,
        interpolate_method: str = "linear",
        image_matcher: ImageMatcher = CcorrLsmMatcher(),
        surface_image1: RasterImage | None = None,
        surface_image2: RasterImage | None = None,
        max_dist_good_point: float = 0.5,
        buffer_size: int = 5,
    ) -> None:
        self.dem_generate = DemGenerate(
            igc1,
            igc2,
            mi,
            image_matcher=image_matcher,
            surface_image1=surface_image1,
            surface_image2=surface_image2,
            max_dist_good_point=max_dist_good_point,
        )
        self.interpolate_method = interpolate_method
        self.buffer_size = buffer_size
        self.map_info = mi
        CalcRasterMultiBand.__init__(self, mi, 2)

    @classmethod
    def pickle_format_version(cls) -> int:
        return 1

    def __reduce__(self) -> tuple[Any, tuple[Any, ...]]:
        return _new_from_init, (
            self.__class__,
            self.__class__.pickle_format_version(),
            self.dem_generate.igc1,
            self.dem_generate.igc2,
            self.map_info,
            self.interpolate_method,
            self.dem_generate.image_matcher,
            self.dem_generate.surface_image1,
            self.dem_generate.surface_image2,
            self.dem_generate.max_dist_good_point,
            self.buffer_size,
        )

    def calc(self, lstart: int, sstart: int) -> None:
        self.dem_generate.aoi = self.map_info.subset(
            sstart, lstart, self.data.shape[2], self.data.shape[1]
        )
        self.data[0, :, :] = self.dem_generate.height_grid(
            interpolate_method=self.interpolate_method, buffer_size=self.buffer_size
        )
        self.data[1, :, :] = self.dem_generate.h_fill


class SurfacePointWrap:
    """Wrapper around demg.surface_point that can be pickled. We can't
    directly use pool.map on demg.surface_point because python can't
    pickle a instance function"""

    def __init__(self, demg: DemGenerate) -> None:
        self.demg = demg

    def __call__(self, it: list[Any]) -> np.ndarray:
        return self.demg.surface_point(*it)


class DemGenerate:
    """This uses image matching between two images to determine a surface
    Dem. The aoi should be a MapInfo giving the desired ground coverage.

    We can either do image matching in the original unprojected image (good
    when two image are close to the same angle), or we can do the image
    matching on the surface. By default we use the original image, but you
    can optionally supply two surface images to use instead. These should be
    map projected data for the two image.

    We do a range calculation by default to decide how much of the
    image to look at for height (so we don't do unneeded
    matching). This breaks down for AirMISP data. Might come up with a
    more general solution at some point, but for now just skip this
    step if "all_image" is True.
    """

    def __init__(
        self,
        image_ground_connnection1: ImageGroundConnection,
        image_ground_connnection2: ImageGroundConnection,
        aoi: MapInfo,
        image_matcher: ImageMatcher = CcorrLsmMatcher(),
        surface_image1: RasterImage | None = None,
        surface_image2: RasterImage | None = None,
        max_dist_good_point: float = 0.5,
        all_image: bool = False,
    ) -> None:
        self.igc1 = image_ground_connnection1
        self.igc2 = image_ground_connnection2
        # We may need to have more complicated logic to figure our the
        # CoordinateConverter to use, but for now we assume for earth we
        # are using GeodeticConverter and other naif codes use Planetocentric.
        gc_sample = self.igc1.ground_coordinate(ImageCoordinate(0, 0))
        self.coordinate_converter: CoordinateConverter
        if gc_sample.naif_code() == CoordinateConverter.EARTH_NAIF_CODE:
            self.coordinate_converter = GeodeticConverter()
        else:
            self.coordinate_converter = PlanetocentricConverter(gc_sample.naif_code())
        self.max_dist_good_point = max_dist_good_point
        self.all_image = all_image
        self.initial_dem = self.igc1.dem
        self.surface_image1 = surface_image1
        self.surface_image2 = surface_image2
        self.image_matcher = image_matcher
        self.itoim: ImageToImageMatch
        if surface_image1 is None or surface_image2 is None:
            self.itoim = IgcImageToImageMatch(self.igc1, self.igc2, self.image_matcher)
        else:
            self.itoim = SurfaceImageToImageMatch(
                self.igc1,
                surface_image1,
                self.igc2,
                surface_image2,
                image_matcher,
            )
        self.ri = RayIntersect(self.igc1, self.igc2)
        self.aoi = aoi
        self.dem_match = DemMatch(self.itoim, self.ri, self.max_dist_good_point)
        self.stride = int(
            round(self.aoi.resolution_meter / self.igc1.resolution_meter())
        )
        self.h: None | np.ndarray = None
        self.r: None | np.ndarray = None

    def __getstate__(self) -> dict[str, Any]:
        return {
            "igc1": self.igc1,
            "igc2": self.igc2,
            "all_image": self.all_image,
            "aoi": self.aoi,
            "im": self.image_matcher,
            "maxd": self.max_dist_good_point,
            "simg1": self.surface_image1,
            "simg2": self.surface_image2,
            "h": self.h,
            "r": self.r,
        }

    def __setstate__(self, d: dict[str, Any]) -> None:
        self.__init__(  # type: ignore[misc]
            d["igc1"],
            d["igc2"],
            d["aoi"],
            image_matcher=d["im"],
            surface_image1=d["simg1"],
            surface_image2=d["simg2"],
            max_dist_good_point=d["maxd"],
            all_image=d["all_image"],
        )
        self.h = d["h"]
        self.r = d["r"]

    def surface_point(self, *arg: Any) -> np.ndarray:
        """Calculate surface points"""
        if len(arg) == 5:
            lstart, sstart, lend, send, include_image = arg
            r = self.dem_match.surface_point(
                lstart, sstart, lend, send, self.stride, self.stride, include_image
            )
        elif len(arg) == 2:
            mi, include_image = arg
            r = self.dem_match.surface_point(mi, include_image)
        else:
            raise RuntimeError("Wrong number of arguments to surface_point")
        log = logging.getLogger("geocal-python.dem_generate")
        log.info(f"Number point:   {self.dem_match.number_point:d}")
        log.info(f"Number match:   {self.dem_match.number_match:d}")
        log.info(f"Number success: {self.dem_match.number_success:d}")
        log.info(f"All distance:\n{self.dem_match.all_distance_stat}")
        log.info(f"Good distance:\n{self.dem_match.good_distance_stat}")
        log.info("Points not matched:")
        log.info(f"  Image masked:                 {self.dem_match.diagnostic[1]:d}")
        log.info(f"  Too close to image edge:      {self.dem_match.diagnostic[2]:d}")
        log.info(f"  Variance too low:             {self.dem_match.diagnostic[3]:d}")
        log.info(f"  Correlation too low:          {self.dem_match.diagnostic[4]:d}")
        log.info(f"  Exceed max sigma:             {self.dem_match.diagnostic[5]:d}")
        log.info(f"  Exceed max radiance variance: {self.dem_match.diagnostic[6]:d}")
        log.info(f"  Exceed precision requirement: {self.dem_match.diagnostic[7]:d}")
        log.info(f"  Move past target:             {self.dem_match.diagnostic[8]:d}")
        log.info(f"  Solve failed:                 {self.dem_match.diagnostic[9]:d}")
        log.info(f"  Ray Intersect failed:         {self.dem_match.diagnostic[10]:d}")
        log.info(f"  ImageGroundConnection failed: {self.dem_match.diagnostic[11]:d}")
        log.info(f"  Unknown:                      {self.dem_match.diagnostic[12]:d}")
        return r

    def find_intersection(
        self, ic1: ImageCoordinate, ic2: ImageCoordinate
    ) -> GroundCoordinate:
        """Find the ground intersection of two conjugate image coordinates.
        Note that in general the points don't actually intersect, this finds
        the value that is closest to both points."""
        p, dist = self.ri.two_ray_intersect(ic1, ic2)
        gres = self.coordinate_converter.convert_from_coordinate(
            p.longitude, p.latitude, p.height_reference_surface
        )
        if dist > 1.0:
            raise ValueError("Failure of epipolar constraint")
        return gres

    def write_ply(self, filename: str | os.PathLike[str], scale_z: float = 1.0) -> None:
        """Write out a PLY file. We write this is pixel coordinates so
        things are on the same scale. We could have a variation that
        writes out cartesian coordinates if useful, but for now we just
        use pixel coordinates of aoi (translating height to pixels by
        using aoi.resolution_meter). You can form an exaggerated height
        by passing a scale to use."""
        if self.r is None:
            raise RuntimeError("self.r should not be None")
        with PlyFile(filename) as fh:
            fh.vertex = np.zeros(self.r.shape)
            fh.vertex[:, 2] = self.r[:, 2] / self.aoi.resolution_meter * scale_z
            for i in range(self.r.shape[0]):
                fh.vertex[i, 1], fh.vertex[i, 0] = self.aoi.coordinate(
                    self.coordinate_converter.convert_from_coordinate(
                        self.r[i, 1], self.r[i, 0]
                    )
                )

    def height_all(
        self,
        pool: None | Pool = None,
        include_image: bool = False,
        buffer_size: int = 5,
    ) -> np.ndarray:
        """Find list of surface points by exploring the entire AOI.

        Because this can take a while to run, you can optionally supply
        a multiprocessing.Pool. If this is given, we use that pool
        of processors to do this calculation.
        """
        if self.all_image:
            lstart = 0
            sstart = 0
            lend = self.igc1.number_line
            send = self.igc1.number_sample
            arg: list[Any] = [lstart, sstart, lend, send, include_image]
        else:
            if isinstance(self.itoim, SurfaceImageToImageMatch):
                mi = self.aoi.subset(
                    -buffer_size,
                    -buffer_size,
                    self.aoi.number_x_pixel + 2 * buffer_size,
                    self.aoi.number_y_pixel + 2 * buffer_size,
                )
                arg = [mi, include_image]
            else:
                lstart, sstart, lend, send = self.range_image1()
                lstart -= self.stride * buffer_size
                sstart -= self.stride * buffer_size
                lend += self.stride * buffer_size
                send += self.stride * buffer_size
                arg = [lstart, sstart, lend, send, include_image]
        if pool is None:
            return self.surface_point(*arg)
        # Split the same region the serial call above covers into chunks,
        # one or so per processor, so the pool finds the same points: the
        # surface chunks are subsets of the buffered map, and the image
        # chunks start on the stride of the whole range.
        args: list[list[Any]] = []
        ncpu = multiprocessing.cpu_count()
        if len(arg) == 2:
            mi = arg[0]
            numy = mi.number_y_pixel
            numx = mi.number_x_pixel
            if numx > numy:
                xstep = max(-(-numx // ncpu), 1)
                ystep = numy
            else:
                xstep = numx
                ystep = max(-(-numy // ncpu), 1)
            for x in range(0, numx, xstep):
                for y in range(0, numy, ystep):
                    args.append(
                        [
                            mi.subset(x, y, min(xstep, numx - x), min(ystep, numy - y)),
                            include_image,
                        ]
                    )
        else:
            lstart, sstart, lend, send = arg[:4]
            stride = self.stride

            def step(n: int) -> int:
                # A multiple of the stride, so each chunk starts on it
                nstride = -(-n // stride)
                return max(-(-nstride // ncpu), 1) * stride

            if lend - lstart > send - sstart:
                lstep = step(lend - lstart)
                sstep = max(send - sstart, 1)
            else:
                lstep = max(lend - lstart, 1)
                sstep = step(send - sstart)
            for ls in range(lstart, lend, lstep):
                for ss in range(sstart, send, sstep):
                    args.append(
                        [
                            ls,
                            ss,
                            min(ls + lstep, lend),
                            min(ss + sstep, send),
                            include_image,
                        ]
                    )
        func = SurfacePointWrap(self)
        res = pool.map(func, args)
        return np.concatenate(res)

    def height_grid(
        self,
        fill_value: float = -9999.0,
        pool: None | Pool = None,
        include_image: bool = False,
        interpolate_method: str = "nearest",
        buffer_size: int = 5,
    ) -> np.ndarray | tuple[np.ndarray, np.ndarray, np.ndarray]:
        """Determine surface points from conjugate points, and resample to
        the AOI grid. Returns the height.

        We only fill grid cells that contain a height retrieval, there is
        no interpolation of filling in missing data. We may come up with
        a way to do that, but for now we just expect to have a lots of
        holes in the data. Grid cells with no height get assigned the
        given fill value.

        Because this can take a while to run, you can optionally supply
        a multiprocessing.Pool. If this is given, we use that pool
        of processors to do this calculation.

        You can specify include_image as True, and then we return the height
        map projected, and also the height in image 1 and image 2 space."""
        self.r = self.height_all(pool, include_image, buffer_size=buffer_size)
        self.h = np.empty((self.aoi.number_y_pixel, self.aoi.number_x_pixel))
        self.h[:] = fill_value
        if include_image:
            self.img1_h = np.empty((self.igc1.number_line, self.igc1.number_sample))
            self.img2_h = np.empty((self.igc2.number_line, self.igc2.number_sample))
            self.img1_h[:] = fill_value
            self.img2_h[:] = fill_value
        for i in range(self.r.shape[0]):
            gp = self.coordinate_converter.convert_from_coordinate(
                self.r[i, 1], self.r[i, 0]
            )
            sample, line = self.aoi.coordinate(gp)
            if (
                line >= 0
                and line < self.h.shape[0]
                and sample >= 0
                and sample < self.h.shape[1]
            ):
                self.h[int(line), int(sample)] = self.r[i, 2]
            if include_image:
                self.img1_h[int(round(self.r[i, 3])), int(round(self.r[i, 4]))] = (
                    self.r[i, 2]
                )
                self.img2_h[int(round(self.r[i, 5])), int(round(self.r[i, 6]))] = (
                    self.r[i, 2]
                )

        # For now, we'll also get the filled data. This will probably
        # go away to be replaced with something better in the future
        g = np.zeros((self.aoi.number_y_pixel, self.aoi.number_x_pixel, 2))
        for i in range(self.aoi.number_x_pixel):
            for j in range(self.aoi.number_y_pixel):
                g[j, i, 0] = self.aoi.ground_coordinate(i, j).latitude
                g[j, i, 1] = self.aoi.ground_coordinate(i, j).longitude
        if len(self.r) > 2:
            try:
                self.h_fill = scipy.interpolate.griddata(  # type: ignore[call-overload]
                    self.r[:, 0:2],
                    self.r[:, 2],
                    g,
                    method=interpolate_method,
                    fill_value=fill_value,
                )
            except RuntimeError as e:
                print(f"Got exception {e}")
                if not re.search("Qhull", str(e)):
                    raise
                # May fail because we have too few points, or they are in
                # a line
                self.h_fill = np.zeros(
                    (self.aoi.number_y_pixel, self.aoi.number_x_pixel)
                )
                self.h_fill[:] = fill_value

        else:
            self.h_fill = np.zeros((self.aoi.number_y_pixel, self.aoi.number_x_pixel))
            self.h_fill[:] = fill_value
        if include_image:
            return self.h, self.img1_h, self.img2_h
        else:
            return self.h

    def dem_orig(self) -> np.ndarray:
        dv_orig = np.zeros((self.aoi.number_y_pixel, self.aoi.number_x_pixel))
        for i in range(self.aoi.number_x_pixel):
            for j in range(self.aoi.number_y_pixel):
                dv_orig[j, i] = self.initial_dem.height_reference_surface(
                    self.aoi.ground_coordinate(i, j)
                )
        return dv_orig

    def plot_res(self, aoi_img: RasterImage | None = None) -> None:
        """This is a utility that can be run after doing height_grid.
        It shows a plot summarizing the changes to the DEM and where
        we have found matches.

        You can optionally pass in an image to show in the plot. If passed
        in, this should be map projected and cover the same area as self.aoi.
        If you leave this out, then we just leave those plots empty."""

        dv_orig = self.dem_orig()
        plt.subplot(221)
        # plt.imshow(dv_orig, vmin = 1300, vmax=1320)
        plt.imshow(dv_orig)
        plt.colorbar()
        plt.title("Original DEM")
        plt.subplot(222)
        # plt.imshow(self.h, vmin=1300, vmax=1320)
        if self.h is None:
            raise RuntimeError("self.h should not be None")
        plt.imshow(self.h)
        plt.colorbar()
        plt.title("High Res DEM")
        plt.subplot(223)
        plt.imshow(self.h - dv_orig)
        plt.colorbar()
        plt.title("HRES - Orig")
        if aoi_img is not None:
            plt.subplot(224)
            data = aoi_img.read(0, 0, aoi_img.number_line, aoi_img.number_sample)
            plt.imshow(data, cmap="gray")
            plt.title("Image 1")
            plt.figure(2)
            x = []
            y = []
            if self.r is None:
                raise RuntimeError("self.r should not be None")
            for i in range(self.r.shape[0]):
                ic = aoi_img.coordinate(
                    self.coordinate_converter.convert_from_coordinate(
                        self.r[i, 1], self.r[i, 0]
                    )
                )
                if (
                    ic.line >= 0
                    and ic.line < aoi_img.number_line
                    and ic.sample >= 0
                    and ic.sample < aoi_img.number_sample
                ):
                    y.append(ic.line)
                    x.append(ic.sample)
            plt.subplot(111)
            plt.plot(x, y, ".")
            plt.imshow(data, cmap="gray")
        plt.show()

    def match(
        self, img1_line: float, img1_sample: float
    ) -> list[None | ImageCoordinate]:
        """Do image matching between image 1 and image 2, returning either
        None if this fails or a pair [ic1, ic2] which is the image coordinates
        in image 1 and the match in image 2"""
        ic1 = ImageCoordinate(img1_line, img1_sample)
        ic2, _lsigma, _ssigma, success, _diagnostic = self.itoim.match(ic1)
        return [ic1, ic2] if (success) else [None, None]

    def range_image1(self) -> list[int]:
        """This determines the line and sample range in image 1 to covers
        the area of interest (aoi). This is just approximate, we map the
        four corners of the aoi into image 1 and determine the bounding
        box of this."""
        g1 = self.aoi.ground_coordinate(0, 0)
        g2 = self.aoi.ground_coordinate(0, self.aoi.number_y_pixel)
        g3 = self.aoi.ground_coordinate(self.aoi.number_x_pixel, 0)
        g4 = self.aoi.ground_coordinate(
            self.aoi.number_x_pixel, self.aoi.number_y_pixel
        )
        line = []
        sample = []
        for g in (g1, g2, g3, g4):
            ic = self.igc1.image_coordinate(self.initial_dem.surface_point(g))
            line.append(ic.line)
            sample.append(ic.sample)
        lstart = int(math.floor(min(line)))
        lend = int(math.ceil(max(line)))
        sstart = int(math.floor(min(sample)))
        send = int(math.ceil(max(sample)))
        return [lstart, sstart, lend, send]


__all__ = ["DemGenerate", "DemGenerateMB"]
