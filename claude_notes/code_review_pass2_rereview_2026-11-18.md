# Code review, pass 2: the re-review (2026-11-18)

The re-review that `cpp_modernization_and_library_plan.md` §5 "Review passes" item 2 asks for, after the fixes
of review pass 2 (`code_review_pass2_2026-11-18.md`, called "pass 2" here; its §8 says what the fixes did) and
the merge of rifle's Phase 6 run. Tree at `768977cb7` (`develop_2_0`), frenchpeas, the installed `build-pixi`
and the sanitizer build `build-asan`. Written by the session that wrote pass 2, which did not write the code or
the fixes.

**Status: review and fix plan only.** Nothing in `lib/`, `python/` or `cxx_python_rules/` was changed. The
decisions of §7.1 were accepted on 2026-11-19. The fixes (§7.3) are for the session that owns the plan.

## 1. Summary

**Part (a), the pass 2 fixes: all hold.** Every confirmed finding of pass 2 was rerun (its snippets under 2.0
and 1.28, its probe over all 357 classes, its tests): each is fixed and each has a test, with the gaps of §3.

**Part (b), a second look: one serious regression, three small ones, and a list of old defects.**

* **Writing a `float32` array to a float image truncates it to integers, with no error** (§4.1; 1.28 wrote
  the values). The same for a list of floats, and for any float array that isn't exactly `float64` and
  contiguous. This is a regression of Phase 6, it loses data silently, and `float32` is the usual type of a
  float image. It is pass 2's §3.18 (decision 3, "leave") meeting an overloaded function, which pass 2 did not
  test.
* **Three smaller regressions** (§4.2–4.4):
  * A python subclass of `IgcCollection` or `OrbitCorrection` can't be constructed. `CalcRasterMultiBand`
    was missed by pass 2's §3.5 fix.
  * No bound object can be weakly referenced.
  * 30 classes lost the ability to take new attributes.
* **Two things the fixes left** (§4.5, §4.6): the star import still exports modules, two of them (`stat`,
  `itertools`) added by the pass 2 fixes themselves; and three of the fixes have no test.
* **Old defects, the same in 1.28** (§5): a new probe that gives each function arguments of the right types,
  run under the address sanitizer, found about 30 places where an index, an array size or a count is used unchecked.
  From python each reads or writes outside an array, or crashes. The ones a user can meet with ordinary code:
  * `Rpc.image_coordinate` and `MapInfo.index_to_coordinate` given arrays of different lengths read past the
    shorter one and return numbers.
  * `Rsm.mapping_matrix(..., Ignore_igc_error_in_fit=True)` crashes where it should say that the RSM has no
    adjustable parameters.
  * `MeasuredTimeTable.time_list(-1)` reads before the list: a typing error in the range check.

Nothing was found wrong in rifle's commits.

## 2. What was done, and what was not

**Done:**

* **Part (a):**
  * Read the diff `a058add74..768977cb7` of `lib/`, `cxx_python_rules/` and `python/` in full (82 files, about
    1,500 lines).
  * Ran pass 2's 44 snippets under 2.0 and 1.28 again (`cmp.py`), its degenerate-argument probe over all 357
    classes, `review_pass2_test.py` and the two new bintests (39 passed), and pass 2's §7.4 checks.
