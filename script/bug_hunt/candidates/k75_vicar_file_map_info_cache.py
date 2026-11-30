"""Candidate K75: VicarFile's cached MapInfo isn't reset by label_set or
label_delete.

Run: py.sh python candidates/k75_vicar_file_map_info_cache.py

has_map_info and map_info (vicar_file.cc:502, :564) keep the MapInfo they
read from the GEOTIFF labels in the mutable map_info_, and return it from
then on. label_set and label_delete (:617, :662, ...) keep the label list
current (note_label_set, note_label_delete, :1356) but leave map_info_
alone, so on a file open for update, changing or deleting the GEOTIFF
labels after map_info was read isn't seen until the file is reopened.

Shown: a file written with a 0.01 degree map; reopened for update,
map_info read, then the pixel scale label set to 0.02, and in a second
file the tie point and scale labels deleted. Right answer: what a fresh
open of the same file gives.
"""

import os
import tempfile

import geocal

mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
with tempfile.TemporaryDirectory() as d:
    for case in ("set", "delete"):
        fn = os.path.join(d, f"{case}.img")
        vf = geocal.VicarFile(fn, 10, 10, "BYTE")
        vf.map_info = mi
        vf.close()
        vf = geocal.VicarFile(fn)
        geo = [k for k in vf.label_list() if k.startswith("GEOTIFF")]
        vf.close()
        vf = geocal.VicarFile(fn, geocal.VicarFile.UPDATE)
        before = vf.map_info
        if case == "set":
            vf.label_set("MODELPIXELSCALETAG", "(0.02,0.02,0.0)", "GEOTIFF")
        else:
            for k in geo:
                if "MODEL" in k:
                    vf.label_delete(k.split(" ", 1)[1], "GEOTIFF")
        try:
            same = vf.map_info
            same_s = f"resolution {same.resolution_x:.4f}"
        except RuntimeError as e:
            same_s = f"raises {str(e)[:50]}"
        vf.close()
        vf = geocal.VicarFile(fn)
        try:
            fresh = vf.map_info
            fresh_s = f"resolution {fresh.resolution_x:.4f}"
        except RuntimeError as e:
            fresh_s = f"raises {str(e)[:50]!r}"
        vf.close()
        print(
            f"label {case}: map_info before resolution {before.resolution_x:.4f}; after, "
            f"same object: {same_s}; fresh open: {fresh_s}"
        )
print("Right answer: 'same object' equal to 'fresh open'")
