# Phase 11, P14: reports for other libraries' maintainers

Written 2026-12-01 by the P14 sub-agent for the maintainer to send (nothing here has been posted anywhere).
Decision D11 of `bug_hunt_fix_plan_2.md`: geocal doesn't work around these. Each has what goes wrong, a
reproducer and the versions it was seen with. The finding numbers are `bug_hunt_findings.md`'s.

Versions on frenchpeas (the geocal 2.0 pixi env, `geocal-build/build-pixi`, 2026-12-01): `vicar-rtl` 1.11
(source `/data2/smythdata/vicar-rtl`, commit `3ae50d3`), `vicar` 1.14, `vicar-gdalplugin` 1.14 (source
`/data2/smythdata/vicar-gdalplugin`, commit `5652ec3`), GDAL 3.13.3. All three are old (in these libraries since before geocal
2.0), not new in 2.0.

## 1. VICAR RTL: a stack buffer overrun in `find_entry` for a label item name longer than 32 characters (finding 80)

**What.** `zlninfo` (`rtl/src/c_xlninfo.c:47`) clears the caller's `key` and calls `find_entry` with it, so
`find_entry` returns the next label item and copies its name into `key`:

```c
/* rtl/src/find_entry.c:43 */
if (keylen == 0) {     /* Key blank, so return the one found */
   strncpy(key, sk, ek-sk+1);
   key[ek-sk+1] = '\0';
}
```

The length is the name's as it is in the file, not the size of `key`. Callers (geocal's
`VicarFile::open_unit`, `vicar_file.cc:420`, and the RTL's own documentation) give a buffer of
`MAX_LABEL_KEY_SIZE + 1` = 33 characters (`rtl/inc/defines.h:69`). A label whose item name is longer than 32
characters (a damaged file, or one written by another program) writes past that buffer: on the caller's stack
in geocal. The address sanitizer build reports a `stack-buffer-overflow` write of 39 bytes in `strncpy`, from
`find_entry` ← `zlninfo` ← `VicarFile::open_unit`; the normal build reads the file and carries on with whatever
it overwrote.

**Reproducer** (one bit of geocal's test file changed, turning a separator into a name character so two items
run together into one long name):

```
cp unit_test_data/test_pixel_is_area.img bad.img
python3 -c "
b = bytearray(open('bad.img','rb').read()); b[612] ^= 1 << 4
open('bad.img','wb').write(b)"
# The sanitizer build of geocal (script/bug_hunt/asan.sh):
asan.sh python -c "import geocal; geocal.VicarRasterImage('bad.img')"
# or the case runner: asan.sh python script/bug_hunt/damage.py --case vicar_raster test_pixel_is_area.img bit612.4
```

Any C program that opens such a file with `zvopen` and walks the labels with `zlninfo` into a
`char key[MAX_LABEL_KEY_SIZE+1]` shows it under `-fsanitize=address`.

**Suggested fix.** In `find_entry`, when `keylen == 0`, copy at most `MAX_LABEL_KEY_SIZE` characters and
report a name that is longer as an error (so `zlninfo` returns a status the caller sees, rather than a cut
name that then doesn't match the item). The other callers that pass an empty key (`c_xlhinfo.c`,
`find_property.c`, `find_task.c`) are the same path.

## 2. VICAR RTL: a new file closed before every pixel is written holds memory that was never set (finding 73)

**What.** A new VICAR file (`zvopen` with `OP WRITE`, `U_NL`, `U_NS`, `U_FORMAT`), closed with `zvclose` before
every line is written, has pixels at the start of its data that aren't 0: `BYTE` 4 lines x 70,000 samples,
nothing or one pixel written, gives 4,372 pixels that aren't 0, the same ones read back by plain file I/O, by
geocal's own reader, by the RTL and by GDAL. With 10 x 10 `BYTE`, `HALF` 4 x 70,000, or `REAL` 50 x 300 all
pixels are 0. The label of the 70,000 sample file is 70,000 bytes (one record) and `BUFSIZ` is 77,824: it
looks like the rest of the RTL's label buffer written out as the first data, i.e. the part of the buffer
after the label is never cleared before it is written. A file whose every pixel is written (the usual case)
is not affected; one with pixels left out holds whatever the process had in memory, so it isn't reproducible
and can leak memory contents into a file.