* **Part (b), each a thing pass 2 listed as not done or did not think of:**
  * **Real objects in the old probe.** Pass 2's probe (and R7's) called methods on the default constructed
    object when the class had one, so a class with both a default constructor and a golden archive was never
    probed in a real state. Rerun with the golden or factory object for 176 classes, and again after `close()`
    for the 7 classes that have one. No crash.
  * **A typed probe** (§5): each constructor, static function, method and property setter called with
    arguments of the types in its nanobind signature, then with one argument at a time made degenerate. All
    357 classes, 159 of them with a real object, about 14,000 calls. Run twice: in `build-pixi` with integers up
    to 2³¹, and in the sanitizer build with small integers (the sanitizer reports reads and writes outside an
    array that don't crash).
  * **Python semantics compared with 1.28 for every class that has an object** (185): `hash`, `==`, a new
    attribute, `weakref`, `copy`, `deepcopy`, `bool`, subclassing; and for every array property whether the
    returned array is a view or a copy and whether it is writable.
  * **Argument conversion compared with 1.28:** numpy scalars, lists, tuples, generators and arrays of other
    types for `int`, `float`, `bool`, `str`, sequence and array parameters; and every overload set whose
    overloads differ only in array type or in `int` against `float`.
  * **All nine trampoline classes** constructed directly and through a python subclass, under both versions;
    overrides that call `super()`, return the wrong type, raise, or are missing.
  * `rifle`'s commits (`lib/Mspi/air_mspi_l1b1.cc`, `phase6_rifle_results.md`) read.

**Not done:**

* `lib/Msp/msp_nb.cc` (pass 2's §3.15): the second rifle run has not arrived.
* The typed probe covers what its values reach. It uses one "ordinary" value for each type, so a function that
  needs consistent arguments (an index inside the image, arrays of matching size) is mostly probed in its error
  paths. 198 classes have no real object and were probed through constructors and static functions only.
* `stub_postprocess.py` was skimmed, `doxy2nanobind.py`, `i_to_nanobind.py`, `configure.ac`, `ac_nanobind.m4`
  and `python.am` were not read (as in pass 2).
* Nothing on rifle.

The probes, their output and the comparison snippets are in `/data2/smythdata/geocal-build/review3/` (not in
the repository): `probes/typed_one.py` and `typed_drv.py` (the typed probe; `typed_asan.txt`,
`typed_plain_partial.txt`, `typed_plain_rest.txt` are its results, `tza/*.err` the sanitizer reports),
`fuzz_real.py`, `misc_one.py`, `alias2.py`, `t1.txt` to `t10.txt` (snippets for `cmp.py`), `py.sh` and
`asan.sh` (run python in `build-pixi`, and with the sanitizer build's library).

## 3. Part (a): the pass 2 findings

"Rerun" is the result of pass 2's own lines today, under 2.0.

| Pass 2 | Fix | Rerun | Test |
|---|---|---|---|
| §3.1 returned array keeps the file open | `to_numpy` keeps `self` only when blitz has no memory block for the array | 10000 of 10000 pixels on disk; `getrefcount` unchanged by `read` | `test_returned_copy_*`, `test_returned_view_keeps_object_alive` |
| §3.2 NaN gives zero coefficients | `lsq_solve` throws for non-finite input, and checks `svd.info()` | `RuntimeError` | python and C++ |
| §3.3 empty fit crashes | `lsq_solve` throws for no rows or no columns | `RuntimeError`, three calls | python and C++ |
| §3.4 null masks | the two setters store an empty mask | prints; mask is not `None` | 4 cases |
| §3.5 abstract bases | `abstract_init` | `TypeError` for the four | 8 cases. **Not complete: §4.2** |
| §3.6 `image_coordinate_with_status` override | written by hand | `(5, 6) True`; also right when the override calls `super()` | 1 |
| §3.7 default state | checks | `RuntimeError` in each row | 5 groups |
| §3.8 empty lists | checks | `RuntimeError` | 4 |
| §3.9 `data_array` | empty collection and missing ground location handled | array of shape (0, 5) | 1 |
| §3.10 missing imports | imports; mypy over `bin/` | both options run | 2 bintests |
| §3.11 `.json` write | temporary file and rename | 23 bytes before and after | 2 |
| §3.12 `Exception`, modules | `GeoCalException`; seven names removed | `except Exception` works | 2. **Not complete: §4.5** |
| §3.14 `bad_cast` | pointer cast and `Exception` | read | **none: §4.6** |
| §3.17 | deleted | read | |
| R7 `GdalBase` after `close`, `CalcRaster` empty read | checks | clean, also with every method called after `close()` | 2 |

The full probe: 356 of 357 classes clean; the one left is `unchecked_read_double`, as decided.

The fixes read correctly. Notes, none a defect:

* `lsq_solve` now also throws for a NaN in the right hand side (pass 2 said that case still gave NaN, which was
  acceptable). It is in the release notes as "non-finite input".
* `MeasuredTimeTable` now needs two times, where one was accepted before (and then failed in use).
* `OrbitQuaternionList::initialize` throws for no points. Its callers in `ArgusOrbit` and `PosExportOrbit`
  now get that exception for an empty file instead of undefined behavior.

## 4. New findings

"2.0 / 1.28" is the same lines under each.

### 4.1 A float array that isn't exactly `float64` is truncated to integers when written to an image (confirmed; data lost, no error; regression)

```python
m = MemoryRasterImageFloat(1, 2)
m.write(0, 0, np.array([[1.5, 2.5]], dtype=np.float32))
m.read_double(0, 0, 1, 2)        # 2.0: [[1. 2.]]    1.28: [[1.5 2.5]]
```

The same for `GdalRasterImage` with a `Float32` file, and for these arguments:

| Argument | 2.0 | 1.28 |
|---|---|---|
| `float32` array | 1, 2 | 1.5, 2.5 |
| list `[[1.5, 2.5]]` | 1, 2 | 1.5, 2.5 |
| `float16`, `longdouble`, big-endian `float64` | 1, 2 | 1.5, 2.5 |
| `float64` with a negative stride (`a[:, ::-1]`) | truncated | right |
| `float64`, contiguous or a positive-stride slice | right | right |

`RasterImage.write` and `MemoryRasterImageFloat.write` have three overloads, bound in this order: a scalar
`int`, `blitz::Array<int, 2>`, `blitz::Array<double, 2>` (`raster_image_nb.cc:86`). nanobind tries all
overloads without conversion, then all with conversion. An array that is exactly `float64` matches the third
in the first round. Anything else matches nothing in the first round, and in the second the `int` overload
comes first and the caster converts to `int` with `numpy.asarray(src, dtype=int)`, which truncates.

Pass 2's §3.18 found the unchecked conversion and decision 3 left it "the same as 1.x". For a function with
one overload that is true. For this overload set it is not: 1.28 chose the `double` overload. The rules
library README now says the conversion is "as the SWIG typemaps did", which is wrong for this case.

A scan of every binding found no other overload set that differs only in array element type, and four that
differ in `int` against `float` (`GeotiffFile.set_key`, `MapInfo.subset`, `VicarArgument.write_out`,
`VicarFile.label_set`), which behave correctly (an `int` parameter refuses a `float` and a `numpy.float32`).

**`RasterImageMultiBand.write` (old, found by the other session on 2026-11-19, reproduced here).** The C++
class has an `Array<int, 3>` and an `Array<double, 3>` overload (`raster_image_multi_band.h:40,:41`), and only
the `int` one is bound (`raster_image_multi_band_nb.cc:24`). So every float array is truncated, an exact
`float64` one too:

```python
mb = RasterImageMultiBandVariable()
mb.add_raster_image(MemoryRasterImageFloat(2, 2)); mb.add_raster_image(MemoryRasterImageFloat(2, 2))
mb.write(0, 0, np.full((2, 2, 2), 1.5))
mb.raster_image(0).read_double(0, 0, 2, 2)     # 2.0: all 1.0
```

1.28's `raster_image_multi_band.i` had only the `int` overload as well, so this is not a regression. The scan
above looked at overload sets that are bound, so it could not find an overload that is missing. With the
caster change below and without this binding, the call would raise `TypeError` instead of truncating, so the
two belong in the same step.

**Fix** (decision 1): three parts.

* Bind the `double` overload of `RasterImageMultiBand.write`, before the `int` one.

* In the caster's converting pass, refuse a conversion from a floating point or complex array (or list) to an
  integer or `bool` array, so the `int` overload doesn't match and the `double` one does. A function with only
  an integer array parameter then raises `TypeError` for a float array, where 1.x truncated. About 18 bound
  parameters are integer or `bool` arrays.
* Bind the `double` overload of `write` before the `int` one in the two files anyway, and say in the rules
  library README that overload order decides when no overload matches exactly.

### 4.2 Python subclasses of three director classes can't be constructed, and one abstract base still can (confirmed; regression)

| | 2.0 | 1.28 |
|---|---|---|
| `class S(IgcCollection)`, `S()` | `TypeError: no constructor defined!` | constructs |
| `class S(OrbitCorrection)`, `S()` | `TypeError: no constructor defined!` | constructs |
| `class S(CalcRasterMultiBand)`, `S()` (no arguments) | `TypeError` | constructs |
| `CalcRasterMultiBand(MemoryRasterImage(3, 3), 2, 4, 4, 4)` | constructs; `read_double` then fails in the trampoline | `RuntimeError` (abstract) |

`IgcCollection` and `OrbitCorrection` have a trampoline and director serialization but no `__init__` binding,
so the trampoline can never be used. `CalcRasterMultiBand` has three `nb::init` and no default one; they were
not changed to `abstract_init` in pass 2's §3.5 fix (pass 2 only tried it without arguments). No python class in
geocal or ECOSTRESS subclasses the first two; `DemGenerateMB` subclasses the third with arguments, and works.
`RsmIndirectCovariance` has no constructor in 1.28 either. `WithParameter()` constructs in both, and is not
abstract.

**Fix:** `abstract_init<>` for `IgcCollection` and `OrbitCorrection`; `abstract_init` for all of
`CalcRasterMultiBand`'s constructors and its default one. Add them to `ABSTRACT_BASES` in
`review_pass2_test.py`.

### 4.3 No bound object can be weakly referenced (confirmed; regression)

`weakref.ref(Time.time_j2000(0))` raises `TypeError` for all 177 classes tried; in 1.28 it works for all.
nanobind needs `nb::is_weak_referenceable()` on a class. geocal's own python doesn't take weak references of
bound objects (`shape_file.py` does, of python objects). A cache or an observer list in user code would.

**Fix** (decision 2): add it wherever `nb::dynamic_attr()` is given (those objects already carry a dictionary
pointer, so the cost is one more pointer), or record it in `phase6_intended_changes.md` and the release notes.

### 4.4 30 classes don't take new attributes (confirmed; regression)

`phase6_intended_changes.md` says python code can set new attributes on a bound object "as with SWIG:
`nb::dynamic_attr()` on each class without a nanobind base". These don't have it (`AttributeError`; 1.28
accepts): `AutoDerivativeDouble`, the 10 look vector classes (`ScLookVector`, `CartesianFixedLookVector`,
`DcsLookVector`, `LnLookVector`, `CartesianInertialLookVector` and their `WithDerivative` forms), the 4
observer classes (`ObserverCamera`, ...), `TiePointVector` and 14 `Vector_*` classes.

**Fix:** add `nb::dynamic_attr()` to them, or correct the note to say which classes are left out. The check is
`misc_one.py` in the probes (one line per class).

### 4.5 The star import still exports modules, two of them new (confirmed)

`from geocal import *` gives these names that are modules, not counting geocal's own:

* 2.0 now: `itertools`, `jsonpickle`, `matplotlib`, `np`, `scipy`, `stat`.
* 1.28: `glob`, `math`, `matplotlib`, `np`, `os`, `re`, `scipy`, `subprocess`, `tempfile`, `typing`, `weakref`.

The fix for §3.12 removes seven names by a fixed list (`python/geocal/__init__.py`), and the fix for §3.11 in
the same series added `import itertools` and `import stat` to `cxx_shelve.py`, which the star import now
exports. `stat` is a common variable name. The test checks the same fixed list, so it passes. Also exported
and not geocal's: `Any`, `Path`, `annotations`, `mname`.

**Fix** (decision 3): remove every name that is a standard library module (`sys.stdlib_module_names`), and
`jsonpickle`, `Any`, `Path`, `annotations`, `mname`, by test rather than by list; change the test to match.
Leave `np`, `scipy` and `matplotlib`, which 1.28 exported and scripts may use, for pass 3.

### 4.6 Three fixes without a test, and a helper without documentation

* §3.14: `RsmGrid::fit` with a z range and a converter that isn't a `LocalRcConverter` (the new `Exception`).
* R4: `OrbitQuaternionList` with a null point; the `naif_code` setters of the four default RSM parameter and
  covariance classes (the getters are tested).
* `abstract_init` is not in the table of `cxx_python_rules/nanobind/README.md`.

### 4.7 Smaller things

* **Classes with `==` by value and `hash` by identity:** `AutoDerivativeDouble`, `Quaternion_double`,
  `TimeWithDerivative`, and the `Vector_*` classes. Two equal objects have different hashes, so they are two
  keys in a dictionary. `Time` is right (its hash is by value). In 1.28 `AutoDerivativeDouble` was unhashable.
  Fix: `__hash__ = None` for these (they are mutable), in the binding.
* **`ecr.position[0] = 5` does nothing, without an error.** A `std::array` property returns a new writable
  array each time (15 properties: `position` of the coordinate classes, `look_vector` of the look vectors). In
  1.28 the array was read only and the line raised `ValueError`. Fix: return these read only (`std_array.h`).
* **An override that returns the wrong type raises `TypeError: std::bad_cast`**, with no function name
  (for example `image_coordinate_with_status` returning an `ImageCoordinate` alone). Fix: catch
  `nb::cast_error` in the override macros and name the override. Skeleton first.
* **ECOSTRESS's python still calls `Vector_Time.push_back`** (`python/ecostress/misc.py`, 4 places, branch
  `geocal_2.0`). The removal is intended and in the release notes; this is one for the downstream list (§5
  "After this plan").
* `copy.copy` fails for the 26 classes that can't be pickled (`GdalBase`, the observers, most `Vector_*`); in
  1.28 it returned a second proxy of the same object. Not worth a change; noted.

## 5. The typed probe: old defects

All of these behave the same in 1.28 (checked for one call per row, `t7.txt` and `t9.txt`), except the two rows
marked new. "Sanitizer" is what the address and undefined behavior sanitizers report; in an ordinary build most
of them return a number or an object and say nothing, and the rest crash.

**Array sizes not checked:**

| Call | Sanitizer | In an ordinary build |
|---|---|---|
| `Rpc.image_coordinate(lat, lon, height)`, arrays of rank 1, 2 or 3 with different shapes | read outside the shorter array (`geocal_rpc.cc`, a blitz expression) | returns numbers; crashes for an empty array |
| `MapInfo.index_to_coordinate(x, y)`, `MapInfo.coordinate_to_index(x, y, ...)`, different shapes | the same | returns numbers |
| `RsmRationalPolynomial.fit_data(Data, ...)` with an array that doesn't have five columns, and through it `Rsm.fit_data`, `RsmMultiSection.fit_section` and `fit_start` | `rsm_rational_polynomial.cc:417`, `:423` | `RuntimeError` later, or a fit of garbage |
| `Rsm.compare_data(Data)`, `Rsm.compare_data_dist(Data)` with an array that doesn't have five columns | `rsm.cc:820`, `:846` | returns numbers |
| `CameraRadialDistortionAndTransform`: the setters of `ccd_cen`, `ccd_off`, `t_m`, `t_off`, `tinv_m`, `tinv_off` with the wrong size (**new in 2.0**: 1.28 has no setters) | read outside the argument | sets garbage |
| `Fftw2dForward` and `Fftw2dBackward`: the setters of `data_in`, `data_out` with an array smaller than the buffer (**new in 2.0**) | read outside the argument | sets garbage |
| `AirMspiNavData(Raw_data, ...)` with fewer values than it reads | `air_mspi_orbit.cc:56`, `:59` | garbage |
| `MemoryRasterImageFloat(-1, 1, 1.0)` | write outside the array | crash (`MemoryRasterImage` checks) |

**Indexes not checked:**

| Call | Sanitizer | In an ordinary build |
|---|---|---|
| `ArrayAd_double_N.read(i, ...)`, `.write(i, ..., v)` with an index outside the array (`array_ad_nb.cc:99`, `:104` and the same for rank 2 to 4) | read or **write** outside the array | returns garbage; the write corrupts memory |
| `MeasuredTimeTable.time_list(-1)` | abort | returns a time. `time_table.h:310` is `range_check(i, i, size_time_list())`: the lower bound is `i` itself, it should be 0 |
| `MemoryDem.elevation(y, x)` outside the array (`memory_dem.h:34`) | read outside | garbage or crash |
| `GdalDem.elevation(-1, 1)` (`DemTiledFile::elevation`, `tiled_file.h:586`) | read outside | returns a number (a large index raises `RuntimeError`) |
| `cf_look_vector_arr(ln_start, smp_start, ...)` with a sample outside the camera (`IpiImageGroundConnection`, `GroundMspiIgc`) | read outside (`QuaternionOrbitData::cf_look_vector`) | returns an array; crashes for a large value |
| `MemoryRasterImageFloat.write(2147483647, 1, a)` | (plain run) | crash: `Lstart + A.rows() > number_line()` overflows `int` (`memory_raster_image_float.cc:52`, `:74`) |

**Counts and steps not checked:**

| Call | Result |
|---|---|
| `Rsm.mapping_matrix(igc, h0, h1, nl, ns, nh, Ignore_igc_error_in_fit=True)` when the RSM has no adjustable parameter, or the Igc no parameter, or every point fails | crash. The two exceptions that explain it ("Need to have a nonempty jacobian ... Did you forget and rsm_adjustable_parameter?") are thrown inside the `try` whose `catch(...)` ignores errors, and then `igc_jacv[0]` is read from an empty vector (`rsm.cc:985`). With `False` the exception is reported |
| `Rsm.mapping_matrix` with a count of 0 or less | crash (the same empty vector) |
| `Rpc.generate_rpc(igc, h0, h1, Nln, Nsmp, ...)` with `Nln` or `Nsmp` 0 | division by zero, crash (`geocal_rpc.cc:90`, `:91`) |
| `IgcRayCaster(igc, Number_line_framelet=0, ...)` | division by zero, crash (`igc_ray_caster.cc:100`) |
| `IgcRayCaster(..., Resolution=0.0, ...)` | signed overflow in an array size; `MemoryError` or a crash |
| `RsmMultiSection(1, 1, 1, -1, rsm)` | crash |
| `ConstantSpacingFrameletTimeTable(t0, t1, 1, 0.0)` | signed overflow (`time_table.cc:193`) before the `RuntimeError` |
| `LocalRectangularCoordinate(LocalRcParameter(), Ecr(1, 2, 3))` | null `cf_prototype` (`local_rectangular_coordinate.h:77`): R4 added the check for a null parameter, not for a default constructed one |
| `a.reference(a)` for an `ArrayAd` | use after free (blitz's `reference` of itself; `array_ad.h:393`) |

**VICAR:**

| Call | Result |
|---|---|
| A file name of 3000 characters to `VicarFile`, `VicarRasterImage`, `VicarDem`, `IbisFile`, `DatumGeoid96`, `MaterialDetect` | the process aborts inside the VICAR library (300 characters gives `RuntimeError`) |
| `VicarArgument(['x', 'y'])` | the process exits with status 1 (VICAR's `zvzinit` exits) |

**Slow rather than wrong:** `RsmGrid.fit` with a height of `inf` or 1e300 did not return in 90 seconds.

**Not defects:** a negative or huge size that ends in `MemoryError` (`AttCsattb` and `PosCsephb` with an empty
orbit, `cf_look_vector_arr` with a negative count, `Fftw2dForward(2147483647, 1)`): the sanitizer build reports
the allocation, an ordinary build raises.

## 6. Checked and found right

* The keep-alive test of §3.1 (`blitz_array.h`): an array with a blitz memory block needs no parent, also
  when it is a slice or a member the object later resizes; `neverDeleteData` arrays (FFTW, the memory map,
  `std::array` members) have no block and keep the parent. Every element type the library returns is in the
  list `BlockMember` covers.
* `abstract_init`: a subclass of a subclass constructs; `Camera.__new__(Camera)` gives an object nanobind
  refuses to use; pickling a python subclass (with a mask set to `None` first) round trips.
* A python override: one that calls `super()` runs once and gets the C++ result; a python exception keeps its
  type through C++; a missing pure virtual says which one.
* Array properties: of 97 compared, none changed from a copy to a view or the reverse, except the six
  `CameraRadialDistortionAndTransform` ones that are new.
* Scalars and sequences: 2.0 accepts everything 1.28 did, and more (numpy integers for `int`, `float32` for
  `float`, tuples and generators for a `Vector_Time`). `bool` refuses `numpy.bool_` in both.
* Enums compare, hash, index and format as integers, as in 1.28.
* `TiePointCollection` and `Vector_Time`: negative indexes, slices, iteration, `in`, `insert`, `extend` as a
  list; an index outside raises `IndexError`.
* `Time`: equal times have equal hashes; arithmetic and comparison with numpy scalars work.
* `_write_replacing` (`cxx_shelve.py`) follows the rules of the C++ archive write it names.
* `make mypy` covers all 46 python programs of `bin/` (the other 17 files there are `.pdf` files and `bin.am`).
* The probes changed nothing in `unit_test_data` or in ECOSTRESS (`git status` clean in both).
* rifle's `air_mspi_l1b1.cc` changes: casts and a `Fname` used after a move, no behavior change.

## 7. Fix plan (proposed)

### 7.1 Decisions for the maintainer

**Decided 2026-11-19: the maintainer accepted the recommendation in every row**, and asked for the fix plan
(§7.3) to go ahead (the Opus session).

| # | Decision | Recommendation |
|---|---|---|
| 1 | §4.1: refuse float → integer array conversion in the caster (this revisits pass 2's decision 3), or only reorder the two `write` overloads | **Both.** The reorder alone fixes `write`, but the next overload set bound in the other order has the bug again, and a float array silently truncated is never what the caller meant. Keep the other conversions (integer widths, integer → float, lists, `bool`) as they are |
| 2 | §4.3: weak references | **Add `nb::is_weak_referenceable()`** with `nb::dynamic_attr()`. One pointer per object, and it keeps "as with SWIG" true |
| 3 | §4.5: what the star import exports | **Remove standard library modules and the stray names by test, now; leave `np`, `scipy`, `matplotlib` for pass 3** |
| 4 | §5: which of the old defects to fix in 2.0 | **All but the VICAR ones**: each is a size or range check of one to three lines. For VICAR, check the file name length in geocal before the VICAR call if that is one or two places, otherwise leave it; leave `VicarArgument`'s exit |
| 5 | §5: backport to `maintain_1.28` | **Three**: the `time_list` range check (a typing error), the `Rpc.image_coordinate` and `MapInfo` size checks (wrong numbers, no error), `Rsm.mapping_matrix`. The rest only if asked, as in pass 2's decision 7 |

### 7.2 Intended behavior changes

Each needs a line in `RELEASE_NOTES_2.0.md`.

* A float array (or list of floats) given for an integer array parameter raises `TypeError` (decision 1). The
  note for pass 2's decision 3 in the release notes and the README changes with it.
* `RasterImageMultiBand.write` writes a float array as it is, where 1.x and 2.0 until now truncated it to
  integers.
* `IgcCollection`, `OrbitCorrection` and `CalcRasterMultiBand` can be subclassed in python; the three raise
  `TypeError` when constructed directly.
* The calls of §5 raise `RuntimeError` (or `IndexError` for the `ArrayAd` indexes) instead of returning garbage
  or crashing.
* `ecr.position[0] = 5` raises `ValueError` (the array is read only), as in 1.28.
* `AutoDerivativeDouble`, `Quaternion_double`, `TimeWithDerivative` and the `Vector_*` classes are unhashable.

### 7.3 Steps

* **B0. Baseline.** As strict `xfail` tests (or a subprocess test for a crash), before any fix: §4.1 (the table,
  for `MemoryRasterImageFloat` and a `Float32` GDAL file, and `RasterImageMultiBand.write` of a `float64` and a
  `float32` array), §4.2 (four rows), §4.3, §4.4 (one class of each
  group), §4.5 (by test: no standard library module in the star import's names), §4.6's three, §4.7's first
  three, and one test per row of §5. The lines are in `review3/probes/t1.txt` to `t10.txt`. The size and index
  rows of §5 don't fail in an ordinary build, so each test asserts the exception; the sanitizer build's
  `installcheck` is what shows the read is gone.
* **B1. §4.1**, in `blitz_array.h` (skeleton too, §11.2 row), then the overload order and the `double` overload of
  `RasterImageMultiBand.write`. Then check for other C++ array overloads that are not bound: for each bound
  method with an integer array parameter, look in the header for a `double` overload of the same name (done by the other session
  on 2026-11-19, over every integer or `bool` `blitz::Array` parameter in the bound headers of `lib/`:
  `RasterImageMultiBand.write` is the only one; not checked again here). Run the whole python
  test suite: a test that passes a float array for an integer parameter is a place 1.x truncated, to be looked
  at, not silenced.
* **B2. §4.2, §4.3, §4.4**: the constructors, weak references, the missing `dynamic_attr`.
* **B3. §4.5, §4.6, §4.7.**
* **B4. §5.** For each row a check and an `Exception`. Group them:
  * a helper for "these arrays have the same shape" used by `Rpc`, `MapInfo` and the setters;
  * the `ArrayAd` `read`/`write` bindings check the index (the C++ `operator()` stays unchecked);
  * `Rsm::mapping_matrix`: throw the two diagnostics outside the `try`, and throw when no point was usable;
  * the rest one by one.
* **B5. Rerun the typed probe** in the sanitizer build (`typed_asan.sh`, about an hour with 8 processes, most of it `Rsm`'s slow calls)
  and the plain one: no `FAIL` except the two VICAR rows left by decision 4. Then, if the maintainer wants the
  probe kept, move `typed_one.py`, `typed_drv.py` and `factory.py` into `script/` as a manual check (it needs the
  golden archives and takes too long for `make installcheck`).
* **B6. End checks**, as for pass 2: `check_all.sh` over the builds, `make installcheck` in `build-pixi`, the
  sanitizer and clang builds, `compare_pytest.py` with only the new tests unlisted, `make mypy`,
  `RELEASE_NOTES_2.0.md`, §11.2 rows for the skeleton (§4.1, `abstract_init` if not there yet, the override
  message, the read only `std::array`), the ECOSTRESS `push_back` item in §5 "After this plan", backport
  batch 5 (decision 5).

### 7.4 Final table of checks

| Problem | Check that it is gone |
|---|---|
| §4.1 | The five rows of the table give 1.5, 2.5 for a float image; `MemoryRasterImage(1, 2).write(0, 0, np.array([[1, 2]], dtype=np.int16))` still writes 1, 2; `RasterImageMultiBand.write` of a `float64` and of a `float32` array of 1.5 to float bands reads back 1.5; a float array for an integer-only array parameter raises `TypeError` |
| §4.2 | `python cmp.py t1.txt`: the first three rows construct in 2.0; `CalcRasterMultiBand(MemoryRasterImage(3, 3), 2, 4, 4, 4)` raises `TypeError`; `DemGenerateMB`'s tests pass |
| §4.3, §4.4 | `misc_one.py` under 2.0 and 1.28: no line differs in `weak=` or `dyn=` |
| §4.5 | No name the star import gives is a module in `sys.stdlib_module_names` |
| §4.6 | The three tests exist and fail when the check is taken out (try one) |
| §5 | `typed_asan.txt` and the plain run: no `FAIL` outside decision 4's exceptions |
| All | `git grep -n xfail python/tests` shows none of B0's left |

## 8. What the fixes found (2026-11-19, the Opus session)

The decisions of §7.1 were accepted on 2026-11-19 (`0a539955`). Steps B0 to B5 are done (`ba2cdff0` to `6d4c6d94`);
B6, the end checks, is in the log. Logs and probe output: `geocal-build/rereview_fix/`.

**B0:**
* `python/tests/unit/review_pass2_rereview_test.py` started with 65 strict xfails, each checked to fail for its own
  reason, and plain tests for the three calls that already raised in an ordinary build.
* §4.6's tests of pass 2's fixes are there too, plus the C++ `rsm_grid/set_z_range_other_converter` (§3.14).
* All the marks are gone now. The file has 99 tests, all passing.

**B1 (§4.1):**
* The full test suite found one place that relied on float → int conversion: `ray_caster_project`'s scratch count.
  It was a float64 array for an `Array<int, 2>`, which was harmless because it was only a copy. It is now int32.
* B1's missing-overload check (done 2026-11-19): `RasterImageMultiBand.write` was the only integer-array method
  without its `double` overload bound.

**B2–B4 went as §7.3 says, with these differences:**
* `coordinate_to_index` takes its output arrays as arguments. So the shape check is on the two inputs; B0's test
  had given the outputs different sizes, and it was corrected.
* `Rsm.mapping_matrix` with `Ignore_igc_error_in_fit=True` now reports whichever jacobian is empty. In the test it
  is the Igc's, since `RsmImageGroundConnection` has no parameters.
* Every class without a nanobind base now has `dynamic_attr` and weak references, also the 16 `bind_vector` types.
  `misc_one.py` against 1.28: no class differs in `dyn=` or `weak=`.
* §4.5 is done by test, as decision 3 said. The names removed are exactly `itertools`, `stat`, `jsonpickle`, `Any`,
  `Path`, `annotations`, `mname`.
* VICAR (decision 4): all file and parameter names reach the VICAR library through three calls in
  `vicar_file.cc`. The library overflows a buffer and aborts at 2048 characters (2047 gives its own error), so
  `vicar_name_check` refuses 2048 and more.

**B5, the typed probe after the fixes:**
* **Correction (Phase 10 F0, 2026-11-19):** the probe's factory had a real object for only 174 classes (12 wrong
  constructor calls, and golden archives unread because of the `@GEOCAL_TEST_DATA@` token, both silent). So the
  runs below covered the methods of about half the classes. `script/bug_hunt/`'s factory replaces it; see
  `bug_hunt_findings.md`.
* **Sanitizer build, all 357 classes** (`typed_asan_all.txt`). First rerun over the 31 classes that failed, which
  found four more, now fixed:
  * `ConstantSpacingFrameletTimeTable` with a NaN time space;
  * `IgcRayCaster`'s `Resolution`: B4 had checked the intersection resolution, which the probe sets;
  * `IbisFile` created with no columns;
  * the two `VicarFile` constructors that pass a parameter name.

  The full run after that is clean except:
  * allocation size reports for huge sizes (`ArrayAd_double_4`, `AttCsattb`, `PosCsephb`, `IgcRayCaster`). An
    ordinary build raises `MemoryError` for these; they are not defects, as §5 says;
  * `VicarArgument`'s exit (decision 4);
  * the `SLOW` rows §5 lists (`RsmGrid.fit` with an infinite height).
* **Plain build** (`typed_plain_all.txt`): clean except `VicarArgument`, and `Fftw2dForward`/`Fftw2dBackward` with
  a size of 2147483647.
  * The review's own plain run had those Fftw crashes too; §5's "not defects" line had them as `MemoryError`,
    from the sanitizer run.
  * The constructors now check the sizes and `fftw_malloc`'s result. A huge size that the system does allocate
    (overcommit) still runs FFTW's planning over the whole buffer: a resource limit, left.
* **Whether to keep the probe in `script/`:** decided 2026-11-19 with Phase 10 (`bug_finding_plan.md` §7,
  decision 3): it moves to `script/bug_hunt/` as part of that phase. Until then it is in
  `geocal-build/rereview_fix/probes/`.

**Backport batch 5** (decision 5; `maintain_1.28` `4a3ba257`, not pushed):
* the `time_list` range check, the `Rpc.image_coordinate` and `MapInfo` shape checks, and `Rsm.mapping_matrix`;
* tests in `review_pass2_backport_test.py`. In 1.28, `MeasuredTimeTable` pads its time list, so that test uses
  `size_time_list` as the out-of-range index;
* 1.28 results: the C++ suite passes; python 156 passed, 79 skipped.

**For rifle** (`phase6_rifle_handoff2.md`): `msp_nb.cc`'s `Msp` class needs `dynamic_attr` and
`is_weak_referenceable` too, and the rules library changes need its build and tests.
