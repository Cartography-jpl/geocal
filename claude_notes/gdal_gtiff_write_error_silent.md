# A failed GeoTIFF write is silent (GDAL 3.13.3, libtiff 4.7.2)

Bug hunt finding 84, GeoTIFF part (2026-11-30). **Not fixed in geocal, by decision** (maintainer, 2026-11-30): a
full disk or other write failure is rare and would eventually be caught (the file is cut off, so the next step
that reads it fails). This note is so the next person who sees it knows the cause.

## Symptom

When a GeoTIFF write fails (disk full, file size limit), libtiff prints a line on stderr such as

```
_tiffWriteProc: File too large.
_tiffWriteProc: No space left on device
```

and everything else reports success: geocal's `write`, `flush` and `close` return normally, and a program can
exit with status 0. The file left behind is cut off: it can't be opened, or reads as zeros where tiles are
missing.

## Cause

The error never reaches GDAL's error system. Reproduced with plain `osgeo.gdal`, no geocal (GDAL 3.13.3, libtiff
4.7.2, the pixi env on frenchpeas):

```python
import resource, signal, numpy as np
from osgeo import gdal
signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
errs = []
gdal.PushErrorHandler(lambda cls, num, msg: errs.append((cls, num, msg)))
resource.setrlimit(resource.RLIMIT_FSIZE, (4096, resource.RLIM_INFINITY))
ds = gdal.GetDriverByName("GTiff").Create("fd.tif", 200, 200, 1, gdal.GDT_Byte)
ds.GetRasterBand(1).WriteArray(np.full((200, 200), 7, dtype=np.uint8))
print(ds.FlushCache(), gdal.GetLastErrorType(), ds.Close(), errs)
# _tiffWriteProc: File too large.        (stderr, straight from libtiff)
# 0 0 0 []                               (success everywhere; the handler saw nothing)
# fd.tif is 4096 bytes
```

`FlushCache`, `CPLGetLastErrorType` and `Close` all report success, and a GDAL error handler sees nothing, so no
check on GDAL's results can catch it. It looks like a GDAL / libtiff problem (the message format is libtiff's
default handler, not GDAL's `ERROR 1: ...`); the exact cause in GDAL's source was not looked for.

## What geocal does

Since Phase 11 P2, geocal checks what `FlushCache` and `Close` return and GDAL's last error after a write, and
raises (`gdal_check_write`, `gdal_flush_dataset` in `lib/GeoCalCore/Implementation/geocal_gdal.cc`). That covers
the other drivers (the VICAR plugin through GDAL, ...), not GeoTIFF.

The two GeoTIFF tests, `test_f84_gdal_new_file_write_error` and `test_f84_gdal_copy_write_error` in
`python/tests/unit/bug_hunt_p02_test.py`, stay strict xfail: if a GDAL update starts reporting the error, they
pass, the strict xfail fails, and that is the signal to take the marks off.

## Options considered (not done)

1. Leave it to GDAL (chosen); report upstream with the script above if wanted (not done: a public post).
2. A libtiff error handler installed by geocal (geocal links libtiff through `GeoTiffFile`) that records the
   error and chains to the previous handler, checked by `gdal_check_write`. Process-wide state in a library.
3. Read the file back after writing. Always right, but doubles the I/O of every GeoTIFF write.
