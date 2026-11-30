# Phase 10: findings

The list of what the bug-finding phase finds (`bug_finding_plan.md`; Phase 10 of the modernization plan). **Nothing
here is fixed by this phase.** The tools are in `script/bug_hunt/` (its README says how to run them); results and
scratch files are in `geocal-build/bug_hunt/`.

Contents: 1 how a finding is recorded; 2 the findings; 3 the record of each step; 4 notes for later steps.

## 1. How a finding is recorded

One row per finding in §2, and a small program in `script/bug_hunt/findings/` named by the finding's number. Most are
in the form `cmp.py` reads, so `py.sh python cmp.py findings/NNNN_x.txt` runs it under geocal 2.0 and 1.28.

| Column | Values |
|---|---|
| Effect | **W** wrong result, no error; **C** crash, abort, hang or out of bounds read; **E** wrong or missing error; **L** leak, or data lost on a failure; **A** API missing or changed |
| Input | **V** valid; **I** invalid (a bad argument, a default constructed object); **ENV** depends on locale, paths, disk or environment |
| Reach | **py** from python; **C++** only from C++; **build** only in a rare build or environment |
| Age | **old** (1.28 does the same) or **new** (a regression) |
| How | **confirmed** by its program, or **by inspection** |
| Step | the step of the plan that found it |

Priority follows from the columns: W and V first, C with V next, then the rest; C with I that is old is recorded
and not chased (decision 5).

## 2. Findings

