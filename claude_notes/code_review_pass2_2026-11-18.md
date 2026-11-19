# Code review, pass 2 (2026-11-18)

Review pass 2 of `cpp_modernization_and_library_plan.md` (§5 "Review passes"): the nanobind bindings, the rules
library, the python package and the build, and what Phases 3–5 changed in `lib/` since pass 1. Tree at
`563694a35` (`develop_2_0`), frenchpeas, the installed `build-pixi` (gcc 16.2, python 3.14.7, nanobind 3.1.0, numpy
2.5.2). Written by a session that did not write the code.

**Status: review and fix plan only; the decisions of §7.1 are taken (2026-11-18), the fixes of §7.3 are not started.**
Nothing in `lib/`, `python/` or `cxx_python_rules/` was changed. The fixes
are §7.3, for the session that owns the plan. Rifle's Phase 6 run was pending when this was written; its commits
(`lib/Msp`) were not seen.

## 1. Summary

The bindings are in good shape. The wide clang-tidy run (the static analyzer included) found no memory or logic
error in geocal's own code, in the binding files or the rules library. `None` is refused everywhere the binding
doesn't say `.none()`. No property setter keeps an alias of the caller's array. A python override that calls
`super()` runs once. The python scripts type-check against the new stubs with no wrong call.

What this pass found:

* **Three regressions against geocal 1.28 that lose or falsify data without an error** (§3.1–3.3, each
  confirmed by running the same lines under 1.28):
  * An array returned by a method now keeps the object alive (Phase 6 step 7). So `f = None` no longer closes a
    file while any earlier `f.read(...)` result is still held: **the data written is not on disk**, and the file
    stays open.
  * A least squares fit with a NaN in the matrix returns **all zero coefficients** (Phase 3; GSL gave NaN). An
    RPC or RSM fit with one bad point gives a result that looks valid.
  * A least squares fit with no rows or no columns **crashes** (Phase 3; 1.28 returned).
* **Three smaller regressions** (§3.4–3.6): printing an `ImageGroundConnection` copy with a null mask crashes;
  the abstract director bases can be constructed from python and crash in use; a python override of
  `image_coordinate_with_status` can't work.
* **Old defects the wider probe found, which crash python in 1.28 too** (§3.7–3.9): calls on objects in
  their default state (among them `change_to_geodetic` on any image without map info), three constructors
  given an empty list, one `None`.
* **Old defects in the python code** (§3.10–3.12): two scripts use `sys` and `pickle` without importing them;
  a failed `.json` shelve write empties the file that was there; `from geocal import *` replaces the builtin
  `Exception`, so `except Exception:` raises `TypeError`.
* **Six items by inspection** (§3.13–3.18), none urgent.

The probes that found most of this are a degenerate-argument run over all 357 bound classes, each in its own
process, and a harness that runs one snippet under geocal 2.0 and under 1.28 and prints how each ends. Both are
in `/data2/smythdata/geocal-build/review2/probes` (not in the repository), for the baseline step of §7.3.

## 2. What was done, and what was not

Said plainly, as in pass 1: 24,658 lines of binding files, about 3,000 lines of rules library, 81 python
modules and a 10,000 line `lib/` diff are not read line by line in one pass.

**Done:**

* **Read in full:** `cxx_python_rules/nanobind` (`cxx_python_rules_nb.h` and `.cc`, `blitz_array.h`,
  `gc_shared_ptr.h`, `type_registry.h`, `std_array.h`, `iostream.h`, `nanobind.am`), `_nanobind_support.py`,
  `python/geocal_swig/__init__.py`, `python/geocal/cxx_shelve.py`, `lib/geocal_nb_module.cc`,
  `geocal_nb_extras.h`, `lib/Msp/msp_nb.cc`, the `ImageGroundConnection` trampoline, and from the Phase 3–5
  diff `geocal_root.cc` (against the GSL version it replaced), `geocal_linear_algebra.cc`, `geocal_eigen.h`,
  `geocal_matrix.h`, `null_deleter.h`, and the SPICE long path code of `spice_helper.cc`.
* **A wide clang-tidy run, report only**, over 378 files: the 222 binding files, `geocal_nb_init.cc`, the rules
  library, and the 157 library `.cc` files changed since pass 1 (`git diff 7edb6e08 HEAD -- lib`). Pass 1's
  checks plus all of `bugprone-*` and `performance-*`, with a header filter that matches the compile database's
  paths, so headers are reported this time (§5).
* **A degenerate-argument probe of every bound class** (357), each class in its own process: every
  constructor and static function with 0 to 7 arguments, each of 18 values (`None`, 0, -1, 2³¹, `""`, `[]`,
  empty arrays, NaN, 1e300, ...); and for the 191 classes with an instance (a default constructor, or the golden
  archive of that name), every method and property the same way. A crash is rerun with that call skipped until
  the class runs clean. 86 crashing calls in 29 classes, which are §3.3 to §3.9.
* **A `None` audit:** the 173 arguments marked `.none()` listed by function (§3.4), and for 14 golden objects
  each `None`-accepting property set to `None`, then every method, property, print and pickle.
