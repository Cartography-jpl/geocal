# 0011 What still goes wrong when the process locale has a decimal comma.
# Run:  py.sh bash -c 'LOCPATH=$BH_WORK/locale python findings/0011_locale_comma.py de_DE.UTF-8'
# and with "C" in place of the locale, and compare. (pytests.sh with
# BH_LOCALE=de_DE builds the locale in $BH_WORK/locale.)
import locale
import pathlib
import shutil
import subprocess
import sys

locale.setlocale(locale.LC_ALL, sys.argv[1])
from geocal import *

U = str(pathlib.Path(__file__).resolve().parents[3] / "unit_test_data") + "/"


def t(name, f):
    try:
        print(name, "=", f())
    except (RuntimeError, TypeError, ValueError) as e:
        print(name, "raised", type(e).__name__, str(e).replace("\n", " ")[:120])


f = U + "Stereo/nevada_doq_aoi.img"
t(
    "VICAR file, map corner through the VICAR library",
    lambda: VicarRasterImage(f).map_info.ulc_y,
)
t("VICAR file, map corner through GDAL", lambda: GdalRasterImage(f).map_info.ulc_y)
t(
    "VICAR file as a DEM through GDAL",
    lambda: GdalDem(U + "Stereo/nevada_elv_aoi.img").map_info.ulc_y,
)


def label():
    shutil.copy(U + "vicar.img", "v.img")
    v = VicarFile("v.img", VicarFile.UPDATE)
    v.label_set("DBL", 1.5)
    v.close()
    txt = subprocess.run(
        ["strings", "-n", "6", "v.img"], capture_output=True, text=True, check=False
    ).stdout
    i = txt.find("DBL=")
    return repr(txt[i : i + 12])


t("VicarFile.label_set('DBL', 1.5) writes", label)
t("and reads back", lambda: VicarFile("v.img")["DBL"])
