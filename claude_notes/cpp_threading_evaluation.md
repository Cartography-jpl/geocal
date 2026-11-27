# Evaluation: more multithreading in the GeoCal C++ code

Status: evaluation only (2026-11-09). Nothing here is implemented yet.
Scheduled as Phase 8 of `cpp_modernization_and_library_plan.md`, after all
the other phases. The detailed plan is deferred until then; when starting,
redo the searches here against the code as it is at that point, since the
earlier phases will have changed much of it.

Question: how thread safe is the C++ code today, how thread safe are the
third party libraries it uses, can most of it be made thread safe easily,
and how big is the job?

Short answer: the low level math (coordinates, quaternions, AutoDerivative,
Blitz arrays, GSL with per call workspaces) is already safe to use from
several threads. Almost everything above that (orbits, cameras, IGCs, DEMs,
raster images) is *not* safe to share between threads, because of lazy
caches in `const` functions, and because the I/O libraries under them
(GDAL, SPICE, VICAR) aren't. Making every class internally thread safe is a
big job with a real performance cost and not worth it. The practical
approach is:

1. Fix the small number of process wide hazards (statics, SPICE) so that
   *separate* objects can be used in separate threads. A few days of work.
2. Make the cheap lazy caches in the hot read only path (orbit, camera, map
   info) safe, so a shared orbit/camera can be used. About a week.
3. Mark thread safety per class, opt-in, in a way that a subclass doesn't
   inherit (so downstream and python subclasses are never assumed safe),
   and combine it over composite objects (§3.6). Algorithms run serially
   when anything in the graph isn't marked.
4. Give the internal tile caches (`TiledFile`, `RasterMultifile`,
   `CalcRaster`) a shared tile store plus a small per thread front of
   pointers into it, so the per pixel path takes no lock and each tile is
   still loaded only once (§3.7). This makes DEMs, datums and read only
   images safe to share (§3.8).
5. For the remaining objects with real scratch state (matchers,
   `DemMatch`, ray caster) use one object per thread, made by cloning. The
   serialization support we already have (254 `GEOCAL_IMPLEMENT` classes)
   gives a generic deep clone almost for free.
6. Then parallelize individual algorithms one at a time, the way the
   Resampler was done (`resampler_threading_plan.md`), each with a serial
   vs. parallel unit test.

Steps 1-5 together are roughly 5 weeks, plus about 1-3 days per
algorithm converted in step 6.

## 1. What we have now

* `ThreadPool` (`lib/GeoCalCore/Support/geocal_thread_pool.h`): one global
  boost::asio pool, threads started lazily and joined in
  `wait_tasks_finish` (so no idle threads when python forks), exceptions
  rethrown in the caller, nested and concurrent use detected and turned
  into an `Exception`. `parallel_row_blocks` is the normal way to use it.
  `number_thread()` (default 10) is the single user facing knob, SWIG
  wrapped.
* Users: `Resampler` (7 parallel loops), `local_median`,
  `linear_gradient_bad_pixel_detection` (`misc_array_function.cc`). All of
  these work on plain Blitz arrays, not on shared geocal objects. The
  Resampler plan explicitly skipped `map_values` because
  `OgrCoordinateConverter` and tiled `Dem`s are not thread safe.
* OpenMP is not actually enabled: `geocal.am` uses `$(OPENMP_CFLAGS)` but
  `configure.ac` never calls `AC_OPENMP`. The Resampler plan compared the
  two and chose ThreadPool (one knob, fork safety, exceptions). That
  reasoning still applies; this document assumes ThreadPool.
* The build uses `-pthread` (so `_REENTRANT` is defined).
* SWIG wrappers are built without `-threads`, so the GIL is held during
  every C++ call. Parallelism from python today is done with
  `multiprocessing` (`parallel_process.py`, `tie_point_collect.py`,
  `dem_generate.py`, `feature_detector_extension.py`,
  `ray_caster_resampler_extension.py`), which sidesteps thread safety
  entirely by copying the process.

## 2. Third party libraries

