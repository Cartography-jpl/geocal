# Phase 6: intended behavior changes

Phase 6 "Before starting" 6 of `cpp_modernization_and_library_plan.md` (started 2026-11-16). The SWIG to
nanobind change may change behavior only as listed here. At the end of the phase:

* `script/compare_pytest.py --expected script/phase6_pytest_expected.txt
  geocal-build/phase5_baseline/pytest.xml NEW.xml` reports nothing bad, and every entry of the expected file
  points to a row here;
* the names snapshot (`script/api_snapshot.py --names` against `phase5_baseline/api_names.txt`) differs only
  by rows here;
* every row marked "release notes" is in `RELEASE_NOTES_2.0.md`.

Status: **open** (to settle), **decided** (what happens is known; add the expected entries or test edits when
the run shows them), **done**.

## 1. Python API changes (from the skeleton, §10 of its `implementation_plan.md`)

Each is a release notes item.

| Change | Status | Notes |
|---|---|---|
| Package `geocal_swig` → `geocal_cxx`, one extension module `geocal_cxx._bindings`; the per-file modules (`geocal_swig.auto_derivative`, `geocal_swig.quickbird_orbit`, ...) are gone | decided | Tests that import a per-file module (`vector_test.py`, `swig_misc_methods2_test.py`, `swig_containers_test.py`, `serialize_write_error_test.py`, `type_test.py`, `igc_collection_extension_test.py`) are edited, not expected to fail. Remove an old `geocal_swig/` install directory first (stale `__init__.pyi`) |
| No `.this`; no `_v_<name>` methods except the `%python_attribute_with_set_virtual` properties | decided | |
| `thisown` gone | decided | `swig_smoke_infra.py` already ignores it |
| The same C++ object returned twice is the same python object, also through another base | decided | A change for the better |
| `isinstance(obj, SecondaryBase)` and `isinstance(x, GenericObject)` are `False`; also for a virtual base (`isinstance(OrbitDataImageGroundConnection(...), ImageGroundConnection)`: the derived classes of `ImageGroundConnection`, `IgcCollection`, `WithParameter` and the like) | decided | Python methods added to a virtual base reach the derived classes through `binding_extension.add_to_virtual_base` (2026-11-17). Grepped geocal's python: no `isinstance` with a virtual base or `GenericObject`. |
| A `weak_ptr` to a director object (or python subclass) owned only by python expires at once | decided | |
| `Vector_*` kept (`nb::bind_vector`) | decided | Triage #72: they can now be built and appended from python, so its xfail should pass |
| Exceptions: `RuntimeError` as before, `TypeError` for `GeoCal::TypeError` and a wrong override return type; new attributes `cpp_exception`, `cpp_source`; the C++ `what()` of a python exception is the traceback text | decided | The `TypeError` cleanup item (`IgcMspImp::ground_coordinate_dem`) goes with this |
| Keyword argument names are the C++ parameter names | decided | Check geocal's python for keyword calls into the bindings (a names snapshot diff won't show them) |
| SWIG-era pickles: still load, through a stub `geocal_swig` package (`install_swig_names`, skeleton `a8b7ebe`) | decided | Was "can't be loaded" in the skeleton's list; `rpc_example.pkl` ("Before starting" 7) is covered |
| `Range`, `rational_int` constructible from python | decided | |
| `OgrWrapper`: no `ogr`, `transform`, `inverse_transform`, `cf_transform`, `cf_inverse_transform`, and no constructor or `add_spatial_reference` taking an `OGRSpatialReference` (raw GDAL objects; SWIG gave opaque pointers python couldn't use). Use the WKT constructor | done | geocal's python doesn't use them |
| A `std::array` function argument of the wrong length is a `TypeError` (it doesn't convert, so nanobind's overload resolution fails); SWIG raised `ValueError`. Property setters still raise `ValueError`. An integer `std::array` rejects floats (`TypeError`) as SWIG did | done | `test_tiled_file_base`, `test_rsm_polynomial_set_rpc_coeff` edited |
| Functions with several output arguments (the `.i` files' `OUTPUT` typemaps, e.g. `ImageMaskImage.unmasked_bounding_box`) return a tuple; SWIG returned a list | done | Unpacking works as before; `air_mspi_igc_test` compared with a list (edited) |
| Protected members aren't bound (SWIG bound them, and calling one raised `RuntimeError`), so they are an `AttributeError` | done | `swig_geometry_methods_test::test_calc_raster_protected_members` edited |
| Python code can set new attributes on a bound object (`igc.platform_id = ...`) and take a weak reference to it, as with SWIG: `nb::dynamic_attr()` and `nb::is_weak_referenceable()` on each class without a nanobind base, and on the `bind_vector` types | done | Not a change; listed since nanobind's default differs. The re-review of pass 2 (2026-11-19, §4.3, §4.4) found 30 classes without `dynamic_attr` and no weak references at all; fixed then |
| Docstrings need doxygen at build time (empty without it) | decided | Maintainer decision 2026-11-16; the snapshot comes from a build with doxygen |
| `GdalBase.raster_band` not bound (a raw GDAL object, as `OgrWrapper`'s above) | done | step 7, triage #74 |
| The `AutoDerivative` forms of `convert_position_and_velocity` return `(Ci, Ci_with_der, Vel_ci)` / `(Cf, Cf_with_der, Vel_cf)` instead of taking output arguments | done | step 7, triage #73 (the `double` forms did already) |
| An array returned from a C++ object keeps the object alive (a view could outlive memory the object freed) | done | step 7; rules library `blitz_array.h` |
| `CalcRaster.number_tile` (new, C++ and python) | done | step 7, triage #76 |
| C++ type check failures (`GeoCal::TypeError`) raise python `TypeError`: `Ecr` from a non-Earth coordinate, `DemMatch` with a match that isn't a `SurfaceImageToImageMatch`, `OrbitCorrection`/`OrbitOffsetCorrection`/`AttCsattb` with an orbit that doesn't give `QuaternionOrbitData` | done | step 7, the plan's `TypeError` item. The RSM checks for a `LocalRcConverter` stay `RuntimeError` (an unsupported configuration, not a wrong argument) |

## 2. The triage's Phase 6 rows (`bug_triage_2026-11.md`)

Fixed by the new bindings or in this phase; each turns an xfail into a pass, which `compare_pytest.py` reports
as "now passing", not as a difference. The 13 baseline xfails (frenchpeas) are each a pass at the end or closed
with a reason.

| Row | What | Baseline test | Status |
|---|---|---|---|
| 59 | `AirMspiIgc` pickle fails in `__getstate__` (`_v_title`) | `air_mspi_igc_test::test_synthetic_pickle`, `shelve_airmspi_igc_test` (xfail) | done (xfails removed) |
| 66 | `Quaternion_double.from_matrix(to_matrix())` aborts | `binding_triage_test::test_quaternion_from_matrix` | done (a numpy matrix both ways; a wrong shape is a `RuntimeError`, not an abort) |
| 67 | `ImageGroundConnection.initialize` (protected) segfaults with bad arguments | none (add) | done: protected members aren't bound (§1) |
| 69 | Python 2 `__div__` only; no unary minus on `AutoDerivativeDouble` | 4 xfails (`test_*truediv`, `test_unary_minus`) | done (xfails removed; the tests that called `__div__` use `/`) |
| 70 | `TimeWithDerivative`: no rich comparison, no `+ float` | 2 xfails | done (xfails removed; `__cmp__` calls are comparisons) |
| 71 | `QuickBirdOrbit`, `SpotOrbit` abstract in the wrapper | 2 xfails | done (xfails removed; `test_spot_orbit` gives `SpotOrbit` its arguments, it has no default constructor) |
| 72 | `Vector_X` of shared pointers not buildable from python | `binding_triage_test::test_vector_shared_ptr_append` (the xfail in `swig_smoke_table.py`, which pytest never collected) | done (`nb::bind_vector`; `CombinedImageMask.mask_list` set from a list) |
| 73 | About a dozen opaque return types | `binding_triage_test::test_opaque_returns`, `test_fftw` | done: numpy arrays (or tuples of `AutoDerivative`); the `AutoDerivative` `convert_position_and_velocity` now returns its outputs as the `double` one did. Found on the way: a returned array viewing memory the object frees (FFTW, `MemoryMapArray`, `RsmLowOrderPolynomial`) read freed memory after the object was gone; the view now keeps `self` alive (`test_returned_array_keeps_object_alive`, rules library `blitz_array.h`) |
| 74 | `GdalBase.linear_unit_scale`, `linear_unit_name`, `raster_band` | `binding_triage_test::test_gdal_linear_unit` (the 3 xfails asked `GdalRasterImage`, which never had them: use `gdal_data_base`) | done; `raster_band` is a raw GDAL object, not bound (as `OgrWrapper`'s, §1) |
| 75 | `RsmPolynomial` coefficient array read-only from python | `binding_triage_test::test_rsm_polynomial_coefficient` | closed: read only in C++ too (a `const` accessor); set with `fitted_coefficent`, `set_rpc_coeff` or a fit |
| 76 | `number_file_read`, `number_tile` missing on some classes | `binding_triage_test::test_number_tile_pickle` | done: `number_file_read` bound; `CalcRaster.number_tile` added (C++ and python), so `MagnifyReplicate` and `SmoothImage` pickle |
| 77 | `BlitzArray_*_5..8` constructors take only 4 extents | none | closed: the `BlitzArray_*` classes are gone, numpy arrays of any rank convert (§3) |

## 3. Tests that test SWIG itself

Of the baseline's 2,165 passes, 1,534 are in the `swig_*_test.py` files (1,268 in `swig_smoke_test.py`). They
test public behavior and should carry over, except these. Don't rename the `swig_*_test.py` files before
acceptance: the ids must match the baseline.

| Test | What is SWIG's | Status |
|---|---|---|
| `swig_containers_test::test_ostream_output`, `test_ostream_cerr_output`, `test_istream_state`, `test_ios_state_and_format` | SWIG's `std` iostream wrappers (`swig_std.cout`, `ios_base` flags) | done 2026-11-16: geocal's python doesn't use them; they go (expected `missing`). Release notes |
| `swig_containers_test::test_blitz_array_*` (81), `test_blitz_range` | `swig_array.cdata`, `memmove`, `Range` | done 2026-11-16: SWIG's `BlitzArray_<type>_<rank>` classes are gone (a `blitz::Array` is a numpy array), their tests `missing`; `test_blitz_range` uses the rules library's `Range` (`first`, `last`, `stride`, `length`; SWIG's also had `isUnitStride`, `setRange`, `all`). Release notes |
| `swig_containers_test::test_std_vector*` (22) | SWIG's `std::vector` classes | done 2026-11-16: the `vector_<number|string>` classes are gone (lists convert; `missing`); the bound `Vector_*` keep their ids and are tested with the python list interface (`append`, `pop`, `insert(i, x)`, `extend`, slices). SWIG's C++ style methods (`size`, `push_back`, `begin`, `reserve`, `swap`, ...) are gone. Release notes |
| `swig_smoke_infra.has_constructor` | Reads SWIG's "No constructor defined" from the proxy source; under nanobind every abstract class would count as constructible | decided: rewrite it (nanobind: no `__init__` bound) before the first comparison, or the smoke ids change meaning |
| `swig_smoke_infra.wrapped_classes` | `__module__.startswith("geocal_swig")` | decided: `geocal_cxx` |
| `golden_shelve_test` (module names in the SWIG shelves) | The shelves name `geocal_swig.<module>` | decided: the stub package keeps them loading; the test should then pass unchanged |
