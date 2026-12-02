# GeoCal 2.0 Release Notes

GeoCal 2.0 is developed on the `develop_2_0` branch. This release
deliberately allows API breaking changes, so code using GeoCal may need
to be updated. Breaking changes are listed first.

This file was started partway through 2.0 development. Earlier changes
on `develop_2_0` (e.g., the C++17 requirement, the directory
reorganization, moving `CombineOrbit` from ecostress-level1) still need
to be added.

## API breaking changes

### C++23 and gcc 14 required

GeoCal is compiled as strict C++23 (`-std=c++23`, no GNU extensions),
so it needs gcc 14 or newer. Code that includes GeoCal headers must be
compiled as C++23 too (C++20 may work but isn't tested). The standard is
chosen in `configure.ac` (`AFIDS_COMMON([23], [noext])`); the shared
`config/m4/afids_common.m4` still defaults to C++17 for other projects.
Systems that need C++17 use the `maintain_1.28` branch.

### Python bindings: nanobind instead of SWIG

The C++ classes reach python through nanobind; SWIG, the `.i` files and the
generated wrappers are gone (so SWIG is no longer needed to build or to
change GeoCal). `from geocal import ...` works as before. What changes:

- The package is `geocal_cxx`, one extension module `geocal_cxx._bindings`;
  `geocal_swig` and its per-file modules (`geocal_swig.auto_derivative`, ...)
  are gone. Old pickles and `.json` shelves that name `geocal_swig` still
  load (a small `geocal_swig` package maps the names). The MSP module is
  `msp_cxx` (was `msp_swig`).
- `isinstance` with a second or virtual C++ base is `False` (nanobind has
  single inheritance): e.g. `isinstance(IpiImageGroundConnection(...),
  ImageGroundConnection)`, `isinstance(camera, WithParameter)`,
  `isinstance(x, GenericObject)`. The methods are all there. The type stubs
  list the C++ bases, so type checkers follow the C++ hierarchy.
- No `.this`, `thisown` or `_v_<name>` helper methods (except where a python
  subclass overrides a property). The same C++ object returned twice is the
  same python object.
- `blitz::Array` arguments and results are numpy arrays (SWIG's
  `BlitzArray_<type>_<rank>` classes are gone); a returned array is a numpy
  view of the C++ array's memory (see "Other changes" for when it keeps the
  C++ object alive). Arrays of `AutoDerivative`
  are (nested) tuples. SWIG's `vector_<number>`/`vector_string` classes are
  gone: pass a list. The bound `Vector_*` classes stay and take a list.
- Functions with several outputs return a tuple (SWIG returned a list).
- Keyword arguments use the C++ parameter names.
- `std::array` arguments of the wrong length or type raise `TypeError`
  (property setters `ValueError`).
- Protected C++ members aren't in python (an `AttributeError`; SWIG bound
  them, and calling one raised `RuntimeError`).
- Exceptions: `RuntimeError` as before, and `TypeError` for C++
  `GeoCal::TypeError` (see "Type check failures") and for a python override
  returning the wrong type. The exception has `cpp_exception` (the C++
  exception, with `stacktrace()`) and `cpp_source` attributes.
- A `weak_ptr` held in C++ to a python subclass object that only python owns
  expires at once.
- `Range` and `rational_int` can be constructed from python. A `Range`
  whose stride is 0, goes the wrong way or doesn't divide the range raises
  `ValueError`, as does `length()` of an open range (`Range()`); Blitz only
  checks these with assertions (an abort, or a division by zero). Raw GDAL
  objects aren't in python: `OgrWrapper.ogr`, `transform`,
  `inverse_transform`, `cf_transform`, `cf_inverse_transform`, the
  constructor and `add_spatial_reference` taking an `OGRSpatialReference`
  (use the WKT constructor), and `GdalBase.raster_band`.
- Docstrings come from the C++ doxygen comments and need doxygen at build
  time.
- configure fails if nanobind isn't found, unless `--without-python-bindings`
  (build only the C++ library); `--without-swig` is gone. `pkg-config`'s
  `swig_cflags` variable and the installed `share/geocal/swig` `.i` files are
  gone, so a downstream project's SWIG wrappers of GeoCal classes have to
  move to nanobind too.

### Python 3.13 required

configure stops with an error for a python older than 3.13. The nanobind
bindings that replace SWIG use `PyErr_GetRaisedException` (3.12) and the
public `Py_IsFinalizing` (3.13). The development environments add
`nanobind` 3.1 and `mdspan` for them.

`GeoCal::Exception` was rewritten (from cxx-python-skeleton): it can take
a `std::format` string (`throw Exception("Line {} out of range", ln);`),
records where it was created (`source_location()`) and a stack trace
(`stacktrace()`, through `std::stacktrace`, linked from `libstdc++exp`
with gcc), copying it can't throw, and stream manipulators carry over
between `<<` calls. The vendored `boost::backtrace` is gone, so
`Exception` no longer derives from it (code that called `boost::trace(e)`
uses `e.stacktrace()`). `range_check`, `range_check_inclusive`,
`range_min_check`, `range_max_check` and `gsl_check` are functions now,
not macros (same calls, still giving the caller's file and line). New
`TypeError` exception class. `Exception`'s `operator<<` is a free function
now, calling the new member `append` (`e << x` is unchanged; code that
called `e.operator<<(x)` uses `e.append(x)`). As a member, long `<<`
chains took hours to compile with gcc's `-fsanitize=undefined`.

The installed `geocal_config.h` now defines only GeoCal's own macros
(`GEOCAL_HAVE_BOOST_SERIALIZATION`, `GEOCAL_VERSION`) and those of the
rules library (`SWIG_MAPPER_NAMESPACE`, `SWIG_HAVE_BOOST_SERIALIZATION`),
so code using GeoCal's headers no longer needs to define the last two
itself. Autoconf's `PACKAGE_*` and `HAVE_*` macros (`HAVE_SPICE`,
`HAVE_GDAL`, ...) are no longer installed: code that tested them through
GeoCal's header needs its own configure checks. `geocal_external_config.h`
still exists and just includes `geocal_config.h`.

Boost 1.84 or newer is required (`configure` used to accept 1.46).
`configure` warns if Blitz++ wasn't built thread safe (`BZ_THREADSAFE`).

Mixing C++17 and C++20 (or later) code in one process can break shared
header-only statics: a function-local `static std::string` is
initialized at load time in C++20 (`constexpr` constructor) but at first
use in C++17, and the dynamic linker merges the copies. This crashed
`Time.parse_time` (and so `import geocal`) after `import osgeo.gdal`,
because the C++17 VICAR GDAL plugin and GeoCal shared Boost.Regex's
statics. GeoCal now uses `std::regex` (and a hand-written parser for MSPI
config files) instead of Boost.Regex, so it no longer shares them. Other
C++17 libraries loaded with GeoCal could have the same kind of problem.

`IfstreamCs`'s comment start is now plain text, not a regular
expression.

### GSL removed; Eigen required

GeoCal no longer uses the GNU Scientific Library (GPL-3.0; GeoCal is
BSD-3). Its linear algebra and the nonlinear solver come from
[Eigen](https://eigen.tuxfamily.org) (header only, `eigen >= 3.4`,
including its `unsupported/Eigen/NonLinearOptimization` module), which is
now **required** (`configure --with-eigen=DIR` if it isn't found in the
conda env or `/usr/include/eigen3`). The quadrature comes from Boost.Math.
GSL is no longer linked by GeoCal or listed in `geocal.pc`; configure
still looks for it only because the optional AFIDS carto library needs it.
Eigen isn't used by any installed header, so code using GeoCal doesn't
need it.

Removed (C++ and Python), with what replaces them:

- `gsl_fit(X, [W,] Y, C, Cov, Chisq)` → `linear_least_squares(X, [W,] Y,
  &Chisq)` in `geocal_linear_algebra.h`, which returns the coefficients
  (no covariance; nothing used it). C++ only.
- `gsl_invert(A)` → `invert(A)` (same header). C++ only.
- `gsl_root(F, Initial, Residual)` (N-D) → `root(F, Initial, Residual)`,
  an overload of the 1-D `root`. Same stopping rule (the first point
  with the sum of |f| below `Residual`). The python default `Residual`
  was 1e-6 and is now 1e-8, as in C++.
- `GslMatrix`, `GslVector` (`geocal_gsl_matrix.h`), `gsl_check` and
  `no_gsl_abort` (`geocal_exception.h`). Importing `geocal` no longer
  turns off GSL's abort-on-error handler, which only mattered to other
  libraries in the same process that call GSL.
- The header `geocal_gsl_root.h` is now `geocal_root.h` (`root`,
  `root_with_derivative` and `root_list` keep their names and
  signatures), and `geocal_gsl_fit.h` is gone.

The results are the same as with GSL to rounding: the quadrature is the
same 10 point Gauss-Legendre rule (identical results), the least squares
fits use the same column balancing and SVD truncation (coefficients
agree to about 1e-14; `Rpc::generate_rpc`'s individual coefficients,
which are strongly correlated, can move more, but its image coordinates
agree to 3e-11 pixel), and the N-D solver is the same MINPACK hybrid
method (`Rpc` and `Rsm` ground coordinates identical in every bit in
the comparison). See claude_notes/modernization_progress_log.md, Phase 3.

### FFTW replaced by pocketfft; `Fftw2d*` renamed `Fft2d*`

GeoCal no longer uses [FFTW](http://www.fftw.org) (GPL-2.0+; it was
optional). The FFTs come from
[pocketfft](https://github.com/mreineck/pocketfft) (BSD-3, the FFT that
numpy and scipy use), a single header included with GeoCal
(`thirdparty/pocketfft`), so there is nothing to install. configure no
longer looks for FFTW (no `--with-fftw`, no "Have FFTW" line), and
`geocal.pc` no longer lists it.

- `PhaseCorrelationMatcher` is always available; before, it raised an
  exception in a build without FFTW (and `picmtch5` wasn't built).
  Its results are the same to rounding: in a comparison over 80 matches
  the positions were identical and the correlation agreed to 1e-16. It
  is about as fast for the usual sizes (template/search 32/32 the same,
  32/64 and 64/128 up to 20% slower) and 4 times faster for 128/256.
- Several `PhaseCorrelationMatcher`s can run in threads at once (FFTW's
  planner wasn't thread safe). One matcher is still for one thread at a
  time (`correlation_last_match` is per object).
- `Fftw2dForward` and `Fftw2dBackward` are renamed `Fft2dForward` and
  `Fft2dBackward` (header `geocal_fft.h`, was `geocal_fftw.h`), with the
  same constructor, `data_in`, `data_out` and `run_fft`. The transform is
  still unnormalized. `run_fft` no longer changes `data_in` (FFTW's could
  destroy it).

### `RasterImage`: the virtual is `read_into` (an `mdspan`), not `read_ptr`

For C++ classes derived from `RasterImage` (python code is unaffected).
The pure virtual

    void read_ptr(int Lstart, int Sstart, int Number_line,
                  int Number_sample, int* Res) const

is replaced by

    void read_into(int Lstart, int Sstart, const RasterView& Res) const

where `RasterView` (`raster_image.h`) is a 2D `mdspan` of `int` with any
(non-negative) strides; the size of the region is its extents
(`Res.extent(0)` lines, `Res.extent(1)` samples), set `Res[i, j]`.
Likewise the virtual `write_ptr` (int and double) is replaced by
`write_from(int Lstart, int Sstart, const ConstRasterView& V)` and
`write_from(..., const ConstRasterViewDouble& V)`. A class that overrides
one `write_from` should add `using RasterImage::write_from;`.

`read_ptr` and `write_ptr` stay, as non-virtual wrappers, so code that
calls them doesn't change; only overrides have to (geocal's 13 and
ECOSTRESS's one are converted). Helpers for implementations, in
`raster_image.h`: `raster_view_blitz(V)` (a blitz array on V's memory, to
assign to or from), and `read_contiguous`/`write_contiguous` for a library
that needs a contiguous row-major buffer (a temporary only when the view
isn't one).

What callers gain: `read_with_pad` reads straight into the middle of its
result, `write` of a strided blitz array (a slice, a transpose) no longer
copies it first, and code can read into part of a bigger buffer. A
`GdalRasterImage` (and any `RasterImageTiledFile`) region of 0 lines or
samples now reads as empty, as for the other images; it threw before.

### `std::optional` and `std::array` instead of the Boost types

C++: `boost::optional` is now `std::optional` (`RsmId::full_number_line`
and `full_number_sample`, `RsmRationalPolynomial::line_fit_error` and
`sample_fit_error`, `read_size<std::optional<T>>` and `write_optional`
in `tre_support.h`). In python nothing changes: an empty value is still
`None`, in and out.

C++: `boost::array` is now `std::array` everywhere in the API (positions,
velocities, look vectors, the `Rpc` coefficients, the `TiledFile` index
arrays, ...). `std::array` has no `assign()` (use `fill()`) and no
`c_array()` (use `data()`).

Python:

- The `Array_double_3`, `Array_double_12`, `Array_double_14`,
  `Array_double_20` and `Array_bool_20` classes are gone. An argument
  that took one takes anything numpy converts to a 1-d array of the right
  length (a list, a tuple, a numpy array), and a value of the wrong
  length raises `ValueError` (`TypeError` where the function is
  overloaded and no overload matches).
- A returned array is a new numpy array (a copy), no longer an
  `Array_double_N` object: `direction` of the look vectors, `pcorr` of the
  orbit corrections, and `size` and `tile_size` of `TiledFileBase_2` (an
  `intp` array; this was an opaque object before).
- The array members that were plain SWIG members, `LocalRcParameter.cf_offset`,
  `LocalRectangularCoordinate.position` and `AirMspiNavData.velocity`,
  `ypr` and `ypr_rate`, are properties like the others (`position` of
  `Ecr`, `look_vector`, the `Rpc` coefficients): reading one gives a
  numpy copy, so `lrc.position[0] = 5` changes the copy, not the object;
  assign the whole array (`lrc.position = [5, y, z]`).
- Setting an array property with a value of the wrong length raises
  `ValueError` (it was a `RuntimeError`) and leaves the property as it was.
- `BoostArrayAutoDerivativeDouble_3` is now `ArrayAutoDerivativeDouble_3`
  (SWIG's `std::array` wrapper: `len()`, iteration, `a[i]`, `a[i] = v`,
  `IndexError` past the end). A list or tuple of three
  `AutoDerivativeDouble` works wherever one is taken, and a returned one
  is a tuple of `AutoDerivativeDouble`: `direction` and `look_vector` of
  the `...WithDerivative` look vectors (`look_vector` was an
  `ArrayAutoDerivativeDouble_1`) and `pcorr_with_derivative`. This lasts
  until the nanobind bindings.
- `SpiceHelper.state_vector(Body_id, Target_name, T, Abcorr="NONE")`
  returns `(position, velocity)`, two numpy arrays; it used to fill two
  `Array_double_3` arguments. Likewise the `double` versions of
  `convert_position_and_velocity(T, Cf, Vel_cf)` and
  `convert_position_and_velocity(T, Ci, Vel_ci)` return the converted
  coordinate and velocity (they could not be called from python before).
- `RsmPolynomial.set_rpc_coeff` works (it raised `SystemError` whatever
  it was given).

Archives are unchanged: old archives load, and an object is written with
the same bytes as before.

### Fixed size matrices are `Matrix<T, D>` (`std::array`), returned by value

C++ only (python is unchanged: `ci_to_cf` and the others still return a
numpy array). `geocal_matrix.h` has `Matrix<T, D>`, a `std::array` of
`std::array` indexed `m[row][column]` like the C array it replaces, and
the functions that filled a `double[3][3]` or `double[6][6]` argument now
return the matrix:

- `CartesianInertial::ci_to_cf(T)` and `ci_to_cf_with_vel(T)`,
  `CartesianFixed::ci_to_cf(T)` and `cf_to_ci_with_vel(T)` (and their
  overrides): `Matrix<double, 3> m = eci.ci_to_cf(t);` instead of
  `double m[3][3]; eci.ci_to_cf(t, m);`. A class deriving from
  `CartesianInertial` or `CartesianFixed` changes its overrides the same
  way.
- `ToolkitCoordinateInterface::to_fixed(Body_id, T)`,
  `to_fixed_with_vel` and `to_inertial_with_vel` likewise.
- `SpiceHelper::conversion_matrix`, `conversion_matrix2`,
  `cartesian_inertial_to_cartesian_fixed`(`2`) and
  `cartesian_fixed_to_cartesian_inertial2` return the matrix;
  `SpiceHelper::m` and `SpiceHelper::m2`, the static buffers they used to
  fill, are gone. `SdpHelper::convert_to_ecr(T)` returns it too.
- `matrix_to_quaternion`, `mul` and `mul_t` take a `Matrix`; `mat_copy`
  and `mat_t_copy` are gone (assign the matrix).
- `LocalRcParameter::cf_to_rc` is a `Matrix<double, 3>`,
  `RsmLowOrderPolynomial`'s coefficients are `std::array<double, 10>`.
  Their archives are unchanged.
- `as_c_array(m)` gives the matrix as the `T[R][C]` C array, for a C
  library that takes one.

Some functions take `const T&` instead of a copy (clang-tidy's
`performance-unnecessary-value-param` and `modernize-pass-by-value`):
callers don't change, but code that names a signature (a function
pointer, `nb::overload_cast<...>`) does, e.g.
`TimeWithDerivative::time_pgs(const AutoDerivative<double>&)` and
`AirMspiOrbit::nav_data(const Time&)`. Virtual functions that take a
`Time` are unchanged.

### `std::shared_ptr` instead of `boost::shared_ptr`

C++: GeoCal uses the standard smart pointers everywhere:
`boost::shared_ptr`, `boost::weak_ptr`, `boost::make_shared` and
`boost::dynamic_pointer_cast` are now `std::shared_ptr`, `std::weak_ptr`,
`std::make_shared` and `std::dynamic_pointer_cast`. Code that uses
GeoCal has to change the same way. `script/boost_to_std_ptr.py` does it:

    python <geocal source>/script/boost_to_std_ptr.py [--dry-run] DIR...

It changes the names and replaces the Boost smart pointer includes with
`<memory>`, and lists what needs a person to look at it
(`boost::scoped_ptr`, `BOOST_SP_*` macros, `using boost::shared_ptr`).
The Boost headers also brought in other standard headers, so a file may
then need one of those included (GeoCal needed one `<vector>`).

`to_ptr` and `const_pointer` (`null_deleter.h`), which make a pointer
that doesn't own the object, now use the aliasing constructor. A pointer
made as `std::shared_ptr<T>(p, null_deleter())` to an object of a class
with `std::enable_shared_from_this` that no `shared_ptr` owns yet takes
over that object's `shared_from_this()`, so use `to_ptr` or
`const_pointer` instead. `const_pointer` gives a pointer to non-const
`T`: only use it where nothing writes through the pointer.

Archives are unchanged: archives written with `boost::shared_ptr` load,
and an object is written with the same bytes as before.

### Type check failures raise `TypeError` instead of `RuntimeError`

Python code that rejects an argument because it has the wrong type now
raises `TypeError`. `TypeError` and `RuntimeError` both derive directly
from `Exception`; neither is a subclass of the other, so
`except RuntimeError:` no longer catches these errors.

Affected:

- `RsmImageSegmentHook` (`geocal_nitf_rsm`), when writing a NITF file
  with an `Rsm` that contains an element or `RsmMultiSection` section of
  an unrecognized type.
- `GlasGfm.create` / `NitfImageSegment.create_glas_gfm` (`glas_gfm`),
  when given an unsupported `ImageGroundConnection` type.
- `IgcMsp.ground_coordinate_dem` (`igc_msp`), when given a `Dem` that
  isn't a `SimpleDem`.

The C++ library's type checks do the same (C++ `GeoCal::TypeError`, a
subclass of `GeoCal::Exception`, which the python bindings turn into
`TypeError`; other C++ errors are still `RuntimeError`):

- `Ecr` from a `GroundCoordinate` that isn't an Earth one (e.g., a
  `Planetocentric` Mars coordinate).
- `DemMatch` with a match that isn't a `SurfaceImageToImageMatch`.
- `OrbitCorrection`, `OrbitOffsetCorrection.orbit_correction_yprt` and the
  NITF `AttCsattb` DES with an orbit that doesn't return
  `QuaternionOrbitData`.

Code catching `RuntimeError` to handle these cases should catch
`TypeError` instead. Note that the generic "this point failed" handlers
in GeoCal (e.g., tie point collection and simultaneous bundle adjustment)
used to silently skip a point when given the wrong `Dem` type for
`IgcMsp`. That error now propagates instead.

### Default arguments are no longer shared between objects

These constructors used a single shared mutable default, so modifying
one object's value changed every other object created with the default.
Each object now gets its own:

- `GlasGfmCoreSet(group=...)`: `sensor_error_parameter_group`
- `GlasGfmGroup(adjustable_parameter=...)`: `adjustable_parameter`

The defaults are now `None`, meaning "create a new empty one".
`VicarInterface.build_command(extra_text=...)` also now defaults to
`None` rather than `[]`, with the same behavior.

### `Resampler` handling of missing coordinates

- The `Mark_missing` argument of the constructors (default -1000) is
  replaced by `Fill_value_threshold` (default: no threshold). A NaN X or Y
  coordinate is always missing. If you pass `Fill_value_threshold`, a point
  is also missing if *either* X or Y is <= the threshold. The old default
  of -1000 meant projected coordinates (e.g., meters) below -1000 were
  treated as fill, which silently dropped part of the data. Code that
  relied on the default to remove fill values like -9999 needs to either
  replace the fill with NaN or pass `Fill_value_threshold`.
- Before, the range of the coverage MapInfo left out points where either
  coordinate was fill, but the points were only marked as unused if both
  were fill. A point with only one fill coordinate could put data in the
  wrong place.
- The `RasterImage` constructor applies the threshold to the coordinates
  *before* interpolating them to the subpixels, so fill values only affect
  the subpixels next to them (the result is NaN, so those subpixels are
  missing). Before, the fill values were interpolated with the good values,
  which gave garbage coordinates near the edge of the fill. The array
  constructor takes coordinates that are already interpolated, so if you
  interpolate them yourself, replace the fill with NaN first.
- With `Exactly_match_mi`, missing points are now marked as unused. Before,
  they weren't marked at all, and were only dropped if their (garbage)
  index happened to fall outside the MapInfo.
- The constructors now throw an exception if all the points are missing.
  Before, they silently created a 1 x 1 MapInfo (or, with
  `Exactly_match_mi`, a resampler with no data). Valid points that just
  don't fall in the MapInfo are still fine, use `empty_resample()` to
  check for that.
- The constructors and `determine_range` now throw an exception if the
  coordinates cross a discontinuity of the MapInfo's projection, rather than
  silently giving wrong results (e.g., data smeared across the whole map):
  - For a `Geodetic` (or OGR geographic, e.g., EPSG:4326) MapInfo, data
    crossing the date line. The message says to use a `Geodetic360`
    MapInfo instead. For a `Geodetic360` MapInfo, data crossing the prime
    meridian (use `Geodetic`).
  - For a geographic MapInfo, data covering a pole. The message says to
    use a polar projection, such as polar stereographic.
  - For a projected MapInfo, a step between neighboring coordinates more
    than `Resampler.max_step_ratio()` (default 50) times the median step.
    This catches a projection cut or a pole (e.g., the Albers cut opposite
    the central meridian, or Mercator near a pole). The ratio can be
    changed with `Resampler.set_max_step_ratio`; 0 turns the check off.

  Unmarked fill values in the coordinates (e.g., -1e20) also trigger these
  checks, and the message mentions this. Code that worked before may now
  throw; in those cases the results were wrong.
- `determine_range` has a new last argument `Fill_value_threshold`, the
  same as the constructors.

### `Resampler` RasterImage constructor coordinates are centered on the pixels

`resample_field` copies each raw data pixel to all `Num_sub_pixel` x
`Num_sub_pixel` of its subpixels, so the coordinates of those subpixels
should be centered on that raw pixel. The `Resampler` constructor taking
`RasterImage` used `MagnifyBilinear`, which is corner aligned (subpixel k
at raw position k / nsub). That put the data (nsub - 1) / (2 nsub) raw
pixels from where it belongs (1/4 pixel for nsub 2, 1/3 for nsub 3), and
the last raw line and sample were never used. The constructor now
interpolates centered on the raw pixels (subpixel k at raw position
(k + 0.5) / nsub - 0.5), extrapolating linearly at the edges. The
subpixel grid is now `number_line * nsub` x `number_sample * nsub`,
rather than `(number_line - 1) * nsub` x `(number_sample - 1) * nsub`.
This changes the output, which is now correct.

The array constructor uses whatever interpolation the caller did. Note
that `scipy.ndimage.zoom(order=1)`, which ECOSTRESS uses, has the same kind
of problem (it stretches rather than shifts: up to (nsub - 1) / (2 nsub)
raw pixels off at the edges of the swath, and correct in the middle). That
is unchanged, and the constructor documentation describes it.

### `CalcRaster::calc` and `CalcRasterMultiBand::calc` take the output array

A C++ subclass of `CalcRaster` or `CalcRasterMultiBand` fills the array it is given, instead of the protected member
`data` (removed), so tiles can be calculated in several threads at once:

