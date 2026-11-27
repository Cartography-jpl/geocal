# Phase 8: C++ multithreading, the detailed plan

Written 2026-11-22 by geocal-repo-8a (reviewed by geocal-repo-a6 the same day; its points are in the rules and steps) from the two independent redos of the threading evaluation's search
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

* The thread safety claims of classes that copy Blitz array handles (an `AutoDerivative` copy, `reference`)
  assume a thread safe Blitz (`BZ_THREADSAFE`; the pixi env's is, and configure checks it, `ac_blitz_threadsafe.m4`,
  but only warns). Say this once in the user doc at 8.10, not per class (a6's group 6 review).
* Likewise `OgrWrapper`'s const functions from several threads need GDAL 3.10 or later (its own spatial reference
  copy is locked by GDAL with `AssignAndSetThreadSafe`; before 3.10 it is a plain copy). Say it in the same user doc;
  optionally a configure warning like the Blitz one (a6's group 7 review).

* Each step lands as its own commit(s) with tests, and a full `check_all` run plus the TSan run of step 8.1.
  From 2026-11-24 (maintainer): that run is incremental (`check_all.sh` without `--clean`) for each group, and
  `--clean` only after a change to `.am`, `configure.ac`, m4 or the scripts, at the end of a step, and before a
  rifle run. The clean rebuilds of the five builds were about 105 of the run's roughly 150 minutes.
* New thread tests share one object between N pool threads ("hammer" tests) and compare with a serial run; they
  run in the TSan build.
* Nothing is marked thread safe (step 8.6) until its tests pass under TSan.
* Until the end of the phase: no new non-const statics, no unlocked `mutable` caches (the plan's existing rule).
* Python stays single threaded by contract except where a binding releases the GIL; the release notes say what is
  safe at each step.
* **Workers never reach a trampoline.** A python subclass is never marked thread safe (8.6), so an algorithm given
  one runs serially in the calling thread. With that, holding the GIL while waiting on the pool is safe, and
  releasing it is a choice per binding for responsiveness, not a correctness rule. (Until 8.6 the only pool users
  are the `Resampler` and the array functions, which reach no trampoline from a worker.)
* **Lock order**: the SPICE, VICAR and per dataset GDAL locks are leaves. Nothing called while holding one takes
  another geocal lock or calls a virtual function. A `call_once` whose function calls SPICE is the only nesting.
* Rifle builds after 8.5 and at 8.10: 8.3–8.5 change MSP, AirMSPI and HDF code that frenchpeas doesn't compile.
* Commits: one per class or small group (8.5, 8.7, 8.8 are many commits each; listed in the steps).

## Steps

### 8.1 TSan build and the documented state (S, 1–2 days)

* `config/m4_local/geocal_checks.m4`: `thread:tsan` in the preload list. `common.am`: `TSAN_OPTIONS`
  (`suppressions=$(abs_top_srcdir)/script/tsan.supp:halt_on_error=1:second_deadlock_stack=1`). New
  `script/tsan.supp` (start empty; add only third-party frames, each with a reason).
* A `build-tsan` directory (`--enable-sanitizers=thread`, `-O1 -g`), and a `check_all.sh` option or script that
  builds it and runs the C++ suites that use threads (`geocal_thread_pool`, `resampler`, `misc_array_function`,
  `geocal_fft`, `phase_correlation_matcher`, the serialization ones). Check `vm.mmap_rnd_bits` on the first run
  (`setarch -R` if TSan refuses to start). Python under TSan comes later, if at all.
* Prove it reports: one deliberate race run by hand (not committed), and check that a TSan report makes the test
  process exit non zero. Otherwise a misconfiguration looks like a clean run.
* Fix the wrong "Thread safety:" comment and add the missing ones (a6 §4.1), so the documented state is right
  before it changes. Delete the dead mutables. Remove the three `$(OPENMP_CFLAGS)` uses.

### 8.2 ThreadPool policy and the GIL rule (S)

* A nested `parallel_row_blocks` (inside a task) runs serially instead of throwing (evaluation §4).
* A second owner thread waits for the pool instead of throwing, since python threads can now arrive at once.
  **Maintainer decision: wait (default accepted 2026-11-22).** Implemented in `parallel_row_blocks` (held for the whole call); a direct
  `add_task` misuse still throws. Safe only with the "workers never reach a trampoline" rule. (The alternative,
  "pool busy: run this call serially in the caller", never blocks but makes run time unpredictable.)
* `linear_gradient_bad_pixel_detection` releases the GIL like the other pool users (responsiveness).

### 8.3 Process wide state (S–M, about 2 days)

a6 §1.1, §1.3, §1.5, in two or three commits: the `filled_in` statics (`geotiff_file.cc`, the two RSM,
`serialize_all_instances.cc`) as `static const` lambdas; `OgrWrapper::init_naif` and `GdalRegister::gdal_register`
with `std::call_once`; `IterativeMorphologicalDilation::rand_gen` a member; `vogr`/`vlogr` a const map with
`.at()`; `TleOrbit::geophs`, `ContextSqrtDecodeImage::data_value` const; `VicarFile::instance` under the VICAR
rule; `H5::Exception::dontPrint()` once; `DoughnutAverage::input_data` a local (moved to 8.8 on 2026-11-22: `cvdnorm`/`pandif` read it after `read_double` filled it through `calc`, the same per call pattern as `CalcRaster::data`); `ArgusOrbitData::gdal_data_`; the
settings of a6 §1.2 documented as "set before threads". No SPICE here (those go in 8.4). A one time
initialization races only once per process, so those rely on the pattern and review; hammer tests are for state
used repeatedly (`rand_gen`, `vogr`).

### 8.4 SPICE lock (M, 2–3 days)

One recursive mutex in `SpiceHelper`, held around every `*_c` call with its `spice_setup()` and
`spice_error_check()`; the calls outside the class (`geocal_time.cc`, `spice_kepler_orbit.cc`, `tle_orbit.cc`
including `ev2lin_`, which keeps SAVEd Fortran state and isn't a `*_c` call, so a grep for `_c(` misses it) go
through it. The kernel list, `short_path()` and `mkdtemp` under it; `add_kernel` gives
SPICE an absolute or short-link name instead of `DirChange` (then `dir_change.h` is test only).
`PlanetConstant::h_map`, `SpicePlanetConstant` and `SpiceKernelList::loaded_` here too, with a hammer test over
several NAIF codes. Keep the fork
property (no pool worker alive at a fork). Before 8.5, because `fill_in_ci_to_cf` calls SPICE. Measure the cost
on a `Time::et()` loop.

### 8.5a `PerThread<T>` (S)

The per thread front the evaluation puts with the tile store (§3.7), alone with its test: a value per thread,
made on first use from a prototype. 8.5 (`Ipi`'s hint, OGR transformations) and 8.8 use it (`IpiImageGroundConnection`'s cache was planned for it, but is shared: group 5).

### 8.5 Read only path caches (M–L, about a week)

a6 §2.1, one commit per group, in this order:
1. The wrong answer ones: `CameraRadialDistortion` (locals), `DemMapInfo::intersect` (pass the flag down),
   `RefractionMsp` (locals).
2. `MapInfo`, `OrbitCorrection`, `CombineOrbit`, `TleOrbit`.
3. `Ipi` (per call start guess, results checked within tolerance).
4. `QuaternionOrbitData` (eager or `call_once`) with `OrbitQuaternionList` (per entry once), `OrbitArray` and
   `OrbitQuaternionListOffset` (they put the null entries in).
5. `IpiImageGroundConnection` (done as one shared cache, replaced not changed; `PerThread` would hold a large cache per worker and make it again in every parallel call, see the progress log).
6. `GlasGfmCamera`; `MspiGimbal` and the AirMSPI classes (rifle). Maintainer (2026-11-23): write the AirMSPI
   part on frenchpeas without building it; one rifle run (`build-pixi` and `build-mspi-shared`) after all of 8.5 is
   committed checks it, with the other groups.
7. `OgrWrapper`'s transformations: a `PerThread` clone (a mutex would serialize every pixel of a projected map).
8. The two `image_coordinate_jac_parm_fd`: work on a copy of the parameters, or documented as exclusive.
9. `IgcCollectionOrbitData`, `IgcCollectionRollingShutter`: build `igc_cache` in the constructor or lock the fill
   (the 8.9 collection loops need it).
 Hammer tests: one shared orbit, camera, `MapInfo`, IGC
(with a `SimpleDem`/`MemoryDem`) across threads.

### 8.6 Opt-in marking (M)

Evaluation §3.6: three levels (not thread safe / copyable / thread safe) by exact dynamic type, combined over the
object graph; `parallel_row_blocks` runs serially when anything reached isn't marked. Mark the classes 8.3–8.5
made safe. The first real algorithm as the proof, on objects that need no tile work. **Maintainer decision
(`IgcMapProjected`, the default, accepted 2026-11-22; the more useful; RSM fitting, `RsmGrid::fit`, is the smallest, with no image and no
`CalcRaster`).** For `IgcMapProjected`, before it: `ic_line`/`ic_sample` (`igc_map_projected.h:45`, refilled per
grid cell in `interpolate_ic`) become per task locals; the proof uses a `MemoryRasterImage` (a file image is a
`TiledFile`, 8.8) and a `MemoryDem`/`SimpleDem`; a projected `MapInfo` needs 8.5's OGR item. Test: a python
subclass given to it runs serially and gives the serial answer. Creating an `OgrWrapper` holds the planet
table lock (8.3), so make converters before the parallel region, not per block. (8.5 group 7: each wrapper
keeps its own copy of the spatial reference, marked thread safe in GDAL, and clones its transformations per
thread, so wrappers and the converters sharing one are safe.)
Before marking a class, check that none of its const functions constructs an observer of a shared object
(`add_observer` is an unlocked `push_back` on the observed object's list): 8.5 group 9 found this in the IGC
collections' lazy fill, fixed by filling eagerly (a6's group 9 review). This includes const factories that make
new objects on the same orbit or camera: every `IgcCollection::subset` (the two from group 9 are documented as
needing exclusive use; check `IgcArray`, `IgcMultiplePass`, `AirMspiIgcCollection` and ECOSTRESS's) and any const
clone or scale of an IGC. A grep for `add_observer` reached from const functions lists them.

**Groups (geocal-repo-8a, 2026-11-24, started while the rifle run after 8.5 is pending):**
0. Clean up before marking (from 8.10's list): `SensrbCamera`'s dead `mutable max_*` and `fill_in_max`;
   `OrbitCorrection::orb_uncorr` made private (`orbit_uncorrected()` reads it; nothing outside the class uses
   it, ECOSTRESS included).
1. The mechanism, with no class marked yet:
   * `enum class ThreadSafety { NOT_THREAD_SAFE, THREAD_SAFE }` in `generic_object.h`. `COPYABLE` waits for
     8.7, when `per_thread_copy` exists; adding an enum value then breaks nothing.
   * In `GenericObject`: `virtual ThreadSafety thread_safety_self() const` (default `NOT_THREAD_SAFE`), and
     `virtual void thread_safety_members(std::vector<const GenericObject*>& Res) const` (default appends nothing).
     A composite appends its polymorphic members after calling its base's. This lists members, rather than the
     evaluation's `thread_safety_children()` returning a combined level. One walk, outside the classes, then
     visits each object once: shared objects such as one orbit under 1000 IGCs are visited once, a cycle can't
     loop, and the walk can name the first object that isn't safe.
   * Non-virtual `ThreadSafety thread_safety() const` (the walk), and `std::string thread_unsafe_reason() const`
     (empty, or the demangled type of the first unsafe object and the path to it), so a user can see why a run
     was serial.
   * `GEOCAL_THREAD_SAFE(C)` in the class, which overrides `thread_safety_self` with the `typeid(*this) ==
     typeid(C)` test. A class with two marked bases gets "no unique final overrider" from the compiler and
     must say what it is.
   * `parallel_row_blocks_if_safe({objects...}, Number_row, Number_task, F)`, which uses one task unless every
     object is `THREAD_SAFE`.
   * Python: the enum, `GenericObject.thread_safety` and `thread_unsafe_reason` (read only). The trampolines
     don't override `thread_safety_self`, so a python subclass is a trampoline type and never safe.
   * Tests: a marked class is safe; a C++ subclass of it isn't; a composite with an unsafe member (null counts
     as safe); a marked class whose *base* holds the unsafe member; a shared member and a cycle; the helper
     runs serially when something isn't safe. In python: a python subclass of `Orbit` and of `Camera` reports
     `NOT_THREAD_SAFE`.
   * From a6's review of this plan:
     * **Listing fails open.** Marking is opt-in, but a member left out of `thread_safety_members` is never
       visited, and the run goes parallel. So group 1 adds a check: a test helper that compares the walk with
       what serialization saves (every `GenericObject` the archive saves by pointer must be reached by the
       walk, apart from listed exceptions). Every class marked in groups 2 to 4 runs it in its test. The
       `generic_object.h` comment says that adding a member to a marked class means adding it to
       `thread_safety_members`.
     * **What counts as a member:**
       * By-value `GenericObject` members, such as `MapInfo`, which lists its `CoordinateConverter`.
       * Containers of `shared_ptr`.
       * Members of bases, through calling the base's function.

       Not members:
       * Things that aren't `GenericObject`: GDAL datasets, VICAR and HDF handles, the OGR objects. The class's
         own mark stands for these, so a class is never marked just because all its members are.
       * `weak_ptr`, raw pointers and observer lists, unless const code dereferences them.
       * Internals that const functions fill lazily (`OrbitQuaternionList`'s map): reading them in the walk
         would race with a task filling them. The rule: `thread_safety_members` reads only members that const
         functions never change.
     * The helper walks before it waits for its turn on the pool, and its contract is stated: the tasks call
       only const functions of the listed objects (apart from documented exceptions), nobody changes those
       objects during the call, and the caller lists every object the tasks touch. In group 4, put the list
       next to the lambda and say why each captured thing is or isn't in it.
     * A mark covers the const functions, with documented exceptions allowed and listed in the class comment.
       This matters for the collections' `subset()` in 8.9.
     * Each marked class gets a python test that constructs it from python and checks `THREAD_SAFE`. A class
       bound with a trampoline is always made as the trampoline type, so a class that later gains a
       trampoline goes visibly serial.
     * A count of calls that ran serially, readable from python, so a user can tell without timing it.
   * From a6's review of group 1:
     * `check_thread_safety_members` proves the listing only for the instance it is given: a null member is
       neither saved nor reached. So in groups 2 to 4, the instance given to it has every optional member set
       (refraction, velocity aberration and the like).
     * Group 2 adds a hammer test for `OrbitQuaternionList`: one thread walks (`thread_safety`) in a loop while
       others call `orbit_data` on unfilled entries. TSan catches a class that lists a lazily filled member,
       which the check can't.
     * ECOSTRESS has its own `ECOSTRESS_GENERIC_BASE` (`ecostress_serialize_support.h:17`) without the record
       call. If ECOSTRESS classes are ever marked, it needs the same line, or the check passes for them whatever
       they list.
2. Mark what 8.5 made safe, each with its `thread_safety_members` and the observer check: the orbit classes
   (`OrbitQuaternionList`, `OrbitArray`, `OrbitQuaternionListOffset`, `OrbitOffsetCorrection`,
   `OrbitPiecewiseCorrection`, `CombineOrbit`, `TleOrbit`), `Ipi`, `IpiImageGroundConnection`,
   `CameraRadialDistortion`, `GlasGfmCamera`, `RefractionMsp`, `MapInfo` and the OGR converters. Not marked yet:
   * the two IGC collections, because `subset()` needs exclusive use; 8.9's collection loops decide;
   * the AirMSPI classes, until rifle runs their tests under TSan;
   * `DemMapInfo`, which is documented not safe.

   Done so far (2026-11-25):
   * Also marked: `PiecewiseLinear` (`OrbitPiecewiseCorrection` holds three; its const functions only read), and
     the value classes serialization saves with the marked ones: `Time`, `TimeWithDerivative`, `AutoDerivative`,
     `FrameCoordinate`, `FrameCoordinateWithDerivative`, `Eci`, `Ecr` (their conversions go through the 8.4 SPICE
     lock, and the 8.5 orbits already call them from const functions).
   * Unmarked bases list their members for their marked subclasses: `OrbitCorrection` (`orb_uncorr`),
     `ImageGroundConnection` (DEM, image, multiband image, masks).
   * **Group 1's check, revisited (a6's group 2 review):** serialization also saves by-value members (`Time`,
     `AutoDerivative`), so the check reported thousands. A first fix exempted any unlisted object that was thread
     safe itself; a6 showed that defeats the check: the listing has to hold for whatever a member points to in use,
     and the tests use marked members almost everywhere (drop `cam` from `Ipi`'s list and the test still passed;
     in use `cam` can be a python subclass). So the exemption is by kind of object: a fixed list of value classes
     whose type the declaration fixes (`Time`, `TimeWithDerivative`, `AutoDerivative`, `FrameCoordinate`,
     `FrameCoordinateWithDerivative`), and `Not_listed`, per call, for lazily filled internals and what hangs under
     them (the orbit data, with its `Eci`/`Ecr`). Names match whole classes (`thread_safety_name_is`): a substring
     `"OrbitData"` also matched `OrbitDataImageGroundConnection`. Anything held through a pointer is checked,
     safe or not. Proven by removing a `thread_safety_add` line and seeing the test fail.
   * `WithParameterNested`/`WithParameterShare` don't override `thread_safety_members` (a6 suggested listing
     `obj_list` there): `RsmImageGroundConnection`, `IgcRollingShutter`, `AirMspiIgc` and downstream classes also
     derive from `ImageGroundConnection`, which does, so each would need its own override ("no unique final
     overrider"), marked or not. They give a non-virtual `thread_safety_add_objects(Res)` that a marked subclass
     calls instead.
   * For group 3: `ImageGroundConnection::image_mb_` has no setter in `IpiImageGroundConnection`, so the check
     hasn't seen it non-null; check it in the test of a concrete IGC that takes a `RasterImageMultiBand`
     (`OrbitDataImageGroundConnection` or `ImageGroundConnectionCopy`). `ipi_marking`'s check that the reason names
     `ConstantSpacingTimeTable` or `VelocityAberrationExact` fails when group 3 marks both: change it then.
   * The tests are in one suite, `thread_safety_marking` (`Implementation/thread_safety_marking_test.cc`), which
     also has the `OrbitQuaternionList` walk-while-filling hammer, and is in the TSan list. The python test
     constructs each marked class and checks `THREAD_SAFE`.
3. Mark the simple classes the proof's object graph needs, each read for `mutable`, statics and observers, and
   covered by a hammer test: `KeplerOrbit`, `SimpleCamera`/`QuaternionCamera`, `SimpleDem`, `MemoryRasterImage`,
   `OrbitDataImageGroundConnection`, `ImageGroundConnectionCopy`, the default refraction, masks, datum and
   converters. The exact list is whatever group 4's graph reaches.

   Done so far (2026-11-25), from `IgcMapProjected`'s synthetic test graph (`IgcMapProjectedSyntheticFixture`):
   * Marked: `KeplerOrbit`, `QuaternionOrbitData` (lists `pos`; `pos_ci` is filled lazily under the lock, so not
     listed), `SimpleCamera`, `QuaternionCamera`, `SimpleDemT`, `SimpleDatum`, `MemoryRasterImage`,
     `RasterImageMultiBandVariable`, `CombinedImageMask`, `CombinedGroundMask`, the four stateless geodetic
     converters, `ConstantSpacingTimeTable`, `VelocityAberrationExact`, `OrbitDataImageGroundConnection` (lists
     `orb` too, though only `notify_update` uses it), `ImageGroundConnectionCopy`. The unmarked base
     `RasterImageVariable` lists its map, RPC and RSM. None has mutable or static state; Blitz is built
     `BZ_THREADSAFE`, so copying arrays in const functions is fine.
   * `ImageGroundConnection::image_mb_` is now checked (the `ImageGroundConnectionCopy` test sets it).
   * Not marked: `Rpc`, `Rsm` (a `MemoryRasterImage` copied from an image with them names `Rpc`), and
     `AveragedImageGroundConnection` (`IgcMapProjected` makes one when `Avg_fact > 1`; group 4 decides).
   * The unsafe examples in the tests are now subclasses of marked classes (`UnmarkedDem`, `LazyOrbitList`) and,
     in python, a python IGC subclass, so marking more classes doesn't break them.
   * The hammer test: 4 threads use an `ImageGroundConnectionCopy` of an `OrbitDataImageGroundConnection` (with
     refraction and velocity aberration), its image and masks, the `KeplerOrbit`, a converter, a time table and a
     `QuaternionCamera` at once, each result compared with the serial one.
4. `IgcMapProjected` (the proof): `ic_line`/`ic_sample` become per call locals; a whole-region compute that
   splits rows with `parallel_row_blocks_if_safe` and writes into the caller's array rather than the tile cache.
   Test serial against parallel, under TSan. A python subclass IGC (trampoline) runs serially and gives the
   serial answer.

   Done so far (2026-11-25):
   * `IgcMapProjected::read_double_parallel(Lstart, Sstart, Nline, Nsamp, Number_task = -1)`: blocks of rows with
     `parallel_row_blocks_if_safe({igc_.get(), &mi}, ...)`, each task writing its rows of the returned array
     through `calc_region` (the old `calc`, now writing into the array it is given). The grid's
     `ic_line`/`ic_sample` are locals of `calc_grid`, passed to `interpolate_ic`; the members are gone (the archive
     never saved them). The pixel loops use `mi.ground_coordinate` (the same as `RasterImage::ground_coordinate`
     with the `CalcRaster`'s own copy of the map). The GIL is released; a python IGC's trampoline takes it back
     when the call runs serially. The `AveragedImageGroundConnection` (`Avg_fact > 1`) is made in the constructor,
     not in a task, and isn't marked, so that case runs serially.
   * Tests (`igc_map_projected_synthetic`, now in the TSan list): exactly the serial answer for grid spacings 1, 3,
     7 and 1, 5, 13 or the default number of tasks, and for a subset; an unsafe DEM runs serially (counted) with the
     same answer; python: a python IGC runs serially with the same answer.
   * Found on the way: `IgcMapProjectedMultiBand::calc_grid`'s fallback (a grid corner without an image coordinate)
     looped `data.rows()`/`data.cols()`, which are bands and lines in its band x line x sample array. Fixed, with a
     test (`grid_fallback`, an IGC that fails above a line).
   * From a6's group 3 review: `thread_safety()` is `NOT_THREAD_SAFE` (with a reason) unless Blitz defines
     `BZ_THREADSAFE`, since group 4 turns threads on from a `THREAD_SAFE` answer and configure only warns; the
     group 3 hammer also reads blocks of the image (Blitz's shared reference count), a multiband image, the datum
     and a second converter. So on a Blitz without `BZ_THREADSAFE` (another machine, the Phase 9 wheel build)
     every unit test that expects `THREAD_SAFE` fails. That is intended (the build can't run anything in
     parallel); configure's warning says so.
   * From a6's group 4 review: the parallel read splits the rows in whole rows of grid cells, so no cell's four
     corner `image_coordinate` calls are done by two tasks (with 40 line blocks at grid spacing 100 each cell's
     corners were computed about four times, more IGC work than the serial read); a test counts the IGC calls
     (`read_double_parallel_work`: equal to one task's, for 5, 13 and 1000 tasks, a request starting and ending
     inside a cell). `RestoreThreadPool` restores the thread count it found, and the python test sets 4 threads,
     so its serial run count shows which read used threads.

### 8.7 Archive paths per thread, then the clone helper (M–L)

Status (2026-11-25): the archive path part is done (groups 0 to 5, `2258612be` to group 5; DirChange and `cxx_shelve.py`'s `os.chdir` removed; ECOSTRESS `37c889e`). The MSPI-Shared parts of the AirMSPI classes, and `pickle_serialization_dir`'s new empty-directory case (only the Mspi classes use it), are still to compile and run on rifle's `build-mspi-shared`. The clone helper is groups 6 and 7 (2026-11-25): group 6 is `per_thread_copy(obj, n)` (`Support/per_thread_copy.h`;
one binary string write with the write directory cleared, `n` serial reads with the base directory cleared); group 7
is the `COPYABLE` level (`GEOCAL_COPYABLE`, the walk takes the least safe object, `thread_unsafe_reason` names the
first unsafe object or else the first copyable one, COPYABLE counts as unsafe without serialization) and
`parallel_row_blocks_copied(obj, ...)` (the object for THREAD_SAFE, a copy per task for COPYABLE, serial otherwise).
No class is marked COPYABLE: 8.9 marks what its loops use (the matchers). Copying several roots together is done by
putting them in one holder; a helper for several roots waits until 8.9 needs one.

About 25 classes that open a file named in an archive call `resolve_archive_path` (a6 §4.2 lists them); then the
temporary `DirChange` comes out of `serialize_function.cc` and the `os.chdir` out of `cxx_shelve.py`. Golden
archive tests cover most. Then `per_thread_copy` (evaluation §3.4), for the matchers and `COPYABLE` classes.
Independent of 8.3–8.6, so it can move earlier if the clone approach is wanted sooner. This is the Phase 6 item
carried over; the upstream part (the `DirChange` lines are marked "GEOCAL ONLY" in the rules library) needs a
§12 reminder only if the rules library itself changes.

**Decided (maintainer, 2026-11-25): keep both names.** A loaded object keeps the file name as written and the
path it resolved, as follows:
* `ArchivePath` (geocal, `Support/`): one member per file name, holding `written()` (as given to the
  constructor or read from the archive) and `resolved()` (what is opened: an absolute name as it is, a relative
  one joined to the directory of the archive being read on this thread, or the current directory when none is;
  not normalized, so `..` is left to the OS and `/vsizip//abs` keeps its `//`). So any object made during a load,
  including one a `load()` builds from a name, finds its files as DirChange did. Classes open and reopen
  `resolved()` only; `file_name()` keeps returning the name as written (as today), with `resolved_file_name()`
  beside it, also in python. GDAL names: `DRIVER:"file"rest` resolves the quoted file; other `:` names aren't
  paths unless a file of that name exists; `<...` (inline VRT) isn't. Libraries that take only files (libtiff,
  VICAR, IBIS) pass `Always_path`. Error messages use `description()` (both names).
* Saving (`archive_save_path`, rules library): an absolute written name as it is; a relative one as it is if it
  still names the same file from the directory being written (load and save in place gives the same names);
  otherwise relative to that directory comparing physical paths (`weakly_canonical`, so a symlinked directory
  doesn't give a name climbing to the root), or absolute when there is no write directory, the paths can't be
  resolved, or only `/` is in common. The rules library has a per thread "archive write directory" set by
  `write_file`; string writes leave it as it is (empty at the top level, so copies and pickles get absolute names;
  a nested string write inside a file write, e.g. a python subclass part, gets the file's directory, so it moves
  with the file). `per_thread_copy` clears it explicitly. An upstream change, §12 reminder.
* The archive format is unchanged (still one string per name), so old archives load, and archives written by the
  new code load in old code when they don't move. The golden archives hold absolute names; the ECOSTRESS ones use
  `HDF5:"/abs/f.h5"://...` (checked 2026-11-25, a6's review of groups 0-1).
* Tests (`archive_path_test.cc`): resolution, kinds, save names (another directory, in place, root only, a cleared
  write directory, per thread), symlinks, and GDAL/GdalDem round trips (same directory, another, a string, a moved
  archive).
* Python: `cxx_shelve.py` sets the base directory (bound in python) instead of `os.chdir`; find the python
  classes that open files when unpickled (in `.xml`/`.bin` python subclass parts and `.json`), and resolve their
  names the same way. `extra_python_init.py` is read from the archive's directory explicitly. Bind the write
  directory, and have `write_shelve` set it for a `.json` (which goes through pickle), so `.json` shelves stay
  movable like `.xml` ones (a6). A test: a python subclass holding a `GdalRasterImage`, written to `.xml` in
  another directory, then moved.

### 8.8 Tile store (L, 1–2 weeks)

Evaluation §3.7, one commit each: the store (on `PerThread`), `TiledFile`, the GDAL lock, `RasterMultifile`,
`CalcRaster`. The GDAL lock is per dataset; the objects hold a bare `shared_ptr<GDALDataset>`, so decide first
between a wrapper and a side table keyed by dataset. `GDALGetThreadSafeDataset` is read only and not for every
driver (the VICAR plugin is doubtful). `CalcRaster`'s protected `data` member, written by `calc`, becomes per task:
an API change that breaks ECOSTRESS's subclasses and python subclasses, so fix ECOSTRESS on its `geocal_2.0`
branch in the same session and say it in the release notes.
`DoughnutAverage::input_data` (from 8.3) goes with `data`. `VicarLiteFile`'s non mapped reads get a per file mutex. Benchmark the single thread hit path before and after;
it must not get slower beyond noise. `TiledFile::read_ptr` (left by 7a.3) goes here if one buffer type helps.
`ThreadPool` joins its threads after every call, so a worker's `PerThread` value (a tile front) lasts one
parallel call (a6's 8.5a review). Measure whether that matters (e.g. python calling a parallel function once per
image tile) before choosing; the alternative, a pool that keeps its threads, loses "no threads between calls"
(fork safe) and needs an atfork reset. Fronts of a large T: the owner calls `trim()` or `clear()` when done.
Also profile the per call locks 8.5 added on shared read paths: `OrbitQuaternionList::check_lazy_evaluation`
takes one mutex per orbit twice per `orbit_data` (every `Ipi` root search evaluation, all workers); if it limits
scaling, a `shared_mutex` or a count of null entries so filled lists skip it (a6's group 4 review). Same for
`Ipi`'s three `PerThread` gets per call (group 3). And `AirMspiOrbit::orbit_data_index`, which takes its one mutex on every call, so a cache
lookup can wait behind another thread's GDAL tile read (a6's group 6 review). And `OgrWrapper`'s per thread clones: pool
workers are new per parallel call, so each worker clones all four transformations of each wrapper it uses in every
call, one at a time under the prototype's mutex; cloning each transformation on first use would cut that if the
profile shows it (a6's group 7 review). And 8.6's thread safety walk, done on every `parallel_row_blocks_if_safe`
call and not cacheable (the graph changes): a few thousand virtual calls and a hash set per call on a 1000 IGC
graph, which matters only if python calls a parallel function once per tile (a6's 8.6 plan review). It walks each
object passed separately, so shared parts are walked once per root; one walk over all roots with a shared
visited map fixes that. Optional: keep the last serial run's reason (`ThreadPool::last_serial_reason()`), so a
user sees why without knowing which objects the algorithm passed (a6's group 1 review).

Status (2026-11-26): group 0 done. The timing program is `../geocal-build/phase7/tile_bench/` (`tile_bench.cc`,
`run_bench.sh <label> [rounds]`, results in `result_<label>.txt`; it links the installed `libgeocal`, so run
`make install` first). Baseline (`e859f21b7`, 10 rounds, medians, repeated within 1.5 %): pixel hit 0.090 s, pixel
miss 0.116, `GdalDem` 0.139, `VicarLiteDem` 0.107, `RasterAveraged` per pixel 0.062, `IgcMapProjected` per pixel
0.101 and area 0.105, SRTM multifile 0.094, 10 rasters per pixel 0.075, update write and read 0.058. The `read_ptr`
FlushCache cost was real: small overlapping area reads took 0.34 ms each on a deflate tiled GeoTIFF; fixed first
(`981c39200`, area reads 500 times faster there, 20 times on the strip image, `RasterAveraged` 9 %), and the two
area read cases were then made larger. Compare group 1 with `result_after_readptr.txt` (taken again on an idle
machine before the comparison).

Group 1 (2026-11-26): `SharedTileCache` (`Support/shared_tile_cache.h`) and `RunSerially` (`run_serially.h`);
`TiledFile` takes `Shared_tiles`, which `Gdal` sets for a read only band (`GetAccess()`). Writable files keep their own
tiles. In shared mode the non const `operator()` gives a read only reference (assigning throws), and `write_ptr`
throws. **Timing, and the pass criterion not met:** the comparison needs both libraries built the same way (a
`git archive` of each commit, `configure --without-python-bindings --without-documentation`, own prefix; `ab.sh` in
the timing directory runs them alternately). Build to build layout noise is about +-6 % (`VicarLiteDem`, which doesn't
use `TiledFile`, went from +2.2 % to +7.8 % between two builds of the same change). Steps: first version (thread's
front through `PerThread`) +130 % on pixel hits, 10 rasters 7 times slower (PerThread's 8 entry cache); the first
thread's front kept in the object, found by `std::this_thread::get_id` (a libc call per pixel): +16 %; by
`__builtin_thread_pointer`: +7.6 %; cheaper misses (no PerThread lock or `notify_all` when one thread, the dropped
tile's memory reused): pixel hit +8.0 %, miss +7.7 %, 10 rasters +8.7 %, `GdalDem` +6.6 % (+1.9 % in the run
before), update open write and read +7.5 %, untouched cases -4 % to +8 %. So per pixel costs 2 to 8 %, against the
5 % stated before measuring. Kept as is, for the maintainer to decide: accept it, or plan B (an algorithm fetches its
front once per row), which can come in 8.9 without changing this group. TSan: GDAL's NITF driver has a lock order
inversion of its own (one thread), suppressed in `script/tsan.supp` with the reason.

Group 1 follow-up (a6's review, 2026-11-26): a thread that isn't the owner no longer does a compare and exchange on
every read (only while there is no owner); a ThreadPool task never becomes the owner; the store evicts down to its
capacity, which counts the owner only while it runs (its alive flag), so it shrinks back after a threaded call;
`number_swap_` is atomic; a front prefers an empty entry; `contains` is one unsigned compare per dimension; the
read only write exception is out of line. Threaded timing (`thread_bench.cc`, one in memory shared file read per pixel
by N threads at once): 4.5, 5.8, 6.0, 6.8 ns per pixel for 1, 2, 4, 8 threads, so no contention (the step from 1 to 2
is the PerThread lookup of a non owner). Single thread, two more A/B runs: pixel hit +9.8 % and +15.1 %, 10 rasters
+12 % and +10 %, update write and read +9.4 % and +6.8 %, while untouched cases moved -8 % to +0.3 %: layout noise of
about +-8 % between builds. Tuning stopped there; the criterion question stays with the maintainer.

Group 2, GDAL half (2026-11-26): `gdal_dataset_mutex` (a recursive mutex per dataset in a table; `gdal_dataset_ptr`'s
deleter removes the entry; `GdalBase::lock()` caches the pointer), taken by `Gdal`'s tile reads and writes, flush and
initialize, the `GdalBase` queries, the free `gdal_rpc`/`gdal_has_rpc`/`gdal_map_info` and `gdal_create_copy`'s
source, and `GdalRasterImage`'s band getters, GCPs, `read_all` and overviews. Recursive instead of the plan's re-entry
rule (a6 agreed): `GdalBase` methods call each other and the free functions. Rules in the comment: no dropping the
last reference while locked, never two datasets' locks at once. Marks: `Gdal` at run time (exactly `Gdal<T>`, open,
shared tiles, driver not VRT/VICAR/HDF4/HDF5/netCDF), `GdalRasterImage`, `GdalDem`, `GdalDatum`, `DidDatum`, `Rpc`;
`RasterImageTiledFile`, `DemTiledFile` and `DemMapInfo` list their members. `DemMapInfo::intersect`'s flag was
already per thread. Test suite `gdal_thread`: the marks (update open, created, an object on another's update
dataset, a copyable holder of an update open, VRT, closed) and a hammer (8 threads, pixel and area reads on two
objects sharing one dataset, DEM heights). One finding: a `GdalDem` height through a projected map differs by about
1e-11 m between two objects for the same file, serially and in the library before 8.8 too (the test uses a
tolerance).

Group 2, second half and a6's follow-up (2026-11-26): `VicarLiteFile` needs no mutex (every read is through the read
only memory map; the label stream is closed after opening; a compressed file isn't mapped and its reads throw), so its
mark is a run time check of the access (read only). Marked: `VicarLiteRasterImage`, `VicarLiteDem`, `MemoryDem`,
`DemMapInfoOffset`. a6's follow-up on the GDAL half: DERIVED, KEA and BAG on the deny list (kept by hand, the reason
in the comment); `gdal_metadata<S>` and the two `GdalRasterImage` constructors taking a caller's dataset lock it; the
three plain band getters are unlocked on purpose (commented); flushing a read only dataset (`Gdal::flush`,
`GdalBase::flush`) no longer calls `FlushCache`; the overview band constructor documents that the dataset is the
parent's. Group 2 done.

**Groups (2026-11-26, revised after a6's review):**

0. **Baseline numbers, before any change.** A small timing program kept in the build directory's scratch (not the
   repo), single thread, release build, round robin over 10 rounds on an idle machine (as in the 7a.3 timing).

   The cases:
   - `GdalRasterImage::unchecked_read_double` per pixel (hits and misses);
   - `GdalDem::height_reference_surface`;
   - `VicarLiteDem` (mapped);
   - a per pixel `CalcRaster` read (`IgcMapProjected` or `RasterAveraged`), and an `IgcMapProjected` area read;
   - a `RasterMultifile` DEM;
   - a per pixel loop over more than 8 same type rasters (`PerThread`'s cache holds 8 per front type);
   - repeated small overlapping area reads on a compressed, tiled GeoTIFF (see the `read_ptr` item in group 1);
   - a per pixel write loop and a write then read on an update open (the bypass path must be unchanged).

   **Pass criterion, stated before measuring:** the hit path gains a TLS lookup, so it may be slower. Accept up to
   5 % on the per pixel cases. Past that, plan B is the evaluation's: an algorithm fetches its front once per row
   and reads through it.
1. **The store, on `TiledFile`.**

   Read only and writable objects use different paths:
   - **Read only opens:** a `TileStore<T, D>` of `shared_ptr<const Tile>` plus a `PerThread` front.
   - **Writable objects:** bypass it completely and keep today's vector of tiles, with no `PerThread` (a6: in place
     writes to shared tiles lose writes after an eviction, and leave stale tiles in other threads' fronts, even
     single threaded).
   - `const_reference` becomes `const T&`.
   - If their callers allow it, `write_ptr` and `write` become non-const, so the "F calls only const functions"
     promise needs no exception list.

   Store details:
   - **Per tile loading entry** (built in now, so group 4 reuses the store): a thread whose tile is already in the
     store never waits behind another thread's slow load. A loader callback fills the tile. A load that throws
     removes its entry, and each waiter retries the load itself (and gets the exception if it throws again).
   - **Fronts:** each front entry carries the tile bounds and data pointer, so the hit path doesn't dereference
     the `shared_ptr`. The evicting thread drops the evicted tile from its own front, so serial memory stays as
     today.
   - **Store size:** `Number_tile` plus the number of other live fronts (`PerThread::size() - 1`), not the pool
     size, so serial use keeps 4 tiles.
   - **Exclusive use:** `clear_tile()` clears the store and the fronts and needs exclusive use. AirMspiL1b1File
     uses it, so it goes on the rifle list.
   - **`number_swap`:** counted under the store mutex. The existing exact count assertions are the "single thread
     unchanged" check.
   - **`read_ptr`:** calls only the tile write back, and only when a tile has changed (never, for a read only
     open), instead of the virtual `flush()`. `Gdal::flush` also calls `FlushCache`, which drops GDAL's block
     cache on every area read (a6: suspected; the group 0 case measures it). It may be a fix of its own, before
     the store.
   - **No parallel calls from inside the store:** a thread_local "run serially" scope, set while a thread holds a
     store mutex or a loading entry, makes `parallel_row_blocks` run serially (as it does inside a task). That
     prevents a deadlock between a loading entry and the pool's turn (a6).

   No class is marked in this group. Tests:
   - the single thread tests unchanged;
   - N threads reading random pixels match the serial values, and each tile is loaded once (a counting subclass);
   - a loader that throws, with waiters;
   - a writable object's write then read;
   - TSan.
2. **The backend locks and the first marks.**

   **GDAL lock:** a mutex per dataset, as a side table keyed by `GDALDataset*`. Several geocal objects share one
   dataset, `data_set()` is public, and the helpers that take only a `GDALDataset&` (`gdal_rpc`,
   `gdal_map_info`, the metadata reads) can lock too. Rules:
   - `gdal_dataset_ptr`'s deleter erases the entry. A dataset not made there gets an entry on first use. A reused
     address sharing a mutex only adds waiting.
   - `GdalBase` caches its mutex pointer at initialize, so reads don't take the table's lock.
   - **Re-entry rule:** the public entry points lock and internal helpers don't. The internal helpers take an
     already locked dataset, by a lock argument.
   - `Gdal::initialize` reads band sizes under the lock, since the dataset may already be in use.
   - The lock function is exported. Anything calling GDAL through the public `data_set()` takes the same lock
     (documented).

   **Other locks:**
   - `VicarLiteFile` non mapped reads: a per file mutex.
   - VICAR RTL and HDF5 (geocal's `HdfFile`) stay serial (not marked), so they get no global locks. GDAL's own
     global mutexes in its HDF and netCDF drivers don't cover geocal's `HdfFile` calls; say so in the docs.

   **`DemMapInfo::intersect`:** the flag goes down as an argument (evaluation §3.8), so `DemMapInfo` can be marked.

   **Marks, by run time check** (a custom `thread_safety_self`, not `GEOCAL_THREAD_SAFE`):
   - Read only datasets only. The check tests the dataset (`GetAccess()`), not the constructor flag, since a `Gdal`
     can be handed a dataset another object opened for update. A created file counts as update.
   - Not through a driver on a process wide library: a deny list starting with the VICAR plugin. A VRT is safe
     only if its sources are (documented, not checked).
   - Classes: `GdalRasterImage`, `GdalDem`, `VicarLiteRasterImage`, `VicarLiteDem`, `MemoryDem`,
     `DemMapInfoOffset`, `GdalDatum`, `DidDatum`.

   Hammer tests under TSan. A COPYABLE test class holding an update open `GdalRasterImage` must come out
   NOT_THREAD_SAFE (a copy would open the file for update again; a6's 8.7 groups 6-7 review). The VicarLite and VICAR
   update opens need the same check when they are marked.
3. **`RasterMultifile`.**
   - The table of open files becomes the shared store, so each file is opened once and its `TiledFile` store is
     shared.
   - The front is the last few (bounds, file) entries, including "no file here". A missing file (ocean in SRTM) is
     cached in the front, so a pixel there doesn't take the table lock and a `LocationToFile` query each time.
   - `swap()` returns a reference or pointer into the front, not a `RasterMultifileTile` by value (a `shared_ptr`
     copy per pixel is an atomic write on a shared control block).
   - `mt_scratch` becomes a local.
   - `LocationToFile`'s query: check whether it is const safe, else query under the lock.
   - Mark `SrtmDem`, `CopernicusDem` and the others that only need this.
   **Design agreed with a6 (2026-11-26):**
   - **Key before open:** a cheap virtual maps (line, sample) to the file cell (origin and extent) without opening
     (`LocationToFile`, or the subclass's tile arithmetic); the open then runs under the loading entry for that key,
     so two threads never open the same file. A subclass that can't give a key without opening opens under the store
     lock (and says so).
   - **Negative entries** ("no file here") in their own small table with its own bound, not competing with open files
     for store slots (an ocean scan must not push real files out). An open that throws isn't cached (waiters retry,
     as in group 1); a cached negative with `no_coverage_is_error` still throws on every read.
   - **Fallback files:** one process wide recursive `serial_io_mutex()`, taken for reads of any entry flagged not
     thread safe (RTL fallback, VICAR plugin, other denied driver), and around the open when it may go to the RTL.
     A per multifile mutex is wrong inside one parallel call that uses two multifiles. Lock order: serial mutex, then
     the GDAL dataset lock inside the read; never the reverse, never with the store lock held.
   - `swap()` returns a reference into the front: audit callers that hold one entry across another `swap` in the
     same thread (area reads and interpolation crossing a file boundary); those take a copy of the entry.
   - Audit every subclass's `get_file` for member writes and globals (they now run in several threads at once).
   - **Mark up front:** false in `RasterMultifile`; the exact class only (as `Gdal<T>`), so a python or unknown
     subclass isn't marked; `GdalCartLabMultifile` subclasses always (flagged entries cover denied drivers),
     `VicarCartLabMultifile` subclasses when `favor_memory_mapped`.
   - **Limits to document:** open files at most store + threads x `Number_tile`, and each open `GdalRasterImage` has
     its own tile store and fronts (memory scales the same way); with a large `Number_file` and 10 threads GDAL files
     approach the 1024 descriptor limit.
   - `LocationToFile::find_region` needs no lock (boost's rtree allows concurrent const queries; TSan run anyway).
   - **Timing:** before and after per pixel (`SrtmDem` heights), serial and threaded, with an ocean case (negatives,
     which should get faster).

   **Done (2026-11-26):** as designed. `ThreadFronts<F>` (`Support/thread_fronts.h`) is the owner/PerThread front
   logic taken out of `SharedTileCache`, which now uses it too. `RasterMultifile`: keyed store with opening entries,
   an empty cell table (64) and 4 empty cells per front, `serial_io_mutex()` around every open and the reads of
   flagged files, an unkeyed path (opens one at a time) for classes without `file_cell`, a bounds check when a file's
   own extent differs from its cell (then the unkeyed path). `CartLabMultifile::file_cell` from `LocationToFile`
   (new `find_index`, `any_in_region`); `files_thread_safe()` (GDAL: true, VICAR: `favor_memory_mapped`);
   `GEOCAL_MULTIFILE_THREAD_SAFE(C)` on the concrete data classes; the DEM wrappers marked. `LocationToFile` and
   `ConstantRasterImage` marked (the latter was found by timing: CartLab's fill tiles were read under the serial
   mutex, +39 % where there is no file, until it was marked). Timing against `921874044` (built alike): SRTM heights
   -12 %, no file -18 %, other cases within +-4 %. Threaded (`srtm_thread_bench.cc`): in tiles 47, 51, 52, 85 ns per
   height for 1, 2, 4, 8 threads (6 cores, so 8 share them), no file 56, 78, 76, 136. Tests: keyed and unkeyed
   multifiles from threads, each file opened once, the store shrinks back, an unsafe file's reads serialized (a
   racy counter TSan would report), SRTM synthetic heights from 8 threads.

   **Follow-up (a6's review, 2026-11-26):** the keyed path opens the cell's own file (`get_cell_file`, CartLab's
   `open_one` by index), never a fill tile, and tries every cell covering the pixel in order (`other_file_cell`), as
   the old `get_file` tried every candidate; a pixel no cell's file contains is no coverage (`NoCoverage` again, a6's
   regression), remembered as the largest rectangle around it missing every file (`cut_around`, `clip_no_file`), also
   where files overlap their neighbours by a pixel (a6's coast case). Unkeyed slots carry `keyed = false` (no key
   collision); the store's empty table is gone (the fronts serve them); a flagged file is read under the serial mutex
   only when the multifile itself is marked; an area read wholly in an empty cell is filled at once. Found on the way:
   storing `get_file`'s fill tile for a cell let it shadow a real file it overlapped (the synthetic SRTM tiles,
   threads disagreeing with a serial read, depending on order; the old code had it too). Timing against `921874044`
   (built alike): SRTM -1 %, no file -4 % (the earlier -12 % and -18 % partly came from sharing those fill tiles),
   other cases within +-3 %; threaded 46, 52, 54, 84 ns in tiles, 68, 87, 86, 144 no file (1, 2, 4, 8 threads).
   Left as optional (a6's re-review): a never evicted table of real file extents by key, so a candidate that
   doesn't contain the pixel needn't be opened to find out (worth it only if real data has cells much larger than
   their files); `find_index` and `ranges_in_region` allocate a vector per call (fine with large empty rectangles);
   choosing the front entry only once the file is known to be used (the current choice is harmless).

4. **`CalcRaster` and `CalcRasterMultiBand`, on the group 1 store.**

   **API change:** `calc` takes the output array instead of writing the protected `data`, and `read_double`
   calculates straight into the array it returns (no `data.copy()`). It reaches every C++ subclass: 21 files in
   geocal and ECOSTRESS (fixed on `geocal_2.0` in the same session), plus oco3, emit, and the python subclasses,
   geocal's and downstream. The release note shows the before and after signatures. `DoughnutAverage::input_data`
   goes with it.

   Other points:
   - A python subclass (a trampoline object) doesn't use the waiting entry at all; it is never thread safe anyway.
     Otherwise a python calc holding an entry while releasing the GIL could deadlock with a python reader waiting
     for that entry (a6).
   - The `lstart`/`sstart` "last area read" memo: kept only for `CalcRasterMultiBand`, where the bands re-read the
     same area, as a per thread front trimmed with the store.
   - Mark `IgcMapProjected`, so `read_double_parallel` runs threaded on file images too, and `RasterAveraged` and
     the like as their tests allow.
5. **The profile items listed above.** Measured on a threaded `IgcMapProjected` over a `GdalDem`; each item changes
   only if it shows:
   - `OrbitQuaternionList`'s lock;
   - `Ipi`'s `PerThread` gets;
   - `AirMspiOrbit`;
   - `OgrWrapper` clones;
   - the walk per call (one walk over all roots);
   - `ThreadPool` thread reuse;
   - block reads with `GDALGetThreadSafeDataset`;
   - optional: `last_serial_reason`.

   **Done (2026-11-26), measured without a profiler** (none on frenchpeas): `igcmp_thread_bench.cc` (a threaded
   `IgcMapProjected::read_double_parallel` over a marked `OrbitDataImageGroundConnection` on the USGS `GdalDem` and a
   `GdalRasterImage`, with variants that swap in a `SimpleDem`, a memory image or a geodetic map) and
   `igc_part_bench.cc` (each per pixel call alone, 1, 2, 4 threads). The machine scales 1.97x at 2 threads
   (`cpu_scale.cc`). Two contention points found and fixed, neither on the list: `IgcMapProjected`'s loops took
   `igc_->image()`, `image_mask()` and `ground_mask()` (shared_ptr by value) per pixel, and `QuaternionOrbitData`
   took `position_cf()` (shared_ptr by value) several times per pixel, an atomic count on a control block every
   thread shares: `image_coordinate` went from 1.10x to 1.95x at 2 threads (3.72x at 4). The light variant (no GDAL)
   now scales 1.93x at 2 threads, 4.66x at 8; with the GDAL files and the UTM map, 1.3 to 1.6x at 2 threads, 3.7x at
   8, not from tile misses (64 line tiles made no difference); the runs are noisy. The listed items weren't measured
   one by one: for 8.9, with a profiler (`perf`, to install), and look for more per pixel shared_ptr copies of shared
   members (a grep for accessors returning shared_ptr by value used in loops).

For 8.10's fork list: the store mutexes and loading entries, the dataset lock table, the `VicarLiteFile` mutexes.
(As built: `SharedTileCache`'s and `RasterMultifile`'s store mutexes and condition variables, `gdal_dataset_mutex`'s
table, `serial_io_mutex()`, `VicarOgr`'s conversion mutex; `VicarLiteFile` has none.)

**Rifle list from 8.8:** `AirMspiL1b1File::clear_tile` with shared tiles (it isn't a `Gdal`, so it keeps its own
tiles; check it still behaves); the `UsgsDem` and `Srtm90mDem` marks (MSPI data); the real SRTM tiles under
`ELEV_ROOT` read from threads (`SrtmDem`, files that match their cells, the one pixel overlaps); the GDAL HDF and
VICAR plugin drivers coming out not thread safe; a threaded `IgcMapProjected` timing on a real image.

### 8.9 Algorithms (1–3 days each)

**Maintainer decision (2026-11-26):** try a per row reader (plan B of 8.8): an algorithm fetches its thread's tile
front once per row and reads through it, in the hot per pixel loops (`IgcMapProjected`'s interpolation, the
resampler, ...). Time it against the per pixel path, evaluate, and then decide whether to keep it; it is to be
tried, not skipped. (8.8's per pixel cost, 2 to 10 % single thread, is accepted: the maintainer, 2026-11-26, "if 1 and
2 don't reduce below the 10% penalty ... this will still be acceptable"; two cheap changes to the hit path, a last hit
check and the front's entries inline, are tried at the end of 8.8, kept if they help, and the step goes on either way.
Result, A/B against the library before 8.8 (662467a48): pixel hit +0.3 % (was +10 to +15 %), 10 rasters -5.9 % (was
+10 %), `GdalDem` +1.9 %, miss +10.6 % (column order, so the last hit rarely matches), update open +8.1 % (doesn't use
the store), untouched cases -8 % to +1 %. Kept.)

One at a time, each with a serial versus parallel test and a TSan run: `Resampler::map_values`, ray casting, the
IGC collection loops; tie point collection, whose loop is in python (`tie_point_collect.py`): moving it to C++
with matchers cloned per thread is a step of its own; then what profiling suggests. Python
docs: what can now run in threads.

Before marking a class COPYABLE, go through `GEOCAL_COPYABLE`'s list (results in mutable members, equal starting
state, owned temporary files, update opens). `GeoCalTempFile` is used in `cart_lab_multifile.cc`, `spice_helper.cc`
and `vicar_ogr.cc`: check whether those names are serialized. `parallel_row_blocks_copied` makes its copies on every
call (one write, min(tasks, threads) reads); if a loop calls it once per tile, add an overload taking copies the
caller made once. A COPYABLE graph also duplicates its thread safe parts (a `MemoryRasterImage` next to a matcher);
if that shows, keep those out of the copied object and capture them in f (a6's 8.7 groups 6-7 review).

**8.9 status (2026-11-26).** `b6e1f34eb` (and the a6 follow-up): a `perf` profile of the threaded `IgcMapProjected`
(`pixi exec --spec linux-perf perf record --call-graph dwarf`; the library has no frame pointers) showed the per pixel
cost in UTM conversions: a `shared_ptr<OgrWrapper>` copy per `OgrCoordinate` made only to read x, y, and
`DemMapInfo::surface_point` going to latitude and longitude and back (two GDAL transforms, each taking GDAL's global
mutex in `OSRGetProjTLSContext`). 1 thread 0.38 -> 0.26 s, 8 threads 0.10 -> 0.075 s. Left: (a) GDAL's per
`Transform` lock, one transform per pixel; avoiding it means calling PROJ directly with a context per thread (and
OGR's axis order and unit handling), not done. (b) The shortcut needs the same `OgrWrapper` object (pointer compare),
as the old one did: a map read from another file in the same UTM zone still pays two transforms per pixel; if that
matters, `IgcMapProjected` could check `is_same` once per calc and hand x, y to the DEM (a6).

**Per row reader (plan B, the maintainer's decision), tried.** `RasterImage::reader()` / `RasterImage::Reader`
(`unchecked_read_double`, `unchecked_interpolate`), over `TiledFileBase::reader()` (an inline bilinear interpolation)
and `SharedTileCache::Reader` (the thread's front found once); a `RasterImageTiledFile` overrides it, other images
get one calling the image. `IgcMapProjected` makes one per calc. Timing (`tile_bench/reader_bench.cc`, a bilinear
interpolation at every pixel of a read only `GdalRasterImage`, one reader per row): plain GeoTIFF 40 -> 14 ns on the
owner thread, 57-90 -> 14-28 ns on 1-8 worker threads; deflate tiled 58-111 -> 31-81 ns; `MemoryRasterImage` 9.7 ->
10.2 ns (one more virtual call). Whole programs, A/B of builds made alike (bench-ref4 at `cb4029d10`, bench-new4):
`IgcMapProjected` with and without a grid within noise (1 thread +0.4 % and -1.1 %; 2 threads -14 % and -8 %, noisy);
`tile_bench` cases the reader doesn't touch -2 to +14 % (layout noise, e.g. `gdal_update_write_read` +14 %). So: a
large gain where per pixel reads dominate a loop, none visible in `IgcMapProjected` (the coordinate conversions
dominate it). The resampler reads its data with one `read_double`, no per pixel reads, so it has nothing to gain.
`GeometricModelImage` (a cheap model, then an interpolation per pixel; `tile_bench/geomodel_bench.cc`, whole image
read in one thread): plain GeoTIFF 0.130 -> 0.084 s (-35 %), deflate tiled 0.153 -> 0.111 s (-27 %), same values.
**Maintainer decision (2026-11-26): keep the reader and use it more widely** (where per pixel reads dominate a
loop). Next: `SubRasterImage::reader` (inner reader plus offsets; the common wrapper), then the other per pixel loops
and wrappers as the profile shows (`RasterMultifile` gains most, but its reader must handle the file changing within a
row; a6). a6's review notes are in `d68b40462` (a reader across a clear is undefined behaviour; a subclass overriding
`unchecked_read_double` must override `reader`).

**Ray casting.** `RayCaster::subset` / `position_step` / `subset_thread_safety` (default: can't split), implemented by
`IgcRayCaster`; `RayCasterResampler::ray_cast_step(Res, Number_task)` casts the parts in the `ThreadPool` (GIL released
in python), `ray_caster_project(..., number_task=...)`. Default 1, serial. A part starts its own intersection guesses
(the caster seeds each line from the last), so a ray near a map pixel edge can land one pixel over, as with the
existing process pool. `ray_caster_project` on a 3000 line test image: 0.24 s at 1 thread, 0.15 s at 2, 0.10 s at 4
and 8 (the final radiance step is serial). `ray_cast_ground_coordinate` (C++, used only by tests) left serial.

**IGC collection loops.** The C++ loops over a collection (`TiePoint::ic_pred`, `IgcCollection` helpers) are a few
calls per tie point; the real one is `SimultaneousBundleAdjustment`'s collinearity equations and jacobian, a python
loop with one C++ call per image location (frame camera: 1 us a residual, 31 us a jacobian; ~27000 locations for 30
images). New `TiePointCollection::collinearity_residual` / `collinearity_residual_jacobian(Igccol, Ground_location,
Number_task)`: all locations in one call, tie points split over the pool if the collection and the ground locations are
thread safe (else serial, counted); the SBA's python assembles the sparse rows with numpy (`_coo_helper.add`).
Weighted with `* (1 / sigma)` as the python did, so the SBA's equations and jacobian are bit for bit the same (checked
against the old module on 6 and 30 image cases, serial and threaded, `hold_gcp_fixed` both ways). Marked:
`IgcArray`, `IgcCollectionOrbitData`, `IgcCollectionRollingShutter` (8.6 left them for this; `subset()` the
documented exception). Not marked: `IgcRollingShutter` (its const paths not reviewed), `IgcMultiplePass`,
`AirMspiIgcCollection`, ECOSTRESS's. `tp_index_to_parameter_index` was quadratic (precomputed now). 30 images,
27324 locations, one equations + jacobian step: 2.97 s -> 1.43 s serial -> 0.53 s at 8 threads (hold_gcp_fixed: 4.44
-> 1.36 -> 0.54). `HdfOrbit` isn't marked, so an SBA on one runs serially (still the 2x serial gain).

**Tie point collection.** `TiePointCollect.tie_point` spent about 2/3 of its time in `ImageToImageMatch.match` (C++,
~2 ms a call on the stereo test data) and 1/3 in python's `RayIntersect3`. New `image_to_image_match_all(Itoim, Ic1,
Number_task)`: every point against every match, split over the pool when all the matches are thread safe; a match
throwing a geocal Exception/runtime_error is flagged -1 (python skips the point, as `TiePointWrap` did). The matchers
were made thread safe by making their scratch members locals of `match` (cheaper than the planned per thread clones:
allocating small arrays is nothing next to 2 ms). `tie_point_grid` without a pool uses it (`number_task`); tie points
and diagnostics are the same as point by point (python test, with and without a reference image). Marked: the
matchers, the two `ImageToImageMatch`es, `RpcImageGroundConnection`, `MapInfoImageGroundConnection` (rifle had
noted the RPC one). Left: the ray intersection (python, ~1/3 of the time).

**Rifle results after 8.8 (merged `2166a8874`).** Clean apart from an AirMSPI fix (empty base directory). Its
TODO, `DatumGeoid96` (the default `SrtmDem` was unsafe only through it): done, read through `VicarLiteRasterImage`
(memory mapped, 52 MB file not loaded) when uncompressed. Rifle also noted `RpcImageGroundConnection` unmarked (done
with the tie point work). Still open from it: an `IgcMapProjected` threaded comparison on a real image with relief
(needs an orbit over SRTM land), and the AirMSPI classes under TSan.

**8.9 done (2026-11-26).** Done: the per pixel profile and the UTM contention fix; the per row reader (kept, and used
by `IgcMapProjected`, `GeometricModelImage`, `SubRasterImage`, shared tile `CalcRaster`); ray casting; the SBA's
collinearity equations; tie point matching; `DatumGeoid96`; the python docs page (`python/doc/threads.rst`). Left
(optional, for when a profile asks): a reader for `RasterMultifile` (must handle the file changing within a row);
tie point collection's ray intersection (python, ~1/3 of `tie_point`); `IgcArray::collinearity_residual_jacobian`'s
per call column offsets (a6). Also from 8.9: the EMIT VRT/VICAR plugin problem, fixed in geocal
(`create_subset_file`) and in vicar-gdalplugin 1.14 (the envs require it; gcc14 has a source build, see
`env/README.md`); `gdal_3_10_to_3_13_review.md` lists the other GDAL changes to test.

### 8.10 Close

**Done 2026-11-27.** The closing rifle run was clean (`phase8_rifle_results3.md`): both builds 222/222, TSan 42/42,
the VICAR plugin 1.14 right under GDAL's threaded VRT reads, a threaded `IgcMapProjected` over the default `SrtmDem`
exact and 6x faster at 8 threads. Phase 8 is done.

- `VicarFile` reads should take `serial_io_mutex()` too (8.8 group 3), so a thread using a `VicarFile` is covered while
  a parallel call reads a multifile's RTL fallback file. Until then: `VicarFile` one thread at a time, and not during
  a parallel call that may fall back to the RTL (a6).
  **Done** (2026-11-26): every `VicarFile` function that calls the RTL holds `serial_io_mutex()`; `VicarOgr`'s
  `VicarFile` conversions take it before their own mutex (TSan found the inversion: `to_vicar` held the conversion
  mutex and then `label_set` took `serial_io_mutex`). The plugin's 1.14 lock is separate (another library).

- Tests that check "same result for any thread count" on a DEM read through a projected map (a UTM `GdalDem`) must
  compare runs on the same object, or use a tolerance: two objects for the same file differ by about 1e-11 m, serially
  (found in 8.8 group 2, a6).

Rewrite the evaluation's §3.5 for nanobind; update the "Thread safety:" comments; a rifle run (MSP, AirMSPI,
HDF and JPL data under the threaded code); release notes. In the "not done, and why" list: the nanobind type
registry (`cxx_python_rules/nanobind/type_registry.h:72`) is written by each extension module's import, safe
while workers don't convert to python and import holds the GIL, real only with free-threaded python; and the
documented rule that python's `os.chdir` (`local_target.py:416,433`, `vicar_interface.py:180,225`,
`tempdir.py:104,107`; the program `bin/mars_generate_rsm:232,264`) changes the directory under any C++ running with the GIL released. The fork list: a mutex
held by another thread at a fork stays locked in the child (the pool's turn mutex, `PerThread`'s table lock, the
other leaf mutexes; the SPICE lock is reset by its atfork handler). Dead code to clean up before marking (8.6): `SensrbCamera`'s `mutable max_*` and `fill_in_max`, all uses commented out. `OrbitCorrection::orb_uncorr` is a public member, and `pos_corr_is_cf` isn't recomputed if it is assigned (as before 8.5): make it private, or document it (a6's 8.5 group 2 review).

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
