"""Finding 157 part: read_kernel_from_isis drops t[0] of every list-valued kernel key (meant to skip 'Table').
Does it lose a real kernel on any saved cube? Prints each list value's first entry per cube."""
import glob, os
from geocal import GdalRasterImage
from geocal.isis_support import read_kernel_from_isis
for fn in sorted(glob.glob("/bigdata/smyth/IsisTestCubes/*.cub")):
    if os.path.islink(fn): continue
    import json
    d = json.loads(GdalRasterImage(fn).metadata_list("json:ISIS3")[0])
    kd = d["IsisCube"]["Kernels"]
    for k in ("LeapSecond", "TargetAttitudeShape", "TargetPosition", "InstrumentPointing", "Instrument", "SpacecraftClock",
              "InstrumentPosition", "InstrumentAddendum"):
        t = kd.get(k)
        if isinstance(t, list):
            print(os.path.basename(fn), k, "list, first entry:", repr(t[0]), "(dropped)", "other entries", len(t) - 1)