```c++
// GeoCal 1.x
void calc(int Lstart, int Sstart) const override;          // fills data
// GeoCal 2.0
void calc(int Lstart, int Sstart,
          blitz::Array<double, 2>& Res) const override;    // fills Res
// CalcRasterMultiBand: blitz::Array<double, 3>& Res (band, line, sample)
```

`Res` has the area's size (`Res.rows()` lines, `Res.cols()` samples), indexed from 0, as `data` was; usually the change
is the signature and `data` to `Res` in the body. `read_double` returns the array `calc` filled (no copy).
A python subclass is unchanged: its `calc(self, lstart, sstart)` still fills `self.data`. Outside its `calc`,
`data` is empty, on a C++ class and on a python subclass (it used to hold the last area calculated). A class marked thread safe
(`IgcMapProjected` and `RasterAveraged` when what they read is) shares its tiles between threads, each calculated once,
so its `calc` is called from several threads at once; other classes, python subclasses included, keep their own tiles
and are read from one thread. `CalcRasterMultiBand::read_double` returns a new array each time (it used to return its
`data` member, which the next read overwrote). ECOSTRESS's three subclasses are changed on its `geocal_2.0` branch;
oco3 and emit C++ subclasses need the same change.

### `test_support` removed

The old `python/test_support/test_support.py` module was removed. Test
fixtures and `require_*` skip markers now live in `python/tests/fixtures/`.

### Removed classes and programs

`PaintClass` (C++ and Python) was removed; it had no users. The developer
scripts `bin/findepend.py` and `bin/gen_geneplot_cmd.py` were removed.
The old C++ `IgcMsp` (`lib/Msp/igc_msp.{h,cc}`), which wasn't built, was
removed; the Python `geocal.IgcMsp` (on top of the `msp_swig` wrapper)
replaced it long ago.

### The sqlite shelve removed

The sqlite shelve was removed: `SQLiteShelf`, the `file.db:key` names in
`read_shelve`, `write_shelve` and `shelve_time_after`, and the
`shelve_dir` program. Use `.xml` or `.bin` files (one C++ object per file;
`.bin` for images and other large objects; either can have `.gz` added) or
`.json` files (jsonpickle). A `file.db:key` name now raises a `ValueError`
that says how to convert the file: with geocal 1.28,
`write_shelve("x.xml", read_shelve("file.db:key"))`. The python module
`geocal.sqlite_shelf` is now `geocal.cxx_shelve`; `from geocal import
read_shelve` is unchanged. SWIG-era `.json` shelves of C++ objects still
load. GeoCal itself stopped using the sqlite shelve earlier in 2.0 (see
"Other changes").

### `geocal.pc` has no rpaths

