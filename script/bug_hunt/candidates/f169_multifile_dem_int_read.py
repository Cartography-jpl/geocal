"""Candidate F169: the multifile DEMs read their heights as integers.

Run: py.sh python candidates/f169_multifile_dem_int_read.py

CopernicusDem::elevation is `return (*f)(Y_index, X_index);`
(copernicus_dem.h), and RasterImage::operator() is the int read
(raster_image.h:299). The same in SrtmDem, TrexDem and GdalTrexDem
(`(*f)(...)`, srtm_dem.h, trex_dem.h), UsgsDem and Srtm90mDem
(`f->unchecked_read(...)`, usgs_dem.h:104, srtm_90m_dem.h:105). A tile
whose heights are real numbers (Copernicus GLO-30 is distributed as
Float32) gives heights truncated toward zero: up to 1 m off, always
toward 0, so a bias. GdalDem and VicarLiteDem read doubles.

The multifile image itself has the same fault in its window read:
RasterMultifile overrides unchecked_read_double and read_into but not
read_double(Lstart, Sstart, Nl, Ns), so that is RasterImage's default, the
int read cast back (the kind of findings 52 and 53); its
unchecked_read_double and interpolate are right.

Shown: a Float32 Copernicus tile (n0e100_cop_v1_L2.tif, on the grid of
CopernicusDemData's reference map) holding 123.75 everywhere, and -4.75 in
a second tile. Right answer (SimpleDatum(0), so the height above the ellipsoid
is the value in the file): 123.75 and -4.75, the value the multifile
itself returns through unchecked_read_double.
"""

import os
import tempfile

import geocal
import numpy as np

with tempfile.TemporaryDirectory() as d:
    for lat, value in ((0, 123.75), (1, -4.75)):
        # The reference map of CopernicusDemData: 3600 pixels a degree, the
        # tile n0e100 from longitude 100 and latitude 1 down, 3601 pixels.
        mi = geocal.MapInfo(
            geocal.GeodeticConverter(), 100, lat + 1, 101, lat, 3600, 3600
        ).subset(0, 0, 20, 20)
        fname = os.path.join(d, f"n{lat}e100_cop_v1_L2.tif")
        f = geocal.GdalRasterImage(
            fname, "GTiff", mi, 1, geocal.GdalRasterImage.Float32
        )
        f.write(0, 0, np.full((20, 20), value))
        f.close()
    data = geocal.CopernicusDemData(d)
    dem = geocal.CopernicusDem(d, True, geocal.SimpleDatum(0))
    for lat, value in ((0.999, 123.75), (1.999, -4.75)):
        g = geocal.Geodetic(lat, 100.001)
        ic = data.coordinate(g)
        ln, smp = round(ic.line), round(ic.sample)
        print(
            f"latitude {lat}: file value {value}; CopernicusDemData.read_double = "
            f"{data.read_double(ln, smp, 1, 1)[0, 0]}; unchecked_read_double = "
            f"{data.unchecked_read_double(ln, smp)}; CopernicusDem."
            f"height_reference_surface = {dem.height_reference_surface(g)}"
            f" (right: {value})"
        )
