import resource, signal, numpy as np, geocal
from geocal import GdalRasterImage
signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
resource.setrlimit(resource.RLIMIT_FSIZE, (4096, resource.RLIM_INFINITY))
try:
    f = GdalRasterImage("fd_g.img", "VICAR", 200, 200, 1, GdalRasterImage.Byte)
    f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    f.close(); del f
except RuntimeError as e: print("RAISED", e)
