from __future__ import annotations

import os
import re
import typing
from typing import Any

import numpy as np
from geocal_cxx import (
    CartesianFixed,
    CartesianFixedLookVector,
    Dem,
    Ecr,
    GdalRasterImage,
    Geodetic,
    GroundCoordinate,
    ImageCoordinate,
    ImageGroundConnection,
    SimpleDem,
    Time,
    distance,
)

have_msp = False
try:
    from msp_cxx import Msp  # type: ignore

    have_msp = True
except ImportError:
    pass

if typing.TYPE_CHECKING:
    import pynitf
    from geocal_cxx import Rsm


class classproperty:
    def __init__(self, func: Any) -> None:
        self.fget = func

    def __get__(self, instance: Any, owner: Any) -> Any:
        return self.fget(owner)


def nitf_image_size(
    fname: str | os.PathLike[str], image_index: int = 0
) -> tuple[int, int] | None:
    """Return the number of lines and samples (NROWS and NCOLS of the
    image subheader) of image segment image_index (0 based) of a NITF
    file, or None if the file isn't a NITF file GDAL can open. This reads
    the headers only (through GDAL's NITF driver)."""
    try:
        img = GdalRasterImage(f"NITF_IM:{image_index}:{os.fspath(fname)}")
    except RuntimeError:
        return None
    return img.number_line, img.number_sample