**Reproducer** (geocal's python, which calls `zvopen`/`zvclose` as above; geocal's
`script/bug_hunt/findings/0073_vicar_new_file_unwritten.py`):

```python
import geocal, numpy as np
f = geocal.VicarRasterImage("f73.img", "BYTE", 4, 70000)   # zvopen OP WRITE U_NL 4 U_NS 70000 U_FORMAT BYTE
f.close()                                                    # zvclose, nothing written
d = geocal.VicarLiteRasterImage("f73.img").read_double(0, 0, 4, 70000)
print(np.count_nonzero(d))                                   # 4372; 0 is right
```

The same in C: `zvunit`, `zvopen(unit, "OP", "WRITE", "U_NL", 4, "U_NS", 70000, "U_FORMAT", "BYTE",
"O_FORMAT", "BYTE", NULL)`, `zvclose(unit, NULL)`, then read the file's data bytes.

**Suggested fix.** Clear the part of the write buffer after the label before it is written (or fill the
lines never written with 0 at close, which is what a reader expects of an image of unwritten pixels).

## 3. VICAR GDAL plugin: label numbers parsed with `atof`, so a decimal comma locale cuts them (finding 11b)

**What.** The plugin's `src/vicar_file.cc` and `src/vicar_ogr.cc` are old copies of geocal's, and still parse
label numbers with `atof` (`vicar_ogr.cc:112`, `:141`; `vicar_file.cc:120` to `:127`, the NITF corners).
`atof` follows the C locale of the process: in a locale with a decimal comma (`setlocale(LC_ALL,
"de_DE.UTF-8")`, as a GUI toolkit or an embedding application does) "36.779" is read as 36. A VICAR file read
through GDAL then has its map corner (the GeoTIFF tie point and scale labels) and its NITF corners cut to
integers: geocal's `GdalDem`, `shelve_dem`, `shelve_image`, `rsm_project` and `pan_sharpen` give wrong
positions or fail with a VICAR input. geocal's own copy was fixed in its review pass 1 (it parses with the
classic locale, `parse_double` in `vicar_file.cc`).

**Reproducer** (geocal's `script/bug_hunt/findings/0011_locale_comma.py`; the locale needs to be installed, or
built with `localedef` into `$LOCPATH`):

```python
import locale; locale.setlocale(locale.LC_ALL, "de_DE.UTF-8")
from osgeo import gdal
ds = gdal.Open("unit_test_data/Stereo/nevada_doq_aoi.img")   # a VICAR file with a map
print(ds.GetGeoTransform())   # the corner comes back as a whole number; in the "C" locale it doesn't
```

**Suggested fix.** Parse numbers with the classic locale (`std::istringstream` imbued with
`std::locale::classic()`, or `std::from_chars`), as geocal's `VicarFile::parse_double` does, and check the
whole field was read.

## 4. The geocal 1.x conda recipe: require plugin 1.14

Not a report, a change for the maintainer to make in `afids-conda-package/geocal/recipe.yaml` (the 2.x recipe
already has it): `vicar-gdalplugin` in both `host` (line 76) and `run` (line 105) should be
**`vicar-gdalplugin >=1.14`**, the same as `geocal-2/recipe.yaml` lines 88 and 116. 1.14 is the version with
the plugin's own lock (`VicarFile::rtl_mutex()`); with 1.13 (the 1.28 env on frenchpeas, GDAL 3.11.4) an
in-process read of a mosaic VRT over VICAR tiles crashes (`free(): unaligned chunk detected in tcache 2`; F14
tier A, `bug_hunt_findings.md` §4, decided 2026-11-29). Perhaps also, in the plugin: a version item in its
driver metadata, so geocal could refuse an older plugin at run time (it reports none today).
