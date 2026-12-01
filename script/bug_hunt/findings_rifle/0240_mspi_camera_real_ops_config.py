"""The AirMSPI camera model files in the operations area (rifle) don't load: MspiCamera needs
row_numbers/X0/Y0 and its b<row> terms with Y0 folded in; those files have the old `origin<row>`
lines and b<row> terms without Y0. Run with script/bug_hunt/py_mspi.sh."""
from geocal import MspiCamera
R = "/bigdata/smyth/raid26/MSPI/ANC/AirMSPI/camera/ops/"
for f in ("AIRMSPI_CONFIG_CAMERA_MODEL_0005.config", "AIRMSPI_CONFIG_CAMERA_MODEL_0006.config"):
    try:
        MspiCamera(R + f, "")
        print(f, "loads")
    except Exception as e:
        print(f, "->", " ".join(str(e).split())[:140])
