# Phase 8: C++ multithreading, the detailed plan

Written 2026-11-22 by geocal-repo-8a from the two independent redos of the threading evaluation's search
(`phase8_search_8a.md`, `phase8_search_a6.md`, both against `b87d0aceb`) and `cpp_threading_evaluation.md`
(2026-11-09). The plan's Phase 8 section (`cpp_modernization_and_library_plan.md`) gives the approach agreed
then: thread safety opt-in by exact class, a shared tile store with a per thread front, process wide state and
the read only path's lazy caches first. This file turns that into steps.

## Comparing the two searches

They agree on the state of the evaluation's list: the `MagnifyBilinear` and `SpiceHelper` scratch statics, FFTW,
libsdbx, GSL and the mutable GDAL dataset are gone; SPICE has no lock; every lazy cache on the read only path and
every tile cache is still there; a TSan build needs only small build changes.

a6's search is the more complete. Mine missed, and a6 found:

* the temporary `DirChange` is still in both archive read paths (`cxx_python_rules/lib/serialize_function.cc:429,
  514`; no geocal class calls `resolve_archive_path`), so clone by serialization is still blocked for file backed
  objects (mine said it was unblocked: wrong, my grep output was cut at 10 lines);
* wrong answer races on a shared object: `CameraRadialDistortion::fill_in_max` now rewrites three members from 0
  on every call; `DemMapInfo::intersect` flips `outside_dem_is_error_` and restores it; `RefractionMsp`'s twelve
  scratch doubles;
* `ImageGroundConnection::image_coordinate_jac_parm_fd` and `IgcCollection::image_coordinate_jac_parm_fd`
  `const_cast` and change the parameters, then restore them;
* the four `OGRCoordinateTransformation`s per `OgrWrapper` are used through `const_cast` in const functions
  (every projected `MapInfo`);
* one `GDALDataset` can be shared by several geocal objects, so a GDAL lock is per dataset;
* the globals `vogr`/`vlogr` read a mutable map through `operator[]`;
* `VicarLiteFile`'s non mapped reads seek then read on a shared stream;
* the GIL rule: a nanobind trampoline takes the GIL, so a C++ call that waits on the pool while holding the GIL
  deadlocks if a worker reaches a python subclass;
* a second python thread calling the resampler while one runs gets "ThreadPool is already being used";
* the "Thread safety:" comments: one wrong (`CameraRadialDistortion`), about 20 classes missing one;
* python `os.chdir` calls in `cxx_shelve.py`, `local_target.py`, `vicar_interface.py`, `tempdir.py` and three
  programs, now reachable while C++ runs without the GIL;
* smaller: `H5::Exception::dontPrint()` per open, the VICAR GDAL plugin reaching the RTL through GDAL, the
  `Exception` stack capture as a scaling cost, `OPENMP_CFLAGS` still used with no `AC_OPENMP`, dead mutable
  members (`SensrbCamera`, `VicarTiledFile::last_max_index`).

Nothing in mine is missing from a6's. The detailed lists below are a6's §1–§3 with file:line; this plan only
orders them.

## Rules for the whole phase

* Each step lands as its own commit(s) with tests, and a full `check_all` run plus the TSan run of step 8.1.
* New thread tests share one object between N pool threads ("hammer" tests) and compare with a serial run; they
  run in the TSan build.
