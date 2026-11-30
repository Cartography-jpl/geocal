"""Candidate F160: a CartLabMultifile keeps its open files, with their old
offsets, across change_to_geodetic360() and change_to_geodetic().

Run: py.sh python candidates/f160_multifile_360_stale_cache.py

CartLabMultifile::change_to_geodetic360 (cart_lab_multifile.cc:223) changes
mi_ref and calls init_loc_to_file_360(), which makes a new map_info_ and
*adds* the files to loc_to_file again at their new places. It doesn't empty
loc_to_file, and it doesn't call RasterMultifile::init, so the files already
open stay in the cache with the line and sample offset they had in the old
map.

Two SRTM style tiles either side of the date line, n0e179 (value 1179) and
n0w180 (value 2180), each 3601 lines by 4 samples. Before the change the
map starts at longitude -180, so n0w180 is at sample 0. After it the map
starts at longitude 100 (lon_ref), where there is no file.

Right answer after the change: sample 1 of the map is longitude 100.0004,
no file, so NoCoverage (or the fill value 0); longitude 180.0004 is 2180.
"""

import os
import tempfile

import geocal
import numpy as np

PER_DEG = 3600


def write_tile(d, name, lat, lon, value):
    mi = geocal.MapInfo(
        geocal.GeodeticConverter(), lon, lat + 1, lon + 1, lat, PER_DEG, PER_DEG
    )
    mi = mi.subset(0, 0, 4, 3601)
    f = geocal.VicarRasterImage(os.path.join(d, name + "_L2.hlf"), mi, "HALF")
    f.write(0, 0, np.full((3601, 4), value, dtype=np.int32))
    f.close()


def call(f, *a):
    try:
        return f(*a)
    except RuntimeError as e:
        return "raises: " + str(e).split("\n")[0][:70]


def lon_of(m, sample):
    g = m.ground_coordinate(geocal.ImageCoordinate(1800, sample))
    return g.longitude


with tempfile.TemporaryDirectory() as d:
    write_tile(d, "n0e179", 0, 179, 1179)
    write_tile(d, "n0w180", 0, -180, 2180)
    for read_first in (False, True):
        for err in (True, False):
            m = geocal.SrtmDemData(d, err)
            print(
                f"--- read before the change: {read_first}; no coverage is error: {err}"
            )
            if read_first:
                print(
                    f"  before: sample 1 is longitude {lon_of(m, 1):.4f}, "
                    f"value {call(m.read, 1800, 1)} (right: 2180)"
                )
            m.change_to_geodetic360()
            print(
                f"  after : sample 1 is longitude {lon_of(m, 1):.4f}, "
                f"value {call(m.read, 1800, 1)} (right: no coverage"
                f"{'' if err else ', 0'})"
            )
            ic = m.coordinate(geocal.Geodetic360(0.5, 180.0004))
            print(
                f"  after : longitude 180.0004 is sample {ic.sample:.1f}, value "
                f"{call(m.read, 1800, round(ic.sample))} (right: 2180)"
            )
            ic = m.coordinate(geocal.Geodetic360(0.5, 179.0004))
            print(
                f"  after : longitude 179.0004 is sample {ic.sample:.1f}, value "
                f"{call(m.read, 1800, round(ic.sample))} (right: 1179)"
            )
            m.change_to_geodetic()
            print(
                f"  back  : sample 1 is longitude {lon_of(m, 1):.4f}, "
                f"value {call(m.read, 1800, 1)} (right: 2180)"
            )
            s = 79 * PER_DEG + 1
            print(
                f"  back  : sample {s} is longitude {lon_of(m, s):.4f}, "
                f"value {call(m.read, 1800, s)} (right: no coverage"
                f"{'' if err else ', 0'})"
            )