`pkg-config --libs geocal` no longer gives rpaths (`-Wl,-rpath,<dir>` or
libtool's `-R<dir>`) for geocal's library directory or its dependencies'. The
program linking against geocal decides where its libraries are found, so a
build no longer records the install locations of the machine geocal was built
on in every program linked against it. In a conda or pixi env, builds that
use `$LDFLAGS` (configure, make and cmake do) are unchanged: the conda
compiler activation puts `-Wl,-rpath,$PREFIX/lib` there, and conda-build and
rattler-build relocate it. A hand typed `g++ ... $(pkg-config --libs geocal)`
needs `$LDFLAGS` added. Elsewhere, add the rpath yourself, for example
`-Wl,-rpath,$(pkg-config --variable=libdir geocal)`, or one for every `-L`
directory in `pkg-config --libs geocal` if the dependencies are installed in
other places (ECOSTRESS's configure does this). Without it, the program needs
`LD_LIBRARY_PATH` to run.

This is deliberately left out of 1.28: a program built against 1.x outside
conda would stop running without notice. 1.28's `geocal.pc` keeps its rpaths,
changed only from `-R<dir>` (which gcc and clang reject) to
`-Wl,-rpath,<dir>`, so `pkg-config --libs geocal` works for a plain gcc or
clang link there too.

## Build notes

### ISIS and MSPI-Shared are tested in separate environments

GeoCal's test environments don't combine ISIS and MSPI-Shared: ISIS (`/opt/isis`) is a separate, older, frozen conda
environment, and MSPI-Shared is a separate library installed outside the GeoCal environment. GeoCal's own code has no
conflict between them. Running both in one process fails only because MSPI-Shared's `libgeocal` has to be
loaded with `LD_PRELOAD` (when it is not installed in the environment), and children inherit it, so they pick up the wrong
libraries. If both are needed in the future, the right way is to install GeoCal built with MSPI-Shared into the
environment (so `LD_PRELOAD` is not needed), and to run ISIS commands with their own environment, cleared of
`LD_PRELOAD`, `LD_LIBRARY_PATH` and `PYTHONPATH` (for instance a wrapper around the `/opt/isis/bin` calls in
`isis_support.py`). Until then the ISIS tests (marked `manual`, they need large cubes) run in the MSP/ISIS build and the
AirMSPI tests in the MSPI-Shared build.

### A wheel beside the conda package (Phase 9)

`make wheel` (in a build configured `--without-carto`, without MSP and ISIS) makes one self-contained wheel,
`geocal-2.0-cp313-abi3-manylinux_2_28_x86_64.whl`, for `pip install` into an ordinary python environment on Linux
with glibc 2.28 or later (RHEL 8 and later), with python 3.13 or later: configured `--with-python-stable-abi`
(against the headers of `env/abi3`'s python 3.13), the module is built for python's stable ABI, so one wheel serves
every python version. It has `libgeocal` and every library it needs (each under a name of its
own, including a copy of gcc 16's `libstdc++`, so they don't conflict with numpy's, scipy's, matplotlib's or h5py's),
GDAL's and PROJ's data and the GDAL plugins for VICAR, HDF5, netCDF, JPEG2000 and HDF4. It doesn't have the C++ headers,
MSP, ISIS, the AFIDS programs, `EciTodBurl` conversions (carto), the GDAL python bindings (`osgeo`) or `pynitf`; SPICE
kernels and AFIDS data stay outside (`SPICEDATA`, `AFIDS_VDEV_DATA`) as before. The conda packages are unchanged and
stay the main delivery. See README.md ("The wheel"); `script/wheel_container_test.sh` tests a wheel in a bare
AlmaLinux 8 container, and `check_all.sh --wheel` runs it.

The python package's dependencies changed for it (`python/pyproject.toml`): `tabulate` and `jsonpickle` were used and
are now declared; `scikit-umfpack` is an optional extra (`geocal[umfpack]`; `lm_optimize` uses scipy's SuperLU without
it); `seaborn` is needed only by `mars_rsm`'s plotting function, and the GDAL python bindings only by the functions
that use them (shape files, `mars_fix_projection`, the AirMSPI HDF-EOS 5 grid fix), not by `import geocal`.

### vicar-gdalplugin 1.14 or later with GDAL 3.10 and later

GDAL 3.10 and later reads the sources of a VRT in several threads by default, when one read is at least 1 Mpixel and
two or more non-overlapping sources contribute to it. The VICAR GDAL plugin before 1.14 isn't thread safe, so such a
read of a VRT over VICAR files could fail at random or silently give wrong pixels. vicar-gdalplugin 1.14 serializes its calls into the VICAR RTL, and the environments in `env/` require it
(linux and newest; the gcc14 and osx environments need a 1.14 build for their Boost or platform first). With an older
plugin, set `VRT_NUM_THREADS=1` when reading such VRTs.

### CSPICE from conda-forge

The environments in `env/` take `cspice` from conda-forge instead of the afids channel's own `spice` package (the
afids packages of 2026-11-28 depend on it). That package has its headers in `include/cspice` and a shared
`libcspice.so`; `configure` finds the headers there as well as in `include` (`--with-spice=DIR` too), so no
`CPPFLAGS` is needed. The toolkit version is the same (N67) and results are unchanged.

### libstdc++ assertions in release builds

Release builds, not only `--enable-debug` ones, are now compiled with `-D_GLIBCXX_ASSERTIONS`: an out of range
`std::vector` or `std::array` index, `front()` on an empty container and similar misuse abort with a message instead
of reading the wrong memory. It costs nothing measurable (within 1% on the test suite, the resampler and tie point
collection). It doesn't change the ABI, so programs and libraries built without it still link with GeoCal. To build
without it (for a timing comparison, say), configure with `CPPFLAGS=-U_GLIBCXX_ASSERTIONS`.

## Other changes

- **Multithreading (Phase 8).** Several algorithms run in geocal's thread pool, in C++ with the GIL released: the
  `Resampler`, `IgcMapProjected.read_double_parallel`, ray casting, the bundle adjustment's collinearity equations,
  tie point matching, `array_local_median` and `linear_gradient_bad_pixel_detection`. They use threads only when
  every object they are given is marked thread safe (`thread_safety(obj)`, `thread_unsafe_reason(obj)`), and
  otherwise run serially with the same answer. `python/doc/threads.rst` ("Running in threads" in the python docs)
  says what runs in threads, how to control it (`ThreadPool.thread_pool().number_thread`, `number_task`), and what
  is never thread safe. The entries below give the details.
- `VicarFile` (the VICAR RTL) holds the process wide `serial_io_mutex()` in every call into the RTL, so a
  `VicarFile` or `VicarRasterImage` used in one thread no longer races with a parallel call reading a multifile
  database's VICAR files. They are still not thread safe themselves (one thread per object).
- `RasterMultifile` (and so `SrtmDem`, `CopernicusDem`, `TrexDem`, `Srtm90mDem`, `UsgsDem` and the Landsat 7 mosaics)
  can be read from several threads: the open files are kept in a store shared by the threads, each thread keeps its
  last `Number_tile` files, and a file is opened once. Cells with no file are remembered, so reading where there is no
  data doesn't look for a file each time. Serially it is as fast as before. A pixel inside a file's range but outside
  the file itself (a file smaller than its range) is no coverage, as before, and never reads a fill tile that
  overlaps a real file (which could happen before, depending on the order of reads).
  Marked thread safe: the GDAL based ones, and the VICAR based ones when `Favor_memory_mapped` (the default). A file
  that can't be read from several threads (a VICAR RTL fallback, or a GDAL driver that isn't thread safe) is read
  under one process wide lock (`serial_io_mutex`). Each thread keeps `Number_tile` files open, so with many threads a
  large `Number_tile` can approach the limit on open files. `number_tile()` and `number_file_read()` are unchanged;
  `LocationToFile` and `ConstantRasterImage` are marked thread safe.
- A `GdalRasterImage`, `GdalDem` or `GdalDatum` opened read only is marked thread safe (`thread_safety()`), so the
  parallel functions read it from several threads. GDAL calls on a dataset are locked per dataset
  (`gdal_dataset_mutex`), since several objects can share one; code that calls GDAL itself through `data_set()` or
  `raster_band()` while other threads use the dataset must hold that lock. Not marked: an update open (or a file
  that was created), a closed file, and the VRT, DERIVED, VICAR (plugin), HDF4, HDF5, netCDF, KEA and BAG drivers
  (their data or library is shared beyond one dataset). `VicarLiteRasterImage` and `VicarLiteDem` opened read only,
  `MemoryDem`, `DemMapInfoOffset`, `Rpc` and `DidDatum` are marked thread safe too. Flushing (or destroying) a read
  only GDAL image no longer flushes GDAL's block cache, which other objects reading the same dataset still use.
- A GDAL image or DEM opened read only keeps its tiles in a cache shared between threads (`SharedTileCache`): each
  thread has its own last `Number_tile` tiles, and a tile is read from the file once for all of them. Used from one
  thread it reads the same tiles as before (the same `number_swap`). This is the first step of reading one
  `GdalRasterImage` from several threads; it isn't marked thread safe yet (GDAL needs a lock per dataset first).
  Per pixel reads cost a few percent more (one comparison to find the thread's tiles). Writable opens keep their
  own tiles as before. Writing to a read only `Gdal` (the `TiledFile` under a `GdalRasterImage` or `GdalDem`) now
  throws at the write; before, the cached tile was changed and the error came when it was written back (at a flush
  or when the tile was dropped).
- Area reads and writes of a GDAL image (`read`, `read_double` and `write` of a block) no longer flush GDAL's block
  cache first; they write back only geocal's own changed tiles, which is all a read through the same dataset needs.
  Small overlapping area reads are much faster: 16 x 16 reads on a deflate compressed, tiled GeoTIFF about 500 times
  (each read used to decompress its 256 x 256 block again), on an uncompressed strip file about 20 times. `flush()`
  still flushes GDAL's cache, so call it (or close the image) before another program or another open of the same
  file reads what you wrote.
- Ray casting can run in threads: `RayCasterResampler.ray_cast_step(Res, Number_task)` and `ray_caster_project(...,
  number_task=...)` cast the rays in parts in geocal's `ThreadPool` when the image ground connection is thread safe
  (new `RayCaster::subset`, `position_step` and `subset_thread_safety`, which `IgcRayCaster` implements; the python
  call releases the GIL). The default, 1, is serial as before. As with `ray_caster_project`'s process pool, each part
  starts its own intersection guesses, so a ray near a map pixel edge can land one pixel away from a serial cast.
- `SimultaneousBundleAdjustment` calculates the collinearity equations and their jacobian in C++, with the new
  `TiePointCollection.collinearity_residual` and `collinearity_residual_jacobian` (all the image locations in one
  call), and can split them over geocal's `ThreadPool`: `SimultaneousBundleAdjustment(..., number_task=...)`, default
  1 (serial; -1 is 4 times the number of threads). It only runs in threads if the `IgcCollection` (and so its orbit,
  camera, DEM and connections) is marked thread safe; otherwise it runs serially, counted in
  `ThreadPool.serial_run_count`. The results are the same, bit for bit, as the python loop's, in one task or several.
  One step (equations and jacobian) at 27000 image locations on a frame camera collection: 3.0 s before, 1.4 s
  serially, 0.5 s at 8 threads; with `hold_gcp_fixed`, 4.4 s before (`tp_index_to_parameter_index` is no longer
  quadratic in the number of tie points). A location whose jacobian fails with `ImageGroundConnectionFailed` now gets
  zeros whatever the exception's message (before, only the default message was caught; others stopped the run).
  `IgcArray`, `IgcCollectionOrbitData` and `IgcCollectionRollingShutter` are marked thread safe (`subset()` of the
  last two needs exclusive use, as documented). `IgcRollingShutter` isn't marked yet, so a rolling shutter collection
  still runs serially.
- `DatumGeoid96` reads the EGM96 file through `VicarLiteRasterImage` (memory mapped) when the file isn't
  compressed, as the AFIDS one isn't, and is marked thread safe; so the default `SrtmDem` (which uses it) is thread
  safe now, and a threaded `IgcMapProjected` over it runs in threads (found on rifle). The values are the same. A
  compressed file is read with `VicarRasterImage` as before, and is then not thread safe. For a nonstandard geoid
  file whose longitudes run 0 to 360, a negative longitude now wraps around instead of being clamped to the first
  sample.
- `TiePointCollect.tie_point_grid(..., number_task=...)` (without a `pool`) does the image matching in one C++ call,
  the new `image_to_image_match_all(Itoim, Ic1, Number_task)`, split over geocal's `ThreadPool` when the matchers and
  image ground connections are marked thread safe (otherwise serially, counted). The tie points and diagnostics are
  the same as matching point by point. The ray intersection after it is still python. `CcorrMatcher` and
  `LsmMatcher` keep their work arrays in each `match` call (they were members, so a matcher couldn't be shared
  between threads), and are marked thread safe, as are `CcorrLsmMatcher`, `PyramidImageMatcher`,
  `IgcImageToImageMatch`, `SurfaceImageToImageMatch`, `RpcImageGroundConnection` (and so a python
  `VicarImageGroundConnection`) and `MapInfoImageGroundConnection`.
- `RasterImage::reader()` (C++): a `RasterImage::Reader` for a run of per pixel reads in one thread
  (`unchecked_read_double`, `unchecked_interpolate`, the image's values). An image read through a `TiledFile`
  (`GdalRasterImage`, `VicarRasterImage`, AirMSPI L1B1) finds the thread's tiles once instead of on every read: a
  bilinear interpolation of a GDAL image is 2 to 3 times faster, in one thread or several. Other images get a reader
  that calls the image. `IgcMapProjected` uses it. `TiledFileBase::reader()` and `SharedTileCache::Reader` are the
  same at the file level. Use a reader only in the thread that made it, and not across a write to the image. A C++
  subclass of `GdalRasterImage` (or another `RasterImageTiledFile`) that overrides `unchecked_read_double` must
  override `reader` too.
- A DEM in a map projection (a UTM `GdalDem`, ...) looks the height of a point already in its projection up from the
  point's own map coordinates, instead of converting its latitude and longitude back (`DemMapInfo::surface_point`,
  found through the new `CoordinateConverter::native_coordinate`, which a C++ subclass may override; the default says
  "convert"; the same `OgrWrapper` object is needed, as for a map made from the DEM's own `map_info`, and a point not
  in the DEM's projection is handled as before). Map projecting an image onto its DEM's projection (`IgcMapProjected`)
  is about 30 % faster, and heights can differ from before in the last digits (no round trip through latitude and
  longitude). Converting to an `OgrCoordinateConverter`'s projection no longer copies a `shared_ptr` per point, which
  slowed threads converting with the same converter.
- Relative file names in archives (`.xml`/`.bin`, and pickles) are relative to the archive's directory, without
  changing the current directory (which affected every thread). Loaded objects keep both names:
  `file_name()` (or `file_names`) returns the name as written, and the new `resolved_file_name()` (or
  `resolved_file_names`) what was opened. Saving keeps a relative name if it still names the same file from the
  archive's directory (so loading and saving in place gives the same names); otherwise it writes the name relative
  to the directory of the archive being written, comparing physical paths, so an object loaded from `run1/` and
  saved into `run2/` writes `../run1/img.tif` (1.x wrote `img.tif`, which then didn't load), and an archive moved
  together with its files still loads. Writing to a string at the top level, including pickling and so `.json`
  shelves, writes the absolute path, as does a relative path that would have only `/` in common. Names aren't
  normalized (a `..` is left to the operating system, which follows symlinks). For GDAL names, the file in
  `DRIVER:"file"rest` (e.g. `HDF5:"f.h5"://x`) is resolved the same way; other names with a `:` (e.g.
  `NETCDF:f.nc:var`) are kept as they are unless a file of that name exists, and inline VRT XML is kept as it is.
  The archive format is unchanged. A name given to a constructor is resolved against the current directory when
  the object is made (or the archive's directory, during a load), so changing the directory later no longer
  changes which file a reopen finds. Names starting with `$` (ISIS style, e.g. `$base/kernels`) are kept as they
  are. Converted so far: `GdalRasterImage`, `GdalDem`, `GeotiffFile`, `VicarFile`, `VicarLiteFile`, `IbisFile`,
  `DatumGeoid96`, `DidDatum`, `PosExportOrbit`, `QuickBirdTimeTable`, the QuickBird ephemeris and attitude,
  `ArgusOrbit`, `HdfFile`, `HdfOrbit`, `SpiceKernelList` (new `resolved_kernel_list`; `kernel_list` now returns a
  copy), `SpiceOrbit`, the `CartLabMultifile` classes (new `resolved_directory_base`), and the AirMSPI orbit, L1B1
  file and IGC collection (Phase 8 step 8.7, in progress). One visible change beyond the names: `ArgusOrbit`'s
  frame image names (the CSV's first column) were opened by `image()` relative to the current directory at the
  time of the call; they are now fixed when the orbit is made, against the current directory for the constructor
  and against the archive's directory for a load.
- `read_shelve` and the C++ archive reads no longer change the current directory while they read (which affected
  every thread). Relative names in `.json` shelves are resolved against the shelve's directory too, and
  `write_shelve` writes them relative to it, so `.json` shelves can be moved with their files like `.xml` ones. The
  python classes that save a file name (`GdalImageGroundConnection`, `VicarImageGroundConnection`, `AirMspiIgc`,
  `mmap_file`) do the same, through the new python `ArchivePath` (also `archive_save_path`,
  `archive_write_directory` and `archive_write_directory_scope`). Behaviour changes: `extra_python_init.py` (still
  read from the shelve's directory) runs in the current directory; a python class that opens a relative name in
  its `__setstate__` without `ArchivePath` now opens it relative to the current directory; and an unquoted GDAL
  subdataset name with a relative file (`NETCDF:f.nc:var`, `HDF4_EOS:EOS_GRID:f.hdf:...`) is relative to the
  current directory (only the quoted form, `HDF5:"f.h5"://x`, is resolved). A copy made through pickle
  (`copy.copy`, `copy.deepcopy`, `pickle.dumps` and `loads`, `multiprocessing`) holds absolute names, since it
  isn't written to a directory: the `fname` of those python classes, which stayed as given before, becomes
  absolute in the copy.
- From python: an array returned by a C++ object that is a view of memory
  the object frees itself (`MemoryMapArray`,
  `RsmLowOrderPolynomial`'s coefficients) keeps the object alive, so it stays
  valid after the object is otherwise gone; before, it read freed memory.
  An array with memory of its own (a copy, such as the result of a raster
  `read`) doesn't keep the object, so `f = None` still closes and flushes a
  file while earlier read results are held.
- `linear_least_squares`, and so the RPC and RSM fits (`Rpc.fit`,
  `Rpc.fit_all`, `RsmRationalPolynomial.fit_data`,
  `RsmLowOrderPolynomial.fit_data`, `QuadraticGeometricModel`'s fit), raise
  an exception for empty input and for a NaN or infinite value in the input.
  1.x returned NaN coefficients for a NaN, and an unspecified result (or
  crashed) for empty input.
- `ImageGroundConnection.image_mask = None` and `ground_mask = None` set an
  empty mask (no mask), as the constructors already did; before, the setters
  stored a null mask, which printing and other code then used.
- The abstract classes `ImageGroundConnection`, `Camera`, `Orbit` and
  `CalcRaster` raise `TypeError` when constructed directly from python; a
  python subclass of each still constructs.
- A python override of `ImageGroundConnection.image_coordinate_with_status`
  or `image_coordinate_extended` takes the ground coordinate and returns
  `(ImageCoordinate, bool)`, the same form as calling the method, and works
  when C++ calls it.
- `write_shelve` of a `.json` file writes a temporary file and renames it,
  so a failed write leaves the old file as it was (the `.xml` and `.bin`
  writes already did).
- The python class for the C++ `GeoCal::Exception` is `GeoCalException`
  (it was `Exception`, so `from geocal import *` replaced python's builtin
  `Exception`, and `except Exception:` then raised `TypeError`). A C++
  exception still reaches python as `RuntimeError` (or `TypeError`), with the
  `GeoCalException` as its `cpp_exception` attribute.
- Calls that crashed on an object without the data they need now raise
  `RuntimeError`: `MapInfo()`'s `resolution_*`, `ground_coordinate` and
  `change_to_geodetic*` (printing it works), `change_to_geodetic*` on a raster
  image without map info, a default `LocalRectangularCoordinate`, the
  `naif_code` of a default `RsmAdjustableParameterA`/`B`,
  `RsmDirectCovarianceA` and `RsmIndirectCovarianceB`, and
  `MeasuredTimeTable`, `OrbitQuaternionList` and `VicarArgument` given an
  empty list. `GdalBase().has_map_info` is `False`.
  `TiePointCollection.data_array` of an empty collection is an array with no
  rows, and a tie point without a ground location gets NaN there.
- Programs in `python/bin` fixed (found by running mypy over them, which
  `make mypy` now does): `rsm_project` and `rsm_tiepoint` work with a GDAL
  (e.g., NITF) image with an RSM (they asked it for a GLAS/GFM, which only
  VICAR files have); `write_image --subset` works for a multiband image;
  `rsm_improve` says that it needs a VICAR file (its GDAL branch could not
  work), and that the file needs an RSM or GLAS/GFM; `mars_generate_rsm` and
  `pomm_generate_model` refuse `--plot-cross-section` without an RSM at the
  start, rather than failing after the processing; `sba
  --dem-height-block-adjust` says it needs a DEM with map information;
  `sba --save-sba` and the `--log-file --verbose` options of `sba` and
  `write_image` work (missing imports).
- `isis_to_igc`, `igc_mro_context`, `igc_mro_hirise`, `parallel_process_image`,
  `lm_optimize` and `WorldView2Reflectance` have corrected type hints.
- `OrbitQuaternionList` raises for a null `QuaternionOrbitData` (it crashed),
  and the `naif_code` setter of a default RSM adjustable parameter or
  covariance raises.
- `from geocal import *` no longer gives standard library modules (1.x gave
  `os`, `re`, `math`, `glob`, `subprocess`, `tempfile`, `typing` and
  `weakref`), names from them (`Any`, `Path`) or `jsonpickle`: import them.
  It still gives `np`, `scipy` and `matplotlib`, as 1.x did.
- A float array (or a list of floats) given for an integer or `bool` array
  argument raises `TypeError`; 1.x truncated it silently (0.5 became 0).
  Integer arrays of another width, integer to float, and lists of integers
  still convert. Use `.astype(int)` (after rounding, if that is meant) where
  truncation is wanted.
- `RasterImage.write`, `MemoryRasterImageFloat.write` and
  `RasterImageMultiBand.write` write a float array as it is. A `float32`
  array, a list of floats, or any float array that wasn't exactly `float64`
  was truncated to integers (since the nanobind change, and always for
  `RasterImageMultiBand.write`, whose `double` form wasn't in python).
- A python subclass of `IgcCollection`, `OrbitCorrection` or
  `CalcRasterMultiBand` can be constructed (`super().__init__()` with no
  arguments; 1.x allowed it); the three raise `TypeError` when constructed
  directly, as the other abstract classes do.
- Every bound object can be weakly referenced and takes new attributes, as
  in 1.x (`AutoDerivativeDouble`, the look vector, observer and `ArrayAd`
  classes and the `Vector_*` classes didn't, nor did `Range` and
  `rational_int`).
- A python subclass of `Camera` overrides the number of bands with
  `def _v_number_band(self)`, as for `ImageGroundConnection`; `number_band`
  stays a property. On a subclass that didn't override it, reading
  `number_band` (from python, or from C++ such as `SubCamera`) raised
  `TypeError: 'int' object is not callable`.
- Archives and exception messages are the same whatever the C++ global
  locale: a C++ program that set a locale with a decimal comma
  (`std::locale::global`) wrote `1,5` into XML archives and couldn't read
  ordinary ones. (Python programs weren't affected: python's `setlocale`
  doesn't change the C++ global locale.)
- A python subclass object read from an archive that turns out to be damaged
  after its python part is freed when the read fails; before, it was kept
  for the life of the process. (From cxx-python-skeleton, which also made
  the read of such an object safe when its python state can't be restored.)
- `AutoDerivativeDouble`, `Quaternion_double`, `TimeWithDerivative` and the
  `Vector_*` classes are unhashable: their `==` compares values and they
  can change, so they can't be dictionary keys or set members (two equal
  objects were two keys). `Time` stays hashable.
- An array property backed by a fixed size C++ array (`position` of the
  coordinate classes, `look_vector` of the look vectors) is read only:
  `ecr.position[0] = 5` raises `ValueError`, as in 1.x (it changed a copy
  and did nothing). Set the whole property instead.
- A python override that returns the wrong type raises a `TypeError` that
  names the override and what it returned (it was `TypeError:
  std::bad_cast`).
- Calls that read outside an array or crashed now raise `RuntimeError`
  (`IndexError` for `ArrayAd.read`/`write`), all the same in 1.x:
  `Rpc.image_coordinate` and `MapInfo.index_to_coordinate`/
  `coordinate_to_index` with arrays of different shapes (they returned
  numbers); `RsmRationalPolynomial.fit_data`, `Rsm.fit_data`,
  `Rsm.compare_data`, `Rsm.compare_data_dist` and `RsmMultiSection.fit_start`
  with an array without 5 columns; the `CameraRadialDistortionAndTransform`
  matrix and offset setters and the `Fft2dForward`/`Fft2dBackward`
  (1.x `Fftw2dForward`/`Fftw2dBackward`) `data_in`/`data_out` setters
  with an array of another shape; `AirMspiNavData`
  with fewer than 14 values; a negative `MemoryRasterImageFloat` size, or a
  `write` start near the largest `int`; `MeasuredTimeTable.time_list(-1)`;
  `MemoryDem.elevation` and a tiled DEM's (`GdalDem`, `VicarDem`) with a
  negative or too large index; `cf_look_vector_arr` of an
  `IpiImageGroundConnection` (and `GroundMspiIgc`) outside the camera's
  samples; `Rsm.mapping_matrix` with fewer than 2 points in a direction, or
  when no point could be used (with `Ignore_igc_error_in_fit=True` it now
  also reports a missing adjustable parameter, which it ignored before
  crashing); `Rpc.generate_rpc` with `Nln`, `Nsmp` or `Nheight` 0;
  `IgcRayCaster` with `Number_line_framelet` 0, or a resolution of 0, NaN
  or one giving more than 100000 subpixels a pixel;
  `RsmMultiSection` with fewer than one section; a
  `ConstantSpacingFrameletTimeTable` time space of 0 or NaN; an `IbisFile`
  created with no columns; an `Fft2dForward` or `Fft2dBackward` with a
  size below 1;
  `LocalRectangularCoordinate` with a default `LocalRcParameter`;
  `ArrayAd.reference` of itself (a no-op now); and a VICAR file or
  parameter name of 2048 characters or more (the VICAR library aborted the
  process).
- The `AutoDerivative` forms of `convert_position_and_velocity` return
  their outputs, `(Ci, Ci_with_der, Vel_ci)` or `(Cf, Cf_with_der,
  Vel_cf)`, as the `double` forms return `(Ci, Vel_ci)`; before they took
  output arguments python couldn't use. `GdalBase.raster_band` (a raw GDAL
  object python couldn't use) is no longer in python.
- `CalcRaster.number_tile` (C++ and python), the number of tiles kept; with
  it, `MagnifyReplicate` and `SmoothImage` can be pickled.
- `write_shelve` and `read_shelve` with a `.xml.gz` or `.bin.gz` name work
  (the docstring said so, but the name was misread as a sqlite shelve).
- SPICE kernels whose path is longer than 255 characters now load, as do
  meta-kernels (such as `$SPICEDATA/geocal.ker`) whose `PATH_VALUES` are
  that long. SPICE itself can't (`SPICE(FILENAMETOOLONG)`,
  `SPICE(PATHTOOLONG)`), so `SpiceHelper.add_kernel` loads these through
  symbolic links in a temporary directory, `$TMPDIR/geocal-spice-XXXXXX`
  (`/tmp` if `TMPDIR` is long), removed when the process exits. Also in
  1.28.
- `pkg-config --libs geocal` now works for a plain gcc or clang link, not
  only through libtool: `geocal.pc` no longer has libtool's `-R<dir>` (which
  gcc and clang reject), and it names VICAR RTL and carto, which conda's
  linker otherwise can't find. (2.0 also removed the rpaths, see "`geocal.pc`
  has no rpaths" above. 1.28 has the `-R` to `-Wl,-rpath` change only.)
- Three keyword argument names changed to match the C++ definitions:
  `Rpc.generate_rpc(..., Nln=20, Nsmp=20, ...)` (was `Nlat`, `Nlon`; they
  are the number of grid divisions in line and sample, not latitude and
  longitude), `RsmBUnmodeledCovariance(..., Col_time_correlation)` (was
  the typo `Cow_time_correlation`), and
  `OgrWrapper.add_spatial_reference(..., Wkt_planetocentric)` (was
  `Wkt_planet_centric`). Positional calls are unchanged.
- GeoCal's parallel code always starts its worker processes with `fork`
  (`parallel_process_image`, `JobHandle`, and the `--number-process` pools
  of `rsm_project`, `surface_image_project`, `igc_raycast_project` and
  `tp_collect`). Python 3.14 changed the Linux default to `forkserver`,
  with which the programs failed at start ("start a new process before the
  current process has finished its bootstrapping phase"), `JobHandle` jobs
  couldn't be pickled, and `parallel_process_image` workers would have
  written into copies of the output memory map. A `multiprocessing.Pool`
  you create yourself and pass to GeoCal is used as it is (the tests that
  do this pass with `forkserver`).
- Python arguments that can't be converted now raise `TypeError` instead of
  being misread or crashing (the SWIG rules copied from the skeleton):
  passing a non-number for an optional `int`/`float` argument (it became -1
  before), something other than `Range` or `None` for an optional range,
  and a non-array or wrong-rank array for a Blitz array argument (which
  could segfault). Optional arguments also accept `std::optional` in C++.
- `MemoryRasterImage(number_line, number_sample)` and
  `MemoryRasterImage(map_info)` fill the image with 0. Before, the pixels
  were uninitialized memory. The golden archives of `GroundMaskImage` and
  `QuickMosaic`, which hold such an image, changed accordingly.
- Memory leaks fixed: `PhaseCorrelationMatcher` (on every match),
  `GdalRasterImage.map_info_from_nitf_corner`, and `HdfFile` reads of
  variable length strings (`read_field`, `read_attribute` of a string list).
- GeoCal no longer uses the sqlite shelve itself (it was then removed, see
  "The sqlite shelve removed"), and the usage text and `generate_dem.rst`
  describe `.xml`/`.bin` file names. User visible changes that go with this:
  - `parallel_process_image` takes `job_dir` instead of `shelve_name`. Each
    job is pickled to `<job_dir>/job_<N>.pkl` (the directory is created).
    `shelve_job_run <job_dir> <job_index>` runs a job; under torque the
    directory comes from the environment variable `SHELVE_JOB_DIR` (the old
    name `SHELVE_DATABASE_FILE` is still accepted) and the index from
    `PBS_ARRAYID`. `write_image --torque/--gnu-parallel` writes its jobs to
    `<output base name>_jobs/` instead of `<output base name>.db`, and its
    torque script now submits the array `0-(N-1)` instead of `0-N`.
  - `surface_image_project` writes its output as a `GenericObjectMap` (keys
    "0", "1", ..., the image index) in a single `.xml` or `.bin` file,
    instead of a python list in a sqlite shelve. `tp_show` reads this, and
    still accepts a plain list of images.
  - `airmspi_dem` and `abachd` keep each intermediate object in its own file
    in the output directory (`igc_initial.xml`, `tpcol.xml`, `dem.bin`, ...)
    instead of `airmspi_dem.db` and `end_to_end.db`. The `pair_ortho` and
    `pair_ortho2` procs likewise use a directory (parameter `dbdir`, default
    "scratch") instead of `dbfile`.
- Writing an archive (`serialize_write`, `serialize_write_binary`,
  `write_shelve` to `.xml`/`.bin`, and their `.gz` forms) now raises an
  error naming the file and the reason when the file can't be opened (e.g.
  a directory that doesn't exist) or a write fails (e.g. a full disk). These
  used to "succeed" without writing the file, or for `.gz` files hang at
  100% CPU.
- C++: `Observer` and `Observable` can no longer be copied (a copy
  registered as the original, or notified the original's observers). A
  copy of a `Camera` (e.g. `QuaternionCamera(other)`, in python too) starts
  with no observers instead of sharing the original's.
- Serializing a `blitz::Array` (in C++ classes' archives) wrote
  column-major, reversed and strided arrays in the wrong order, and loading
  into a column-major array scrambled it. Arrays are now always written in
  row-major order and loaded as row-major. Saving an array whose base isn't
  0 now throws (the base was silently lost). The `blitz_double_array_1d`
  style typedefs in `blitz_array_serialize_support.h` are gone; arrays of
  every supported element type can now be serialized (float, unsigned and
  short arrays couldn't before).
- `OffsetImageMask` (used by `OffsetImageGroundConnection`, e.g. a subset
  of an image ground connection) checked the wrong sample: it used the
  sample offset as the sample. Fractional offsets were also truncated.
- `IgcMapProjected` and `IgcMapProjectedMultiBand` with a grid spacing
  larger than 1 checked the image mask only at the pixel a fractional
  image coordinate truncates to, although the value interpolates between
  that pixel and its neighbors. They now check all the pixels used
  (`mask_ic`), as they already did without a grid, so map pixels next to a
  masked image pixel can now be fill.
- `DoughnutAverage` with `allow_gore` false set a pixel to 0 if any pixel
  in the whole tile it was calculated with was 0, including the padding
  outside the image, so every tile next to gore or an image edge came out
  all 0. As documented, it now checks only the image pixels in the
  pixel's window.
- C++: `WithParameter::add_identity_gradient` is virtual, so `IgcArray`'s
  version (which adds the gradient to each image ground connection when
  they are independent) is used when called through a base class.
- Writing the map projection of a `MapInfo` with a planetocentric
  coordinate converter (e.g. to a GDAL file) ignored most `SetGeogCS`
  errors: it compared GDAL's `OGRErr` to `CE_Failure`.
- Errors closing a `VicarFile` or `IbisFile` in its destructor are
  printed to stderr instead of ending the program. Call `close()` first to
  get them as exceptions. `GdalRasterImage.save_to_erdas` now raises an
  error if writing the file fails (this used to end the program).
- C++: classes that own a file, handle or buffer (`VicarFile`,
  `IbisFile`, `GeotiffFile`, `MemoryMapArray`, `RefractionMsp`,
  `Fft2dForward`, `Fft2dBackward`, the GSL wrappers, ...) can no
  longer be copied; a copy released the resource twice. `RsmPolynomial`,
  `PiecewiseLinear`, `RsmIndirectCovarianceB`, `LsmMatcher` and
  `QuaternionOrbitData` can't be copy assigned (the implicit assignment
  didn't make the deep copy their copy constructors do). Use the copy
  constructor.
- C++: constructors callable with one argument are `explicit`, except
  the intended conversions (a value to `AutoDerivative`, `ArrayAd`,
  `TimeWithDerivative`, `FrameCoordinateWithDerivative` or
  `ScLookVectorWithDerivative`; a `blitz::Array` to `GslMatrix` or
  `GslVector`). In particular `Geodetic`, `Ecr` and the other ground
  coordinates no longer convert implicitly from another
  `GroundCoordinate`, and `ImageCoordinate` and `VicarImageCoordinate`
  (which differ by a pixel) no longer convert into each other implicitly:
  write `Geodetic(gc)` or `ImageCoordinate(vic)`. Python is unaffected.
- Members that a constructor left uninitialized (mostly default
  constructors used before reading an archive) now start at zero, or for
  enums at the usual default. A default constructed `Rpc` has `rpc_type`
  `RPC_B` (it was undefined).
- Writing RSM TREs (`tre_string` of the `Rsm*` classes) or an orbit DES
  from more than one thread at a time could garble the output or throw:
  the writers shared static `boost::format` objects, which formatting
  changes. Each write now uses its own.
- Numbers read from VICAR labels (including the RPC fields), GDAL
  metadata (NITF corners, map projection values), GeoTIFF keys in VICAR
  files, QuickBird ephemeris headers and MSPI config files used
  `atof`/`atoi`, so a value that wasn't a number silently became 0. That
  is now an error. (C++: `parse_double`, `parse_int` and
  `parse_long_long` in `string_to_number.h`.)
- `RsmPolynomial`'s check for a zero crossing of the denominator could
  skip the last row of its test grid, because the grid points were added
  up from the spacing and could round past 1.
- `QuaternionOrbitData.interpolate` with a `TimeWithDerivative` (used for
  derivatives with respect to time) gave an inertial position whose z
  component was the Earth-fixed one.
- `SmoothImage` with a half size of 0 (no smoothing) smoothed with the 3x3
  filter anyway.
- A copy of an `RsmIndirectCovarianceB` lost its normalization, powers and
  parameters (the `RsmBParameterDesc` part).
- Printing an object (`str()`, `print_to_string`) and exception messages
  shorter than 4 characters came out wrong (`"A"` printed as `"Alah"`).
- `.json` shelves (`write_shelve`/`read_shelve` with jsonpickle) keep
  dictionary keys that aren't strings (`{3: "x"}` used to read back as
  `{"3": "x"}`). Existing `.json` files still read.
- The `tiepoint_to_error` program was Python 2 code (it could not even be
  compiled). It has been ported to Python 3, and updated for the current
  `TiePoint` API and matplotlib (`mlab.normpdf` and `normed` no longer exist).
- Program fixes found by the Phase T program tests: `surface_image_project`
  crashed with `--cover-image` and `--scale` together; `pan_to_ms_igc` with an
  IGC collection used `<orignal_index>` for the final collection instead of
  `<final_index>`; `height_to_color` used `np.int`, which numpy removed;
  `convert_reflectance` raised an undefined `RuntimeException`.
- More program fixes from the Phase T program tests: `gtproj2` (used by AFIDS
  `gtwarpxd`) read `IbisColumn.data`, which the 2.0 wrapper doesn't have, so it
  failed on every run, and treated a z column at index 0 as absent;
  `rpcorrsmfwd` failed for an RSM (`Rsm.image_coordinate` returns the image
  coordinate and a flag); `abachd` and `airmspi_dem` were missing imports.
- configure accepts a python with no libpython, such as conda-forge's
  python 3.15, as long as `Python.h` compiles. Before, the check that links
  against libpython stopped configure. The python extension modules don't
  link libpython, so nothing else changes.
- Added `--enable-python-editable-mode` to configure (and
  `PYTHON_EDITABLE_MODE=t` for make) to install the pure python code as an
  editable pip install.
- `geocal.pc` has `-pthread` in its flags again. Without it a program
  compiled with `pkg-config --cflags geocal` and `-std=c++23` stopped in
  Blitz's thread safety check ("Blitz is configured with
  --enable-threadsafe, but no compiler thread support is found").
- Added `--with-ecostress-source[=DIR]` to configure, and the test program
  `ecostress_archive_check` (run by `make check`, or alone with
  `make ecostress-archive-check`). It reads serialized objects taken from
  ECOSTRESS collection 2 and collection 3 `L1B_GEO_QA` products
  (`unit_test_data/golden/ecostress`), to check that data written by
  released versions still loads. The ECOSTRESS classes are compiled from an
  ecostress-level1 source tree, by default `../ecostress-level1` next to the
  GeoCal source, which has to be on its `geocal_2.0` branch (the whole
  ECOSTRESS C++ library is compiled, as a check that it still builds
  against GeoCal). Without it GeoCal builds as before and the test is
  reported as skipped. `script/extract_ecostress_archives.py` takes the archives out
  of a QA file.
- `make install` removes `.py` files in the installed `geocal_swig`
  directory that the build no longer installs (with their `.pyc` files).
  `geocal_swig/__init__.py` imports every `.py` file it finds, so a module
  left from an earlier install (e.g., `paint_class.py` after `PaintClass` was
  removed) made `import geocal` fail.
- `make coverage` works when the source directory is reached through a
  symlink, with a `CXX` that includes `-std=...`, and with an
  `LD_LIBRARY_PATH` holding other versions of the env's libraries. The
  coverage build uses the same MSP and MSPI-Shared libraries as the normal
  build (`COVERAGE_CONFIGURE_FLAGS` adds other configure options).
- Importing `geocal` no longer leaves OpenCV's library directory on
  `LD_LIBRARY_PATH`. This prepending broke system programs run through a
  shell, e.g., `subprocess.run(..., shell=True)`, on systems where the
  conda libraries didn't match the system ones.
- `IbisFile.column` now raises `RuntimeError` for an unrecognized column
  type. Before, it tried to raise a string, which itself fails with a
  `TypeError`.
- `VicarInterface` now closes the VICAR log file after the run.
- Python lists can now be passed where the C++ takes a `std::vector` of
  `Time`, `ImageCoordinate`, `InterestPoint` or `AutoDerivative<double>`,
  e.g., `PiecewiseLinear([t0, t1, t2], ...)`, `MeasuredTimeTable([t0, t1])`
  or `Vector_Time([t0, t1])`. Before, these raised a `TypeError` and you had
  to build a `Vector_Time` (etc.) with `push_back`. Iterating over these
  vectors now returns the actual objects. Before, it returned untyped SWIG
  pointers (and leaked memory). `Vector_Time` can now be pickled.
- `PiecewiseLinear` no longer has a `FunctionType` attribute. This was
  an unused variable of an anonymous enum type, not the type of the
  enum. The enum is now named `PiecewiseLinear::FunctionType`; the values
  `PiecewiseLinear.LINEAR`, `CONSTANT` and `LINEAR_TO_ZERO` are unchanged.
- Python code updated for ruff 0.17 (f-strings, sorted imports, file
  handles closed with `with`, removed Python 2 compatibility code).
  `bin/findepend.py` was updated from Python 2.
- Development environment updated to ruff 0.17.2 and mypy 2.4.0, and
  type stubs added for scipy, tabulate and seaborn (`scipy-stubs` is
  matched to the scipy version).
- Type checking support:
  - `geocal_swig` now installs a generated `__init__.pyi`, so type checkers
    (mypy, IDEs) see every SWIG class and its attributes. SWIG method
    signatures are still untyped (`Any`), except in modules that have a
    hand-written stub (currently `image_coordinate`).
  - `geocal` has an `__init__.pyi` listing its modules, so
    `from geocal import X` is understood by type checkers.
  - `geocal` passes mypy cleanly. Several wrong type hints were corrected;
    e.g. `RayIntersect2.ray_intersect` and `RayIntersect3.ray_intersect`
    are now documented as returning `TiePoint | None`.
- `ThreadPool` fixes. These affected anything run with more than one
  task, in particular `array_local_median` and
  `linear_gradient_bad_pixel_detection` (and the python
  `LinearGradientBadPixelDetection`) with `Number_task > 1`, which gave
  wrong results:
  - Tasks referred to the arguments of `add_task` after it returned
    (dangling references), so tasks could process the wrong data.
  - The pool couldn't be used again after `wait_tasks_finish`, so a second
    use in the same process silently ran nothing.
  - The pool's 10 threads were started when `libgeocal` was loaded, even if
    never used. This made every python process using geocal
    multi-threaded, which matters when multiprocessing forks. Threads are
    now only started when the pool is used.
  - An exception thrown by a task crashed the process (`std::terminate`).
    It is now caught and rethrown by `wait_tasks_finish`.
  - Using the pool from inside one of its own tasks, or from a second
    thread while the first still has tasks it hasn't waited for, could
    hang or give wrong results. Neither is supported, and both now throw
    an exception. Changing `number_thread` while tasks are pending also
    throws, and `number_thread` must be at least 1.
  - New C++ helper `parallel_row_blocks`, which divides rows into blocks
    for the pool and always waits for the tasks, even if one throws.
    `array_local_median` now uses it.
  - Since then (Phase 8): a function using the pool through
    `parallel_row_blocks` (all of geocal's: `array_local_median`,
    `linear_gradient_bad_pixel_detection`, the `Resampler`) can be called
    from several python threads at once. A second call waits for the
    first to finish and then uses the whole pool; it used to fail with
    "ThreadPool is already being used by another thread". Called from
    inside a pool task, it runs serially in that task instead of
    throwing. `linear_gradient_bad_pixel_detection` releases the GIL
    while it runs, like the other pool users. Calling `add_task` or
    `wait_tasks_finish` directly (C++ only) from a second thread or a task
    still throws.
- `IterativeMorphologicalDilation` with `RANDOM_ORDER`: each object has its
  own random generator, seeded when the object is created from the seed
  last given to `set_random_seed`. The generator was one static shared by
  all objects, so a result depended on what the process had filled before,
  and two threads raced on it. `set_random_seed` now affects only objects
  created after the call; the new `random_seed(S)` reseeds an existing
  object. `Resampler.set_max_step_ratio` is atomic. The other process wide
  settings (`Time.toolkit_time_interface`,
  `CartesianFixed.toolkit_coordinate_interface`,
  `Rpc.default_coordinate_converter`, `EciTodBurl.set_delta_ut1`) are
  documented as "set before starting threads".
- SPICE can be used from several threads: every CSPICE call (including
  those in `Time`, `SpiceKeplerOrbit` and `TleOrbit`) goes through one
  process wide lock, `SpiceHelper::spice_lock()` (C++), so the calls run
  one at a time. C++ code calling CSPICE directly should hold it. The
  planet constants (`PlanetConstant`, used by the planet coordinates),
  `SpiceKernelList.load_kernel` and `TleOrbit` are safe to use from
  several threads. A fork while another thread is in SPICE waits for it.
  Code holding the lock must not call python.
- `SpiceHelper.add_kernel` no longer changes the current directory while
  loading a kernel (the current directory is process wide, so another
  thread's relative file names broke meanwhile). A meta-kernel with
  relative file names (in `KERNELS_TO_LOAD` or `PATH_VALUES`, relative to
  the meta-kernel's directory as before) is loaded through a temporary
  copy with absolute names, removed as soon as SPICE has read it. This
  also covers `+=` assignments. A meta-kernel whose `KERNELS_TO_LOAD` or
  `PATH_VALUES` can't be parsed is an error. Behavior change:
  SPICE knows a kernel loaded by such a meta-kernel by its absolute name,
  so `kernel_loaded` needs that name, not the relative one from the
  meta-kernel. Behavior change: a meta-kernel loaded by another one must
  use absolute names (its relative names used to be relative to the outer
  meta-kernel's directory); add_kernel throws an exception if it doesn't.
  This also avoids
  a failure when SPICE reopens a binary kernel from such a meta-kernel by
  name later (it keeps only some open): the relative name no longer
  pointed at it once the directory was changed back.
- Bug fix: `SpiceHelper.geocal_to_et` (and so `Time.et`) checks for a
  SPICE error. The check was after the `return`, so a failed conversion
  silently returned garbage. `Time.time_acs` and `Time.acs` check too.
- `CameraRadialDistortion`, `RefractionMsp` and `DemMapInfo.intersect`
  no longer change the object while they run, so one object can be used
  from several threads at once (for `DemMapInfo`, apart from the tile
  caching of the underlying raster). They kept intermediate values in the
  object, and `intersect` turned `outside_dem_is_error` off while it ran,
  so another thread could get wrong results: a height outside the DEM
  came back as 0 instead of an exception. `RefractionMsp::f_r` (C++ only,
  a helper of the calculation) is no longer public.
- Bug fix: when orbits in a `CombineOrbit` overlap, a time in the overlap
  uses the orbit with the earliest `min_time`, as documented (of two with
  the same `min_time`, the one that ends first). Before, a first query in
  an overlap gave the later orbit, and a cache of the last orbit used
  made later answers depend on the earlier calls. The cache is gone, so
  `CombineOrbit` can also be used from several threads at once. Also, a
  time in an orbit that has a shorter orbit nested inside it, after the
  inner one ends, was reported as not found.
- `MapInfo` (its `resolution_x`, `resolution_y` and `resolution_meter`)
  and `OrbitCorrection` (`OrbitOffsetCorrection`,
  `OrbitPiecewiseCorrection`, given an uncorrected orbit that can) can be
  used from several threads at once. Before, they computed a value the
  first time it was needed and kept it without a lock.
- `Ipi` can be used from several threads at once. It starts each search near the time found by the previous call;
  that previous time is now kept per thread and per `ThreadPool` task, so
  each task of a parallel algorithm starts the same way whichever worker
  runs it, and two runs with the same number of threads and tasks give
  the same results. Results can differ from a
  serial run, or with a different division into tasks, within the time
  tolerance. A copy of an `Ipi` no longer carries the previous time. New
  `ThreadPool::task_serial` (C++ only), a number for the task the thread
  runs.
- `QuaternionOrbitData`, `OrbitQuaternionList`, `OrbitListCache`,
  `OrbitArray` and `OrbitQuaternionListOffset` can be used from several
  threads at once. Before, the CartesianInertial values of a
  `QuaternionOrbitData`, and the orbit list entries filled in on first
  use, were filled in without a lock. A C++ class derived from
  `OrbitQuaternionList` that fills in entries lazily must read an entry
  only after `check_lazy_evaluation`, and not change `orbit_data_map`
  after its constructor (the ECOSTRESS orbits already do this).
- `IpiImageGroundConnection` can be used from several threads at once
  (if its orbit, camera, time table, DEM and image can). Before,
  `cf_look_vector_arr` kept its cache of look vectors in one array
  without a lock, remade whenever the number of subpixels changed; now
  the threads share one, replaced (not changed) when the number changes.
  Saving one no longer adds it to the camera's observers again.
- `GlasGfmCamera`, `MspiGimbal` and `AirMspiOrbit` can be used from
  several threads at once, and `AirMspiIgcCollection` can hand out its
  image ground connections to several threads (the connections read
  their images through `TiledFile`, which isn't thread safe yet). Before,
  they filled in values the first time they were needed without a lock.
  `AirMspiL1b1File` reads its row numbers once (`std::call_once`).
  `MspiGimbal::read_config_file` now updates the rotation (before, a
  rotation already calculated was kept) and notifies the observers.
- `OgrWrapper` (and so `OgrCoordinate`, `OgrCoordinateConverter` and a
  projected `MapInfo`) can be used from several threads at once. GDAL's
  coordinate transformations aren't thread safe, so each thread now gets
  its own copy, cloned the first time it uses the wrapper. C++ only:
  `transform()`, `inverse_transform()`, `cf_transform()` and
  `cf_inverse_transform()` return the calling thread's copy, and are no
  longer `const` (GDAL's `Transform` isn't), so callers need no
  `const_cast`. The wrapper keeps its own copy of the
  `OGRSpatialReference` it is given, marked thread safe in GDAL (3.10 and
  later): changing that `OGRSpatialReference` after making the wrapper no
  longer changes the wrapper, and `ogr_ptr()` is no longer the pointer
  passed to the constructor.
- `IgcCollectionOrbitData` and `IgcCollectionRollingShutter` can be used
  from several threads at once (if the orbit, camera, DEM and images
  can). The image ground connection for each image is now made when the
  image is added (and remade when the orbit or camera changes, or the
  collection is loaded), not the first time it is asked for. Before,
  that first call changed the collection without a lock (two threads
  could crash it) and registered the new connection with the orbit,
  which collections sharing an orbit (such as `subset()`) did
  unprotected. `subset()` still makes a collection whose connections
  register with the same orbit, so like the constructors it needs the
  orbit to itself. What this changes:
  - Making a connection evaluates the orbit at the image's time, so the
    constructor, `add_image` and setting `orbit` or `camera` now throw
    if that fails for any image (a time outside the orbit, say), and
    change nothing; before, only using that image failed. They also
    cost one orbit evaluation per image.
  - Loading (unpickling) a collection evaluates the orbit too, so a
    file based or SPICE orbit needs its data then. It doesn't throw if
    an image fails: that image's `image_ground_connection` throws the
    error, and setting an orbit that covers all the images repairs it
    (set the orbit before the camera).
  - A null orbit or camera throws as soon as a connection is made for
    it (before, it crashed when used).
  - `IgcCollectionOrbitData` checks that its time list is as long as
    its image list (before, a longer one read past the end of the
    others), and both check their lists' lengths when loaded.
- `ImageGroundConnection::image_coordinate_jac_parm_fd` and
  `IgcCollection::image_coordinate_jac_parm_fd` are no longer `const`
  (C++ only; python is unchanged). They change the parameters while they
  run and put them back after, so nothing else may use the object then;
  a `const` function is now one that is safe to call from several
  threads at once where the class says so. A C++ subclass that overrides
  them needs the `const` removed too (mark it `override`, so the compiler
  reports one left `const`; without `override` it silently stops being
  called through the base class).
- Thread safety is marked per class, opt-in (Phase 8 step 8.6). New:
  `ThreadSafety` (`NOT_THREAD_SAFE`, `THREAD_SAFE`), and
  `thread_safety(obj)` and `thread_unsafe_reason(obj)`, which say whether
  an object (with everything it holds) can be used from several threads
  at once, and if not, which part isn't marked. Threaded algorithms run
  serially when given an object that isn't. `ThreadPool.serial_run_count()`
  counts the calls that did. A python subclass of a geocal class is never
  thread safe, so a threaded algorithm given one runs it in the calling
  thread only. In C++: `GenericObject::thread_safety_self` and
  `thread_safety_members`, the `GEOCAL_THREAD_SAFE(Class)` mark (it
  applies only to that exact class: a subclass, in geocal or downstream,
  must be marked itself), and `parallel_row_blocks_if_safe`. Marked so far:
  `OrbitQuaternionList`, `OrbitArray`, `OrbitQuaternionListOffset`,
  `OrbitOffsetCorrection`, `OrbitPiecewiseCorrection`, `PiecewiseLinear`,
  `CombineOrbit`, `TleOrbit`, `Ipi`, `IpiImageGroundConnection`,
  `CameraRadialDistortion`, `GlasGfmCamera`, `RefractionMsp`, `MapInfo`,
  `OgrWrapper`, `OgrCoordinateConverter`, `KeplerOrbit`,
  `QuaternionOrbitData`, `SimpleCamera`, `QuaternionCamera`, `SimpleDem`,
  `SimpleDatum`, `MemoryRasterImage`, `RasterImageMultiBandVariable`,
  `CombinedImageMask`, `CombinedGroundMask`, `GeodeticConverter` (and the
  360 and radian variants), `ConstantSpacingTimeTable`,
  `VelocityAberrationExact`, `OrbitDataImageGroundConnection`,
  `ImageGroundConnectionCopy`, and the values `Time`,
  `TimeWithDerivative`, `AutoDerivative`, `FrameCoordinate`,
  `FrameCoordinateWithDerivative`, `Eci`, `Ecr`. A downstream class that
  derives from `OrbitCorrection`, `ImageGroundConnection` or
  `RasterImageVariable` and holds geocal objects of its own should override
  `thread_safety_members` (calling the base's) if it is ever marked.
  Everything reports `NOT_THREAD_SAFE` if Blitz++ wasn't built thread safe
  (`configure` warns about that).
- A third level, `ThreadSafety.COPYABLE` (Phase 8 step 8.7): an object that
  can't be shared between threads, but of which each thread can use its own
  copy. An object graph is as safe as its least safe object. In C++:
  `GEOCAL_COPYABLE(Class)` marks a class, `per_thread_copy(obj, n)` makes `n`
  deep copies through serialization (sharing inside the object is kept in
  each copy; file names are copied as absolute paths), and
  `parallel_row_blocks_copied(obj, ...)` gives each task the object itself
  if it is thread safe, its own copy if it is copyable, or runs serially.
  `parallel_row_blocks_if_safe` still runs a copyable object serially. Built
  without boost serialization, a copyable object counts as
  `NOT_THREAD_SAFE`. No class is marked copyable yet.
- `IgcMapProjected.read_double_parallel(Lstart, Sstart, Number_line,
  Number_sample, Number_task=-1)` calculates an area of the map projected
  image in parallel with the `ThreadPool` (blocks of rows), when the
  `ImageGroundConnection` and `MapInfo` are thread safe; otherwise
  serially, with the same answer. The first threaded algorithm that uses
  the marking. `IgcMapProjected` no longer keeps the grid's image
  coordinates in member arrays.
- Bug fix: `IgcMapProjectedMultiBand` with a grid spacing above 1 filled
  only the first lines of a grid cell (one per band) where a corner of the
  cell had no image coordinate (the fallback to calculating each pixel
  looped over the bands instead of the lines and samples). The rest of the
  cell was left with whatever the array held.
- `OrbitCorrection::orb_uncorr` is private (C++ only; it was never in
  python). Read it with `orbit_uncorrected()`. Assigning it bypassed the
  value the class works out from it once.
- Development environment pins SWIG to 4.4, matching the committed
  wrappers (it was pinned to `<4.4.0`, so regenerated wrappers used an
  older SWIG than the rest).
- Python test warnings cleaned up; `pytest.ini` now uses `--strict-markers`.
  A misspelled `pytest.mark.skp` meant `test_generate_tie_point_collection`
  ran wherever the geocal test data was available, overwriting the
  simulated test data file.
- Bug fixes found while adding type hints (`mypy --disallow-untyped-defs`):
  - Writing or reading a GLAS/GFM covariance with a separate error
    covariance for each post (a 3-D `errcov_c2`) didn't work: the shape
    check always failed, the write used the wrong field and never set
    `common_posts_cov`, and the cov wrapper looked up the matrix size with
    the wrong index.
  - `DesCSEPHB` difference checking compared `min_time` with itself, so a
    difference in start time was never reported.
  - `TiePointCollectPicmtch` (and its helper) failed with the default
    `log_file=None`.
  - `SpiceIgc.image_coordinate` raised `TypeError` instead of
    `RuntimeError("ImageGroundConnectionFailed")` when it couldn't find a
    point.
  - `OutTempLocalTarget.error_exists` raised `TypeError`.
  - `ShapeFeature.__len__` took an extra argument, so `len()` failed.
  - The `isis_to_igc` HiRISE handler passed a float sample spacing where an
    integer is expected.
  - Log handler flushing in tie point collection used a misspelled logger
    name (`geoca1-python`).
- Small behavior changes from the same work:
  - The metadata attribute that `GlasGfm.igc` adds to the igc is now
    spelled `dynamic_range` (was `dyanmic_range`).
  - `GlasGfm.igc` raises a `RuntimeError` naming the missing DES if the
    CSSFAB, CSEPHB or CSATTB DES is missing, rather than failing later with
    an `AttributeError` on `None`. Similarly for other required inputs
    (e.g., `tie_point_grid` with an `aoi` but no `dem`, `pleides_rpc` with a
    missing XML element, `SpiceKernelByTime` with `.bsp`/`.bc` files but no
    `kernel_file`).
  - `GlasGfm.create` is now a `staticmethod` (it was always called that way).
  - `GlasGfmSpdcfComposite` raises an error for an unrecognized SPDCF
    family, rather than storing `None`.
  - Uses the non-deprecated `cv2.SIFT.create` instead of
    `cv2.xfeatures2d.SIFT_create`.
- `Resampler` changes:
  - `resample_field` and `empty_resample` can take the data as a numpy
    array (at the original resolution, not magnified by the number of
    subpixels), so you no longer need to copy it into a
    `MemoryRasterImageFloat`. The `RasterImage` versions still work.
  - `resample_field` is multithreaded, using the `ThreadPool`
    (`ThreadPool.thread_pool().number_thread` sets the number of
    threads). It has a new last argument `Number_task` (default -1 uses
    4 x the number of threads, and does small data in a single thread). It
    is about 5x faster for a 10000 x 10000 subpixel resample with 10
    threads (0.97 s -> 0.19 s), and no longer creates a magnified copy of
    the data. Results are the same apart from floating point round off in
    the averages (about 1e-15 relative).
  - The constructors and `determine_range` are also multithreaded, and the
    constructors have a new last argument `Number_task`, the same as
    `resample_field`. For 10000 x 10000 subpixels with 10 threads: the
    constructor from arrays 1.4 s -> 0.17 s, `determine_range`
    1.1 s -> 0.09 s (these include the new projection checks described
    above). The `RasterImage` constructor interpolates the
    coordinates as it goes rather than creating the full size
    interpolated arrays with `MagnifyBilinear`, so it uses much less
    memory (2.6 s -> 0.45 s for 5000 x 5000 coordinates, nsub 2,
    including the projection checks). Apart
    from the missing coordinate changes and the `RasterImage` constructor
    interpolation fix above, the results are identical to before.
  - Bug fix: `resample_field(Fname, Data, ...)`, which writes a VICAR file,
    passed `Fill_value_threshold` as the `Use_smallest_ic` argument, so the
    threshold was ignored, and any nonzero threshold turned on
    `Use_smallest_ic`.
  - The C++ unit tests for `Resampler` were never built (the test file
    wasn't in `implementation.am`). They are now, with tests comparing
    against the old algorithm.
- New `Resampler.create_from_lat_lon(Latitude, Longitude, Mi,
  Num_sub_pixel, Boundary=1, Fill_value_threshold, Number_task)`. This
  builds a resampler directly from swath latitude and longitude, all in
  C++: it converts to the coordinates of Mi, finds the part of the swath
  that falls in Mi (padded by `Boundary` raw pixels), interpolates
  centered on the raw pixels (the same as
  `scipy.interpolate.RegularGridInterpolator`, linear with extrapolation)
  and trims to the part that is used. It always matches Mi exactly. This
  replaces `build_resampler` in maia-misc-tools: for the PACE OCI granule
  used there it gives identical output, and takes 0.66 s rather than
  20.7 s.
  - The part of the swath used is given by the new attributes
    `swath_line_start`, `swath_number_line`, `swath_sample_start`,
    `swath_number_sample` and `has_swath_range` (and in python
    `line_range` and `sample_range` slices). Data passed to
    `resample_field` and `empty_resample` must be subset to this range,
    e.g., `r.resample_field(d[r.line_range, r.sample_range])`, and a
    different size throws an exception. Resamplers from the other
    constructors cover the whole swath, and `line_range`/`sample_range`
    select all the data, so you can always subset with them.
  - Serialization (and pickling) includes the swath range. Older
    serialized `Resampler` objects still load, with the full swath.
  - `Resampler.data_index` (the output line and sample of each subpixel,
    -9999 for missing coordinates) is now available in python, mostly
    for testing.
  - New python unit tests in `tests/unit/resampler_test.py`.
- `safe_matplotlib_import` works again. An earlier cleanup had removed its
  test import of `matplotlib.pyplot`, so it never fell back to the `agg`
  backend. The fallback also used `matplotlib.use(warn=...)`, which
  matplotlib no longer accepts.
- Bug fixes found by the Phase T test expansion (each has a unit test):
  - `MeasuredTimeTable.time` (and `time_with_derivative`) read one past the
    end of the time list at line `max_line + 1`, the end of its allowed range.
    `OrbitListCache` asks for exactly that line, so `igc_mex_hrsc` (and other
    code using an `OrbitListCache` on a `MeasuredTimeTable`) aborted in builds
    with `_GLIBCXX_ASSERTIONS`, and read past the vector otherwise. Found on
    rifle with the Mars HRSC data.
  - `WorldView2CloudMask` can be serialized (its helper class and
    `MagnifyReplicate` weren't registered).
  - `ImagePointDisplay::image_point` never drew in sample 0.
  - `Ipi.image_coordinate_extended` (and the `_with_derivative` versions)
    was one line off for points outside the time table: it extrapolated
    from the padded `min_time`/`max_time` instead of the first and last
    line. Results outside the time table change by about a line.
  - `RasterImage.write` of a non-contiguous array (e.g. a transposed or
    strided numpy array) wrote the wrong data.
  - `ImageGroundConnection.compare_igc` left the distance unset (instead
    of NaN) where the true IGC fails.
  - The `QuaternionOrbitData` offset constructor crashed when the start
    orbit data was built from Cartesian fixed coordinates.
  - VICAR programs (e.g. `picmtch5`), `VicarArgument` and IBIS files with
    no rows indexed an empty vector, which aborts in builds with
    `_GLIBCXX_ASSERTIONS` (gcc 15 unoptimized builds).
  - `VicarTiledFile` read one element past the end of its line buffer,
    with the same effect.
  - `vicarb` installed outside the AFIDS conda env failed with
    `V2TOP: Undefined variable`.
  - `IgcMultiplePass.subset` picked the wrong images for any index past
    the first collection.
  - `SpiceToolkitCoordinateInterface.to_inertial`/`to_fixed` with
    velocity used a stale (or zero) 6x6 state matrix. (The
    `to_*_with_vel` functions the coordinate classes use were correct.)
  - `TiePointCollect` with `ref_image` and no `map_info` called the
    nonexistent `igc1.coverage` (now `cover`).
  - `DemGenerate.height_all(all_image=True)` passed the object instead of
    the end sample.
  - `OutLocalTarget.remove` left the `.error` file behind.
  - `SpotReflectance.dn2TOAReflectance` always raised; it now converts
    through the radiance (gain and bias), using the pan solar geometry for
    the pan band.
  - `warp_image` passed `Path` objects where a `str` is required.
  - `ShapeFile` no longer raises from `__del__` when its constructor fails.
  - The unix time toolkit (used without SPICE) parsed dates days off
    (month and year passed in the wrong convention), and printed times
    one second early for fractions under 0.5 s.
  - `Exception` copies lost their message when more text was appended.
  - `GalileoCamera` derivatives with respect to the focal plane radius
    were about half what they should be.
  - `IgcRayCaster` with `include_path_distance` returned the wrong path
    distance for every position after the first.
  - `import geocal` failed unless `AFIDS_VDEV_DATA` and `SPICEDATA` were
    set: the `SrtmDem`, `CopernicusDem`, `TrexDem` and `GdalTrexDem`
    bindings made a `DatumGeoid96` as the default value of `D` at import
    (and shared that one object between all the DEMs made without a
    datum), and two `glas_gfm` functions had `Time.parse_time` default
    values. `D=None` (the default) now makes a `DatumGeoid96` for the
    object; the times are made when the function runs.
  - `CartLabMultifile::create_subset_file` (`Landsat7Global`, the SRTM and
    other multifile databases) could fail at random ("not recognized as
    being in a supported file format", a crash) or silently write wrong
    pixels when the subset spanned more than one VICAR tile and was coarser
    than the tiles (a downsampling subset is read in large pieces, which
    GDAL 3.10 and later reads from the tiles in parallel threads, and the
    VICAR GDAL plugin before 1.14 isn't thread safe; a subset at the tiles'
    resolution wasn't affected). The VRT is now read in one thread (found in
    EMIT, which subsets Landsat band 3/4 at 2x; ECOSTRESS production, band
    62 at native resolution, wasn't affected; also fixed in geocal 1.28). See
    `claude_notes/vrt_multithread_vicar_plugin_issue.md`.
  - `IgcRayCaster` with `Number_line_framelet` above 1 cast only the first
    line of each framelet after a call to `number_sub_line`,
    `number_sub_sample`, `number_integration_step` or
    `include_path_distance` (the setters sized the cache for one line).
  - `AveragedImageGroundConnection.image_coordinate_jac_cf` and
    `image_coordinate_jac_parm` only scaled the first column.
  - `RasterAveraged` and `RasterSubSample` with a factor of 0 crashed with
    an integer divide by zero; they now raise an exception.
  - `DemToRaster` returned the first tile's heights for every tile.
  - `VicarLiteFile.read_int` failed on byte swapped FULL data.
  - `VicarFile.label_set` of a double with a property stored it as REAL,
    so it read back as garbage.
  - `PosExportOrbit` looped forever on a file it couldn't open; it now
    raises an exception.
  - `Rpc.fit` with blunder detection put the sample observation of a
    rejected blunder back into the fit (missing braces). Fits with
    blunders change.
  - The `Rpc` parameter jacobian for type A RPCs had terms 7-10 in the
    wrong order, so fitting a type A RPC (and its jacobians) was wrong.
  - `GdalRasterImage` ignored the requested tile line size.
  - GDAL creation and open options (e.g. `TILED=YES`) could be silently
    lost; `gdal_openex` with no options failed to open.
  - The RPC `error_random` term was never read back from GDAL metadata.
  - `GeotiffFile` terminated the program instead of raising an exception
    when a file couldn't be opened.
  - `quaternion_to_nitf` (array version) indexed rows instead of columns.
  - `GdalMultiBand` printing crashed for newly created files.
  - `NitfImageGdal.write_to_file` failed for an image read with GDAL
    (`data_size` was never set).
  - `RpcImage.fit` (`fit_coarse`, `fit_fine`) fitted a temporary copy of
    the RPC, so the image's RPC never changed; its match diagnostics
    were also out of step after the first iteration.
  - `MaterialDetect` distance images returned the classification instead
    of distances, and could return unfilled data.
  - `ImageGroundConnection.image_coordinate_jac_parm_fd`,
    `IgcCollection.image_coordinate_jac_parm_fd` and
    `Rsm.image_coordinate_jac_parm` change the parameters while they run.
    If the calculation threw (e.g. `ImageGroundConnectionFailed` for a
    point off the image), the parameters were left changed; they are now
    put back.
- `CombineOrbit.orbit_list` is always sorted by `min_time`. It was sorted
  only after the first `orbit_data` call.
- Bug fixes from the triage of Phase T's unfixed bugs (each has a unit test):
  - `PosCsephb.pos_vel` with a `TimeWithDerivative` read one row past the
    end of the data at the last time point, and `AttCsattb.att_q` with a
    `TimeWithDerivative` and LINEAR interpolation gave the wrong attitude
    when the quaternion sign flips between two points (the orbit DES
    classes).
  - `OrbitQuaternionList.position_cf` used the first point's velocity at
    both ends of the interpolation, so it disagreed with
    `orbit_data(T).position_cf` (by 273 m in the test).
  - `YprOrbitData(QuaternionOrbitData, euler_order)` always decomposed the
    attitude as ZYX and only relabeled the angles, so yaw, pitch and roll
    were wrong for any other order. An invalid character, the wrong length
    or a repeated axis in `euler_order` now throws (it was ignored).
  - Without SPICE or the SDP toolkit, the built-in leapsecond table used
    dates built from 365 day years (the 2016-12-31 leapsecond was placed
    around 2016-12-26), so times near a leapsecond were off by a second.
  - `ArgusOrbit`, `QuickBirdTimeTable`, `QuickBirdEphemeris` and
    `QuickBirdAttitude` raise a GeoCal `Exception` naming the file when it
    can't be opened (they gave a `std::ios_failure`).
  - Interpolating between two nearly equal attitude quaternions (less than
    1e-8 rad apart, as attitude corrections often start out) gave
    derivatives several percent off, which affected jacobians through
    `OrbitOffsetCorrection` attitude corrections between time points and
    anything else that interpolates attitude (`QuaternionOrbitData`
    interpolation, `AttCsattb`, QuickBird attitude); the value version
    ignored the second quaternion.
  - `IgcRollingShutter.image_coordinate` used the full orbit while
    `ground_coordinate` uses an orbit interpolated over the image, so they
    weren't inverses (0.08 sample off in the test); `image_coordinate` now
    uses the interpolated orbit too. Results change by up to a fraction of a
    pixel.
  - `QuaternionCamera.principal_point_with_derivative` returned garbage in
    python (the wrapper declared the wrong return type).
  - The `fit_*` flags of `ArgusCamera` and `QuickBirdCamera` read past the
    end of an empty parameter mask (a segfault from python); they now have
    the `QuaternionCamera` parameters. On `MspiCamera`, which has its own
    parameters (yaw, pitch, roll), the `QuaternionCamera` `fit_*` flags now
    raise an exception.
  - With a velocity aberration model (`NoVelocityAberration`,
    `VelocityAberrationExact`), `image_coordinate` of
    `OrbitDataImageGroundConnection` and the other classes using
    `OrbitData.frame_coordinate` ignored the model and applied the default
    first order correction, so it wasn't the inverse of `ground_coordinate`
    (1.5 samples off with `NoVelocityAberration`).
    `VelocityAberrationExact.velocity_aberration_reverse` is implemented (it
    raised). With refraction, `sc_look_vector` and its derivative version
    now return the same vector.
  - `ray_cast_ground_coordinate` returned ground points off by up to km (the
    DEM intersection used the huge resolution it passes to get one
    subpixel). `IgcRayCaster` has an optional `intersection_resolution`
    argument.
  - `Ipi` (and `IpiImageGroundConnection`) image coordinates with
    derivatives ignored the derivatives of the ground point, and
    `time_with_derivative` accepted solutions off the side of the camera
    that `time` rejects.
  - The serialized form of `ArgusCamera` and `QuickBirdCamera` now includes
    their parameter mask (it was empty); older archives still load, with
    every parameter fitted.
  - Derivatives with respect to time of the attitude of any orbit given in
    inertial coordinates (`KeplerOrbit`, `HdfOrbit` with ECI data, SPICE
    orbits, ...) were missing the Earth's rotation, because the rotation
    between `CartesianInertial` and `CartesianFixed` was given no time
    derivative. Jacobians that go through a time shift change, e.g.
    `IpiImageGroundConnection.image_coordinate_jac_parm` for camera
    rotations was 10% off.
  - `RsmGrid.max_x`, `max_y` and `max_z` returned one grid spacing past the
    last node, so range checks accepted points just outside the grid; and
    `RsmGrid.fit` ignored the z spacing `set_z_range` asked for. Grids
    fitted with `set_z_range` change.
  - `RsmGrid` wrote and read the sample grid values of the RSMGGA TRE with
    the number of fractional *row* digits. A TRE with different row and
    column digit counts, from or for other software, was misread; GeoCal's
    default (the same count for both) was unaffected.
  - `RsmMultiSection.fit_start` with data, followed by `fit_section` (the
    parallel fit), aborted the process: the section ranges were empty.
  - `activate_ground_correction` of `RsmAdjustableParameterA` and
    `RsmDirectCovarianceA` (and their constructors' ground correction flag)
    left out "Ground X proportional to X", so the ground correction had 11
    parameters instead of 12. Adjustable parameter and covariance TREs
    written with ground correction change.
  - `RsmAdjustableParameterB` raises an exception for a TRE with ground
    space adjustable parameters or the basis option, which it doesn't
    support (it misread the rest of the TRE).
  - `Rsm.polish_intersection` failed with a bracketing error when the
    starting point was already the solution.
  - Printing a default constructed `RsmAdjustableParameterA`,
    `RsmAdjustableParameterB`, `RsmDirectCovarianceA`,
    `RsmIndirectCovarianceB` or `RsmBParameterDesc` crashed python.
  - `ImageMaskImage::area_any_masked` treated an area ending exactly at the
    last line or sample as outside the image (masked, or an exception with
    `OUTSIDE_ERROR`) (triage #28).
  - `PyramidImageMatcher` now ends with a match at the full resolution image
    (level 0); before, it stopped at the image averaged by 2. Results are
    more accurate and sigmas are smaller (behavior change). With
    `only_accept_finest_resolution`, a match at a coarse level now goes on
    to the finer levels; before, it returned a failure straight away
    whenever the start level was above 1 (triage #29, #30).
  - `RasterAveraged` and `RasterSubSample` RPCs now give the reduced image's
    coordinates; only the line and sample scales were divided, not the
    offsets (about 1700 lines off for a typical image). `RasterSubSample`'s
    `MapInfo` is now shifted to match its data (pixel k is the high
    resolution pixel k n, not the center of the n by n block). Behavior
    change (triage #31).
  - `MagnifyBilinear` is now centered on the raw pixels: magnified pixel k
    is at raw position (k + 0.5) / Magfactor - 0.5, the same as its RPC,
    `MagnifyBilinearImageGroundConnection` and `Resampler` (the `Resampler`
    centering fix had not reached it). Before, the data and `MapInfo` were
    corner aligned (raw k / Magfactor), (Magfactor - 1) / 2 magnified pixels
    off from the RPC and ground connection. The image is now number_line *
    Magfactor x number_sample * Magfactor (was (number_line - 1) * Magfactor
    x ...), extrapolating linearly at the edges. It shares the interpolation
    with `Resampler` (`MagnifyBilinear::centered_cell`, `interpolate_cell`),
    which also removes the static stencil variables that made it unsafe to
    use from several threads. Behavior change: `PanSharpen` output moves
    (the multispectral data now lines up with the pan band) (triage #32).
  - `array_local_median` with `ARRAY_LOCAL_MEDIAN_REPEAT`: the corner pixels
    now get the value of the nearest full window (the left corners kept a
    truncated window value). An array smaller than the window in a direction
    is left truncated in that direction (it read out of bounds) (triage
    #33).
  - `GeometricTiePoints::add_point` now notifies observers when it appends a
    point, not only when it replaces one, so a `QuadraticGeometricModel`
    refits when points are added, as documented (this was the cause of #34,
    not serialization). `picmtch5` refits its model itself, so it no longer
    observes the tie points (its results are unchanged).
    `QuadraticGeometricModel::fit_transformation` throws for fewer than 3
    tie points (`min_tp_for_fit`); it aborted in GSL. A model constructed
    with fewer than 3 points is the identity until there are enough, and
    `enough_tie_point_to_fit` requires 3 (triage #34, #35).
  - `TiledFile` (`GdalRasterImage`, `VicarRasterImage` and the other tiled
    files): block reads (`read`, `read_double`, `copy`) now see pixels
    written but not yet flushed. Block writes now flush changed tiles first
    and drop the cached tiles they overlap; before, single pixel reads of a
    cached tile returned the old values, and flushing a changed tile could
    overwrite the block just written (triage #36).
  - RPC offsets, scales and errors written to GDAL metadata (`gdal_rpc`) and
    VICAR labels (`VicarFile::rpc`) are now the shortest string that reads
    back exactly; they were written with `%.4f`, which lost precision for
    small scales (0.4% for a scale of 0.0123 degrees). Behavior change: more
    digits in files (triage #37).
  - `Fft2dForward.data_out` and `Fft2dBackward.data_in` (1.x
    `Fftw2dForward`, `Fftw2dBackward`) are now Nrow x (Ncol / 2 + 1), the
    packed layout of a real transform. They
    were Nrow x Ncol views of it, so every row after the first was wrong
    (triage #38).
  - A failed image match (`CcorrMatcher`, `LsmMatcher`, `CcorrLsmMatcher`,
    `PyramidImageMatcher`, `PhaseCorrelationMatcher`) now returns NaN for
    the location and sigmas; they were left unset (uninitialized from
    Python) (triage #39).
  - `ImagePointDisplay` constructors that create a file now set up its color
    table (and zero the image); nothing called `initialize`, so the output
    had no color table (triage #40).
  - `LsmMatcher` with a negative window size throws a range error; it threw
    `bad_alloc` before the checks (triage #41).
  - `WorldView2CloudMask`: a read starting on the last line or sample
    covered by the averaged data returned clear instead of the cloud mask
    (triage #42).
  - `warp_image` (gtwarpxd) now writes the distortion table in the reference
    image's pixel space, as gtwarpxd expects (it applies the table after
    mapping with the GeoTIFF labels). It wrote the input image's line and
    sample, so the output didn't match the input at all, with or without
    `polyfit`. `img_in` must have a map projection (gtwarpxd needed that
    already) (triage #43).
  - `VicarFile`: GLAS/GFM is written to `<stem>_glas_gfm.xml` (or `.ntf`);
    it used the same name as the RSM, so setting both kept only the second,
    and reading the other then failed. Double labels can be read
    (`label<double>` always threw, since VICAR reports them as REAL) at full
    precision; REAL labels read from python (`f[key]`) are doubles, and
    python `label_set` with a float writes a double (it wrote a 6 digit
    float). The label list of a file open for writing is kept up to date by
    `label_set` and `label_delete` (it was only read when the file was
    opened) (triage #44, #45).
  - `HdfFile`: `read_attribute<T>` reads scalar (rank 0) attributes (it
    needed rank 1); `read_attribute<std::vector<std::string>>` reads fixed
    length string arrays and throws for a non string attribute (it read
    garbage or segfaulted); an attribute name with no group is an attribute
    of the root group (`has_attribute` threw) (triage #49).
  - `GdalMultiBand::close` releases the GDAL dataset, so the file is really
    closed (it kept a reference). It is no longer const; `set_rpc` and
    `set_map_info` after `close` throw (triage #50).
  - Writing to a `GdalRasterImage` opened read only (or closed) throws at
    the write; it used to fail in the destructor's flush, which aborts the
    program. A `Gdal` destructor that can't flush reports the error instead
    of aborting. A geodetic `MapInfo` that crosses 180 degrees (for example
    a `Geodetic360` map written to a file and read back) becomes
    `Geodetic360`, so points east of the dateline are in the map; before, it
    read back as `Geodetic` with x past 180 and those points were far
    outside it. (`Geodetic360.longitude` returning -180 to 180 is
    documented, not a bug: `longitude360` gives 0 to 360.) (triage #51, #52)
  - `OgrCoordinate(Ogr, GroundCoordinate)` returns after the Cartesian fixed
    transform instead of redoing the conversion through latitude and
    longitude (triage #53). The two routes differ by rounding, about 1e-7 m
    in map coordinates. Python passes every point as a `GroundCoordinate`,
    so a `Geodetic` from python takes the Cartesian fixed route too, where
    1.28 took the latitude and longitude one (e.g. a `GdalDem` height in a
    projected DEM differs from 1.28 by up to 2e-7 m).
  - Printing an `ArrayAd<double, 4>` prints the Jacobian one variable at a
    time (Blitz can't print the 5D Jacobian; it printed "5D Array is not
    supported" to stderr) (triage #54).
  - `MemoryDem`, `ImageMaskImage`, `QuickBirdTimeTable`, `MemoryMultiBand`
    and `HdfOrbit_EciTodBurl_TimeAcs` (with `OrbitArray_EciTodBurl_TimeAcs`)
    can be serialized; they weren't registered. `QuickBirdTimeTable` and
    `HdfOrbit` save the file name and read the file again when loaded. New
    golden archives (triage #56).
  - `CartLabMultifile` (and `VicarCartLabMultifileSetup`, `SrtmDem` data and
    the other multifile classes) throws a GeoCal `Exception` naming the
    directory when it doesn't exist, also when reading a serialized object
    (it was a Boost `filesystem_error`). `VicarCartLabMultifileSetup` can't
    be read back from serialization: the directory has to exist, which is
    fundamental to the class (accepted; documented in the class comment)
    (triage #57).
  - Reading a serialized `SrtmDem` no longer reads `ELEV_ROOT` and its SRTM
    data first (the constructor with default arguments did that before the
    archive was read; it threw when `ELEV_ROOT` wasn't set) (triage #58).
  - Python crashes fixed: `is_geodetic_360` on a raster with no `MapInfo` is
    False (it segfaulted); the `data` property of a `CalcRaster` or
    `CalcRasterMultiBand` implemented in C++ (e.g. `ScaleImage`) works (it
    segfaulted; it was only usable from a python derived class);
    `MemoryDem.elevation_data` is a numpy array, a read only copy that can
    be assigned back (it was an unusable opaque `boost::multi_array`
    pointer); printing an `IgcRollingShutter` with no image works. Test that
    `Exception("hi").what()` is "hi" (fixed in Phase 1) (triage #61, #62,
    #63, #64, #68).
  - `AirMspiIgc.view_azimuth` interpolates with the right weights; line and
    sample were swapped (triage #78).
  - The python `AirMspiIgc` georeferences HDF-EOS 5 (GRP) files whose
    structure metadata continues past `StructMetadata.0` (files with many
    grids, e.g. the 8 grid AirMSPI GRP files). GDAL only reads
    `StructMetadata.0`, so it couldn't parse these, the image had no
    `MapInfo`, and `ground_coordinate` failed. `AirMspiIgc` now reads the
    UTM grid itself and assigns it through a `vrt://` connection string.
  - `AirMspiL1b1(Fname, Swath, ...)` passed its tile size arguments to the
    `AirMspiL1b1File` constructor as the first and last L1B1 line, so the
    image started one line late, reported one line too many, and reading
    its first line failed. (Only with MSPI-Shared.)
  - The AirMSPI chain test camera model in `unit_test_data/mspi` was only
    partly converted to the new principal point (`X0`/`Y0`) format: its
    real to paraxial `b0` coefficients still had the principal point taken
    out, and `Y0` for row 32 was -0.08 rather than -0.008 mm. The forward
    and inverse camera models disagreed by up to 50 lines, and
    `AirMspiIgc` ground to image round trips were off by about 0.4 line.
    The coefficients are now those of `AIRMSPI_CONFIG_CAMERA_MODEL_0003`.
    Golden serialization archives for the AirMSPI classes (built only with
    MSPI-Shared) are added.
  - `abachd` `import_image_ms` names the image from the band count rather
    than the loop variable left over from its loop (same name, but it failed
    with no bands) (triage #80).
  - `VicarFile` now throws an `Exception` when asked to write compressed
    (BASIC or BASIC2) REAL or DOUB data. The VICAR RTL crashes (a
    segmentation fault) on it. Compressed files must also be written in
    order (the RTL returns status -82 otherwise); that is the RTL's
    restriction, tested in `vicar_raster_image_test.cc` (triage #47).
  - Removed dead code: the `ShapeFile` check that removed an existing `.shp`
    file never ran (it compared a tuple to `.shp`; OGR overwrites the file
    anyway) (triage #79, #81).
- The vendored libsdbx R*-tree library is gone; `LocationToFile` uses the
  Boost.Geometry R-tree. The `sdbx/` headers and the libsdbx documentation
  are no longer installed, and `location_to_file.h` no longer includes
  them. Behavior change: when several files cover a point,
  `LocationToFile.find` returns the one added first, and `find_region`
  returns the files in the order they were added (before, the order was
  whatever the tree walk gave). `GdalMultiFile` and the CartLab multifiles,
  which use the first file in the list that has the point, now pick the
  file added first where files overlap. The const functions can now be
  called from several threads at once.
- C++: `boost::filesystem` is replaced by `std::filesystem`. Where it
  shows in the C++ API: `GeoCal::lexically_normal` takes and returns a
  `std::filesystem::path` (it is now `std::filesystem::path::lexically_normal`
  with a trailing separator dropped, so the results are the same, except
  that `"/.."` gives `"/"`), and `SpiceHelper::kernel_list` holds
  `std::filesystem::path`. The configure flag `-DBOOST_FILESYSTEM_VERSION=3`
  is gone.
- `GeoCalTempFile` now creates the (empty) file when constructed, with
  `mkstemp`, so no other process can take the name; the name is
  `geocal_XXXXXX` in the temporary directory. Before, it only picked a name.
  It throws if the file can't be created.
- C++: `boost::lexical_cast` is gone. String to number conversions that
  used it (TRE fields, MSPI config values, SPICE body numbers, ARGUS orbit
  files, ...) use the new `GeoCal::string_to<T>` (`string_to_number.h`),
  with the same rules (the whole string must be the number). A bad value
  now throws `GeoCal::Exception` ("Can't convert "..." to an integer")
  instead of `boost::bad_lexical_cast`; in python both are a
  `RuntimeError`, with the new message. TRE fields longer than 1000
  characters no longer overflow a buffer.
- C++: `boost::format` is replaced by `std::format` (the RSM TRE and the
  CSEPHB/CSATTB DES writers). The TRE and DES text is unchanged (checked
  byte for byte for every RSM golden archive and the DES test orbits).
  `str_check_size` in `tre_support.h` now takes the formatted string,
  and `write_optional` a `std::format` string.
- `boost::date_time` is replaced by `std::chrono`. Where it shows: the
  built in time conversion used when neither SPICE nor SDP is available
  (`Time.parse_time`, `Time.to_string` and, without SPICE, `Time.acs`
  and `Time.time_acs`) no longer depends on the local time zone (it used
  `mktime`), and a date that doesn't exist ("1996-02-30") is now an error
  instead of being rolled over into the next month. Without SPICE,
  `Time.time_acs` passed `parse_time` a string with no trailing "Z", which
  that conversion rejects; fixed.
- C++: `boost::multi_array` is replaced by `blitz::Array`. Changed C++
  API: `TiledFile::read` returns and `TiledFile::write` takes a
  `blitz::Array<T, D>` (any layout; `write` copies a non-contiguous array
  first); `MemoryMapArray` takes its extents as `blitz::shape(...)` and an
  optional `blitz::GeneralArrayStorage`, and `data()` is a `blitz::Array`;
  `MemoryRasterImageRef::data()` and `MemoryDem::elevation_data` are
  `blitz::Array` (index with `(i, j)`; note that copying a `blitz::Array`
  shares its data). `RasterImage::read_array` is removed: use the
  `read(Lstart, Sstart, Number_line, Number_sample)` overload, which
  returns a `blitz::Array<int, 2>`. The `TiledFile` index type is
  `std::ptrdiff_t` (the same type as before). The python API is unchanged.
- `IpiImageGroundConnection.cf_look_vector_arr` compared the wrong
  dimensions of its look vector cache, so it rebuilt the cache on almost
  every call (and could reuse a cache built for another subpixel count if
  the camera's sample count equaled the subpixel line count).
- `libgeocal` now links only the compiled Boost libraries `iostreams` and
  `serialization` (plus `process` with Boost 1.88 and later), and
  `geocal.pc` no longer lists `boost_regex` and `boost_date_time`. Code
  built against geocal that uses those Boost libraries itself needs to
  link them itself.
- C++: `BOOST_FOREACH`, `boost::noncopyable`, `boost::scoped_ptr` and
  `M_PI` are no longer used. Classes that derived from
  `boost::noncopyable` now delete their copy operations instead (they no
  longer have `boost::noncopyable` as a base class). `GeoCal::pi` is
  `std::numbers::pi`.
- `GlasGfmCamera` with a `delta_sample_pair` that isn't a whole number
  now works: it was truncated to an integer internally, so 2.5 acted as 2,
  and a value below 1 divided by zero. Whole numbers give the same results
  as before.
- GeoCal is now compiled with `-Wconversion` (the build has every warning
  flag cxx-python-skeleton has). No behavior change apart from the
  `GlasGfmCamera` fix.
- C++: `geocal_serialize_support.h` no longer puts
  `using boost::archive::polymorphic_iarchive;` and
  `using boost::archive::polymorphic_oarchive;` in the global namespace.
  Code that named those types unqualified needs `boost::archive::` (or its
  own `using`).
- Numbers in VICAR labels and GDAL metadata no longer depend on the
  process's locale. With a locale that uses a decimal comma (after
  `locale.setlocale(locale.LC_ALL, "")` on such a system, which GUI
  toolkits also do), an RPC or a map projection written to or read from
  a VICAR or GDAL file was silently wrong ("35.8606" read as 35), or the
  map projection was reported missing. `parse_double` and the label
  writers now use `std::from_chars` and `std::format`. `parse_double`
  throws for a number out of the range of a double.
- The `MODELTRANSFORMATIONTAG` label written to a VICAR file (a rotated
  map projection) has all 16 numbers with 12 significant digits. Four of
  them (among them the y offset) were written with 6.
- `PosExportOrbit` throws for a line that is too short or isn't numbers.
  Such a line was read as zeros.
- Copying a `TiePoint` that has no ground location yet no longer crashes
  (`TiePoint(TiePoint(3))` in python was a segmentation fault). Assigning
  a `TiePoint` (C++) no longer keeps the target's old image coordinate
  for an image the source has none for.
- A negative size is an error (`Exception`), where it used to crash or
  give an unrelated error: `RasterImage.read` and `read_double`
  (`read(1, 1, -2, -2)` was a segmentation fault), the same for
  `RasterImageMultiBand`, the `MemoryRasterImage` constructors,
  `TiePoint(-1)`. A size of 0 is still fine and gives an empty result.
  `RsmGrid.read_tre_string` likewise for an RSMGGA TRE with a negative
  number of x or y points (it was `std::bad_alloc`, an abort under the
  sanitizers), and every other count read from a TRE or DES that sizes an
  array or a loop: `RsmMultiSection`, `RsmDirectCovarianceA`,
  `RsmAdjustableParameterA` and `B`, `RsmIndirectCovarianceB`, and
  `PosCsephb.des_read` and `AttCsattb.des_read` ("Negative number of
  sections in TRE: -1" and the like; some read with no error, some
  crashed). The parameter indexes of an RSMAPA or RSMDCA TRE must be 1 to
  the number of parameters, each used once (an index past the end was
  used to read and write outside an array; a blank or 00 index is an
  unused parameter, as before), an RSMDCA covariance size
  must fit the TRE (99999 asked for 80 GB), and an RSMGGA TRE must have at
  least one z plane.
- `MaterialDetect.material_raster_image_for_class(Class_id)` returns one
  class's distance image. The method was bound as `material_raster_image`,
  which the property of that name (all the classes, as bands) replaced, so
  python couldn't call it (in 1.x too). It and `material_dif` throw for a
  class id the IBIS file doesn't have (they returned zeros).
- `VicarLiteFile` of a file that can't be opened says "Trouble opening file
  F for reading: " and the reason, as a library exception (it was
  "basic_ios::clear: iostream error"). A file that isn't VICAR (empty,
  cut off in its label, a text file, a directory, a bad `LBLSIZE`) gives
  "Trouble reading the VICAR label of file F: " and what is wrong, where
  it gave a stream or `std::string` error, or for a text file a message
  of whatever memory followed the first word. A file cut off before its
  EOL label, a non numeric label value ("Label NL in file F: ...") and a
  negative NL, NS, NB, NLB or NBB are errors naming the file too.
- Python docstrings again have the documentation written at a function's
  definition in a `.cc` file (most of the library's functions), not only
  their signature. 1.x had it.
- `MapInfo.scale` throws for a scale factor that isn't greater than 0. A
  factor of 0 gave a map with -2147483648 pixels.
- `serialize_write` and `serialize_write_binary` write to a temporary file
  in the same directory and rename it over the file when the write has
  finished. A write that fails (a full disk, an exception part way) now
  leaves an existing file as it was, where it used to leave a truncated
  one, and a reader never sees a half written file. The permissions of a
  replaced file are kept, a symbolic link stays and its target is
  replaced, and something that isn't a regular file (`/dev/stdout`) or a
  directory we can't create a file in is written directly, as before.
- Errors reading an archive name the file: a missing file is "Trouble
  opening file X for reading: No such file or directory", and a file
  that is cut short, empty or not the kind of archive its name says is
  "Trouble reading file X: ...". These were "input stream error", and
  `std::bad_alloc` for an XML file read as binary.
- File names with spaces work in `rsm_write_nitf`, `rsm_read_nitf`,
  `glas_gfm_write_nitf` and `glas_gfm_read_nitf` (the command was split
  at white space). C++: `boost_pcall` and its relatives also take the
  command as a `std::vector<std::string>`.
- `CartLabMultifile::create_subset_file` (the SRTM, Landsat and other
  multifile classes) calls GDAL's VRT builder and `gdal_translate` as
  library functions. It used to run the `gdalbuildvrt` and
  `gdal_translate` programs through the shell, which needed them on the
  `PATH` and failed for a directory name with a space. The output file is
  the same, byte for byte. Bad `Translate_arg` options are an `Exception`.
- The Unix time toolkit (used when GeoCal is built without SPICE and the
  SDP toolkit) printed a time one second early when the fraction of the
  second rounded up to 1.000000 ("04:13:30.9999996" printed as
  "04:13:30.000000"; now "04:13:31.000000"), and accepted a time of day
  that doesn't exist ("T25:61:61"), which is now an `Exception`.
- The error for extra characters after a TRE shows only those
  characters. It could also show the rest of an uninitialized buffer.
- Reading an RSMIDA TRE with some, but not all, of the four timing fields
  (NRG, NCG, TRG, TCG) or of the three ground reference point fields
  blank is an `Exception`. It used the blank fields' (missing) values,
  which is undefined behavior.
- `OgrWrapper` no longer deletes its coordinate transformations twice
  when one of them can't be created while an object is loaded from an
  archive.
- Phase 10's first fix batch (`claude_notes/bug_hunt_fix_plan_1.md`; all
  but two also in 1.28):
  - `reference_surface_intersect_approximate` raises `RuntimeError`
    (`ConvergenceFailure`) for a look vector that misses the reference
    surface, in every coordinate class. Only `Ecr` did; `Eci`, `EciTod`,
    `EciTodBurl`, `PlanetFixed` and `PlanetInertial` returned a position of
    NaN. It also raises for an observer outside the surface whose look
    vector points away from it: every class returned the point on the far
    side of the planet. (An observer inside the surface still gets the
    intersection behind it, which `Dem.intersect` uses.)
  - `DoughnutAverage.cvdnorm` takes bands 1 to `number_band()`. Band 0
    read outside the data, and band 2 was refused.
  - A library error raised in a `multiprocessing` worker reaches the parent
    as its `RuntimeError` with the message (its `cpp_exception` can be
    pickled; the copy has no stack trace). New in 2.0, fixed.
  - `QuickBirdTimeTable.time(ic)` returns `(Time, FrameCoordinate)` like
    every other time table. New in 2.0, fixed.
  - `RasterImage.write(line, sample, value)` takes a float value. An
    integer image stores it truncated toward zero, as the C++ `write`
    always has (`write(1, 1, 1.7)` stores 1): round first if you want the
    nearest value.
  - The first point of a `PosExportOrbit` has the velocity of the first
    interval (it was NaN). Two points at the same time raise, and a last
    line without a newline is read.
  - `CcorrMatcher` and `CcorrLsmMatcher` compute in double: with pixel
    values above about 5000 (16 bit data) the integer sums overflowed and
    the match failed.
  - `MapInfo()` has a transform of zeros, and an `RsmGrid` that isn't
    fitted yet has NaN values (both were uninitialized memory, which also
    went into archives). An `RsmGrid` with a negative size raises.
  - VICAR labels and parameters are written and read with `.` as the
    decimal point whatever the process's locale. Under a decimal comma
    locale `label_set(name, 1.5)` wrote `DBL=1,5.0`.
  - An image from `MaterialDetect` keeps its `MaterialDetect` alive, and a
    `RasterImageTileIterator` its image; using either after the other was
    dropped read freed memory.
  - These raise an exception instead of crashing or reading outside the
    data: `GeotiffFile.has_key`, `get_key` and `set_key` with a key that
    isn't a GeoTIFF key or has another type; `VicarFile` label calls with a
    key of 2048 characters or more, or a property name longer than 132
    (the VICAR library's `MAX_STRING_SIZE`; 137 aborted the process); `VicarLiteDem.elevation`
    outside the file; `MemoryRasterImage(image, 0, n)`; band numbers in a
    `MaterialDetect` IBIS file outside the image;
    `AirMspiIgcCollection.subset` with an index out of range (the check
    was there but never threw).
  - `IgcMsp.ground_coordinate(ic, dem)` uses the DEM it is given.
    `CartLabMultifile.create_image_chip` passes `error_threshold` to
    `gdalwarp`. `TiePointCollect(use_intersection=True)` raises
    `ValueError`: the option has been ignored for a long time; pass the
    `map_info` of the intersection.
  - `VicarInterface` runs in a temporary directory in the system's
    temporary directory when the current one can't be written.
- Phase 11, fix plan 2 (`claude_notes/bug_hunt_fix_plan_2.md`), step P1:
  the findings new in 2.0.
  - A property returning a value object (`Time`, `MapInfo`,
    `AutoDerivative`, the coordinates, the RSM polynomials,
    `SpiceKernelList`, ...: any bound class that can be copied) returns a
    copy, as a method always has. It was a view of the member, so
    `t0 = orb.epoch; orb.epoch = t0 + 10` changed `t0` too, and
    `f = cam.focal_length_with_derivative; f *= 2` wrote into the camera
    past its setter. Write a changed value back through the property
    (`cam.focal_length_with_derivative = f`). Array properties returned by
    a C++ `const` reference are read only views, as since the nanobind
    bindings; `AutoDerivativeDouble.gradient` is now a read only copy (a
    view changed with later arithmetic on the value). The rule is in the
    rules library (`cxx_python_rules_nb.h`), for every binding.
  - `MapInfo.coordinate_to_index(x, y)` with arrays returns the two index
    arrays, as `index_to_coordinate` does (it returned `None` and the
    output arrays given were left 0); arrays of different shapes raise.
    `RsmBase.initial_guess(line, sample, z)` returns `(x, y)` and
    `RsmAdjustableParameter.adjustment(gc)` (and of `RsmAdjustableParameterA`
    and `B`) returns `(gc_adjusted, line_delta, sample_delta)`; they lost
    their results.
  - `WithParameterNested` and `WithParameterShare` can be pickled again.
  - A python subclass of `OrbitCorrection` can pass its orbit to
    `super().__init__(orbit)`, as in 1.28 (only the default constructor was
    bound, and `orbit_uncorrected` has no setter).
  - A tie point sigma of 0 or less (or NaN) raises: in
    `TiePoint.image_coordinate(i, ic, line_sigma, sample_sigma)`, in
    `TiePointCollection`'s residuals and jacobians (for a tie point read
    from a file), in `Rpc.fit` (C++), and in `SimultaneousBundleAdjustment`
    for `dem_sigma`, `gcp_sigma`, `tp_sigma` and `psigma` (`ValueError`). The
    residuals were infinite, so the fit failed later with an unrelated
    message.
  - A child process made by `fork` keeps working with a `SPICEDATA` too
    long for CSPICE after its parent has exited: it makes its own short
    link to the kernel directory.
  - `DatumGeoid96` reads a compressed (BASIC) geoid file again, through the
    VICAR library (not thread safe); an uncompressed one is still read memory
    mapped. New in 2.0, fixed.
  - A `make dist` tarball builds, tests and installs (files the build,
    install and tests use were missing: the python package, the nanobind
    rules headers, pocketfft, test data). A new file under `python/` or
    `unit_test_data/` has to be listed in its `.am` file to be in it.
- Phase 11, fix plan 2, steps P2 and P3: real values, write errors, the
  collinearity residual, Fortran order.
  - A Fortran order or transposed numpy array (`np.asfortranarray(a)`,
    `a.T`) is read in the right order where the library hands the data to
    C: `RasterImageMultiBand.write` (and a tiled file's write) wrote it
    transposed, and an object that kept such an array (the `kappa_inverse`
    of `CameraRationalPolyomial`) pickled it transposed. The test is now on
    the strides (`is_c_contiguous`, in the rules library).
  - Images that hold real values keep their fractions (decision D6):
    `RasterImage.copy_needs_double()` says an image holds real values (a
    float file or memory image, a calculated image, a wrapper of one), and
    for those the default `read_double` reads the real values (it was the
    `int` read), `copy_raster` (and `GdalRasterImage.save`, `save_to_erdas`)
    copy in double, and the in-memory copies are `MemoryRasterImageFloat`.
    Now right: `read_double` of the bands of `GdalRasterImage.read_all_bands`
    of a float file, of `RasterSubSample` and `MapReprojectedImage` of a real
    image, and of `RasterMultifile` (the multifile DEMs); the heights of
    `CopernicusDem`, `SrtmDem`, `TrexDem`, `GdalTrexDem` (and `UsgsDem`,
    `Srtm90mDem`) from Float32 tiles (123.75 read as 123); copying a
    `MemoryRasterImageFloat`, a `MemoryRasterImageRef` of floats, a
    `MapReprojectedImage` or a `RasterMultifile`; `IgcMapProjected` and
    `IgcSimulated` with their default `Read_into_memory`,
    `AveragedImageGroundConnection(..., True)` and `RpcImage`'s averaged and
    reference copies, which were all 0 for a reflectance of 0.19 to 0.77.
    The averages those copy (an averaging factor above 1, which
    `IgcMapProjected` picks whenever the map is coarser than the image) are
    no longer truncated to integers for an integer image either: a result
    changes by up to 1 DN (0.45 on average). Those in-memory copies take
    twice the memory of the `int` copy they replace (8 bytes a pixel).
    `MapReprojectedImage` of an integer image without averaging still
    reads the truncated interpolation, as before. `memory_raster_image_copy`
    (C++) makes the right copy of an image.
  - `RasterImage.read` (and `operator()`, `read_ptr`) are `int`: a value
    outside the range of `int` (a `UInt32` of 2^31 or more, a large float)
    comes out wrong with no error. Use `read_double` for those (documented,
    not changed).
  - `QuickMosaic` with a NaN fill value mosaics (it compared with `==`, so
    every pixel stayed fill).
  - A write error that GDAL reports raises (a full disk, say): `flush`,
    `close` (when it closes the file) and `GdalMultiBand.close` check what
    GDAL returns and its last error, so a program that ended with status 0
    and a cut off file (through the VICAR plugin, for one) now fails with
    GDAL's message. The destructor can't raise: it prints the error, so
    call `close()` to see it. Not yet for GeoTIFF: GDAL 3.13 itself doesn't
    see a failed GeoTIFF write (libtiff prints it, and `FlushCache` and
    `Close` succeed), so that case is still silent.
  - `IpiImageGroundConnection.collinearity_residual` and its jacobian
    include the refraction and velocity aberration of the `Ipi`, as
    `image_coordinate` does: the residual was up to a pixel (0.97 at 30
    degrees off nadir with `RefractionSdp`) where `image_coordinate` is
    exact, so a bundle adjustment with refraction was biased by that much.
    With a correction the jacobian's ground part is a central difference.
    `IgcRollingShutter` stores a refraction that it uses nowhere (not in
    `image_coordinate` either), so its residual is consistent; unchanged.
- Phase 11, fix plan 2, step P4: edges and pixel conventions (decision D2).
  One convention, written in the class comments of `RasterImage` and
  `MapInfo`: pixel i covers [i - 0.5, i + 0.5), with its centre at i. A
  point read or interpolation is valid at every centre, 0 to n - 1
  inclusive; the area of an image is -0.5 to n - 0.5, so the outer half of
  an edge pixel is inside; where a value is needed there, it is the edge
  centre's (one sided, the same at both edges). New helpers
  `pixel_area_contains` and `clamp_to_centres` (C++, `bilinear_interpolate.h`).
  These change numbers at the edges only:
  - `RasterImage.interpolate` (and `interpolate_derivative`) accept the last
    pixel centre, line `number_line - 1` and sample `number_sample - 1`
    (they raised). A bilinear interpolation no longer reads a neighbour with
    weight 0.
  - The resamplers fill the edge pixels: `MapReprojectedImage`,
    `GeometricModelImage`, `IgcMapProjected` (and `IgcMapProjectedMultiBand`),
    `IgcSimulated`, `RpcImage`, `Rpc.rpc_project` and `RayCaster.next_radiance`
    take a point anywhere in -0.5 to n - 0.5 of their input, with the edge
    value in the outer half pixel. They gave 0 or the fill value from the
    last centre on (and at a first centre computed as -1e-13), so
    `MapReprojectedImage(m, m.map_info)` of an image had zeros in its first
    and last column; at twice the resolution the outer row and column on
    every side were zero.
  - `DemMapInfo` (every DEM on a grid): the height is interpolated up to the
    last row and column, and in the outer half pixel of every edge it is the
    edge value (a point there raised, or gave the datum, with
    `outside_dem_is_error` false). `gradient` (so `slope_riserun`,
    `slope_degree`, `aspect`, `slope_and_aspect`) is right in the second to
    last row and column (it was half) and defined in the last (it raised or
    gave 0), with the same half slope across the edge as at the first row and
    column. `MemoryDem.jacobian` follows the height. `slope_and_aspect`
    interpolates the gradient vector for the aspect: between grid points
    whose aspects are either side of north it went the long way round
    through south (180 where 0 was right); elsewhere the aspect changes
    slightly (the aspect of the interpolated gradient, not the interpolated
    angle), the slope not at all.
  - `GroundMaskImage.mask` and `region_masked` mask the border pixels (the
    last row and column, and the outer half of every edge pixel, were
    "outside", so not masked by default).
  - `MapInfo.intersection` and `map_union` use the outer corners of the
    other map: with another pixel size they were a pixel off (99 x 100 for a
    map at half the resolution). Equal pixel sizes are unchanged.
  - `MapInfo.change_to_geodetic360` raises for a map that crosses longitude 0
    (decision D7c): it moved half of it.
  - `MagnifyReplicate` and `MagnifyBilinear` no longer change the map of
    their input (the input's pixel size was divided in place), and
    `MagnifyReplicate`'s map moves by (m-1)/(2m^2) of a raw pixel (0.125 at
    2): its first pixel is centred at raw (0.5 / m - 0.5), as its data and
    `MagnifyBilinear` have it.
  - `Ipi.image_coordinate` (and its `_with_derivative` forms) accept camera
    samples -0.5 to number_sample - 0.5 (they took 0 to number_sample).
  - NITF corners (finding 122, maintainer's decision): the corners
    `NITF_CORNERLAT`/`LON` are the **outer corners of the image**, as afids
    writes and reads them. `GdalRasterImage.set_rpc` (`gdal_rpc`) writes them
    there, as before; `VicarFile`'s RPC setter (so `VicarRasterImage.rpc`)
    now does too (it wrote the corner pixel centres, half a pixel inside);
    and `GdalRasterImage.map_info_from_nitf_corner` reads them as the outer
    corners (it took them for the corner pixel centres, so a round trip was
    half a pixel off at each corner and the pixel size 3 to 5 percent off on
    a small image). GDAL places the GCPs of the NITF IGEOLO corners at the
    corner pixel centres, so a NITF whose corners GDAL wrote from a
    geotransform gives a map half a pixel larger on each side. See
    `claude_notes/rpc_and_nitf_corner_pixel_convention.md`.
  - `CcorrMatcher` tries the last offset of its search (the search was one
    pixel short on one side of each direction), accepts a template or target
    that ends on the last line or sample, and matches at a fractional
    reference location: the template is centred on the nearest pixel and the
    result moved by the fraction (it truncated, so a reference location of
    100.7 gave a result 0.7 pixel low). `CcorrLsmMatcher` starts from that.
    In the tests, `SurfaceImageToImageMatch` results moved by 0.02 and 0.1
    pixel.
  - `RayCasterResampler.final_rad_step` and `final_rad_step_double` read the
    input image at the ray caster's samples (`RayCaster.start_sample`, new;
    0 unless an `IgcRayCaster` has a `Start_sample`); they read from sample
    0, so 100 samples to the left for a start sample of 100.
  - `QuickBirdTimeTable.time` takes lines -0.5 to 0 (inside the first
    pixel), and `image_coordinate` the times of the first and last half
    lines.
  - `Resampler` puts a point exactly on a map pixel edge in the pixel after
    it (it rounded half to even), so it agrees with `determine_range`, which
    now also takes index -0.5: a swath that only touched the map's edge was
    filled by one and skipped by the other.
  - `OgrCoordinate.to_utm` at longitude 180 is zone 60 (it was 0).
  - `PosCsephb` and `AttCsattb` with nearest neighbour interpolation take
    the nearest sample (they took the one before). Lagrange interpolation
    shifts its window at the first and last intervals instead of cutting it
    short: `LAGRANGE_3` was 0.54 m off there with 10 s samples, now as good
    as in the middle.
  - `DatumGeoid96` interpolates across the date line (a step of up to 8 cm
    at longitude 180) and answers at the poles (it raised within 0.024
    degree of them). `DidDatum` wraps at the date line and clamps at the
    poles (it read past its grid at longitude 180 and latitude -90).
  - `GdalRasterImage.overview(n)` has the overview's map and RPC (it had
    the full resolution file's transform with the overview's size): a band
    of another size than its dataset gets the dataset's map and RPC scaled
    to its pixels.
  - `RasterImage.footprint_geometry` and
    `ImageGroundConnection.footprint_geometry` use the outer corners of the
    corner pixels (they were half a pixel off), and the connection's size,
    so one with no image works.
- Phase 11, fix plan 2, step P5: geometry and derivatives.
  - `ArrayAd_double_1` has no `cols` or `depth`, and `ArrayAd_double_2` no
    `depth`: they read past the array's extents (garbage, or a crash). Only
    the extents of the rank are bound.
  - `KeplerOrbit.orbit_from_tle` reads the two digit year as TLEs define
    it, 57 to 99 as 1957 to 1999 (it read every year as 20yy: a 1998 TLE
    gave an orbit in 2098).
  - `MapInfo.rotated_map` keeps the resolution of the map at the place it
    is used: it matched it over a fixed box at latitude 10 to 20, so a
    0.5 m geographic map rotated at latitude 60 came out 0.471 m, at 75
    0.391 m.
  - The gradient of `x ** 0` at `x = 0` is 0 (it was NaN, 0 times
    infinity), and so is that of `0 ** y`.
  - The derivatives of `CameraRadialDistortion` (and
    `CameraRadialDistortionAndTransform`) include the distortion's own
    dependence on the position: `sc_look_vector_with_derivative`,
    `frame_coordinate_with_derivative` and every jacobian built on them
    held it constant, about 2% off at the detector edge. Values unchanged.
  - `ArgusCamera.frame_coordinate` uses the principal point (it used the
    image centre, the principal point's default): with the principal point
    moved, as a fit does, the round trip was off by the move.
  - `DemMapInfo.height_range` (every DEM on a grid) takes the datum's
    undulation at the right pixel (line and sample were swapped), and an
    area wholly below the ellipsoid has its own maximum (it was 0). The
    range starts the ray casters' intersections.
  - `Rpc.ground_coordinate(ic, height)` and `Rsm.ground_coordinate_z` solve
    to 0.01 pixel, as documented (they stopped at 0.1: up to 0.04 pixel off).
    RSMs fitted through them move by up to 0.09 pixel (golden archives of the
    RSM classes remade). In the tests, the RPC that `generate_rpc` makes for
    a 1000 x 1000 corner of the test RPC no longer has a pole in the image
    (finding 158's case); the check for one is still to come.
  - `Rsm.image_coordinate_jacobian` (and so `ground_coordinate_z`'s solve
    and `RsmImageGroundConnection.image_coordinate_jac_cf`) includes the
    derivative of an `RsmAdjustableParameter`'s adjustment (it was 3% to 20%
    off with A or B corrections).
  - `KeplerOrbit`'s velocity (and so its attitude) is right at perigee and
    apogee: it was NaN where the eccentric anomaly was exactly 0, the epoch
    of an orbit with mean anomaly 0. Elsewhere the velocity changes in the
    last bits (the golden archives holding a `KeplerOrbit`'s data remade).
  - `IgcRollingShutter.image_coordinate` finds the ground points of the
    first and last lines (it raised: the root was at the end of its
    bracket), and solves the time to 1e-4 of a line time (0.01 was 0.2
    pixel in sample for an image moving 20 pixels a line time). Its
    `time_table` setter takes the new table's tolerance (it kept the old
    one's: 2 lines off for a table 1e5 times finer, also after pickling).
  - `Time.parse_time` (SPICE) takes a fraction of a second only after a
    seconds field: it took the first ".ddd" anywhere, so "JD 2457056.5" was
    12 hours off and "2015-02-03 10:30.5 UTC" 29.5 s off.
  - `orbit_data(TimeWithDerivative)` of six orbits gives derivatives
    (decision D8; they returned none, so a jacobian through them was zero
    or partial with no error): `OrbitTimeShift` and `OrbitScCoorOffset`
    pass through the derivatives of the orbit they wrap (with time and
    with its parameters, so a fit behind them moves the orbit);
    `SpiceOrbit`, `SpiceKeplerOrbit`, `SpicePlanetOrbit` and `TleOrbit` give
    the position's derivative with time from their velocity (velocity and
    attitude held constant).
  - The default `image_coordinate_jac_cf` (every connection without its
    own: `IpiImageGroundConnection`, `OrbitDataImageGroundConnection`,
    `IgcRollingShutter`, python subclasses) is a central difference with a
    1 m step (it was one sided, 0.1 m, below the noise of an iteratively
    solved `image_coordinate`: 1% to 33% off with refraction), one sided
    only where a step leaves the image. Bundle adjustment jacobians change.
  - `OffsetImageGroundConnection.parameter_with_derivative` works with
    gradients set when the connection inside has no parameters (it raised,
    so `add_identity_gradient` failed on an offset over an RPC).
    `ImageGroundConnectionCopy`, `OffsetImageGroundConnection` and
    `AveragedImageGroundConnection` with no image of their own have the
    size of the connection they wrap (averaged for the averaged one; they
    said 0 x 0), and the offset one forwards `has_time` and `pixel_time`.
  - `SubCamera` has the parameters of its full camera (it had none, so a
    collection over a `SubCamera`, as for CTX sample subsets, fitted
    nothing). Setting them through the `SubCamera` notifies its observers.
  - `WithParameterShare.parameter_mask` is read from its first object each
    time (decision D9; it was a copy taken when the object was added, so a
    mask set later, `cam.fit_focal_length = False`, wasn't seen), and its
    setter sets every object's mask (it set a copy the objects didn't
    see). `WithParameter` has a virtual mask setter, which raises for a
    class whose mask can't be set; `QuaternionCamera` has one.
  - `RpcImageGroundConnection` and `RsmImageGroundConnection`
    `cf_look_vector` point down, from the top of the RPC's height range
    (the RSM's z range) to its bottom (decision D7b): it was a point at the
    height offset and a 10 m vector up, so `Dem.intersect` and
    `IgcRayCaster` walked away from the ground and failed. The interface's
    comment says so for every connection.
  - `IpiImageGroundConnection` and `OrbitDataImageGroundConnection`
    `cf_look_vector` (and the Ipi's `cf_look_vector_arr`, which the ray
    casters use) apply the connection's velocity aberration and refraction
    as `ground_coordinate` does, so the ray meets the ground point (it was
    21 m off with `NoVelocityAberration`, 0.2 m with
    `VelocityAberrationExact`, 2.8 m with refraction; with neither set it
    is unchanged). With refraction the ray goes through the refracted point
    at height 0 (refraction bends it; a straight ray is off at other
    heights by a small fraction of the refraction). New
    `OrbitData.cf_look_vector_corrected` (C++). The Ipi's
    `cf_look_vector_arr` takes the frame line from the time table (it used
    the loop index modulo the framelet size: up to 3 pixels off for a
    framelet camera with a start line not a multiple of the framelet, and
    for `IgcRayCaster`'s one line at a time).
  - The latitude of a `GroundCoordinate` (decision D7a): `latitude()` and
    `height_reference_surface()` are each class's own (geocentric for
    `Geocentric`, planetocentric for the planets, geodetic for `Geodetic`
    and `Ecr`), as the corrected comments now say; `lat_lon_height` gives
    the geodetic latitude and ellipsoid height for every class.
    `Geocentric` is unchanged. The callers that need the geodetic latitude
    convert first: `Rpc.image_coordinate` and `image_coordinate_jac_parm`
    of a `Geocentric` point (it was 20 km off), `Rpc.fit`, `generate_rpc`,
    `rpc_project` (new `Rpc.rpc_lat_lon_height`, C++),
    `RpcImageGroundConnection`'s jacobians (now also right for a planet
    RPC), `LnLookVector.enu_to_cf`, `TiePointCollection.data_array`,
    `SpiceDem.surface_point` (SPICE's planetocentric latitude, from the
    position), and in python `tie_point_extension`'s GCP differences, the
    local frame of `image_ground_connection.py` and `AirMspiIgc`. A point of
    another body given to an RPC of a planet now raises (it was read as
    the planet's latitude and longitude).
  - `Time.time_unix` and `Time.unix_time` are documented as what they are
    (decision D7d as decided): PGS time plus a fixed offset
    (`unix_time == pgs + 725846400`), equal to POSIX time only before the
    first leap second after 1993 (10 s off since 2017). No change in value;
    convert a POSIX time through `Time.parse_time` of its UTC string.
  - `IgcArray.image_coordinate_jac_parm(i, gc)` has a column per parameter
    of the collection, image i's own placed at its parameters (it returned
    the image's columns alone, which put image 1's derivatives on image 0's
    parameters). The bundle adjustment used `collinearity_residual_jacobian`,
    which was right.
- Phase 11, fix plan 2, step P6: stale state (observers, caches, pickling).
  - A DEM set on an `AveragedImageGroundConnection` or a
    `MagnifyBilinearImageGroundConnection` (`igc.dem = ...`) survives
    pickling: the copy took the DEM of the connection inside again, with
    no error. `AveragedImageGroundConnection`'s archive format is version 1
    (it saves its DEM; version 0 archives load as before), and
    `MagnifyBilinearImageGroundConnection` pickles through its archive (it
    was pickled as its constructor arguments; those pickles still load).
  - `AveragedImageGroundConnection` and
    `MagnifyBilinearImageGroundConnection` forward `has_time` and
    `pixel_time` of the connection they wrap, at the original image's
    position of their pixel (over a time based connection they said
    `has_time` False and `pixel_time` raised).
  - Setters notify the object's observers, so an image ground connection
    (or a wrapping orbit) made on the object follows the change: the
    `KeplerOrbit` setters (`epoch`, `semimajor_axis`, `eccentricity`,
    `inclination`, `right_ascension`, `argument_of_perigee`,
    `mean_anomoly`; a connection kept its old orbit data, 2,354 km off after
    `inclination = 60`), `OrbitOffsetCorrection.use_local_north_coordinate`
    and `outside_is_error`, the `SensrbCamera` distortion setters,
    `OrbitDes.naif_code`, `SpicePlanetOrbit.aberration_correction` and
    `CombineOrbit.add_orbit`.
  - The orbits and cameras that wrap another follow it: `OrbitCorrection`
    (so `OrbitOffsetCorrection` and `OrbitPiecewiseCorrection`),
    `OrbitTimeShift`, `OrbitScCoorOffset`, `OrbitQuaternionListOffset`,
    `CombineOrbit` and `SubCamera` observe what they wrap and pass its
    changes on to their own observers, also after pickling (an image
    ground connection on an orbit correction of an orbit correction stayed
    3,742 m away after the inner one's parameters moved). `OrbitListCache`
    observes the orbit under it (its comment said so, but nothing
    registered it: after a move of 3,742 m its cache moved by 0), and
    `OrbitQuaternionListOffset` drops its cached orbit data too. Setting a
    `SubCamera`'s parameters notifies through the full camera.
  - `SpiceKernelList.kernel_list` set after a `load_kernel` is loaded by the
    next one (it was taken as loaded already). `IgcRayCaster`'s subpixel,
    integration step and path distance setters between positions, and
    loading a caster from an archive, no longer start the next position
    from the resized (uninitialized) cache: it starts from the top of the
    height range, as the first position does.
  - Saving (pickling) an `OrbitDataImageGroundConnection` no longer adds
    it again as an observer of its orbit: each save made every later
    parameter update slower (68 ms an update after 1,000 saves, against
    38 us). The classes above register on load only, too.
  - `IpiImageGroundConnection` follows `igc.ipi.camera = cam`: the Ipi's
    setters (`camera`, `band`, `orbit`, `time_table`, `refraction`,
    `velocity_aberration`, `time_acquisition_adjustment`) notify, and the
    connection then observes the new camera and drops its look vector cache
    (`cf_look_vector_arr`, used by the ray casters, kept the old camera's
    look vectors: 29 arcsec, about 25 pixels, in the finding's case). The
    cache is also kept per band. `Ipi` can't be copied in C++ (nothing did).
  - `GdalMultiBand.set_map_info` and `set_rpc` set the map and RPC of each
    band object too (they only reached the file, so the bands had none
    until it was opened again).
  - `CartLabMultifile.change_to_geodetic360` and `change_to_geodetic` (so
    `SrtmDem`, `CopernicusDem`, `TrexDem`, `UsgsDem`, `Srtm90mDem` and the
    other multifile DEMs) drop the old tile lookup and the open files: with
    tiles on both sides of the date line, a change and back read a file
    where there is none, or found no file for a covered pixel.
  - `IbisFile.set_column_type` updates `column_data_type` (it kept the old
    type, so `f[i, j]` raised), and the type survives a `flush` (the column
    was written raw in its old type after one: [0, 0, 0] for [7, 8, 102]).
    Values written before the change are kept: the old column is written
    first (in a new file, the file is flushed, as `flush` does), and the
    new column reads them (they were lost).
  - `VicarFile` reads its map again after `label_set` or `label_delete` of a
    GEOTIFF label (it kept the map it had read; with the labels deleted it
    still reported it).
  - **Image ground connections are observable, and the `CalcRaster`s made
    on one follow it** (finding 124). `IgcMapProjected` (and the other
    `CalcRaster`s) keep the tiles they calculated, and pixel reads (`read`,
    `interpolate`) go through them while area reads calculate again: after
    `igc.dem = ...`, `read(75, 89)` of an `IgcMapProjected` stayed 12664
    where `read_double` of the pixel and a new object gave 7719. With the
    defaults (`Read_into_memory`, or an averaging factor above 1) even
    `read_double` kept the old DEM, through the in memory or averaged copy
    of the connection it made.
    - `ImageGroundConnection` is an `Observable`. Its setters (`dem`,
      `image`, `image_multi_band`, `image_mask`, `ground_mask`) notify, as
      do the derived classes' setters (`OrbitDataImageGroundConnection`
      and `IgcRollingShutter`: `camera`, `orbit_data`, `orbit`,
      `time_table`, `resolution`, `band`, `max_height`, `refraction`,
      `velocity_aberration`) and parameter setters
      (`RpcImageGroundConnection`, `RsmImageGroundConnection`). A
      connection passes on the changes of what it observes:
      `IpiImageGroundConnection` its `Ipi` and the Ipi's camera and orbit
      (now also the orbit, following a replaced one), the orbit data and
      rolling shutter connections their orbit and camera, and the wrappers
      (`OffsetImageGroundConnection`, `ImageGroundConnectionCopy` and so
      `ScaleImageGroundConnection`, `AveragedImageGroundConnection`,
      `MagnifyBilinearImageGroundConnection`) the connection they wrap.
      Observers aren't saved; a loaded connection observes again.
    - A change a connection can't see isn't passed on: an object changed in
      place (`igc.rpc.sample_offset = ...`, a `Refraction`'s settings, a
      `TimeTable`), or a python subclass's own state. Call the new
      `igc.notify_change()` after one.
    - `IgcMapProjected`, `IgcMapProjectedMultiBand`, `IgcSimulated` and
      `IgcSimulatedRayCaster` observe their connection and drop their tiles
      when it changes. `IgcMapProjected` also makes its in memory or
      averaged copy of the connection again when the connection's DEM,
      image or masks are replaced (with the averaging factor it had).
    - New `CalcRaster.clear_cache()` and `CalcRasterMultiBand.clear_cache()`
      drop the kept tiles. **The rule: pixel reads of a `CalcRaster` are
      cached; a change of an input the class doesn't observe is not seen
      until `clear_cache()`**: an image written to (`RasterAveraged` over
      an image written later kept the old average), a DEM or image file
      changed on disk, or anything a python subclass's `calc` uses. It
      needs exclusive use (no read in another thread).
- Phase 11, fix plan 2, step P7: RSM and RPC.
  - `Rpc.generate_rpc` samples the whole image and height range: the fit
    grid goes from the first to the last line and sample (an integer
    division left half of a 39 line image unsampled, and every point of a
    19 line image on line 0) and from `Min_height` to `Max_height` (the top
    10% of the height range had no point).
  - **`Rpc.generate_rpc` raises for an RPC with a pole in the image**
    (decision D5): after the fit the line and sample denominators are
    evaluated over the image and height range, on a grid 4 times finer than
    the fit's; if either changes sign, or comes closer to 0 than
    `Rpc.denominator_tolerance` (0.05) times its largest absolute value, it
    raises a `RuntimeError` that says so. This happens for small images
    (chips) and for synthetic push brooms, where the 78 term fit is poorly
    determined: `igc_to_rpc` of the 1024 x 1024, 2 m push broom test
    fixture with heights 0 to 2000 m now fails (its RPC reproduced the
    connection to 0.002 pixel on a dense grid, the numerator having nearly
    the same zero, but its denominator goes from -0.57 to 1). There is no
    fallback (a refit with first order denominators is a possible later
    addition). **Superseded by decision D5 below**: the fits are now
    regularized, and these RPCs have no pole.
  - **Every `RsmRationalPolynomial` fit raises for a denominator with a pole**
    (finding 205, the same check as the RPC's, `denominator_tolerance` 0.05):
    `fit` checks over the image and height range (its first pass grid, 4
    times finer), `fit_data` at the data points. Degree 3 denominators
    (`RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3)`) often have one for a
    small image or a section of a multi-section RSM; MSP refuses such an
    RSM. Use denominators of degree 1 (`RsmRationalPolynomial(3, 3, 3, 1, 1,
    1, 3, 1)`), which the test fixtures now use for the push broom,
    multi-section and frame camera fits. **Superseded by decision D5
    below**: with the regularized fit degree 3 denominators work, and the
    test fixtures use them again. `RsmPolynomial.check_zero_crossing`
    no longer assumes a constant term of 1 (a polynomial with a pole was
    reported pole free depending on its scale), and the new
    `RsmPolynomial.min_max_on_grid` gives the range of a polynomial.
  - `Rpc.fit` can be called from python: `Blunder` is a python `set`
    (filled in place and returned; it can be left out).
  - `Rsm.ground_coordinate` with a planet coordinate converter and a
    `PlanetSimpleDem` gives the point (it was a segmentation fault).
  - A single section `RsmGrid` read from its TRE gets its image range from
    the `RsmId` when it is set as an `Rsm`'s `rsm_base` (it had the range 0
    to 0, so nothing was in its valid range); until then
    `RsmGrid.have_image_range` is False. `RsmGrid.image_range` sets it.
  - `RsmGrid` reads RSMGGA TREs with plane offsets and a different number of
    points per plane (STDI-0002 allows both, NGA's sample `i_6130e` has
    them); the grid is held padded with NaN and written trimmed per plane
    with offsets. `RsmRpPlusGrid` takes a `RsmMultiSection` of `RsmGrid` as
    its correction grid (`correction_grid` is then a `RsmBase`; `fit` is
    only for a single `RsmGrid`); its archive format is version 1 (version
    0 archives load). `geocal_nitf_rsm` raises a `RuntimeError` naming the
    TRE and the reason when an RSM TRE can't be read (it was a bare
    `AttributeError`).
  - `RsmGrid.tre_string` refuses a value its field can't hold (with 5 or
    more fractional digits values were written through an `int` and
    overflowed with no error), and writes 11 digit fields right.
  - `RsmMultiSection`: the image size is rounded, not truncated (the last
    line was "not valid" for many sizes, and `clone` changed the section
    size); new `number_line` and `number_sample`.
  - `Rsm.fill_in_ground_domain_vertex`: FULLR and FULLC (`RsmId`'s
    `full_number_line` and `full_number_sample`) are the image size (they
    were the last line and sample), the domain check uses the points half a
    pixel inside the corners as intended (it always fell back to the
    bounding box), and `LocalZDem` keeps the fraction of its z.
  - `RsmGrid` fits extrapolate the nodes the connection can't give (outside
    of the image), so the grid is right in the cells at the image edge (up
    to 13 pixels off before; the `extrapolate_*` calls after a fit are no
    longer needed).
  - The fitted height range of `RsmRationalPolynomial` and `RsmGrid` is
    closed at both ends (decision D2): it includes `Min_height` and
    `Max_height` exactly when z is the height, and an `RsmGrid` takes a
    point a round off below a node at the node (points at exactly the top
    or bottom height were refused or NaN).
  - `RsmRationalPolynomial.fit` over a section uses only points in the
    section in its second pass, as `Rsm.generate_data` does (sections were
    up to 17 times less accurate).
  - `RsmDirectCovarianceA.add_image` (and `number_image`,
    `image_identifier_i`, `number_parameter_i`) are bound, and `tre_string`
    refuses a covariance that isn't NPART x NPART.
  - `RsmAdjustableParameterB`: powers 0 to 9 (a power of 6 to 9 read past a
    table of 6), powers outside that or not 3 columns are refused, and an
    evaluation or TRE with powers and no parameters raises (it was a
    segmentation fault, or a TRE that couldn't be read back).
    `RsmBUnmodeledCovariance` needs a 2 x 2 covariance (other sizes wrote a
    TRE nobody could read), and a copy of an `RsmIndirectCovarianceB` keeps
    its coordinate converter.
  - Golden archives remade: `Rsm`, `RsmId`, `RsmImageGroundConnection`
    (FULLR/FULLC), `RsmMultiSection` (the test object now has degree 1
    denominators), `RsmRpPlusGrid` (version 1, and the fit changes above).
  - **`RsmGrid` interpolates with the RSMGGA interpolation order, 3 by
    default** (findings 206 and 208). The grid was interpolated with 3
    points per axis (a quadratic through nodes i - 1, i, i + 1, called
    "Lagrange cubic"), whatever the TRE said; its TRE was written with
    interpolation order (INTORD) 1, so MSP interpolated geocal's grids
    linearly (0.16 to 0.47 m off geocal), and the field was ignored on
    read. Now `RsmGrid` has an `interpolation_order` (1, 2 or 3; a
    constructor argument `Interpolation_order`, default 3, and a property),
    used for Lagrange interpolation along each axis, for the value and the
    jacobian: orders 1 and 3 take the 2 or 4 nodes around the point, order
    2 the 3 nodes centred on the nearest node. At the edges of the grid,
    and along x and y at the edges of each plane's extent (the RSMGGA
    lets each plane have its own offset and size; new
    `RsmGrid::plane_extent` in C++), those nodes are shifted back inside
    it, so the full order is kept (a point past the last node, or outside
    of a plane's extent, extrapolates with the last window's polynomial),
    and an axis with fewer nodes than the order needs uses all of them.
    Along z each plane in the window is interpolated in its own extent,
    as the independent evaluator does. Near a missing (NaN) node inside a
    plane it falls back to the nodes there are (a lower order).
    `tre_string` writes the order, `read_tre_string` uses the one in the
    TRE and refuses an order other than 1 to 3 (0) with an error naming
    it. **Numbers change:** a grid fitted by geocal is interpolated with 4
    points (on the test RPC at 15 x 15 x 6 nodes the largest error goes
    from 0.015 to 0.0097 pixel; on finer grids the change is 1e-4 pixel or
    less). **A NITF file geocal wrote before says order 1, and is now
    evaluated linearly, as MSP did** (1.45 pixel off on that RPC at 15 x
    15; 0.19 at 35 x 35): write it again from the fit, or set
    `interpolation_order` on the grid read. NGA's order 3 grids (sample
    cases 4 and 5) now agree with an independent evaluation inside their
    domain (to 7e-5 pixel; case 4 was 0.17 pixel off its forward table
    and 0.31 off the inverse one), and everywhere in the grid, the edges
    of their planes (which have different offsets and sizes) included
    (1e-11 pixel; the forward table's points outside the domain, next to
    a plane's edge, were up to 1.09 pixel off when geocal fell back to a
    lower order there; points far outside a plane, extrapolated to 4e4
    pixel, to 1e-9 of the value). An RSMGGA padded to one size with blank
    nodes is a different grid: its blank nodes are missing nodes inside
    the plane. The shift at the grid's edges changes the numbers only in
    the cells at the edges and past the last node, by little on grids
    geocal fits (1e-4 pixel or less on the test cases); grids geocal fits
    have planes of the whole grid, so the planes' extents don't change
    them. The archive format is version 4 (version 3 saved the order,
    version 4 the planes' extents); version 3 archives load with planes of
    the whole grid (as they were evaluated), older ones also as order 2,
    close to what they were evaluated with, but not the same where the
    point is past the middle of a cell (up to 0.001 pixel inside the
    golden archive's grid, 0.13 pixel in its cells at the grid's edge). `mars_rsm`'s correction
    grids (3 nodes in x) are interpolated with 3 points in x (order 2,
    past the last node too) and 4 in y and z. Golden archives remade:
    `RsmGrid`, `RsmRpPlusGrid`.
- Phase 11, fix plan 2, step P8: files and readers.
  - A planetocentric map (`PlanetocentricConverter`) is written to GDAL
    files: the coordinate system got the flattening where GDAL takes the
    inverse flattening, PROJ refused it, and the file had no projection
    (and read back with no map), with no error. A coordinate system that
    can't be written as WKT now raises.
  - `GdalDem` (any `DemTiledFile`) recognizes a NaN no data value, the
    usual one of a Float32 DEM: the pixel is 0 m above the datum, or an
    error with `Outside_dem_is_error`, as for other no data values (heights
    were NaN).
  - `VicarLiteFile` (so `VicarLiteRasterImage`, `VicarLiteDem` and
    `vicar_open`): a pixel is point map written as a transformation matrix
    is read at the pixel centres (it was half a pixel off, unlike the VICAR
    library and GDAL); the RPC's `error_bias` and `error_random` are read
    (they were 0); real data take their byte order from `REALFMT`, not
    `INTFMT` (a file with `INTFMT=LOW` and `REALFMT=IEEE` read as tiny
    numbers), and big endian `REAL` and `DOUB` files are read (every read
    raised "Unrecognized type", and `vicar_open` chose the lite reader
    anyway); a file with `REALFMT=VAX` is refused when opened, so
    `vicar_open` falls back to the VICAR library.
  - VICAR map labels: a geodetic map crossing 180 written by geocal reads
    back through `VicarRasterImage` and `VicarFile` as a `Geodetic360` map,
    as GDAL and `VicarLiteFile` read it (it raised east of 180), and
    `set_map_info` deletes the map labels already in the file (a north up
    map replaced by a rotated one, or the other way, kept the old labels,
    and the readers returned the old map). The other GEOTIFF labels (the
    RPC, the RSM and GLAS/GFM file names) are kept.
  - Writing an RSM or a GLAS/GFM model to a VICAR file (`VicarFile.rsm`,
    `rsm_save_xml`, `igc_glas_gfm`, `igc_glas_gfm_save_xml`, and the
    `VicarRasterImage` setters) deletes the label of the other kind (NITF
    against XML): the delete had its arguments swapped, so a model written
    in the other format left the old label, which the readers took first.
  - **`GdalRasterImage.set_rpc` raises with `GDAL_PAM_ENABLED=NO`** for a
    driver that keeps the RPC only in GDAL's `.aux.xml` file (NITF, ENVI,
    HFA and most others): the RPC was lost with no error. GTiff, COG, VICAR
    (the JPL plugin, in the label) and TileDB keep it in the file, MEM and
    VRT in the dataset, so those are allowed (every GDAL 3.13.3 driver that
    can create a file was checked). The VICAR driver can't open an existing
    file for update, so only a new VICAR file can take an RPC.
  - **An MSPI configuration file whose read fails raises**, and
    `MspiGimbal` requires `gimbal_epsilon`, `gimbal_psi` and `gimbal_theta`
    in its configuration (a failed read, or a file without them, gave
    angles of 0 with no error).
  - `MemoryMapArray` closes its file when its constructor throws (each
    failed `DidDatum` of a file too small left a file descriptor open).
  - `ArgusOrbit`: of two records of one camera in a row, `nav` keeps the
    second, as the warning says and as the orbit does (it kept the first,
    so `nav` and the orbit disagreed).
- Phase 11, fix plan 2, step P9: python and programs.
  - **The GLAS/GFM ids are `ImageGroundConnection` properties**
    (`platform_id`, `payload_id`, `sensor_id`, empty by default), saved with
    the object (`ImageGroundConnection` archive version 1; version 0 still
    loads). They were python attributes, lost by pickling, by a shelve and
    when the object came back from a C++ holder, so `GlasGfm.create` failed
    with `AttributeError`. `GlasGfm.create` raises `ValueError` if one is
    empty.
  - `shelve_image --multi-band` with a GDAL file works: `GdalMultiBand` can
    be written to an archive (and its first band takes the constructor's
    tiling; it took the defaults).
  - Program options that were accepted and ignored now work: `abachd
    --pre-ms --subset` uses the pre-event multispectral file;
    `mars_nest --thr-res`; `rsm_tiepoint --grid-spacing` (passed to
    `rsm_project`); **`rsm_improve --verbose`** (sba was always verbose,
    it now is only with the option). `tp_collect --add-tp` with a `.json`
    output that doesn't exist yet writes a new file (it stopped with
    `FileNotFoundError`). `rsm_improve` with the output the input updates
    it in place.
  - A `TiePointCollection`, `Vector_Time` or `ArrayRasterImage` written to
    a `.json` shelve keeps its contents (it was written as an empty object).
  - `GaussianStretch` scales the brightest pixel to 32767 (it was 32768,
    which wrapped to -32768 in the 16 bit image).
  - `mars_fix_projection(..., hirise_correction=True)` swaps
    `latitude_of_origin` and `standard_parallel_1` for a negative latitude
    too (it skipped the southern hemisphere with no message).
  - `VicarImageGroundConnection` reads a band range whose first number has
    two or more digits (`img10:12.vic` was read as `img1` with bands 0 to
    12); the range must be in the file name, not the directory.
  - `vicar_update_glas(f, f, orbit)` updates the file in place (it removed
    the file first, then failed).
  - An `IbisFile` column indexed out of range raises `IndexError` (it read
    past the column and crashed); a negative index counts from the end, a
    `for` loop over a column ends, and columns have `len()`. In C++,
    `IbisColumn::data_get` and `data_set` check the row.
  - `DemGenerate.height_all` with a pool finds the same points as without
    one (the surface path lost `buffer_size`, the image path restarted the
    stride in each chunk).
- Phase 11, fix plan 2, step P10: crashes on valid input. Each of these
  ended the process (a segmentation fault, an abort, or freed memory read);
  each now works or raises an exception.
  - A band of a `MemoryMultiBand` keeps its data when the `MemoryMultiBand`
    is gone (it read freed memory: garbage, or a wrong
    `WorldView2CloudMask` made from a temporary). In C++,
    `MemoryRasterImageRef` has a constructor sharing a `blitz::Array`.
  - **A write refused by a `VicarRasterImage` opened with `UPDATE` or
    `READ` is refused before anything changes**, so the destructor no longer
    writes it again and aborts the process. More generally, a `TiledFile`
    tile that can't be written is dropped (the cache matches the file), and
    `VicarTiledFile`'s destructor reports a failed flush on stderr instead
    of throwing.
  - `VicarLiteRasterImage.write` (and `VicarLiteFile::write_int`,
    `write_double`) on a file opened for reading raises (it stored into a
    read only map: a segmentation fault).
  - When closing a VICAR or IBIS file fails (a full disk, say), the
    exception is raised and the file counts as closed, so the destructor
    doesn't close it again (that crashed the VICAR library). The messages
    of these errors start with the text, then the VICAR status code.
  - A `TiePointCollection` iterates by index, as a list: items appended
    during the loop are seen (it read freed memory), and
    `tpcol.extend(tpcol)` adds each item once.
  - `GdalRasterImage.read_all_bands` of an image of more than 2^31 values
    reads it (the buffer size was an `int` product: a wrong error, or a
    buffer too small and a crash). `ray_cast_ground_coordinate` raises for
    more than 2^31 - 1 pixels.
  - `atan2` of two `AutoDerivative`s where one has no gradient is right (a
    segmentation fault), so `LnLookVectorWithDerivative.view_azimuth` and
    `QuaternionCamera.euler_with_derivative` work with constant components;
    gradients of different sizes raise.
  - `TiePoint.ic_pred` and `ic_diff` raise for a tie point with no ground
    location (a null pointer).
  - A `PosCsephb` of one record (a step longer than the orbit, or a DES of
    one record) raises in `pos_vel`, since a velocity needs two records (it
    read row -1: wrong velocities, or a crash for Lagrange). An
    `AttCsattb` of one record gives that record for every interpolation
    type.
- Phase 11, fix plan 2, step P11: errors, leaks and the rest on valid input.
  - **Errors name the file and what was being read**: `QuickBirdEphemeris`,
    `QuickBirdAttitude` and `QuickBirdTimeTable` (a file that ends early, a
    data line or TLC entry that can't be read) and `ArgusOrbit` (a line
    that isn't 9 comma separated fields, a number that can't be read) said
    only `basic_ios::clear: iostream error`. `ArgusOrbit` reads a last line
    with no line break (that raised). `IkonosReflectance` raises
    `ValueError` naming the file and the missing field (an
    `AttributeError` for `year` came later).
  - `QuickBirdOrbit(eph)` finds the attitude file for a name with text
    after `.EPH` (`qb.EPH.txt` gives `qb.ATT.txt`) or a directory with
    `.EPH` in its name: the last `.EPH` of the file name is replaced, and
    only those 4 characters.
  - **A SPICE state that isn't finite raises** (`SpiceHelper.state_vector`,
    so `SpiceOrbit` and the planet coordinates): a failed read of a binary
    kernel gave NaN positions with no SPICE error.
  - A SPICE kernel that failed to load isn't kept in the list a forked
    process reloads, so `multiprocessing` workers load the kernels after it
    (they failed with "Did not find spice kernel data"). A kernel that
    fails to reload in a child no longer stops the ones after it.
  - `SpiceHelper.kernel_data_array_double` returns every value of a
    variable (it stopped at 1000 with no error), and raises for a variable
    that isn't numeric.
  - `AirMspiOrbit` gives orbit data and `position_cf` in the last interval
    before `max_time` (they raised; the last row's velocity is the
    difference with the row before it).
  - `OrbitOffsetCorrection` with `outside_is_error` accepts a time exactly
    at its first time point, as it does at its last (it raised).
  - `OrbitDes.convert_to_cf` and `convert_to_ci` work when the attitude
    DES has samples past the position DES's range or the other way around
    (they raised): only the rotation between the frames at the sample's
    time is needed.
  - `CameraRadialDistortion` takes 1 to 4 `k_distort` coefficients (1 and 2
    are the model with the others 0; they raised at every use) and refuses
    an empty `k_distort` in the constructor.
  - `Ipi.image_coordinate_extended` is bound.
  - An `OrbitQuaternionList` of one point gives that point at its time (it
    raised "orbit_data_create not implemented").
  - `CalcRasterMultiBand.read_double` out of range raises for a new object
    too (`read_double(-1, -1, 0, 0)` returned an empty array).
  - **`RpcImage::fit` (C++) no longer writes `dist.img`, `line.img`,
    `samp.img` and `dump.txt` in the current directory**: they are written
    only if the new last argument, `Diagnostic_dir`, names a directory.
  - `OgrWrapper` takes a coordinate system for a planet only if its
    ellipsoid is that planet's size as well as its name having the
    planet's: EPSG:4732, "Marshall Islands 1960", is an Earth datum (it was
    taken for Mars and failed).
  - `TiePointCollection.data_array` and `data_frame2` have columns for the
    largest image count of the tie points (they took the first tie point's
    and dropped the later images).
  - An MSPI configuration file can have a `#` in a quoted value
    (`"band #1" : name`): `IfstreamCs` doesn't take a comment character
    inside double quotes on a line for a comment.
- Phase 11, fix plan 2: decision 177 (`GdalDem` height units).
  - **`GdalDem` uses the height unit the file states** (decision 177). The
    file's values are multiplied by a height scale, from (in this order) the
    new optional last constructor argument `Height_scale` (for a file that
    states the wrong unit, or none); the band's unit type when it names a
    length (metre: "m", "metre", "meters", ...; international foot: "ft",
    "foot", ..., 0.3048; US survey foot: "US survey foot", "ftUS", ...,
    1200/3937); the linear unit of a vertical CRS (a compound CRS); and
    otherwise the projection's linear unit, as before. A band unit type that
    isn't a length geocal knows raises (give `Height_scale`). Before, only
    the projection's unit was used: a US foot state plane DEM holding metre
    heights with unit "m" gave heights 0.3048 times too small. Files that
    state no height unit (SRTM, the AFIDS DEMs, `dem_foot.tif`) and metre or
    geographic DEMs are unchanged. `GdalDem.height_scale` gives the scale
    used, `height_scale_argument` the argument; the python constructor also
    takes `Tile_number_line` and `Tile_number_sample`. The argument is saved
    (`GdalDem` archive version 1; version 0 still loads, as "not given").
    New in C++ and python: `GdalBase.unit_type` and
    `GdalBase.vertical_linear_unit_scale`, and `gdal_length_unit_scale` in
    C++.
- Phase 11, fix plan 2: decision D5, **regularized RPC and RSM rational
  polynomial fits** (`claude_notes/d5_regularized_fit_experiment.md`).
  - `Rpc.generate_rpc`, `Rpc.fit_all` and every `RsmRationalPolynomial` fit
    (`fit`, both `fit_data`, so also the sections of `RsmMultiSection`) are
    ridge (Tikhonov) regularized on the denominator coefficients only (Tao
    and Hu 2001 regularize all of them; the numerator is left alone on
    purpose). The regularization starts at lambda = 0.01 pixel / the image
    half size, is multiplied by 10 while the fit has a pole (the P7 check),
    up to 10, and is chosen, over 3 more decades, by the error at
    validation points that are not fit points: the centres of the fit
    grid's cells for `generate_rpc` and `fit` (about twice the image ground
    connection calls, so about twice the time), one data point in 5 held out
    for `fit_all` and `fit_data`. **The coefficients change**, and the fits
    are better between the fit points: the 2 m push broom test fixture's RPC
    was 0.015 px off between the fit points (0.088 px after the RPC00B
    TRE's 7 digits) and is 0.0005 px; a 100 x 100 chip 0.076 to 0.0004 px;
    3 x 2 sections of the push broom up to 0.47 to 0.0005 px. Exactly
    rational connections lose a little (frame camera 5e-8 px as an RPC,
    1.5e-5 px as a local rc RSM; data from an RPC refitted by
    `RsmRationalPolynomial.fit_data` 0.0015 px). The fits that P7 refused
    for a pole (`igc_to_rpc` of an ordinary push broom, degree 3 RSM
    denominators for small images, sections, frame cameras) now succeed:
    the degree 1 denominators recommended in P7's note aren't needed (and
    are worse where a denominator is needed: 0.28 against 0.008 px for a
    real RPC).
  - A single rational polynomial still can't represent every image: a
    push broom staring at a point (the `igc_staring` test fixture, +-66
    degrees) gives a pole free RPC or RSM that is 1400 to 1900 px off, and
    `igc_staring2` 3 px (as in 1.x); use sections, an `RsmGrid`, or the
    rigorous model. **Such a fit now raises by default:** `generate_rpc`
    takes a new last argument `Max_error` (pixels, **default 1**; None in
    python, `std::nullopt` in C++, turns the check off) and raises when the
    largest line or sample error at the validation points is larger, with
    a message naming the error, the limit, and the ways out (split the
    image, a smaller height range, GLAS/GFM, or `Max_error=None`).
    `igc_to_rpc --max-error` defaults to 1, and `--max-error=none` turns
    the check off. The RSM fits do the same for a rational polynomial that
    is the whole model: `RsmBase.fit` (so `RsmRationalPolynomial.fit`,
    `RsmMultiSection.fit` and `fit_section`, each section checked, the
    message naming it) and `Rsm.fit` take `Max_error` (default 1) as their
    last argument. `RsmRpPlusGrid` fits its rational polynomial with no
    check (the grid corrects it), and `RsmGrid` ignores it. `fit_data`,
    `Rpc.fit_all` and `Rpc.fit` have no maximum error. **A fit that was
    returned silently (for example `igc_staring`, 1.5e3 px off, or
    `igc_staring2` as one RPC, 2.9 px) now raises**: pass `Max_error=None`
    (or a larger value) to get it as before. `mars_rsm` (`RsmRpPlusGrid`
    models) is unaffected.
  - `generate_rpc` fills in **`error_bias` and `error_random`** (they were
    0): the RMS per horizontal axis, in meters as the RPC00B TRE and GDAL's
    RPC metadata define them, of the mean and of the scatter of the
    validation errors (converted with the fit grid's mean ground distance
    per pixel). They describe the RPC as an approximation of the
    connection only. The RSM fits record the RMS validation error in
    `line_fit_error` and `sample_fit_error` (the RSMPCA RFEP and CFEP
    fields, which were empty).
  - New diagnostic, **`FitConditioning`**: the singular values (in pixels)
    of the column scaled fit matrix, the number of directions flatter than
    0.01 pixel and how many of them involve the denominator, the smallest.
    `Rpc.fit_conditioning(Line, Sample, Latitude, Longitude, Height,
    Regularized=False)` and `RsmRationalPolynomial.fit_conditioning(Line,
    Sample, X, Y, Z, Regularized=False)` give the line's and the sample's;
    `rational_fit_lambda_start` the starting lambda. It never raises by
    itself.
- Phase 11, fix plan 2, step P12: invalid input from outside (DES, TRE,
  VICAR labels and XML archives). Each of these now raises an error naming
  the file or the TRE, the field and the bad value.
  - **A CSEPHB or CSATTB DES with a code outside its values is refused**
    by `PosCsephb.des_read` and `AttCsattb.des_read`: the quality flag (0
    or 1), the interpolation type (0 to 2), the Lagrange order (1, 3, 5,
    7), the source or attitude type (0 to 2), the coordinate frame flag (0
    or 1), and a time step that isn't greater than 0. An interpolation
    type of 5 or 9 used to make an object whose `pos_vel` returned memory
    never set.
  - `RsmMultiSection.read_tre_string` refuses a section size (RSSIZ,
    CSSIZ) that isn't positive or whose image size doesn't fit an `int`
    (4e+12 was undefined behaviour), and no sections (RNIS or CNIS 0).
    `RsmGrid.read_tre_string` refuses 0 digits for the nodes (TNUMRD,
    TNUMCD), a plane with more nodes than the TRE has characters for, and
    plane offsets (GRDXO, GRDYO) that spread the planes over a grid of
    more than 10 times the nodes the TRE gives (and more than a million):
    these asked for any amount of memory, 3.2 GB in one fuzzed TRE.
  - `RsmAdjustableParameterB.read_tre_string` checks NISAP against NISAPR
    plus NISAPC, and `RsmIndirectCovarianceB.read_tre_string` the number of
    original parameters against its subgroups' (both were read and not
    used).
  - **A VICAR file whose `RECSIZE` isn't `NBB` plus `NS` pixels (`NB` for
    BIP) is refused when `VicarFile` (so `VicarRasterImage`) opens it**:
    a larger `RECSIZE` made the VICAR library write past geocal's line
    buffer (a crash). `VicarLiteFile` and GDAL read such files as before.
  - `VicarLiteFile.map_info` (so `VicarLiteRasterImage` and `VicarLiteDem`)
    refuses a GeoTIFF label that isn't a number (`MODELTIEPOINTTAG`,
    `MODELPIXELSCALETAG`, `MODELTRANSFORMATIONTAG`, and the codes of
    `GTMODELTYPEGEOKEY`, `GTRASTERTYPEGEOKEY`, `GEOGELLIPSOIDGEOKEY`,
    `GEOGRAPHICTYPEGEOKEY`) or a tag with too few values: a value that
    wasn't a number gave a map made from memory never set, with no error.
    `has_map_info` is then false, as for other bad map labels. A
    `GTRASTERTYPEGEOKEY` that isn't a number was read as pixel is area.
  - **An XML archive that has lost its top object's end tag
    (`</geocal_object>`) raises** (`serialize_read_generic`,
    `serialize_read_generic_string`, so `read_shelve`):
    boost read the object, then threw from the archive's destructor, which
    ended the process. The end of an XML archive is checked before it is
    read; an XML archive file is now read into memory first.
- Phase 11, fix plan 2, step P13: invalid input, the cheap checks. Each
  of these crashed, hung or gave a wrong answer with no error, and now
  raises (`RuntimeError` in python) with a message that names the cause,
  or gives the right answer.
  - `ImageMaskImage.area_any_masked` (so `ImageMaskAveraged` and
    `CombinedImageMask`) of an area with no lines or no samples returns
    `False` (no lines and some samples was a segmentation fault); a
    negative size raises.
  - **`Dem.intersect` and `intersect_start_length` refuse a resolution
    that isn't a finite number greater than 0** (every DEM class): 0 never
    returned, a negative or NaN one wasn't checked.
  - `SpiceKeplerOrbit.orbit_data` raises for a time outside `min_time` to
    `max_time`, as the other orbits do.
  - **`SubRasterImage.read_double` checks the read against the subset's
    size** (it returned the underlying image's pixels outside it), and
    `VicarLiteFile`'s block reads (so `VicarLiteRasterImage.read_double`
    and `read`, and `VicarLiteDem`) against the file's (they read the
    memory map past the image).
  - Sizes and shapes: `SubRasterImage` refuses a negative number of lines
    or samples (`FeatureDetector.interest_point_grid` with a border over
    half the image gives no point for the empty cells, rather than a
    subset of negative size; `RpcImage`'s reference image that doesn't cover the image raises);
    `CameraRadialDistortionAndTransform` refuses offsets that don't have 2
    elements, transforms that aren't 2 x 2, and a bin mode under 1 (also
    in `bin_mode`'s setter); `SpotOrbit` needs at least 2 ephemeris and 2
    attitude points (none aborted); `OrbitArray` at least one of each
    (none was a segmentation fault); the `GdalRasterImage` copy
    constructor refuses a band the source doesn't have before it writes
    the copy (a segmentation fault after writing it).
  - `linear_gradient_bad_pixel_detection` accepts a percentile of 100 (and
    one that rounds to the image size), which is the largest difference as
    numpy's `percentile` gives (it raised "Out of range"); an image smaller
    than 2 x 2 raises.
  - **`AutoDerivative` arithmetic (`+ - * /` and the assignment forms) of
    two values with gradients of different sizes raises** (it read past
    the shorter gradient or cut the longer one); a constant still goes
    with anything. `jacobian` of an array of them, and so `ArrayAd` made
    from one, raises too.
  - **`ArrayAd_double_N` binds only the constructor and `resize` of its own
    rank**: `ArrayAd_double_1(3, 4, 2)` was the rank 2 constructor, with 4
    variables; it is now a `TypeError`. In C++ the other ranks' constructors
    and `resize` don't compile (`static_assert`).
  - `MaterialDetect` requires `Pan_diff_threshold`,
    `Spectral_diff_threshold` and `Class_priority` of the same size (the
    class ids ran over the largest, reading past the others), and an IBIS
    file with at least one row and 5 columns.
  - The documentation of `ImageCoordinate ==` says 0.02 (the tolerance the
    code has used since 2015); it said 0.01.
- Phase 11, fix plan 2, step P15 (the part done before rifle): ISIS
  subsets and kernels, MSPI.
  - **`isis_to_igc` with a `subset` gives the subset's own times and
    samples.** A HiRISE or LRO NAC subset now starts at its first line's
    time (it had the times of the image's top: rifle measured 832 m off for
    a HiRISE subset, 3374 m for LRO NAC); a CTX or LRO NAC subset starts at
    its first sample (the camera started at sample 0 of the image: 1105 m
    for CTX, and LRO NAC ignored the subset's samples altogether); a HiRISE
    sample subset works (it raised). A subset with all the samples keeps the
    camera; otherwise it is a `SubCamera` of it. The deprecated
    `igc_mro_context` and `igc_mro_hirise` (`mars_igc.py`) also use the
    subset's samples (they used only the lines).
  - **`read_kernel_from_isis` keeps every kernel**: it dropped the first
    entry of each list in the label (meant to skip "Table"), which lost a
    real kernel when the list didn't start with "Table" (`pck00009.tpc` on
    every cube rifle has). Only "Table" entries are skipped now. New
    `kernel_list_from_isis_label` gives the list from a label dictionary.
  - `find_isis_kernel_file` (so `find_isis_kernel` and
    `boost_spice_kernel_list`) raises when the download from NAIF fails; it
    used `curl` without `-f`, so a 404 page was saved and returned as the
    kernel.
  - `GroundMspiOrbit`'s (and `GroundMspiIgc`'s) `Start_elevation_angle` is
    documented as what it is, a zenith angle (the code is unchanged; the
    name is kept for the keyword, the property and saved objects), with
    MSPI's azimuth convention: a positive zenith angle tilts the +z axis
    away from `Azimuth` (azimuth 45, zenith 30 looks toward azimuth -135).
    Its printout says "Start zenith angle".
  - **`MspiCamera(file, extra_config)` builds its paraxial transform from
    both files**: an extra file's `Y0` (or transform coefficients) changed
    the principal point but not the transform, which was read from the main
    file alone (in the finding's case the look vector was 0.03 degree off in
    band 0). New
    `MspiParaxialTransform(config, file_name)` takes a configuration
    already read.
  - **`AirMspiIgc`** (MSPI-Shared builds): `l1b1_file_name` is the L1B1 file
    name (it was the literal `"fake_name"`); **`band = B` switches to that
    band's L1B1 row completely**, its time table, number of lines, image and
    the `Ipi`'s time range (only the image's row changed, so lines had the
    first row's times), and a band outside the camera's raises. A gimbal
    given to `AirMspiIgc`, or set with `AirMspiIgcCollection.set_gimbal`, is
    now the one the `AirMspiOrbit` uses (it kept the gimbal it was made
    with); new `AirMspiOrbit.gimbal` property, and the orbit tells its own
    observers when its gimbal changes. New `Ipi.time_range(Tmin, Tmax)` and
    `AirMspiTimeTable.row_index_to_use(R)`; setting
    `AirMspiL1b1File`'s row index resizes the file to that row (class
    version 1, which saves the maximum line; version 0 archives load).
  - **`TiePointCollectPicmtch` image to image**: the second image's match
    is converted to ground with its own surface image (it used the first
    image's map, wrong when the two surface images given are on different
    maps), and `surface_image_fname` is read by image index throughout (the
    constructor looked at positions 0 and 1, so with other image indexes a
    given surface image could be remade, or a missing one not made). A list
    too short for the image indexes raises `ValueError`; no surface image
    and no `map_info` when matching to a reference image raises a clear
    error (was an `UnboundLocalError`).
  - **`pds_to_isis`**: a failed `spiceinit web=true` (CTX, HiRISE, LRO NAC,
    and LRO WAC without local kernels) raises a `RuntimeError` saying it
    needs the ISIS SPICE web service. The links it makes (LRO WAC's to the
    even visible cube, and an ISIS file given as the PDS file) resolve when
    the output isn't in the current directory (their relative targets were
    taken from the link's directory).
- Phase 11, fix plan 2, step P15 (after rifle): MSP and RSM.
  - `Msp.msp_model_list` (`msp_cxx`, so `IgcMsp.model_dict`) with a plugin
    MSP doesn't know raises "Could not find the MSP plugin" (it was a
    segmentation fault).
  - `MspiCamera` reads the current camera model format only (documented):
    the older AirMSPI files with `origin<row>` lines in place of
    `row_numbers`, `X0` and `Y0` (such as the operations area's
    `AIRMSPI_CONFIG_CAMERA_MODEL_0005` and `_0006`) don't load, and the
    error now says the file may be in that old format.
  - **`RsmImageGroundConnection` without an image takes its size from the
    Rsm**: `number_line` and `number_sample` are the RsmId's full image
    size (RSMIDA's FULLR and FULLC) if it has one, otherwise one past the
    last line and sample of the RSM's image range (they were 0, so
    `Rpc.generate_rpc` from it failed). With an image, they are the
    image's, as before. `Rpc.generate_rpc` refuses an image of no lines or
    samples with a clear error (it was "linear_least_squares was given a
    NaN or infinite value").
  - **`IgcMsp.number_line` and `number_sample` are the NITF image
    subheader's NROWS and NCOLS** (read through GDAL's NITF driver; new
    `geocal.igc_msp.nitf_image_size`). They were the CSM model's image
    size, which for MSP's GENERIC_RPC is offset + scale (4390 x 6030 for a
    3744 x 5616 file). A file that isn't a NITF still gives the model's.
  - The order of a multi-section RSM grid's RSMGGA TREs in a written NITF
    file depends on the pynitf version. geocal hands them to pynitf in
    ascending section order, but pynitf 1.16 and earlier, when the TREs
    don't all fit in the image subheader's IXSHD, put later ones in UDID
    (before IXSHD in the file) or the overflow DES, first fit, and read
    the DES first: NGA's `i_6130e` was rewritten with its planes as 3, 1,
    2, and MSP's result depends on that order (up to 0.31 m). The fixed
    pynitf (1.17) keeps the order (test
    `test_rsm_grid_plane_tre_order`, an expected failure until the env has
    it).
- Phase 11, fix plan 2, step P16 (batch A): the end checks' regressions
  and the "seen, not fixed" list.
  - **`footprint_geometry` of a connection with a time table works
    again**: it asks for the outer corners (-0.5 and number - 0.5, since
    P4), which a rolling shutter time table refused (it took lines from
    0) and an `IpiImageGroundConnection` whose orbit starts at the first
    line's time refused too. `RollingShutterConstantTimeTable` now takes
    one line beyond each end, as the other time tables do, and
    `footprint_geometry` uses a corner pixel's centre for a corner the
    connection refuses (that side is then up to half a pixel smaller).
  - `RsmGrid.tre_string` has its docstring again.
  - **`MapReprojectedImage` picks its averaging from the scale of the map
    transform**, the length of each row of the jacobian of the input
    image coordinates against the output's: a map rotated against the
    input averaged 1 x 2 to 1 x 41 pixels for the same pixel size (1/0 at
    45 degrees). Unrotated maps get the same averaging as before; the
    averaging is at most the input's size.
  - `DatumGeoid96` gives one value at each pole: between the first (last)
    grid line's centre and the pole it goes to the mean of that line. The
    south pole varied with longitude by 0.11 m; the north pole's line is
    constant, so nothing changes there.
  - `MemoryRasterImageFloat(nline, nsamp)`, `ArrayAd`'s sized
    constructors and `DemMatch.diagnostic` before a match are 0 (they were
    uninitialized).
  - **`MemoryMultiBand` keeps real values**: its storage follows the
    source, as `MemoryRasterImageFloat` does for one band: an integer
    source is kept as `int`, a source that holds real values
    (`copy_needs_double` of it or of a band) as `double` (twice the
    memory). **`data` is then a `float64` array** (it was `int32`,
    truncated); new `is_real` and `data_double`; in C++ `data()` raises for
    a real source. `RasterAveraged`'s and `IgcMapProjected`'s in memory
    multiband copies of real images keep their fractions. Class version
    1; version 0 archives load.
  - `Time.unix_time` is right after 2061 (it went through a 32 bit int).
  - `image_coordinate_jac_parm_fd` (of a connection and of an
    `IgcCollection`) puts the parameters back with their gradients (a set
    of plain values dropped them).
  - **`OffsetImageGroundConnection(igc, l, s, nl, ns)` of a connection
    with no image has the size it was given** (it had the original's).
    Class version 1; version 0 archives load with the original's size.
  - **`GroundMask.region_masked` of a region partly outside the mask's
    data is `True`** (masked), whatever `outside_is_masked` says;
    `GroundMaskImage` took the outside's answer for the whole region. A
    region all outside still takes it. `FeatureDetector` (and so
    `interest_point_grid` and the tie point collection) then skips grid
    cells at the edge of a ground mask.
  - `GdalRasterImage.set_map_info` and `set_rpc` raise on an overview
    (they would have written the overview's values as the full image's).
  - **`RsmGrid.clone` copies** (the image identifier, edition, section
    numbers, the grid and its plane extents), as
    `RsmRationalPolynomial.clone` does; it made a new unfitted grid with
    section 1, 1 and edition "fake-1".
  - **A `MapInfo.subset` of a geodetic map that starts at or past 180 is
    labelled from -180** (shifted by 360), so `SubRasterImage` of such a
    map finds points east of the date line. A subset crossing 180 is left
    as it is.
  - **The `Vector_*` classes pickle** (as lists), as `Vector_Time` did.
  - **A VICAR or IBIS file that fails to open no longer leaks its VICAR
    unit** (after a few thousand failures every open failed with "Call to
    zvunit failed"); an IBIS column write that fails in `close` releases
    the IBIS handle. (Still in the VICAR RTL, not fixable in geocal: an
    IBIS open of a file that isn't VICAR at all leaks one of the RTL's 1000
    IBIS ids.)
  - A VICAR GEOTIFF tag label with too few values (`MODELPIXELSCALETAG`
    and the like) raises naming the tag and the file (it was an
    `IndexError` from `substr`).
  - `OrbitArray` raises when made from ephemeris and attitude ranges that
    don't overlap (every `orbit_data` raised later).
  - `CameraRadialDistortionAndTransform` copies `Ccd_off` and `Ccd_cen`
    (it shared the caller's arrays).
  - `MspiConfigFile`'s "keyword is not found" names the keyword;
    `QuickBirdOrbit` with an ephemeris name that has no `.EPH` and no
    attitude file raises (it read the ephemeris file as the attitude
    file); the python bad pixel detection prints nothing.
  - Documented: the connection wrappers take the DEM when they are made
    (set the DEM on the wrapper), and `IgcRayCaster` and
    `GeometricModelImage` don't follow later changes (a new object, or
    `clear_cache`); `ImageGroundConnection.cover` uses the corner pixel
    centres; `RsmGrid.tre_string` trims planes to their valued nodes (the
    plane's size may not round trip) and the plane accessors describe the
    padded box; `GdalRasterImage.set_map_info` doesn't reach other band
    objects of the file; `VicarRasterImage` keeps the map it read; `Time`'s
    precision (about 1e-7 s); `RsmMultiSection`'s section edges; the RSM
    ground domain's bounding box fallback; `Rsm` image to ground to the mm
    level; IBIS after a failed close; RSMECB's unused fields.
  - Known issue (GDAL, not geocal): GDAL's ENVI driver reads
    `units=Feet` as international feet whatever the coordinate system
    says, and its PDS driver ignores `UNIT`, so a `GdalDem` of such a file
    can have the wrong height scale: give `Height_scale`.
- Phase 11, fix plan 2, step P16 (batch B): the python, ISIS, MSPI and
  pickle rows of the "seen, not fixed" list.
  - **`dynamic_range` and `glas_gfm_covariance` are properties of every
    `ImageGroundConnection`**, saved with it (pickle, shelve, a C++
    holder), as `platform_id`, `payload_id` and `sensor_id` became in
    finding 54; they were python attributes that a pickle or shelve lost.
    `dynamic_range` is `None` if not known (-1 in C++).
    `glas_gfm_covariance` is kept as the data of its CSCSDB DES (new
    `glas_gfm_covariance_des`, C++ `glas_gfm_covariance_des()`), so **each
    read gives a new `GlasGfmCovariance`: change it and set it back**;
    setting something that isn't a `GlasGfmCovariance` raises
    `TypeError`. `ImageGroundConnection` class version 2; versions 0 and
    1 load with no dynamic range and no covariance.
  - **The pickles of `MapInfoImageGroundConnection`,
    `GdalImageGroundConnection` and `VicarImageGroundConnection` keep the
    GLAS/GFM values** (the ids, dynamic range and covariance): these
    pickle their constructor arguments, which left them out. Older
    pickles load as before.
  - `tp_collect --add-tp` raises when the output exists but can't be read
    (it caught the error and replaced the file with the new tie points
    alone); a missing output is still created.
  - **`isis_to_igc` handles HRSC nadir cubes** (`HrscIsisToIgc`, now
    registered): the line times come from the cube's `LineScanTimes`
    table, as ISIS's HRSC camera does (HRSC changes its line rate during
    an image), the camera is `hrsc_camera` and the orbit Mars Express's.
    It was an unregistered copy of the CTX handler (MRO's clock, the CTX
    camera). Other HRSC channels (stereo, photometric, colour) and macro
    pixel summing raise: geocal has no camera model for them yet. New
    `read_isis_table` reads a table attached to an ISIS cube.
  - **`isis_to_igc` of an LRO WAC cube applies the subset's samples**
    (`subset[1]` and `subset[3]` were ignored: the image and camera were
    all the samples), as findings 71 and 157 did for the other
    instruments.
  - **HiRISE: the camera follows the image's binning and TDI**
    (`Summing` and `Tdi` of the label, in `isis_to_igc` and the deprecated
    `igc_mro_hirise`): a binned image raised, and a TDI other than 128 put
    the camera's line off by (128 - TDI) / 2 lines. `hirise_camera(ccd,
    bin_mode)` has `PIXEL_SAMPLES / bin_mode` samples (it had the unbinned
    number) and raises if they don't divide.
  - **`AirMspiL1b1File` reads a row's own field**: the one its swath name
    ends with ("Q" for "865-Q", "U" for "865-U"), or "I". It always read
    "I", which the Q and U rows don't have, so they couldn't be read
    (`AirMspiIgc.band` set to one of them failed). New `field_name(row)`
    and `field_to_use`.
  - **Setting `rpc` on a `GdalRasterImage` opened read only raises**
    (GDAL kept it only in a PAM `.aux.xml` side file, when PAM is on, and
    otherwise dropped it with no error). Open the file for update.
  - **An `IbisFile` open for writing is flushed before it is pickled or
    saved**, so the copy has the data written so far and opens the file
    for update (it opened it for writing again, which made a new empty
    file).
  - `RpcImage.set_ref_img` (and so `RpcImage.fit`) raises when the
    reference image doesn't overlap the image (it went on with a negative
    size; from P14, recorded here).
  - Documentation: `ifstream_cs.cc`'s comment no longer gives doxygen
    warnings.
- GDAL objects are released by their owners (Phase 7a.1): datasets are
  closed with `GDALClose` (they were deleted with `delete`), and an error
  part way through `CartLabMultifile.create_subset_file` no longer leaks the
  open datasets. `OgrCoordinate.to_proj4` and `OgrWrapper.wkt` and
  `pretty_wkt` raise an exception when GDAL can't export the coordinate
  system; before, they returned an empty string or read a null pointer.
  For C++ code: `gdal_dataset_ptr` (`geocal_gdal.h`) wraps a dataset GDAL
  returns in a `shared_ptr` that closes it with `GDALClose`; use it for a
  dataset passed to `GdalRasterImage` or `Gdal<T>`.
