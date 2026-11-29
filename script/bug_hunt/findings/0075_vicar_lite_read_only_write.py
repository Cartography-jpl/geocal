"""Finding 75: write() on a VicarLiteRasterImage opened for reading is a
segmentation fault.

The file is mapped read only and write_int stores straight into the map
with no check of the access. GdalRasterImage refuses the same call
("GDAL file is opened read only, can't write to it"). Exit status -11.
"""

import geocal

f = geocal.VicarRasterImage("f75.img", "BYTE", 10, 10)
f.write(0, 0, 1)
f.close()
o = geocal.VicarLiteRasterImage("f75.img")
print("writing", flush=True)
o.write(0, 0, 5)
print("accepted", flush=True)
