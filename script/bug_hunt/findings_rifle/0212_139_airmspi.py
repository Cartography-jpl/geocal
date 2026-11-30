"""Finding 139 run on rifle (build-mspi-shared): l1b1_file_name, band(), set_gimbal."""
import sys; sys.path.insert(0, "/ssdata/smyth/geocal-repo/script/bug_hunt")
import factory
objs = factory.instances("AirMspiIgc")
print("AirMspiIgc objects:", len(objs))
o = objs[0]; igc = o[1] if isinstance(o, tuple) else o
print("l1b1_file_name:", repr(igc.l1b1_file_name))
print("time table file:", repr(getattr(igc.time_table, "l1b1_file_name", None)))
print("band", igc.band, "number_line", igc.number_line, "time range", igc.ipi.time_table.min_time, igc.ipi.time_table.max_time)
for b in range(igc.number_band if hasattr(igc, "number_band") else 1):
    try:
        igc.band = b
        print(" band", b, "number_line", igc.number_line, "tt lines", igc.time_table.max_line - igc.time_table.min_line + 1,
              "ipi t", igc.ipi.time_table.min_time, "l1b1 row", getattr(igc, "l1b1_row", None))
    except Exception as e:
        print(" band", b, type(e).__name__, str(e)[:80]); break
