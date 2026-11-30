"""F138: an IgcMapProjected keeps its calculated tiles when the image ground
connection changes.

Run: py.sh python candidates/f138_calc_raster_stale_tiles.py

CalcRaster keeps the tiles it calculated (calc_raster.cc:169) and nothing
drops them: it observes nothing. A pixel read (read(line, sample),
interpolate, a matcher) goes through the tiles; an area read (read_double of
a block) calculates again. So after the image ground connection under an
IgcMapProjected changes (its DEM here; a parameter update of a bundle
adjustment is the same), the same object returns the old value for a pixel
and the new one for the area holding it. SurfaceImageToImageMatch keeps two
IgcMapProjected for its whole life (surface_image_to_image_match.cc:41).
The connection looks 15 degrees to the side, so 200 m of height moves the
ground point about 54 m. f137 shows the same for a RasterAveraged whose image
is written.
"""

import os
import sys

import geocal

sys.path.insert(0, os.environ["BH_REPO"] + "/script/bug_hunt")
import resample_truth as rt

igc = rt.make_igc(tilt=15.0)
lat, lon = rt.raw_latlon(igc)
igc.image = rt.image_of(rt.SC.value(lat, lon))
mi = igc.cover(geocal.cib01_mapinfo(1.0))
mp = geocal.IgcMapProjected(mi, igc, 1, 1, False)
ln, sm = mi.number_y_pixel // 2, mi.number_x_pixel // 2
before = mp.read(ln, sm)
igc.dem = geocal.SimpleDem(rt.H + 200)
pix = mp.read(ln, sm)
area = mp.read_double(ln, sm, 1, 1)[0, 0]
fresh = geocal.IgcMapProjected(mi, igc, 1, 1, False).read(ln, sm)
print(f"map pixel ({ln}, {sm}) before the DEM changes: {before}")
print(f"after: read(line, sample) {pix}, read_double of the 1 x 1 area {area:.1f},")
print(f"       a new IgcMapProjected {fresh}")
print("WRONG: the pixel read is the old value" if pix != fresh else "ok")
