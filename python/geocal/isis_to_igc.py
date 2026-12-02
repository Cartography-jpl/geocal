from __future__ import annotations

import json
import math
import os
import re
import typing
from typing import Any, Literal, overload

import numpy as np
from geocal_cxx import (
    AttCsattb,
    CalcRaster,
    ConstantSpacingFrameletTimeTable,
    ConstantSpacingTimeTable,
    GdalRasterImage,
    GlasGfmCamera,
    Ipi,
    IpiImageGroundConnection,
    MeasuredTimeTable,
    NoVelocityAberration,
    OrbitDes,
    OrbitListCache,
    PlanetConstant,
    PlanetSimpleDem,
    PosCsephb,
    QuaternionCamera,
    ScaleImage,
    SpiceHelper,
    SpiceKernelList,
    SpicePlanetOrbit,
    SubCamera,
    SubRasterImage,
    Time,
)

from .cxx_shelve import write_shelve
from .isis_support import read_isis_table, read_kernel_from_isis
from .mars_rsm import rsm_context, rsm_hirise, rsm_hrsc
from .priority_handle_set import GeoCalPriorityHandleSet
from .spice_camera import (
    ctx_camera,
    hirise_camera,
    hrsc_camera,
    lro_nac_camera,
    lro_wac_camera,
)
from .spice_igc import SpiceIgc

if typing.TYPE_CHECKING:
    from geocal_cxx import Camera, ImageGroundConnection, RasterImage, Rsm

    # The handlers return an igc, or a pair of igc and rsm if rsm=True
    IsisIgcResult = ImageGroundConnection | tuple[ImageGroundConnection, Rsm]


def _adjust_delta_sample(delta_sample: float, cam_nsamp: int) -> int:
    """Adjust the delta_sample so it evenly divides cam_nsamp. We find the
    number closest to delta_sample that evenly divides cam_nsamp"""
    # This is pretty brute force, but cam_nsamp should be at most ~10K, so
    # this is actually pretty quick to calculate. Might be a more elegant
    # way, but finding divisors is one of those "hard" problems, and just
    # brute forcing it is pretty simple

    # Check if we are already ok. delta_sample is chosen to divide the
    # nominal camera sample number, so this is a good first guess
    if cam_nsamp % delta_sample == 0:
        return int(delta_sample)
    # Note even if cam_nsamp is prime, there will be at least one number
    # in this list because include cam_nsamp in the divisors we try
    ntry = np.arange(2, cam_nsamp + 1)
    ndiv = ntry[np.divmod(cam_nsamp, ntry)[1] == 0]
    # Return the ndiv closest to the delta_sample we started with
    return int(ndiv[np.abs(ndiv - delta_sample).argmin()])


def _subset_camera(cam: Camera, start_sample: int, nsamp: int) -> Camera:
    """Return the camera for the samples start_sample to start_sample + nsamp - 1
    of cam: cam itself if that is all of it, otherwise a SubCamera. A subset of
    the image in the sample direction needs this, so the subset's sample 0 looks
    where the full image's sample start_sample does."""
    full_nsamp = cam.number_sample(0)
    if start_sample == 0 and nsamp == full_nsamp:
        return cam
    if start_sample < 0 or nsamp <= 0 or start_sample + nsamp > full_nsamp:
        raise ValueError(
            f"The subset's samples {start_sample} to {start_sample + nsamp - 1} are outside the camera's {full_nsamp} samples"
        )
    # All the camera's lines (the LRO WAC framelets have several)
    return SubCamera(cam, 0, start_sample, cam.number_line(0), nsamp)


