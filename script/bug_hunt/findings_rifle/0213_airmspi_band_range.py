"""AirMspiIgc.band: number_band and what out of range values do."""
import sys; sys.path.insert(0, "/ssdata/smyth/geocal-repo/script/bug_hunt")
import factory
from geocal import ImageCoordinate
o = factory.instances("AirMspiIgc")[0]; igc = o[1] if isinstance(o, tuple) else o
print("number_band", igc.number_band, "initial band", igc.band)
for b in (-1, 7, 8, 9, 10, 100, 1000):
    try:
        igc.band = b
        gp = igc.ground_coordinate_approx_height(ImageCoordinate(2, 600), 0)
        print("band", b, "accepted; band reads", igc.band, "gp", round(gp.latitude, 5), round(gp.longitude, 5))
    except Exception as e:
        print("band", b, "->", type(e).__name__, str(e).strip().splitlines()[0][:70])