| # | What | Effect | Input | Reach | Age | How | Step |
|---|---|---|---|---|---|---|---|
| 1 | **An image that `MaterialDetect` returns is unusable once the `MaterialDetect` is gone.** `closest_material_raster_image`, `material_raster_image` and `material_raster_image(Class_id)` return a `CalcRaster` that holds a C++ reference to the `MaterialDetect` (`material_detect.cc:26`, `:41`) and nothing keeps it alive. `img = MaterialDetect(...).closest_material_raster_image; img.read(1, 1)` crashes (or reads freed memory). With the `MaterialDetect` still held it works | C | V | py | old | confirmed (`0001`) | F0 |
| 2 | **A `RasterImageTileIterator` is unusable once nothing else holds its image.** It keeps a C++ reference to the image (`raster_image.h:531`) and the binding's constructor keeps nothing alive (`raster_image_nb.cc:19`). `it = RasterImageTileIterator(MemoryRasterImage(20, 30)); it.next()` reads freed memory: the sanitizer build reports a heap use after free in `RasterImageTileIterator::end()`; an ordinary build usually gives the right answer, and crashed once in the probe | C | V | py | old (the reference is in the C++ class; 1.28 has no sanitizer build to show it) | confirmed, sanitizer (`0002`) | F0 |
| 3 | `GeotiffFile.has_key` with a key number that isn't a GeoTIFF key (`-1`, `1000000`) crashes; the probe saw the same for `set_key` | C | I | py | old | confirmed (`0003_0006`) | F0 |
| 4 | `VicarFile.label_set` and `label_delete` with a property name of 3000 characters abort. The re-review's `vicar_name_check` covers file and parameter names, not a label's property | C | I | py | old | confirmed (`0003_0006`) | F0 |
| 5 | `VicarLiteFile::read_int` and `read_double` of one pixel don't check band, line or sample (`vicar_lite_file.h:518`, `:562`); reached through `VicarLiteDem.elevation`. `elevation(-1, 1)` returns 21324.0 and `elevation(1000000, 1)` returns 0.0, with no error | W | I | py | old | confirmed (`0003_0006`) | F0 |
| 6 | `MemoryRasterImage(image, 0, 1)` (0 lines per tile in the copy) never returns | C | I | py | old | confirmed (`0003_0006`) | F0 |
| 7 | **The first point of a `PosExportOrbit` has a NaN velocity.** `PosExportOrbit::init` processes the first data line twice (`pos_export_orbit.cc:68` and `:70`). The second time the "previous point" is the same point at the same time, so the velocity is 0/0, and it replaces the first entry. `aircraft_orbit_data(min_time).velocity_cf` is `[nan nan nan]` for the test file | W | V | py | old | confirmed (`0007`) | F1 (floating point traps) |
| 8 | **`CcorrMatcher` fails on imagery with large pixel values.** The sums of squares and products are summed as `int` (`ccorr_matcher.cc:132`, `:148`, `:154`: `sum(sqr(templ))` of a `blitz::Array<int, 2>`) and overflow. The same image pair matches at the right place with values up to 2,000 and fails ("variance too low" in 1.28, "correlation too low" in 2.0) with the values times 30, as in 16 bit data. With the default 9 x 9 template the sum overflows from an average value of about 5,100. `CcorrLsmMatcher`, the usual matcher, fails the same way | W | V | py | old | confirmed (`0008`) | F1 (read while triaging a trap in the same function) |
| 9 | **`reference_surface_intersect_approximate` disagrees between coordinate classes when the look vector misses the surface.** `Ecr` raises; `Eci`, `EciTod`, `EciTodBurl`, `PlanetFixed` and `PlanetInertial` take the square root of a negative number (`eci.cc:71`, `eci_tod.cc:132`, `eci_tod_burl.cc:124`, `planet_coordinate.cc:126`, `:245`) and return a position of NaN. And every one, `Ecr` included, returns the point on the far side of the planet for a look vector pointing away from it (the root with a negative distance is not rejected) | W | V | py | old | confirmed (`0009`: `Ecr`, `Eci`, `PlanetFixed`; the others by inspection) | F1 (floating point traps) |
| 10 | **`DoughnutAverage.cvdnorm(0, ...)` reads out of bounds.** The range check accepts band 0 and 1 (`doughnut_average.cc:46`), the code reads `input_data(band - 1, ...)` (`:53`), so band 0 reads band -1: zeros or garbage (`5.9e-298` in 1.28). Only band 1 is used by the tests and by `RasterImageWrapCvdNorm`. Either the check or the index is off by one | W | V (the check allows it) | py | old | confirmed (`0010`; sanitizer: heap use after free) | F1 (sanitizer probe) |
| 11 | **Two things still go wrong when the process locale has a decimal comma** (`setlocale(LC_ALL, "de_DE.UTF-8")`, as a GUI toolkit or an embedding application does). (a) `VicarFile.label_set(name, 1.5)` writes `DBL=1,5.0` into the file: the VICAR library formats the number. The label reads back as two integers `[1, 0]`, or "is not real type". The file is damaged for every reader. (b) A VICAR file read **through GDAL** has its map corner truncated to an integer (36.0 for 36.779): the VICAR GDAL plugin (`vicar-gdalplugin`, `src/vicar_file.cc`) is an old copy of geocal's `vicar_file.cc` and still parses with `atof`; review pass 1 fixed geocal's copy only. `GdalDem`, `shelve_dem`, `shelve_image`, `rsm_project` and `pan_sharpen` fail or give wrong positions with a VICAR input. Not located: `air_mspi_igc_test.py::test_synthetic_hdf4` is 7.7 lines off under the locale (HDF4-EOS through GDAL) | W | ENV | py | old | confirmed (`0011`) | F1 (python tests under a locale) |
| 12 | **An error raised by the library can't be pickled, so `multiprocessing` loses it.** The `RuntimeError` the bindings raise carries an attribute `cpp_exception` (a `GeoCalException` object, not picklable). A worker that fails in a pool gives the parent `MaybeEncodingError: Error sending result ... cannot pickle 'geocal_cxx._bindings.GeoCalException' object` in place of the message. 1.28 delivers the `RuntimeError` with its text. Every user of `parallel_process_image` and the like sees this when a tile fails. In the rules library (`register_exceptions`), so the skeleton has it too | E | V | py | **new** | confirmed (`0012`) | F1 (seen in a failing test's output) |
| 13 | **A default constructed `MapInfo` has an uninitialized transform.** `MapInfo()` sizes `param` to 6 and doesn't set it (`map_info.h:56`). `MapInfo().transform` and the archive of any object that holds a default `MapInfo` contain whatever was in memory (the program shows 123456.789 from freed arrays). Archives of such objects are not reproducible | W | V | py | old | confirmed (`0013`; valgrind: 184 reports in `MapInfo::serialize`) | F1 (valgrind) |
| 14 | `RsmGrid`'s sized constructor leaves its grid arrays uninitialized, so `tre_string()` and printing of a grid that was not fitted yet write garbage | W | I | py | old | valgrind (`rsm_grid/tre_details`), not reproduced separately | F1 (valgrind) |
| 15 | More unchecked arguments, from the sanitizer run of the probe: the band numbers `MaterialDetect` reads from its IBIS file are used as indexes without a check against the number of bands (`material_detect.cc:223`, heap overflow); `GeotiffFile.set_key(key, "text")` for a key that isn't a string key frees memory it doesn't own inside libgeotiff; `AirMspiIgcCollection.subset([1, 2, 3])` with indexes past the end crashes | C | I | py | old | sanitizer reports (`geocal-build/bug_hunt/typed_asan/`) | F1 (sanitizer probe) |
| 16 | `VicarInterface` (`python/geocal/vicar_interface.py:160`) makes its temporary directory in the current directory (`tempfile.mkdtemp(dir="./")`), so every VICAR procedure call fails with `PermissionError` from a directory that can't be written. The same file leaves a pipe unclosed (`:202`, `ResourceWarning` in python development mode), and three `multiprocessing` pools in the tests' code paths are never closed | E | ENV | py | old | confirmed (`vicar_wrap_test.py` from a read-only directory; the warnings by `PYTHONDEVMODE=1`) | F1 (python tests from a read-only directory) |
| 17 | **`QuickBirdTimeTable.time(ic)` can't be called.** Its binding binds the C++ function as it is, with the two results as arguments (`quickbird_time_table_nb.cc:25`: `time(Ic, T, F)`), which hides the base class's `time(Ic)` that returns `(Time, FrameCoordinate)`. `TypeError` in 2.0; 1.28 returns the pair. Every other time table is right | A | V | py | **new** | confirmed (`0017`) | F6 |
| 18 | One pixel can't be written with a float value: `image.write(line, sample, 1.5)` raises `TypeError` for every image class. C++ has `write(int, int, double)` (`raster_image.h:250`) and only the `int` form is bound, in 1.28 too. (An array works.) It fails loudly, so nothing is lost | A | V | py | old | confirmed (`0018`) | F6 |
| 19 | Reading an archive whose object fails to load (a `CartLabMultifile` whose directory is gone, an `HdfFile` whose file is gone) leaks the half-made object: 888 and 119 bytes per read. Boost allocates the object, `load` throws, and nothing frees it. An error path, and small | L | ENV | py | old (pass 2 §3.13 noted the python subclass form of this) | valgrind (`cart_lab_multifile/load_missing_directory`, `hdf_file/serialization_missing_file`, `serialize_all/round_trip`) | F1 (leak check) |
| 20 | Arguments that are accepted and then ignored (python). `TiePointCollect(..., use_intersection=...)` (`tie_point_collect.py:188`) is stored nowhere and read nowhere; `_create_image_chip(..., error_threshold)` (`cart_lab_multifile_extension.py:22`) is not passed on; `IgcMsp.ground_coordinate(ic, dem)` (`igc_msp.py:121`) ignores the DEM it is given; one ISIS function takes `min_height` and `max_height` (`isis_to_igc.py:496`) and never uses them. The caller gets a result computed with other settings than asked for, and no error. With these, two slips: `tie_point_collect.py:757` sets `ic1 = None` where `ic2` is meant, and `tre_struct.py:31` has a `__get__` with the wrong signature | W | V | py | old (each of the four read in the 1.28 source: the same) | by reading, from vulture's and ruff's unused argument reports | F2 |
| 21 | `MaterialDetect.material_raster_image(Class_id)` can't be called from python: the binding defines the method and then a property of the same name, which replaces it (`material_detect_nb.cc:33`, `:49`; the same in 1.28's SWIG file). `md.material_raster_image(1)` is `TypeError: 'RasterImageMultiBandVariable' object is not callable`. The band can still be had as `md.material_raster_image.raster_image(i)`. The API comparison of F6 can't see this kind: a name bound twice | A | V | py | old | confirmed (`0021`) | fix batch 1 reruns |
| 22 | `VicarLiteFile("/no/such/file")` raises `RuntimeError: basic_ios::clear: iostream error`: no file name, and not a library exception (no `cpp_exception`) | E | ENV | py | old | confirmed (`0022`) | fix batch 1 reruns |
| 23 | An RSM grid TRE whose number of x or y points is negative (`-01` in the 3 character field) goes to `Array::resize` unchecked (`rsm_grid.cc:851`): `RuntimeError: std::bad_alloc` in an ordinary build, an abort in the sanitizer build. Zero, a count that is too large and a negative number of z planes all raise a proper error. Not an overflow: nothing is written | E | I (a bad file) | py | old | confirmed (`0023`) | fix batch 1 reruns |
| 24 | **A python subclass of `Camera` that doesn't define `number_band` can't be used.** `camera_nb.cc` binds `number_band` as the method the trampoline dispatches to (`:222`) and then as a read only property (`:253`), and the property replaces the method. The trampoline (`NB_OVERRIDE_NAME("number_band")`) then takes the property's value for a python override and calls it: `c.number_band` is `TypeError: 'int' object is not callable`, from python and from C++ (`SubCamera(c, ...)`). `_CameraForGlas` and `_CameraForGfm` (`glas_gfm.py:439`, `:477`) are such subclasses. 1.28 returns 1. The same kind as finding 21 (a name bound twice), and found the same way, not by this plan's probes: `check_binding_names.py`, written in cxx-python-skeleton from finding 21 and copied here in `f05fe07ca`, reports only this and finding 21. The typed probe makes no python subclasses, and the API comparison sees one name **Fixed in `b549df2e3`** (the trampoline dispatches to `_v_number_band`); rerun by the finder on the installed build 2026-11-21: `ok 1` and `ok 1 5` | A | V | py | new | confirmed (`0024`) | the other session (`geocal-repo-8a`), 2026-11-21, with the skeleton's check |
| 25 | **A C++ program that sets a global locale with a decimal comma writes archives no one can read.** Boost's XML archive and `Exception`'s `operator<<` format numbers with the stream's locale, which is the C++ global one (`std::locale::global`), so such a program wrote `1,5` into archives and messages (`serialize_function.cc`, `geocal_exception.h`). A separate path from finding 11: that one was C's `setlocale`, which is what a python host changes; python never sets the C++ global locale, so python programs are not affected. Neither file in 1.28 sets a locale, so it is old **Fixed in `8179815a6`** (the classic locale for archives and `Exception` text) | W | ENV | C++ | old | reported by the other session from cxx-python-skeleton's locale work; its two C++ tests (`geocal_time/serialization_decimal_comma_locale`, `geocal_exception/decimal_comma_locale`) run by the finder after the fix: both checks made and passed. The failure before the fix was not run by the finder | the other session, 2026-11-21 |
| 26 | **More counts in RSM TREs go to an array size unchecked** (siblings of finding 23, from the review of fix batch 2). `RsmMultiSection::read_tre_string` (`rsm_multi_section.cc:552` to `:563`) checks only that the total is rows times columns: rows `-01`, columns `001`, total `-01` is a segmentation fault; rows `-01`, columns `-01`, total `001` reads with no error and gives an object with -1 by -1 sections. `RsmDirectCovarianceA::read_tre_string` (`rsm_direct_covariance_a.cc:129` to `:155`): a number of parameters of `-1` (`:139`, a blitz array of that size) or a covariance size of `-0001` (`:155`, `resize(npart, npart)`) reads with no error. By reading, not run: `rsm_adjustable_parameter_b.cc:126`, `:133` (`resize(n, 3)` from a 2 character count) and `:148`; `rsm_indirect_covariance_b.cc:367` (`resize(nparm, nparm)`). Counts read from 1 character can't be negative | C, W | I (a bad file) | py | old | confirmed (`0026`) for the first two classes | review of fix batch 2, 2026-11-21 |
| 27 | **`VicarLiteFile` of a file that opens but isn't a readable VICAR file** (siblings of finding 22; the fix for 22 covers only a file that can't be opened). After `exceptions()` is set every failed read is a bare stream error: an empty file and a file cut off in its label give `basic_ios::clear: iostream error`; a directory gives `basic_filebuf::underflow error reading the file: Is a directory`; `LBLSIZE=0` or `-5` gives `basic_string::_M_create` (a length taken from the file and used unchecked). None names the file or is a library exception. A text file: in 1.28 `basic_string::_M_create`; in 2.0 a library exception whose message holds bytes that are not text and change from run to run (`UnicodeDecodeError` in python: 0xd3, 0x93), so the message is built from memory that was not read from the file. That part is new | E (C possible for the text file: not looked into) | I (a bad file), ENV | py | old; the text file case differs in 2.0 | confirmed (`0027`) | review of fix batch 2, 2026-11-21 |
| 28 | **`MaterialDetect.material_dif(..., Class_id)` and `material_raster_image(Class_id)` return all zeros for a class id the IBIS file doesn't have.** The loop over the classes matches nothing and the distance stays 0 (`material_detect.cc:268`), with no error. A distance of zero reads as a perfect match to the material | W | I | py | old | confirmed (`0028`, `material_dif` with class 77) | the other session, while fixing finding 21's test, 2026-11-21 |
| 29 | **`RsmAdjustableParameterA.read_tre_string` and `RsmDirectCovarianceA.read_tre_string` take the 36 parameter index fields (2 characters each) with no check against the number of parameters.** An index of 99 in a TRE with 20 parameters reads with no error. The index is then used unchecked: `full_parameter_(i) = Parm(parm_index(i) - 1)` in the read itself (`rsm_adjustable_parameter_a.cc:297`, a read past the end of a 20 element array) and `res(parm_index(i) - 1) = ...` in `parameter()` (`:280`, a write past the end). A repeated index is not checked either. Not covered by the count check of finding 26 (the field is an index, not a count) | C (by reading: a heap read and write past the end; not run under ASan) | I (a bad TRE) | C++ | old | confirmed that it reads with no error, 2.0 and 1.28 (`0029`); the out of range access by reading | review of fix batch 2b, 2026-11-21 |
| 30 | **Methods documented at their definition in the `.cc` file have no docstring in 2.0.** `NB_DOXYGEN_INPUT` (`lib/lib.am:60`) is the installed headers only, so doxygen never sees the `///` comments in the `.cc` files (about 4350 such lines in 173 files): `RsmGrid.read_tre_string`, `RsmGrid.tre_string`, all of `MaterialDetect`'s own methods and the like have only the signature. A member documented in the header, or inherited from a class that is, has its text. 1.28 had the text for all of them | A (documentation) | V | py | new | confirmed (`0030`: no text in 2.0, text in 1.28) | the other session noticed `MaterialDetect`; cause found 2026-11-21 |
| 31 | **A DEM set on an `AveragedImageGroundConnection` or a `MagnifyBilinearImageGroundConnection` is lost when the object is pickled.** `igc.dem = SimpleDem(500)` sets only the wrapper's own `dem_` (`image_ground_connection.h:463`). The object then uses 500 m, the underlying igc keeps its 100 m, and the archive holds only the underlying igc (`raster_averaged.cc`, `save`), so `load` takes the DEM from it again (`raster_averaged.cc:256`; `magnify_bilinear.h:110` is the same). The copy computes ground points at 100 m, with no error. Any use through `multiprocessing` or a saved shelve gets the old DEM. These two are the only wrappers that take `dem_ptr()` of the wrapped igc | W | V | py | old | confirmed (`0031`: object 500.0, copy 100.0, in 2.0 and 1.28) | F5 (set oracle) |
| 32 | **A band of a `MemoryMultiBand` is unusable once the `MemoryMultiBand` is gone.** Its bands are `MemoryRasterImageRef<int>` on a plain pointer into the `MemoryMultiBand`'s array (`memory_multi_band.cc:44`), and nothing keeps the array alive. `MemoryMultiBand(...).raster_image(0).read_all()` returns garbage. `WorldView2CloudMask(MemoryMultiBand(...), ...)` built from a temporary, the natural way to write it, keeps two such bands (`worldview2_cloudmask.cc`) and returns a wrong mask with no error (values `[0 2]` where all are 2). The same kind as findings 1 and 2. `GdalRasterImage::read_all_bands` shows the fix: its bands share ownership of one buffer (`gdal_raster_image.cc:679`) | W (C possible) | V | py | old | confirmed (`0032`, `0032b`; valgrind: invalid read of freed memory; sanitizer: heap use after free in `MemoryRasterImageRef<int>::read_into`, `memory_raster_image.h:186`) | F5 (read twice gave two answers; then the sanitizer run of the same oracle) |
| 33 | `ImageMaskImage.area_any_masked(line, sample, 0, n)` (an area with no lines and at least one sample) is a segmentation fault: `blitz::any` over an expression with a first extent of 0 (`image_mask_image.cc:65`). Reached also through `ImageMaskAveraged` and `CombinedImageMask`. No samples (`..., 1, 0`) returns `False`, a negative size raises. The only such call in `lib/` that can get an empty array (`ground_mask_image.cc:54` always has at least one pixel) | C | I (an empty area: a caller's loop can make one) | py | old | confirmed (`0033`) | F5 (argument oracle) |
| 34 | `ArrayAd_double_1.cols` returns garbage: it reads the second extent of a one dimensional array. `rows` is right | W | V (a property that has no meaning for the class) | py | old (1.28 printed garbage for it in the oracle run; the program's 1.28 half fails on pickling) | confirmed in 2.0 (`0034`) | F5 (copy oracle) |
| 35 | **`Dem.intersect` and `intersect_start_length` with a resolution of 0 never return.** The step is `Resolution / d` (`dem.cc:70`), so the search never moves, and the test that is meant to stop a search that doesn't converge needs the height to *grow* over 100,000 steps (`dem.cc:86`); with a height that stays the same it runs for ever. Every DEM class inherits it. A negative or NaN resolution is not checked either. A caller that computes the resolution (a pixel size rounded down to 0) hangs with no message | C (a hang) | I | py | old | confirmed (`0035`: TIMEOUT in 2.0 and 1.28) | F5 (argument oracle; it also held up the oracle run itself for six hours, see the step record) |
| 36 | **The derivatives of `CameraRadialDistortion` leave out the distortion.** The `AutoDerivative` forms of `dcs_to_focal_plane` and `focal_plane_to_dcs` compute the distortion factor `dr_over_r` from the *value* and use it as a constant (`camera_radial_distortion.cc:127` to `:176`), so its own dependence on the position is dropped. `sc_look_vector_with_derivative`, `frame_coordinate_with_derivative` and every jacobian built on them (camera parameters, the bundle adjustment) are off by the size of the distortion gradient: 2.3% at the edge of the archive's camera (analytic 1.982e-05, finite difference 2.029e-05). The values are right; `CameraRadialDistortionAndTransform` inherits it | W (a wrong derivative) | V | py | old | confirmed (`0036`) | F4 (Camera: derivative against finite difference) |
| 37 | **`ArgusCamera.frame_coordinate` ignores the principal point.** It computes from `number_line(0) / 2` and `number_sample(0) / 2` (`argus_camera.cc:78`), while `sc_look_vector` and `frame_coordinate_with_derivative` (inherited from `QuaternionCamera`) use `principal_point`. The two agree only while the principal point is the default. It is a fitted parameter (the mask is all true): after `principal_point(0, ...)` moves it by 10 pixels, `frame_coordinate(sc_look_vector(fc))` is 10 pixels from `fc`, and the jacobian says 1 where the function doesn't move | W | V | py | old | confirmed (`0037`: (100, 200) comes back as (90, 190)) | F4 (Camera: parameter jacobian against finite difference) |
| 38 | **The look vector of `RpcImageGroundConnection` and `RsmImageGroundConnection` points up.** `cf_look_vector` returns a point at the RPC's height offset and the vector from it to the point 10 m higher (`rpc_image_ground_connection.cc`, `rsm_image_ground_connection.cc:40`); every other connection returns the sensor position and a vector toward the ground. `Dem::intersect` walks along the vector from the top of the atmosphere, so with these it walks away from the ground: `igc.dem.intersect(pos, lv, 1.0)` and `IgcRayCaster(igc)` fail with "failed to converge. Often this is due to invalid data". The interface's comment allows "a position on the surface"; it says nothing of the direction | E (a generic tool fails on two implementations) | V | py | old | confirmed (`0038`: look vector . up = 0.849; `Dem.intersect` fails) | F4 (ImageGroundConnection: ground point in front of the sensor) |
| 39 | **`Rpc.ground_coordinate(ic, height)` and `Rsm.ground_coordinate_z` stop at 0.1 pixel, not the 0.01 their comments say.** Both call `root(eq, xint, 0.1)` (`geocal_rpc.cc:732`, `rsm.cc:373`), where the last argument is the sum of the absolute line and sample residuals, under the comment "We only look for a 0.01 pixel accuracy". `image_coordinate(ground_coordinate(ic, h))` is off by 0.027 pixel at 1000 m and 0.036 at 1500 m for the archive's RPC (0.0006 at 0 m). The maintainer's need is 0.01 for a round trip | W (accuracy below what is stated) | V | py | old | confirmed (`0039`) | F4 (ImageGroundConnection: round trip) |
| 40 | **`IgcRollingShutter.image_coordinate` fails for the ground points of the first line, and is 0.2 pixel off in sample near the last.** (a) `image_coordinate(ground_coordinate(ImageCoordinate(0, s)))` raises `ImageGroundConnectionFailed`: the bracket test `eq(0) * eq(tmax - tmin) > 0` (`igc_rolling_shutter.cc:275`) fails when the root is at the end of the bracket. (b) The time is solved to 0.01 of a line time (`:65`), which is 0.01 pixel in line; in sample it is that times the image motion per line time, 0.22 pixel for the archive's object (which moves 20 pixels per line time: not a realistic rolling shutter, so (b) is small in real use) | E (a), W (b) | V | py | old | confirmed (`0040`) | F4 (ImageGroundConnection: round trip) |
| 41 | **The default `image_coordinate_jac_cf` is a one-sided difference with a 0.1 m step** (`image_ground_connection.cc:265`), which is smaller than the noise of the `image_coordinate` it differences when that is solved iteratively (`Ipi`, refraction: about 1e-5 pixel, the amount accepted for a coordinate in F5). Elements of the jacobian are 1% to 4% off for the archives' `IpiImageGroundConnection` and for `OrbitDataImageGroundConnection` with refraction, and 33% for an `Ipi` connection with refraction (against a 10 m central difference, which agrees with 1 m). `IgcRollingShutter` and every other connection without its own jacobian use it (the RPC, RSM and map connections have their own). And for a ground point seen within 0.1 m of the image edge it raises | W (a wrong derivative) | V | py | old | confirmed (`0041`: 33%) | F4 (ImageGroundConnection: jacobian against finite difference) |
| 42 | `SpiceKeplerOrbit.orbit_data` doesn't check the time against `min_time` and `max_time` (`spice_kepler_orbit.cc`); `KeplerOrbit` and the list orbits raise | E | I | py | old | confirmed (`0042`) | F4 (Orbit: outside the range raises) |
| 43 | **Six orbit classes return no derivatives, with no error.** `orbit_data(TimeWithDerivative)` of `OrbitTimeShift`, `OrbitScCoorOffset` (`orbit_quaternion_list_offset.h:127`), `SpiceOrbit`, `SpiceKeplerOrbit`, `SpicePlanetOrbit` and `TleOrbit` is `return orbit_data(T.value())` under the comment "Right now don't handle derivatives" (`orbit_time_shift.h:25` and the like). The result has an empty gradient: the derivative with time is lost for all six, and for the two that wrap another orbit (`OrbitTimeShift`, `OrbitScCoorOffset`) so are the derivatives with the wrapped orbit's parameters. A jacobian computed through one of them (`Ipi`, `image_coordinate_jac_parm`) is zero or partial, silently, so a fit behind an `OrbitTimeShift` doesn't move the orbit. `KeplerOrbit`, `OrbitOffsetCorrection`, the list orbits and `OrbitDes` are right; `SpotOrbit` raises "Not implemented yet", which is the honest form | W (a wrong derivative) | V | py | old | confirmed (`0043`: 7490 m/s against no gradient) | F4 (Orbit: d position / d time against the velocity) |
| 44 | **`Time.time_unix` and `Time.unix_time` are wrong by the leap seconds since 1993.** `time_unix(u)` is `pgs = u - 725846400` (`geocal_time.h:197`): a constant offset from the PGS epoch, in a time scale that counts leap seconds, where unix time doesn't. `Time.time_unix(1709251200)` (2024-03-01T00:00:00 UTC) is `2024-02-29T23:59:50`; `time_unix(0)` is `1970-01-01T00:00:18`; `unix_time()` of `2024-03-01T00:00:00Z` is 1709251210. Right only for 1993 to mid 1993. A time made from `time.time()` or a file's modification time is 10 seconds early | W | V | py | old | confirmed (`0044`) | F4 (Time: epochs) |
| 45 | `SubRasterImage` and `VicarLiteRasterImage` don't check a read against their size: `SubRasterImage(m, 5, 5, 4, 4).read_double(4, 0, 1, 1)` returns the parent's pixel (185.0), `(-1, -1)` too; a `VicarLiteRasterImage` of 10 x 10 reads line 10. Every other image class raises (36 classes checked). The same kind as finding 5 | W | I | py | old | confirmed (`0045`) | F4 (RasterImage: outside the image raises) |
| 46 | The gradient of `x ** 0` at `x = 0` is NaN: `pow` computes `gradient * exponent * pow(value, exponent - 1)` (`auto_derivative.h:833`), 0 times infinity. The value is 1 and the gradient should be 0. `x ** 2` and `x ** 1` at 0 are right | W | V (a corner) | py | old | confirmed (`0046`) | F4 (AutoDerivative: every operator against finite difference) |
| 47 | **`Geocentric.latitude` and `height_reference_surface` are not what the `GroundCoordinate` interface promises.** The interface says the latitude is geodetic for the Earth and the height is above the reference surface (`ground_coordinate.h:61`, `:80`); `Geocentric` returns its geocentric latitude and the height along the radius: for the point `Geodetic(45, 10, 700 km)` it gives 44.8266 and 700003.557. Code that converts through `convert_to_cf` is right (`MapInfo.coordinate`, `distance`); code that reads `.latitude` of a `GroundCoordinate` it was handed is 0.19 degrees (21 km) off if that is a `Geocentric`. 54 calls of `latitude()` in `lib/` not yet read for this (F3) | W | V | py | old | confirmed (`0047`) | F4 (coordinates: each class there and back) |
| 48 | `DatumGeoid96.undulation` has a step at the date line: -9.5142 m at longitude 179.99 and at 180, -9.5900 m at -180 and at -179.99 (latitude 34.2; 5 cm at the equator). The grid is not interpolated across the wrap | W (centimeters) | V | py | old | confirmed (`0048`) | F4 (Datum: date line) |
| 49 | **`OffsetImageGroundConnection.parameter_with_derivative` raises once gradients are set, when the connection inside has no parameters.** The getter sizes its result with the number of variables of the *inner* connection's parameters (`image_ground_connection.cc:460`: `res(2 + rest.rows(), rest.number_variable())`), 0 when there are none, and then assigns the line and sample offset, which have 2 after `add_identity_gradient`: "Size of gradient in AutoDerivative doesn't match value you are trying to assign. Size of destination is 0 and size of source is 2". A second `add_identity_gradient` raises the same. An offset over an RPC image or an orbit model without parameters, the plain use, can't be given gradients twice or have them read | E | V | py | old | confirmed (`0049`) | F4 (WithParameter: identity gradient) |
| 50 | **`IgcArray.image_coordinate_jac_parm(i, gc)` has the image's columns only, not the collection's.** With the default `Assume_igc_independent`, `add_identity_gradient` gives each image its own gradient (`igc_array.cc:164`) and the collection's `image_coordinate_jac_parm` is the base class's, which returns the image's jacobian as it is (`igc_collection.h:107`): 2 x 17 for image 1 of two images with 17 parameters each, where the collection has 34 and those 17 columns are parameters 17 to 33. `image_coordinate_jac_parm_fd` of the same collection is 2 x 34, and `collinearity_residual_jacobian` places the columns (`igc_array.cc:140`), so the bundle adjustment is right; nothing in `lib/` or `python/` calls the collection's `image_coordinate_jac_parm`. The parameter jacobian of the collection, read as such, puts image 1's derivatives on image 0's parameters | W | V | py | old | confirmed (`0050`: (2, 17) against (2, 34)) | F4 (IgcCollection: a column per parameter) |
| 51 | `RasterImage.read` of a `UInt32` image wraps values of 2^31 and above to negative numbers, with no error: 4294967295 reads as -1, 3000000000 as -1294967296. `read` returns `int`. `read_double` and `interpolate` are right. Every GDAL driver tried (GTiff, ENVI, HFA, NITF) | W | V (a valid file) | py | old | confirmed (`0051`) | F4 (every element type written and read back) |
| 52 | **`GdalRasterImage.read_all_bands` of a floating point file returns images whose `read_double` is truncated to integers.** The bands are `MemoryRasterImageRef<float>` (or `<double>`), which overrides `unchecked_read_double` and not `read_double` (`memory_raster_image.h:169`), so `read_double` is the base class's: the `int` read cast back (`raster_image.cc:411`). 1.5 reads as 1.0, -2.25 as -2.0, 1e30 and 3e9 as -2147483648. `interpolate` on the same image is right, so the two disagree. The same file opened one band at a time is right. `read_all_bands` exists to read a multiband file in one pass; for a float file it silently gives integers | W | V | py | old | confirmed (`0052`) | F4 (multiband against each band) |
| 53 | **`read_double` of `RasterSubSample` and `MapReprojectedImage` is truncated to integers for a floating point image** (siblings of 52). `RasterImage::read_double` is by default the `int` read cast back (`raster_image.cc:411`); a class whose values are real has to override it, and these two (and `MemoryRasterImageRef<float>`, finding 52) override only `unchecked_read_double`. A Float32 file seen through `RasterSubSample(im, 2, 2)` reads 5.000 where the pixel is 5.550; through `MapReprojectedImage` 2.000 where it is 2.925. `interpolate` and `unchecked_read_double` on the same object are right. A map projected float image (a DEM, radiance) written out with `read_double` loses its fractions, silently. `SubRasterImage`, the tiled files, `CalcRaster` and the memory images are right | W | V | py | old | confirmed (`0053`) | F3 (sweep from finding 52: every class with `unchecked_read_double` and no `read_double`) |
| 54 | **The GLAS/GFM ids are python attributes on the image ground connection, and python attributes on a bound object don't survive.** `igc.platform_id = "MRO"` (`mars_igc.py:206`, `isis_to_igc.py:145` and five more places, `boost_nitf_glas_gfm:36`) is lost by `pickle`, by `write_shelve`, and when the object comes back from a C++ holder after the python object was dropped. `GlasGfm.create` then reads `igc.platform_id` (`glas_gfm.py:106`): `AttributeError` for a connection that was shelved, sent to a worker process, or taken from a collection | E | V | py | old | confirmed that the attribute is lost three ways (`0054`); the `AttributeError` by reading | F3 (python attributes on bound objects) |
| 55 | `shelve_image --multi-band` fails for a GDAL file: `GdalMultiBand` can't be written to a shelve ("unregistered class - derived class not registered or exported"). The option is in the usage text; the VICAR branch of the same option works. `GdalMultiBand` is among the classes with `pickle=False` in the table | E | V | py | old | confirmed (`0055`; the program itself run under both versions by `bin_compare.py`) | F8.1 |
| 56 | More sizes and shapes that are not checked (the sweep of every array argument and range check; the earlier sweep covered what the probe reached). Confirmed: `SubRasterImage(m, 5, 5, -3, 4)` makes an image with -3 lines (`sub_raster_image.cc:31`: a negative size only widens the limit; `FeatureDetector::ip_grid` passes a negative size when `Border` is over half the image); `CameraRadialDistortionAndTransform` takes its six arrays unchecked and returns garbage (6.9e-310) with arrays of one element; `SpotOrbit` with no points aborts; `OrbitArray` with no points is a segmentation fault (`orbit_array.h:133`: `begin()` of an empty map); the `GdalRasterImage` copy constructor with a band the source doesn't have is a segmentation fault, after writing the output file (`gdal_raster_image.cc:362`); `PosCsephb` sampled from an orbit with a step longer than the time range has one row and `pos_vel` then indexes row -1 (`orbit_des.cc:237`). By reading, not run: `MaterialDetect`'s class id range uses the largest of three arrays (`material_detect.cc:118`); `RayCasterResampler::final_rad_step` (`ray_caster_resampler.cc:159`); `Msp` (`msp.cc:249`, `:424`); the `GlasGfmCamera` array setters (`glas_gfm_camera.h:345`, `:390` to `:437`) and its `% static_cast<int>(delta_sample_pair_)`, a division by zero for a spacing under 1 (`glas_gfm_camera.cc:805`); `RsmAdjustableParameterB` and `RsmIndirectCovarianceB` `row_power` (`rsm_adjustable_parameter_b.h:65`); `DidDatum::undulation` at latitude -90 and longitude 180 (`did_datum.cc:73`); the fit counts of 1 in `Rsm::generate_data`, `RsmBase::generate_data`, `RsmGrid` (`rsm.cc:100`, `rsm_base.cc:78`, `rsm_grid.cc:390`); `int` overflow in `Lstart + Number_line` (`calc_raster.cc:195`, `image_mask_image.cc:56`, `raster_image.cc:132`) | C, W | I | py | old | confirmed for six (`0056a` to `g`; `f` and `g` are in the file of `0064`); the rest by reading | F3 (bounds and shapes) |
| 57 | **`DemMapInfo::height_range` asks the datum for the wrong place.** It loops line `i` and sample `j` and calls `map_info_.ground_coordinate(i, j)` (`dem_map_info.cc:444`), which takes x then y: the undulation is taken at the pixel with the two indexes swapped. For a 4000 x 10 DEM of zeros with the EGM96 geoid, the range over an area whose geoid is -34.83 to -32.58 m comes back as -39.48 to 0.00. With a DEM wider than its mirrored index allows it raises or reads another latitude. Right for a constant datum, and on the diagonal. `SrtmDem`, `GdalDem`, every map DEM with a geoid; the range is what the ray casters use for the start of an intersection | W | V | py | old | confirmed (`0057`) | F3 (line and sample against x and y) |
| 58 | **`MapInfo.intersection` and `map_union` are a pixel off when the other map has another pixel size.** They take `Mi.ground_coordinate(0, 0)` and `(nx, ny)` as the other map's corners (`map_info.cc:235`, `:264`); those are the centre of its first pixel and half a pixel past its last. In this map's pixels the half pixel of a coarser map is not half a pixel. A 100 x 100 map intersected with the same area at half the resolution gives 99 x 100 starting one pixel in; the union is 101 x 100. Equal pixel sizes cancel, which is what the tests and my F4 check had. `tie_point_collect.py:636` and `surface_image_to_image_match.cc:40` use the union | W | V | py | old | confirmed (`0058`) | F3 (half pixel conventions) |
| 59 | **`Rpc.image_coordinate` of a `Geocentric` point is in the wrong place** (finding 47 at a caller). `Rpc::image_coordinate(const GroundCoordinate&)` passes `Gc.latitude()` (`geocal_rpc.h:268`, `:308`; `rpc_image_ground_connection.cc:126` the same): for a `Geocentric` that is the geocentric latitude. The point that a `Geodetic` maps to (5.00, 5.03) maps to (37713, -523). `LnLookVector::enu_to_cf` (`look_vector.cc:220`) and `SpiceDem::surface_point` (`spice_dem.cc:31`) read `.latitude()` the same way | W | V | py | old | confirmed (`0059`) | F3 (callers of `latitude()`, from finding 47) |
| 60 | **An image map projected onto its own map loses its first and last column.** `RasterImage::interpolate` refuses the last pixel centre (`raster_image.h:156`: `range_check(Line, 0.0, number_line() - 1)`, the end excluded, though the value there needs no neighbour), and the resamplers test `>= number_line() - 1` and treat a coordinate of -1e-13 as outside (`map_reprojected_image.cc:50`, `geometric_model_image.cc:50`, `igc_map_projected.cc:385`, `geocal_rpc.cc:240`, `rpc_image.cc:121`). `MapReprojectedImage(m, m.map_info)` of a 10 x 10 image of sevens has zeros in columns 0 and 9; at twice the resolution the outer row and column on every side are zero | W | V | py | old | confirmed (`0060`) | F3 (`<` against `<=` at image edges) |
| 61 | `OgrCoordinate.to_utm` of a point at longitude 180 gives zone 0 (`ogr_coordinate.cc:794` computes 61); -180 gives 1 and 179.9 gives 60 | W | V (the date line) | py | old | confirmed (`0061`) | F3 |
| 62 | `DemMapInfo::height_range` starts its maximum at `std::numeric_limits<double>::min()`, the smallest positive number, not the lowest (`dem_map_info.cc:432`): where every height is -50 m the range is -50 to 2.2e-308. Any area below the ellipsoid gets a maximum of 0 | W | V | py | old | confirmed (`0062`) | F3 |
| 63 | `PosCsephb` and `AttCsattb` with nearest neighbour interpolation take the sample before, not the nearest (`orbit_des.cc:188`, `:236`: `floor`): 0.9 of a step after sample 0 gives sample 0, and `max_time` gives the last but one. Linear and Lagrange are right | W | V | py | old | confirmed (`0063`) | F3 |
| 64 | **`OrbitListCache` keeps its cache when the orbit under it changes.** It derives from `Observer<Orbit>` and its comment says the cache is thrown away when the orbit changes, but nothing calls `add_observer` (`orbit_quaternion_list.h:251`, `.cc:175`), and its `notify_update` doesn't pass the change on. After the parameters of the `OrbitOffsetCorrection` under it move the orbit by 3742 m, the cache moves by 0. A fit of an orbit behind an `OrbitListCache` sees no change in the image coordinates. The unit test calls `notify_update()` by hand | W | V | py | old | confirmed (`0064`) | F3 (caches and observers) |
| 65 | **The `KeplerOrbit` setters don't notify** (`orbit.h:989` to `:1079`: `epoch`, `semimajor_axis`, `eccentricity`, `inclination`, `right_ascension`, `argument_of_perigee`, `mean_anomoly`). An `OrbitDataImageGroundConnection` made on the orbit keeps its orbit data: after `k.inclination = 60` the same connection gives the same ground point, a new connection one 2,354 km away. By reading, the same for `OrbitOffsetCorrection.use_local_north_coordinate` and `outside_is_error` (`orbit_offset_correction.h:96`), the `SensrbCamera` distortion setters (`sensrb_camera.h:104` to `:153`), `OrbitDes.naif_code`, `SpicePlanetOrbit.aberration_correction`, `CombineOrbit::add_orbit` | W | V | py | old | confirmed for `KeplerOrbit` (`0065`); the others by reading | F3 (setters of observable classes) |
| 66 | **An orbit that wraps another doesn't pass on the inner orbit's changes.** `OrbitCorrection` (so `OrbitOffsetCorrection`, `OrbitPiecewiseCorrection`), `OrbitScCoorOffset`, `OrbitQuaternionListOffset`, `OrbitTimeShift`, `CombineOrbit` and `SubCamera` don't observe what they wrap. With an `OrbitOffsetCorrection` of an `OrbitOffsetCorrection`, moving the inner one by 3,742 m leaves an image ground connection on the outer one where it was; a new connection is 3,335 m away. By reading: `IpiImageGroundConnection`'s look vector cache is keyed on the subpixel counts only and ignores a change of `ipi.band` or `ipi.camera` (`ipi_image_ground_connection.cc:78`); `SpiceKernelList.kernel_list` set after a load is never loaded (`spice_kernel_list.cc:39`); `VicarFile` keeps its `map_info_` when the GEOTIFF labels change (`vicar_file.cc:502`); `IgcRayCaster`'s subpixel setters resize the cache that the next position starts from (`igc_ray_caster.h:143`) | W | V | py | old | confirmed for the nested correction (`0066`); the others by reading | F3 (caches and observers) |
| 67 | **Program options that are accepted and ignored** (python; the kind of finding 20). `abachd --pre-ms --subset ...` reads the pre-event multispectral file into `<pres_ms>` (a typo in the usage text, `abachd:21`), so `args.pre_ms` is empty and the file is not used; `mars_nest --thr-res=f` is documented with a default and the code passes `thr_res=10.0` (`mars_nest:340`); `rsm_tiepoint --grid-spacing` and `rsm_improve --verbose` are never read. And `tp_collect --add-tp` with a `.json` output that doesn't exist yet stops with `FileNotFoundError`: the handler that is there for this case catches `(KeyError, RuntimeError)` (`tp_collect:369`), which covers `.xml` only | W, E | V | py | old (the three option cases read in the 1.28 source: the same) | by reading, from `bin_usage.py`; the exception types run (`read_shelve` of a missing `.json`: `FileNotFoundError` in both versions) | F8.2 |
| 68 | `Rpc::generate_rpc` spaces its fit grid with an integer division (`geocal_rpc.cc:94`: `(Igc.number_line() / Nln) * i`, both `int`): with 39 lines and the default 20 it samples lines 0 to 20 and never the other half of the image; with 19 lines every point is on line 0; with 1019 the last grid line is 1000, not the last line the comment says it nails down. The fit is then an extrapolation over the rest | W | V (a small image) | py | old | by reading | F3 (float against integer arithmetic) |
| 69 | An `IbisFile` column indexed out of range from python crashes: `col[-1]`, `col[n]` and `for x in col` go straight to `data[size_t(i)]` (`ibis_file_extension.py:34`, `ibis_file.h:75`). An abort in 2.0, a segmentation fault in 1.28. A python loop over a column never gets the `IndexError` that ends it | C | I (`for x in col` is valid python) | py | old | confirmed (`0069`) | F8.4 (the python diff read) |
| 70 | `GaussianStretch` scales the brightest pixel to 32768.0 and stores it as a 16 bit integer (`gaussian_stretch.py:24`): the maximum of the image goes into the VICAR stretch as -32768. The scale should be 32767 | W | V | py | old | confirmed for the arithmetic (`0070`: `[32 16384 -32768]`); the program not run (VICAR) | F8.3 (uncovered python functions read) |
| 71 | **A subset of a HiRISE or LRO NAC image gets the times of the top of the image.** `HiriseIsisToIgc.isis_to_igc` sets `sline = 0` and never sets it from `subset[0]` before `tstart += sline * tspace` (`isis_to_igc.py:861`, `:905`; the CTX handler sets it, `:180`); `LroNacIsisToIgc` takes the subset's lines for the image and doesn't move `tstart` at all (`:717`, `:743` to `:755`). With a subset that starts at line n, every ground location is n lines along track from where it should be, with no error. The LRO NAC handler also ignores the subset's samples | W | V | py | old (not run: ISIS) | by reading | F8.3 (uncovered python functions read) |
| 72 | **`Rpc::generate_rpc` never samples the top of the height range.** The heights of the fitting grid are `height_offset + height_scale * (ih * 2.0 / Nheight - 1)` for `ih` from 0 to `Nheight - 1` (`geocal_rpc.cc:102`), so they run from the minimum to `offset + scale * (1 - 2 / Nheight)`: with the default 20 levels the top 10% of the range the caller asked for has no point, and the RPC is extrapolated there (the comment above says the edges are nailed down because an RPC extrapolates poorly; lines and samples do reach the last pixel). The divisor should be `Nheight - 1`. Same function as 68 | W | V | py | old | by reading (found reading a surviving mutation: no test notices a change to this line) | F10.5 |
| 73 | **A new VICAR file closed before every pixel is written holds memory that was never set.** `VicarRasterImage("f.img", "BYTE", 4, 70000)`, closed with nothing (or one pixel) written, has 4,372 pixels that aren't 0 at the start of the data, the same ones in the copy read back by plain file I/O, `VicarLiteRasterImage`, the VICAR library and GDAL. With 10 x 10, or HALF, or REAL 50 x 300, all pixels are 0. The label is 70000 bytes and `BUFSIZ=77824`: it looks like the rest of the VICAR library's label buffer written out as the first data, so this is the VICAR library's, not geocal's. A file every pixel of which is written (the usual case) is not affected; a file with pixels left out isn't reproducible, and holds whatever the process had in memory. Program: `findings/0073_vicar_new_file_unwritten.py` | W | V | py, C++ | old (VICAR RTL) | probe (the large file probe's own files read back wrong) | F7.3 |
| 74 | **A refused `write` on a `VicarRasterImage` ends the process when the object is destroyed.** A file opened with `UPDATE` or `READ` refuses `write(line, sample, value)` ("As far as I can tell, file access must by WRITE, not UPDATE or READ"), which the caller can catch. The tile stays marked as changed, so the destructor writes it again, the same exception leaves a destructor, and that is `std::terminate` (exit 134), also at interpreter exit. `write(line, sample, array)` is refused before the tile is touched and doesn't do this. Two more things in it: `UPDATE` exists as an access type and can't write a pixel; and the message has a typo ("must by"). `GdalRasterImage` refuses a write to a read only file and lives. Same in 1.28. Program: `findings/0074_vicar_update_write_abort.py` | C | V | py, C++ | old | probe | F7.3 |
| 75 | **`write` on a `VicarLiteRasterImage` opened for reading is a segmentation fault.** The file is mapped read only and `VicarLiteFile::write_int` and `write_double` (`vicar_lite_file.h:817`, `:865`) store into the map with no check of the access (they check only for a compressed file). Same in 1.28. Program: `findings/0075_vicar_lite_read_only_write.py` | C | V | py, C++ | old | probe (sibling of 74) | F7.3 |
| 76 | **An XML archive that has lost its closing object tag ends the process.** With the line `</geocal_object>` taken out (43 of the damaged archives of F7 are this), the object is read, then the destructor of boost's `xml_iarchive` finds the stream at its end and throws, and the exception leaves a destructor: `terminate called after throwing an instance of 'boost::archive::archive_exception'`, exit 134, from `serialize_read_generic`, `serialize_read_generic_string` and so `read_shelve`. A file cut off anywhere else, also inside that tag, raises `RuntimeError` as it should (so the usual cut file is handled; a hand edited one, or one cut exactly between the last two tags, is not). Same in 1.28. Also in boost's part: `tracking_level="4294967295"` (or 2147483648) on the top object is a segmentation fault (8 cases) | C | I | py, C++ | old | probe (`damage.py`), program `findings/0076_xml_archive_cut_abort.py` | F7.1 |
| 77 | **A GeoTIFF tie point or pixel scale in a VICAR label that isn't a number gives a `MapInfo` made from memory never set.** `VicarLiteFile` reads `MODELTIEPOINTTAG` and `MODELPIXELSCALETAG` with `is1 >> samp >> line >> h1 >> lon >> lat >> h2` and `is2 >> lon_scale >> lat_scale` and never looks at the stream (`vicar_lite_file.cc:508`, `:518`): the first value that doesn't parse is 0 and the ones after it are whatever was on the stack. `MODELTIEPOINTTAG='(0,0,0,A,20,0)'` gives a map with upper left corner (1.4822e-323, 6.9401e-310) and no error. `VicarFile` and `vicar_ogr.cc` use `parse_double`, which refuses. Program: `py.sh python damage.py --case vicar_label test_pixel_is_area.img num713=A` | W | I | py, C++ | old | probe (`damage.py`, a read without complaint that differs) | F7.1 |
| 78 | **An object read from an archive isn't checked: values that don't fit together are used as they are.** The realistic case is an XML archive, which people edit: one `time_pgs` of an `OrbitArray` changed (`-0.0`) and `position_ci` reads past the end of the array (`orbit_array.h:173`, heap-buffer-overflow in the sanitizer build, a value from elsewhere in memory in the normal one). With a binary archive (pickles, `boost_pcall`) with a bit or a number changed, the sanitizer build stops in geocal code in these places, all the same kind (a size, an index or an enum taken from the archive): `OrbitArray::orbit_data_create` (11 cases), `AutoDerivativeRef::operator=` from `RsmAdjustableParameterA` (7), an enum outside its values in `QuaternionCamera::frame_convention`, `line_direction`, `sample_direction` and when saved again (20), in `VicarLiteFile::load` and `VicarFile::open_unit` (4), `CartLabMultifile::init_loc_to_file` (integer overflow, `cart_lab_multifile.cc:290`), `PiecewiseLinear::print`, `MapInfo::coordinate_to_index` (null pointer), blitz arrays with no data in `OrbitScCoorOffset`, `KeplerOrbit`, `SpotOrbit` (11), CSPICE's `conics_` from `SpiceKeplerOrbit`, a stack overflow from `MagnifyReplicate`, and two reads that don't end (`CcorrLsmMatcher`, a size of 0). In the normal build 82 of the 9,521 damaged binary archives and this one XML archive end the process; 1,883 binary ones are read without complaint with different content (no checksum). About 500 of the sanitizer stops are inside boost's binary archive itself, which doesn't check its input by design. The question for the maintainer is how far to go: checks in the `load` of the classes named here, or a statement that archives are trusted input | C, W | I | py, C++ | old (not run in 1.28) | probe (`damage.py`, sanitizer build): `asan.sh python damage.py --case xml golden/cxx/OrbitArray_Eci_TimeJ2000Creator_.xml num3540=-0.0` | F7.1 |
| 79 | **A VICAR file whose `RECSIZE` is larger than its line makes `VicarRasterImage` write past its buffer.** With `RECSIZE=12` and `NS=10` (BYTE; one character of the label changed), `zvread` copies 12 bytes into the tile buffer geocal sized from `NS` (`VicarFile::zvreadw`, `vicar_file.cc:1139`, from `VicarTiledFile::read_tile`, `vicar_tiled_file.h:95`): heap-buffer-overflow in the sanitizer build, `corrupted size vs. prev_size` and abort in the normal build with `RECSIZE=50`. `VicarFile` doesn't compare `RECSIZE` with `NS`, the pixel size and `NBB` when it opens the file. `VicarLiteRasterImage` and GDAL read the same files without a memory error | C | I | py, C++ | old (not run in 1.28) | probe (`damage.py`): `asan.sh python damage.py --case vicar_raster vicar.img bit87.2` | F7.1 |
| 80 | **The VICAR library overruns a buffer on its stack for a damaged label.** `test_pixel_is_area.img` with one bit of the label changed (`bit612.4`): `strncpy` in `find_entry`, from `zlninfo`, called by `VicarFile::open_unit` (`vicar_file.cc:423`), writes 39 bytes past a stack buffer (sanitizer build; the normal build reads the file). It is in `libvicar_rtl`, not geocal: a label item name longer than the library's fixed length. For the VICAR library's maintainers; geocal can only avoid it by reading labels itself, as `VicarLiteFile` does | C | I | py, C++ | old (VICAR RTL) | probe (`damage.py`): `asan.sh python damage.py --case vicar_raster test_pixel_is_area.img bit612.4` | F7.1 |
| 81 | **A count in an archive is believed before anything is read, so a damaged one takes all the memory there is.** `<count>2147483647</count>` in an XML archive (72 of the damaged archives) makes boost's vector and blitz array loads allocate for that many items first: up to 32 GB asked for, and where the items are then set (a `vector<double>`, a blitz array) the memory is really taken. Five of these at once put frenchpeas into swap during this step (one reader at 4.7 GB and growing). With a limit on memory the result is `RuntimeError: vector::reserve` or `MemoryError`, which is right; without one the machine stops answering before any error. Boost's part mostly; geocal's own array loads (`blitz_array_serialize_support`) could compare a count with what is left of the file | C | I | py, C++ | old | probe (`damage.py`; seen as the machine's memory) | F7.1 |
| 82 | **Four readers answer a damaged file with `basic_ios::clear: iostream error` and nothing else.** `QuickBirdAttitude`, `QuickBirdEphemeris`, `QuickBirdTimeTable` (17 of 22 exceptions) and `ArgusOrbit`: the text is the C++ library's for a stream with exceptions on, it names neither the file nor what was expected. (The other readers that don't name the file say at least what was wrong: `Can't convert "..." to a number`, `Not enough characters to read`; the DES and TRE readers work on strings and have no file to name.) Also: `IkonosReflectance` on a metadata file with a field missing raises `AttributeError: 'IkonosReflectance' object has no attribute 'year'` | E | I | py, C++ | old | probe (`damage.py --report DIR --exc`) | F7.1 |
| 83 | **When closing a VICAR or IBIS file fails, the destructor closes it again and the VICAR library crashes.** With the disk full (`write` fails with ENOSPC; also a failing `close` or `ftruncate`), `VicarRasterImage.close()` and `IbisFile.close()` raise as they should (`Call to zvclose failed`, `Call to IBISFileClose failed`). The object still believes the file is open, so `~VicarFile` calls `zvclose` on the same unit again (`vicar_file.cc:467`, `:483`; segmentation fault in `v2_check_out_lbl_on_close`) and `~IbisFile` flushes its columns into the closed file (`ibis_file.cc:259`, `:172`; segmentation fault in `IBISColumnWrite`). So a full disk ends a python process with a segmentation fault just after the error it could have handled; in C++ the crash comes while the exception unwinds. 49 of the 2,052 fault injection runs of F9 are this (suites `vicar_dem`, `cart_lab_multifile`, `datum_geoid96`, `ibis`, `tie_point`, `vicar`). The message is also out of order: the text starts with an empty line and `Vicar Status Code: 28` runs into the next sentence. Program: `findings/0083_0086_io_errors.sh` | C | ENV | py, C++ | old (not run in 1.28) | probe (`fault.py`), then its program in the sanitizer build | F9.1 |
| 84 | **A write error is silent for every file written through GDAL.** `GdalRasterImage` (new file, copy of another image, any driver: GTiff, the VICAR plugin) with the disk full: `write`, `flush`, `close` and the destructor all return with no error, GDAL prints `_tiffSeekProc: No space left on device` on stderr, and the file left behind is cut off (it can't be opened, or reads as zeros where the tiles are missing). geocal never looks at what `GDALDataset::FlushCache` returns (`geocal_gdal.h:268`, `:597`) nor at `GDALClose` (`:136`), and has no check of `CPLGetLastErrorType` after a write. Seen in the suites `gdal_dem`, `gdal_datum`, `gdal_multi_band`, `geocal_gdal`, `raster_image` as tests that fail on their numbers with no exception, or pass. Every program that writes its output with GDAL (most of `python/bin`) can so end with status 0 and a damaged output file. Programs: `findings/0083_0086_io_errors.sh`, and `full_disk.py` (a limit on the file size, no strace) | L | ENV | py, C++ | old (not run in 1.28) | probe (`fault.py`), confirmed two ways | F9.1 |
| 85 | **A read error in an MSPI configuration file gives a configuration with nothing in it.** `MspiConfigFile` (and `IfstreamCs` under it) takes a failed read for the end of the file: with the first `read` of `AIRMSPI_CONFIG_CAMERA_MODEL_0003.config` failing (EIO), `MspiGimbal(fname)` is built with `epsilon`, `psi` and `theta` 0.0 instead of 1.25, 0, 0.059, and no error. Two things: the stream's `bad()` is never looked at after reading, and `MspiGimbal` takes 0 for a value the file doesn't have. Program: `findings/0083_0086_io_errors.sh` | W | ENV | py, C++ | old (not run in 1.28) | probe (`fault.py`) | F9.1 |
| 86 | **A read error in a SPICE binary kernel gives a position of NaN, not an error.** With the tenth `read` of `iss_2015.bsp` failing (EIO), `SpiceOrbit.position_cf` returns NaN coordinates and CSPICE signals nothing (a failed read of the file record, read 5 or 16 of a `.bpc`, does give `SPICE(FILEREADFAILED)`; a failed read of a text kernel gives the right result on the 1st, 2nd and 5th read of `naif0012.tls`, and on the 3rd a `SPICE(NOLEAPSECONDS)` that doesn't mention a read error). It is CSPICE's, through the f2c I/O library. What geocal can do is refuse a NaN state from `spkezr`. After any failed kernel load the process stays without that kernel: later calls fail with messages about missing data (`MISSINGTIMEINFO`, `FRAMEDATANOTFOUND`), not about the file. Program: `findings/0083_0086_io_errors.sh` | W | ENV | py, C++ | old (CSPICE) | probe (`fault.py`) | F9.1 |
| 87 | **With a long `SPICEDATA`, a forked child that outlives its parent can't use SPICE.** A kernel directory whose path is too long for CSPICE is reached through a link in a temporary directory (`/tmp/geocal-spice-XXXXXX/d0`), which the process that made it removes when it exits (`spice_helper.cc:109`, the check of `creator_pid` is there so a child doesn't remove it). A child made with `fork` loads the kernels again on its first SPICE call (`:752`), through the parent's link: once the parent has exited the call fails with `SPICE(NOSUCHFILE) -- The attempt to load "/tmp/geocal-spice-.../d0/geocal.ker" ... failed`. Only with a directory that needs the link, and a child that goes on after its parent (a daemon, a job handed off): rare. This is the item review pass 2 §3.16 left for pass 3. Program: `findings/0087_fork_long_spicedata.py` | E | ENV | py, C++ | new (the link directory is 2.0's; 1.28 can't use such a directory at all) | probe | F9.4 |
| 88 | **The tests don't compile without HDF5.** `thread_safety_marking_test.cc` uses `CalcRaster` (`:191`) and gets `calc_raster.h` only through headers it includes inside `#ifdef HAVE_HDF5` (`:35` to `:42`), so a build configured `--with-hdf5=no` stops in `make all` ("expected class-name before '{' token"). The library itself compiles. Log: `geocal-build/bug_hunt/without/nohdf5/build.log` | E (the build) | V (a supported configure option) | build | new (the test file is new in 2.0) | confirmed by the build (`without_builds.sh nohdf5`) | F9.3 |
| 89 | **An RPC set on a GDAL file is lost with no error when GDAL's auxiliary files are off.** With `GDAL_PAM_ENABLED=NO` (set by people who don't want `.aux.xml` files beside their data), `GdalRasterImage.set_rpc` on a new NITF or ENVI file returns normally and the file read back has `has_rpc` False; GTiff keeps it (it stores the RPC in the file). The library's own test `gdal_raster_image/nitf_driver_round_trip` fails with the setting, which is how it was seen (the fault runs and the option builds go through `py.sh`, which sets it). The sibling the maintainer left open: `rpc` set on a file opened read only | L | ENV | py | old | confirmed (`0089`) | F9.1, F9.3 |
| 90 | **`CcorrMatcher` searches one pixel less on one side, and matches the truncated reference location.** The loop over offsets stops before the last one (`ccorr_matcher.cc:143`: `i < target.extent(0) - templ.extent(0)`), so with the default sizes the match is found from 14 pixels before the guess to 13 after, not 14: with the true place 14 pixels after the guess it returns success at another place. And the reference location is truncated to a whole pixel (`:71`) and the result is the match of that pixel, so for a reference location of 100.7 the result is 0.7 pixel low, with a reported uncertainty of 0.5. `CcorrLsmMatcher` then starts the least squares step from it. Candidate K1 of §2.1 | W | V | py | old (same numbers in 1.28) | confirmed (`match_truth.py`; the two cases in the F4b record) | F4b.1 |
| 91 | **The interpolation type of a CSEPHB or CSATTB DES isn't checked.** `PosCsephb::des_read` and `AttCsattb::des_read` store the one digit field as the enum whatever it is (`orbit_des.cc:446`, `:647`). With a 5 or 9 there the object is made, and `pos_vel` returns memory never set (`[0, 0, 6.9e-310]`): none of the three branches is taken and nothing raises. The DES comes from a NITF file, so from outside | W | I | py | old | confirmed (`0091`); found by the fuzzer (10,365 inputs, all this) | F7.2 |
| 92 | **More numbers in RSM TREs used unchecked** (siblings of 23 and 26, from the fuzzer). `RsmMultiSection::read_tre_string` converts lines and samples per section times the count to `int` with no check (`rsm_multi_section.cc:570`, `:572`): `4e+12` there is undefined behaviour (the sanitizer build stops; an ordinary build gets a meaningless `max_line`). `RsmGrid::read_tre_string` with a count that passes its checks asks for 3.2 GB in one allocation (one input) | C | I | py | old | by the fuzzer (503 inputs and 1; `geocal-build/bug_hunt/fuzz/out/tre_ms`, `tre_grid`); reproduced with the harness, not as a python program | F7.2 |
| 93 | **A python subclass of `OrbitCorrection` can't be given its orbit.** The class is made to be subclassed (a trampoline; a director in 1.28). C++ has `OrbitCorrection(Orb_uncorr)` and a default constructor; 1.28 exposed both, 2.0 binds only the default one (`orbit_correction_nb.cc:174`: `abstract_init<>(c)`), and `orbit_uncorrected` has no setter: `super().__init__(orb)` is `TypeError`, and a subclass made without it has no orbit to correct (`orbit_uncorrected` is `None`). The other eight subclassable classes have the constructors 1.28 had (compared). No subclass of it in geocal's python or tests; ECOSTRESS and framework not found to have one | A | V | py | new | confirmed, 2.0 against 1.28 (`0093`) | plan §8.4 (`trampoline_probe.py`) |
| 94 | **A `make dist` tarball can't be built.** Unpacked in a clean directory and configured, `make all` stops at once ("No rule to make target 'cxx_python_rules/py.typed'"). Of the files of the repository that a build or an install uses, 168 are not in the tarball: all 75 `python/geocal/*.py` with `__init__.pyi`, `py.typed` and the data files; the rules library's headers (`cxx_python_rules/nanobind/blitz_array.h`, `cxx_python_rules_nb.h`, `gc_shared_ptr.h`, `iostream.h`, `std_array.h`, `type_registry.h`) and `cxx_python_rules.am`; `thirdparty/pocketfft/pocketfft_hdronly.h`; `lib/GeoCalCore/Support/geocal_internal_config.h.in`; `gdal_multi_file.h` and `.cc`; two `config/m4` files. The list: `geocal-build/bug_hunt/dist_missing_files.txt`. Whether 1.28's tarball had its python files was not checked; the nanobind and pocketfft files are new in 2.0. Nothing here uses `make dist` (the conda packages are built from a checkout), so the effect is on anyone who expects the autotools target to work | E (the build) | V | build | new at least in part | confirmed by the build (`without_builds.sh dist`) | F9.3 |
| 95 | **`DemMapInfo::gradient` is half the slope in the second to last row and column, and refuses the last.** The test for a neighbour outside the grid is `xi + 1 >= number_x_pixel()` (`dem_map_info.cc:94`, the same for y), which also takes the last column for outside and puts the centre value in its place: on a plane of 12 columns the slope in x is right in columns 1 to 9, half in column 10, and column 11 raises (or gives 0 with `Outside_dem_is_error` false; `:74` has the same test). So `slope_and_aspect`, `slope_degree` and the others are wrong along two edges of every DEM. (Half at row and column 0 is the documented edge handling.) Candidate K20; the height of the same class at 0.4 pixel past the last centre raises or gives 0, which is one of two readings of an undocumented edge | W | V | py | old (same in 1.28) | confirmed (`candidates/k20_dem_last_row_column.py`) | F13 candidates |
| 96 | **`DemMapInfo::slope_and_aspect` interpolates the aspect the long way round through south.** Between grid points whose aspects are either side of north and none above 300 (`dem_map_info.cc:223` to `:237`): 279.66 and 80.34 degrees on a ridge that falls to the north give 180.00 half way, where 0 is right. The slope and the aspect elsewhere agree with the bilinear value of the corners to 6 decimals. Candidate K2 (the truncation it was listed for is an extrapolated value before the first pixel centre, not clearly wrong) | W | V | py | old (same in 1.28) | confirmed (`candidates/k02_slope_and_aspect.py`) | F13 candidates |
| 97 | **`mars_fix_projection` skips the HiRISE correction in the southern hemisphere.** Its patterns for `latitude_of_origin` and `standard_parallel_1` match no minus sign (`misc.py:233`): a file with `latitude_of_origin` +40 gets the two parameters swapped as intended, one with -40 is left as it was, with no message. Candidate K16, run on two small GeoTIFFs with the real function | W | V | py | old (same in 1.28) | confirmed (`candidates/k16_mars_fix_projection_south.py`) | F13 candidates |
| 98 | **Every save of an `OrbitDataImageGroundConnection` makes later parameter updates slower.** `serialize` adds the object as an observer of its orbit on save as well as on load, so each `pickle.dumps` (or `write_shelve`) adds one more entry: one parameter update takes 38 microseconds before any save, 6.8 ms after 100, 27 ms after 400 and 68 ms after 1,000. The results don't change. A long adjustment that saves its state as it goes slows down steadily. Candidate K12 | L | V | py | old (run under 1.28, 2026-11-29) | confirmed (`candidates/k12_igc_observer_on_save.py`) | F13 candidates |
| 99 | **`MemoryMapArray` leaves its file open when it throws.** 50 failed constructions of a `DidDatum` on a file that is too small ("File too small to fit requested size") leave 50 descriptors open; with the limit lowered an ordinary `open` then fails with EMFILE. Candidate K13 | L | I (a truncated file) | py | old (same in 1.28) | confirmed (`candidates/k13_memory_map_array_fd.py`) | F13 candidates |
| 100 | **`GroundMaskImage` doesn't mask the centres of the last row and column, nor the centre of the first pixel.** On an image that is all mask value, `mask()` is False at pixel coordinate 9.0 of 10 (the test is `i + 1 >= number_line`, the kind of finding 95) and at 0.0 (the coordinate comes back as -1.2e-12 and the outer half pixel counts as outside); `region_masked` over the first or last two pixels is False. With the default that outside is not masked, a mask misses a one pixel frame. Candidate K6; whether the outer half pixel is "outside" is not said, the last centres are not in doubt | W | V | py | old (same in 1.28) | confirmed (`candidates/k06_ground_mask_border.py`) | F13 candidates |
| 101 | **`MapInfo.change_to_geodetic360` moves half of a map that crosses the prime meridian.** On a map from -10 to +10 degrees, longitude +5 is at x index 14.5 before the call and -345.5 after (the left edge becomes 350), while -5 stays at 4.5; the comment says it is the same map with the longitude labelled differently. Maps on one side of 0 and across the date line are right. Candidate K25 (its other three boundaries are right) | W | V (an unusual use) | py | old (run under 1.28, 2026-11-29) | confirmed (`candidates/k25_untested_boundaries.py`) | F13 candidates |
| 102 | Smaller ones from the candidates, each confirmed by its program: `QuickBirdTimeTable.time` refuses lines -0.5 to 0 (inside the first pixel; `ConstantSpacingTimeTable` answers), its `max_line` is one past the last line, and `image_coordinate` refuses the times `time()` gives for the last half line (K4, `k04`); a `Resampler` with a swath pixel at exactly half a map pixel fills pixels that `determine_range` says are outside (K7, `k07`); an `OrbitQuaternionList` of one point is made and then `orbit_data` at its one time is "orbit_data_create not implemented", after reading the end of its map (K8, `k08`); a new `CalcRasterMultiBand` returns an empty array for `read_double(-1, -1, 0, 0)` (K10, `k10`; 1.28 returned cached data for more cases); `RpcImage::fit` (C++ only) writes `dist.img`, `line.img`, `samp.img` and `dump.txt` with fixed names into the current directory (K11, by the files its unit test leaves) | E, W, L | V and I | py and C++ | old | confirmed (`candidates/k04`, `k07`, `k08`, `k10`, `k11`) | F13 candidates |
| 103 | **`Rsm::ground_coordinate` with a planet converter and a `PlanetSimpleDem` is a segmentation fault.** The planet short cut returns `ground_coordinate_z(Ic, sdem->h())` (`rsm.cc:200`), where `sdem` is the cast to `SimpleDem` and is null; `pdem->h()` was meant. The earth case and `ground_coordinate_z` on Mars give the point | C | V | py | old | confirmed (`candidates/f100_rsm_planet_simple_dem.py`) | F11 |
| 104 | **A single section `RsmGrid` read from its TRE can't be used: its line and sample range is 0 to 0.** `RsmGrid::read_tre_string` sets the ranges to 0 as "dummy values" (`rsm_grid.cc:825` to `:829`) and nothing sets them later. `in_valid_range` is False everywhere inside the image and `RsmImageGroundConnection.image_coordinate` raises `ImageGroundConnectionFailed`, from the TRE strings and from a NITF written and read back with pynitf. Rational polynomial, multi section and RP plus grid RSMs are right | W, E | V | py | old (read in the 1.28 source) | confirmed (`f101`) | F11 |
| 105 | **`RsmGrid::tre_string` overflows an `int` with no error.** Each node is written as `static_cast<int>((line - refrow) * 10^nfrac)` (`rsm_grid.cc:744`, `:755`): with 5 fractional digits a grid more than 21,474 lines from its reference row, with 7 digits more than 214, writes garbage that the 11 character field could hold. A 45,000 line image with 5 digits: one node written as 37681.854 reads back as -14157.84; 257 lines with 7 digits: 472 pixels off. The default of 2 digits is right | W (data lost) | V | py | old | confirmed (`f102`) | F11 |
| 106 | **`RsmMultiSection::fit_start(Data)` and `clone` truncate the section size.** `nline_sec * rows` is truncated to an integer (`rsm_multi_section.cc:284`, `:286`; `rsm_multi_section.h:22`): for 1,512 of 220,000 size and section count pairs (7, 11, 13 or more sections) `max_line` is one short and the last line is "not valid" (453 lines in 7 x 7 sections: 451 for 452). `fit(igc)` and `fit_data` are right; `clone()` gives 64.571 lines per section for 64.714 | W | V | py | old | confirmed (`f103`) | F11 |
| 107 | **`Rsm::fill_in_ground_domain_vertex`: three slips.** FULLR and FULLC (the full image size in RSMIDA) are written as `max_line` and `max_sample`, one short (`rsm.cc:695`, `:762`; 299 and 255 for 300 x 256, if the spec means a count); the half pixel inset points are built in `iclist2` but two are appended to `iclist` and the loop reads `iclist[0..3]` (`:709`, `:710`), so the exact corners are tested, 32 of 40 fall outside and the domain always falls back to the bounding box; `LocalZDem(Cconv, int Z)` truncates `min_z` and `max_z` (`:628`). The TRE gets a larger valid domain than intended | W (minor) | V | py | old | confirmed (`f104`) | F11 |
| 108 | **`Rsm.fit` with an `RsmGrid` leaves the cells at the image edge up to a grid step wrong.** Nodes outside the image are NaN and `lagrange_cubic_interp_nan` falls back to one node's value (`rsm_grid.cc:95` to `:165`); nothing in `fit` calls the grid's `extrapolate_*_direction`, only a test helper does. For points the RSM calls valid: `RsmGrid(30, 30, 5)` geodetic 11.8 pixels off at the last line, local 2.8, a 3 x 2 multi section of grids 13.1 and 4.3; after the extrapolate calls 0.002. `mars_rsm.py` fits `RsmGrid(3, 5000, 50, False)` this way | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f109`) | F11 |
| 109 | **An RSM refuses points at the ends of the height range it was fitted for.** `RsmRationalPolynomial` takes its z range from approximate intersections (`rsm_rational_polynomial.cc:368`): fitted from 0 to 1000 m its `max_z` is 999.99935, and 400 of 400 points at exactly the maximum height (a DEM's highest point) are "not valid", so `RsmImageGroundConnection` fails there. `RsmGrid` gives NaN for any plane index below 0 but extrapolates a step above the top: 84 of 400 points at exactly the minimum height, given as `Ecr`, are NaN | E, W | V (the boundary) | py | old | confirmed (`f110`) | F11 |
| 110 | **`RsmRationalPolynomial::fit` over a section keeps points from outside the section.** Its second pass (`rsm_rational_polynomial.cc:384` to `:389`) has no line and sample range test, where `Rsm::generate_data` (`rsm.cc:140`), said to be "the same algorithm", has one. Against `fit_data(generate_data)` over the same range: 0.153 pixel for 0.009 in one section, 0.021 for 0.007 in another, so the sections of `RsmMultiSection.fit` are up to about 17 times less accurate than they could be | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f111`) | F11 |
| 111 | **An `RsmDirectCovarianceA` made in python loses its covariance in the TRE.** `add_image` isn't bound (nor in 1.28), so NPART is always 0, and `tre_string` writes the 7 x 7 triangle anyway with no check against NPART (`rsm_direct_covariance_a.cc:75`): it reads back as a 0 x 0 covariance, no error | L, A | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f107`) | F11 |
| 112 | **A value read from a property changes when the property is set later.** Getters that return a `const&` are bound with nanobind's default `reference_internal`, so python gets a view of the member, not a copy: `t0 = orb.epoch; orb.epoch = t0 + 10; orb.epoch - t0` is 0.0, not 10; after `f = cam.focal_length_with_derivative`, `cam.focal_length = 200` makes `f.value` 200; `f *= 2` writes into the camera past the setter and `notify_update`. About 55 properties have this form (every camera's `*_with_derivative`, `TleOrbit.epoch`, the DEMs' `map_info`, the RSM polynomials; the earlier reader's list). `InterestPoint.image_coordinate`, `FrameCoordinateWithDerivative.line` and `ImageCoordinateWithDerivative.line` alias the same way in 1.28 | W | V | py | **new** for the orbit and camera cases (1.28 right, run); the three coordinate classes old | confirmed, 2.0 against 1.28 (`f191`) | F11 |
| 113 | **`MapInfo.coordinate_to_index` with arrays returns nothing.** The C++ function is bound directly with its results as `blitz::Array&` arguments (`map_info_nb.cc:100`, `:107`); the caster passes a view of the caller's array and the function starts with `resize()`, which reallocates, so the results go where python never sees them: the call returns `None` and the output arrays stay 0. An output array of the wrong size isn't refused. `index_to_coordinate` returns a tuple | W | V | py | **new** (1.28 raised `TypeError`: a loud failure became a silent one) | confirmed (`f190`) | F11 |
| 114 | **`RsmBase.initial_guess` and `RsmAdjustableParameter(A, B).adjustment` lose their results.** They are bound directly with `double&` and `shared_ptr<GroundCoordinate>&` output arguments (`rsm_base_nb.cc:43`, `rsm_adjustable_parameter_nb.cc:22`, the `_a` and `_b` files): they take python numbers, return `None`, and the caller's objects are unchanged | A | V | py | **new** (1.28 raised `TypeError`) | confirmed (`f192`) | F11 |
| 115 | **A Fortran order numpy array is taken for C order wherever the library checks the layout.** `to_blitz` (`cxx_python_rules/lib/blitz_mdspan.h:158`) builds the blitz array with the numpy strides but the default storage, so `ordering()` always says C order, and `to_c_order_const` (`blitz_c_order.h:15`) and `row_major` (`blitz_array_serialize_support.cc:52`) trust it with `isStorageContiguous()`, true for a Fortran array. `RasterImageMultiBand.write` (`raster_image_multi_band.cc:63`, `:77`; `tiled_file.h:654` the same) writes the data transposed for `a.T` or `np.asfortranarray(a)`, and an archive of a blitz member that kept the caller's view is transposed: `CameraRationalPolyomial`'s `kappa_inverse` and its `sc_look_vector` differ after pickle. Steps, reversed views, other dtypes and lists are handled right (10 functions tried). The fix is in the rules library, upstream | W, L | V | py | old (the write and the camera pickle are the same in 1.28) | confirmed (`f193`, `f194`) | F11 |
| 116 | **Appending to a `TiePointCollection` while iterating over it reads freed memory.** `__iter__` is `nb::make_iterator` over a begin and end taken once (`tie_point_nb.cc:169`); the python `extend` (`tie_point_extension.py:456`) loops over its argument while appending, so `tpcol.extend(tpcol)` is that case. The ordinary build sees 3 items where a list sees 103; the sanitizer build stops with heap-use-after-free | C | V (unusual) | py | old in output (1.28's memory not checked) | confirmed (`f195`, with `asan.sh`) | F11 |
| 117 | **`WithParameterNested` and `WithParameterShare` can't be pickled.** Both are exported for serialization (`with_parameter.h:186`), but their bindings have no `pickle_serialization` (`with_parameter_nb.cc:200`, `:294`). The sweep of every factory class in both versions found no other class that 1.28 pickled and 2.0 doesn't | A | V | py | **new** (1.28 pickled them) | confirmed (`f196`) | F11 |
| 118 | **`IgcMapProjected` and `IgcSimulated` with their default arguments return all zeros for a floating point image.** `Read_into_memory` (the default) and `In_memory` copy the image into an integer `MemoryRasterImage` (`igc_map_projected.cc:84`, `igc_simulated.cc:32`, `raster_averaged.cc:262`): a Float32 reflectance of 0.19 to 0.77 comes out 0.0000 everywhere (rms error 0.514), also from `AveragedImageGroundConnection(..., True)`. With the copy off it is right (0.0001). The integer case: with an averaging factor above 1 (the default picks one whenever the map is coarser than the image) the copy goes through `CalcRaster`'s `int` read (`calc_raster.cc:36`) and every average is truncated down, by 0.45 DN on average and up to 0.89 | W | V | py | old (same in 1.28) | confirmed (`f130`, `f142`) | F11 |
| 119 | **`MagnifyReplicate` and `MagnifyBilinear` change the map of the image they are given, and `MagnifyReplicate`'s own map is off.** `Array<double,1> parm = Data->map_info().transform()` (`magnify_replicate.cc:33`, `magnify_bilinear.cc:23`) shares storage with the image's `MapInfo` (a blitz copy is a reference), and the divisions are done in place: after `MagnifyBilinear(raw, 2)` the raw image's pixel size is halved. `MagnifyReplicate` then places its corner on that already divided map: off by (m-1)/(2m^2) raw pixels (0.125 at 2, 0.094 at 4); its data and `MagnifyBilinear` are right | W | V | py | old (2.0 fixed the `MagnifyBilinear` offset in `b45bfdf65`, not the change of the input nor `MagnifyReplicate`) | confirmed (`f131`) | F11 |
| 120 | **`GdalRasterImage.overview(n)` has the full resolution file's map and RPC.** It is built from the dataset (`gdal_raster_image.cc:921`), and the map takes the transform from the dataset and the size from the band (`geocal_gdal.cc:243`): for a factor 2 overview of 400 x 600, its last pixel is at latitude 19.8005 by its map and really at 19.6010, and the RPC puts it at (399, 599) | W | V | py | old | confirmed (`f132`) | F11 |
| 121 | **A planetocentric map written to a GDAL file is lost with no error.** `gdal_map_info` passes the flattening to `SetGeogCS`, which takes the inverse flattening (`geocal_gdal.cc:292`; `inverse_flattening` exists, `planet_coordinate.h:47`): PROJ refuses it, the file gets an empty projection and reads back with no map. `geocal_gdal_test.cc:206` accepts that as a "known limitation" | L | V | py | old | confirmed (`f133`) | F11 |
| 122 | **The NITF corner coordinates are written at the outer corners and read as pixel centres.** `gdal_rpc` writes `NITF_CORNERLAT`/`LON` at image coordinates -0.5 and size - 0.5 (`geocal_gdal.cc:905`), `map_info_from_nitf_corner` reads them as 0.5 and size - 0.5 in GDAL's convention (`gdal_raster_image.cc:496`): a round trip is half a pixel off at every corner and the pixel size 3 to 5 percent off. Which side is right is not settled; the function is documented as approximate | W (small) | V | py | old | confirmed (`f134`) | F11 |
| 123 | **`RayCasterResampler` reads the wrong samples for a ray caster whose `Start_sample` is not 0.** `final_rad_step` and `final_rad_step_double` index the input image with the caster's 0 based sample (`ray_caster_resampler.cc:163`, `:197`): with `Start_sample` 100 every value comes from 100 samples to the left. `ray_caster_project` always casts from sample 0, so only direct use of the API is hit | W | V | py | old | confirmed (`f136`) | F11 |
| 124 | **`CalcRaster` pixel reads go stale.** It keeps its calculated tiles and observes nothing (`calc_raster.cc:169`); pixel reads go through the tiles, area reads calculate again. After the DEM under an `IgcMapProjected` changes, `read(75, 89)` still returns 12664 where `read_double` of that pixel and a new object give 7719; the same for a `RasterAveraged` whose image is written to. `SurfaceImageToImageMatch` holds two `IgcMapProjected` for its life | W | V | py | old | confirmed (`f138`, `f137`) | F11 |
| 125 | **A DEM whose no data value is NaN is never recognized.** `DemTiledFile::elevation` tests `t == no_data_value_` (`dem_tiled_file.cc:30`), never true for NaN, the usual no data value of a Float32 DEM: `elevation` and every height interpolated from that pixel are NaN where the class documents 0 m (or an error with `Outside_dem_is_error`). Int16 -9999 and Float32 -9999.9 work | W, E | V | py | old | confirmed (`f140`) | F11 |
| 126 | **`GdalMultiBand.set_map_info` and `set_rpc` don't reach the bands.** They write only to the dataset (`gdal_multi_band.h:46`, `:47`); every band object keeps what it read when it was made (no map, no RPC) until the file is opened again. `GdalRasterImage.set_map_info` on band 0 leaves band 1 without one | W | V | py | old | confirmed (`f141`) | F11 |
| 127 | **`read_all_bands` of an image of more than 2^31 values crashes.** `do_read_all` sizes its buffer as `static_cast<size_t>(nl * ns * n)` with an `int` product (`gdal_raster_image.cc:668`, `:680` the same for the band offset): 46341 x 46341 gives a misleading "cannot create std::vector larger than max_size()", 65537 x 65536 wraps to 65536 elements and GDAL then writes 4 GB into it (segmentation fault). Candidate K14; shown with sparse files | C | V (a large image) | py | old (run under 1.28, 2026-11-29) | confirmed (`f143`) | F11 |
| 128 | **`CartLabMultifile::change_to_geodetic360` and `change_to_geodetic` leave the old tile lookup in place.** They add the files to `loc_to_file` again without emptying it (`cart_lab_multifile.cc:223`, `:229`, `:316`, `:387`) and never reset the file cache: with tiles either side of the date line, after a change and back, longitude -100.9996 returns 1179 where there is no file; without a read before the change a covered pixel gives no coverage. `SrtmDem`, `CopernicusDem`, `TrexDem`, `UsgsDem` and `Srtm90mDem` pass these calls through | W | V | py | old | confirmed (`f160`) | F11 |
| 129 | **`VicarLiteFile` reads a pixel-is-point map half a pixel off, and drops the RPC's error terms.** `map_info` ignores `GTRASTERTYPEGEOKEY` on the transformation matrix path (`vicar_lite_file.cc:482` to `:501`): pixel (0, 0) comes back at 10.25, 19.875 for 10.0, 20.0, also for a rotated map geocal wrote itself; the VICAR library and GDAL are right. `rpc` sets `error_bias` and `error_random` to 0 (`:640`): 3.5 and 1.25 written, 0 and 0 read through `VicarLiteRasterImage` and `vicar_open` (lite is its default) | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f161`, `f162`) | F11 |
| 130 | **VICAR map labels: two round trip problems.** A geodetic map from longitude 179 to 181 written by geocal and opened with `VicarRasterImage` raises east of 180 ("Value 180.875, Maximum allowed 180"): `VicarOgr::from_vicar_template` returns `m.subset(...)` (`vicar_ogr.cc:180`), and `MapInfo::subset` (`map_info.cc:361`) doesn't apply `latitude_range_correct`, so the map keeps a `GeodeticConverter` past 180 (lite and GDAL give `Geodetic360`). And `set_map_info` on a file that already has a map of the other kind (north up against rotated) writes the new tags and deletes none (`vicar_ogr.cc:235`): after reopening the VICAR library and GDAL return the old north up map, lite the old rotated one | W, E | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f162`) | F11 |
| 131 | **`IbisFile::set_column_type` leaves the old type behind, and a flush after it loses the column.** The column object is replaced but `col_type` isn't (`ibis_file.cc:482`): `column_data_type(0)` still says HALF after a change to DOUBLE and `f[1, 0]` raises. After a flush the IBIS handle is closed (`:374`) and the next opens without `U_FORMAT`, so the double buffer is written raw into the HALF column: [0, 0, 0] for [7, 8, 102]. Unflushed values written before the change are lost too (`f197`) | E, L | V | py | old | confirmed (`f163`, `f197`) | F11 |
| 132 | **`AirMspiOrbit` refuses the last interval before its `max_time`.** `orbit_data_index` needs row `Index + 1` and `position_cf` reads row `i + 2` (`air_mspi_orbit.cc:216`, `:238`): on the test file the last interval raises in `orbit_data`, `position_cf` and the derivative form, `nav_data` works. `AirMspiIgcCollection` trims 2 lines off the orbit, so that path avoids it | E | V | py | old | confirmed (`f164`; this class runs without MSPI-Shared) | F11 |
| 133 | **`DatumGeoid96::undulation` raises within 0.024 degree of either pole.** The sample is clamped at the date line but the line isn't (`datum_geoid96.cc:78`, `:92`): latitude 89.976 to 90 and -89.976 to -90 raise "Out of range" where about 13.61 and -29.5 m are right | E | V | py | old | confirmed (`f166`) | F11 |
| 134 | **`VicarFile::rsm` doesn't delete the other kind of RSM label.** `zldel(unit, "PROPERTY", "GEOTIFF", "PROPERTY", "RSM_XML_FILE")` has the key and property swapped (`vicar_file.cc:1002`, `:1014`), and the status NO_SUCH_PROPERTY is accepted, so nothing is deleted: an RSM written as NITF and then a new one as XML leaves both labels, and both readers return the old RSM (line 10 for 20). The other order is right only because NITF is read first. `igc_glas_gfm` (`:1058`, `:1070`) has the same call (by reading) | W | V | py | old (1.28 source the same; the program doesn't run there) | confirmed (`f167`) | F11 |
| 135 | **`VicarLiteFile` opens files it can't read, so the fallbacks to the VICAR library are never taken.** A big endian REAL or DOUB file: `vicar_open` chooses lite (`vicar_raster_image.cc:96`) and every read raises "Unrecognized type" (`vicar_lite_file.h:583`, `:627`), where `VicarRasterImage` reads it; `VicarCartLabMultifile` opens its tiles this way. A BASIC compressed geoid grid: the lite constructor doesn't throw, so `DatumGeoid96::open` (`datum_geoid96.cc:66`) keeps it against its own comment and every `undulation` raises | E | V | py | big endian part old; **the compressed geoid part new** (1.28 reads it: -33.2675; probably `f6da172d7`, `DatumGeoid96` made thread safe) | confirmed (`f168`) | F11 |
| 136 | **The multifile DEMs read heights as integers.** `CopernicusDem`, `SrtmDem`, `TrexDem` and `GdalTrexDem` use `(*f)(Y, X)`, `UsgsDem` and `Srtm90mDem` `unchecked_read`: a Float32 tile holding 123.75 gives 123.0, -4.75 gives -4.0. `RasterMultifile` doesn't override `read_double` of an area either (the kind of findings 52 and 53). The SRTM and TREx tiles are HALF and the test data Int16; Copernicus is Float32 at its source (what AFIDS's `_cop_v1_L2.tif` files hold was not checked) | W | V (real valued tiles) | py | old | confirmed (`f169`) | F11 |
| 137 | **`GroundMspiOrbit`'s start angle is documented as an elevation and used as a zenith angle.** The header says "Starting elevation angle" (`ground_mspi_orbit.h:46`, `:52`), the code and its comment use a zenith angle (`.cc:23`): 30 points the +z axis at elevation 60. The +z azimuth is also the opposite of the one given (45 gives -135); the unit test compares only absolute values. One of the two is wrong; the azimuth may be an MSPI convention | W | V | py | old (run under 1.28, 2026-11-29) | confirmed as documentation against code (`f170`) | F11 |
| 138 | **`MspiCamera(file, extra_config)` builds its paraxial transform from the main file only.** `read_config_file` makes `MspiParaxialTransform(File_name)` while Y0 and the rest come from the merged configuration: with an extra file that sets Y0 the look vector differs from a one file camera with that Y0 by 0.03 degree in band 0 and 2.1 in band 6 (line 104 for 0). Whether real `extra_initial_camera_model` files change Y0 is not known | W | V (if extra files do that) | py | old (run under 1.28, 2026-11-29) | confirmed (`f171`) | F11 |
| 139 | By reading, not run (MSPI-Shared isn't installed here): `AirMspiIgc::l1b1_file_name` returns the literal `"fake_name"` (`air_mspi_igc.h:79`; a python property; the real name is the time table's); `AirMspiIgc::band(B)` switches the L1B1 row but the time table, the line count and the `Ipi`'s time range stay those of the first row; `AirMspiIgcCollection::set_gimbal` and an `AirMspiIgc` given a gimbal change the parameter objects, while the `AirMspiOrbit` keeps and observes the gimbal it was built with | W, A | V | py | old | by reading (rifle, F12) | F11 |
| 140 | Smaller ones, each confirmed by its program: `linear_gradient_bad_pixel_detection` accepts a percentile up to 100 and then raises "Out of range" for 100 and anything that rounds to the size (`misc_array_function.cc:197`, `:227`; `f135`); `RsmAdjustableParameterB` with powers set and no parameters is a segmentation fault and its TRE doesn't read back (the unchecked size of finding 56, `f106`) | E, C | V and I | py | old | confirmed (`f135`, `f106`) | F11 |
| 141 | **`IpiImageGroundConnection.cf_look_vector_arr` takes the frame line from the loop index, not from the image line.** It takes the time of line `i + ln_start` and ignores the frame coordinate the time table returns (`ipi_image_ground_connection.cc:108`), then uses `i % nline_framelet` (`:119`): with a 4 line framelet camera and `ln_start` 1 the look vectors of lines 1 to 3 are 1 pixel off and line 4 is 3 off; one line at a time, as `IgcRayCaster` asks with its default `Number_line_framelet` 1 (`igc_ray_caster.h:92`), lines 0 to 3 are 0 to 3 pixels off (the ray caster path by reading; the python callers pass the camera's framelet size) | W | V | py | old | confirmed (`candidates/f220_ipi_cf_look_vector_arr_framelet.py`) | F11 |
| 142 | **`IpiImageGroundConnection` keeps its look vector cache and observes the old camera after `igc.ipi.camera = cam2`.** The observer is added only in the constructor (`ipi_image_ground_connection.h:47`); `Ipi::camera()` and `band()` only set the member (`ipi.h:144`, `:161`), and the cache is keyed on the number of sub pixels, not the band (`.cc:78`). `cf_look_vector_arr` against `cf_look_vector` goes from 0.003 to 29.5 arcsec after the replacement (about 25 pixels), 88.4 after a change to the new camera | W | V | py | old | confirmed (`f221`) | F11 |
| 143 | **`IpiImageGroundConnection.collinearity_residual` and its jacobian leave out refraction and velocity aberration**, which `image_coordinate` (through `Ipi::time`) applies: `frame_coordinate` is called with no refraction or aberration (`ipi_image_ground_connection.cc:171`, `:187`). At a point `image_coordinate` returns exactly, 30 degrees off nadir: residual [0, 0] with no correction, [-0.003, **0.967**] pixel with `RefractionSdp`, [0.022, 0.066] with `VelocityAberrationExact`; the contract is [0, 0] there (`image_ground_connection.cc:124`). So `SimultaneousBundleAdjustment` with refraction is biased by about a pixel. By reading: `IgcRollingShutter` stores `refraction_` and uses it only in `print` | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f222`) | F11 |
| 144 | **`ImageGroundConnectionCopy` and `OffsetImageGroundConnection` don't forward `number_line` and `number_sample`; the offset one doesn't forward `has_time` and `pixel_time` either** (`image_ground_connection.h:358`, `:498`). For an `Ipi` connection with no image (101 x 100) the copy and `Offset(igc, 0, 0)` say 0 x 0, the offset says `has_time` False and `pixel_time` "not implemented". Whatever sizes from these (`cover`, the centre for `resolution_meter()`, `IgcRayCaster`) gets 0 | W, A | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f223`) | F11 |
| 145 | **`KeplerOrbit`'s velocity, and so its attitude, is NaN where the eccentric anomaly is exactly 0**, which is the epoch of an orbit with mean anomaly 0 there: `thetadot = spsi*(1-e^2)/(sin(theta)*...)` is 0/0 (`orbit.cc:366`; the derivative form `:431` the same; `sqrt(1-e^2)/(1-e cos psi)*psidot` has no singularity). `velocity_cf` at the epoch is NaN for e = 0.00128 and for e = 0, and a ground point there raises; 1 ms later it is right. `KeplerOrbit` is the test suite's orbit | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f224`) | F11 |
| 146 | **`OrbitOffsetCorrection` with `outside_is_error` refuses a time exactly at its first time point and accepts one exactly at its last.** `lower_bound(T) == begin()` is taken for "outside" in `pcorr`, `acorr` and their derivative forms (`orbit_offset_correction.cc`): first point + 0 raises, + 1e-6 and the last point are accepted | E | V | py | old | confirmed (`f225`) | F11 |
| 147 | **`OrbitDes.convert_to_cf` and `convert_to_ci` fail when the attitude DES has samples past the position DES's range.** `AttCsattb::convert_cf_and_ci` evaluates the orbit at every attitude sample (`orbit_des.cc:777`), and `PosCsephb::pos_vel` checks its own range (`:235`): from one 10 s orbit, positions every 3 s (0 to 9) and attitude every 1 s (0 to 10), `OrbitDes` works on 0 to 9 s and `convert_to_cf` raises | E | V | py | old | confirmed (`f226`) | F11 |
| 148 | **`VicarImageGroundConnection` builds the wrong file names for a band range whose first number has two digits.** The pattern `(.*)(\d+):(\d+)(.*)` is greedy in its first group (`image_ground_connection.py:112`, `:139`): `img10:12.vic` becomes `img1` with the range 0 to 12, so img10 to img19 and img110 to img112; it raises on img13.vic if they don't exist, and builds a 13 band image from the wrong files if they do | W, E | V | py | old (the same names in 1.28) | confirmed (`f227`) | F11 |
| 149 | **`SpiceHelper::parse_time` takes the first ".ddd" in the string for a fraction of a second, whatever field it belongs to** (`spice_helper.cc:866`, `:869`): `"JD 2457056.5"` is 2015-02-02T12:00:00.5Z for 2015-02-03T00:00:00Z (43,199.5 s off), `"2015-02-03 10:30.5 UTC"` is 10:30:00.5 for 10:30:30. CCSDS strings are right | W | V | py | old | confirmed (`f250`) | F11 |
| 150 | **A SPICE kernel that failed to load breaks every forked child.** `add_kernel` puts the kernel in `kernel_list` before `furnsh_c` and leaves it there when the load fails (`spice_helper.cc:687`, `:695`); a child reloads the list at its first SPICE call with `pid` already set (`:753`), so the bad kernel throws, the kernels after it are never loaded and later calls don't try again: the parent reads 42.5 from a good kernel, the child gets NOSUCHFILE and then "Did not find spice kernel data". A first call with `SPICEDATA` unset should go the same way (not run). A `multiprocessing` worker is the usual child | E | V | py | old | confirmed (`f251`) | F11 |
| 151 | **`atan2` of two `AutoDerivative`s where exactly one has no gradient is a segmentation fault.** It combines a gradient of size n with one of size 0 and blitz doesn't check (`auto_derivative.h:811`); `+=`, `*=` and `/=` handle a constant operand. `LnLookVectorWithDerivative(AD(0.3, 0, 2), AD(0.4), AD(0.8)).view_azimuth` and `QuaternionCamera.euler_with_derivative` after `frame_to_sc_with_derivative = quat_rot_z(AD(0.3, 0, 1))` (`geocal_quaternion.h:239`, `:241`) end the process; the tests give every component a gradient | C | V | py | old | confirmed (`f252`) | F11 |
| 152 | **Copying a `MemoryRasterImageFloat` truncates its values to integers.** It doesn't override `copy_needs_double()` (default false, `raster_image.h:322`), so `GeoCal::copy` goes through an `int` buffer (`raster_image.cc:283`): 1.75, -2.5, 0.25 become 1, -2, 0 through `copy_raster` and through `GdalRasterImage.save(..., Float32)` (`save` and `save_to_erdas` copy this way, `gdal_raster_image.cc:811`, `:869`, `:889`). By reading the same for `MemoryRasterImageRef<float/double>`, the bands of `read_all_bands` (sibling of 52 and 118) | W | V | py | old | confirmed (`f258`) | F11 |
| 153 | **`vicar_update_glas(f, f, orbit)`, an update in place, deletes the file and then fails.** `os.remove(fout)` runs before `cp fin fout` (`mars_igc.py:467`, `:470`) | L | V | py | old | confirmed (`f259`) | F11 |
| 154 | **`WithParameterShare` copies its first object's parameter mask once**, in `add_object` (`with_parameter.cc:283`), where `WithParameterNested` reads the objects' masks live: after `cam.fit_focal_length = False` the camera and a nested object leave the focal length out, the shared one still fits it; and the shared object's own mask setter doesn't reach the objects. A bug, or the shared object's own mask by design: not said | W | V | py | old | confirmed as behaviour (`f255`) | F11 |
| 155 | **`TiePoint.ic_pred` and `ic_diff` on a tie point with no ground location end the process** (`tie_point.cc:155`, `*ground_location()` unchecked; an assertion abort in 2.0). Printing and `data_array` handle the missing location (None, NaN) | C | V | py | old (run under 1.28, 2026-11-29) | confirmed (`f256`) | F11 |
| 156 | Smaller ones, each confirmed by its program: `Ipi.image_coordinate` (not the extended form) refuses samples -0.4 and 0.0 and accepts 99.6 on a 100 sample camera (`ipi.cc:199`, the pixel edges shifted half a pixel; nothing in the library calls it; `f228`); `AutoDerivative` arithmetic with different numbers of variables gives no error and drops or reads past a gradient, `ArrayAd` of mixed sizes drops one, and `ArrayAd_double_1(3, 4, 2)` calls the rank 2 constructor (4 variables) (`auto_derivative.h:329` to `:404`, `array_ad_nb.cc:44`; `ArrayAd::operator=` checks it; `f253`, I); `OgrWrapper` takes any GEOGCS whose name contains "mars" for Mars, so EPSG:4732 "Marshall Islands 1960" can't be used (`ogr_coordinate.cc:310`; the only such name in proj.db; `f257`) | W, E, A | V and I | py | old | confirmed (`f228`, `f253`, `f257`) | F11 |
| 157 | By reading, not run (ISIS and MSP are not on frenchpeas): in `CtxIsisToIgc` a sample subset is applied to the image (`isis_to_igc.py:181`) and not to the camera, which starts at `SampleFirstPixel` only (`:218`), so every sample is off by `subset[1]` with no error (the sample sibling of finding 71); `mars_igc.py`'s `igc_mro_context` and `igc_mro_hirise` use only `subset[0]` and `subset[2]` of [Lstart, Sstart, Nline, Nsamp] (deprecated module); `read_kernel_from_isis` drops the first entry of every list value, meant to skip "Table" (`isis_support.py:52`), which loses a kernel from a list that doesn't start with it; `find_isis_kernel_file` downloads with `curl -sL` without `-f` and keeps an error page as the kernel (`:139`) | W, E | V and ENV | py | old | by reading (rifle, F12) | F11 |
| 158 | **`Rpc::generate_rpc` can make an RPC with a pole inside the image.** `fit_all` (`geocal_rpc.cc:409`) fits all 78 terms unweighted and nothing checks for a zero of the denominator (`Rsm` has `check_zero_crossing`, `Rpc` nothing). On a 1000 x 1000 and a 1001 x 1001 corner of the test RPC, heights 500 to 1500 m, the default 20/20/20 grid: the generated RPC's denominators have a z term of 0.996 and 1.39, so they are about 0 at the bottom of the height range, and the RPC is 31 and 165 pixels off inside the image (55 even at a fit grid node). A frame camera of that size is reproduced to 6e-9 pixel, a push broom to 0.76; the full size image is finding 72. What candidate K21 named is right (`fit_all` gets a known RPC's 78 coefficients back to 1.8e-10; the `sample_offset` rounding is only a normalization; the grid's last row is finding 68) | W | V (an RPC for a small image or a chip) | py | old (the same numbers in 1.28) | confirmed (`candidates/k21_rpc_fit_grid.py`) | F13 candidates |
| 159 | **A tie point sigma of 0 now gives infinite residuals where 1.28 raised.** `collinearity_residual` divides by the sigma (`tie_point.cc:281`): rows `[-inf 0 -inf 0]` and a jacobian that isn't finite; `lm_optimize` then runs its 50 iterations and raises "Exceeded maximum number of iterators", scipy's `least_squares` "Residuals are not finite". 1.28 raised `ZeroDivisionError` (`simultaneous_bundle_adjustment.py:411`). An empty tie point collection works in both (K18) | E | I | py | new (the kind of error) | confirmed (`k18`) | F13 candidates |
| 160 | **`CameraRadialDistortion` accepts a `k_distort` of size 0, 1 or 2 and then raises "Unsupported k_distort_ size" at every use** (`camera_radial_distortion.h:103`); the constructor's comment says up to 4 is supported and size 5 is refused there; for 1 and 2 the three term model with the rest 0 is the right answer. Inside a bundle adjustment `collinearity_residual` catches the exception and gives 0 residuals (`tie_point.cc:283`, not run). And `Ipi` has only `image_coordinate_with_derivative_extended` in python, not `image_coordinate_extended` (K29) | E, A | V and I | py | old | confirmed (`k29`) | F13 candidates |
| 161 | **Two kinds of test code let an exception escape to `std::terminate`** (candidate K26, located): the tests' own `std::thread` bodies call SPICE with no `try` (`combine_orbit_test.cc:220`, `thread_safety_marking_test.cc:586`, `:659`, `gdal_thread_test.cc:125`, `:210`), and the `struct Reset` destructors of `spice_helper_test.cc` (`:396`, `:449`, `:539`) reload a kernel, so a failed read there leaves a destructor. Reproduced with an injected EIO. The library's own threads catch and rethrow; no library destructor or static initializer calling SPICE was found | C | ENV | build (test code) | old | confirmed (`k26`, with strace) | F13 candidates |
| 162 | **`RsmPolynomial::check_zero_crossing` assumes a constant term of 1** (`rsm_polynomial.cc:61`): `0.5 + 0.8x` crosses 0 at -0.625 and is reported pole free, `1 + 1.6x` (the same zero) is caught, so the answer depends on scale. Fitted denominators have constant 1; one read from a TRE or an RPC with another constant can hide a pole (sibling of 158) | W | V (rare) | py | old | confirmed (`candidates/k33_check_zero_crossing_constant.py`) | F13 candidates (K33) |
| 163 | **`RsmBParameterDesc::delta_ls` has a power table of 6 rows; a power of 6 to 9 reads past it** (`rsm_adjustable_parameter_b.cc:365`, `:396`): power 6 gives -3.4e-11 for 0.4525, 9 gives 0.512 for 0.3043; a power of 7 is written to and read from the TRE with no error. I if RSMAPB limits powers to 0 to 5 (not checked in the spec) | W | I or V | py | old | confirmed (`k32`) | K32 |
| 164 | **`RsmBUnmodeledCovariance` accepts any square covariance and writes a TRE nobody can read**: a 3 x 3 or 1 x 1 one is written, and `read_tre_string` then fails ("Can't convert ... to a number"); the reader assumes 2 x 2 (`rsm_indirect_covariance_b.cc:307`, `:392`, `:426`). By reading: the `RsmIndirectCovarianceB` copy constructor doesn't copy `cconv` (`:176`; C++ only, python copies go through serialization) | E, L | I | py | old | confirmed (`k31`); K30 by reading | K31, K30 |
| 165 | **`Rsm.image_coordinate_jacobian` with an adjustable parameter leaves out the adjustment's derivative** (`rsm.cc:475`): 20 percent off a central difference with B corrections, 2.7 percent with A; `ground_coordinate_z` then round trips to 0.02 pixel (0.001 without), inside its tolerance. `image_coordinate_jac_cf` feeds the bundle adjustment: convergence, not the answer | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`k36`) | K36 |
| 166 | **`MapInfo.rotated_map` doesn't keep the resolution away from latitude 15.** `_rotated_map_gc` takes the scale over a fixed 10 to 20 degree box (`map_info_extension.py:42`): a 0.5 m map rotated over the track has 0.500 m at latitude 15, 0.471 at 60, 0.391 at 75, where the docstring says the resolution is kept | W | V | py | old | confirmed (`k38`) | K38 |
| 167 | **`KeplerOrbit.orbit_from_tle` reads every TLE year as 20yy** (`orbit_extension.py:46`): year field 98 gives 2098-09-21 for 1998-09-20 | W | V (TLEs before 2000) | py | old | confirmed (`k39`) | K39 |
| 168 | **`Rpc.fit` can't be called from python**: its `std::set<int>& Blunder` has no caster (`geocal_rpc_nb.cc:27`), so a set, a list or a vector are all `TypeError` | A | V | py | old (1.28 the same) | confirmed (`k40`) | K40 |
| 169 | **`AutoDerivativeDouble.gradient` is a view that later arithmetic changes**: `g = x.gradient`, then `x *= 3` makes g [3, 6], `x += y` [13, 26] (`auto_derivative_nb.cc:118`; the kind of 112) | W | V | py | the `+=` case **new**, the `*=` case old | confirmed (`k41`) | K41 |
| 170 | **`PosCsephb` and `AttCsattb` with one record read row -1** (`orbit_des.cc:186`, `:236`), as made by a sample step longer than the orbit or a DES with one record: nearest neighbour position [0, 2.4e-322, ...], linear velocity 67,588 m/s for 266, Lagrange a segmentation fault; nearest neighbour attitude (0, -1, 0, 0) | W, C | V | py | old | confirmed (`k43`) | K43 |
| 171 | **`OrbitDes` Lagrange interpolation clips its window at the ends instead of shifting it** (`orbit_des.cc:202`, `:251`): with 10 s steps, `LAGRANGE_3` is 0.54 m off in the first and last interval against 2 mm in the middle; `LAGRANGE_7` no difference; attitude unaffected | W (minor) | V | py | old | confirmed (`k44`) | K44 |
| 172 | **`IgcRollingShutter`'s `time_table` setter keeps the old time tolerance** (`igc_rolling_shutter.h:192`): built with a 1 s line table and given a 1e-5 s one, it round trips to 2.06 lines (0.0116 when built with it), also after a pickle | W | V (built with a placeholder table) | py | old (run under 1.28, 2026-11-29) | confirmed (`k46`) | K46 |
| 173 | **`cf_look_vector` of the Ipi and orbit data connections leaves out the connection's velocity aberration** (and refraction, which the interface documents) while `ground_coordinate` uses them (`ipi_image_ground_connection.h:74`, `orbit_data_image_ground_connection.h:94`, `.cc:125` for the array form the ray caster uses): the ray misses the ground point by 0.2 m with `VelocityAberrationExact`, 21.4 m with `NoVelocityAberration` (which `isis_to_igc` sets for `match_isis`), 2.8 m with refraction | W | V | py | old | confirmed (`k47`) | K47 |
| 174 | **`footprint_geometry` of a raster image and of a connection is half a pixel off** (`raster_image_extension.py:110`, `image_ground_connection.py:234`: the first pixel's centre with the far edge): a map from 10 to 11 degrees gives 10.05 to 11.05; for a connection with no image it raises `AttributeError` | W, E | V | py | old | confirmed (`k48`) | K48 |
| 175 | **`SubCamera` doesn't forward the parameters of the camera it wraps**: its `parameter_name_subset` is empty, so an `IgcArray` over it fits nothing (`jac_parm` of shape (2, 0)); CTX sample subsets use a `SubCamera` (`spice_camera.py:157`). The workaround is `sub.full_camera` | A, W | V | py | old | confirmed (`k49`) | K49 |
| 176 | **`AveragedImageGroundConnection` and `MagnifyBilinearImageGroundConnection` don't forward `has_time` and `pixel_time`** (siblings of 144): over a time based connection both say `has_time` False and `pixel_time` raises | E, A | V | py | old | confirmed (`k56`, `k84`) | K56, K84 (fix plan 2 §2.3) |
| 177 | **`GdalDem` scales heights by the projection's horizontal unit** (`gdal_dem.h:92`, `geocal_gdal.cc:176`): a file holding 100.0 with band unit "m" gives 30.48 m in a US foot state plane projection, 100.0 in UTM and geographic. The class says heights are metres; the band's unit type, which GDAL has, would settle it per file | W | V | py | old | confirmed, the contract ambiguous (`k64`) | K64 |
| 178 | **`DemGenerate.height_all` with a pool gives other points than without one.** With a surface match each chunk gets `aoi.subset(...)` without the `buffer_size` the serial path adds (`dem_generate.py:327`, `:300`): 100 points for 400, the grid's edges lose their outside support. On the image path each chunk restarts the stride at its own start (`dem_match.cc:34`): 52 points for 40, 16 of the serial ones missing | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`k66`, with a stand-in matcher and pool) | K66, K67 |
| 179 | **`MapReprojectedImage` smears its output for a map rotated against its input.** It picks the averaging from one diagonal step, `round(1/|dline|)` and `round(1/|dsample|)` (`map_reprojected_image.cc:25`): for the same pixel size rotated 20 to 60 degrees it averages 1 x 2 to 1 x 41 pixels (rms change 120 to 193 on values of rms 195); at exactly 45 degrees it computes 1/0 and casts inf to int. 1 x 1 is right at every angle. `MapInfo.rotated_map` makes such maps | W | V | py | old | confirmed (`k69`) | K69 |
| 180 | **`ArgusOrbit` and its frame files disagree on a duplicate record.** `row_data` keeps the first record (`std::map::insert`, `argus_orbit.cc:315`) while the warning says "Using the second file", and the orbit keeps the last (`:299`): `nav(0, 2)` names c.JPG while the orbit's attitude at that time is d's | W | V | py | old (run under 1.28, 2026-11-29) | confirmed (`k73`) | K73 |
| 181 | **`VicarFile`'s cached map isn't reset by `label_set` or `label_delete`** (`vicar_file.cc:502`, `:1356`): after editing MODELPIXELSCALETAG the object reports resolution 1093 where a new open gives 2187; after deleting the GEOTIFF labels it still reports the old map | W | V (editing GEOTIFF labels by hand) | py | old | confirmed (`k75`) | K75 |
| 182 | **`VicarLiteFile` takes the byte order of real data from INTFMT** (`vicar_lite_file.cc:244`) and ignores REALFMT: a file with INTFMT=LOW and REALFMT=IEEE holding 1.5, -2.25, 3.0 reads as 6.9e-41, 6.0e-42, 2.3e-41 through lite, right through the VICAR library (by reading, REALFMT=VAX is read as IEEE too) | W | V (a rare file) | py | old | confirmed (`k77`) | K77 |
| 183 | **`MapReprojectedImage` and `RasterMultifile` (and `SubRasterImage` over it) copy through `int`**: neither overrides `copy_needs_double` (siblings of 152, apart from 53 and 136, since the copy uses `read_ptr`): a Float32 source's 1.78 to 1.81 copy as 1.0, a Copernicus tile's 123.75 as 123.0 | W | V | py | old | confirmed (`k80`, `k81`) | K80, K81 (§2.3) |
| 184 | **`QuickMosaic` with a NaN fill value stays all fill**: it copies a pixel only while `Res(i, j) == fill_value_` (`quick_mosaic.cc:75`), never true for NaN: 0 of 100 pixels for 100 of 100 with fill -9999 | W | V | py | old | confirmed (`k83`) | K83 (§2.3) |
| 185 | Smaller ones, each confirmed by its program: `kernel_data_array_double` stops at 1,000 values with no error (`spice_helper.cc:1752`; `k51`); `TiePointCollection.data_array` takes the image count from the first tie point and drops later images (`tie_point.cc:412`; `k52`, I); `ArrayAd`'s `cols` and `depth` are bound for ranks that don't have them (garbage for rank 1, `cols` again for rank 2; `array_ad_nb.cc:101`, `:203`; `k55`, I); `gcp_sigma` or `dem_sigma` of 0 in `SimultaneousBundleAdjustment` is a `ZeroDivisionError` in the jacobian and NaN in the residual (`simultaneous_bundle_adjustment.py:374`, `:386`, `:417`; `k59`, I; sibling of 159); `QuickBirdOrbit` builds the `.ATT` name with the wrong count (`quickbird_orbit.cc:104`; `qb.EPH.txt` looks for `qb.ATT`; `k76`); `IfstreamCs` strips `#` inside quoted values, so an MSPI configuration key goes missing silently (`ifstream_cs.cc:26`; documented, ambiguous; `k79`); `ImageCoordinate ==` is documented as within 0.01 and uses 0.02 (`image_coordinate.cc:57`) | L, E, W | V and I | py | old | confirmed (`k51`, `k52`, `k55`, `k59`, `k76`, `k79`) | K50 to K59, K76, K79 |
| 186 | By reading, not run: `HdfFile::read_field<std::string>` (scalar) reads a fixed length string over a pointer (`hdf_file.h:542`; not bound, C++ test only); `Srtm90mDem` is built with `Outside_dem_is_error` true in `AirMspiIgc` (`air_mspi_igc.cc:81`) and false in `AirMspiIgcCollection` (`air_mspi_igc_collection.cc:182`); `MaterialDetect` indexes three arrays by the largest size (`material_detect.cc:121`, I); `Msp::msp_model_list` doesn't check `findPlugin` for null (`msp.cc:177`, I; its sibling at `:26` does); `RpcImage` copies an averaged or reference image into an integer `MemoryRasterImage` (`rpc_image.cc:45`, `:163`; not bound); LRO NAC's `tspace` isn't multiplied by `SpatialSumming` as CTX's is (`isis_to_igc.py:743`; ISIS's rule to check on rifle) | C, E, W | V and I | C++ and py | old | by reading | K60, K71, K72, K74, K82, K53 |
| — | **Findings 201 onward are from rifle** (F12, F14 T5; merged 2026-11-29, `d3cff761f`); the rows are copied from `bug_hunt_findings_rifle.md`, which also has rifle's table of earlier findings settled on real data (104, 105, 71 and 157 confirmed; 107, 109 no MSP angle; 136's AFIDS tiles are Int16; 139 partly confirmed) and its step records | | | | | | |
| 201 | **`Rsm::ground_coordinate_z` (so `ground_coordinate_approx_height` and `ground_coordinate` of every RSM) stops at 0.1 pixel.** `root(eq, xint, 0.1)` (`rsm.cc:373`) stops when the sum of the absolute line and sample residuals is below 0.1; the comment above says "0.01 pixel accuracy". On NGA's seven RSM sample files MSP reproduces NGA's expected ground points to about 1e-5 m, geocal is off by up to 2.9 cm (about 0.05 pixel), irregularly from point to point. The inverse (`image_coordinate`) agrees with MSP to 1e-6 pixel | W (small) | V | py | old (same line in `swig-final`) | confirmed (`0201`, `rsm_samples_compare.py`) | F12.1 |
| 202 | **NGA's multi-section grid RSM samples (`i_6130d`, `i_6130e`) can't be read, and the error says nothing.** Their RSMGGA has initial x offsets of `-001` per plane, which STDI-0002 allows; `RsmGrid::read_tre_string` refuses any nonzero offset (`rsm_grid.cc:833` to `:842`), pynitf then keeps the TRE as `TreUnknown`, and `geocal_nitf_rsm.py:203` (`i.edition`) raises a bare `AttributeError` with no message. MSP reads `i_6130e` | A, E | V (a real NGA file) | py | old (same check in `swig-final`) | confirmed (`0202`) | F12.1 |
| 204 | **MSP shifts NITF 2.0 RPCs by half a pixel; geocal follows the standards (not a geocal bug; a caution).** It follows the file version exactly: the two WorldView-2 strips that are `NITF02.00` (`10APR30183803-...P001`, `...P002`, `/bigdata/smyth/OlderStuff/CloudDataRaw`) are +0.5 line and +0.5 sample in MSP against geocal (2.09 m on the ground); every `NITF02.10` file agrees to 3e-7 pixel. geocal (through GDAL) reads RPC00B's LINE_OFF/SAMP_OFF as written in both. By reading: STDI-0002 App. E defines `rn = (Row - LINE_OFF)/LINE_SCALE`, and MIL-STD-2500A (NITF 2.0) and MIL-STD-2500C (NITF 2.1) (`MIL-STD-2500A.pdf`, `MIL-STD-2500C.pdf`, untracked in the source tree) both put pixel I(0,0) at the upper left and the image corners at (0,0) to (NROWS-1, NCOLS-1), with no sub-pixel difference between the versions. So the shift is MSP's own convention for 2.0 files. Worth a line in geocal's documentation: results compared with MSP (or a tool built on it) on NITF 2.0 RPC files differ by half a pixel | W (in MSP), cosmetic for geocal | V | py | old | confirmed (`0204_wv2_half_pixel.py`); convention by reading the standards | F12.1 |
| 205 | **`RsmRationalPolynomial::fit` of degree 3 for a real image gives a denominator with a zero crossing, and nothing checks; MSP rightly refuses the result.** From the Dallas RPC (`DallasLove/rpc_row1350_cam03.ntf`, 3744 x 5616, heights -145 to 355 m) geocal fits `RsmRationalPolynomial(3,3,3,3,3,3,3,3)` (the unit test fixtures' choice) and `RsmMultiSection(3, 2, rp)`; MSP refuses both ("Model needs to be a RasterGM model"). Degree 1 and 2 are accepted in geodetic and local rectangular coordinates (`0205_isolate.py`). geocal's own `check_zero_crossing` is True for the degree 3 fit (denominator coefficients other than the constant sum to 2.3 and 2.8) and False for degree 2 (0.2) (`0205_zero.py`); `check_zero_crossing` is called nowhere in `lib/` or `python/` outside its binding and tests. The same family as finding 158 (the RPC fit), and the explanation of F10.3 and the `rsm_ms_rp_np` xfail: geocal writes a model with a pole. The RSMIDA and RSMPCA format is fine (`0205_tre_diff.py`) | W (model with a pole, written with no error) | V | py | old (`check_zero_crossing` unused in `swig-final` too: not checked) | confirmed (`0205_isolate.py`, `0205_zero.py`) | F12.1 |
| 206 | **geocal's grid RSMs tell other readers to interpolate linearly, while geocal interpolates cubically.** `RsmGrid::tre_string` writes RSMGGA's interpolation order as `"1"` (`rsm_grid.cc:692` to `:696`; the comment says "needs to be set to one regardless of what the interpolation type is"), but `RsmGrid` evaluates with Lagrange cubic interpolation (`rsm_grid.cc:213`, `:542`), and `read_tre_string` throws the field away (`:808`). MSP honors the field. On a 35 x 35 x 4 grid fitted to the Dallas RPC, MSP and geocal differ by 0.163 m as written; with that one byte patched to 2 or 3 in a copy of the file they agree to 0.055 m, which is finding 201's forward tolerance (`0206_intord.py`). So every grid RSM geocal writes is evaluated less accurately by MSP, the more so the coarser the grid (0.47 m for 15 x 15); and an RSM from elsewhere with order 1 is evaluated cubically by geocal. The unit test's "MSP agrees to about 0.2 pixel" is this | W | V | py | old (same line in `swig-final`) | confirmed (`0206_intord.py`) | F12.1 |
| 207 | **NGA's multi-section grid RSM (`i_6130e`) fails on two more refusals behind finding 202**: with the RSMGGA offsets zeroed, `RsmGrid::read_tre_string` refuses a point count that changes from plane to plane ("variable x/y size", `rsm_grid.cc:858` to `:867`; STDI-0002 allows it, and NGA's planes run 14 x 30 down to 8 x 14); and `RsmRpPlusGrid` takes a single `RsmGrid`, so a rational polynomial plus a multi-section grid is a `TypeError` (`rsm_rp_plus_grid.h:15`). Padded to one size and zero offsets the grid reads. (`i_6130d` can't be read by anyone: the file is damaged, byte identical to its `_corrupt` copy, with wrong RSMGGA lengths, which is likely why MSP refused it; `k92`) | A, E | V (a real NGA file) | py | old | confirmed (`candidates/k90_nga_grid_offset.py`) | NGA samples on frenchpeas |
| 208 | **`RsmGrid`'s "Lagrange cubic" interpolation is a 3 point quadratic (nodes i-1, i, i+1), and the RSMGGA interpolation order is ignored on read.** On NGA's case 4 (made readable by padding) geocal is up to 0.17 pixel off the forward table and 0.31 off the inverse one, tracking a 3 point evaluation, where an order 3 evaluation is within 0.02; 16 pixels off at the corner outside the domain. Finding 206 calls geocal's interpolation cubic: it isn't, which changes what "write the order geocal uses" means | W | V | py | old | confirmed (`k91`, against an independent numpy evaluator of the TREs, `script/bug_hunt/rsm_samples_independent.py`) | NGA samples on frenchpeas |

Findings 1 and 2 are the same kind: a C++ object that holds a plain reference to another, handed to python
with nothing keeping the other alive. Both are valid python. Finding 32 is a third. Findings 3 to 6 are in classes the earlier probe
had no object for (§3).

### 2.1 Candidates: seen by reading, not run yet

Added 2026-11-29 (plan §8.6). These were only in the step records. Each is run as a small program, or closed
as not a bug, before F13; one that is confirmed moves to the table above with a number. "Would be": the effect
if it is true. Not here: what the maintainer already answered or was asked (`RsmGrid.clone()`, `rpc` on a read
only `GdalRasterImage`, `IbisFile` pickled before a flush), and items that change no result.

| K | What was read | Would be | From | State |
|---|---|---|---|---|
| 1 | `CcorrMatcher::match_mask` never tries the last search offset, and truncates the start location (`ccorr_matcher.cc:71`, `:90`, `:143`) | W, V | F3 | **confirmed: finding 90** |
| 2 | `DemMapInfo::slope_and_aspect` truncates where `height_datum_at` floors (`dem_map_info.cc:195`); its interpolation is tested only at a grid point, where the weights are 0 (`:206`, `:207`, `:236`) | W, V | F3, F10 | **finding 96** (the aspect); the truncation is an extrapolation before the first centre, left |
| 3 | `ConstantSpacingFrameletTimeTable::time_acquisition` splits framelets without the half line that `time()` adds (`time_table.cc:423`) | W, V | F3 | closed: not a bug (`time_acquisition` gives the framelets around the time, as documented; `k03`) |
| 4 | `QuickBirdTimeTable::time` refuses line -0.3, inside the first pixel (`quickbird_time_table.cc:144`) | E, V | F3 | **finding 102** |
| 5 | The two `getzvl` overloads of `PhaseCorrelationMatcher` differ at the edge of the image | W, V | F3 | closed by reading: the blitz overload refuses a window that ends on the last row or column, the vector one is right; not bound and not called (code kept for picmtch5; `k05`) |
| 6 | `GroundMaskImage::mask` treats the border half pixel as outside | W, V | F3 | **finding 100** |
| 7 | The resampler rounds half pixels to even in one pass and tests `> -0.5` in the other (`resampler.cc:825`, `:978`) | W, V | F3 | **finding 102** (only at an exact half pixel) |
| 8 | `OrbitQuaternionList` with one point | E or C, V | F3 | **finding 102** |
| 9 | `RsmMultiSection::clone` clones its prototype per section, so a z range set on a grid prototype is lost | W, V | F3, F5 | closed: as documented (`fit_start` sets each section's range itself; `k09`); `clone()` is the open question to the maintainer |
| 10 | `CalcRasterMultiBand::read_double` tests its cache before the range | W, I | F3 | **finding 102** |
| 11 | `RpcImage::fit` writes `dist.img`, `line.img`, `samp.img` and `dump.txt` into the current directory | L (files left, a clash between two runs) | F3 | **finding 102** |
| 12 | `OrbitDataImageGroundConnection::serialize` adds itself as an observer on save too | L or W | F3 | **finding 98** |
| 13 | `MemoryMapArray` leaks its descriptor when it throws | L, ENV | F3 | **finding 99** |
| 14 | `GdalRasterImage::read_all_bands` computes its buffer size as an `int` product (`gdal_raster_image.cc:668`, `:680`; `misc_array_function.cc:153` the same): overflow from 2^31 pixels in all | C or W, V (a large file) | F5 | **finding 127** |
| 15 | `TiePointCollectPicmtch` tests `surface_image_fname[0]` and `[1]` and then uses the entries of the two image indexes (`tie_point_collect_picmtch.py:316`), and converts image 2's match with image 1's map (`:409`) | W, V | F8.3 | open (needs `picmtch5`) |
| 16 | `mars_fix_projection`'s patterns match no minus sign, so the HiRISE correction is skipped in the southern hemisphere (`misc.py:233`) | W, V | F8.3 | **finding 97** |
| 17 | `LroPdsToIsis` runs `spiceinit web=true` after the code that avoids it (`isis_support.py:288`); relative symlinks that dangle (`:388`, `:441`) | E, ENV | F8.3 | open (rifle, ISIS) |
| 18 | `SimultaneousBundleAdjustment` with an empty tie point collection (`np.repeat` before the guard); a sigma of 0 is now inf where python raised | E, I | F8.4 | empty collection: not a bug; a sigma of 0: **finding 159** |
| 19 | `dem_generate.py:330` chooses how to split the work by `lstart > sstart`, the two start positions, where the two lengths were probably meant | performance only, unless the sample split is wrong (untested: `lstep = lend - lstart` there survived mutation) | F10 | closed: not a bug in result (serial and pool give the same 7,840 heights; the two splits visit the same grid; `k19`) |
| 20 | `DemMapInfo` at the last row and column: `X_index + 1 >= number_x_pixel()` can become `>` with no test failing (`dem_map_info.cc:74`, `:256`) | untested, not known wrong | F10 | **finding 95** |
| 21 | `Rpc` fit grid: the rounding of `sample_offset`, one more grid row, the column range of `fit_all`'s jacobian (`geocal_rpc.cc:80`, `:90`, `:514`): no test pins them down | untested | F10 | **finding 158** (a pole inside the image); the three things named are right |
| 22 | The sign of the velocity aberration term in `QuaternionOrbitData::sc_look_vector` with derivatives (`orbit.cc:1057`): right today by F5's comparison with the plain form, pinned by no test | untested | F10 | closed for Phase 10 (right; a test is fix work) |
| 23 | The second band's principal point in `QuaternionCamera::parameter_with_derivative` (`quaternion_camera.cc:350`), and `Ipi` with `min_line` not 0 (`ipi.cc:96`): only one band and line 0 are tested | W, V if wrong | F10 | closed: not a bug (`Ipi` with `min_line` 50 agrees to the resolution of a time; a second band can't be reached; `k23`) |
| 24 | The leap second table and `acs` used without SPICE (`geocal_time.cc:132`, `:137`, `:295`) | — | F10 | closed: configure refuses `--with-spice=no` (F9.3), so the code can't be built; dead code for the fix plan |
| 25 | Boundaries no test reaches: a `MeasuredTimeTable` of two times and a time at the padded start (`time_table.cc:296`, `:351`); `change_to_geodetic360` at exactly 0 (`map_info.cc:20`, `:120`); the frame extension of `Ipi` (`ipi.cc:346`); the clamp of `CameraRadialDistortion` beyond its maximum radius (`camera_radial_distortion.cc:135`) | untested | F10 | **finding 101** for `change_to_geodetic360` across 0; the other three are right (`k25`) |
| 26 | A failed read of a SPICE kernel ends the test program with `terminate called after throwing an instance of 'GeoCal::SpiceException'` in 5 fault runs (`combine_orbit`, `spice_helper/long_path_test`, `thread_safety_marking`, `gdal_thread`): the exception is thrown where nothing can catch it. Not reproduced from python (the kernel is read by another path there) and the place not found | C, ENV | F9.1 | **finding 161** (test code) |
| 27 | `ecostress_archive_check` failed once in `make -j check` of the no plugin build ("Opening GDAL file HDF5:...standin_l1b_rad.h5://Radiance/radiance_4 to get band type failed") with the machine loaded; alone and four at a time (14 runs) it passes | E, intermittent | F9.3 | open (seen once) |
| 28 | `rsm_grid.cc:349` takes `z_start_ + number_z() * z_delta_` as the top of the z range where `max_z()` is `z_start + (number_z - 1) * z_delta`: one step more | W, V if it matters | F13 candidates (the sub-agent, by reading) | closed: not a bug in effect (the extent is the corners at z0 and z1 plus a step, a slightly wider grid; no point lost; `f108`) |
| 29 | `CameraRadialDistortion` accepts a `k_distort` of any size and then throws "Unsupported k_distort_ size" at the first use unless it has 3 or 4 entries; `Ipi.image_coordinate_extended` isn't bound in python though its `_with_derivative` form is | E, I; A | F13 candidates (the sub-agent) | **finding 160** |
| 30 to 59 | The "seen, not chased" items of F11 part 1 (RSM, bindings) and part 2, and five of fix plan 2 §2.3 (the last run, part A) | — | F11, F13 | run 2026-11-29: findings 162 to 176, 185, 186; not a bug: K34 (`RsmGrid` writes interpolation order 1: 0.012 pixel at most), K35 (a clear error), K37 (the one sided step: 8e-6 relative), K42 and K45 (by reading), K57 (`adjustment_with_derivative` works), K58 (performance only); K50 a documentation mismatch (in 185); K53 and K54 for rifle |
| 60 to 85 | The "seen, not chased" items of F11 part 1 (raster, CartLab and Mspi) and six of fix plan 2 §2.3 (part B) | — | F11, F13 | run 2026-11-29: findings 176 to 186; not a bug: K62 (the matchers check the whole window), K63 (`operator()` checks the range), K65 (one extra pixel, the same result), K68 (cancels for a translation), K70 (API only), K78 (GDAL's name rules), K85 (performance only); K61 is finding 100 |

## 3. The record of each step

### F0: setup (2026-11-19, the Fable session geocal-repo-a6, at `2231fd4e`)

**What was made**

| Item | Where | Result |
|---|---|---|
| The findings list | this file, `script/bug_hunt/findings/` | — |
| The table of bugs already fixed | `script/bug_hunt/known_bugs.tsv` | 79 rows from the triage, review passes 1 and 2 and the re-review, each with its fix commit (all 79 commits checked to exist) and the steps that ought to find it |
| The risk map | `script/bug_hunt/risk_map.py`, top 60 in `bug_hunt_risk_map.md` | 366 files ranked |
| The tools in the repository (decision 3) | `script/bug_hunt/` | The run scripts for 2.0, 1.28 and the sanitizer build with no fixed paths; the typed probe, `misc_one.py` and `cmp.py` moved from `geocal-build/` and changed to use the new factory; each tried |
| The instance factory | `factory.py`, `factory_index.py` | See below |

**The table of fixed bugs says where the bugs have been.** By effect and input:

| | Valid input | Invalid input | Environment |
|---|---|---|---|
| Wrong result, no error | **40** | 2 | 2 |
| Crash | 10 | 12 | — |
| Wrong or missing error | 3 | 3 | 1 |
| Leak or lost data | 2 | — | 2 |
| API | 2 | — | — |

Half of all the bugs fixed so far are wrong results on valid input. 33 of those 40 came from Phase T, where tests
were written by hand for code that had none; the reviews and the probes found 7. That supports the plan's main
bet (F4 and F5: checks that know the right answer), and it corrects one thing the plan says: its §2.2 reads as if
few such bugs had been found. Many were, but only by writing tests one class at a time.

**The factory.** An object comes from a golden archive, from the python tests' table of constructor calls
(`swig_smoke_table.py`, which has one for every constructible class; under 1.28 the table as it was at
`swig-final`), from extra entries for classes with modes, or from a property of one of those.

| | geocal 2.0 | geocal 1.28 |
|---|---|---|
| Bound classes | 356 | 439 (78 are SWIG's `BlitzArray_*` and `vector_*` helper classes) |
| With a real object | **288** | 363 |
| With none | 68 | 72 |
| With an object in both versions | 281 | |

The 68 without an object in 2.0: 52 abstract bases and other types python can't construct, 6 `IbisColumn_*`
(only reachable through an `IbisFile` method), and 10 that need data frenchpeas doesn't have (MSPI-Shared, the
Copernicus, TREx and DID data). rifle will have those 10.

**The earlier probe had a real object for 174 classes, not for all it could have.** The typed probe of the
re-review (and of its B5 rerun) used a factory of 40 hand-written constructor calls. Twelve of them were wrong
(they opened a NITF file as a VICAR file, or left out an argument) and the error was swallowed, and the golden
archives that name a data file by the token `@GEOCAL_TEST_DATA@` (30 of them) could not be read at all. So for
about 110 classes the probe called only constructors and static functions. This is the plan's §0.3 item 4 again:
a check that didn't check, and nothing reported it. The new factory prints the classes it has no object for.

**The probe rerun with the new factory** (ordinary build, all 357 classes, 21,031 calls, `geocal-build/bug_hunt/typed_plain.txt`):
clean except findings 1 to 6, the `SLOW` rows the re-review already lists, `VicarArgument`'s exit (left by
decision), and `Fftw2d*` with a size of 1,000,000 (slow, not a defect). Most of the 284 failing calls of the first
run were finding 1: the probe passed the orphaned image to other classes (`Resampler`, `IgcSimulated`,
`GdalRasterImage.save`, ...), which crashed reading it. The factory now keeps the parent of such an object alive
unless asked not to. The sanitizer build has not been rerun with the new factory yet: that is the first thing
for F1.

**Seen on the way, not findings in 2.0**
* 1.28 crashes reading a property of a real object for 20 of the factory's objects (`Rsm`, the `HdfOrbit` and
  `OrbitArray` classes, `FrameCoordinateWithDerivative`, `GdalBase`, `Resampler`, ...). 2.0 reads every property
  of every object without a crash. F5's comparison needs a skip list for 1.28.
