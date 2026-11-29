"""Finding 89: an RPC set on a GDAL file is lost, with no error, when GDAL's
auxiliary files are turned off.

Run: BH_PAM=YES py.sh python findings/0089_rpc_lost_without_pam.py
     BH_PAM=NO  py.sh python findings/0089_rpc_lost_without_pam.py

GDAL_PAM_ENABLED=NO (set by people who don't want .aux.xml files beside
their data; py.sh sets it for that reason) makes GDAL drop what a driver
can't store in the file itself. For NITF the RPC set after the file is
made goes to the .aux.xml file, so without it set_rpc returns normally and
the file read back has no RPC. (The same test in the library,
gdal_raster_image/nitf_driver_round_trip, fails with the setting.)
"""

import os

import geocal
import numpy as np

rpc = geocal.read_shelve(os.environ["BH_REPO"] + "/unit_test_data/golden/cxx/Rpc.xml")
print("GDAL_PAM_ENABLED =", os.environ.get("GDAL_PAM_ENABLED"))
for drv, name in (("NITF", "f89.ntf"), ("GTiff", "f89.tif"), ("ENVI", "f89.img")):
    for f in (name, name + ".aux.xml"):
        if os.path.exists(f):
            os.remove(f)
    try:
        out = geocal.GdalRasterImage(
            name, drv, 16, 24, 1, geocal.GdalRasterImage.UInt16
        )
        out.write(0, 0, np.ones((16, 24), dtype=np.int32))
        out.set_rpc(rpc)
        out.close()
        r = geocal.GdalRasterImage(name)
        print(f"{drv:6} set_rpc returned; read back has_rpc = {r.has_rpc}")
    except Exception as e:  # noqa: BLE001
        print(f"{drv:6} {type(e).__name__}: {str(e).splitlines()[-1][:120]}")
