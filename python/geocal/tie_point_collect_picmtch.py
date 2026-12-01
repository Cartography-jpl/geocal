from __future__ import annotations

import os
import tempfile
import typing
from pathlib import Path
from typing import Any

from geocal_cxx import (
    IbisFile,
    IgcMapProjected,
    ImageCoordinate,
    TiePoint,
    TiePointCollection,
    VicarImageCoordinate,
    VicarLiteRasterImage,
    VicarRasterImage,
)

from .misc import makedirs_p
from .mmap_file import mmap_file

if typing.TYPE_CHECKING:
    from geocal_cxx import Dem, IgcCollection, MapInfo
from .vicar_interface import VicarInterface


class _tpcol(VicarInterface):
    """Call picmtch5 like we do for gtpwarp, but don't actually do
    the warping. We then pull out the results to supply as tiepoints.
    """

    def __init__(
        self,
        img1_fname: str | os.PathLike[str],
        img2_fname: str | os.PathLike[str],
        fftgrid: tuple[int, int] = (42, 42),
        fftsize: int = 256,
        magnify: float = 4.0,
        magmin: float = 2.0,
        toler: float = 1.5,
        redo: int = 36,
        search: int | None = None,
        ffthalf: int = 2,
        seed: int = 562,
        autofit: int = 14,
        thr_res: float = 10.0,
        log_file: str | os.PathLike[str] | None = None,
        run_dir_name: str | None = None,
        quiet: bool = True,
    ) -> None:
        VicarInterface.__init__(self)
        self.title = "tpcol"
        self.log_file = Path(log_file) if log_file is not None else None
        self.run_dir_name = Path(run_dir_name) if run_dir_name is not None else None
        self.input = [Path(img1_fname), Path(img2_fname)]
        self.print_output = not quiet
        # If there two image are significantly different in resolution, we get
        # better results by having the lower resolution image be the first
        # on in the match list. Controlled by ref_lowres flag.
        ref_lowres = "n"
        img1_res = VicarLiteRasterImage(str(img1_fname)).map_info.resolution_meter
        img2_res = VicarLiteRasterImage(str(img2_fname)).map_info.resolution_meter
        if 1.1 * img1_res < img2_res:
            ref_lowres = "y"
        self.before_body = """
local toler real
local redo int
local magmin real
local magnify real
local bigtoler real
local fftgrid1 int
local fftgrid2 int
local ffthalf int
local seed int
local fftsize int
local search int
local autofit int
local inp string
local ref string
local ref_res string
local out string
local thr_res real
local l1 real
local s1 real
local l2 real
local s2 real
local l3 real
local s3 real
local l4 real
local s4 real

local magshrk string

local xqxqgrid1 string
local xqxqgrid2 string
local xqxqgrid3 string
local img1 string
local img2 string
local ref_lowres string
local ref_resf string
"""
        self.cmd = f"let toler = {toler:f}\n"
        self.cmd += f'let ref_lowres = "{ref_lowres}"\n'
        self.cmd += f'let inp = "{os.path.basename(str(img1_fname))}"\n'
        self.cmd += f'let ref = "{os.path.basename(str(img2_fname))}"\n'
        # Not currently used. This is a parameter that appears in
        # gtpwarp, so we'll carry it. But for now this is just an empty
        # value.
        self.cmd += 'let ref_res = ""\n'
        self.cmd += f"let fftgrid1 = {fftgrid[0]:d}\n"
        self.cmd += f"let fftgrid2 = {fftgrid[1]:d}\n"
        self.cmd += f"let seed = {seed:d}\n"
        self.cmd += f"let magmin = {magmin:f}\n"
        self.cmd += f"let magnify = {magnify:f}\n"
        self.cmd += f"let fftsize = {fftsize:d}\n"
        self.cmd += f"let search = {fftsize if search is None else search:d}\n"
        self.cmd += f"let autofit = {autofit:d}\n"
        self.cmd += f"let redo = {redo:d}\n"
        self.cmd += f"let ffthalf = {ffthalf:d}\n"
        self.cmd += f"let thr_res = {thr_res:f}\n"
        self.cmd += 'let out = "tpcol.ibis"\n'
        self.cmd += """
let bigtoler = toler*4.0

let xqxqgrid1 = "xqxqgrid1qq"
let xqxqgrid2 = "xqxqgrid2qq"
let xqxqgrid3 = "xqxqgrid3qq"

!  do the picmtch5

if (ref_lowres="n")
   let img1="&inp"
   let img2="&ref"
else
   let img1="&ref"
   let img2="&inp"
end-if
if (ref_res="")
   let ref_resf=ref
else
   let ref_resf=ref_res
end-if

imcorner (&img1,&img2) line1=l1 samp1=s1 line2=l2 samp2=s2 +
      line3=l3 samp3=s3 line4=l4 samp4=s4 inside=0              !note, alz
gengrid2 out=&xqxqgrid1 ncol=21 nah=&fftgrid1 nav=&fftgrid2 +
     l1=&l1 s1=&s1 l2=&l2 s2=&s2 l3=&l3 s3=&s3 l4=&l4 s4=&s4
mf3 &xqxqgrid1 f="c11=@rand" seed=&seed
sort &xqxqgrid1 sortcol=11
if (magmin<magnify)
   let magshrk="y"
else
   let magshrk="n"
end-if

picmtch5 (&img1,&img2,&xqxqgrid1) fftsize=&fftsize search=&search +
     minsrch=&fftsize magnify=(&magnify,&magnify) +
     pred=linear autofit=&autofit redo=&redo magmin=(&magmin,&magmin) +
     magshrk=&magshrk ffthalf=&ffthalf thr_res=&thr_res
! Swap if necessary so columns 3,4 are for inp and 6,7 are for ref
if (ref_lowres="y")
   mf3 &xqxqgrid1 func="c14=c3$c15=c4"
   mf3 &xqxqgrid1 func="c3=c6$c4=c7$c6=c14$c7=c15"
end-if
rowop2 &xqxqgrid1 &xqxqgrid2 keycol=9 range=(-100000,-1) 'delete

!  calculate the distortion (oldline,oldsamp)

gtproj2 (&xqxqgrid2,&inp,&ref_resf) incol=(3,4) outcol=(14,15) 'image

!  apply very tolerant ibislsq to remove very bad picmtchs

mf3 &xqxqgrid2 func="c5=1.0$c19=c3*c3$c20=c3*c4$c21=c4*c4"
ibislsq2 &xqxqgrid2 indcol=(3,4,5,19,20,21)  depcol=6 rescol=16
ibislsq2 &xqxqgrid2 indcol=(3,4,5,19,20,21)  depcol=7 rescol=17
mf3 &xqxqgrid2 func="c18=@sqrt(c16*c16+c17*c17)"
rowop2 &xqxqgrid2 &xqxqgrid3 keycol=18 range=(0.0,&bigtoler) 'select

!  apply stricter ibislsq to remove picmtchs above toler parameter

mf3 &xqxqgrid3 func="c5=1.0$c19=c3*c3$c20=c3*c4$c21=c4*c4"
ibislsq2 &xqxqgrid3 indcol=(3,4,5,19,20,21)  depcol=6 rescol=16
ibislsq2 &xqxqgrid3 indcol=(3,4,5,19,20,21)  depcol=7 rescol=17
mf3 &xqxqgrid3 func="c18=@sqrt(c16*c16+c17*c17)"
rowop2 &xqxqgrid3 &out keycol=18 range=(0.0,&toler) 'select

! If necessary, convert tiepoint from pixels in ref file to higher resolution
! ref_resf
if (ref_lowres="y")
  pixmap (&out,&ref) mapcols=(16,17) pixcols=(6,7) 'pixtomap
  pixmap (&out,&ref_resf) mapcols=(16,17) pixcols=(6,7) 'maptopix
end-if
"""
        self.timing = False
        if self.run_dir_name is not None:
            self.keep_run_dir = True
        self.vicar_run()

    def post_run(self) -> None:
        f = IbisFile("tpcol.ibis")
        ln1 = f.column(2)[:]
        smp1 = f.column(3)[:]
        ln2 = f.column(5)[:]
        smp2 = f.column(6)[:]
        # z1 = f.column(4)[:]
        # z2 = f.column(7)[:]
        self.res = [
            (
                ImageCoordinate(VicarImageCoordinate(ln1[i], smp1[i])),
                ImageCoordinate(VicarImageCoordinate(ln2[i], smp2[i])),
            )
            for i in range(f.number_row)
        ]