class IsisToIgcHandleSet(GeoCalPriorityHandleSet):
    """Handle set for pds to isis.

    Note this is a bit of overkill, we have little more than a
    switch on INSTRUMENT_ID. But since we already have the machinery
    here, go ahead and put this in place. If nothing else, it allows
    downstream programs to add handles for new instruments.
    """

    def handle_h(
        self,
        h: Any,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist: SpiceKernelList,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        return h.isis_to_igc(isis_img, isis_metadata, klist, **keywords)


# TODO Move common stuff into a base class
# We only have two examples here, so it is a bit hard to know exactly how
# this should be done. But already there is a bit of similarity between
# CTX and HiRISE that could be put into a base class. For now, just
# duplicate code - this is only a few 100 lines anyways. But this really
# should have more of a structure.


class CtxIsisToIgc:
    def igc_to_glas(
        self, igc_r: IpiImageGroundConnection, focal_length: float
    ) -> IpiImageGroundConnection:
        """Convert IGC to a GLAS model."""
        # The time table and orbit isis_to_igc made (time_space and
        # orbit_underlying are theirs, not the base classes')
        tt_r = typing.cast(ConstantSpacingTimeTable, igc_r.ipi.time_table)
        orb_r = typing.cast(OrbitListCache, igc_r.ipi.orbit)
        tspace = tt_r.time_space
        porb = PosCsephb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_5,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        )
        aorb = AttCsattb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            AttCsattb.LAGRANGE,
            AttCsattb.LAGRANGE_7,
            AttCsattb.ATTITUDE_QUALITY_GOOD,
            AttCsattb.ACTUAL,
            AttCsattb.CARTESIAN_FIXED,
        )
        orb_g = OrbitDes(porb, aorb, PlanetConstant.MARS_NAIF_CODE)
        band = 0
        delta_sample = _adjust_delta_sample(100, igc_r.ipi.camera.number_sample(0))
        cam_g = GlasGfmCamera(
            igc_r.ipi.camera, band, delta_sample, "R", 0.65, focal_length * 1e-3
        )
        ipi_g = Ipi(
            orb_g,
            cam_g,
            0,
            igc_r.ipi.time_table.min_time,
            igc_r.ipi.time_table.max_time,
            igc_r.ipi.time_table,
        )
        igc_g = IpiImageGroundConnection(ipi_g, igc_r.dem, igc_r.image)
        igc_g.platform_id = "MRO"
        igc_g.payload_id = "MRO"
        igc_g.sensor_id = "CTX"
        return igc_g

    def isis_to_igc(
        self,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist_in: SpiceKernelList,
        subset: list[int] | None = None,
        glas_gfm: bool = False,
        rsm: bool = False,
        min_height: float = -5000,
        max_height: float = -1500,
        igc_out_fname: str | None = None,
        match_isis: bool = False,
        spice_igc: bool = False,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        idata = isis_metadata["IsisCube"]["Instrument"]
        if idata["InstrumentId"] != "CTX":
            return (False, None)
        # For some reason, spiceinit includes the iak, but leave the
        # ik kernel out. Go ahead and add that, and load the kernels.
        # TODO Might be nice to have a cleaner way to handle this. In
        # particular it would be nice to avoid the hardcoded kernel here.
        t = [
            "$mro/kernels/ik/mro_ctx_v10.ti",
        ]
        t.extend(klist_in.kernel_list)
        klist = SpiceKernelList(t)
        sline = 0
        ssamp = 0
        img: RasterImage
        if subset is not None:
            sline = subset[0]
            ssamp = subset[1]
            img = SubRasterImage(isis_img, subset[0], subset[1], subset[2], subset[3])
        else:
            img = isis_img
        # Note IsisIgc uses LT+S. this is actually *wrong*, see the
        # description of that in IsisIgc. We have this code in place
        # so we can duplicate IsisIgc (e.g., make sure everything else
        # agrees)
        if match_isis:
            orb = SpicePlanetOrbit(
                "MRO", "MRO_CTX", klist, PlanetConstant.MARS_NAIF_CODE, "LT+S"
            )
        else:
            orb = SpicePlanetOrbit(
                "MRO", "MRO_CTX", klist, PlanetConstant.MARS_NAIF_CODE
            )
        tstart = Time.time_sclk(idata["SpacecraftClockCount"], "MRO")
        # 1e-3 is because LINE_EXPOSURE_DURATION is in milliseconds.
        if idata["LineExposureDuration"]["unit"] != "MSEC":
            raise RuntimeError(
                f"Not sure how to handle LineExposureDuration units of {idata['LineExposureDuration']['unit']}"
            )
        tspace = float(idata["LineExposureDuration"]["value"]) * 1e-3
        tspace *= int(idata["SpatialSumming"])
        if subset is not None:
            tstart += sline * tspace
        # The data can be averaged on board. I don't think this would be
        # hard to support, the line exposure should get multiplied (since
        # it is a single line time) and the camera modified. But we should
        # really test this out with some test data first though. For now, just
        # notice that the data has on board averaging and trigger an error
        if int(idata["SpatialSumming"]) != 1:
            raise RuntimeError("We currently only support a sampling factor of 1")
        tt = ConstantSpacingTimeTable(
            tstart, tstart + tspace * (img.number_line - 1), tspace
        )
        dem = PlanetSimpleDem(PlanetConstant.MARS_NAIF_CODE)
        orb_cache = OrbitListCache(orb, tt)
        # The camera starts at the subset's first sample (finding 157)
        start_sample = int(idata["SampleFirstPixel"]) + ssamp
        cam = ctx_camera(start_sample=start_sample, nsamp=img.number_sample)
        if isinstance(cam, SubCamera):
            focal_length = typing.cast(QuaternionCamera, cam.full_camera).focal_length
        else:
            focal_length = cam.focal_length
        if spice_igc:
            return (True, SpiceIgc(orb, cam, tt, img=img))
        ipi = Ipi(orb_cache, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(ipi, dem, img)
        # LT+S already corrects for velocity aberration (LT+S is basically
        # aberration plus light time - so more accurate). Turn off the
        # igc calculation if we are matching ISIS
        if match_isis:
            igc.velocity_aberration = NoVelocityAberration()
        if igc_out_fname is not None:
            write_shelve(igc_out_fname, igc)
        if glas_gfm:
            igc = self.igc_to_glas(igc, focal_length)
        if not rsm:
            return (True, igc)
        else:
            return (
                True,
                (igc, rsm_context(igc, min_height=min_height, max_height=max_height)),
            )


IsisToIgcHandleSet.add_default_handle(CtxIsisToIgc())


class HrscIsisToIgc:
    def igc_to_glas(
        self, igc_r: IpiImageGroundConnection, focal_length: float
    ) -> IpiImageGroundConnection:
        """Convert IGC to a GLAS model."""
        # The orbit isis_to_igc made (orbit_underlying is its, not the
        # base class'). The line time varies (a MeasuredTimeTable): sample
        # the orbit at the mean line time.
        orb_r = typing.cast(OrbitListCache, igc_r.ipi.orbit)
        tt_r = igc_r.ipi.time_table
        tspace = (tt_r.max_time - tt_r.min_time) / (tt_r.max_line - tt_r.min_line + 2)
        porb = PosCsephb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_5,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        )
        aorb = AttCsattb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            AttCsattb.LAGRANGE,
            AttCsattb.LAGRANGE_7,
            AttCsattb.ATTITUDE_QUALITY_GOOD,
            AttCsattb.ACTUAL,
            AttCsattb.CARTESIAN_FIXED,
        )
        orb_g = OrbitDes(porb, aorb, PlanetConstant.MARS_NAIF_CODE)
        band = 0
        delta_sample = _adjust_delta_sample(100, igc_r.ipi.camera.number_sample(0))
        cam_g = GlasGfmCamera(
            igc_r.ipi.camera, band, delta_sample, "R", 0.65, focal_length * 1e-3
        )
        ipi_g = Ipi(
            orb_g,
            cam_g,
            0,
            igc_r.ipi.time_table.min_time,
            igc_r.ipi.time_table.max_time,
            igc_r.ipi.time_table,
        )
        igc_g = IpiImageGroundConnection(ipi_g, igc_r.dem, igc_r.image)
        igc_g.platform_id = "MEX"
        igc_g.payload_id = "MEX"
        igc_g.sensor_id = "HRSC"
        return igc_g

    def isis_to_igc(
        self,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist_in: SpiceKernelList,
        subset: list[int] | None = None,
        glas_gfm: bool = False,
        rsm: bool = False,
        min_height: float = -5000,
        max_height: float = -1500,
        igc_out_fname: str | None = None,
        match_isis: bool = False,
        spice_igc: bool = False,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        """HRSC (Mars Express). The line times come from the cube's
        LineScanTimes table (HRSC changes its line rate during an image), as
        in ISIS's HrscCamera, and the camera is hrsc_camera from the
        instrument kernel. Only the nadir channel (DetectorId
        MEX_HRSC_NADIR) without macro pixel summing is handled: geocal has
        no camera model for the other channels or for summing yet, so those
        raise. (Before P16 S49 this was a copy of the CTX handler, with
        MRO's clock and the CTX camera, and wasn't registered.)"""
        idata = isis_metadata["IsisCube"]["Instrument"]
        if idata["InstrumentId"] != "HRSC":
            return (False, None)
        if idata.get("DetectorId", "MEX_HRSC_NADIR") != "MEX_HRSC_NADIR":
            raise RuntimeError(
                f"HRSC {idata['DetectorId']} isn't supported, only MEX_HRSC_NADIR: geocal has no camera model for the other channels yet"
            )
        summing = int(idata.get("Summing", 1))
        if summing != 1:
            raise RuntimeError(
                f"HRSC with Summing = {summing} isn't supported, only 1: geocal's HRSC camera has no macro pixel summing yet"
            )
        klist_in.load_kernel()
        sline = 0
        ssamp = 0
        img: RasterImage
        if subset is not None:
            sline, ssamp = subset[0], subset[1]
            img = SubRasterImage(isis_img, subset[0], subset[1], subset[2], subset[3])
        else:
            img = isis_img
        # Note IsisIgc uses LT+S. this is actually *wrong*, see the
        # description of that in IsisIgc. We have this code in place
        # so we can duplicate IsisIgc (e.g., make sure everything else
        # agrees)
        if match_isis:
            orb = SpicePlanetOrbit(
                "MEX", "MEX_HRSC_HEAD", klist_in, PlanetConstant.MARS_NAIF_CODE, "LT+S"
            )
        else:
            orb = SpicePlanetOrbit(
                "MEX", "MEX_HRSC_HEAD", klist_in, PlanetConstant.MARS_NAIF_CODE
            )
        tab = read_isis_table(isis_img.file_names[0], "LineScanTimes")
        tlist = hrsc_line_times(
            tab["EphemerisTime"],
            tab["ExposureTime"],
            tab["LineStart"],
            sline,
            img.number_line,
        )
        tt = MeasuredTimeTable(tlist)
        dem = PlanetSimpleDem(PlanetConstant.MARS_NAIF_CODE)
        orb_cache = OrbitListCache(orb, tt)
        cam_full = hrsc_camera()
        cam = _subset_camera(cam_full, ssamp, img.number_sample)
        if spice_igc:
            return (True, SpiceIgc(orb, cam, tt, img=img))
        ipi = Ipi(orb_cache, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(ipi, dem, img)
        # LT+S already corrects for velocity aberration (LT+S is basically
        # aberration plus light time - so more accurate). Turn off the
        # igc calculation if we are matching ISIS
        if match_isis:
            igc.velocity_aberration = NoVelocityAberration()
        if igc_out_fname is not None:
            write_shelve(igc_out_fname, igc)
        if glas_gfm:
            igc = self.igc_to_glas(igc, cam_full.focal_length)
        if not rsm:
            return (True, igc)
        else:
            return (
                True,
                (igc, rsm_hrsc(igc, min_height=min_height, max_height=max_height)),
            )


def hrsc_line_times(
    ephemeris_time: np.ndarray,
    exposure_time: np.ndarray,
    line_start: np.ndarray,
    start_line: int,
    number_line: int,
) -> list[Time]:
    """The times of the centres of lines start_line to start_line +
    number_line - 1 (0 based) of an HRSC image, from its LineScanTimes table
    (one row per line rate: the ephemeris time and line time from the 1 based
    line LineStart on). As ISIS's VariableLineScanCameraDetectorMap, the
    row's time is the start of its first line, so the centre of ISIS line L
    is EphemerisTime + (L - LineStart + 0.5) * ExposureTime."""
    order = np.argsort(line_start)
    ls = np.asarray(line_start)[order]
    et = np.asarray(ephemeris_time, dtype=float)[order]
    ex = np.asarray(exposure_time, dtype=float)[order]
    res = []
    for ln in range(start_line, start_line + number_line):
        isis_line = ln + 1
        k = int(np.searchsorted(ls, isis_line, side="right")) - 1
        if k < 0:
            raise RuntimeError(
                f"HRSC LineScanTimes table starts at line {ls[0]}, after line {isis_line}"
            )
        res.append(Time.time_et(et[k] + (isis_line - ls[k] + 0.5) * ex[k]))
    return res


IsisToIgcHandleSet.add_default_handle(HrscIsisToIgc())


class LroCombineEvenOdd(CalcRaster):
    """The ISIS data is separated into even and odd data. I believe this
    is because the original data is collected that way, and at this stage
    of processing the data hasn't been combined yet. This simple class
    just puts this two together."""

    def __init__(
        self, f_even: RasterImage, f_odd: RasterImage, framelet_size: int
    ) -> None:
        self.f_even = f_even
        self.f_odd = f_odd
        self.framelet_size = framelet_size
        super().__init__(f_even.number_line, f_even.number_sample)

    def calc(self, lstart: int, sstart: int) -> None:
        ln = lstart
        while ln < lstart + self.data.shape[0]:
            frameindex = math.floor(ln / self.framelet_size)
            # The first framelet is "odd" even though we count this
            # a framelet 0. I suppose this is because ISIS uses counting
            # starting at 1
            even = frameindex % 2 == 1
            f_to_read = self.f_even if even else self.f_odd
            lend = (frameindex + 1) * self.framelet_size
            lend = min(lend, lstart + self.data.shape[0])
            self.data[(ln - lstart) : (lend - lstart), :] = f_to_read.read_double(
                ln, sstart, lend - ln, self.data.shape[1]
            )
            self.data[(ln - lstart) : (lend - lstart), :][
                self.data[(ln - lstart) : (lend - lstart), :] < 0
            ] = 0
            ln = lend


class LroWacIsisToIgc:
    def igc_to_glas(
        self, igc_r: IpiImageGroundConnection, focal_length: float
    ) -> IpiImageGroundConnection:
        """Convert IGC to a GLAS model."""
        # The time table and orbit isis_to_igc made (time_space and
        # orbit_underlying are theirs, not the base classes')
        tt_r = typing.cast(ConstantSpacingFrameletTimeTable, igc_r.ipi.time_table)
        orb_r = typing.cast(OrbitListCache, igc_r.ipi.orbit)
        tspace = tt_r.time_space
        porb = PosCsephb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_5,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        )
        aorb = AttCsattb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            AttCsattb.LAGRANGE,
            AttCsattb.LAGRANGE_7,
            AttCsattb.ATTITUDE_QUALITY_GOOD,
            AttCsattb.ACTUAL,
            AttCsattb.CARTESIAN_FIXED,
        )
        orb_g = OrbitDes(porb, aorb, PlanetConstant.MOON_NAIF_CODE)
        band = 0
        delta_line = 2
        delta_sample = _adjust_delta_sample(16, igc_r.ipi.camera.number_sample(0))
        cam_g = GlasGfmCamera(
            igc_r.ipi.camera,
            band,
            delta_line,
            delta_sample,
            "R",
            0.65,
            focal_length * 1e-3,
        )
        ipi_g = Ipi(
            orb_g,
            cam_g,
            0,
            igc_r.ipi.time_table.min_time,
            igc_r.ipi.time_table.max_time,
            igc_r.ipi.time_table,
        )
        igc_g = IpiImageGroundConnection(ipi_g, igc_r.dem, igc_r.image)
        igc_g.platform_id = "LRO"
        igc_g.payload_id = "LRO"
        igc_g.sensor_id = "WAC"
        return igc_g

    def isis_to_igc(
        self,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist: SpiceKernelList,
        subset: list[int] | None = None,
        glas_gfm: bool = False,
        rsm: bool = False,
        min_height: float = -5000,
        max_height: float = -1500,
        igc_out_fname: str | None = None,
        match_isis: bool = False,
        spice_igc: bool = False,
        band: int = 3,
        rad_scale: float | None = 10000,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        """This takes the band number. By convention, we have 1 and 2 as
        the UV bands, 3-7 as the visible bands."""
        idata = isis_metadata["IsisCube"]["Instrument"]
        if idata["InstrumentId"] != "WAC-VIS":
            return (False, None)
        klist.load_kernel()

        # Get basename for file
        bname = re.sub(
            r"(\.vis)?(\.uv)?(\.even)?(\.cal)?\.cub$", "", isis_img.file_names[0]
        )

        # Map band to the filter type
        if band == 1:
            frame = "LRO_LROCWAC_UV_FILTER_1"
            framelet_size = 16
            f_even = GdalRasterImage(bname + ".uv.even.cub", 1)
            f_odd = GdalRasterImage(bname + ".uv.odd.cub", 1)
        elif band == 2:
            frame = "LRO_LROCWAC_UV_FILTER_2"
            framelet_size = 16
            f_even = GdalRasterImage(bname + ".uv.even.cub", 2)
            f_odd = GdalRasterImage(bname + ".uv.odd.cub", 2)
        elif band == 3:
            frame = "LRO_LROCWAC_VIS_FILTER_1"
            framelet_size = 14
            f_even = GdalRasterImage(bname + ".vis.even.cub", 1)
            f_odd = GdalRasterImage(bname + ".vis.odd.cub", 1)
        elif band == 4:
            frame = "LRO_LROCWAC_VIS_FILTER_2"
            framelet_size = 14
            f_even = GdalRasterImage(bname + ".vis.even.cub", 2)
            f_odd = GdalRasterImage(bname + ".vis.odd.cub", 2)
        elif band == 5:
            frame = "LRO_LROCWAC_VIS_FILTER_3"
            framelet_size = 14
            f_even = GdalRasterImage(bname + ".vis.even.cub", 3)
            f_odd = GdalRasterImage(bname + ".vis.odd.cub", 3)
        elif band == 6:
            frame = "LRO_LROCWAC_VIS_FILTER_4"
            framelet_size = 14
            f_even = GdalRasterImage(bname + ".vis.even.cub", 4)
            f_odd = GdalRasterImage(bname + ".vis.odd.cub", 4)
        elif band == 7:
            frame = "LRO_LROCWAC_VIS_FILTER_5"
            framelet_size = 14
            f_even = GdalRasterImage(bname + ".vis.even.cub", 5)
            f_odd = GdalRasterImage(bname + ".vis.odd.cub", 5)
        else:
            raise RuntimeError(f"Unknown band number {band}. Should be 1-7")

        combined_img = LroCombineEvenOdd(f_even, f_odd, framelet_size)
        sline = 0
        ssamp = 0
        nline = combined_img.number_line
        img: RasterImage
        if subset is not None:
            sline = subset[0]
            nline = subset[2]
            # Adjust so this a even multiple of the framelet_size
            sline = int(round(sline / framelet_size)) * framelet_size
            nline = int(round(nline / framelet_size)) * framelet_size
            # The subset's samples too (P16 S50; they were ignored)
            ssamp = subset[1]
            img = SubRasterImage(combined_img, sline, ssamp, nline, subset[3])
        else:
            img = combined_img
        if rad_scale is not None:
            img = ScaleImage(img, rad_scale)
        # Note IsisIgc uses LT+S. this is actually *wrong*, see the
        # description of that in IsisIgc. We have this code in place
        # so we can duplicate IsisIgc (e.g., make sure everything else
        # agrees)
        if match_isis:
            orb = SpicePlanetOrbit(
                "LRO", frame, klist, PlanetConstant.MOON_NAIF_CODE, "LT+S"
            )
        else:
            orb = SpicePlanetOrbit("LRO", frame, klist, PlanetConstant.MOON_NAIF_CODE)
        tstart = Time.time_sclk(idata["SpacecraftClockStartCount"], "LRO")
        tend = Time.time_sclk(idata["SpacecraftClockStopCount"], "LRO")
        if idata["InterframeDelay"]["unit"] != "ms":
            raise RuntimeError(
                f"Not sure how to handle InterframeDelay units of {idata['InterframeDelay']['unit']}"
            )
        if idata["ExposureDuration"]["unit"] != "ms":
            raise RuntimeError(
                f"Not sure how to handle ExposureDuration units of {idata['InterframeDelay']['unit']}"
            )
        edur = float(idata["ExposureDuration"]["value"]) * 1e-3
        tspace = float(idata["InterframeDelay"]["value"]) * 1e-3
        # This is what ISIS does. This is probably sensible
        tstart += edur / 2.0
        # Handle subsetting
        tstart += sline / framelet_size * tspace
        tend = tstart + nline / framelet_size * tspace
        tt = ConstantSpacingFrameletTimeTable(tstart, tend, framelet_size, tspace)
        dem = PlanetSimpleDem(PlanetConstant.MOON_NAIF_CODE)
        orb_cache = OrbitListCache(orb, tt)
        cam_full = lro_wac_camera(band, idata["InstrumentModeId"])
        # The camera starts at the subset's first sample, as for the other
        # instruments (findings 71 and 157)
        cam = _subset_camera(cam_full, ssamp, img.number_sample)
        if spice_igc:
            return (True, SpiceIgc(orb, cam, tt, img=img))
        ipi = Ipi(orb_cache, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(ipi, dem, img)
        # LT+S already corrects for velocity aberration (LT+S is basically
        # aberration plus light time - so more accurate). Turn off the
        # igc calculation if we are matching ISIS
        if match_isis:
            igc.velocity_aberration = NoVelocityAberration()
        if igc_out_fname is not None:
            # Can't write out the LroCombineEvenOdd, so just chop off
            # before saving
            img = igc.image
            igc.image = None
            write_shelve(igc_out_fname, igc)
            igc.image = img
        if glas_gfm:
            igc = self.igc_to_glas(igc, cam_full.focal_length)
        if not rsm:
            return (True, igc)
        else:
            raise RuntimeError("We don't support RSM for LRO WAC")


IsisToIgcHandleSet.add_default_handle(LroWacIsisToIgc())


class LroNacIsisToIgc:
    def igc_to_glas(
        self, igc_r: IpiImageGroundConnection, focal_length: float
    ) -> IpiImageGroundConnection:
        """Convert IGC to a GLAS model."""
        # The time table and orbit isis_to_igc made (time_space and
        # orbit_underlying are theirs, not the base classes')
        tt_r = typing.cast(ConstantSpacingTimeTable, igc_r.ipi.time_table)
        orb_r = typing.cast(OrbitListCache, igc_r.ipi.orbit)
        tspace = tt_r.time_space
        porb = PosCsephb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_5,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        )
        aorb = AttCsattb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            AttCsattb.LAGRANGE,
            AttCsattb.LAGRANGE_7,
            AttCsattb.ATTITUDE_QUALITY_GOOD,
            AttCsattb.ACTUAL,
            AttCsattb.CARTESIAN_FIXED,
        )
        orb_g = OrbitDes(porb, aorb, PlanetConstant.MOON_NAIF_CODE)
        band = 0

        delta_sample = _adjust_delta_sample(8, igc_r.ipi.camera.number_sample(0))
        cam_g = GlasGfmCamera(
            igc_r.ipi.camera, band, delta_sample, "R", 0.65, focal_length * 1e-3
        )
        ipi_g = Ipi(
            orb_g,
            cam_g,
            0,
            igc_r.ipi.time_table.min_time,
            igc_r.ipi.time_table.max_time,
            igc_r.ipi.time_table,
        )
        igc_g = IpiImageGroundConnection(ipi_g, igc_r.dem, igc_r.image)
        igc_g.platform_id = "LRO"
        igc_g.payload_id = "LRO"
        igc_g.sensor_id = "NAC"
        return igc_g

    def isis_to_igc(
        self,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist: SpiceKernelList,
        subset: list[int] | None = None,
        glas_gfm: bool = False,
        rsm: bool = False,
        min_height: float = -5000,
        max_height: float = -1500,
        igc_out_fname: str | None = None,
        match_isis: bool = False,
        spice_igc: bool = False,
        rad_scale: float | None = 100,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        idata = isis_metadata["IsisCube"]["Instrument"]
        if idata["InstrumentId"] == "NACL":
            typ = "left"
            frame = "LRO_LROCNACL"
            bname = "INS-85600_"
        elif idata["InstrumentId"] == "NACR":
            typ = "right"
            frame = "LRO_LROCNACR"
            bname = "INS-85610_"
        else:
            return (False, None)
        typ = idata["FrameId"].lower()
        klist.load_kernel()

        sline = 0
        ssamp = 0
        img: RasterImage
        if subset is not None:
            sline, ssamp = subset[0], subset[1]
            img = SubRasterImage(isis_img, subset[0], subset[1], subset[2], subset[3])
        else:
            img = isis_img
        if rad_scale is not None:
            img = ScaleImage(img, rad_scale)
        # Note IsisIgc uses LT+S. this is actually *wrong*, see the
        # description of that in IsisIgc. We have this code in place
        # so we can duplicate IsisIgc (e.g., make sure everything else
        # agrees)
        if match_isis:
            # lro_instrumentAddendum_v04.ti has a note about the
            # LT correction, and I believe it turns this off for ISIS.
            # For the NAC and WAC, we don't have the LT+S in ISIS
            orb = SpicePlanetOrbit(
                "LRO", frame, klist, PlanetConstant.MOON_NAIF_CODE, "LT+S"
            )
        else:
            orb = SpicePlanetOrbit("LRO", frame, klist, PlanetConstant.MOON_NAIF_CODE)
        # Time correction stuff found in lro_instrumentAddendum_v04.ti
        ctoff = SpiceHelper.kernel_data_double(bname + "CONSTANT_TIME_OFFSET")
        aproll = SpiceHelper.kernel_data_double(bname + "ADDITIONAL_PREROLL")
        alerr = SpiceHelper.kernel_data_double(bname + "ADDITIVE_LINE_ERROR")
        mlerr = SpiceHelper.kernel_data_double(bname + "MULTIPLI_LINE_ERROR")
        tstart = Time.time_sclk(idata["SpacecraftClockPrerollCount"], "LRO")
        if idata["LineExposureDuration"]["unit"] != "ms":
            raise RuntimeError(
                f"Not sure how to handle LineExposureDuration units of {idata['LineExposureDuration']['unit']}"
            )
        tspace = float(idata["LineExposureDuration"]["value"]) * 1e-3
        tspace *= 1 + mlerr
        tspace += alerr
        tstart += aproll * tspace
        tstart += ctoff
        # A subset starts at its first line (finding 71)
        tstart += sline * tspace
        spatial_summing = int(idata["SpatialSumming"])
        tt = ConstantSpacingTimeTable(
            tstart, tstart + tspace * (img.number_line - 1), tspace
        )
        dem = PlanetSimpleDem(PlanetConstant.MOON_NAIF_CODE)
        orb_cache = OrbitListCache(orb, tt)
        cam_full = lro_nac_camera(typ, spatial_summing=spatial_summing)
        # and at its first sample (finding 71)
        cam = _subset_camera(cam_full, ssamp, img.number_sample)
        if spice_igc:
            return (True, SpiceIgc(orb, cam, tt, img=img))
        ipi = Ipi(orb_cache, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(ipi, dem, img)
        # LT+S already corrects for velocity aberration (LT+S is basically
        # aberration plus light time - so more accurate). Turn off the
        # igc calculation if we are matching ISIS
        if match_isis:
            igc.velocity_aberration = NoVelocityAberration()
        if igc_out_fname is not None:
            write_shelve(igc_out_fname, igc)
        if glas_gfm:
            igc = self.igc_to_glas(igc, cam_full.focal_length)
        if not rsm:
            return (True, igc)
        else:
            raise RuntimeError("We don't support RSM for LRO NAC")


IsisToIgcHandleSet.add_default_handle(LroNacIsisToIgc())


class HiriseIsisToIgc:
    """Note that the HiRISE data is small floating point numbers. We
    scale to get a reasonable looking image."""

    def __init__(self, rad_scale: float | None = 10000) -> None:
        self.rad_scale = rad_scale

    def igc_to_glas(
        self, igc_r: IpiImageGroundConnection, focal_length: float
    ) -> IpiImageGroundConnection:
        """Convert IGC to a GLAS model."""
        # The time table and orbit isis_to_igc made (time_space and
        # orbit_underlying are theirs, not the base classes')
        tt_r = typing.cast(ConstantSpacingTimeTable, igc_r.ipi.time_table)
        orb_r = typing.cast(OrbitListCache, igc_r.ipi.orbit)
        tspace = tt_r.time_space
        porb = PosCsephb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            PosCsephb.LAGRANGE,
            PosCsephb.LAGRANGE_5,
            PosCsephb.EPHEMERIS_QUALITY_GOOD,
            PosCsephb.ACTUAL,
            PosCsephb.CARTESIAN_FIXED,
        )
        aorb = AttCsattb(
            orb_r.orbit_underlying,
            igc_r.ipi.time_table.min_time - 10 * tspace,
            igc_r.ipi.time_table.max_time + 10 * tspace,
            tspace,
            AttCsattb.LAGRANGE,
            AttCsattb.LAGRANGE_7,
            AttCsattb.ATTITUDE_QUALITY_GOOD,
            AttCsattb.ACTUAL,
            AttCsattb.CARTESIAN_FIXED,
        )
        orb_g = OrbitDes(porb, aorb, PlanetConstant.MARS_NAIF_CODE)
        band = 0
        delta_sample = 2048 / 16
        delta_sample = _adjust_delta_sample(
            delta_sample, igc_r.ipi.camera.number_sample(0)
        )
        cam_g = GlasGfmCamera(
            igc_r.ipi.camera, band, delta_sample, "R", 0.7, focal_length * 1e-3
        )
        ipi_g = Ipi(
            orb_g,
            cam_g,
            0,
            igc_r.ipi.time_table.min_time,
            igc_r.ipi.time_table.max_time,
            igc_r.ipi.time_table,
        )
        igc_g = IpiImageGroundConnection(ipi_g, igc_r.dem, igc_r.image)
        igc_g.platform_id = "MRO"
        igc_g.payload_id = "MRO"
        igc_g.sensor_id = "HIRISE"
        return igc_g

    def isis_to_igc(
        self,
        isis_img: GdalRasterImage,
        isis_metadata: dict[str, Any],
        klist: SpiceKernelList,
        subset: list[int] | None = None,
        glas_gfm: bool = False,
        rsm: bool = False,
        min_height: float = -5000,
        max_height: float = -1500,
        igc_out_fname: str | None = None,
        match_isis: bool = False,
        spice_igc: bool = False,
        **keywords: Any,
    ) -> tuple[bool, IsisIgcResult | None]:
        idata = isis_metadata["IsisCube"]["Instrument"]
        if idata["InstrumentId"] != "HIRISE":
            return (False, None)
        sline = 0
        ssamp = 0
        img: RasterImage
        if subset is not None:
            sline, ssamp = subset[0], subset[1]
            img = SubRasterImage(isis_img, subset[0], subset[1], subset[2], subset[3])
        else:
            img = isis_img
        if self.rad_scale is not None:
            img = ScaleImage(img, self.rad_scale)
        klist.load_kernel()
        # Note IsisIgc uses LT+S. this is actually *wrong*, see the
        # description of that in IsisIgc. We have this code in place
        # so we can duplicate IsisIgc (e.g., make sure everything else
        # agrees)
        if match_isis:
            orb = SpicePlanetOrbit(
                "MRO",
                "MRO_HIRISE_OPTICAL_AXIS",
                klist,
                PlanetConstant.MARS_NAIF_CODE,
                "LT+S",
            )
        else:
            orb = SpicePlanetOrbit(
                "MRO", "MRO_HIRISE_OPTICAL_AXIS", klist, PlanetConstant.MARS_NAIF_CODE
            )
        # There are two kinds of spacecraft clocks. The normal
        # resolution is "MRO", the high resolution is for NAIF ID
        # -74999. We have high resolution for HIRISE
        tstart = Time.time_sclk(idata["SpacecraftClockStartCount"], "-74999")
        # Hirise does a TDI, which means it collects a line multiple times
        # and sums it to reduce noise. We have to adjust the start times
        # for this.
        # I got this from the ISIS code, originally comes from
        # https://hirise-pds.lpl.arizona.edu/PDS/DOCUMENT/HIRISE_EDR_SIS.PDF
        unbinned_rate = (74.0 + float(idata["DeltaLineTimerCount"]) / 16) / 1e6
        tstart -= unbinned_rate * (float(idata["Tdi"]) / 2 - 0.5)
        tstart += unbinned_rate * (float(idata["Summing"]) / 2 - 0.5)

        if idata["LineExposureDuration"]["unit"] != "MICROSECONDS":
            raise RuntimeError(
                f"Not sure how to handle LineExposureDuration units of {idata['LineExposureDuration']['unit']}"
            )
        tspace = float(idata["LineExposureDuration"]["value"]) * 1e-6
        # A subset starts at its first line (finding 71)
        tstart += sline * tspace
        # This is the CCD number. This comes through the "CCD Processing and
        # Memory Modules (CPMM) IDS". Mapping is found in mro_hirise_v12.ti,
        # we don't bother reading this from the SPICE kernels since this is
        # just a fixed mapping.
        ccd_number = [0, 1, 2, 3, 12, 4, 10, 11, 5, 13, 6, 7, 8, 9][
            int(idata["CpmmNumber"])
        ]
        tt = ConstantSpacingTimeTable(
            tstart, tstart + tspace * (img.number_line - 1), tspace
        )
        dem = PlanetSimpleDem(PlanetConstant.MARS_NAIF_CODE)
        orb_cache = OrbitListCache(orb, tt)
        # The binning and TDI of the image (P16 S51: the camera was always
        # unbinned with TDI 128, so a binned image raised below and another
        # TDI was off in line)
        cam_full = hirise_camera(
            ccd_number, bin_mode=int(idata["Summing"]), tdi_mode=int(idata["Tdi"])
        )
        if subset is None and img.number_sample != cam_full.number_sample(0):
            raise RuntimeError(
                f"The image has {img.number_sample} samples, but the HiRISE camera has {cam_full.number_sample(0)} samples. These need to match"
            )
        # and at its first sample (finding 71)
        cam = _subset_camera(cam_full, ssamp, img.number_sample)
        if spice_igc:
            return (True, SpiceIgc(orb, cam, tt, img=img))
        ipi = Ipi(orb_cache, cam, 0, tt.min_time, tt.max_time, tt)
        igc = IpiImageGroundConnection(ipi, dem, img)
        # LT+S already corrects for velocity aberration (LT+S is basically
        # aberration plus light time - so more accurate). Turn off the
        # igc calculation if we are matching ISIS
        if match_isis:
            igc.velocity_aberration = NoVelocityAberration()
        if igc_out_fname is not None:
            write_shelve(igc_out_fname, igc)
        if glas_gfm:
            igc = self.igc_to_glas(igc, cam_full.focal_length)
        if not rsm:
            return (True, igc)
        else:
            return (
                True,
                (igc, rsm_hirise(igc, min_height=min_height, max_height=max_height)),
            )


IsisToIgcHandleSet.add_default_handle(HiriseIsisToIgc())


@overload
def isis_to_igc(
    isis_fname: str | os.PathLike[str], *, rsm: Literal[True], **keywords: Any
) -> tuple[ImageGroundConnection, Rsm]: ...
@overload
def isis_to_igc(
    isis_fname: str | os.PathLike[str],
    *,
    rsm: Literal[False] = False,
    **keywords: Any,
) -> ImageGroundConnection: ...
def isis_to_igc(isis_fname: str | os.PathLike[str], **keywords: Any) -> IsisIgcResult:
    """Create an IGC for the given ISIS cube file. This should have
    already had spiceinit run on it (e.g., you called pds_to_isis).

    The specific options for each IGC depends on the type, but some
    of the keywords we have are:

    band - If there are multiple bands, select which one to use. By convention
    this is 1 based.

    subset - You can supply a subset if desired, this should be an array of
    [Lstart, Sstart, Number_line, Number_sample].

    glas_gfm - The default is to return a IGC that includes the native
    Spice orbit/ camera model, etc, but you can request a GLAS/GFM
    model instead.

    rsm, min_height, max_height - You can also request a RSM, in which
    case a pair of igc,rsm gets returned. I'm not 100% sure of this
    interface, but the details of making the RSM depends on the
    specific instrument so for now this is how we do this. For the
    RSM, you can pass in the min and max height to use. This has no
    impact on the IGC.

    igc_out_fname - You can optionally write the full IGC out as a shelve
    file by supplying igc_out_fname

    match_isis - ISIS incorrectly calculate the light time based on
    the center of the target (e.g., mars center) rather than the
    surface. You can request that we use the same calculation as
    ISIS. This is *wrong*, but it can be useful for testing to make
    the same wrong calculation. This allows us to compare everything
    else (e.g., camera model, timing).

    Spice_igc - If true return a SpiceIgc.
    """
    f = GdalRasterImage(isis_fname)
    d = json.loads(f.metadata_list("json:ISIS3")[0])
    klist = read_kernel_from_isis(isis_fname)
    return IsisToIgcHandleSet.default_handle_set().handle(f, d, klist, **keywords)


__all__ = ["IsisToIgcHandleSet", "isis_to_igc"]
