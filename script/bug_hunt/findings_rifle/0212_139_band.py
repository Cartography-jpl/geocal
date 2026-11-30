"""Finding 139 part 2: AirMspiIgc.band switches the L1B1 row; does the time table follow?"""
import sys; sys.path.insert(0, "/ssdata/smyth/geocal-repo/script/bug_hunt")
import factory
from geocal import ImageCoordinate
o = factory.instances("AirMspiIgc")[0]; igc = o[1] if isinstance(o, tuple) else o
print([a for a in dir(igc) if "band" in a or "l1b1" in a or "gimbal" in a])
for b in range(0, 9):
    try:
        igc.band = b
    except Exception as e:
        print("band", b, "refused:", type(e).__name__, str(e).strip().splitlines()[0][:60]); continue
    ic = ImageCoordinate(2, 600)
    gp = igc.ground_coordinate_approx_height(ic, 0)
    print("band", b, "number_line", igc.number_line, "number_sample", igc.number_sample,
          "pixel_time(2,600)", igc.pixel_time(ic), "gp", round(gp.latitude, 6), round(gp.longitude, 6))
