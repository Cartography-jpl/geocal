"""Finding 104 through RsmImageGroundConnection: geocal's single-section grid
read back from the NITF (rsm_grid.ntf, from rsm_fit_msp_compare.py) against MSP."""
import pynitf, geocal  # noqa: F401
from geocal import IgcMsp, ImageCoordinate, RsmImageGroundConnection, SimpleDem, MemoryRasterImage
rsm = pynitf.NitfFile("rsm_grid.ntf").image_segment[0].rsm
print("read back line range", rsm.rsm_base.min_line, rsm.rsm_base.max_line,
      "sample range", rsm.rsm_base.min_sample, rsm.rsm_base.max_sample)
igc = RsmImageGroundConnection(rsm, SimpleDem(105), MemoryRasterImage(3744, 5616))
msp = IgcMsp("rsm_grid.ntf")
ok = bad = 0
for ln in (100, 1872, 3600):
    for smp in (100, 2808, 5500):
        gp = msp.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 105)
        try:
            igc.image_coordinate(gp); ok += 1
        except Exception as e:  # noqa: BLE001
            bad += 1; err = type(e).__name__
print(f"geocal RsmImageGroundConnection.image_coordinate: ok {ok}, failed {bad}" + (f" ({err})" if bad else ""))