* 1.28 can't read 7 of the golden archives ("unregistered class": triage row 56, fixed in 2.0).
* 1.28's `Vector_X` classes can't be made from a list (triage row 72); the factory works around it there.
* A probe wrote `mul.tif.aux.xml` into `unit_test_data` (GDAL statistics for a file opened there). Removed;
  the run scripts now set `GDAL_PAM_ENABLED=NO`. `git status` after each run stays the rule.

**Rule 5 (test a method on known bugs)** was not exercised in F0: it needs a build of a tree with a fix undone,
and F0 built nothing. The README says how; the first step that adds a method does it.

Time: about half a day of session time, 25 minutes of machine time.

### F1: the existing tests under harder conditions (2026-11-19, the Fable session, tree `7b48e822`)

No library code was changed and no shared build directory was built in. Everything ran against the installed
`build-pixi` and `build-asan/inst`, from scratch directories. New tools: `cxx_suites.sh` (the C++ suites, each in
its own process, under valgrind, floating point traps or random order), `fptrap.c`, `pytests.sh` (the python tests
as `installcheck` runs them, in a changed environment).

| Row of the plan | What ran | Result |
|---|---|---|
| 1 | The typed probe in the sanitizer build (which is also the `BZ_DEBUG` build) with the new factory: 357 classes, 18,448 calls | Findings 1, 2, 10, 15, and 3 to 5 again. The other reports are allocation sizes for huge arguments, as before. The python **tests** in this build had already passed in the re-review's B6 |
| 2 | The 212 C++ suites under valgrind memcheck | 197 clean (all 212 finished; `resampler` alone took about two hours and is clean). 2 can't run (they provoke `bad_alloc`, which valgrind can't throw). 13 with reports: findings 13 and 14; a test that prints an array it just resized; the rest inside the VICAR library (uninitialized padding written to files, `convert_to_text`), which is not geocal's code. |
| 3 | The 212 C++ suites with traps on invalid, divide by zero and overflow | 16 suites trap. Findings 7 and 9, and 8 by reading. The others, each read: NaN used on purpose as "missing" (`Resampler`), tests that feed NaN or zero on purpose (`map_info/scale_errors`, the least squares and root tests), a value computed and then discarded (`acos` at 1 in the quaternion interpolation, before the small angle branch; `(b8 - b1) / b1` inside a `where` in the cloud mask), a constant image in the matchers (clean failure). `rsm_nitf` fails because its python child inherits the traps. **Python tests: not possible this way**: `import geocal` traps inside `yaml`, which makes infinity on purpose |
| 4 | More sanitizer checks (clang's implicit conversion), pattern-filled stack | **Not done.** Both need a new build. In their place: the python tests with `MALLOC_PERTURB_=165`, which fills heap memory with a pattern (checked: `MapInfo().transform` shows the pattern): 2017 passed, so no python test's result depends on uninitialized heap memory. The conversion sanitizer is proposed for F2, where the conversion warnings are read anyway |
| 5 | Leak checking | valgrind's leak check (memory definitely lost) over the C++ suites: 206 of 212 clean. Finding 19 in three suites (`cart_lab_multifile`, `hdf_file`, `serialize_all`); 184 bytes lost per open inside the VICAR GDAL plugin (`VicarFile::set_metadata`, the GCP names; `gdal_raster_image`); the two `bad_alloc` suites can't run. The sanitizer's leak check was not used: `build-asan`'s `geocal_test_all` is from 2026-11-16 and rebuilding it means building in a shared directory |
| 6 | Random order | C++: 212 of 212 with `--random=7` (checked that the order changes). Python: 2017 passed with seeds 11 and 222 (and one seed by the other session). "Each suite twice in one process" not done: neither test framework can repeat a suite without a plugin |
| 7 | The python tests in changed environments | German locale (`setlocale(LC_ALL)` in every process): 23 fail, findings 11 and 12, and 13 tests that only look for English system error text. Time zone `Asia/Kolkata` and a temporary directory named `tmp dir é`: 2017 passed. `PYTHONDEVMODE=1`, `HOME` unset, run from a read-only directory: 19 fail, finding 16, and 16 `undefined_names_test.py` cases whose `ruff` call wants a cache directory in the current directory (a weakness of the test) |
| 8 | Results compared across builds | Moved to F5, which makes the list of calls it needs |

**Three times a check did not check, caught before its result was used:**
* The first trap run had 210 suites pass with no trap active: Boost.Test switches the traps off before each test
  case. Found by asking the debugger for the trap mask inside a test. `fptrap.c` now replaces the two libc
  functions so the traps can't be turned off.
* `GDAL_PAM_ENABLED=NO`, which F0 added to the run scripts, made a C++ test fail (a NITF file keeps its RPC in the
  side file). It is now only set for the probes, not for test runs.
* The probe driver kept the last 800 characters of a crashed process's output, which under the sanitizer is
  python's list of extension modules, not the report. It now keeps the report.

**Rule 5** (a new method tried on a bug that is already fixed) was still not done with a rebuilt tree. In its
place each method was shown to react to something known: the trap library on a program that divides zero by
zero, valgrind and the memory pattern on finding 13, the locale run on the plugin's `atof`.

**Counts:** 10 findings (7 to 16): five wrong results on valid input (7, 8, 9, 10, 13), one regression (12), two
that depend on the environment (11, 16), two on invalid input (14, 15).

### F2: the static tools not yet used (2026-11-19, the Fable session, tree `7b48e822`)

Nothing was built in a shared build directory. The C++ tools compile each library file again from `build-pixi`'s
compile database with the object sent to `/dev/null` (`extra_warnings.py`). The python tools came from a
separate pixi env (`geocal-build/bug_hunt/tools`), so the build env is unchanged.

| Tool | Over | Result |
|---|---|---|
| 21 gcc warning flags beyond the build's (`-Wfloat-equal`, `-Wnull-dereference`, `-Wcast-align=strict`, `-Wstrict-overflow=2`, `-Warray-bounds=2`, `-Wstringop-overflow=4`, the format flags, ...) | All 458 library files | 26 `-Wfloat-equal`, each read: a comparison with an exact value on purpose (a fill value, zero before a division, an unchanged value). 12 `-Wcast-align` in `vicar_lite_file.h`, the byte buffer read as numbers; the file data is copied, not read in place, on the paths looked at. The rest: 665 `-Wextra-semi` (a semicolon after the serialization macros), 10 `-Wredundant-tags`, 5 `-Wuseless-cast`: style only. 1 `-Wnull-dereference` (`mspi_camera.h:145`): an index into a vector after a range check, not real. 2 `-Wunused-macros`, which are worth a line under finding 11: `vicar_file.cc:19` and `vicar_lite_file.cc:10` define `BOOST_LEXICAL_CAST_ASSUME_C_LOCALE` after the headers that include `lexical_cast`, so the define does nothing (and Boost only reads it for digit grouping of integers, so it would not have covered finding 11's decimal comma either). The author meant these two files to be safe in another locale, and they are not. **No new finding**; the fix plan for 11 should take the two defines with it |
| gcc's analyzer (`-fanalyzer`) | 457 of 458 files. `misc_array_function.cc` was stopped after 73 minutes without a result | 9 reports, each read with its whole path (the files were found by running again with the output kept, `geocal-build/bug_hunt/fana_raw/`). 7 are inside nanobind's `bind_vector` (`extend`, and reading and assigning a slice, for `Vector_ImageCoordinate`, `Vector_InterestPoint` and the `AutoDerivative` vector): the analyzer doesn't know that a slice's length fits the vector, or that `reserve` made room. Those operations were then run in the sanitizer build, with a vector extended by itself, reversed into itself and an empty one: clean. 1 is the function pointer form of a lambda called with a null `this` (`cxx_python_rules_nb.h:184`), which the analyzer makes up for every lambda without captures. 1 is in the array converter (`blitz_array.h:422`, from `piecewise_linear_nb.cc`): the path ends inside nanobind's own attribute objects for `s.attr("dtype").attr("kind")`, which fetch their value on first use through a call the analyzer can't see into; that line runs for every list passed as an integer array, in the tests under the sanitizer, valgrind and the heap pattern, with no report. **No finding** |
| clang's analyzer and the `bugprone` checks (clang-tidy) | The 126 files changed since the review passes ran it (`a058add74`) | Nothing new. The reviews had already run it on the whole library, which the plan had not counted |
| cppcheck | The library | **No use here.** It stops at the first macro it doesn't know in almost every file (the serialization and printing macros), and with the macros defined for it, it reports nothing. Not worth more time |
| pyright | `python/geocal`, `python/bin` | 313 reports. Almost all are optional imports (`cv2`, `osgeo`, MSP) and attributes set at run time, which mypy is already configured for. Nothing mypy missed that is a bug |
| vulture, and ruff with every rule on | `python/geocal`, `python/bin` | **Finding 20**, from the unused argument reports. The rest is unused names in interfaces that must keep their signature |
| CodeQL | — | **Not run.** The maintainer's decision, 2026-11-19, on this session's advice: it needs its own database build of the whole library, the queries overlap what clang's analyzer and gcc's already covered, and nothing so far suggests a class of bug that only it would find. To be looked at again only if a later step shows such a class |
| The conversion sanitizer (clang's implicit conversion checks), moved here from F1 | — | **Dropped.** It was meant to go with reading the conversion warnings, and there are none to read: the library has compiled clean with `-Wconversion` and `-Wsign-conversion` since Phase 1, which the plan had not counted. Finding 8 (the overflow in the matcher's sum) is not a conversion; the signed overflow check in `build-asan` is the tool for that kind, and it is on |