* **Each crash and each suspected regression run under geocal 1.28** (the SWIG install in
  `geocal-build-1.28/build-spice-debug`), to tell a regression from an old defect.
* **Pattern searches over the binding files**, hits read: return value policies, `keep_alive`, the GIL
  releases against the users of `ThreadPool`, `shared_from_this`, non-owning pointers, raw `new`, casts.
* **mypy over the 46 python scripts of `python/bin`** against the installed stubs (`make mypy` only covers the
  `geocal` package): no wrong call or missing attribute; 7 undefined names, which are §3.10.
* **Probes of the rules library's stated behavior:** which arrays come back writable, conversion of lists and
  other dtypes, object lifetime after a returned array, 67 property setters for aliasing, python overrides that
  call `super()`, overrides with output arguments, the uninstalled module's `RPATH` order.

**Not done:**

* **The binding files were not read**, except the `ImageGroundConnection` trampoline and the places the
  searches and crashes pointed to. They are generated, and compared name by name with the SWIG API in Phase 6;
  the 75 hand conversions were not reviewed one by one.
* **166 bound classes have no instance in the probe** (no default constructor and no golden archive under the
  class's own name), so only their constructors and static functions were probed. The archives with mangled
  names (`HdfOrbit_Eci_TimeJ2000Creator_`, ...) were not used.
* `i_to_nanobind.py` (2,131 lines), `stub_postprocess.py` and `doxy2nanobind.py` were not read. The first is no
  longer run in geocal (no `.i` file is left).
* The rest of the Phase 4 and Phase 5 diff (`std::optional`, `std::array`, the pointer conversion: about 560
  files) was covered by the clang-tidy run and the searches, not read. 19 `std::optional` uses; no
  `shared_from_this()` call in geocal's own code.
* The numerical results of the Eigen solvers were not compared with GSL beyond the cases in §3.2 and §3.3
  (Phase 3 compared them on the tests' data).
* Nothing on rifle: MSP (`msp_nb.cc` was read, not built or run), ISIS, AirMSPI, the JPL data.
* No sanitizer run of the probes. The crashes are reported as segmentation faults; the faulting line was found
  by reading, for the ones where §3 names it.
* `configure.ac`, `ac_nanobind.m4`, `python.am` and `script/` were not read, apart from `nanobind.am`,
  `geocal_nb.am` and `run_clang_tidy.sh`.

## 3. Bugs and defects

"Confirmed" means a small program showed it. "2.0 / 1.28" is the result of the same lines under each.

### 3.1 Holding an array a method returned stops `f = None` from closing the file (confirmed; data not on disk; regression)

```python
f = GdalRasterImage("x.img", "ENVI", 100, 100, 1, GdalRasterImage.Int16)
d = f.read(0, 0, 1, 1)                 # any array from any method of f
f.write(0, 0, np.full((100, 100), 7, dtype=np.int32))
f = None                               # the usual way to close and flush
np.fromfile("x.img", dtype=np.int16)   # 2.0: 0 of 10000 pixels written.  1.28: 10000
```

Phase 6 step 7 made every array returned by a method keep `self` alive (`blitz_array.h`, `to_numpy` with
`list->self()`), because a view of memory the object frees itself (FFTW buffers, `MemoryMapArray`,
`RsmLowOrderPolynomial`) read freed memory once the object was gone. That fix is right for those three, but it
applies to every returned array, including a fresh copy such as `read()`'s result, which doesn't need the object.
So the object, its tile cache and its open file live as long as the smallest array read from it
(`sys.getrefcount(f)` goes from 2 to 3 on each call; the file descriptor stays open until the array is deleted).
`python/geocal` and `python/bin` have 71 `x = None` lines, some of them documented as "force close/flush"
(`misc.py:252`).

**Fix:** keep `self` alive only when the returned array doesn't own its memory, which is the case step 7 was
about. Blitz knows: an array made with `neverDeleteData` (or by the rules library's `to_blitz` with an owner)
has a block that doesn't free the data; an array blitz allocated is safe once the capsule holds a copy of the
`blitz::Array`. `blitz_mdspan.h` already reaches the block member (`detail::BlockMember`). If that test turns
out not to be reliable, the fallback is to pin `self` only for returns by reference (`T&`, `const T&`), and bind
the three known classes' accessors with an explicit `nb::keep_alive<0, 1>()`.

### 3.2 A least squares fit with a NaN in the matrix returns zeros (confirmed; wrong data, no error; regression)

```python
r = RsmLowOrderPolynomial()
x2 = x.copy(); x2[3] = np.nan
r.fit_data(ln, smp, x2, y, z)
r.parameter_line        # 2.0: [0. 0. 0. 0. 0. 0. 0. 0. 0. 0.]   1.28: [nan nan ...]
```

`lsq_solve` (`geocal_linear_algebra.cc`) runs Eigen's `JacobiSVD`, which stops on non-finite input and reports
it in `info()`; `solve` then returns zeros, and `lsq_solve` doesn't look at `info()`. GSL propagated the NaN,
which the callers (or the user) could see. The same in C++: `linear_least_squares` of a 4 × 2 matrix with one
NaN returns `[0 0]`. Callers: `Rpc::fit_all` and `Rpc::fit` (`geocal_rpc.cc:442`, `:890`),
`RsmRationalPolynomial`, `RsmLowOrderPolynomial`, `QuadraticGeometricModel`. A NaN in the right hand side still
gives NaN (checked).

**Fix:** after the decomposition, `if(svd.info() != Eigen::Success) throw Exception(...)` naming the non-finite
input (decision 2: an exception rather than NaN).

### 3.3 A least squares fit with no rows or no columns crashes (confirmed; regression)

`Rpc().fit_all([], [], [], [], [])`, `RsmLowOrderPolynomial().fit_data([], [], [], [], [])` and
`RsmRationalPolynomial.fit_data` with empty lists end in a segmentation fault in 2.0; in 1.28 they return. In
C++, `linear_least_squares` of a 0 × 3 or a 3 × 0 matrix crashes (`lsq.cc` in the probes). `invert` of a 0 × 0
matrix returns an empty matrix, and of a matrix with a NaN returns NaN: both acceptable.

**Fix:** `linear_least_squares` throws for an empty matrix (both forms), before Eigen sees it.

### 3.4 `None` for an image mask or ground mask is accepted, and the code assumes there is one (confirmed for print; regression for one class)

```python
o = read_shelve(".../golden/cxx/ScaleImageGroundConnection.xml")
o.image_mask = None
str(o)                                # 2.0: crash.   1.28: prints
```

and the same with `ground_mask`, and for `ImageGroundConnectionCopy` (which crashes in 1.28 too).
`ImageGroundConnectionCopy::print` (`image_ground_connection.cc:526`, `:529`) dereferences both masks; it checks
`image()` and `image_multi_band()` just above.

The wider point: of the 173 `.none()` arguments, about 60 are `image_mask` and `ground_mask` setters and
constructor arguments. The constructors replace a null mask by an empty `CombinedImageMask`; **the setters store
the null** (`image_ground_connection.h:237`, `:250`). The users don't check: `igc_map_projected.cc` (12 places),
`geocal_rpc.cc:94`, `igc_image_to_image_match.cc:11`, `:29`. One read through `IgcMapProjected` with a null
image mask did not crash (that path didn't reach the mask), so the crash is confirmed for print only and by
inspection for the others.

**Fix:** the two setters of `ImageGroundConnection` do what `initialize` does with a null mask (an empty
`CombinedImageMask` / `CombinedGroundMask`), so the masks are never null and `None` keeps meaning "no mask".
Then `print` needs no check.

The other `.none()` arguments were probed and hold: `image`, `image_multi_band`, `refraction`,
`velocity_aberration` (every method, print and pickle on `OrbitDataImageGroundConnection`,
`RpcImageGroundConnection`, `RsmImageGroundConnection`, `IpiImageGroundConnection`, `IgcRollingShutter`,
`OffsetImageGroundConnection`, `AveragedImageGroundConnection`, `IgcMapProjected`), `Rsm`'s three covariance and
parameter members, `RsmId`'s three, `TiePoint.ground_location`, `TiePoint.image_coordinate(i, None)`,
`serialize_write*(None)`. The exception is §3.9.

### 3.5 The abstract director bases can be constructed from python (confirmed; regression)

`ImageGroundConnection()`, `Camera()`, `Orbit()` and `CalcRaster()` construct in 2.0 (1.28: `RuntimeError`,
"accessing abstract class or protected constructor"). `ImageGroundConnection().cf_look_vector_arr(1, 1, 1, 1)`
then crashes. The trampoline classes have a public default constructor (python subclasses and director
serialization need one), and `nb::init<>` exposes it for the base itself. `IgcCollection()` and
`CalcRasterMultiBand()` raise `TypeError`, as they should.

**Fix:** in the `__init__` binding of those four, raise `TypeError` when the python type is the bound class
itself and not a subclass (`nb::handle self; self.type().is(nb::type<T>())`), or drop the zero-argument `nb::init`
where no python subclass in geocal or the tests calls `super().__init__()` without arguments. Decision 4.

### 3.6 A python override of `image_coordinate_with_status` or `image_coordinate_extended` can't work (confirmed)

The python side of these is `f(gc) -> (ImageCoordinate, bool)`. The trampoline
(`image_ground_connection_nb.cc:90`, `:98`) calls the python override with the C++ arguments, `f(gc, ic, status)`:

```
TypeError: MyIgc.image_coordinate_with_status() takes 2 positional arguments but 4 were given
```

and if the override took three arguments, `bool& OUTPUT` reaches python as a copy, so the status could not come
back. In 1.28 the same override "worked" and C++ got an uninitialized `ImageCoordinate`, so 2.0 is the better of
the two, but neither is right. No python class in geocal overrides them (the C++ default calls
`image_coordinate`).

**Fix:** write these two trampoline functions by hand: call the override with `gc`, unpack the returned pair into
the two output arguments. A test with a python subclass called from `OffsetImageGroundConnection`.

### 3.7 Calls on an object in its default state crash (confirmed; old: 1.28 too)

All end in a segmentation fault, in 2.0 and 1.28 alike:

| Object | Calls |
|---|---|
| `MapInfo()` | `str()`, `resolution_meter`, `resolution_x`, `resolution_y`, `ground_coordinate(0, 0)`, `change_to_geodetic()`, `change_to_geodetic360()` |
| A raster image without map info (`MemoryRasterImage(2, 2)`, and `MemoryRasterImageFloat`, `ConstantRasterImage`, `SubRasterImage`, `ScaleImage`, `MagnifyReplicate`, `RasterAveraged`, `CalcRaster`, `GeometricModelImage`, `AirMspiL1b1`, `WorldView2CloudMask`) | `change_to_geodetic()`, `change_to_geodetic360()` |
| `LocalRectangularCoordinate()` | `latitude`, `longitude`, `height_reference_surface`, `convert_to_cf()`, `naif_code()` |
| `GdalBase()` | `map_info`, `linear_unit_name`, `linear_unit_scale` |
| `RsmAdjustableParameterA()`, `RsmAdjustableParameterB()`, `RsmDirectCovarianceA()`, `RsmIndirectCovarianceB()` | `naif_code` |
| `MemoryRasterImageFloat()` | `unchecked_read_double(0, 0)` (unchecked by name; listed, not a defect) |

Each is a null member (the coordinate converter, the map info, the parameter, the dataset) used without a check.
The second row is the one a user meets: `change_to_geodetic` on an image that has no map info.

**Fix:** a check and an `Exception` in each (`MapInfo`'s through one private `conv()` accessor that throws when
the converter is null; `RasterImage::change_to_geodetic*` test `has_map_info()`).

### 3.8 An empty list or array crashes three constructors and one function (confirmed; old: 1.28 too)

`MeasuredTimeTable([])`, `OrbitQuaternionList([])`, `VicarArgument([])`, and `RsmMultiSection.fit_start` with an
empty 0 × 0 array. (`""`, `b""`, `()` and `{}` are taken as empty sequences too, and crash the same way.)

**Fix:** each throws for empty input (`front()`/`back()` or index 0 on an empty vector, by reading).

### 3.9 `TiePointCollection.data_array(None)` crashes (confirmed; old: 1.28 too)

The binding says `"Ref_image"_a.none()` (`tie_point_nb.cc`), and `TiePointCollection::data_array` dereferences
it. The one `.none()` of the audit that C++ doesn't accept.

**Fix:** a null check in `data_array` that throws (the function needs the image), and drop the `.none()`.

### 3.10 `bin/sba` and `bin/write_image` use `sys` and `pickle` without importing them (confirmed by mypy; old)

`python/bin/sba` uses `sys` (line 109) and `pickle` (lines 140, 158, 169, 185, 200, the `--save-sba` option);
`python/bin/write_image` uses `sys.stdout` (line 93). Neither imports them, and `from geocal import *` gives
neither name, in 2.0 or 1.28. A `NameError` on those options, since the cleanup commit `4c5706372` that removed
the star imports' extra names. The tests of both scripts don't use those options.

**Fix:** the two imports, and a test of each option. And run mypy over `python/bin` as part of `make mypy`
(§4): it found these in one run.

### 3.11 A `.json` shelve write that fails empties the file that was there (confirmed; old)

`write_shelve("x.json", obj)` opens the file for writing and then encodes (`cxx_shelve.py`, last lines), so when
`jsonpickle.encode` raises, the old file is already empty (23 bytes before, 0 after, both versions). Pass 1 fixed
the same thing for the `.xml` and `.bin` writes (its §3.13), which now go through a temporary file and a rename.

**Fix:** encode first, write to a temporary file in the same directory, `os.replace`.

### 3.12 `from geocal import *` replaces the builtin `Exception` (confirmed; old)

```python
from geocal import *
try:
    raise ValueError("x")
except Exception:      # TypeError: catching classes that do not inherit from BaseException is not allowed
    pass
```

`Exception` is the bound C++ `GeoCal::Exception` (the object behind `cpp_exception`), exported by the star
import under SWIG and now. This review's own probes fell into it twice. `python/geocal` and `python/bin` have no
`except Exception`, so geocal itself is safe, but every user script and notebook that starts with the star
import is not. The star import also exports the modules `os`, `re`, `math`, `glob`, `subprocess`, `tempfile` and
`typing`, which is how §3.10 came about in reverse.

Star imports are pass 3's subject, but the bindings are being renamed now, so this is the cheap moment.
**Fix (decision 1):** bind the class as `GeoCalException` (and keep it reachable as
`geocal_cxx.Exception` for old pickles if any name it), with a release note; and give `geocal/__init__.py` an
`__all__` that leaves out the standard library modules, or delete those names after the `exec` imports.

### 3.13 Reading a python subclass from an archive is not exception safe (by inspection)

`director_load` (`cxx_python_rules_nb.h:361`) hands the not yet constructed C++ object to a python instance
(`inst_take_ownership`), then constructs it, then updates `__dict__`, then records it in `pending_director`. If
the constructor or the `__dict__` update throws, python destroys an object that was never constructed (or
destroys it while Boost also frees the memory). And an entry left in `pending_director` by a read that failed
after this point is never removed. Needs a class whose `__dict__` can't be restored; rare. Fix: construct before
taking ownership, and remove the entry on failure. Belongs in the skeleton first (§11.2 row).

### 3.14 `std::bad_cast` from the library becomes `TypeError` with the message "std::bad_cast" (by inspection)

`register_exceptions` maps `std::bad_cast` to `TypeError`, meant for `nb::cast_error`. A failed reference
`dynamic_cast` in the library is the same type: `rsm_grid.cc:351`
(`dynamic_cast<const LocalRcConverter&>(Cconv)`), which `phase6_intended_changes.md` says stays `RuntimeError`.
Fix: check the pointer form there and throw `Exception` with a message, as its neighbors do.

### 3.15 Small things in `msp_nb.cc` (by inspection; rifle only)

`to_numpy` leaks `data` if making the capsule throws (use a `unique_ptr` until the capsule has it, as
`blitz_array.h` does); it has a C array (`size_t shape[N]`) that `modernize-avoid-c-arrays` would flag (the file
isn't in frenchpeas's compile database, so `make lint` here never sees it; rifle's run will); a rank above 2
would silently take the rank 2 branch (`static_assert(N <= 2)`); `(int)v.shape(0)` C casts.

### 3.16 A forked child uses the parent's SPICE link directory (by inspection)

`SpiceShortPath` (`spice_helper.cc:61`): a child process inherits `tdir` and `dir_link`, and reloads its kernels
through links in the parent's temporary directory, which the parent removes when it exits. A child that outlives
its parent (not a `multiprocessing.Pool` worker) then fails to load kernels. For pass 3 (the environment), with
`spice_dir_length.md`.

### 3.17 `DummyToolkitCoordinateInterface` can't compile (known; logged before this pass)

`ground_coordinate.cc:53`: the toolkit for a build without SPICE doesn't implement every pure virtual. Dead code
in every build that is made. Fix or delete (decision 5).

### 3.18 Arrays from lists and other dtypes are converted without a check (confirmed; the same as SWIG)

In the converting pass the caster calls `numpy.array(src, dtype=T)`: a list of strings becomes numbers
(`m.write(0, 0, [["1", "2"], ["3", "4"]])` writes 1 2 3 4), a float array given to an `int` parameter is
truncated, a complex one loses its imaginary part with only a warning. The SWIG typemaps did the same
(`numpy.asarray(obj, dtype)`), so this is not a change. Decision 3: leave, or use `casting="same_kind"`, which
keeps int → float and list → array and refuses float → int and str → number.

### 3.19 Checked and found right

* `None` for a `shared_ptr` argument without `.none()` is a `TypeError` (nanobind refuses it before the caster,
  whose own `None` branch only serves the annotated arguments).
* Returned arrays are read only except for a non-const reference return, as with SWIG (its `PyArray_New` had no
  `WRITEABLE` flag either).
* No property setter keeps an alias of the array it is given: 67 array setters on the golden objects, the array
  changed after the set, the object unchanged.
* A python override that calls `super()` runs once (`QuaternionCamera.frame_coordinate`), in both versions.
* The uninstalled `_bindings.so` has the build's `.libs` first in its `RPATH`, so the stub generation and the
  build tree tests load the library just built, not the installed one.
* Every function that runs `ThreadPool` tasks (`Resampler`'s constructors and `resample_field`,
  `array_local_median`) releases the GIL; `ThreadPool.add_task` isn't bound, so python can't queue a task that
  bypasses that.
* `to_ptr` and `const_pointer` are used only for objects that outlive the pointer (locals in `rpc_image.cc`,
  `feature_detector.cc`, `pyramid_image_matcher.cc`; `argus_orbit.cc`'s are after a `throw`).
* `geocal_root.cc` against the GSL code: the same stopping rule (the first evaluated point with the residual
  under the limit, not the starting guess), the same failure exception; an exact root at the starting guess is
  handled.
* `python/bin` against the stubs: no `call-arg`, `attr-defined` or `arg-type` error in 46 scripts.

## 4. Old idioms and tooling

Little, since the binding code is two days old.

* **mypy doesn't cover `python/bin`.** One run found §3.10. Add the scripts to `make mypy` (they have no `.py`
  suffix; the probe linked them under one).
* **`i_to_nanobind.py` is still shipped in geocal** (`EXTRA_DIST`, 2,131 lines) with nothing to convert. Keep it
  only in the skeleton (decision 6).
* `py_streambuf::underflow` (`iostream.h`) reads one byte per python call. Fine for the small objects written
  to python file objects today; a buffer if anyone reads a large archive that way.
* `geocal_nb_init.cc` is 478 lines of calls in `%import` order, by hand. A binding file left out of it would
  show as a missing class in the names snapshot; nothing to do.

## 5. The wide clang-tidy run

Pass 1's checks plus `bugprone-*` (without `easily-swappable-parameters`, `integer-division`, `empty-catch`),
`performance-*` and `cppcoreguidelines-pro-type-member-init`; header filter
`.*/geocal-repo/(\./)?(lib|cxx_python_rules)/.*`. The script is `/data2/smythdata/geocal-build/review2/wide.sh`,
the output `review2/own.txt`. 378 files, 980 distinct findings, no compile error:

| Check | Count | Note |
|---|---|---|
| `misc-multiple-inheritance` | 349 | By design |
| `portability-avoid-pragma-once` | 262 | The project's style |
| `misc-throw-by-value-catch-by-reference` (and `cert` aliases) | 152 | `Exception e; e << ...; throw e;` The idiom; left in pass 1 |
| `portability-template-virtual-member-function` | 37 | Left in pass 1 |
| `cert-dcl58-cpp` | 27 | `auto_derivative_before_blitz.h` adds overloads to `std` for Blitz; old, on purpose |
| `modernize-use-integer-sign-comparison` | 22 | Left in pass 1 |
| `cppcoreguidelines-owning-memory` | 21 | The capsule and module pointers of the rules library (deliberate), `ibis_file.cc`, `ogr_coordinate.cc` (Phase 7a.1) |
| `misc-override-with-different-visibility` | 13 | Trampolines and tests |
| `concurrency-mt-unsafe` | 13 | `getenv`, `strerror`; Phase 8 |
| `hicpp-signed-bitwise` | 12 | C library flags |
| `readability-inconsistent-declaration-parameter-name` | 11 | Fix by hand with §7.3 step R6 (the docstrings and now the python keyword names use them) |
| `bugprone-throwing-static-initialization` | 11 | Off in `.clang-tidy`, deliberate |
| `misc-redundant-expression` | 8 | `nb::self == nb::self`, nanobind's operator syntax. False |
| `clang-analyzer-optin.cplusplus.VirtualCall` | 8 | As in pass 1 |
| `readability-make-member-function-const` | 7 | Off in `.clang-tidy` |
| `cert-oop54-cpp`, `misc-unconventional-assign-operator` | 10 | `AutoDerivativeRef`, `ArrayAd`, the RSM subgroups; old, looked at in pass 1 |
| `clang-analyzer-cplusplus.StringChecker` | 2 | `getenv` checked on the line before (`spice_helper.cc:566`, `:611`). False |
| the rest (8 checks) | 15 | One to four each; nothing |

**No static analyzer finding in geocal's code** other than the two false ones, and none of `bugprone-*`,
`performance-*` or `cert-*` that is a defect. The eleven `readability-inconsistent-declaration-parameter-name`
are worth fixing now that the parameter names are the python keyword names.

## 6. Things that are old on purpose and stay

* Archives of python subclasses hold a pickle, and `read_shelve` runs `extra_python_init.py` from the file's
  directory: reading a shelve file runs code from it. Geocal's files are trusted input; say so in the
  `read_shelve` docstring.
* `read_shelve` changes the process's directory (Phase 8 lists it).
* A pickle of an object made with `pickle_serialization_dir` records the directory of the process that wrote it.
* A python subclass of a class that isn't a director pickles as its C++ base.
* A C++ function given a numpy array may keep a view of it (the array is kept alive); no bound setter does
  (§3.19).

## 7. Fix plan (proposed)

### 7.1 Decisions for the maintainer

**Decided 2026-11-18: the maintainer accepted the recommendation in every row.** (Row 6 as written: remove
`i_to_nanobind.py` from geocal's copy only if the skeleton agrees the copies may differ, otherwise leave it.)

| # | Decision | Recommendation |
|---|---|---|
| 1 | §3.12: rename the python class `Exception` (the bound `GeoCal::Exception`) so the star import no longer replaces the builtin, and stop exporting `os`, `re`, `math`, `glob`, `subprocess`, `tempfile`, `typing` from `geocal` | **Yes, both, now** (2.0 is already breaking; `GeoCalException`). User scripts that relied on `from geocal import *` for `os` or `math` need an import: a release note |
| 2 | §3.2: a fit with non-finite input throws, or returns NaN as GSL did | **Throw** (`Exception`, naming it). NaN coefficients are only seen if someone looks |
| 3 | §3.18: refuse lossy array conversions (`casting="same_kind"`) | **Leave** as it is, the same as 1.x; note it in the README of the rules library. Revisit if a real case appears |
| 4 | §3.5: abstract bases not constructible from python | **Yes**, `TypeError` for the base class itself |
| 5 | §3.17: `DummyToolkitCoordinateInterface` | **Delete** the no-SPICE toolkit: no build without SPICE is made or tested (CSPICE is a required dependency) |
| 6 | §4: `i_to_nanobind.py` in geocal | **Remove** from geocal's copy of `cxx_python_rules/` only if the skeleton agrees the copy may differ; otherwise leave (one file) |
| 7 | Which of the old defects (§3.7–3.11) go to `maintain_1.28` | §3.10 and §3.11 (python, small, safe). §3.7–3.9 are null checks: backport the `change_to_geodetic` one, leave the rest unless asked |

### 7.2 Intended behavior changes

Each needs a line in `RELEASE_NOTES_2.0.md`.

* An array returned by a method keeps the object alive only when it is a view of memory the object owns
  (§3.1): `f = None` closes a file again while read results are held.
* `linear_least_squares`, and so the RPC and RSM fits, throw for empty input and for non-finite input (§3.2,
  §3.3), where 1.28 returned NaN or an unspecified result.
* `igc.image_mask = None` and `igc.ground_mask = None` give an empty mask, never a null one (§3.4).
* `ImageGroundConnection()`, `Camera()`, `Orbit()`, `CalcRaster()` raise `TypeError` (§3.5).
* A python override of `image_coordinate_with_status` / `image_coordinate_extended` takes `gc` and returns
  `(ImageCoordinate, bool)` (§3.6).
* The calls of §3.7–3.9 raise `RuntimeError` instead of crashing.
* With decision 1: the python class `Exception` is `GeoCalException`; `geocal` no longer exports standard
  library modules.

### 7.3 Steps

* **R0. Baseline.** Turn the confirmed items into tests before any fix, each a strict `xfail` or, for a crash, a
  test that runs the lines in a subprocess and expects a clean exit (a crash can't be an `xfail` in process):
  §3.1 (the file case and a `getrefcount` case), §3.2, §3.3 (python and a C++ test of `linear_least_squares`),
  §3.4, §3.5, §3.6, §3.7 (one per row), §3.8, §3.9, §3.10 (the two options), §3.11, §3.12. The lines are in
  `review2/probes/s1.txt` to `s6.txt`; `cmp.py` there runs each under 2.0 and 1.28. Keep the three step 7 tests
  (`test_returned_array_keeps_object_alive` and the FFTW and memory map ones) passing throughout: they are the
  other half of §3.1.
* **R1. §3.1**, in the rules library (`blitz_array.h`), with a sample and a test in the skeleton too (§11.2).
  Check the result with the three step 7 classes under the sanitizer build.
* **R2. §3.2, §3.3** (`geocal_linear_algebra.cc`), and look at the other Eigen call sites for the same two
  cases: `geocal_root.cc` with a NaN from the functor (it ends in `ConvergenceFailure` by reading; add the
  test), `invert`.
* **R3. §3.4 to §3.6**: the mask setters, the four `__init__`s, the two trampoline functions.
* **R4. §3.7 to §3.9**: the null and empty checks. Then **rerun the probe** (`fuzz_drv.py`) over all classes;
  the 29 classes of `fuzz_all.txt` should run clean, and it will show what was behind the first crash in each.
* **R5. §3.10, §3.11, decision 1** (python), mypy over `python/bin` in `make mypy`.
* **R6. The small ones**: §3.13 (skeleton first), §3.14, §3.15 (on rifle), decision 5, the eleven
  inconsistent parameter names.
* **R7. Widen the probe** to the 166 classes without an instance (the mangled golden names, and instances built
  by the tests' fixtures), since the first run found 86 crashing calls in the half it could reach. A crash
  found there is fixed the same way.
* **R8. End checks**, as for pass 1: `check_all.sh` over the five builds, `make installcheck`, the sanitizer and
  clang builds with the python tests, `compare_pytest.py` against the Phase 6 result with only the new tests
  unlisted, the rifle run, `RELEASE_NOTES_2.0.md`, §11.2 rows for the skeleton (§3.1, §3.13, mypy over
  scripts), backport batch 4 (decision 7).

### 7.4 Final table of checks

| Problem | Check that it is gone |
|---|---|
| §3.1 | The `x.img` lines: 10000 of 10000 pixels on disk; `sys.getrefcount(f)` unchanged by `f.read()`; the three step 7 tests still pass |
| §3.2 | The `fit_data` lines raise `RuntimeError`; C++ `linear_least_squares` with a NaN throws |
| §3.3 | `lsq 0` and `lsq 2` (`probes/lsq.cc`) print an exception; the three python calls raise |
| §3.4 | `o.image_mask = None; str(o)` prints, for both classes; `o.image_mask` is not `None` |
| §3.5 | The four constructors raise `TypeError`; a python subclass of each still constructs |
| §3.6 | A python override returning `(ImageCoordinate(5, 6), True)`, called through `OffsetImageGroundConnection`, gives `(5, 6), True` |
| §3.7–3.9 | `python cmp.py s1.txt`: no `CRASH` in the 2.0 column; `fuzz_drv.py` over all classes: no `FAIL` |
| §3.10 | `sba --save-sba` and the `write_image` branch run in a test; `make mypy` covers `python/bin` and is clean |
| §3.11 | The size after the failed write is the size before |
| §3.12 | `from geocal import *` then `except Exception:` catches a `ValueError`; none of `os`, `re`, `math`, `glob`, `subprocess`, `tempfile`, `typing` is in the names the star import gives (`probes/s3.txt` has the pattern) |
| §3.14 | `grep -rn 'dynamic_cast<const [A-Za-z_]*&>' lib --include=*.cc --include=*.h` has no hit in non-test code that isn't inside a `try` |
| All | `git grep -n xfail python/tests` shows none of R0's left |

## 8. What the fixes found (2026-11-18, the Opus session)

R0–R8 are done (`ca88240b` to `2e708881`, then the rifle merge `7ca9870b`), and decisions 1–7 are carried out.
Every R0 test passes and none of its `xfail` marks are left (`python/tests/unit/review_pass2_test.py`, plus the
two bintests for §3.10).

**Where the review's reading was off, or the fix went further:**
* **§3.9:** `None` is a valid `Ref_image` ("no reference image"; the C++ test uses it). What crashed was an empty
  collection, and in the same way a tie point without a ground location. Each now gives an empty array or NaN.
* **§3.8:** `RsmMultiSection.fit_start` with an empty array was already fixed by R2 (`linear_least_squares`).
* **§3.2:** `lsq_solve` also checks `svd.info()`. `root()` with a function that returns NaN ends in
  `ConvergenceFailure`, as the review read; it now has a test.
* **§3.1:** the keep-alive test is "does blitz reference-count the memory": a `neverDeleteData` array has no memory
  block. It is read through `BlockMember`, because `numReferences()` is protected. Element types `BlockMember`
  doesn't cover keep the old keep-alive behavior.
* **§3.5:** `abstract_init` (rules library) checks `nb::inst_python_derived`, so the base itself raises
  `TypeError` and any python subclass constructs.

**Found while fixing:**
* **R5, mypy over `python/bin`:**
  * There were 103 errors, now fixed.
  * Real bugs among them:
    * `rsm_project` and `rsm_tiepoint` asked a GDAL image for a GLAS/GFM, which is an `AttributeError` for any
      NITF with an RSM.
    * `rsm_improve`'s GDAL branch could never work. It is now an error saying the program needs VICAR.
    * `write_image --subset` on a multiband image called a method that never existed.
    * `--plot-cross-section` without an RSM crashed after all the processing. It is now checked first.
    * `sba --dem-height-block-adjust` with a DEM without map info is now checked.
  * Wrong type hints were corrected in `isis_to_igc`, `mars_igc`, `parallel_process`, `lm_optimize` and
    `world_view2_reflectance`.
* **R4, the probe rerun:** of the 86 crashing calls, 8 were left. Of those:
  * `OrbitQuaternionList` with a null point and the `naif_code` setters of the default RSM parameter/covariance
    classes now throw.
  * `unchecked_read_double` is left unchecked, by design.
* **R7, the probe with an instance factory:** it covered 37 concrete classes built from `unit_test_data` and
  found 31 crashing calls in 3 classes:
  * `GdalBase` after `close()` used the closed dataset (`gcps`, `scale`, `offset`, `unit_type`, `overview` and
    the setters). `data_set()` and `raster_band()` now throw "File has already been closed".
  * `CalcRaster::read_double` of no pixels ran past `MagnifyBilinear`'s empty vectors.
  * Rerun: all three are clean.
* **R6:**
  * **§3.14:** `rsm_grid.cc`'s reference `dynamic_cast` is a pointer cast with an `Exception`.
  * **The eleven inconsistent parameter names** are fixed. `VicarFile`'s and `VicarLiteFile`'s `label<>`
    specializations now use the primary template's names.
  * **Decision 5:** `DummyToolkitCoordinateInterface` is deleted.
  * **Decision 3:** the unchecked array conversion is documented.
  * **Decision 6:** `i_to_nanobind.py` stays.
  * **§6:** `read_shelve`'s docstring says to read only trusted files.

**Left:**
* **§3.13** (`director_load` exception safety) goes to the skeleton first (plan §11.2 row).
* **§3.15** (`msp_nb.cc`) is for the second rifle run (`claude_notes/phase6_rifle_handoff2.md`).
* **§3.16** (a forked child's SPICE link directory) is for pass 3, as written.
* **§3.18** stays as decided.

**R8, the end checks** (at `1ce730c4`, logs in `geocal-build/review2_fix/r8_*`, 3 h 13 min):
* **`check_all.sh --clean`** over build-pixi, build-gcc14, build-clang and build-werror, plus build-noser
  (`--cxx-only`) and the canary build-newest:
  * every build, check (214/214), warnings (0 new), golden, ECOSTRESS (9 ok, 0 skipped), format, engine-names
    and lint step is ok.
* **`make installcheck`:** 1918 passed, 284 skipped, in build-pixi, the sanitizer build and the clang build.
* **`compare_pytest.py`** against the Phase 6 end result (`phase6/end_pytest.xml`):
  * nothing unexpected after entries were added for the smoke table's `Exception` → `GeoCalException` and the
    new tests (`2e708881`);
  * the three baseline passes no longer present are the renamed `[Exception]` ids.
* **`make mypy`:** clean (74 files in `geocal`, 46 programs in `bin/`).

**Decision 7, backport batch 4** (`maintain_1.28` `10e2f0de`, not pushed):
* `change_to_geodetic*` without map info;
* `sba`/`write_image` imports;
* the `.json` temporary-file write;
* the `spice_long_path_test` `PATH_VALUES` case;
* plus `7c8cee1c`: 1.28's `doxy2swig.py` failed on the anonymous namespace the SPICE long path change added.

1.28 results: the C++ suite passes; python 152 passed, 79 skipped.

**rifle's Phase 6 run** (merged `7ca9870b`, `claude_notes/phase6_rifle_results.md`):
* No unexpected failures in either build. It ran on the tree before these fixes.
* It fixed the 12 lint errors in `lib/Mspi/air_mspi_l1b1.cc`.

**Next:** the second rifle run, then the Fable re-review (plan §5 "Review passes", 2).
