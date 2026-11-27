Running in threads
==================

GeoCal 2.0 can run some of its algorithms in several threads at once, in
C++ (so without python's GIL). This page says what runs in threads, how to
control it, and when it falls back to running in one thread.

The thread pool
---------------

All the threaded algorithms share one pool of threads,
``ThreadPool.thread_pool()``. Its size sets how many threads they use::

    from geocal import ThreadPool
    ThreadPool.thread_pool().number_thread = 8

The default is 10. The threads are only started the first time the pool is
used. Most threaded functions take a ``number_task`` (``Number_task`` in
the C++ names) argument, the number of pieces the work is split into: ``1``
runs in the calling thread, ``-1`` means 4 times the number of threads. The
pool then works through the pieces with its threads.

The threaded calls release the GIL while they run, so other python threads
keep running. Two python threads can call threaded functions at the same
time: the second waits for the first to finish, then has the whole pool.

What runs in threads
--------------------

* ``Resampler``: the constructors, ``resample_field``, ``determine_range``
  and ``create_from_lat_lon``. Threaded by default (``Number_task=-1``).
* ``array_local_median`` and ``linear_gradient_bad_pixel_detection``: the
  caller gives the number of tasks.
* ``IgcMapProjected.read_double_parallel``: threaded by default
  (``Number_task=-1``); ``read_double`` is serial.
* ``RayCasterResampler.ray_cast_step`` and ``ray_caster_project``: serial by
  default (``number_task=1``).
* ``SimultaneousBundleAdjustment(..., number_task=...)``, for the
  collinearity equations and their jacobian: serial by default.
* ``TiePointCollect.tie_point_grid(..., number_task=...)``, for the image
  matching: serial by default; a multiprocessing ``pool``, if given, is
  used instead.
* The functions these use, ``TiePointCollection.collinearity_residual``,
  ``collinearity_residual_jacobian`` and ``image_to_image_match_all``:
  serial by default.

The results don't depend on the number of tasks, with one exception: ray
casting starts its intersection guesses again in each piece, so a ray near
a map pixel edge can land one pixel away from a serial cast (as with
``ray_caster_project``'s process pool).

When it runs in one thread instead
----------------------------------

A threaded call only uses threads if every object it is given, and
everything those objects hold, is marked thread safe. Otherwise it runs in
the calling thread, with the same answer, only slower. This is opt in:
a class is not thread safe unless it is marked. You can ask::

    from geocal import thread_safety, thread_unsafe_reason, ThreadSafety
    thread_safety(igc) == ThreadSafety.THREAD_SAFE
    print(thread_unsafe_reason(igc))   # which object isn't, and how it is reached

``ThreadPool.serial_run_count()`` counts the calls that ran serially for
this reason, so you can tell without timing it.

Things that are never thread safe:

* **A python subclass of a geocal class** (a python ``Camera``, ``Orbit``,
  ``Dem``, ``IgcCollection``, ...). Its methods are python, which can't run
  in the pool's threads. A python class that only adds methods to a C++
  class and overrides none of its C++ functions (``VicarImageGroundConnection``
  is an example) is the C++ class, and counts as it.
* **Some GDAL drivers.** A ``GdalRasterImage`` or ``GdalDem`` opened read
  only is thread safe, except for files read through the VRT, DERIVED,
  VICAR, HDF4, HDF5, netCDF, KEA and BAG drivers.
* **Files read with the VICAR RTL** (``VicarRasterImage``, ``VicarFile``).
  ``VicarLiteRasterImage`` (memory mapped, uncompressed files) is thread
  safe.
* Classes not yet marked, in geocal or downstream. ``HdfOrbit`` and
  ``IgcRollingShutter`` are two examples.

GDAL's own threads
------------------

Separately from geocal's pool, GDAL 3.10 and later can read the sources of
a VRT in its own threads: when one read is at least 1,000,000 pixels and two
or more non-overlapping sources contribute to it (``VRT_NUM_THREADS``,
default all CPUs, sets how many). VICAR GDAL plugins before 1.14 aren't thread
safe, so such a read of a VRT over VICAR files can fail or silently give
wrong pixels. Use vicar-gdalplugin 1.14 or later (geocal's environments
require it), or set ``VRT_NUM_THREADS=1`` (as an environment variable, or
``gdal.SetConfigOption``) when reading such VRTs with an older plugin. A VRT
with one source per band (``gdalbuildvrt -separate``) is never read this way.
``CartLabMultifile.create_subset_file`` reads its VRT in one thread itself.