class TiePointCollectPicmtch:
    def __init__(
        self,
        igc_collection: IgcCollection,
        surface_image_fname: list[str | None],
        image_index1: int = 0,
        image_index2: int = -1,
        ref_image_fname: str | None = None,
        ref_dem: Dem | None = None,
        fftsize: int = 256,
        magnify: float = 4.0,
        magmin: float = 2.0,
        toler: float = 1.5,
        redo: int = 36,
        ffthalf: int = 2,
        seed: int = 562,
        autofit: int = 14,
        thr_res: float = 10.0,
        map_info: MapInfo | None = None,
        grid_spacing: int = 10,
        search: int | None = None,
        log_file: str | os.PathLike[str] | None = None,
        run_dir_name: str | None = None,
        quiet: bool = True,
    ) -> None:
        """This sets up for doing a tie point collection, using pictmtch5.
        This is similar to TiePointCollect.

        Note a limitation of pictmtch5 is that we can match exactly 2 images,
        and the images *must* be surface projected (unlike TiePointCollect where
        this is just optional).

        Rather than passing in the surface and reference image as RasterImage
        objects, an explicit VICAR file name needs to be supplied.

        It is not uncommon to need to create the VICAR surface image just for
        the purpose of doing the tie-point. If desired, this class can create
        these images as part of the temporary run directory (or the
        run_dir_name if passed in). If this is a temporary directory, it
        will be removed when we are done with this object. The mapinfo to
        use can be passed in, the default is to use the first image we find
        to supply the mapinfo. We extend the mapinfo as needed to cover the
        projected image.  The grid spacing to use can also be passed in.
        You don't generally need this to be a fine as you'd have for a final
        ortho product, so the default is every 10th pixel.

        To have the surface data generated, pass in the surface_image_fname
        as None.

        The second image can other be a second igc from the igc_collection, or
        a reference image. The difference is for the reference image that we
        produce a Gcp.

        We match like gtpwarp, so you can pass in all the standard gtpwarp
        options.

        fftsize - The size of the FFT window (default 256)
        search - The search area (default is fftsize)
        magnify - Enlarge footprint of fft window by this factor.
        magmin - Minimum magnifier as correlation proceeds
        toler - Tolerance for accepting tiepoints
        redo - At end of matching, this number of points will be redone
        ffthalf - 0 = no halving of fftsize near edge,
                  1 = single halving of fftsize near edge
                  2 = double halving of fftsize near edge
        seed - seed for randomizing picmtch5 grid

        If quiet is False, then we write the output to stdout as a we
        process. This can be useful to view the status as we process.
        """
        self.igc_collection = igc_collection
        self.surface_image_fname = list(surface_image_fname)
        self.image_index1 = image_index1
        self.image_index2 = image_index2
        self.ref_image_fname = ref_image_fname
        self.quiet = quiet
        if ref_dem is None:
            self.ref_dem = self.igc_collection.dem(image_index1)
        else:
            self.ref_dem = ref_dem
        self.fftsize = fftsize
        self.search = search
        self.magnify = magnify
        self.magmin = magmin
        self.toler = toler
        self.redo = redo
        self.ffthalf = ffthalf
        self.seed = seed
        self.autofit = autofit
        self.thr_res = thr_res
        self.log_file = Path(log_file) if log_file is not None else None
        self.run_dir_name = run_dir_name
        if (self.image_index2 >= 0 and self.ref_image_fname is not None) or (
            self.image_index2 < 0 and self.ref_image_fname is None
        ):
            raise RuntimeError(
                "Need to either supply a ref_image_fname or an image_index2, but not both"
            )
        # surface_image_fname is indexed by image index (as in
        # tie_point_grid), so look at image_index1 and image_index2, not
        # at positions 0 and 1 (candidate K15)
        for idx in (image_index1, image_index2):
            if idx >= len(self.surface_image_fname):
                raise ValueError(
                    f"surface_image_fname has {len(self.surface_image_fname)} entries, "
                    f"but image index {idx} is used. It is indexed by image index, "
                    "with None for an image to project"
                )
        need1 = self.surface_image_fname[image_index1] is None
        need2 = image_index2 >= 0 and self.surface_image_fname[image_index2] is None
        # Generate surface image if needed
        if need1 or need2:
            if self.run_dir_name is not None:
                makedirs_p(self.run_dir_name)
            else:
                self.tempdir = tempfile.TemporaryDirectory(dir="./")
                self.run_dir_name = self.tempdir.name
        if need1:
            if map_info is not None:
                mi = map_info
                mi = self.igc_collection.image_ground_connection(image_index1).cover(mi)
            elif image_index2 >= 0:
                if need2:
                    raise RuntimeError(
                        "Need to either supply one of the surface_image_fname or a map_info to generate surface image"
                    )
                fname2 = self.surface_image_fname[image_index2]
                assert fname2 is not None
                mi = VicarLiteRasterImage(fname2).map_info
            else:
                raise RuntimeError(
                    "Need a map_info to generate the surface image when matching to a reference image"
                )
            self._proj_img(image_index1, mi, grid_spacing)
        if need2:
            fname1 = self.surface_image_fname[image_index1]
            assert fname1 is not None
            mi = VicarLiteRasterImage(fname1).map_info
            self._proj_img(image_index2, mi, grid_spacing)

    def _proj_img(self, index: int, mi: MapInfo, grid_spacing: int) -> None:
        # Set in __init__ before we need to project images
        assert self.run_dir_name is not None
        igc = self.igc_collection.image_ground_connection(index)
        igc_proj = IgcMapProjected(mi, igc, grid_spacing, -1, False)
        fname = self.run_dir_name + f"/img{index:d}_surf.img"
        self.surface_image_fname[index] = fname
        out = VicarRasterImage(fname, igc_proj.map_info, "HALF")
        out.close()
        m = mmap_file(self.surface_image_fname[index], mode="r+")
        m[:, :] = igc_proj.read(0, 0, igc_proj.number_line, igc_proj.number_sample)

    @property
    def number_image(self) -> int:
        return self.igc_collection.number_image

    def tie_point_grid(
        self, num_x: int, num_y: int, diagnostic: Any = None
    ) -> TiePointCollection:
        """Return a grid of tie points. Note that we may be missing results
        for particular grid points if matching isn\'t successful."""
        img1_fname = self.surface_image_fname[self.image_index1]
        if self.image_index2 >= 0:
            img2_fname = self.surface_image_fname[self.image_index2]
        else:
            img2_fname = self.ref_image_fname
        # Filled in by __init__
        assert img1_fname is not None and img2_fname is not None
        tpcollect = _tpcol(
            img1_fname,
            img2_fname,
            fftgrid=(num_y, num_x),
            fftsize=self.fftsize,
            search=self.search,
            magnify=self.magnify,
            magmin=self.magmin,
            toler=self.toler,
            redo=self.redo,
            ffthalf=self.ffthalf,
            seed=self.seed,
            autofit=self.autofit,
            thr_res=self.thr_res,
            log_file=self.log_file,
            run_dir_name=self.run_dir_name,
            quiet=self.quiet,
        )
        tpcol = TiePointCollection()
        img1 = VicarLiteRasterImage(str(img1_fname))
        img2 = VicarLiteRasterImage(str(img2_fname))
        dem1 = self.igc_collection.dem(self.image_index1)
        if self.image_index2 >= 0:
            dem2 = self.igc_collection.dem(self.image_index2)
        else:
            dem2 = self.ref_dem
        id = 1
        for sic1, sic2 in tpcollect.res:
            tp = TiePoint(self.igc_collection.number_image)
            tp.id = id
            id += 1
            gp1 = img1.ground_coordinate(sic1, dem1)
            ic1 = self.igc_collection.image_coordinate(self.image_index1, gp1)
            tp.image_coordinate(self.image_index1, ic1)
            if self.ref_image_fname:
                tp.is_gcp = True
                tp.ground_location = img2.ground_coordinate(sic2, dem2).convert_to_cf()
            else:
                # sic2 is a coordinate in the second surface image, which
                # can be on another map than the first (candidate K15)
                gp2 = img2.ground_coordinate(sic2, dem2)
                ic2 = self.igc_collection.image_coordinate(self.image_index2, gp2)
                tp.image_coordinate(self.image_index2, ic2)
                tp.ground_location = img2.ground_coordinate(sic2, dem2).convert_to_cf()
            tpcol.append(tp)
        return tpcol


__all__ = ["TiePointCollectPicmtch"]