**What this says.** The cheap static tools are used up for C++: years of a strict warning set, and two review
passes with clang's analyzer, left them nothing. The one finding came from the python tools, in code no compiler
checks. That matches the table of fixed bugs in F0: what is left is not the kind of bug a tool finds from the
code alone, and the steps that know the right answer (F4, F5) are where the rest should be.

**A check that did not check, twice:**
* The first runs of `extra_warnings.py` reported nothing for any flag, because every compile failed: the compile
  database carries clang's options. The script now removes them and reports each file that fails to compile.
* The analyzer was meant to be tried on twenty files. The filter was an environment variable that the run
  script's clean environment dropped, so it ran on all 458, for about two hours. The result is the better one,
  but it was not what was asked for; the filter is now passed inside the clean environment.

**One thing went wrong in running, not in a result:** `cxx_suites.sh` was edited while the memcheck run was still
reading it, and bash, which reads a script as it goes, started the whole run a second time. The first pass was
complete and is what F1's row reports (`cxx_valgrind_pass1.txt`); the second was stopped. Don't edit a script
that is running.

**Counts:** 1 finding (20), wrong results on valid input, old.

### F6: headers, bindings and the 1.28 API compared by script (2026-11-19, the Fable session, tree `7b48e822`)

Tools: `api_dump.py` (what the bindings expose, per version: every public attribute's kind, argument names, types
and defaults; from `__nb_signature__` in 2.0 and SWIG's docstrings in 1.28) and `api_compare.py` (those two
against each other and against the headers, read from doxygen's XML). 356 classes and 7,790 members in 2.0, 439
and 8,809 in 1.28. The report is `geocal-build/bug_hunt/api_compare.txt`; each line is a candidate, and each
section was read through.

| Section | Candidates | After reading |
|---|---|---|
| A. A default value that differs between 1.28 and 2.0 | 35 | **None is a change in behavior.** 33 are the same value written differently. 2 are real differences in what the two *document* (`QuaternionCamera` `Sample_direction`, `VicarLiteDem` `Band`): 1.28's SWIG file had drifted from the header, but SWIG called C++ with the argument left out, so C++'s default applied. Checked at run time for `QuaternionCamera`: both give the same camera. Phase 6 step 4 (`aec543b6`) found and recorded these |
| B. An argument name that differs | 80 | Not a problem: 1.28 took no keyword arguments at all (`TypeError: ... takes no keyword arguments`), so no caller can depend on a name. Three names changed in substance (`Rpc.generate_rpc` `Nlat`, `Nlon` are `Nln`, `Nsmp`) |
| C. A 1.28 overload with no 2.0 signature of that length | 128 | 54 are the vector and array helper classes. The other 74 are results that 1.28's docstring showed as arguments and both versions return, except **finding 17** |
| D. A property in one version and a method in the other | 1 | `PiecewiseLinear.FunctionType`, an enum; harmless |
| E. A public C++ function with no binding of that name | 243 | 6 were bound in 1.28: raw GDAL and OGR pointers, which python can't use. 237 are bound in neither: raw pointer accessors, `unchecked_` and `notify_` functions, TRE string helpers, C++ iterators. Nothing a python user had and lost |
| F. More C++ overloads than bound signatures | 173 | 152 are counts that differ because results are returned. Of the 21 with the same number of arguments, 10 are covered by another overload (a `Geodetic` is a `GroundCoordinate`; a `float` label or time is a `double`), 10 are constructors from a quaternion and derivative forms nobody had from python, and one is **finding 18**. `RasterImageMultiBand.write`, which started this step, no longer shows: it is fixed |
| G. A default in the header that differs from the binding's | 22 | None: all are the same value written differently |
| H. An argument with a default in C++ that python must give | 29 | None new: each is the same in 1.28 (most are C++ output arguments) |

**What this says.** The bindings agree with the headers and with 1.28 far better than the two `write` bugs
suggested: one regression (17) and one old gap (18) in 7,790 members. The check is now a script, so it can run
again after any change to the bindings; the candidate lists are long, and a file of accepted lines would make a
rerun show only what is new (a job for the fix work if the script is kept).

**A check that would have misled:** section A compares what 1.28 *documents* as a default, not what it does. Taken
at face value it reported a changed camera default; the run-time comparison showed there was none.

### F10.1: every test expectation changed (2026-11-19, the Fable session, tree `7b48e822`)

Tool: `expected_changes.py BASE`, which reads `git diff BASE..HEAD` of the tests and keeps the hunks where a
checking line was removed or the numbers of the hunk changed, or an `xfail`, skip or `expected_failures` line
came or went. A hunk whose removed and added lines hold the same numbers is taken as syntax and left out.

| Range | Hunks kept | Read |
|---|---|---|
| `swig-final..HEAD` (Phase 6 and the reviews; the range the plan names) | 32 in 12 files, all python | All |
| `phaseT-tests..HEAD` (everything since the tests were written: the triage fixes, Phases 1 to 6) | 145 in 62 files: 86 with changed numbers, 46 with marks, 28 with checks removed | All 57 C++ hunks with changed numbers, and all 25 python hunks outside the `swig_*` binding tests |

**Result: no expected value changed without a recorded reason.** Each change is one of:
* syntax that moved a number to another line (`boost::optional` to `std::optional`, `find(...) != npos` to
  `contains`, Blitz for `multi_array`);
* a triage fix, with the row named in the commit and the release notes: `pan_sharpen`'s four values and
  `raster_subsample`'s map corner (rows 31, 32), the pyramid matcher's tolerances from 1.5 to 0.1 pixel (29, 30),
  `RsmAdjustableParameterA`'s count from 35 to 36 (24), the FFT output shape (38), the leap second days (5), the
  rolling shutter round trip (6);
* a test made stricter (`CHECK_NO_THROW` became a check of the value; `BOOST_CHECK_CLOSE` with 1e-6 became
  `BOOST_CHECK_EQUAL`);
* an `xfail` removed because the bug is fixed, each with its triage row;
* SWIG's own classes and their tests gone (in `phase6_intended_changes.md`).

Two things noted, neither a finding: one tolerance was loosened (`magnify_bilinear_test.cc`, the Igc round
trip, from 1e-6 to 1e-5, with the triage 32 rework), and no number changed in the phases that swapped libraries
(GSL for Eigen, the R-tree, `std::chrono`), which is what one would hope.

Also read: `script/phase6_pytest_expected.txt` (51 entries). Every entry has a reason; the entries with a
wildcard allow only `passed` or `missing`, so they can't hide a failure. Two test files were deleted
(`shelve_dir_test.py`, `sqlite_shelf_test.py`), with the sqlite shelve. The golden archives changed in 5 commits
since Phase T, each a recorded fix (triage 18, 32, 56) or an addition.

**Limit of the method:** it sees a change of an expectation, not an expectation that was wrong from the start, and
not a test rewritten so that its numbers are computed instead of written down. That is F10's other parts
(tests that assert nothing, mutation testing).

### Fix batch 1: the finder's reruns (2026-11-19 and 20, the Fable session; fixes `503b34b2` to `80768ea5`)

The fixes of findings 1 to 18 and 20 are the other session's (`bug_hunt_fix_plan_1.md`; my review is its §6).
These are the checks of its C7 that fall to the finder, run against `build-pixi` and `build-asan/inst` as
installed. No library code changed here.

| Check | Result |
|---|---|
| Every finding program, 2.0 and 1.28 (`findings_fix1.txt`) | Each gives the right answer or a python error under 2.0. `0001` needed valid band numbers (the fix's new check refused its zeros) and got a third case, the band taken from the multi band image; 1.28 crashes on all three |
| Findings 1 and 2 in the sanitizer build, by every way python gets the object | Clean: an image constructed, returned from C++ (a band of a multi band image, a `SubRasterImage`), unpickled, of a python subclass, and one handed to a C++ holder with every python name dropped; the iterator over a `MaterialDetect` image |
| The typed probe in the sanitizer build, 357 classes | About 200 failing calls of findings 1, 2, 3, 5, 6, 10 and 15 are gone. **One regression found**, below. What is left: the allocation sizes for huge arguments as before (`ArrayAd`, `AttCsattb`, `PosCsephb`, `IgcRayCaster`, `VicarRasterImage`), `VicarArgument`'s exit, slow calls |
| The same probe on objects whose parent is gone (`BH_DROP_ROOT=1`, new: the check §4 asked for) | The same list as the plain run, line for line: no object of the 105 classes reached through another crashes without its parent |
| Floating point traps, 213 suites | `pos_export_orbit`, `ipi_more`, `golden_archive` and `serialize_all` no longer trap. New: `ellipsoid_intersect_check`, on its test of a NaN look vector. 13 suites trap, the 16 of F1 less those four, plus that one |
| valgrind memcheck | `rsm_grid`, `serialize_all` clean now (finding 14) and `cart_lab_multifile` lost its 281 reports of uninitialized values (finding 13). All 213 finished: 200 clean (`resampler`, the last and about two hours, is clean), 2 can't run, 11 with reports, each with the same kinds and counts as before (the VICAR library's) |
| valgrind leak check | 207 of 213 clean; the same six as before (finding 19, left by decision D7; the plugin; the two that can't run) |
| `api_compare.py` | Finding 17 gone from section C, 18 from F. One new line in F, as meant (`QuickBirdTimeTable.time` with three arguments has only the one argument binding). Nothing else changed |
| Exception pickling (12), beyond the test | `pickle`, `copy`, `deepcopy`, fork and spawn pools and `ProcessPoolExecutor`, for a `ConvergenceFailure`, a SPICE error, a `VicarException` and a range error: the `RuntimeError`, its text, `cpp_exception` and `cpp_source` all arrive |
| D1 as revised | `Dem.intersect` from 5000 m and 100 m gives the right heights; a look up from 20 km raises the new error |
| Python tests, German locale, other time zone, a temporary directory with a space | 11 fail, was 23. The 12 that were geocal's pass. The 11 are the ones named in advance: 10 that read a VICAR file through the GDAL plugin (11b, another repository) and `air_mspi_igc_test.py::test_synthetic_hdf4` (11c, still not located) |
| Python tests, development mode, no `HOME`, from a read-only directory | 2058 passed, was 19 failed. No `ResourceWarning` left |
| Python tests with the heap pattern; random order, seeds 11 and 222 | 2058 passed each |
| `expected_changes.py` over the batch | The three asserts on English error text, now `os.strerror`. See the limit below |

**The regression, caught by the probe and fixed (`80768ea5`).** Finding 14's fix fills `RsmGrid`'s arrays in the
sized constructor. With a negative size the array has a negative extent, and the fill wrote outside the heap
(`RsmGrid(-1, 1, ...)`: heap buffer overflow in the sanitizer build). Before the fix the same array was made and
never written. The sizes are now checked first; the probe's `RsmGrid` rows are clean. The lesson is the plan's
rule for a fix: a fix that adds a write needs the invalid sizes tried, and the probe does that for free. Looking
for the same in the TRE reader gave finding 23.

**Three findings on the way (21 to 23)**, all old, none in this batch.

**A side effect of 18's fix, kept and documented by the other session:** one pixel written with a float to an
integer image is truncated toward zero (`write(1, 1, 1.7)` stores 1), as in C++; it raised `TypeError` before.

**Checks that did not check, caught:**
* `expected_changes.py` showed 0 hunks for the batch. It kept a hunk only for a changed number, a removed check or
  a mark, so the three asserts whose expected *text* changed were not shown. It now keeps a changed string too. It
  still can't show a changed test *input* (`ipi_test.cc`: the point "far off the side" was a NaN point and is now
  a real one); that one was read by hand.
* My first probe for objects without their parent only printed the object and read its properties. Tried on
  1.28, which still has finding 1, it reported nothing: the crash needs a method call. Replaced by the typed
  probe with `BH_DROP_ROOT=1`, which does find it there. (Rule 5, used as meant for once.)
* The first random order run with seed 222 had 7 failures, all `No module named 'geocal'` in child processes: the
  other session was installing its regression fix at that moment. Run again afterwards: 2058 passed.
* `0001`'s program stopped testing the lifetime once the band check was added, since its file had band numbers 0;
  it failed with the range error, which read as "raises a python error, fine". Given valid numbers.

### Fix batches 2 and 2b: the finder's reruns (2026-11-21; fixes `9c3372dbb` and `98c9012f4`, installed build)

| Finding | Program | Result in 2.0 after the fix |
|---|---|---|
| 21 | `0021` with the new name `material_raster_image_for_class(0)` | fixed: `RasterImage`. The property `material_raster_image` is unchanged, so the program as written (calling the property) still gets `TypeError`, which is right |
| 26 | `0026` (four programs) | fixed: `RuntimeError: Negative number of rows of sections in TRE: -1`, `Negative number of parameters in TRE: -1`, `Negative total number of parameters in TRE: -1`. No crash, nothing read without an error |
| 27 | `0027` (six programs) | fixed: all library exceptions naming the file: `Trouble reading the VICAR label of file f27.img: the file ends in the label`, `LBLSIZE=1000 doesn't fit the file`, the same for 0 and -5, `it doesn't start with LBLSIZE=` for the text file (no bytes from memory), `Trouble opening file f27.img: it is a directory` |
| 28 | `0028` | fixed: `RuntimeError: Unknown class id 77. The classes are 0` |

Also tried, labels with a good `LBLSIZE` and bad content (not finding programs; all library exceptions in 2.0):
no `FORMAT` or no `NL` gives `Label FORMAT is not found in file p5.img` (`NL` likewise); `NL=1000 NS=1000` in a
400 byte file gives `File to too small to fit requested size`. Two messages that are errors but don't say what is
wrong with which file: `NL=abc` gives `Can't read an integer from "abc"`, and `NL=-2 NS=-3` gives `Out of range
error in file .../memory_map_...` (1.28 opened both with no error, as a file of 0 or -2 lines). Low priority.

### Fix batch 2c: the finder's reruns (2026-11-21, installed build, before the commit)

| Finding | Program | Result in 2.0 after the fix |
|---|---|---|
| 29 | `0029` | fixed: `RuntimeError: Parameter index 99 in TRE is not in 1 to the number of parameters, 20` |
| 30 | `0030` | fixed: all four methods have their text. Over the installed module, 3430 public members of the bound classes, 755 still with no text (enum values, `print_to_string` and the like, python-added methods); no member has its text twice from the header and the `.cc` (45 repeat a sentence, all sets of overloads). Still lost: a `///` block followed by `namespace {` before its function, in five RSM files (`rsm_adjustable_parameter.cc`, `_a.cc`, `_b.cc`, `rsm_direct_covariance_a.cc`, `rsm_indirect_covariance_b.cc`), e.g. `RsmAdjustableParameterA.tre_string` |

### F5: oracles that need no expected value (2026-11-27, the Fable session, at `f2ae997f5`)

Tools: `oracle_drv.py` with `oracle_one.py` (no arguments) and `oracle_args.py` (methods with arguments), and
the two report scripts (README). Class-agnostic: an observation is every property and every no-argument method
of a factory object, normalized; the checks are that it is the same read twice, from a pickled copy, from another
process, and, for each settable property, from the object set after a read, the pickled copy of that, and a fresh
object set before any read (the first against the third is a stale cache, the second against the third a member
that isn't saved). For methods with arguments a plan of calls is made per object from the signatures, with
argument values by type made from the object itself; it is replayed twice, on a copy, in reverse order, and each
value is compared with its `_with_derivative` form. Everything is run again under 1.28 and in the sanitizer
build. Results in `geocal-build/bug_hunt/oracle_*`.

| Run | Size | Time | Result |
|---|---|---|---|
| No arguments, 2.0 | 358 classes, 632 objects, 8,547 observations (521 an exception), 2,229 settable properties, 926 set | 6 min, 10 processes | findings 31, 32, 34; the notes below |
| No arguments, 1.28 | 437 classes, 682 objects, 8,179 observations | 13 min, 6 processes | 44 classes with a crash on a call that doesn't crash in 2.0 (below) |
| No arguments, 2.0 against 1.28 | 277 classes and 577 objects in both, 6,670 observations | | **no regression**; every difference read |
| No arguments, sanitizer build | 356 classes, 8,287 observations | about an hour, 11 processes | one report: finding 32. Four classes run out of memory reading a whole-world image under the sanitizer (`Landsat7Panchromatic`, `SrtmDemData`, `SrtmLwmData`, `UsgsDemData`), expected. `Rsm` and `RsmMultiSection` not finished (the fit after each set, 30 minutes each) |
| With arguments, 2.0 | 4,115 overloads with arguments, 110 with a type the recipes have no value for, a call that returns for 2,809; 4,897 calls replayed, 106 with a derivative form | 7 min, 11 processes | findings 33, 35 |
| With arguments, 1.28 (the 2.0 plans) | 468 objects in both, 4,747 calls compared | 2 min | **no regression** |
| With arguments, sanitizer build | 355 classes, 4,860 calls | 9 min, 6 processes | one report: finding 32 again |
| Without the parent (`BH_DROP_ROOT=1`), sanitizer build | 348 classes, 607 objects, 7,867 observations | 29 min, 11 processes | **nothing new**: finding 32 and the four out-of-memory classes again. Six Rsm classes not finished (`Rsm`, `RsmGrid`, `RsmId`, `RsmIndirectCovarianceB`, `RsmMultiSection`, `RsmRationalPolynomial`): slow, not hung (the other-process check starts a sanitizer python per property set; `Rsm` and `RsmId` take 2 minutes in the plain build). Finding 1's objects give no report, as fixed |

Time: about five hours of work for the step, and **six hours lost** to a run that hung. Finding 35's call never
returns; the driver was meant to put such a call on its skip list and run the class again, but the progress file
named the wrong call (the state check after it wrote its own lines), so the same call was retried 40 times at ten
minutes each, in two classes, while every other class had finished in the first minutes. I was waiting for a
completion notice with no time limit. Changed: the progress file names the call and its arguments before it is
made; a class gets at most `BH_RETRY` runs and `BH_BUDGET` seconds and is then reported UNFINISHED; every long
run goes under `timeout`. Two more slips of the same session, both caught: an old run left going while its
replacement wrote the same directory, and scripts edited while a run was reading them (four classes failed and
were run again). And the wrappers dropped `BH_` settings given in front of `py128.sh` (a clean environment), so a
"1.28 argument replay" was the no-argument run a second time; `env.sh` now passes them through.

**The method tested on known bugs (rule 5).** The 1.28 run is the test: 1.28 still has the bugs fixed since
`swig-final`, and the no-argument oracle reports 44 classes with a crash there that 2.0 doesn't have:
`change_to_geodetic` and `change_to_geodetic360` on an image with no `MapInfo` (23 image classes; T61 of
`known_bugs.tsv` is its `is_geodetic_360` form), `front` and `back` of an empty vector (5 classes),
`quaternion_orbit_data` of the orbit classes (11), `GdalBase.map_info` and the like, `RasterImageTileIterator.end`
(finding 2), `RsmId.ground_domain_vertex` and a ground coordinate taken from it. (Which of these is a library
bug and which SWIG's handling of a vector was not sorted out; 2.0 crashes on none.) The sanitizer run found finding 32 by itself, the kind of findings 1
and 2. Not tested by taking a fix back in a worktree: no build was made for it.

**Read and not findings** (each looked at; listed so a rerun doesn't start again from them):

* Values that are not set before use, so two reads or two versions differ: `DemMatch.diagnostic`,
  `Fft2dBackward.data_out`, a table-built `ArrayAd`, `MemoryRasterImageFloat`, `PhaseCorrelationMatcher`'s
  `correlation_last_match`, a default `RsmLowOrderPolynomial` evaluated before a fit, the result of a failed
  `SurfaceImageToImageMatch.match` (1.28 only).
* `Ipi` and `GroundMspiIgc` `image_coordinate` differ by about 1e-5 pixel between two calls (the solver starts
  from the last result), `IgcRollingShutter`'s copy by 1e-10, `frame_coordinate` against its derivative form by
  7e-7 pixel. **Accepted by the maintainer 2026-11-27:** image coordinates mean something to about 0.1 pixel and
  round trips need 0.01.
* The length of `sc_look_vector` is 1 on one path and not on another, direction the same. **Not a defect
  (maintainer, 2026-11-27):** only the direction of a look vector is meant.
* `MspiCamera.ypr` is not unique at a pitch of 90 degrees (the look vectors are the same).
* A copied exception has a new source location and stack trace. The driver count of GDAL differs by version.
* `MagnifyBilinear` differs from 1.28 as `RELEASE_NOTES_2.0.md` says (centering); the Rsm fits differ at 1e-8
  (Eigen for GSL); objects that hold a freed parent (findings 1, 32) differ at random.
* `GdalRasterImage.coordinate(gc)` differs from 1.28 by 5e-8 pixel (`dem_foot.tif`). **Explained 2026-11-28 by the
  fixing session, not a defect:** in 1.28 `OgrCoordinate(Ogr, GroundCoordinate)` did the Cartesian fixed
  transform, dropped the result (a missing `return`) and converted again through latitude and longitude; 2.0
  keeps the Cartesian result (`bf51b6c46`, triage #53). The two routes differ by PROJ's rounding (map y
  1822747.419343740 against 1822747.419344284 ft); PROJ 9.7 and 9.9 agree bit for bit on each route. The
  release note was corrected (`64a2d36ac`). The maintainer: below what matters.
* `principal_point_with_derivative(band, fc)` is a setter with the name of a getter: the argument oracle took
  it for a query, and the reverse-order check then differed for `MspiCamera` (its printed form doesn't show the
  principal point, so the change was not seen). The other cameras were caught as mutators.
* A ray from an Earth point into a `MolaDemFile` (a Mars DEM) raises "failed to converge" after 20 s at a
  resolution of 0.3 m: the mix of planets is not checked, the error is.
* 2.0 returns an empty array for a read of no lines or no samples where 1.28 raised.
* Classes that serialize in C++ and are `pickle=False` in the table (`QuickBirdTimeTable`,
  `IgcMapProjectedMultiBand`, `ImagePointDisplay`, `MaterialDetect`, `PanSharpen`, `SubRasterImageMultiBand`,
  `WorldView2CloudMask`): known.

**Open, for the maintainer** (asked 2026-11-27, to come back to): `RsmGrid.clone()` returns an empty grid where
`RsmRationalPolynomial.clone()` copies; setting `rpc` on a `GdalRasterImage` opened read only is lost with no
error; an `IbisFile` open for write and pickled before it is flushed gives an empty copy.

**For F3** (read, not confirmed): `GdalRasterImage::read_all_bands` computes its buffer size as an `int` product
(`gdal_raster_image.cc:668`, `:680`: `number_line() * number_sample() * n`), which overflows from 2^31 pixels in
all (four bands of 32768 x 32768 make a size of 0). A VRT of that size gave "RasterIO failed" in both versions,
so GDAL may refuse first; `misc_array_function.cc:153` has the same product.

**What the oracles don't cover.** 69 classes have no factory object (the AirMSPI and JPL-data classes mostly);
1,306 overloads had no call that returned (110 for lack of a value of the type, the rest because every
combination tried raised); values are made from the object, so they are valid and ordinary: the degenerate ones
are F4's.

### F4: conformance, each interface over every class that has it (2026-11-28, the Fable session, at `c0f994348`)

Tools: `conform_drv.py` with `conform_one.py` (one check function per interface, run on every factory object
whose class has the interface, with input made from the object: its own corners, its own time range, its own
ground points), `conform_files.py` (files written and read back, and one file read with other tile sizes),
`conform_report.py` and `conform_accepted.tsv` (README). A check is a number against a tolerance or a
condition; a call that raises is counted apart and read. No `hypothesis`: the input is fixed points chosen per
interface (corners, edges, just outside, the middle), which was enough to find what is below, and a failure
needs no shrinking.

| Interface | Classes with an object | What is checked |
|---|---|---|
| `WithParameter` | 75 | mask, names and subset agree; set to itself; set then get; the unmasked left alone; the value after a set is in the pickled copy; `add_identity_gradient` gives the identity |
| `Camera` | 13 | `frame_coordinate(sc_look_vector(fc))` at corners, edges and off the detector, every band; `frame_line_coordinate`; value against `_with_derivative`; d look / d frame coordinate and d frame coordinate / d parameter against finite differences |
| `Orbit` | 30 | orbit against its `orbit_data`; fixed against inertial through the time; velocity against the finite difference of position; look vectors there and back with and without aberration; a rotation keeps angles; value against derivative form; d position / d time against the velocity; d / d parameter against finite differences; outside the range raises |
| `TimeTable` | 5 | `image_coordinate(time(ic))`; monotonic; within the range; value against derivative form; outside raises |
| `ImageGroundConnection` | 12 | `image_coordinate(ground_coordinate(ic))` to 0.01 pixel, also on a DEM at 0 and 1500 m; `_with_status`; the ground point on the ray and in front of the sensor; `jac_cf` and `jac_parm` against finite differences; resolution positive |
| `IgcCollection` | 5, and a collection of two images made for it | the collection's `image_coordinate` is the image's; a column of the jacobian per parameter of the collection |
| `RasterImage`, `RasterImageMultiBand` | 36, 9 | a window against its pieces and its rows; `read` against `read_double`; one pixel; `interpolate` at and between pixels; padding inside and over each corner; outside raises; map coordinates there and back; multiband against each band |
| `Dem`, `Datum` | 13, 3 | `surface_point`, `distance_to_surface` 25 m above and below; `intersect` straight down and 30 degrees off; no step along a line; undulation at the poles and the date line |
| `CoordinateConverter`, the Earth coordinate classes | 7 | 140 seed points (poles, date line, -400 m to 700 km) there and back |
| `MapInfo` | 1, with 6 maps made for it (south up, west to the right, across the date line, rotated 30 degrees, UTM, 0 to 360) | index and coordinate there and back; corners; `subset`, `scale`, `cover`, `intersection`, `map_union` and their algebra |
| `Time` | 1 | every conversion there and back; the leap seconds of 2015 and 2016; the epochs; parse and print |
| `AutoDerivative` | 1 | 24 operators and functions at 3 or 4 points each, and 6 of two variables: value against python, gradient against a finite difference |
| Files (`conform_files.py`) | | 7 element types x 6 drivers (GTiff, tiled GTiff, ENVI, HFA, NITF, VICAR) and `VicarRasterImage`'s 5 types, written in blocks across 8 x 8 tiles and read back four ways; three band files; two test files read with six tile settings; a DEM with four |

Numbers: 147 classes, 312 objects, 147 distinct checks, 29,407 checks made, 703 failed, 614 calls raised; 632
more in the file checks, 23 failed. A whole run is 1.5 minutes with 11 processes. Time: about seven hours, most
of it reading the failures.

**What the failures were.** 444 of the 703 are test objects, not the library, each read and listed with its
reason in `conform_accepted.tsv` (the MSPI test camera whose two transforms differ by 2 to 3 pixels, as its
unit test says; an archive camera with a made up transform; orbits of two points or made up numbers; a staring
scan that sees a ground point on several lines; a Mars DEM given Earth points; refraction, where the ground
point is rightly off the unrefracted ray). The other 259 are **findings 36 to 50**, and the file checks gave
**51 and 52**: 17 findings, all old (each program run under 1.28, the same result). Nothing in `MapInfo`'s
algebra, the time tables, the datum and coordinate conversions (but 47 and 48), the tile handling, or the
write and read of any type and driver (but 51).

**Checks of mine that were wrong, found in the reading** (rule 5 turned on the checks): a finite difference
step of 1e-6 for a parameter of 4e-7; the identity gradient compared exactly; the default of
`ci_look_vector` includes aberration; `image_coordinate_jac_parm` needs `add_identity_gradient` first (the base
class says so); a time table allows a border of one framelet; an orbit valid for all time tested at 1961;
`dem_foot.tif` is in feet. Each was fixed in the check, none recorded.

**The method on known bugs (rule 5).** Not tested by taking a fix back: no build was made for it. What there
is in its place: 17 bugs of the kind the step was built for, each confirmed apart from the tool by its own
program. Of the F4-tagged entries of `known_bugs.tsv`, only `RR-4.1` (a float array written to an image and
read back) has its check here in general form (`conform_files.py`); `T2` (`AttCsattb`), `T16` (the ray caster's
accuracy) and `T38` (the FFT view) are in classes or functions these checks don't call.

**Noted, not findings:**

* `MspiCamera` and `GroundMspiIgc` can't be checked for a round trip with the test configuration; no test in
  the tree checks `frame_coordinate(sc_look_vector(fc))` for an `MspiCamera` (for F10).
* `OrbitListCache` with knots 75 microseconds apart gives a velocity 0.1% off: `Time` resolves 1e-7 s. Positions
  are not affected.
* `position_cf` against `position_ci` converted differs by meters for interpolated orbits whose data is made up
  (each frame is interpolated separately; the item carried in the modernization log, `from_cf_`). With
  consistent data they agree.
* `RsmImageGroundConnection.ground_coordinate` returns a point outside the RSM's valid heights with no sign,
  and `image_coordinate` of that point then fails (the test objects have a DEM at 0 m and an RSM valid from
  383 m).
* A `GdalDem` height differs by 9e-9 m between tile settings (not bit for bit; the 1e-11 m item again).
* The VICAR GDAL driver asked for `UInt16` or `UInt32` fails with "GetRasterDataType doesn't match type T".
  `VicarRasterImage.write` takes whole lines only, and says so.
* `OgrCoordinateConverter` there and back is 5 mm off at 700 km height; it raises at the poles for a state
  plane zone.
* `ArgusOrbit`'s position and velocity part within 10 ms of its last row.
* `CameraRadialDistortion`'s round trip is good to 1.5e-4 pixel (its iteration), `GlasGfmCamera`'s to 5e-6.

**Not covered.** The AirMSPI classes and 6 DEM and 12 image classes with no object here (JPL data: rifle);
MSP as a reference for RPC and RSM (rifle); SPICE as an independent reference for the frames (the time checks
use known epochs and leap seconds, not a second toolkit); `IgcCollectionRollingShutter`, `IgcCollectionOrbitData`
and `IgcMultiplePass` with images in them (the factory's are empty); a python subclass of each interface
through the trampolines (the note below, still open); random input.

### F3: pattern sweeps (2026-11-28, the Fable session, at `26df8966d`)

Done by pattern, each with a count of the places and what was read. Three of the larger sweeps were read by
sub-agents with a written question and a list of what is already known; every candidate they gave was then
run by me as a small program before it went on the list, or is marked "by reading". Tools written:
`serialize_members.py` (the members of each serializable class against its `serialize`).

| Pattern | Places | Result |
|---|---|---|
| `serialize` against the members | 275 classes, 866 members; 89 members not named in a serialize body, 36 more that are `mutable` | **No new finding.** The 89 are files that are opened again in `load`, caches, and members set again from the others. One latent: `DemTiledFile::serialize` leaves out `no_data_value_`; no class uses that function (`GdalDem` and `VicarDem` have their own). F5's copy oracle covers the same ground by behaviour |
| Every array argument, `range_check`, one-sided check, `start + count` | 318 `range_*` calls read as lines, about 130 in context; 42 one-sided, 14 opened; 7 sums; about 280 array signatures, 50 bodies | **56** (six confirmed, the rest by reading). No `range_check(i, i, ...)` and no inclusive check of an index were found |
| Float to integer of coordinates; `<` against `<=`; 0 and 1 based; degrees, longitude wrap, latitude kind | about 300 coordinate casts listed, 120 read; 45 range checks and the `lower_bound` sites; 20 one-based sites; 20 unit sites | **57 to 63, 68**. The 0 and 1 based sites (VICAR, IBIS, GDAL bands) are right |
| `catch (...)`; caches and observers; copy and clone; C API results; binding setters; division by a count | all 30 catches; about 50 of 105 `mutable` members, 8 observer and 15 observable classes; 14 copy constructors, 9 `operator=`, 4 `clone`; about 175 C API calls | **64 to 66**, parts of 56 |
| A class with `unchecked_read_double` and no `read_double` (from finding 52) | 12 image classes | **53** |
| `isinstance` in python against a C++ base python doesn't see | 67 calls, 21 class names | **None affected.** No call names one of the nine invisible bases, and no class named has a C++ subclass that python doesn't count |
| `except` in python against the exception types of 2.0 | 66 handlers; the 14 for `RuntimeError` read | In **67** (`tp_collect --add-tp` with `.json`). The text test `str(e) == "ImageGroundConnectionFailed"` still holds in 2.0 |
| Python attributes on bound objects | 40 places | **54** |
| Size products in `int` | 7 | Only `read_all_bands` (noted in F5) and `misc_array_function.cc:153` |

Not swept: statics and process-wide state (Phase 8 marked the classes for thread safety, which read the same
members); number formatting and parsing (pass 1, and F1's run under a decimal comma locale); default arguments
and overload sets (F6's script). **Not reached by the readers**, by their own account: the `rsm_*` files,
`Oco3/`, most of `Mspi/` and `Msp/`, the VICAR files of `CartLab`, `geocal_gdal`, the HDF files, most of
`resampler.cc`, `tiled_file.h` and `shared_tile_cache.h`, and the bodies of most binding lambdas.

**Candidates by reading that were not run and are not in the list** (for F11 or the fix work to look at):
`CcorrMatcher::match_mask` never tries the last search offset and truncates the start location
(`ccorr_matcher.cc:71`, `:90`, `:143`); `DemMapInfo::slope_and_aspect` truncates where `height_datum_at`
floors (`dem_map_info.cc:195`); `ConstantSpacingFrameletTimeTable::time_acquisition` splits framelets
without the half line that `time()` adds (`time_table.cc:423`); `QuickBirdTimeTable::time` refuses line -0.3
(`quickbird_time_table.cc:144`); the two `getzvl` overloads of `PhaseCorrelationMatcher` differ at the edge;
`GroundMaskImage::mask` treats the border half pixel as outside; the resampler rounds half pixels to even in
one pass and tests `> -0.5` in the other (`resampler.cc:825`, `:978`); `OrbitQuaternionList` with one point;
`RsmGrid::clone` and `RsmMultiSection::clone` give an unfitted object where `RsmRationalPolynomial::clone`
copies (the open question to the maintainer from F5: `RsmMultiSection` clones its prototype per section, so a
z range set on a grid prototype is lost); `CalcRasterMultiBand::read_double` tests its cache before the range;
`RpcImage::fit` writes `dist.img`, `line.img`, `samp.img` and `dump.txt` into the current directory;
`OrbitDataImageGroundConnection::serialize` adds itself as an observer on save too; `MemoryMapArray` leaks
its descriptor when it throws.

Time: about four hours, of which the readers' part ran beside F8.

### F8: the python layer and the programs (2026-11-28, the Fable session)

| Item | What was done | Result |
|---|---|---|
| 1. Every program | `bin_help.py`: `--help` of all 48 python programs under 2.0. `bin_compare.py`: 24 small runs of 10 programs (`shelve_image`, `shelve_dem`, `shelve_show`, `write_image`, `gdal_to_erdas`, `nitfinfo`, `gdal_to_nitf`, `shelve_igccol`, `igc_to_rpc`) under 2.0 and 1.28, the files they make read back and compared | All start, but for the four that take VICAR parameters (`gtproj2`, `pan_sharpen`, `sample_vicar_python`; `rpcorrsmfwd` ends in a `ValueError` on `--help`). 22 of 24 runs the same in both versions; the two that differ are a `GdalDem` height different by up to 2e-7 m (133.0838331838671 against 133.0838331671615; explained since, not a defect: the same cause as the 5e-8 pixel item in the F5 record, the Cartesian route of `OgrCoordinate` since triage #53). **55**. Every program is named by a test in `python/tests/bintest`; the programs that need MSP, ISIS or Mars kernels are for rifle |
| 2. Usage text against code | `bin_usage.py`, 42 programs with `docopt_simple` | **67** |
| 3. Uncovered python | from the coverage run of 2026-11-18: 133 functions of `python/geocal` no test runs, in 25 files (most need ISIS, MSP or Mars kernels); 127 read, by a sub-agent | **70, 71**. Questions not settled: `TiePointCollectPicmtch` tests `surface_image_fname[0]` and `[1]` and then uses the entries of the two image indexes (`tie_point_collect_picmtch.py:316`), and converts image 2's match with image 1's map (`:409`); `mars_fix_projection`'s patterns match no minus sign, so the HiRISE correction is skipped in the southern hemisphere (`misc.py:233`); `LroPdsToIsis` runs `spiceinit web=true` after the code that avoids it (`isis_support.py:288`); relative symlinks that dangle (`isis_support.py:388`, `:441`); `cib01_data` calls `VicarMultiFile`, which is gone (a TODO says so) |
| 4. The python of 1.28 against 2.0 | the whole diff since `swig-final` (87 files, +1434 -982) read by a sub-agent; about 45 files purely mechanical | **No accidental regression found.** **69** (old). The changes in behaviour are deliberate and in the release notes or docstrings: `read_shelve` no longer changes directory; sqlite shelves are gone (`ValueError`); `use_intersection=True` raises; the serial tie point path and the bundle adjustment residuals moved to C++. Questions: `SimultaneousBundleAdjustment` with an empty tie point collection (`np.repeat` before the guard); a sigma of 0 is now inf where python raised |
| 5. The python rows of F3 | above | |
| 6. Weak tests | in F10 below | |
| 7. Downstream against the stub | mypy over `ecostress-level1/python/ecostress` (47 files, branch `geocal_2.0`) with the 2.0 stub | 8 errors, none of them a geocal name or signature (numpy typing in three files). MAIA, MSPI, OCO-3: rifle |

Time: about three hours.

### F10: do the tests check anything? (2026-11-28, the Fable session, at `31525c187`)

Tools written: `tests_check.py` (items 2 to 4, by reading the test sources), `mutate.py` and `pymutate.py`
(item 5). Results in `$BH_WORK`: `expected_changes_since_f10.txt`, `tests_check.txt`, `mutation.tsv`,
`pymutation.tsv`.

**1. Expected values changed since the first run (`7b48e8221..HEAD`).** `expected_changes.py` keeps 20 hunks
in 11 files. All read; each has its reason: paths now absolute through `ArchivePath`; finding 28; the new
thread tests; text that changed with the locale fix; a reference count that changed with `data_out`. Nothing
without a reason.

**2. Tests that assert nothing.** 935 python tests and 1496 C++ test cases were read by the script.

| Kind | Count | Notes |
|---|---|---|
| No check at all (no `assert`, `raises`, `BOOST_` check; a call that raises still fails the test) | 134: 92 python, 42 C++ | Smoke tests: they run code and compare nothing. Examples: `datum_geoid96_test.cc:96` (`datum_dateline`, the case finding 48 is about), `sba_end_to_end_test.py:28`, `orbit_array_test.py:6`, `swig_smoke_test.py:80` and `:101` (`test_properties`, `test_use`: every property of every class is read and not compared with anything) |
| C++ early return that counts as passed | 400 | 211 `if(!have_serialize_supported())`, 62 `if(!VicarFile::vicar_available())`, 28 `if(!orb)`, about 41 on SPICE, 3 on `/data/bank/anc/DEM/srtm_v3_dem_L1`, and the timing tests marked "Don't normally run". On frenchpeas and rifle serialization, VICAR and SPICE are there, so these run; in a build without one of them (`build-noser`) the cases count as passed without having run |
| Weak tests named by the fixing session (F8.6) | | `swig_smoke_test.py` checks construction, `str`, a pickle round trip by the table's `same` function, and reads properties; `review_pass2_test.py` (19 tests) and `review_pass2_rereview_test.py` (23) mostly run a subprocess and check the exit status or that an exception came, which is what they were written for (a crash that is now an exception) |

**3. Tests that run nowhere.** 15 marks: 3 `xfail(strict)` (`geocal_nitf_rsm_test.py:648` MSP can't read the
multi section RSM geocal writes, "Model needs to be a RasterGM model"; `:1358` reading a sample file fails in
pynitf; `geocal_nitf_snip_test.py:111` pynitf has no `register_des_class`), 11 unconditional skips, each with a
written reason (one time scripts that would overwrite test data: `glas_gfm_test.py:371`, `:900`; canned
examples: `mars_glas_test.py:38`, `:135`, `:150`, `ray_caster_resampler_test.py:16`; "needs investigation":
`problem_rsm_test.py:110` (the same MSP message as the xfail) and `:135`; data only at JPL and believed not to
work: `world_view2_reflectance_test.py:42`, `isis_support_test.py:110`, `tie_point_collect_test.py:89`). **For
the maintainer or rifle:** the two "RasterGM" tests say MSP refuses an RSM that geocal writes; that is either
a wrong NITF from geocal or a wrong test, and nothing checks it now. The tests skipped on frenchpeas for
missing software (MSP, ISIS, MSPI-Shared, Mars kernels) run on rifle; whether each of those really runs there
was not checked from here (rifle, with F12).

**4. Loose tolerances.** 108 checks with a tolerance of 1% or more or an absolute tolerance of 1 or more.
The loosest: `swig_numeric_methods_test.py:223` (abs 500), `swig_misc_methods_test.py:49` (abs 200),
`orbit_data_image_ground_connection_test.cc:118` (15%), `swig_orbit_des_test.py:55` (abs 10),
`iterative_morphological_dilation_test.cc:231` (5%), `geocal_rpc_test.cc:86` (4%),
`igc_rolling_shutter_test.cc:203` (3.6%: the jacobian finding 41 is
about), `rsm_project_test.py:290` (abs 3). The whole list is in `tests_check.txt`.

**5. Mutation sample.** C++: a worktree and a C++ only build of its own
(`geocal-build/bug_hunt/mut`, removed afterwards); 7 one line changes in each of 12 files (`dem_map_info.cc`,
`map_info.cc`, `geocal_rpc.cc`, `raster_image.cc`, `time_table.cc`, `orbit.cc`, `ipi.cc`, `orbit_des.cc`,
`camera_radial_distortion.cc`, `quaternion_camera.cc`, `raster_averaged.cc`, `geocal_time.cc`), each built
and run through `make check` (about two and a half minutes a change, two hours in all). Python: 4 changes in
each of 8 files (`tie_point_extension.py`, `dem_generate.py`, `shape_file.py`, `local_target.py`,
`geocal_nitf_rsm.py`, `dprep_file.py`, `quick_bird_reflectance.py`, `spot_reflectance.py`), on lines the coverage run says a test executes, in a copy of `python/geocal` put first
on `PYTHONPATH`, the whole python test suite per change.

| | Changes | Killed | Survived | Did not build |
|---|---|---|---|---|
| C++ | 84 | 57 | 25 | 2 |
| python | 32 | 21 | 11 | |

The method was tested by the result itself: 57 changes of the same kinds were noticed by the tests. All 25
C++ survivors were read:

| Survivor | What it says |
|---|---|
| `geocal_rpc.cc:102` (height of the fitting grid) | **72**, found by reading the line |
| `geocal_rpc.cc:80`, `:90`, `:514` | Rounding of `sample_offset` (same for an even size), one more grid row (clipped to the last line), a wider column range in `fit_all`'s jacobian (overwritten by the sample columns): no test pins the grid or the jacobian down |
| `dem_map_info.cc:206`, `:207`, `:236` | `slope_and_aspect`'s interpolation is untested: the one test (`dem_map_info_test.cc:101`) asks at an exact grid point, where the weights are 0 |
| `dem_map_info.cc:74`, `:256` | The last row and column of a DEM: `X_index + 1 >= number_x_pixel()` can become `>` (a read one past the end) and no test fails |
| `orbit.cc:1057` | The sign of the velocity aberration term in `QuaternionOrbitData::sc_look_vector` with derivatives. No test checks it (F5's oracle compares it with the plain form, so it is right today) |
| `geocal_time.cc:132`, `:137`, `:295` | The leap second table and `acs` used without SPICE: compiled in no build that runs the tests, so no change there can be noticed (for F9.3, a `--without-spice` build) |
| `time_table.cc:296`, `:351`; `map_info.cc:20`, `:120`; `ipi.cc:346`; `orbit_des.cc:287`; `camera_radial_distortion.cc:135` | Boundaries no test reaches: a `MeasuredTimeTable` of exactly two times and a time equal to the padded start; `change_to_geodetic360` at exactly 0; the frame extension of `Ipi`; the last interval of `PosCsephb` (the same answer for linear interpolation, different for nearest neighbour, finding 63); the clamp of `CameraRadialDistortion` beyond its maximum radius |
| `ipi.cc:96`; `quaternion_camera.cc:350` | Only tested with `min_line` 0, and with one band (the second band's principal point in `parameter_with_derivative` could be at any index) |
| `raster_image.cc:456`; `orbit.cc:150`; `camera_radial_distortion.cc:52` | No difference in behaviour (`>` against `>=` with the same value assigned; a neighbour pixel on the other side; the starting value of an iteration that converges anyway) |

The 11 python survivors: four in `dem_generate.py` (a plot; the pickle version test; `if dist > 1.0`, the
epipolar test, at its boundary; and `lstep = lend - lstart` in the branch that splits the work by samples: the
tests only split by lines. **A question from reading it:** the split is chosen by `if lstart > sstart`
(`dem_generate.py:330`), the two start positions, where the two lengths were probably meant; it only changes
how the work is divided); three in `quick_bird_reflectance.py` and one in `spot_reflectance.py` (the band
range and "not set" tests: no test asks for band 5, a missing calibration factor, or the pan band of SPOT);
`shape_file.py:120` (a field with a width and no precision); `local_target.py:271` (`ignore_errors`); and
`geocal_nitf_rsm.py:313` (the return value of a print hook).

So about a quarter of the changed lines in these files, which the risk map puts first, are pinned down by
nothing, and most of those are boundaries and second cases (a second band, a nonzero first line, the last
cell), the same places the findings of F3 and F4 are.

Not done: a line removed as a kind of change; more than 12 of the 20 files the plan names; `mutmut` (the
script here does the same with less setup). Rule 5 for items 2 to 4 is the list itself (the tests of findings
41 and 48 are on it).

Time: about five hours, of which three and a half were machine time.

### F7: files and strings from outside (2026-11-28 and 29, the Fable session, at `9452018f9`)

Tools written: `damage.py` (7.1), `fuzz_build.sh`, `fuzz_target.cc`, `fuzz_seeds.py`, `fuzz_run.sh` (7.2),
`large_file.py` (7.3). Results in `geocal-build/bug_hunt/`: `damage/`, `damage_asan/`, `fuzz/out/`,
`large_file.txt`.

| Part | What ran | Found |
|---|---|---|
| 7.1 Damaged files | 25 readers (the VICAR, VICAR lite, IBIS, GDAL, HDF, MSPI configuration, QuickBird, IKONOS, SPOT, ARGUS, POS export and DPREP readers, the time parser, 20 TRE and 8 DES strings made from real objects, the XML and binary archives of 170 objects, the json shelve); every source read whole first, then cut short, numbers set to extremes, counts changed, lines dropped and doubled, bits flipped, blocks zeroed: **19,600 cases** in the plain build and again in the sanitizer build, each in a forked child with a time and a memory limit | Plain build: no hang; 134 crashes (82 binary archive, 51 XML archive, 1 VICAR). Sanitizer build: 796 reports (668 binary archive, 125 XML, 3 VICAR) and 2 hangs (`CcorrLsmMatcher` from a binary archive). **76 to 82**; 73 to 75 came from writing the probes. Outside the archives: one crash in the VICAR library (80) and the heap overflow of 79; every other reader raised or read the file as it was |
| The same, read as "OK" | A damaged file read without complaint: 4,101 of the plain cases gave the undamaged summary (the damage was in a part not read, or in padding) and 2,780 another one. The second kind is right for a changed pixel and wrong for a changed count or label; read for the readers of outside files: **77, 82** | |
| 7.2 Fuzzing | libFuzzer (clang 22) on a build of the library with coverage, address and undefined behaviour checks, the harness linked statically; 14 targets, 30 minutes each, seeded from the same sources: time strings (2), the eight RSM TRE readers, the two DES readers, the XML and binary archive readers. 10 to 40 million inputs per TRE target, 3 to 8 million for the time targets, 4 million for the DES ones | **91** (both DES targets: 10,365 failing inputs, all the one check), **92** (`tre_ms` 503 inputs at two lines, `tre_grid` one allocation). Nothing in the time parsers or the other six TRE readers. The archive targets: see below |
| 7.3 Large files | 70,000 x 70,000 sparse BigTIFF and VICAR files (BYTE and HALF: 4.9 and 9.8 thousand million pixels) with marks on both sides of pixel index 2^30, 2^31 and 2^32 and at the ends, read and written through GDAL, the VICAR library, `VicarLiteFile` and the plugin, whole lines, tiles and `sub_image`: 14 checks | All right. 105 MB of real disk |

**Archives are trusted input** (the maintainer, 2026-11-29): 76, 78 and 81 are recorded and not chased, and
the archive fuzz targets were run once and not read further (XML: 89 thousand inputs, 10 crashing
inputs kept and 518 leak reports, the half made object of finding 19; binary: 84 thousand, 200 crashes, 355
leaks, 29 allocations over the limit, finding 81).

Rule 5: the fuzz harness was shown to see the library (a first run that loaded the env's uninstrumented
library had 342 counters and found nothing in 18 minutes; the static link has 1,700 for one TRE reader).
`damage.py` was not tried on a known bug as a step of its own.

Not done: the NITF files themselves (pynitf reads the file; geocal sees TRE and DES strings, which were
done); HDF5 and GDAL formats beyond what the 6 GDAL sources give (those libraries are fuzzed by their own
projects); DES targets beyond the first check (finding 91 stops every input that reaches it; to run again
after the fix); `PhaseCorrelationMatcher` and the other readers of binary test data.

Time: about nine hours, six of them machine time (one job at a time under `nice` after the machine load went
over 50 on 2026-11-29).

### F9: errors from the system, and the environment (2026-11-29, the Fable session, at `9452018f9`)

Tools written: `fault.py` (9.1), `full_disk.py`, `env_probe.py` (9.2), `without_builds.sh` (9.3),
`runout.py` (9.5). Results: `geocal-build/bug_hunt/fault/`, `fault_report.txt`, `fault_groups.txt`,
`env_probe.txt`, `without_builds.txt`, `runout.txt`.

| Part | What ran | Found |
|---|---|---|
| 9.1 Failing system calls | `strace` makes one call on one file fail under the existing C++ tests: each of the 128 suites that touch files is surveyed, then run once per (file, call, error, which call): writes (ENOSPC, EIO), opens (EACCES, EMFILE), close, `ftruncate`, `fsync`, `mmap`, and reads of the test data (EIO). **2,052 runs** | 691 gave an exception (550 name the file), 61 a failed check with no exception, 738 passed (most: the test doesn't look at that file again, or the read was of a SPICE text kernel already loaded), 49 crashed, none hung. Read and grouped: **83** (44 of the crashes: a failed write, truncate or close of a VICAR or IBIS file, then the close in the destructor; the other 5 are candidate K26), **84** (GDAL write errors are silent: the passes and failed checks on `.tif` and plugin files), **85** (MSPI configuration), **86** (SPICE binary kernel). The archive writers are right: a temporary file and a rename, the old file kept |
| The same without strace | `full_disk.py`: nine writers under a file size limit | The three GDAL routes end with no error and a 4,096 byte file (84); VICAR, IBIS, the shelves, pickle and h5py raise |
| 9.2 The environment | 11 variables (`SPICEDATA`, `AFIDS_VDEV_DATA`, `ELEV_ROOT`, `TREX_DATA`, `TREX_LWM_DATA`, `MARS_KERNEL`, `CIB1_ROOT`, `SHELVE_JOB_DIR`, `PBS_ARRAYID`, `HOME`, `TMPDIR`), each unset, empty, a directory that doesn't exist, a file, an empty directory, and 5,000 characters | No crash and no hang; every case raises. **87** (a long `SPICEDATA` and a forked child) came from reading `spice_helper.cc` for this |
| 9.3 The builds no directory uses | `--with-spice=no`, `--with-vicar-rtl=no`, `--with-hdf5=no`, `--with-hdfeos5=no`, no plugin, `--without-python-bindings`, and a `make dist` tarball unpacked elsewhere; each configured, built, `make check` | `--with-spice=no`: configure refuses ("The SPICE library is required by GeoCal"), so the code under `#ifndef HAVE_SPICE` (the built in leap second table among it) can be built by no one: dead code for the fix plan. No HDF5: **88**, the tests don't compile. No VICAR, no HDF-EOS, no plugin: built, and `make check` passes but for finding 89's test (and candidate K27 once, in the no plugin build). `--without-python-bindings`: built, `make check` passes but for 89's test. The `make dist` tarball: **94**, it can't be built |
| 9.4 Other | `from geocal import *` exports what the release notes say; the copied files (`cxx_python_rules`, `config/m4`) differ from the skeleton's in about 20 and 14 files, which the modernization plan tracks (§11, §12) | nothing new |
| 9.5 Running out | 20,000 open, read, drop rounds per file class (10 classes) and 3,000 write rounds (3), watching descriptors and memory; then objects held until opening fails with the limit on open files at 300 | No leak. Every class raises at the limit, the objects opened before still work, and opening works again after they are dropped. (GDAL's message doesn't say "too many open files") |

A note on the tools: `py.sh` sets `GDAL_PAM_ENABLED=NO` so that probes leave no `.aux.xml` files in the test
data. That makes `gdal_raster_image/nitf_driver_round_trip` fail wherever the C++ tests run through it (the
fault run's baseline for that suite, and `make check` in the option builds: 1 of 222), which is **89**, not a
fault of those builds.

Rule 5: `fault.py` on `ibis` and `vicar_lite` first (a failed open of a file to read must give an exception
naming the file: it does). Not done: 10^5 constructions per class (20,000 were run); Ctrl-C during a long
C++ call; a normal against an editable install (the env updates of 2026-11-28 and 29 ran the python tests in
both); the gcc 14 python tests (run at the env update).

Time: about six hours, four of them machine time.

### F14 so far: third party libraries (2026-11-29, the Fable session; T1, T2 and part of T4)

Tools written: `tier_a.py` (T1, T2), `large_file.py` (T4, shared with F7.3). Results: `tier_a.txt`,
`large_file.txt`.

| Part | What ran | Found |
|---|---|---|
| T1 Generated data with exact truth, small | 143 files of 2,000 x 2,000: 11 ways of writing (the VICAR library plain, BASIC and BASIC2 compressed; the plugin; GTiff plain, tiled, deflate and LZW; HFA; ENVI; NITF) by up to 6 pixel types, with a formula and with random content (`tier_a.py` has the list); 2 x 2 mosaics as VRT with one tile missing. Read by 7 routes (`gdal_translate`, `GdalRasterImage`, the same with 7 tiles, `osgeo`, `VicarLiteFile`, the VICAR library, the VRT), whole and in windows, 5 times each, every pixel compared | No difference: 705 pairs of file and route, 5 reads each |
| T2 Thread watch | The number of threads before and after each read | A `GdalRasterImage` read of a mosaic VRT over VICAR tiles leaves 3 threads (GDAL's VRT pool): the in-process case of the VRT problem exists, and only the plugin's lock (1.14) makes it right. The maintainer's decision of 2026-11-29 is in §4 |
| T4 Large | `large_file.py` above | all right |

**Rule 5 for T1, met after all** (corrected the same day: the first version of this record said every env here
has plugin 1.14; the env of the 1.28 build, `geocal-build-1.28/build-pixi`, has GDAL 3.11.4 with plugin
1.13). `py128.sh tier_a.py --only vicar_basic` there: the write and read of single BASIC compressed files is
right, and the first in-process read of the 2 x 2 mosaic VRT over them ends the process (`free(): unaligned
chunk detected in tcache 2`, two threads in the reader at once; `tier_a_128_plugin113.txt`). So tier A reaches
the VRT problem with the unfixed plugin and is clean with 1.14. For the test target: the mosaic reads belong
in a child process, so that a crash is a reported failure and the other cases still run.

**T0, the inventory** (2026-11-29): `claude_notes/third_party_inventory.md`: each process wide library, the
ways in, who holds which lock, the threads that are not ours, the thresholds a test has to pass, and what an
env update checks against it. What it shows that wasn't written down: `IbisFile` calls the VICAR library with
no lock (it is not marked thread safe, so only python threads could meet it); `mars_nest` runs `gdalwarp
-multi -wo NUM_THREADS=20` (`python/bin/mars_nest:282`), which reaches the plugin from GDAL's threads when a
file is VICAR; that HDF5 is built thread safe is assumed and checked by nothing; tier A has no decimated
read, overview, nodata region or projected map yet.

To do, in this order (plan §8.5): T3 the old env beside the present one, T7 the procedure; T4's many tile
case and T6 only if time is left. For T3 the plan names a GDAL 3.9.2 env: none exists here and the plugin is
built per GDAL minor version (3.13, and 3.11 for gcc14), so it needs a plugin package for 3.9 first
(afids-conda-package, another repository); the comparison that can be run today is GDAL 3.11.5 (`build-gcc14`)
against 3.13.3, both after the 3.10 change.
Tier A in `make check` and the thread watch as a test fixture are test support, so fix work.

### F4b: the algorithm classes against truth (2026-11-29, the Fable session, at `dcdf5b984`)

Added by the review of 2026-11-29 (plan §8.1): nothing that knows the right answer had looked at the
matchers, the feature detector, the resamplers, the ray caster or the tie point and bundle adjustment chain;
in F5 every matcher call had "worked" and returned a failure in both versions. Tools written:
`match_truth.py`, `feature_truth.py`, `resample_truth.py`, `sba_truth.py`. Each makes its images from a
function known everywhere, so the right answer needs no interpolation. Results in `geocal-build/bug_hunt/`:
`match_truth.txt` (and `_128`, `_smooth_scene`), `feature_truth.txt`, `resample_truth.txt` (and `_relief`),
`sba_truth.txt`.

| Part | What ran | Found |
|---|---|---|
| 1 Matchers | `CcorrMatcher`, `LsmMatcher`, `CcorrLsmMatcher`, `PhaseCorrelationMatcher` (32/32 and 32/64): a textured scene moved by 9 known amounts (whole pixels, halves, fractions), turned 1 degree, scaled 2 percent; value ranges of 8, 11, 16 and 30 bits; with and without noise; the first guess right and up to 2 pixels off; 25 points each: 176 cases a matcher. Then no texture, unrelated noise, the image edge, a mask. In 2.0 and in 1.28 | The three are right: the least squares matchers to 0.03 pixel (0.08 with noise), turned and scaled too, and `CcorrMatcher` to the pixel, at every value range; failure is reported at the edge, under a mask and on a flat image. **2.0 gives the same numbers as 1.28** except where finding 8 was fixed (16 and 30 bit data in `CcorrMatcher`). **90** (candidate K1): the search is one pixel short on one side and the reference location is truncated |
| `PhaseCorrelationMatcher` | The synthetic scene is one it can't do (the comment in `phase_correlation_matcher_test.cc:70` says so: the window edges dominate): it gives the guess back. On the real image of its test (`phase_correlation/xxim1`), cut at 8 known whole pixel moves, 6 window sizes, 3 kinds of guess, 25 points each | Right: 0.1 pixel or better wherever the move is inside the search window, so the FFTW to pocketfft change is sound. Observations, not findings: it has no test of acceptance ("Add threshold test here", `phase_correlation_matcher.cc:108`), so it reports success with a sigma of 0.1 on unrelated noise (24 of 25) and on the synthetic scene, where its answer is the guess; `LsmMatcher` alone accepts 4 of 25 points of unrelated noise (`CcorrLsmMatcher` none); `rfit` prints "sing rfit" on stdout with no newline |
| 2 Feature detector | `ForstnerFeatureDetector` on bright rectangles (sharp and smoothed, with noise, two image sizes): 36 and 64 corners; `interest_point_grid` with 4 grids and a border | Every corner found within 2 pixels, the strongest points all on corners, one point elsewhere in 8 images; the grid points are inside the border, one per cell. A grid with more cells than lines inside the border (300 x 1, border 20) is a segmentation fault: `blitz::mean` of an empty array in `interest_point_detect`, the unchecked size of finding 56 again |
| 3 Resampling and projection | A pushbroom connection over a known scene; the result of each class compared with the scene itself, a shift fitted from the differences, the coverage compared with an independent computation. `IgcMapProjected` (3 map resolutions, 4 grid spacing and averaging settings, in memory or not, `read_double_parallel`), `IgcSimulated` and `IgcSimulatedRayCaster` (3 map resolutions), `MapReprojectedImage` (6 maps), `Resampler.create_from_lat_lon` (3 resolutions, 1, 2 and 4 sub pixels), `IgcRayCaster` against `ground_coordinate` of each sub pixel, `ray_caster_project`. Flat ground looking down, then hills of 16 m and a 15 degree side look | **Every shift is 0.000 pixel on flat ground** and the residuals are the interpolation error (0.1 to 0.5 percent; the forward resamplers 0.4 to 3 percent, falling with more sub pixels). No half pixel, no swapped axis, no lost row except **finding 60, which the probe found by itself** (`MapReprojectedImage` on its own map: 1,256 edge pixels missing). `Resampler` with one sub pixel at the swath's own resolution leaves holes (9 percent), as a forward resampler does. With hills: the classes that go from the ground to the image (`IgcMapProjected`, the ray caster) and those that go from the image to the ground differ by 1 cm on the ground whatever the map resolution (0.02 pixel at 0.5 m): the tolerance of the ray and DEM intersection, one sided. `IgcRayCaster`'s positions are within its `Resolution` of `ground_coordinate` (0.26 m at 0.25, 0.9 m at the default 100 with hills 80 m long), as its comment says |
| 4 The chain | Four frame images on an `OrbitOffsetCorrection`, a DEM with hills. Exact tie points (527, 22 of them control points, the others moved by up to 30 m), the corrections set wrong by 100 m and 60 arcsec, `SimultaneousBundleAdjustment` and `lm_optimize`; the same with 0.2 pixel noise; `sba_jacobian` against central differences; `TiePointCollect` on the true geometry, and on three images 8 degrees apart | **The adjustment returns to the truth**: 200 other ground points, 4.8 pixels off before, are seen within 0.0002 pixel after, the tie points within 1 cm. With noise the reduced chi square is 0.99 and the check points 0.04 pixel. The jacobian agrees with differences to 0.8 percent of each column's largest element (the tie point columns are numeric by design, `tp_epsilon`). Collected tie points are within 0.02 pixel of the true match (0.07 for the stereo set) and their ground locations as far from the truth as that error gives for the base (11 m at 8 degrees); the adjustment from 18 collected points brings the check points to 0.02 pixel |

Rule 5: part 1 shows finding 8 (the 1.28 run differs from 2.0 exactly in the 16 and 30 bit rows of
`CcorrMatcher`, where 1.28 matches 18 of 25 points with 8 of them wrong, or none; it also "matches" a scene against a flat image); part 3 shows finding 60. Part 4 was not tried on a known
bug: findings 36 and 50 (derivatives) are in classes this world doesn't use.

What went wrong with the probes first, since the same will happen to a test written for these classes: a
scene with little texture at the size of a 9 pixel template makes `CcorrMatcher` report success 16 pixels
away once there is noise (its only test is a correlation of 0.3), and a band limited synthetic scene defeats
`PhaseCorrelationMatcher`. Neither is a fault of the matcher; both are success reported where the match is
wrong, which the callers (`TiePointCollect`'s ray intersection test, `DemMatch`'s epipolar test) catch later.

Added later the same day: **`DemMatch` on the stereo pairs** (`sba_truth.py dem`): of 289 points 119 are
matched and kept in each overlapping pair, and their heights are the true ones without bias (median -0.7
and -1.1 m) and within 18 m for 90 percent, which is what a 0.035 pixel match gives at this base; the hills
are 360 m from bottom to top.

Not done: `DemGenerate` and `SurfaceImageToImageMatch` (candidate K19 with them); `IgcImageToImageMatch` alone (it is inside `TiePointCollect`); `picmtch5` and
`TiePointCollectPicmtch` (K15); `PyramidImageMatcher`; the python tie point path with a `Pool`; rolling
shutter, RSM and RPC connections in part 3 (F4 covered their geometry; the projection classes are the same
code for any connection); `IgcCollectionRollingShutter` in part 4; the argument oracle's "returned but
failed" report (plan §8.1 item 5).

Time: about four hours, half of it machine time.

### The binding probes of plan §8.4 (2026-11-29, the Fable session, at `58c3f4d24`)

**(a) Python subclasses through the trampolines** (`trampoline_probe.py`, result
`geocal-build/bug_hunt/trampoline_probe.txt`). For `Camera`, `Orbit`, `ImageGroundConnection`, `IgcCollection`
and `CalcRaster`: a python subclass that holds a real C++ object and passes every function the trampoline can
dispatch (the `NB_OVERRIDE` names, read from the binding file) on to it, given to C++ code that uses the class
(an `OrbitDataImageGroundConnection` and an `Ipi` on a python camera or orbit, `IgcMapProjected`, `IgcArray`,
`IgcSimulated`, `OffsetImageGroundConnection` on a python connection, `collinearity_residual` and
`SimultaneousBundleAdjustment` on a python collection), and the same code run on the real object: 153
operations, **all the same** (differences 0, or 2e-11 where the base class's own iteration runs). A second
subclass with only the pure functions works too, for the three interfaces (finding 24's case among them).
**93**: `OrbitCorrection` can't be subclassed usefully. C++ reached 32 of the 87 override names in python;
the others were not called by anything here (the `_with_derivative` and `_subset` parameter forms, the look
vector forms, most of `IgcCollection`, which C++ uses through `collinearity_residual` alone): the lists are in
the result file. Not tried: `WithParameter`, `CalcRasterMultiBand`, `RsmIndirectCovariance`.

Seen on the way, not findings: nanobind's message for a property with no setter has no name in it
(`property '' of 'X' object has no setter`; 1.28 named it); a base class that is a virtual base in C++
(`ImageGroundConnection` for `OrbitDataImageGroundConnection`) is not a python base, as `CLAUDE.md` says, so
`ImageGroundConnection.ground_coordinate(igc, ic)` with a C++ connection is a `TypeError`.

**(b) Code the sessions didn't write: not possible yet.** The python package of ECOSTRESS on its `geocal_2.0`
branch is still built on its SWIG module (`ecostress_swig`, 21 files of `python/ecostress` use it), so its
python tests can't run against geocal 2.0 until its bindings are ported, which is the downstream plan's
work. The C++ side is covered by `ecostress_archive_check`. To do when that port exists; MAIA and OCO-3 on
rifle the same.

Time: about an hour.

### F14 T3: the GDAL 3.11 env against the 3.13 env (2026-11-29, the Fable session, at `4b23c973c`)

The maintainer's decision the same day: 3.11 against 3.13 is enough for now (a 3.9 env, from before the VRT
threading change, needs a plugin package built for GDAL 3.9 first). Tool written: `env_char.py`, the
characterization suite of `third_party_testing_plan.md` section 4, now the fourth part of `env_compare.sh`.
It writes about 1,080 lines of digests and numbers: 10 projections by 7 points through OGR/PROJ by geocal
and by `osgeo`, there and back; a VRT over two BASIC compressed VICAR tiles and over two GeoTIFF tiles of
1,200 x 1,200 with exact content, and `gdal_translate` of each 12 ways (plain, `-ot Int16`, a window, half
size with six resamplings, a third with two, doubled) and `-separate`; `create_subset_file` six ways;
`gdalwarp` to UTM with three resamplings; the map, projection and RPC written and read back for five drivers
with `gdalinfo` of each; a test HDF5 file by `HdfFile` and by `h5py`.

`env_compare.sh build-gcc14 build-pixi` (GDAL 3.11.5, PROJ 9.7.0, numpy 2.3.3, gcc 14, plugin 1.14 against
GDAL 3.13.3, PROJ 9.9.0, numpy 2.5.2; geocal built from today's tree in both). Result
`geocal-build/bug_hunt/envcmp_gdal311_313.txt`:

| Part | Result |
|---|---|
| CSPICE numbers (35 lines), 24 program runs, 632 file checks | the same |
| PROJ conversions (70 by geocal, 70 by `osgeo`, `to_utm`) | the same to the last digit printed (a micrometre) |
| VRT reads, every `gdal_translate` resampling, `-separate`, `create_subset_file` | the same digests; the exact cases are right in both |
| map, projection, RPC and `gdalinfo` per driver; HDF5 | the same (but for the date in the VICAR label, now left out of the suite) |
| **`gdalwarp -r bilinear` and `-r cubic` to Int16** | **differ**: bilinear in 27 percent of the pixels by one count (as many up as down), cubic in 6 percent by one or two; nearest neighbour is the same. No entry of the GDAL release notes for 3.12.0 to 3.13.3 names a change in the warper's bilinear or cubic arithmetic (read by a sub-agent; the float to integer conversion changes of 3.13.1 are its best guess, with low confidence), so the cause is not established |

What the difference touches in geocal: `CartLabMultifile.create_image_chip` (`cart_lab_multifile_extension.py:93`,
`gdalwarp` with the caller's resampling, usually bilinear) and `mars_nest` (`:282`, bilinear). Their outputs
change by a count in a quarter of the pixels between the two GDAL versions: nothing for matching, but a test
or a downstream comparison that expects identical chips across an env update will fail for this reason.
Neither version is known to be the right one (the difference has no bias).

Not done: the comparison on rifle with real data (T5); `-r average` and the other kernels in `gdalwarp`; the
overview and decimated read cases (not in tier A either); explaining the warp difference by bisecting GDAL.

Time: about an hour and a half.

### The candidates run down (plan §8.6 item 1; 2026-11-29, a sub-agent, each result run again by the Fable session)

15 of the candidates of §2.1 that a small python program could settle were given to a sub-agent with the
table, the source lines and the rule that a difference from the contract has to be shown by numbers. Its 15
programs are in `script/bug_hunt/candidates/` (`kNN_name.py`, run as the findings' programs are). I ran nine of
them again and read the code for 95: **95 to 102** (ten candidates confirmed, of which five small ones share
row 102), four closed as not bugs (K3, K9, K23, and three of K25's four boundaries), each with the reason in
the table. The two that matter most are 95 and 96 (slope and aspect of every `DemMapInfo` wrong along two
edges, and through south where it should go through north) and 97 (the Mars projection fix skipped south of
the equator).

Sibling search for 95, the test `i + 1 >= number` taking the last row for outside: five places.
`dem_map_info.cc:74` and `:94` (finding 95) and `ground_mask_image.cc:30` (finding 100) use it for a pixel
itself, where it is one short. `dem_map_info.cc:256` (`height_datum_at`) and `memory_dem.h:99` (`jacobian`)
interpolate between `i` and `i + 1`, where it is right for every cell and refuses only a point at or past the
centre of the last row or column (the "two readings" of K20's height part).

Still open in §2.1: K5, K14, K15, K17, K18, K19, K21 (need `picmtch5`, ISIS, a very large file, or are
"untested, not known wrong"), K26 and K27 (seen once, not located), and K28, K29 (new, from the sub-agent's
reading).

Time: 16 minutes of the sub-agent, half an hour to run again and record.

### The reruns of the cheap steps (plan §8.5; 2026-11-29, the Fable session, at `bde29f419`)

| Step | What ran | Result |
|---|---|---|
| F1, traps | `cxx_suites.sh fptrap` on today's build: 220 suites | 13 trap, the same 13 as after fix batch 1 (each read then: NaN on purpose, values discarded, tests that feed zero); none of the suites added since traps |
| F1, the sanitizer run of the typed probe | `typed_drv.py --asan` on today's sanitizer build: 401 lines | 359 classes with nothing (357 after fix batch 1). Every one of the 42 failing or slow calls was there after fix batch 1 (the unchecked sizes of findings 15 and 56 and their kind, recorded then); three of that run's are gone (`RsmGrid`'s negative sizes, fixed). **Nothing new** from the bindings and classes added since |
| F6 | `api_dump.py` now against the dump of 2026-11-19 (the doxygen half of `api_compare.py` was not made again) | 358 classes and 7,846 members (356 and 7,790). **No member gone**, no property turned method; `Fftw2dForward` and `Backward` renamed `Fft2d...` (in the release notes); `ArchivePath` and `ThreadSafety` new; 46 new members; two signatures longer by an argument with a default |
| F6, read again | every `__init__` line of sections C and F of the November report | **The report had finding 93 in it** (line 190: "`OrbitCorrection.__init__(Orb_uncorr)`: no 2.0 signature with 1 arguments") and it was passed over when the 128 lines of section C were read as "results that 1.28 showed as arguments". Read again, 93 is the only constructor that 1.28 had and 2.0 lacks, apart from the `(size, value)` form of the 15 `Vector_` helper classes (python sequences in 2.0). The header side lists 16 constructors with no binding of that length; none was in 1.28 either |

Not run again, by the review's decision: the C++ static tools of F2, valgrind, the random order, the time
zone and path runs.

Added later the same day (the Opus session geocal-repo-8a, a Sonnet sub-agent): **vulture and ruff's unused
argument report** (`ruff check --isolated --select ARG`; vulture at its default confidence, from the tool env)
on `python/geocal` and `python/bin`, against the same run on tree `7b48e8221`: 237 and 58 reports (238 and 61
then). **Nothing new**: the one new line is `objtype` in `tre_struct.py:31`, the signature that fixed finding
20's `__get__`. Of finding 20, `error_threshold`, the `IgcMsp` DEM and the `ic1` slip are fixed;
`use_intersection` now raises if true (`tie_point_collect.py:236`); `isis_to_igc.py:496`'s `min_height` and
`max_height` are still unused. Outputs: `geocal-build/bug_hunt/vulture_2026_11_29.txt`, `ruff_arg_2026_11_29.txt`.

### F11 part 1: the sweeps F3 didn't reach (plan §8.3; 2026-11-29, four Opus sub-agents of the Opus session geocal-repo-8a, at `b241cbe0b`)

The Fable session started four readers with one brief (the seven patterns of §8.3, a program for each suspicion,
CONFIRMED only with numbers against the contract) and one set of files each. All four stopped at a usage limit
before reporting, and the Fable session ended. The Opus session took over: four new readers (Opus) each ran and
checked the programs of the one before, fixed the ones that were wrong (f139's reference was too coarse, f163's
float32 rounding, f166's `SimpleDem`), read the rest of the set and wrote new programs. I ran every program again
(results as reported, all 43) and ran `f191` under 1.28. Programs: `script/bug_hunt/candidates/f1NN_*.py`.

| Set | Read in full | Found |
|---|---|---|
| RSM (f100 to f129) | about 30 of 37 files, 8,000 of 9,900 lines, and `geocal_nitf_rsm.py` | **103 to 111**; 140 in part; K28 closed (`f108`) |
| Bindings (f190 to f219) | the rules library's caster, 6 extension files, the lambda list of the reader before; the 223 binding files by sweeps (a base member hidden, `check_binding_names.py`, extensions replacing a bound member, enum members against C++, every factory class pickled in both versions, output arguments bound directly, raw pointer returns, index arithmetic in lambdas, strides and dtypes over 10 array functions) | **112 to 117** (four new in 2.0: 112, 113, 114, 117) |
| Raster, tiles, GDAL, HDF (f130 to f159) | about 43 files, 7,300 lines in this run plus 7 by the reader before | **118 to 127**; 140 in part; K14 is 127. Not a bug: partial edge tiles in every read and write path (`f137`), the ray caster's start guess with hidden ground (`f139`) |
| CartLab, Mspi, Msp, Oco3 (f160 to f189) | about 80 files, 14,500 of 17,900 lines; headers of Argus, Spot, QuickBird, PosExport, Msp and most Mspi classes skimmed | **128 to 139**. Not a bug: every IBIS column type round trips, the multifile DEM tiles are registered to the pixel (`f165`), VICAR double labels round trip exactly |

**What it says.** 38 findings from four readers in about 20 minutes each, most of them W with V and old, in code
that had no check that knows the answer. Two are as large as anything found before: 118 (`IgcMapProjected`
and `IgcSimulated` with their defaults turn a floating point image into zeros, and truncate every average of
an integer one) and 112 (a value read from a property is a view that changes later; a 2.0 regression in about
55 properties, among them `epoch` and every camera's `*_with_derivative`). The binding sweep found the other
new ones: output arguments bound directly, which 1.28 refused with `TypeError` and 2.0 accepts and drops (113,
114). The RSM TRE path loses data in three ways (104, 105, 111). The VICAR readers disagree with each other
(129, 130, 134, 135). The F3 patterns paid again: the half pixel (119, 122, 129), the last element (106, 109,
132, 133), state that goes stale (124, 128, 131), a base default wrong for the class (118, 136).

Rule 5 was not run for the readers (no known bug was hidden from them); each finding stands on its own
program. The new pattern that found 112 to 114 is worth a scripted sweep in the fix work: every getter that
returns a `const&` of a value type, and every binding with a non-const reference argument.

Seen, not chased (by the readers' reading; not run unless said):
* RSM: the `RsmIndirectCovarianceB` copy constructor doesn't copy `cconv`; `RsmBUnmodeledCovariance` accepts
  any square covariance and reads back 2 x 2; `RsmBParameterDesc::delta_ls` has a 6 row power table and a TRE
  power of 6 to 9 reads past it; `RsmPolynomial::check_zero_crossing` assumes a constant term of 1;
  `RsmGrid::tre_string` always writes interpolation order 1 (deliberate, for MSP); `RsmMultiSection` of
  `RsmRpPlusGrid` is "Not Implemented"; `Rsm.image_coordinate_jacobian` with an adjustable parameter ignores
  the adjustment's derivative; `RsmImageGroundConnection.image_coordinate_jac_cf` takes a one sided 10 m step.
* Bindings: `_rotated_map_gc` (`map_info_extension.py`) scales over a fixed 10 to 20 degree box, so the
  resolution is 0.48 for 0.50 at latitude 60 (run; only tests use it); `KeplerOrbit.orbit_from_tle` dates every
  TLE year 20yy; `Rpc.fit` can't be called from python (`std::set<int>&`, as in 1.28);
  `AutoDerivativeDouble.gradient` is a read only view that in place operators change. Section C of
  `api_compare.txt` read again: nothing lost beyond 17 (fixed) and 93. The 14 functions that release the GIL
  reach python only through trampolines, which take it back.
* Raster: `HdfFile::read_field<std::string>` (scalar) reads a fixed length string over a pointer (not bound);
  `GroundMaskImage::region_masked` uses `ceil(max) >= number_line` (sibling of 100); `IgcImageToImageMatch`
  checks the mask at a truncated line; the `int` `final_rad_step` lacks the range check of the double one;
  `GdalDem` scales heights by the horizontal linear unit; `Resampler::range_in_mi`'s inclusive ends with 2 sub
  pixels; `dem_generate.py` drops `buffer_size` on the pool path with a surface match, and starts each chunk's
  stride at its own start; `PyramidImageMatcher` has no half pixel term (cancels for a translation);
  `MapReprojectedImage` divides by 0 for a map turned 90 degrees.
* CartLab and Mspi: `AirMspiL1b1`'s tile arguments are ignored; `Srtm90mDem` is built with
  `outside_dem_is_error` true in `AirMspiIgc`, false in `AirMspiIgcCollection`; `MaterialDetect` indexes three
  arrays by the largest size; `ArgusOrbit::init` says it keeps the second duplicate and keeps the first, while
  `orbit_data_map` keeps the second; `Msp::msp_model_list` doesn't check `findPlugin` for null; `VicarFile`'s
  cached map isn't reset by `label_set` or `label_delete`; `QuickBirdOrbit`'s `.ATT` replace has the wrong
  count; `VicarLiteFile` decides byte order from INTFMT only; two `load`s build `ArchivePath` without the
  relative flag; `IfstreamCs` strips `#` inside quotes.

Not reached: a few RSM files (`rsm_fixture.h`, the trivial covariance bases, the last overloads of
`rsm_polynomial.cc`); most of the 223 binding files read line by line (the sweeps stand in for it); 8 raster
headers; the headers skimmed above. Still to do in F11: the two readers over the top of the risk map (§8.3).

Time: about 20 minutes per reader, an hour to run again and record.

### F11 part 2: the two readers over the top of the risk map (plan §8.3; 2026-11-29, two Opus sub-agents of the Opus session, at `d1845d7dd`)

The same brief, with findings 103 to 140 to read first and the note that F4 and F5 had covered the nominal
inverses and derivatives. Every program run again by me, results as reported.

| Set | Read in full | Found |
|---|---|---|
| The geometry core (f220 to f249): `image_ground_connection`, `orbit`, `orbit_correction`, `camera`, `ground_coordinate`, `igc_collection`, `ipi` and `ipi_image_ground_connection`, `igc_rolling_shutter`, the RPC, RSM and orbit data connections, `orbit_des`, `orbit_quaternion_list`, `quaternion_camera`, `image_ground_connection.py` | 30 files, 9,800 lines; the binding files skimmed for names | **141 to 148**, 156 in part. Not a bug: `QuaternionCamera.ypr` and `euler` round trip, the `fit_principal_point_line` overloads resolve, the offset connection's jacobian sign |
| Support and python (f250 to f279): `spice_helper`, `array_ad`, `auto_derivative`, `serialize_function`, `with_parameter`, `tie_point`, `vicar_argument`, `ogr_coordinate`, `memory_raster_image_float`, `image_coordinate`, `mars_igc.py`, `cxx_shelve.py`, `igc_msp.py`, `isis_support.py`, `isis_to_igc.py` | 31 files, 12,700 lines (two binding files and the repeated GLAS parts of `isis_to_igc.py` not) | **149 to 155**, 156 in part, 157 by reading. Not a bug in effect: the `CartLabMultifile` class version never saves the file spacing, but a load runs the subclass's constructor first, which sets it (`f254`); the archive path logic of `serialize_function.cc` |

**What it says.** Even the files at the top of the risk map, which F3, F4 and F5 had been over, gave 17
findings to a reader. The worst is 143 (the bundle adjustment's residual leaves out refraction, a pixel of
bias); 141 and 142 are wrong look vectors in the fast path of `IpiImageGroundConnection`; 152 is the
`copy_needs_double` kind of 118 again; 149 and 150 are in `SpiceHelper`, which every program uses. None is new
in 2.0.

Seen, not chased: `OrbitCorrection::position_ci` passes a dummy `Ecr(0, 0, 0)` to `pcorr` (harmless today);
`PosCsephb`/`AttCsattb` with a step longer than the orbit, or a DES with one record, read row -1
(`orbit_des.cc:237`); the Lagrange window in `pos_vel` and `att_q` is clipped, not shifted, at the ends;
`IgcRollingShutter::number_line` uses band 0, and its `time_table` setter doesn't recompute
`time_tolerance_`; the `cf_look_vector` of the orbit data and Ipi connections ignores aberration and refraction
that their `ground_coordinate` uses (about 1 m); `_footprint_geometry` mixes the first pixel's centre with the
far edge and needs `self.image`; `SubCamera` doesn't forward `parameter*`; `ImageCoordinate ==` is documented
as within 0.01 and uses 0.02; `kernel_data_array_double` stops at 1000 values; `TiePointCollection.data_array`
takes the image count from the first tie point; LRO NAC's `tspace` isn't multiplied by `SpatialSumming`, unlike
CTX (ISIS's rule not checked); `IgcMsp` passes geocal image coordinates to CSM unchanged (agrees with `Rpc` in
the test).

Time: about 12 and 14 minutes of the readers, half an hour to run again and record. With part 2, F11 is done.

### The last candidates (plan §8.6 item 1; 2026-11-29, an Opus sub-agent, run again by the Opus session)

K5, K18, K19, K21, K29 and K26, the open candidates that frenchpeas can settle. **158 to 161**; K5 and K19
closed. The one that matters is 158: `generate_rpc` for a small image can put a pole of the RPC inside it, 165
pixels off with no warning; the grid questions K21 asked are right. K26, the `terminate` of the fault runs, is
in the tests, not the library. Still open in §2.1: K15 (`picmtch5`), K17 (ISIS), both for rifle; K27 (seen once).
F11 and the candidates are done: what is left of the phase is F12 and F14 T5 (rifle) and F13.

Time: 13 minutes of the sub-agent, 20 to run again and record.

### The items seen and not chased (2026-11-29, two Opus sub-agents, run again by the Opus session)

The maintainer asked for these before deciding on fix plan 2 (its D12, and the plan's session's review point 1).
56 items, K30 to K85: the "seen, not chased" bullets of the F11 records and the new instances by reading of fix
plan 2 §2.3. 30 confirmed (K56 and K84 counted once) and recorded as **162 to 185** (the small ones together in 185), 6 more by reading in
**186**, 15 not a bug or already known, two for rifle (K53, K54). The ones that
matter: 179 (`MapReprojectedImage` smears a rotated map), 183 (two more classes copy real values through `int`,
the cluster of 52 and 118), 173 (the ray caster's look vectors leave out aberration that `ground_coordinate`
applies: 0.2 to 21 m), 178 (`dem_generate` with a pool gives other points than without), 170 (an `OrbitDes` of
one record). One new in 2.0: 169's `+=` case. Side notes from the run: finding 108's cells are 31, 6 and 3.5
pixels off for three grid sizes, where trilinear interpolation of the cell's own nodes is 0.3, 0.01 and 0.005
(a way to fix it); `SpiceHelper.add_kernel(f, True)` as the first SPICE call with a malformed text kernel ends
the process (`Skip_save` is documented as internal).

With this every suspicion of the phase on frenchpeas is run or closed. Open: rifle (F12, T5, K15, K17, K53,
K54) and the final review.

Time: 22 and 11 minutes of the sub-agents, 40 to run again and record.

### NGA's RSM samples on frenchpeas (2026-11-29, an Opus sub-agent, run again by the Opus session)

The maintainer copied NGA's RSM samples to `/data2/smythdata/SampleRsm` (`i_6130a` to `g`, the expected values
as `.xls`, the parsed TREs), with the warning that the `.xls` files have errors: a difference from them is
suspicious, not a bug. With no MSP here, a third vote was written: `script/bug_hunt/rsm_samples_independent.py`,
a numpy evaluator that reads the RSM TREs from the NITF bytes (no geocal, no pynitf); where geocal reads the
file it agrees with geocal's inverse to 7e-7 pixel, and its TREs match NGA's parsed text byte for byte.
`rsm_samples_compare.py` now runs without MSP and with a fixed parse (it had read the partial derivative and
covariance tables as inverse rows; two of rifle's ".xls errors" were that). CSV copies of the `.xls`:
`geocal-build/bug_hunt/rifle/samplersm`.

| Case | File | Result |
|---|---|---|
| 1, 2, 3, 6, 7 | a, b, c, f, g (rational polynomial; f with RSMAPA) | forward off by up to 2.9 cm = finding 201 (the independent solve matches the `.xls` to 4e-6 m); inverse within 0.65 pixel = `.xls` errors (below); RSMAPA applied right (9e-7 pixel); the jacobian matches numeric partials to 1e-7 |
| 4 | d (grid x 3) | damaged file (`k92`); padded, **208** |
| 5 | e (RP plus grid x 3) | can't be read: 202 and **207**; padded, within 0.011 pixel |

`.xls` errors the maintainer can take as settled (`k93`): every inverse table's ground points were computed from
rounded image points (each maps to an integer pixel within 2e-7 with both evaluators; the `.xls` lists the
unrounded value, up to 0.5 away: rifle's 0.1 to 0.73 pixel); case 1's two inverse rows with heights 35 and -10
written as 350 and -100; a decimal latitude copied from the next row (case 1) or with a digit doubled (cases 2
to 4, 459 m); a decimal longitude 186 m off (case 3); DMS longitudes not decremented east of -117 (93 km); case
4's forward table in geodetic radians for rectangular TREs. For rifle with MSP (fix plan 2 §16): MSP's inverse at
the `.xls` ground points should be integers; MSP's interpolation of the case 5 and padded case 4 grids (4 point
cubic?); MSP's extrapolation at (10239, 9215).

## 4. Notes for later steps

* **A new check for F5, from finding 1: an object against its parent's lifetime.** For every object the factory
  gets from a property or method of another, drop the parent, collect garbage, and use the object
  (`factory.instances(name, drop_root=True)`). 105 classes have an object reached that way today. The same
  for an object built from another (finding 2): construct it from a temporary. Run it in the sanitizer
  build, where a use after free is reported at once.
* **Python subclasses, from finding 24.** No probe of this plan makes a python subclass, so the trampolines
  were tested only by the unit tests. For F3 or F4: for every class with a trampoline, a python subclass that
  overrides nothing beyond what is pure, with every method and property read from python and through a C++
  holder; then one that overrides each virtual. `check_binding_names.py` (`cxx_python_rules/nanobind/`) covers
  the name bound twice; run it with the other checks.
* **A sweep for F3, from findings 1 and 2: every class with a reference member.** 25 members in `lib/` are C++
  references (`grep -rnE '^\s+(const\s+)?[A-Za-z_:<>, ]+&\s+[a-z_0-9]+;' lib`). Most are local helper objects
  that don't outlive a call. To check: `IbisColumn` (`ibis_file.h:55`, a reference to its `IbisFile`),
  `AutoDerivativeRef` (`auto_derivative.h:162`), `ThreadPool`'s helper (`geocal_thread_pool.h:131`). Then the
  same question for raw pointer members.
* **F1 starts with the typed probe in the sanitizer build with the new factory** (about an hour with 8
  processes), since about 110 classes get their methods probed there for the first time.
* **The table gives one object per class.** F4 needs the modes: `BUILD` in `factory.py` has the first few
  (coordinates at the pole and the date line, a leap second, images of other shapes); extend it per interface.
* **Objects must be the same in both versions for F5.** The index of each version lists where a class's objects
  come from; use the entries both have (the archive ones, and the table entries that didn't change since
  `swig-final`).
* **Maintainer, 2026-11-29: archives are trusted input.** The XML and binary archives (and pickles, shelves)
  are written and read inside the project; nobody outside supplies them. So findings 76, 78 and 81 (a damaged
  archive ends the process, values in it aren't checked, a count in it is believed) are recorded and not
  chased, as decision 5 does for old C with I: no checks go into `load` for them. A fix plan may still take the
  cheap ones (the file cut short, which a failed copy can produce). Damaged files that do come from outside
  (VICAR, NITF TREs, GDAL formats, kernels) are not covered by this.
* **Maintainer, 2026-11-29: no process wide `VRT_NUM_THREADS=1`** (it would slow VRT reads of formats that are
  thread safe, in derived classes of other repositories too). What is known for the fix plan: GDAL's VRT
  worker threads call the plugin directly, so no lock in geocal is on that path; the plugin's own lock (1.14,
  `VicarFile::rtl_mutex()`) is what makes the VRT read right. geocal's direct RTL calls hold another lock
  (`serial_io_mutex()`, `raster_multifile.h:125`), so a geocal thread in the RTL and a GDAL worker in the
  plugin are not kept apart; one lock both use would have to live in the VICAR RTL library (a small
  addition, not a thread safe RTL). The tier A thread watch (F14 T2) shows the in-process case exists: a
  `GdalRasterImage` read of a mosaic VRT over VICAR tiles starts 3 GDAL worker threads.
  **Decided the same day: plugin >= 1.14, enforced, is enough for now.** Where it is enforced (checked
  2026-11-29): the pixi envs (`env/osx` since today) and the 2.x conda recipe (`afids-conda-package/geocal-2/
  recipe.yaml`, host and run). **Not in the 1.x recipe** (`afids-conda-package/geocal/recipe.yaml` names the
  plugin with no version), and the 1.28 env on frenchpeas has plugin 1.13 with GDAL 3.11.4, where tier A's
  mosaic read crashes (the F14 record). For the fix plan: the same requirement in the 1.x recipe, and perhaps a version item in the plugin's driver metadata so geocal can refuse an older one (it
  reports none today). The scoped `VRT_NUM_THREADS=1` in `create_subset_file` stays. **For later, not now:** one
  lock in the VICAR RTL that the plugin and geocal both take, which would close the two locks gap above.
