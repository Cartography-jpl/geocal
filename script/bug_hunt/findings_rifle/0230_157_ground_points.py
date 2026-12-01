"""Finding 157 on real ISIS cubes: do isis_to_igc full-image ground points move now that the first entry of every
kernel list (pck00009.tpc, pck00008.tpc, ...) is kept? Two processes (the SPICE pool is process wide):
  py.sh python 0230_157_ground_points.py CUBE new OUT.json   # current code
  py.sh python 0230_157_ground_points.py CUBE old OUT.json   # old behaviour: first entry of every list dropped
  py.sh python 0230_157_ground_points.py CUBE cmp NEW.json OLD.json"""
import json, sys
import geocal.isis_support as S
from geocal import ImageCoordinate, distance, isis_to_igc, Ecr

cube, mode = sys.argv[1], sys.argv[2]
if mode == "cmp":
    a, b = json.load(open(sys.argv[3])), json.load(open(sys.argv[4]))
    dt = max(abs(x[0] - y[0]) for x, y in zip(a["pts"], b["pts"]))
    dg = max(distance(Ecr(*x[1:]), Ecr(*y[1:])) for x, y in zip(a["pts"], b["pts"]))
    print(cube.split("/")[-1], "kernels only in new:", [k for k in a["k"] if k not in b["k"]],
          f"max time diff {dt:.3g} s, max ground diff {dg:.4g} m")
    sys.exit()


def old_fn(d):
    keylist = ["LeapSecond", "TargetAttitudeShape", "TargetPosition", "InstrumentPointing", "Instrument",
               "SpacecraftClock", "InstrumentPosition", "InstrumentAddendum"]
    kd = d["IsisCube"]["Kernels"]
    out = []
    for k in keylist:
        t = kd[k]
        if t == "Null":
            continue
        out.extend([str(v) for v in t[1:]] if isinstance(t, list) else [str(t)])
    return out


if mode == "old":
    S.kernel_list_from_isis_label = old_fn
igc = isis_to_igc(cube)
pts = []
for l in (0, igc.number_line // 2, igc.number_line - 1):
    for s in (0, igc.number_sample // 2, igc.number_sample - 1):
        ic = ImageCoordinate(l, s)
        g = igc.ground_coordinate_approx_height(ic, -3000)
        pts.append([igc.pixel_time(ic).j2000, g.position[0], g.position[1], g.position[2]])
json.dump({"k": S.read_kernel_from_isis(cube).kernel_list, "pts": pts}, open(sys.argv[3], "w"))