* Nothing is marked thread safe (step 8.6) until its tests pass under TSan.
* Until the end of the phase: no new non-const statics, no unlocked `mutable` caches (the plan's existing rule).
* Python stays single threaded by contract except where a binding releases the GIL; the release notes say what is
  safe at each step.

## Steps

### 8.1 TSan build and the documented state (S, 1–2 days)

* `config/m4_local/geocal_checks.m4`: `thread:tsan` in the preload list. `common.am`: `TSAN_OPTIONS`
  (`suppressions=$(abs_top_srcdir)/script/tsan.supp:halt_on_error=1:second_deadlock_stack=1`). New
  `script/tsan.supp` (start empty; add only third-party frames, each with a reason).
* A `build-tsan` directory (`--enable-sanitizers=thread`, `-O1 -g`), and a `check_all.sh` option or script that
  builds it and runs the C++ suites that use threads (`geocal_thread_pool`, `resampler`, `misc_array_function`,
  `geocal_fft`, `phase_correlation_matcher`, the serialization ones). Check `vm.mmap_rnd_bits` on the first run
  (`setarch -R` if TSan refuses to start). Python under TSan comes later, if at all.
* Fix the wrong "Thread safety:" comment and add the missing ones (a6 §4.1), so the documented state is right
  before it changes. Delete the dead mutables. Remove the three `$(OPENMP_CFLAGS)` uses.

### 8.2 ThreadPool policy and the GIL rule (S)

* A nested `parallel_row_blocks` (inside a task) runs serially instead of throwing (evaluation §4).
* A second owner thread waits for the pool (a mutex) instead of throwing, since python threads can now arrive at
  once. **Maintainer decision (default: wait).**
* Rule, in the bindings' README and checked by a test: any binding whose C++ may wait on the pool is bound with
  `nb::call_guard<nb::gil_scoped_release>`. `linear_gradient_bad_pixel_detection` gets it.

### 8.3 Process wide state (S–M, about 2 days)

a6 §1.1, §1.3, §1.5: the `filled_in` statics (`geotiff_file.cc`, the two RSM, `serialize_all_instances.cc`) as
`static const` lambdas; `OgrWrapper::init_naif` and `GdalRegister::gdal_register` with `std::call_once`;
`PlanetConstant::h_map` and `SpicePlanetConstant` (with 8.4); `IterativeMorphologicalDilation::rand_gen` a member;
`vogr`/`vlogr` a const map with `.at()`; `TleOrbit::geophs`, `ContextSqrtDecodeImage::data_value` const;
`VicarFile::instance` under the VICAR rule; `H5::Exception::dontPrint()` once; the settings of a6 §1.2
documented as "set before threads". Each with a small hammer test.

### 8.4 SPICE lock (M, 2–3 days)

One recursive mutex in `SpiceHelper`, held around every `*_c` call with its `spice_setup()` and
`spice_error_check()`; the calls outside the class (`geocal_time.cc`, `spice_kepler_orbit.cc`, `tle_orbit.cc`
including `ev2lin_`) go through it. The kernel list, `short_path()` and `mkdtemp` under it; `add_kernel` gives
SPICE an absolute or short-link name instead of `DirChange` (then `dir_change.h` is test only). Keep the fork
property (no pool worker alive at a fork). Before 8.5, because `fill_in_ci_to_cf` calls SPICE. Measure the cost
on a `Time::et()` loop.

### 8.5 Read only path caches (M–L, about a week)

a6 §2.1, in this order: the wrong answer ones first (`CameraRadialDistortion` locals, `DemMapInfo::intersect`
passing the flag down, `RefractionMsp` locals); then `MapInfo`, `OrbitCorrection`, `CombineOrbit`, `TleOrbit`,
`Ipi` (per call start guess, results checked within tolerance), `QuaternionOrbitData` (eager or `call_once`),
`OrbitQuaternionList` (per entry once), `IpiImageGroundConnection`, `GlasGfmCamera`, `MspiGimbal` (rifle), and
`OgrWrapper`'s transformations (a mutex, or a clone per thread). The two `image_coordinate_jac_parm_fd` work on a
copy of the parameters, or are documented as exclusive. Hammer tests: one shared orbit, camera, `MapInfo`, IGC
(with a `SimpleDem`/`MemoryDem`) across threads.

### 8.6 Opt-in marking (M)

Evaluation §3.6: three levels (not thread safe / copyable / thread safe) by exact dynamic type, combined over the
object graph; `parallel_row_blocks` runs serially when anything reached isn't marked. Mark the classes 8.3–8.5
made safe. The first real algorithm as the proof, on objects that need no tile work: `IgcMapProjected` rows over
a `MemoryDem`/`SimpleDem`, or RSM fitting (`RsmGrid::fit`). **Maintainer decision (default: `IgcMapProjected`).**

### 8.7 Archive paths per thread, then the clone helper (M–L)

About 25 classes that open a file named in an archive call `resolve_archive_path` (a6 §4.2 lists them); then the
temporary `DirChange` comes out of `serialize_function.cc` and the `os.chdir` out of `cxx_shelve.py`. Golden
archive tests cover most. Then `per_thread_copy` (evaluation §3.4), for the matchers and `COPYABLE` classes.
Independent of 8.3–8.6, so it can move earlier if the clone approach is wanted sooner. This is the Phase 6 item
carried over; the upstream part (the `DirChange` lines are marked "GEOCAL ONLY" in the rules library) needs a
§12 reminder only if the rules library itself changes.

### 8.8 Tile store (L, 1–2 weeks)

Evaluation §3.7: `TiledFile` first, with the GDAL lock per dataset (or `GDALGetThreadSafeDataset` for read only
GDAL images), then `RasterMultifile`, then `CalcRaster` (whose protected `data` member is the API problem).
`VicarLiteFile`'s non mapped reads get a per file mutex. Benchmark the single thread hit path before and after;
it must not get slower beyond noise. `TiledFile::read_ptr` (left by 7a.3) goes here if one buffer type helps.

### 8.9 Algorithms (1–3 days each)

One at a time, each with a serial versus parallel test and a TSan run: tie point collection (matchers cloned per
thread), `Resampler::map_values`, ray casting, the IGC collection loops; then what profiling suggests. Python
docs: what can now run in threads.

### 8.10 Close

Rewrite the evaluation's §3.5 for nanobind; update the "Thread safety:" comments; a rifle run (MSP, AirMSPI,
HDF and JPL data under the threaded code); release notes.

## Left serial (documented in 8.1)

VICAR RTL (`VicarFile`, `IbisFile`, `VicarArgument`, and GDAL reads through the VICAR plugin), HDF5's C++ API
(`HdfFile`, `HdfOrbit`), MSP. Revisit only if step 8.8 shows one of them in a hot path.

## Open, to check when reached

`eos_coords` (afids carto, used by `EciTodBurl`); what the VICAR GDAL plugin does with the RTL; the afids HDF5
and Blitz on rifle; BLAS threads multiplied by pool threads (performance); `Exception` stack capture per pixel in
a parallel region (performance).

## Size

8.1–8.8 about 5 weeks, as the evaluation estimated; 8.7 is the part the evaluation assumed an earlier phase would
have done.