class IgcMsp(ImageGroundConnection):
    def __init__(
        self,
        fname: str | os.PathLike[str],
        dem: Dem | None = None,
        image_index: int = 0,
        plugin_name: str | None = None,
        model_name: str | None = None,
    ) -> None:
        super().__init__(SimpleDem() if dem is None else dem, None, None, "")
        self._msp = Msp(
            str(fname),
            image_index,
            plugin_name if plugin_name is not None else "",
            model_name if model_name is not None else "",
        )
        # The image size is the NITF image subheader's (NROWS, NCOLS).
        # The CSM model's image size isn't always the file's: MSP's
        # GENERIC_RPC gives offset + scale (finding 211). Only for a file
        # that isn't a NITF do we fall back to the model's size.
        sz = nitf_image_size(fname, image_index)
        if sz is None:
            msz = self._msp.image_size()
            sz = (int(msz[0]), int(msz[1]))
        self._image_size: tuple[int, int] = sz

    def desc(self) -> str:
        return "IgcMsp"

    def _v_number_line(self) -> int:
        return self._image_size[0]

    def _v_number_sample(self) -> int:
        return self._image_size[1]

    def sensor_velocity(self, ic: ImageCoordinate) -> np.ndarray:
        """Return sensor velocity. I think this is m/s, but I'm not sure"""
        return self._msp.sensor_velocity(ic.line, ic.sample)

    def covariance(self) -> np.ndarray:
        return self._msp.covariance()

    def joint_covariance(self, igc2: IgcMsp) -> np.ndarray:
        return self._msp.joint_covariance(igc2._msp)

    def ground_coordinate_with_cov(
        self, ic: ImageCoordinate, ic_cov: np.ndarray, h: float, h_var: float
    ) -> tuple[GroundCoordinate, np.ndarray]:
        res = self._msp.ground_coordinate_with_cov(ic.line, ic.sample, ic_cov, h, h_var)
        return Ecr(*res[3, :]), res[:3, :]

    def ce90_le90(self, ic: ImageCoordinate, h: float) -> tuple[float, float]:
        """Return CE90 and LE90"""
        res = self._msp.ce90_le90(ic.line, ic.sample, h)
        return float(res[0]), float(res[1])

    def generate_rsm_tre(
        self,
        report: str | os.PathLike[str] | None = None,
        rsm_config: str | os.PathLike[str] | None = None,
    ) -> str:
        return self._msp.generate_rsm_tre(
            str(report) if report is not None else "",
            str(rsm_config) if rsm_config is not None else "",
        )

    def generate_rsm(
        self,
        report: str | os.PathLike[str] | None = None,
        rsm_config: str | os.PathLike[str] | None = None,
    ) -> Rsm | None:
        from .geocal_nitf_rsm import tre_str_to_rsm

        t = self.generate_rsm_tre(report, rsm_config)
        t = re.split(r"^RSM_TRE_DATA$", t, flags=re.MULTILINE)[1]
        return tre_str_to_rsm(t)

    def _v_has_time(self) -> bool:
        return True

    def pixel_time(self, ic: ImageCoordinate) -> Time:
        return Time.parse_time(
            self._msp.pixel_time_base(ic.line, ic.sample)
        ) + self._msp.pixel_time_offset(ic.line, ic.sample)

    def ground_coordinate(
        self, ic: ImageCoordinate, dem: Dem | None = None
    ) -> GroundCoordinate:
        # The DEM given, if any (Phase 10 finding 20: it was ignored).
        return self.ground_coordinate_dem(ic, dem if dem is not None else self.dem)

    def ground_coordinate_dem(self, ic: ImageCoordinate, dem: Dem) -> GroundCoordinate:
        if not isinstance(dem, SimpleDem):
            raise TypeError(
                "Right now, IgcMsp only works with constant DEMs for SimpleDem"
            )
        return self.ground_coordinate_approx_height(ic, dem.h)

    def ground_coordinate_approx_height(
        self, ic: ImageCoordinate, h: float
    ) -> GroundCoordinate:
        # Note, MSP really is just Ecr rather than a more general CartesianFixed.
        # Although our general ImageGroundConnection supports other planets,
        # the MSP library only supports Earth.
        return Ecr(*self._msp.ground_coordinate_approx_height(ic.line, ic.sample, h))

    def image_coordinate(self, gc: GroundCoordinate) -> ImageCoordinate:
        # Note, MSP really is just Ecr rather than a more general CartesianFixed.
        # Although our general ImageGroundConnection supports other planets,
        # the MSP library only supports Earth.
        gc_ecr = Ecr(gc)
        return ImageCoordinate(*self._msp.image_coordinate([*gc_ecr.position]))

    def cf_look_vector(
        self, ic: ImageCoordinate
    ) -> tuple[CartesianFixedLookVector, CartesianFixed]:
        res = self._msp.cf_look_vector(ic.line, ic.sample)
        return CartesianFixedLookVector(*res[1, :]), Ecr(*res[0, :])

    @classmethod
    def print_plugin_list(cls) -> None:
        """Print the plugin list, a basic diagnostic we use to make sure things
        are working."""
        Msp.msp_print_plugin_list()

    @classproperty
    def plugin_list(cls) -> list[str]:
        """Return the plugin list, as a list of str. Empty if MSP isn't
        available."""
        if not have_msp:
            return []
        return Msp.msp_plugin_list()

    @classproperty
    def model_dict(cls) -> dict[str, list[str]]:
        """Return dict going from a plugin name to the models that plugin
        supports. Empty if MSP isn't available."""
        res = {}
        for p in cls.plugin_list:
            res[p] = Msp.msp_model_list(p)
        return res

    @property
    def file_name(self) -> str:
        return self._msp.file_name()

    @property
    def image_index(self) -> int:
        return self._msp.image_index()

    @property
    def family(self) -> str:
        return self._msp.family()

    @property
    def version(self) -> str:
        return self._msp.version()

    @property
    def model_name(self) -> str:
        return self._msp.model_name()

    @property
    def pedigree(self) -> str:
        return self._msp.pedigree()

    @property
    def image_identifer(self) -> str:
        return self._msp.image_identifer()

    @property
    def sensor_identifer(self) -> str:
        return self._msp.sensor_identifer()

    @property
    def platform_identifer(self) -> str:
        return self._msp.platform_identifer()

    @property
    def collection_identifer(self) -> str:
        return self._msp.collection_identifer()

    @property
    def trajectory_identifer(self) -> str:
        return self._msp.trajectory_identifer()

    @property
    def sensor_type(self) -> str:
        return self._msp.sensor_type()

    @property
    def sensor_mode(self) -> str:
        return self._msp.sensor_mode()

    @property
    def reference_date_time(self) -> str:
        return self._msp.reference_date_time()

    @classmethod
    def check_plugin(
        cls,
        f: pynitf.NitfFile,
        iid1: str,
        plugin: str,
        check_corner: bool = True,
        corner_tol: float = 1.0,
        dist_tol: float = -1,
    ) -> bool:
        """This does a basic check of using the MSP library to read the
        data for a file. This is meant for diagnostic purposes, there are
        all kinds of reasons why a file we generate doesn't work with MSP.
        We can optionally check the corners stored in CSCRNA TRE.

        f should be a pynitf.NitfFile.

        We simple print out information about using this plugin, and then return
        a generic True or False to indicate if the plugin worked. We may want
        to change this over time, but right now this is the interface that makes
        the most sense.

        If the corner_tol is > 0, then if we check the corners we compare against
        that tolerance. Similarly if distance_tol > 0, we check that tolerance.
        If either is <=0, we skip that check."""
        desc = f"file '{f.file_name}' image id '{iid1}' plugin '{plugin}'"
        try:
            iseg = f.iseg_by_iid1(iid1)
            if len(iseg) == 0:
                print("Image id not found in " + desc)
                return False
            if len(iseg) > 1:
                print("More than one image id found in " + desc)
                return False
            iseg = iseg[0]
            segindx = next(t for t, isg in enumerate(f.image_segment) if isg is iseg)
            try:
                igc = cls(f.file_name, None, segindx, plugin, plugin)
            except RuntimeError:
                print("MSP failed to read " + desc)
                return False
            if check_corner:
                t = iseg.find_tre("CSCRNA")
                if len(t) == 0:
                    print("Could not find CSCRNA " + desc)
                    return False
                if len(t) > 1:
                    print("Found more than one CSCRNA " + desc)
                    return False
                t = t[0]
                gpt1 = Geodetic(t.ulcnr_lat, t.ulcnr_long, t.ulcnr_ht)
                gpt2 = Geodetic(t.urcnr_lat, t.urcnr_long, t.urcnr_ht)
                gpt3 = Geodetic(t.lrcnr_lat, t.lrcnr_long, t.lrcnr_ht)
                gpt4 = Geodetic(t.llcnr_lat, t.llcnr_long, t.llcnr_ht)
                ic1 = igc.image_coordinate(gpt1)
                ic2 = igc.image_coordinate(gpt2)
                ic3 = igc.image_coordinate(gpt3)
                ic4 = igc.image_coordinate(gpt4)
                nline = iseg.subheader.nrows
                nsamp = iseg.subheader.ncols
                print("ic1: ", ic1, f" (Expected {0:d}, {0:d})")
                print("ic2: ", ic2, f" (Expected {0:d}, {nsamp:d})")
                print("ic3: ", ic3, f" (Expected {nline:d}, {nsamp:d})")
                print("ic4: ", ic4, f" (Expected {nline:d}, {0:d})")
                gpt1_calc = igc.ground_coordinate_approx_height(
                    ImageCoordinate(0, 0), gpt1.height_reference_surface
                )
                gpt2_calc = igc.ground_coordinate_approx_height(
                    ImageCoordinate(0, nsamp), gpt2.height_reference_surface
                )
                gpt3_calc = igc.ground_coordinate_approx_height(
                    ImageCoordinate(nline, nsamp), gpt3.height_reference_surface
                )
                gpt4_calc = igc.ground_coordinate_approx_height(
                    ImageCoordinate(nline, 0), gpt4.height_reference_surface
                )
                print("dist1: ", distance(gpt1_calc, gpt1), "m")
                print("dist2: ", distance(gpt2_calc, gpt2), "m")
                print("dist3: ", distance(gpt3_calc, gpt3), "m")
                print("dist4: ", distance(gpt4_calc, gpt4), "m")
                print(f"Image {nline:d} x {nsamp:d}")
                if corner_tol > 0:
                    if (
                        abs(ic1.line - 0) > corner_tol
                        or abs(ic1.sample - 0) > corner_tol
                        or abs(ic2.line - 0) > corner_tol
                        or abs(ic2.sample - nsamp) > corner_tol
                        or abs(ic3.line - nline) > corner_tol
                        or abs(ic3.sample - nsamp) > corner_tol
                        or abs(ic4.line - nline) > corner_tol
                        or abs(ic4.sample - 0) > corner_tol
                    ):
                        print("Corner tolerance not met " + desc)
                        return False
                    else:
                        print("Corner tolerance met " + desc)
                if dist_tol > 0:
                    if (
                        distance(gpt1_calc, gpt1) > dist_tol
                        or distance(gpt2_calc, gpt2) > dist_tol
                        or distance(gpt3_calc, gpt3) > dist_tol
                        or distance(gpt4_calc, gpt4) > dist_tol
                    ):
                        print("Distance tolerance not met " + desc)
                        return False
                    else:
                        print("Distance tolerance met " + desc)
            print("MSP succeeded to read " + desc)
            return True
        except RuntimeError as e:
            print("General failure for " + desc)
            print(e)
            return False


__all__ = ["IgcMsp", "have_msp", "nitf_image_size"]