| Library | Thread safe? | Effect on geocal |
|---|---|---|
| Blitz++ 1.0.2 (pixi env) | Built with `BZ_THREADSAFE`. With `-pthread` it uses a pthread mutex per `MemoryBlock` for the reference count. Element access is unsynchronized (normal). | Copying/sharing arrays across threads is safe. Cost: every array copy/destroy locks a mutex. `AutoDerivative` carries a Blitz gradient array, so derivative heavy code does a malloc + mutex per temporary; this may limit scaling (and malloc contention). Not a correctness problem. The afids built blitz (`*_1000`) hasn't been checked; the modernization plan (T7.4) already has a configure check for this. |
| Boost (1.84) | `shared_ptr` refcounts are atomic. Serialization is fine per archive, but type registration singletons are set up at static init. | Fine. Note `serialize_read_generic` uses `DirChange` (`chdir`), which is process wide (already listed in `cpp_modernization_and_library_plan.md`). Loading archives must not happen in worker threads until that is fixed. |
| GSL | Thread safe as long as each thread has its own workspace. The error handler is global, but we turn it off once (`gsl_set_error_handler_off`, `geocal_exception.h`). | `GslFsolver`, `geocal_gsl_fit` allocate per call. Fine. |
| CSPICE | **Not thread safe at all** (f2c translated Fortran, global state, global error status, kernel pool). | The biggest issue, see §3.2. It is in the core path, not just in `SpiceOrbit`: `Time::et()`, `Time::acs()`, `Eci::ci_to_cf` and every CI to CF conversion go through it. |
| GDAL 3.11 | A `GDALDataset`/`GDALRasterBand` must not be used from two threads at once; separate datasets in separate threads are fine. GDAL ≥ 3.10 has `GDALGetThreadSafeDataset` (read only, internally one dataset per thread). `OGRCoordinateTransformation` instances are not thread safe (use `Clone()` per thread); `OGRSpatialReference` is only safe for concurrent const use in practice, not by contract. | `GdalRasterImage`/`GdalDem` (via `TiledFile` + `geocal_gdal.h`'s mutable `data_set_`/`raster_band_`) and `OgrCoordinate` must be per thread, or locked. |
| PROJ (through GDAL) | Thread safe with one `PJ_CONTEXT` per thread; GDAL handles that if each thread has its own transformation. | Same as OGR. |
| HDF5 | The pixi env build has `H5_HAVE_THREADSAFE` (one global lock, so calls are serialized, not parallel). The C++ API (`H5::`, used by `hdf_file.cc`) is not covered by the thread safe build guarantee. | `HdfFile` and HDF based orbits/images: one per thread at most, and I/O won't scale. Need to check afids built HDF5 too. |
| FFTW | `fftw_execute` is thread safe, the planner is not. | `PhaseCorrelationMatcher` plans on every `match` call. Already analyzed in `cpp_modernization_and_library_plan.md` §3.5 (recommendation: pocketfft, or `fftw_make_planner_thread_safe()` as an interim fix). |
| VICAR RTL | Not thread safe (global unit table, `zvunit`). | `VicarFile` (and `VicarFile::instance` static counter) must stay on one thread, or behind one global lock. |
| libgeotiff | Per handle. | Statics in `geotiff_file.cc` (below) are the only issue. |
| muparser | Per instance. | Fine. |
| libsdbx (vendored R*-tree, `LocationToFile`) | Mutable tree, queries not documented safe. | `GdalMultiFile`/`CartLabMultifile` per thread. Being replaced by Boost.Geometry R-tree (modernization Phase 2), whose const queries are safe. |
| MSP | Statics in `msp.h`/`igc_msp.cc` (`sds`, `sms`, `cs`, `pes`), and MSP itself is not documented as thread safe. | Leave serial. Optional, JPL only. |
| Python (SWIG directors) | Python code may only run with the GIL held. | Important, see §3.5. |

## 3. GeoCal's own code

I looked for three kinds of hazards: process wide state (statics), `mutable`
members changed in `const` functions (lazy caches and scratch space), and
global library state reached through the code. There are about 110
`mutable` members in 46 files and about 45 non const statics.

### 3.1 Process wide state (must fix for *any* threading of geocal objects)

These break even when each thread uses its own objects.

| Where | What | Fix |
|---|---|---|
| `magnify_bilinear.cc:43,55` | `BilinearIntepolate::ln, smp` are static, set in the loop and read in the stencil. Two `MagnifyBilinear` objects in different threads give wrong answers. | Make them members of a functor/lambda. Easy. |
| `spice_helper.h:64-65` | `SpiceHelper::m[3][3]`, `m2[6][6]` static scratch used to return matrices (`to_fixed` copies out of them). | Return through an argument. Easy, but SPICE itself needs a lock anyway (§3.2). |
| `spice_helper.h:133-134` | `pid`, `kernel_list` (fork detection and reload). | Under the SPICE lock. |
| `ogr_coordinate.h:143-146` | `init_naif_done`, `name_to_naif`, `naif_to_g_or_pc`, `naif_to_cf` lazily filled maps. | `std::call_once`, or a function local static (C++11 guarantees thread safe init). Easy. |
| `geotiff_file.cc:179-238`, `rsm_adjustable_parameter_a.cc:165`, `rsm_direct_covariance_a.cc:195`, `serialize_all_instances.cc:7-8` | `static bool filled_in` + `static vector` lazy init pattern. Racy. | Replace with `static const auto data = []{...}();`. Mechanical. |
| `planet_coordinate.h:50` | `static std::map<int, SpicePlanetConstant> h_map`, filled on demand. | Lock or call_once per body. |
| `iterative_morphological_dilation.h:103` | Static `rand_gen` shared by all instances. | Member, or `thread_local`. |
| `cart_lab/vicar_file.h:335` | `VicarFile::instance` counter. | `std::atomic<int>`, though VICAR is serial anyway. |
| `eci_tod_burl.h:78`, `argus_orbit.h:118`, `geocal_rpc.h:201`, `Time::toolkit_time_interface`, `CartesianFixed::toolkit_coordinate_interface` | Global settings. | Fine if set once before threads start. Document it. |
| `ThreadPool` itself | Nested use throws. | See §4: inner `parallel_row_blocks` should run serially inside a task instead of throwing, otherwise threaded algorithms can't call each other. |
| `DirChange` in archive loading | `chdir` is process wide. | Already planned (per thread base directory). Until then, no serialization loads in worker threads. |

All of this is small, local, and testable: roughly 2-3 days including a
TSan run (§5).

### 3.2 SPICE

SPICE is reached from code that doesn't look SPICE related:

* `Time::et()` and `Time::acs()` (`geocal_time.cc:230,259`) call
  `unitim_c`/`deltet_c`.
* `Eci::ci_to_cf` (`eci.h:72`) and the planet coordinates call
  `toolkit_coordinate_interface->to_fixed`, i.e. `pxform_c`/`sxform_c`.
* `QuaternionOrbitData::fill_in_ci_to_cf` (`orbit.cc:1247`) is called
  lazily whenever an orbit data point is used in an inertial calculation,
  including `QuaternionOrbitData::interpolate` (`orbit.cc:1310`) and the
  orbit constructors that take an `Eci` position (KeplerOrbit, HDF orbits,
  etc.).
* `EciTodBurl` uses `T.et()`/`T.acs()`.

Options:

1. One global (recursive) mutex in `SpiceHelper`, taken by every function
   that calls `*_c`. There are about 33 SPICE calls in `spice_helper.cc`
   plus a few in `geocal_time.cc`, `planet_coordinate.cc`,
   `spice_planet_orbit.h`, `spice_kepler_orbit.cc`, `tle_orbit.cc`
   (`ev2lin_`, which also has static Fortran state). Correct, simple,
   about 1-2 days. SPICE calls then serialize, which is fine when they are
   a small part of the work (one `pxform_c` per orbit time vs. thousands of
   pixel calculations), and bad if a hot loop calls `Time::et()` per pixel.
2. Avoid SPICE in hot loops: e.g. compute `et` from TAI without SPICE
   (the TAI to TDB difference is a smooth formula, which SPICE's `unitim_c`
   evaluates anyway), or precompute CI to CF quaternions on a time grid
   before the parallel region. Do this only where profiling shows lock
   contention.

Recommend option 1 everywhere, plus option 2 as specific hot spots turn up.
The SPICE error state (`spice_error_check`) must be inside the same lock as
the call that set it.

### 3.3 Lazy caches in the read only path (shared orbit/camera/IGC)

The common pattern is a `const` function filling a `mutable` cache. Shared
between threads this is a data race, even when every thread would write the
same value (undefined behavior; in practice usually works for plain
`double`s, crashes for maps, vectors and shared_ptrs).

Cheap to fix (call_once/atomic flag/small mutex, or compute eagerly in the
constructor), and on the main ground to image path:

| Class | Cache | Notes |
|---|---|---|
| `OrbitQuaternionList` (`orbit_quaternion_list.h:170,175`) | `check_lazy_evaluation` assigns a `shared_ptr` into the mutable `std::map` on first use. Base of most real orbits (HDF orbits, ECOSTRESS, etc.). | Real crash risk. Mutex per entry, or a lock around the fill (the common case, already filled, can be a lock free check of an atomic shared_ptr / `std::call_once` per entry). |
| `QuaternionOrbitData` (`orbit.h:549-556`) | `have_ci_to_cf` and the CI quaternions, filled by `fill_in_ci_to_cf`. Shared when the orbit hands out the same object (`OrbitQuaternionList` returns its stored entries, and `interpolate` calls `t2.fill_in_ci_to_cf()` on them). | Compute eagerly when the object is created from CI data, or `call_once`. |
| `CombineOrbit` (`combine_orbit.h:50-53`) | `last_used_index_`, cached orbit pointer, lazy sort via `const_cast`. | Sort in the constructor/add; make the index hint a local or `thread_local`. |
| `Ipi` (`ipi.h:239`) | `last_time`, the starting guess for the next search. | Race, and also makes the result depend on call order. Make it a per call argument or `thread_local`/atomic; check results don't depend on it beyond tolerance. |
| `CameraRadialDistortion`, `SensrbCamera` (`max_r2_filled_in` etc.) | Lazy maximum radius. | Compute in the constructor or call_once. |
| `TleOrbit` (`tle_orbit.h:54-56`) | Lazy elements. | Constructor. |
| `MapInfo` (`map_info.h:277`) | Lazy `resolution_x_/_y_`. | Constructor or call_once. Used everywhere. |
| `OrbitOffsetCorrection` (`orbit_correction.h:47-48`) | Small flags. | Easy. |
| `MspiGimbal`, `GlasGfmCamera` (several caches, `glas_gfm_camera.cc:83,252-256,391-393`) | Lazy setup. | Moderate. |
| `DemMapInfo::outside_dem_is_error_` | Mutable flag. | Check use; probably set only by the user. |
| `SpiceHelper` planet constants (`spice_helper.h:227-229`) | Lazy fill. | Under the SPICE lock. |

Also: the `Observer`/`Observable` mechanism (parameter changes notify
dependent objects). Parameters must not change while a parallel region is
running; that is a usage rule, not something to lock.

This group is about 1 week including tests, and it is what makes the most
common pattern work: many threads calling `igc.image_coordinate(gc)` /
`igc.ground_coordinate(ic, dem)` on a shared IGC, *if* the DEM and image
are per thread or thread safe.

### 3.4 Heavy stateful objects: one per thread

These keep real caches or scratch buffers, and locking them would either
serialize the work or cost a lot:

* `TiledFile` (`tiled_file.h:256,805,807`): the tile cache and `swap()`.
  Base of `GdalRasterImage`, `GdalDem`, `VicarTiledFile`, `MemoryMapArray`
  based classes, etc. Every `elevation()`/`read()` can swap a tile.
* `geocal_gdal.h:276,284`: mutable `GDALDataset`/`GDALRasterBand`.
* `RasterMultifile`, `GdalMultiFile`, `LocationToFile` (tile and R-tree
  state).
* `CalcRaster`, `CalcRasterMultiBand` (`calc_raster.h:43,117-122`): the
  computed tile cache. Base of `IgcMapProjected`, `RasterAveraged`, many
  others. `IgcMapProjected` also has mutable `ic_line/ic_sample` grids.
* `IgcRayCaster` (`result_cache`), `IpiImageGroundConnection`
  (`sc_look_vector_cache`), `IgcCollection*` (`igc_cache` vectors),
  `AirMspiOrbit`, `AirMspiIgcCollection`.
* Matchers: `LsmMatcher`, `CcorrMatcher`, `PhaseCorrelationMatcher` (plus
  FFTW), `DemMatch` (lots of mutable scratch). These are what tie point
  collection would run in parallel.
* `DoughnutAverage`, `IterativeMorphologicalDilation`, `RefractionMsp`
  (mutable scratch doubles).
* `OgrCoordinate`/`OgrCoordinateConverter` (shared
  `OGRCoordinateTransformation`).
* `VicarFile`, `IbisFile`, `HdfFile`, MSP classes: one thread only (the
  libraries underneath are serial).

Possible approaches, from most to least work:

* **Thread safe caches** inside `TiledFile`, `RasterMultifile` and
  `CalcRaster` (recommended for these, see §3.7): a shared tile store with
  a per thread front. The caches are internal and any tile contents give
  the same answer, so nothing outside the class changes. This makes DEMs
  and read only images shareable (§3.8), which matters because one DEM is
  shared by almost every IGC.
* **Clone per thread** (for objects with real scratch state, like the
  matchers, and for `COPYABLE` downstream classes). Each worker gets its own
  copy of the object graph (IGC → orbit, camera, DEM, image). We already
  have deep copy through serialization: `serialize_write_string` /
  `serialize_read_string` on any of the 254 serializable classes, and
  boost serialization preserves sharing inside one archive (an orbit shared
  by several IGCs stays shared within the copy). A small helper
  (`template<class T> std::vector<shared_ptr<T>> per_thread_copy(const
  shared_ptr<T>&, int n)`) is all that is needed. Costs: the time to
  reopen files (GDAL open is cheap), and memory for each copy's tile
  caches. File backed data isn't duplicated in memory; `MemoryDem` and
  `MemoryRasterImage` would be. Blocker: the `DirChange` in archive
  loading (§3.1), which must become per thread or the clones must be made
  serially before the parallel region (fine, since they are only made once
  per call). Python director subclasses can't be cloned this way (§3.5).
* **Leave it serial.** For VICAR, HDF5, MSP, keep it serial.

### 3.5 Python subclasses and the GIL (rewritten for nanobind, 2026-11-26, Phase 8.10)

(The first version of this section was about SWIG directors. Since Phase 6 the bindings are nanobind; this is how
the two issues stand now.)

* **Python implemented C++ classes.** The classes python can subclass and override (`Camera`, `Orbit`,
  `ImageGroundConnection`, `CalcRaster`, `IgcCollection`, ...) are bound with a nanobind trampoline
  (`NB_TRAMPOLINE`, in `cxx_python_rules`). A trampoline's override takes the GIL before calling python, so a C++
  worker reaching one doesn't crash; but it would serialize on the GIL, and it deadlocks if the thread that started
  the parallel call holds the GIL while it waits for the workers. Both are avoided by the marking (§3.6, 8.6): an
  object made from python is the trampoline type, a different type from the marked class, so it reports
  `NOT_THREAD_SAFE`, and a threaded call given one (anywhere in the object graph) runs serially in the calling
  thread. A python class that derives from a C++ class bound without a trampoline (`VicarImageGroundConnection`
  from `RpcImageGroundConnection`) can't override C++ functions; it is the C++ type and counts as it. Each marked
  class has a python test that constructs it from python and checks `THREAD_SAFE`, so a class that later gains a
  trampoline goes visibly serial.
* **Releasing the GIL.** The threaded calls release the GIL (`nb::call_guard<nb::gil_scoped_release>()` or a
  `gil_scoped_release` block in the binding): the `Resampler`, `array_local_median`,
  `linear_gradient_bad_pixel_detection`, `IgcMapProjected.read_double_parallel`, `ray_cast_step`, the SBA's
  `TiePointCollection.collinearity_residual(_jacobian)` and `image_to_image_match_all`. Arguments are converted
  before the release and results after it, with the GIL held. Two python threads may then call threaded functions
  at once: `parallel_row_blocks` makes the second wait its turn for the pool (8.2), and a call from inside a pool
  task runs serially. Two python threads using the same geocal object at once is covered only for marked objects
  through const functions (the marking's contract); otherwise it is the caller's job, as before.
* **Not covered, and why** (8.10 list): nanobind's type registry
  (`cxx_python_rules/nanobind/type_registry.h:72`) is written by each extension module's import; safe while workers
  never convert to python and imports hold the GIL, a problem only with free threaded python (a non-goal,
  modernization plan D9). Python's `os.chdir` (`local_target.py`, `vicar_interface.py`, `tempdir.py`,
  `bin/mars_generate_rsm`) changes the directory under any C++ running with the GIL released; geocal's C++ no longer
  changes directory itself (8.7), and relative names in archives resolve against the archive's directory.

### 3.6 Opt-in thread safety marking (decided: opt-in)

Decision (2026-11-09): thread safety is opt-in. We can't check or enforce
it in downstream code, so an object is treated as not thread safe unless
its exact class says otherwise.

**Making the mark non-inherited.** A plain `virtual bool thread_safe()
const { return true; }` in a geocal class is *inherited* by every
downstream subclass, so an ECOSTRESS `Orbit` derived from
`OrbitQuaternionList` would claim to be safe without anyone having looked
at it. That is opt-out in disguise. The fix is to compare the dynamic type
with the class that made the claim:

    // In GenericObject (virtual base of everything through Printable):
    //   Thread safety level of this object, see ThreadSafety. Default
    //   is not thread safe. Derived classes opt in with
    //   GEOCAL_THREAD_SAFE(Class), which only applies to objects whose
    //   dynamic type is exactly Class, so subclasses must opt in again.
    virtual ThreadSafety thread_safety_self() const
    { return ThreadSafety::NOT_THREAD_SAFE; }

    #define GEOCAL_THREAD_SAFE(C, LEVEL)                                \
      ThreadSafety thread_safety_self() const override                  \
      { return typeid(*this) == typeid(C) ? LEVEL                       \
                                          : ThreadSafety::NOT_THREAD_SAFE; }

`typeid` is only evaluated once per algorithm call, not per pixel, so the
cost doesn't matter. This also handles the python case automatically: a
python subclass is a `SwigDirector_Camera` (etc.), a different type, so it
is never thread safe (§3.5), with no special director check needed.

**Levels.** Two bits are useful, not one:

| Level | Meaning | What an algorithm does |
|---|---|---|
| `NOT_THREAD_SAFE` (default) | Only one thread may use the object. | Run serially. |
| `COPYABLE` | Can't be shared, but a copy made with `thread_copy()` (default: serialization round trip, §3.4) can be used in another thread at the same time as the original. | Make one copy per task before the parallel region. |
| `THREAD_SAFE` | `const` functions may be called from several threads at once. | Share it. |

Non-const functions (setting parameters, writing) are never allowed
during a parallel region, whatever the level. That is a usage rule.

**Composite objects.** Most interesting objects are graphs: an IGC holds an
orbit, camera, DEM, image, refraction, time table. The IGC is only as safe
as its parts. So the public function combines its own level with its
members':

    ThreadSafety thread_safety() const  // non virtual, in GenericObject
    { return combine(thread_safety_self(), thread_safety_children()); }

    // Composite classes override this to list their members.
    virtual ThreadSafety thread_safety_children() const
    { return ThreadSafety::THREAD_SAFE; }

    // e.g. OrbitDataImageGroundConnection
    ThreadSafety thread_safety_children() const override
    { return min_level({orb.get(), cam.get(), dem.get(), img.get(), ...}); }

`combine` is the minimum (`NOT_THREAD_SAFE` < `COPYABLE` < `THREAD_SAFE`).
A null member counts as safe. A downstream composite that doesn't override
`thread_safety_children` is still safe in the end, because its own
`thread_safety_self` is `NOT_THREAD_SAFE` unless it opted in, and opting in
is the point where someone has to think about its members.

Alternative for the children, worth noting but not recommended to start
with: every class already lists its members for boost serialization, so a
custom "type collecting" archive could walk the whole graph and check
every polymorphic object's exact type against a registry of safe types.
No per class `thread_safety_children` to maintain, but writing a boost
archive is fiddly, it only sees serialized members, and the explicit
version is easy to review.

**Using it in algorithms.** One helper does the policy, so each
algorithm doesn't repeat it:

    // Like parallel_row_blocks, but F also gets the object to use in
    // that task: Obj itself if it is THREAD_SAFE, a per task copy if
    // COPYABLE (made serially, before the tasks start), and if it is
    // NOT_THREAD_SAFE we run with a single task.
    template<class T, class F>
    void parallel_row_blocks_with(const boost::shared_ptr<T>& Obj,
                                  int Number_row, int Number_task, F f);

A variant takes several objects. Tests: the opt-in macro (a subclass of a
marked class reports `NOT_THREAD_SAFE`), a python subclass reports
`NOT_THREAD_SAFE`, composite combination, and each algorithm giving the
same answer for all three levels.

**Mixed graphs, other options.** Given a graph that is mostly safe with one
unsafe part (say a downstream `Camera`), the helper above copies or
serializes the whole thing. Two refinements, if that turns out to matter:

* A *locking decorator*: `LockedCamera(shared_ptr<Camera>)` forwards every
  call under a mutex and reports `THREAD_SAFE`. The user (or the
  algorithm) wraps the unsafe member, and only calls into it serialize.
  Good for small interfaces called rarely compared with the work done
  (`Datum`, `Refraction`, `Camera` for pushbroom IGCs where the look
  vectors are cached). One decorator class per interface, and `Orbit` and
  `RasterImage` have a lot of virtuals, so only write these where needed.
* Calling a python director under the GIL from a worker thread
  (`PyGILState_Ensure`) would make python objects usable from threads,
  but they'd serialize on the GIL. Not worth it.

Effort: 3-4 days for the enum, macro, `thread_safety_children` in the
composite base classes, the helper, the SWIG exposure (so python can ask
`obj.thread_safety`), and tests. Then marking classes is part of reviewing
each one, which is the work in §3.3, §3.7.

### 3.7 Thread safe caches: TiledFile and friends

Revised 2026-11-09 after review: the first version gave each thread its
own tiles. Threads normally work in the same geographic area, so that
loads and holds most tiles once per thread. The design is now a shared
tile store with a small per thread front.

The `TiledFile` tile cache (`tiled_file.h`) is purely internal: reads
through it give the same answer whichever tiles happen to be loaded. That
means it doesn't need the full "shared mutable state" treatment, only a way
for several threads to use the cache without getting in each other's way.

How it works now: `tile_` is a vector of `Number_tile` (default 4 for
`GdalRasterImage`) tiles, `next_swap_` is round robin. Every single pixel
read calls `swap(Index)`: a linear search over the tiles (a few compares),
and on a miss, write back the tile if changed, then `read_tile` into the
next victim. `const_reference operator()` returns a reference into the
tile. Area reads are different: `read_ptr` (`tiled_file.h:461`) calls
`read_tile` directly and doesn't use the tiles at all.

Ways to make it safe:

1. **One shared cache under a lock.** A `std::shared_mutex`, shared lock on
   the hit path, exclusive on a miss; tiles held by `shared_ptr` so a tile
   can't be freed while someone is reading it. Smallest memory, and a tile
   read by one thread serves the others. But even an uncontended shared
   lock is an atomic read-modify-write on a cache line every thread
   touches, on *every pixel*. With 10-40 threads doing `elevation()` this
   cache line ping-pongs between cores and can be slower than one thread.
   Not recommended for per pixel access.
2. **A cache per thread, each with its own tiles.** The hit path touches
   only memory that thread owns, so it scales. But T threads in the same
   area each load the same tile:

   | Backend | Cost of T threads each loading the same tile |
   |---|---|
   | Memory mapped (`VicarLiteRasterImage`, which `VicarMultiFile`/`SrtmDem` use by default; `MemoryMapArray`) | Nothing. These don't use `TiledFile`, and the pages are shared. |
   | GDAL, one shared dataset | GDAL has its own block cache, so the second read is mostly a copy done under the dataset lock. T copies in memory. |
   | GDAL, one dataset per thread | T opens of each file, and T real reads and decompressions; GDAL's block cache is per dataset. |
   | VICAR RTL | T real reads, all under the global VICAR lock. |
   | `CalcRaster` (`IgcMapProjected` etc.) | T full *calculations* of the tile. By far the worst case. |

   Also `ThreadPool` makes new threads for every parallel call, so the
   caches would start empty on every call unless workers get a stable
   index. Not recommended.
3. **Copy the object per thread** (§3.4). Same duplication as 2, done from
   outside by the algorithm, and it doesn't work well when the object is
   buried in a graph shared by other objects (one DEM shared by several
   IGCs).
4. **Shared tile store plus a per thread front (recommended).** The hit
   path of 2 with the sharing of 1.

**Design.**

* *Shared tile store*, one per object: tile index →
  `shared_ptr<const Tile>`, under a mutex, with the round robin eviction
  we have now. A tile never changes after it is put in the store.
* *Per thread front*: the last few `shared_ptr<const Tile>` this thread
  used for this object. The per pixel hit path looks only at this, so it
  touches no shared cache line.
* *Front miss*: lock the store. If the tile is there, copy the pointer
  (one atomic increment). If not, load it and put it in. To start with,
  hold the store mutex during the load: a second thread wanting the same
  tile waits and then finds it, and the mutex is also the per dataset GDAL
  lock. Later, a per tile "being loaded" entry plus
  `GDALGetThreadSafeDataset` lets different tiles load in parallel.

Each tile is loaded once and held once. A tile dropped from the store
stays alive while some thread's front still points at it, so the reference
`operator()` returns stays valid as long as it does today (until that
thread's next read of the object).

A small reusable template holds the fronts, since the same pattern appears
in `TiledFile`, `RasterMultifile`, `CalcRaster`, `CalcRasterMultiBand`,
and likely `AirMspiOrbit` and the `IgcCollection` caches:

    // Holds one Front per thread for an object. Front is created on
    // first use in a thread.
    template<class Front> class PerThread {
    public:
      Front& get() const;   // this thread's front
      void clear() const;   // e.g. clear_tile(); not during a parallel region
    private:
      const uint64_t id_;   // unique per object, from an atomic counter
      mutable std::mutex m_;
      mutable std::unordered_map<std::thread::id, std::unique_ptr<Front>> c_;
    };

* `get()` first checks a `thread_local` "last object id → Front*" entry
  (a couple of compares, no lock). Only the first access by a thread, or
  after switching between objects, takes `m_` to find or create the
  entry. A small `thread_local` array of the last few (id, Front*) pairs
  handles code that alternates between two or three objects (DEM, datum,
  image) without falling into the locked path. The id is used instead of
  `this` so a new object at a reused address can't pick up a stale
  pointer.
* Every thread gets its own front the same way, pool worker or not. There
  is no special slot for the main thread and no lock on the hit path, so
  serial code pays only the `thread_local` check.
* Thread ids: `ThreadPool` joins its threads after every
  `wait_tasks_finish`, so each parallel call gets new threads. That is
  fine here: the tiles are in the store, so a new thread only has to
  refill a few pointers. Fronts of threads that have exited hold tiles
  alive, so trim the map to live threads at the start of a parallel
  region (or when it grows past a limit). A stable worker index
  (`ThreadPool::thread_index()`) would avoid the map, but is an
  optimization, not a requirement.
* Hit path cost needs measuring. `thread_local` access from a shared
  library is a function call (`__tls_get_addr`) per pixel. Acceptance
  test: a single thread benchmark of `Dem::height_reference_surface` and
  `unchecked_read_double` before and after. If it shows, an algorithm can
  fetch its front once per task and read through that.
* Memory: store size x tile size, plus what the fronts keep alive. The
  worst case (every thread somewhere different) is the same as per thread
  caches, the normal case is close to today's. The store should hold more
  than 4 tiles when threads are used (say `Number_tile` +
  `number_thread()`), since threads at the edges of the area need
  different tiles. Tile size defaults to the GDAL block size
  (`geocal_gdal.h:469`), so it varies a lot: a striped GeoTIFF gives one
  strip per tile, a file with one huge block gives the whole image. Make
  the store size an option.

**What's still shared under this:**

* *The load on a store miss, and every area read.* `read_tile` goes to
  GDAL, VICAR, HDF5 or a memory map. A memory map read (`MemoryMapArray`,
  `VicarLiteFile` mapped data) is safe as is. GDAL datasets aren't: the
  call goes under a per dataset mutex (the store mutex, to start with).
  VICAR RTL and HDF5 need one global lock each, since the libraries are
  process wide. `VicarLiteFile` with `std::fstream` (non mapped) needs a
  per file lock. `read_ptr` needs the same lock, and since it never uses
  the tiles, an algorithm that reads blocks (most image resampling) takes
  the backend lock on every read. That is where `GDALGetThreadSafeDataset`
  (GDAL ≥ 3.10) matters, more than on tile misses.
* *Writes.* An object opened for update stays `NOT_THREAD_SAFE` and uses a
  single cache exactly as now (tiles in the store must not change). The
  `TiledFileReference` write path is unchanged.
* *Counters.* `number_swap_` counts store misses under the store mutex;
  it's diagnostic only.

**The other caches.**

* `RasterMultifile`: the shared level is the table of open files, so each
  file is opened once and its `TiledFile` store is shared by all threads.
  The per thread front is the last few (tile bounds, file) entries;
  `mt_scratch` becomes a local. `Number_file` (4 for `SrtmDem`) is the
  store size and wants to be larger with threads.
* `CalcRaster`/`CalcRasterMultiBand`: needs the per tile "being
  calculated" entry from the start, so two threads wanting the same tile
  calculate it once, and two wanting different tiles don't wait for each
  other. `calc()` writes to the protected `data` member, which 17 C++
  subclasses and the python ones use; either `data` becomes per thread or
  `calc` takes the output array as an argument (allowed on
  `develop_2_0`). The `lstart`/`sstart` "last area read" memo goes in the
  per thread front.

Effort: about 5 days for `PerThread`, the store and `TiledFile` with tests
(single thread unchanged and no slower, N threads reading random pixels
give the same values and each tile is loaded once, TSan clean), 1-2 days
for `RasterMultifile`, and 3-4 days for `CalcRaster`/`CalcRasterMultiBand`.

### 3.8 Does this make DEMs thread safe?

Mostly yes. With §3.7 plus a few small fixes, every commonly used DEM can
be `THREAD_SAFE`:

| Dem | What it needs |
|---|---|
| `DemMapInfo` (base of almost all) | **Must fix:** `DemMapInfo::intersect` (`dem_map_info.cc:313`) temporarily sets the mutable `outside_dem_is_error_` to false and restores it. Two threads intersecting at once race, and one can see the wrong setting. Pass the flag down as an argument to an internal height function instead. Also the `MapInfo` resolution cache (§3.3). |
| `GdalDem`, `MolaDemFile` | `TiledFile` shared store (§3.7) + GDAL lock (or thread safe dataset). |
| `VicarDem` | `TiledFile` shared store + global VICAR lock on reads. Probably fine, since each tile is loaded once. |
| `VicarLiteDem` | Mapped: safe once the `MapInfo` fix is done. Non mapped: per file read lock. |
| `MemoryDem`, `SimpleDem`, `LocalZDem`, `PlanetSimpleDem` | Already safe (read only data), just mark. |
| `SrtmDem`, `CopernicusDem`, `Srtm90mDem`, `UsgsDem`, `TrexDem`/`GdalTrexDem` (multifile) | `RasterMultifile` keeps its own cache of open files (`tile`, `next_swap`, `mt_scratch`, `number_file_read_`, `raster_multifile.cc:61-76`): the table of open files becomes the shared store (§3.7), so each file is opened once and all threads share its tiles. The default is memory mapped VICAR (`Favor_memory_mapped`), which needs no read lock at all. `LocationToFile`'s libsdbx R-tree query (`FindOverlapping` is non const, through a `mutable` tree) needs checking or a lock; the planned move to the Boost.Geometry R-tree makes const queries safe. |
| `DemMapInfoOffset` | Safe if the wrapped DEM is (composite). |
| `SpiceDem` | SPICE lock (§3.2). |
| Datums | `SimpleDatum`, `DidDatum` (memory mapped) safe. `GdalDatum` (a `GdalRasterImage`) and `DatumGeoid96` (a `VicarRasterImage`) get it from the `TiledFile` fix. The DEM is a composite over its datum. |

The same work makes read only `GdalRasterImage`, `VicarRasterImage` and
other `RasterImageTiledFile` images shareable, and with `CalcRaster` done
too, computed images like `IgcMapProjected` and `RasterAveraged` become
safe whenever their inputs are (they're composites; `calc()` itself has to
be safe, which it is if the IGC and input images are).

This changes the earlier recommendation: with thread safe caches, the
clone approach (§3.4) is only needed for things that keep real scratch
state (matchers, `DemMatch`, `IgcRayCaster`) and for downstream classes
marked `COPYABLE`. DEMs, images and most IGCs can simply be shared.

## 4. Infrastructure needed

1. **Nested parallelism policy.** Today a nested `parallel_row_blocks`
   throws. Once more algorithms are threaded, they'll call each other
   (e.g. a threaded `IgcMapProjected` tile calc inside a threaded
   resample). Change `parallel_row_blocks` to run serially when called from
   inside a task (`ThreadPool::in_task` already exists, but is private, so
   add an accessor), and keep the throw
   only for direct `add_task` misuse. Small.
2. **Concurrent use from several C++ threads.** The single global pool can
   be owned by one thread at a time. That is fine while the GIL serializes
   python callers. Fine for now; revisit only if the GIL is released.
3. **Per thread copy helper** (§3.4), and the opt-in marking (§3.6), which also covers directors.
4. **Documentation.** The modernization plan already calls for a "Thread
   safety:" line in every class comment (Phase 1 item 10). This work would
   fill those in for the classes it touches, with three levels: "safe to
   share", "safe to share after construction/settings", "one per thread".
5. **ThreadSanitizer build.** There is no sanitizer option in
   `configure.ac` yet (modernization plan has one planned). A TSan build
   running the threaded unit tests is the only reliable way to find the
   races listed above and ones I've missed. Note TSan needs everything,
   including Blitz's mutexes, to be visible to it; libgomp and the conda
   libraries aren't instrumented, so expect some suppressions. 1-2 days.
6. **Tests.** Same pattern as the Resampler: each threaded algorithm gets a
   test that 1 thread and N threads give identical (or within tolerance)
   results, and a test with a shared object hammered from N threads.

## 5. Where threads would actually help

Candidates, roughly in order of value vs. effort. Each needs profiling first.

| Algorithm | Today | Needs |
|---|---|---|
| `IgcMapProjected` / `IgcMapProjectedMultiBand` (`calc`, `calc_grid`) and other `CalcRaster` subclasses | Serial per tile; python uses `multiprocessing` (`igc_project`, `parallel_process.py`). | Thread over rows inside a tile; shared IGC (§3.3) with shared DEM/image (§3.7-3.8). Probably the biggest user visible win. |
| `RsmGrid::fit`, `RsmRationalPolynomial` fitting | Serial loops calling `igc.image_coordinate` / `ground_coordinate` over a 3D grid. | §3.3 + shared DEM (§3.8). Moderate. |
| `Resampler::map_values` | Skipped in the Resampler work. | Per thread `OgrCoordinate` (Clone the transformation), shared DEM (§3.8). |
| Ray casting (`IgcRayCaster`, `RayCasterResampler`) | python `multiprocessing` in `ray_caster_resampler_extension.py`. | Per thread ray caster (it has `result_cache`). |
| Tie point collection, image matching | python `multiprocessing` (`tie_point_collect.py`). | Per thread matchers, FFTW fix (§2), shared images (§3.7). The collection loop is in python, so moving it into C++ is a separate step. |
| SBA Jacobian (`collinearity_residual_jacobian`, `image_coordinate_jac_*`) | Driven from python (`simultaneous_bundle_adjustment.py`). | Needs a C++ batch entry point (array of points per IGC) to be worth threading; then §3.3. |
| `IgcSimulated`, `RasterAveraged`, other image calcs | Serial. | Shared inputs (§3.7); `CalcRaster` subclasses get the shared tile store. |

The `multiprocessing` users are worth keeping in mind: they already get
parallelism, and C++ threads mainly help by saving memory and process
start up, and by letting code called from a single python process (or from
downstream C++, like ECOSTRESS) go parallel. If threads are added under a
`multiprocessing` pool, the default `number_thread()` (10) times the
number of processes can oversubscribe the machine, as noted in the
Resampler plan.

## 6. Scope estimate

| Step | Work | Estimate |
|---|---|---|
| A. Process wide hazards (§3.1), nested policy (§4.1) | Mechanical, local changes | 2-3 days |
| B. SPICE global lock (§3.2) | One mutex, ~45 call sites | 1-2 days |
| C. TSan build option + first run on existing threaded tests | Build work | 1-2 days |
| D. Lazy caches on the orbit/camera/map path (§3.3) | ~12 classes | ~1 week |
| E. Opt-in marking: enum, macro, composites, `parallel_row_blocks_with`, SWIG, tests (§3.6) | New infrastructure | 3-4 days |
| F. Per thread copy helper + docs (§3.4, §4) | Small helper | 1-2 days |
| G. `PerThread` fronts, shared tile store, `TiledFile`, single thread benchmark (§3.7) | New template, careful tests | ~5 days |
| H. `RasterMultifile`, `CalcRaster`/`CalcRasterMultiBand`, GDAL/VICAR read locks, `DemMapInfo::intersect` fix, mark DEMs and datums (§3.7-3.8) | Several classes | ~1 week |
| I. Each algorithm in §5 | Like the Resampler: profile, thread, test | 1-3 days each; tie point collection and SBA more, because the loop is in python now |

A-H are about 5 weeks and make geocal "safe to thread with the
documented rules", with DEMs and read only images shareable. After that the
value comes from I, one algorithm at a time. A useful earlier stopping
point is A-F plus the `DemMapInfo` fix (about 3 weeks), using clones for
DEMs and images until G-H are done.

So: most of the code *can* be made safe for threading without much
trouble, but not by making each class internally thread safe. The cheap
part is the globals, SPICE and the small lazy caches. The tile caches,
which are the biggest obstacle, can be shared behind a per thread front
because they are purely internal. That leaves only a few classes with real scratch state,
which get one copy per thread, made with the existing serialization.

### 3.9 Fork (added at Phase 8.10, 2026-11-26)

`fork()` in a process with threads copies only the calling thread. A mutex another thread held at the fork stays
locked in the child, and the child hangs the first time it takes it. The rule for geocal: **don't fork while
another thread is inside geocal** (a parallel call running, or a python thread in a call that released the GIL).
Python 3.14's `multiprocessing` uses `forkserver` on Linux by default, which is safe; the risk is an explicit
`"fork"` start method or `os.fork`. The pool's threads are only started when it is first used, and a child that
uses the pool starts its own.

What can be left locked:
* The SPICE lock: handled, a `pthread_atfork` handler takes it before the fork and releases it after
  (`spice_helper.cc`).
* Process wide, not handled: the `ThreadPool`'s `turn_mutex` and `tpool_mutex`, `serial_io_mutex()` (VICAR RTL and
  multifile opens), the `gdal_dataset_mutex` table (`geocal_gdal.cc`), `VicarOgr`'s conversion mutex, `naif_mutex`
  (`ogr_coordinate.cc`), the planet table `h_mutex` (`planet_coordinate.cc`), `PerThread`'s table lock, and the
  vicar-gdalplugin's RTL mutex (1.14).
* Per object (tile stores, `RasterMultifile` stores, orbit and IGC caches, `OgrWrapper` clones, ...): a problem only
  if the child uses that object.

Adding atfork handlers for the process wide ones is possible (take all in a fixed order before the fork, release in
both after), but the order must match every path that nests them (`serial_io_mutex` before `VicarOgr`'s, a dataset
lock before nothing else), and no geocal user has needed fork with threads running. Not done; documented here.

## 7. Risks and open questions

* **Missed races.** The lists above come from searching for `mutable`,
  statics, and library calls; there are surely more (e.g. `const_cast`
  writes, caches in downstream projects' subclasses). TSan is the real
  check.
* **Downstream classes.** ECOSTRESS, OCO-3, MSPI, etc. subclass `Orbit`,
  `Camera`, `ImageGroundConnection`. A threaded geocal algorithm will call
  their code from worker threads. Decided: opt-in, by exact class (§3.6).
  Downstream code gets no speedup until its classes are reviewed and
  marked, and a downstream subclass of a marked geocal class must opt in
  again. The risk left is a downstream class that opts in wrongly.
* **Tile cache hit path cost** (§3.7). The per thread front is found
  through a `thread_local`, on every pixel read. Benchmark single thread
  speed before and after; serial code must not get slower.
* **Area reads** (§3.7) don't use the tile cache, so block reading
  algorithms serialize on the backend lock until GDAL thread safe
  datasets are used.
* **Determinism.** `Ipi::last_time` and similar search hints make results
  depend on call order. Threaded results may differ slightly from serial;
  tests need tolerances, or the hints need to become per call.
* **Blitz/AutoDerivative scaling.** The per array mutex and malloc in
  derivative code may cap speedup for Jacobian work. Measure before
  relying on it; a lock free (atomic) refcount Blitz build is an option.
* **Library builds.** Blitz and HDF5 thread safety was checked only in the
  rifle pixi env (conda-forge). The afids builds (`*_1000`) are unchecked.
* **Memory.** Per thread copies (the clone approach) of
  `MemoryDem`/`MemoryRasterImage` multiply memory by `number_thread()`.
  Tile caches don't, now that tiles are shared (§3.7).

## 8. Review notes (2026-11-09)

The evaluation was checked against the code on frenchpeas. The hazards
listed in §3.1-3.3 and §3.8 are there as described. Changes made from the
review:

* §3.7 was rewritten: per thread tile caches duplicate loading when
  threads work in the same area, so it is now a shared tile store with a
  per thread front. The table in §3.7 option 2 gives the cost that was
  avoided. The summary, §3.4, §3.8, §6 and §7 were updated to match.
* The slot 0 mutex for non pool threads was dropped. It put a lock on
  every pixel read in serial code and protected nothing, since the
  reference `operator()` returns is used after the lock is released.
* Area reads (`TiledFile::read_ptr`) don't use the tile cache, so they
  always take the backend lock (§3.7).
* §3.2: corrected the list of files with direct CSPICE calls.
* §4.1: `ThreadPool::in_task` is private and needs an accessor.
