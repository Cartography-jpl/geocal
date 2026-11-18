# Triage of Phase T's unfixed bugs (2026-11-12)

The main plan's §5 "Before Phase 2" step 2. Sources: `test_expansion_plan.md` §8 ("Bugs found and not fixed"),
`test_expansion_notes.md`, the 19 `expected_failures` lines in the C++ tests and the 23 `xfail` lines in the
python tests. **Every row needs the maintainer's decision**; the proposal column is only a proposal.

**Checked against the tree at `4007b6cc`.** A bug with an expected failure or strict xfail is still there (the
suites pass, so those still fail). The crashes and binding gaps without a test were checked again with a small
python script, one process per case (`still there` below means checked today; `not rechecked` means my probe
was wrong or the case needs data, and the notes are the source).

**Outcomes** (from the plan):
* **Fix now**, one commit each: the expected failure becomes a normal test, a line in `RELEASE_NOTES_2.0.md`, a
  line in the log's `maintain_1.28` backport list.
* **Phase N**: fix with the phase that rewrites that code; the expected failure stays, with the phase named
  next to it.
* **Accept**: document the limit in the class comment and turn the expected failure into a test of the
  documented behavior.
* **Delete**: remove the code.

**How I proposed:** wrong numbers or crashes in C++ library code → fix now (most are small and already have a
failing test). Gaps that are in the SWIG wrappers (missing operators, `Vector_X` from python, opaque return
types, `_v_` methods, pickling python subclasses) → Phase 6, since nanobind replaces every wrapper and a SWIG fix
would be thrown away; 2.0 isn't released before Phase 6, so no user sees the gap in between. A fix that changes
results people may have stored (fitted RSM grids, RPCs) is marked **behavior change**: it also needs a release
note saying what changes, and the golden archives may change.

Effort: S = under an hour, M = a few hours, L = a day or more.

## 1. Orbits and time

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 1 | `PosCsephb::pos_vel(TimeWithDerivative)` checks `i >= rows()` instead of `rows() - 1`: reads one row past the end at the last point | `orbit_des` (test returns early) | Fix now | S | Out-of-bounds read |
| 2 | `AttCsattb::att_q(TimeWithDerivative)`, LINEAR: computes the sign-flipped quaternion but interpolates the unflipped one | `orbit_des/att_csattb_sign_change_derivative` (3) | Fix now | S | Wrong attitude when the quaternion sign flips between points. Also check NEAREST_NEIGHBOR (uses floor?) |
| 3 | `OrbitQuaternionList::position_cf` uses `q1`'s velocity at both ends (273 m off) | `orbit_quaternion_list` (1) | Fix now | S | |
| 4 | `YprOrbitData(QuaternionOrbitData, order)` always decomposes ZYX and only relabels; invalid Euler characters are ignored | `ypr_orbit_data/round_trip_other_orders` (4) | Fix now | M | Throw on an invalid character too |
| 5 | Unix toolkit leap second table uses 365-day years (2016-12-31 leap second lands ~12-26) | `geocal_time/unix_leapsecond_table` (1) | Fix now | S | Only builds without SPICE use it |
| 6 | `IgcCollectionRollingShutter` round trip off 0.08 sample (orbit interpolation in `ground_coordinate`, not `image_coordinate`) | none | Fix now (investigate first) | M | May be accepted if it is the interpolation tolerance |
| 7 | `SpotOrbit` doesn't check that attitude times are sorted | none | Fix now | S | |
| 8 | `ArgusOrbit`, `QuickBirdTimeTable` throw `std::ios_failure`, not `Exception`, for a missing file | none | Fix now | S | |
| 9 | `PiecewiseLinear::value_with_derivative`: null access mixing no-gradient parameters with a gradient time | none | Fix now | S | Crash |

## 2. Image ground connections and cameras

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 10 | `Ipi::time_with_derivative` ignores the position derivatives; dline/dt by forward difference (camera-parameter gradients 0.15% / 3% accurate) | none | Fix now | M | Affects jacobians through `IpiImageGroundConnection` |
| 11 | `Ipi::time_with_derivative` skips the `max_frame_extend` filter `time()` applies | none | Fix now | S | With 10 |
| 12 | `IpiImageGroundConnection::image_coordinate_jac_parm` sample derivative ~10% off for rotations about line-direction axes | `ipi_image_ground_connection/jacobian_sample_time_coupling` (2) | Fix now | M | Probably 10 |
| 13 | `OrbitDataImageGroundConnection` with `NoVelocityAberration`: `image_coordinate(ground_coordinate(ic))` off 1.5 samples | `glas_gfm_test.py` xfail | Fix now | M | Exact with the other aberration settings, so an inconsistency in the no-aberration path |
| 14 | `sc_look_vector(Gc, Ref)`: plain version returns the vector to the refraction-corrected point, derivative version to the uncorrected one (lengths differ, directions agree) | none | Fix now | S | Make both the same |
| 15 | `GroundMspiIgc::image_coordinate` inverts the look vector only to ~2 samples | `ground_mspi_igc` (loose tolerance) | **Accepted** (maintainer, 2026-11-12) | — | Ground lab instrument; the IGC framing is only to reuse GeoCal. Keep the code maintained (old data gets new analysis). Note in the class comment |
| 16 | `ray_cast_ground_coordinate` (`misc_array_function.cc`) passes 1e6 as resolution, which is also the DEM intersection accuracy: km errors | `misc_array_function/ray_cast_ground_coordinate_accuracy` (3) | Fix now | S | Behavior change |
| 17 | `QuaternionCamera.principal_point_with_derivative(band)` returns an uninitialized `FrameCoordinate` | `swig_numeric_methods_test.py` xfail | Fix now | S | |
| 18 | `ArgusCamera`, `QuickBirdCamera`, `MspiCamera` have an empty `parameter_mask_`: the `fit_*` properties segfault, `*_subset` raise | none | Fix now | S | Still there: Argus and QuickBird segfault |
| 19 | "With derivative" look vectors print the full multi-line `AutoDerivative` | none | Accept | — | Cosmetic |

## 3. RSM

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 20 | `RsmGrid::max_x/y/z` return `start + delta * number`; the last node is `number - 1` | `rsm_grid/max_is_last_node` (1) | Fix now | S | Behavior change (range checks) |
| 21 | `RsmGrid::fit` has the same off-by-one: after `set_z_range` the grid doesn't span the range | `rsm_grid/set_z_range_fit` (1) | Fix now | S | Behavior change: newly fitted grids differ; stored grids still read |
| 22 | `RsmGrid` TRE write/read scales sample values with the row fractional digit count | none | Fix now | S | Check against the NITF RSM spec and a real TRE first |
| 23 | `RsmMultiSection::fit_start(Data)` doesn't set the low-order polynomial's line/sample range; `fit_section` gets an empty range and GSL aborts the process | `fit_by_section_from_data` disabled | Fix now | S | The abort itself goes with Phase 3 (no GSL) |
| 24 | `activate_ground_correction` skips parameter 27 in `RsmDirectCovarianceA` and `RsmAdjustableParameterA` while the equations use `p(27)` | characterization test | Fix now | S | Check against the spec |
| 25 | `RsmBParameterDesc` TRE read/write for G type is "TODO fill this in" | none | Accept (throw a clear "not supported") | S | Implement only if someone needs G type |
| 26 | `Rsm.polish_intersection`: Boost bracket error when the start is already the exact solution | none | Fix now | S | |
| 27 | Printing a default-constructed `RsmAdjustableParameterA/B`, `RsmDirectCovarianceA`, `RsmIndirectCovarianceB`, `RsmBParameterDesc` segfaults (null converter) | none | Fix now | S | Still there: all five segfault |

## 4. Raster, matching and geometric models

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 28 | `ImageMaskImage::area_any_masked` treats an area ending at the image edge as outside | `image_mask_image` (2) | Fix now | S | |
| 29 | `PyramidImageMatcher` with `only_accept_finest_resolution` and `start_level > 1` fails right after a coarse success | `pyramid_image_matcher/only_finest_with_coarse_start` (1) | Fix now | S | |
| 30 | `PyramidImageMatcher` loop stops at level 1 (factor 2): full resolution is never matched | none | Fix now | S | Behavior change: different (better) matches |
| 31 | `RasterAveraged`/`RasterSubSample` RPC: only the line/sample scales are divided, not the offsets (~1700 lines off) | `raster_averaged/rpc_averaged_coordinate` (2) | Fix now | S | Behavior change |
| 32 | `MagnifyBilinear` data is corner aligned (pixel k from raw `k/n`) while its own `MapInfo`, RPC and `MagnifyBilinearImageGroundConnection` are centered (`(k+0.5)/n-0.5`): 0.25 pixel off at n=2 | `magnify_bilinear/igc_consistent_with_image` (2) | **Fix now** (maintainer, 2026-11-12): the `Resampler` centering fix (`489407a5`, release notes "`Resampler` RasterImage constructor coordinates are centered on the pixels") that never reached `MagnifyBilinear` | M | Use the same centered interpolation as `Resampler` (share a helper), linear extrapolation at the edges. Behavior change: `PanSharpen` output moves (correctly) |
| 33 | `array_local_median` with `ARRAY_LOCAL_MEDIAN_REPEAT` leaves the left corner pixels unrepeated | `misc_array_function/local_median_repeat_corners` (2) | Fix now | S | |
| 34 | `QuadraticGeometricModel` stops refitting on tie point updates after serialization | `quadratic_geometric_model/serialize_observer` (1) | Fix now | S | Re-register the observer on load |
| 35 | `QuadraticGeometricModel` with no tie points aborts in the GSL fit | none | Fix now | S | Throw first |
| 36 | `TiledFile::read_ptr` block reads miss written but unflushed tiles | `gdal_raster_image/block_read_after_unflushed_write` (1) | Fix now | M | Flush (or read through the cache) first |
| 37 | `gdal_rpc` writes RPC offsets and scales with `%.4f` | `geocal_gdal/rpc_small_scale_precision` (1) | Fix now | S | Behavior change (more digits in files) |
| 38 | `Fftw2dForward.data_out` Blitz view uses row stride `Ncol`, FFTW packs `Ncol/2+1`: only the first row is right | none | Fix now | S | FFTW stays until Phase 7 |
| 39 | `ImageMatcher.match` returns an uninitialized location when the match fails | none | Fix now | S | Set NaN or zero |
| 40 | `ImagePointDisplay::initialize` is never called (color table never set) | `image_point_display/color_table` (1) | Fix now | S | Kept by your T2 decision |
| 41 | `LsmMatcher(-21, 21)` gives `bad_alloc` before the range checks | none | Fix now | S | Still there |
| 42 | `WorldView2CloudMask::calc` `Lstart >= number_line() - 1`, possibly off by one | none | Investigate, then fix or close | S | Unconfirmed |
| 43 | `warp_image` grid warp (`nah`/`nav`) output doesn't match the input (correlation ~0) | `warp_image_test.py` xfail | Fix now (investigate) | M | The polyfit path is right |

## 5. GDAL, HDF5, VICAR and files

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 44 | `VicarFile::set_rsm` and `set_igc_glas_gfm` both write `<stem>.xml`; the second clobbers the first, and reading GLAS then loads an `Rsm` and segfaults | none | Fix now | S | Different names |
| 45 | `VicarFile` read back has no double label type (doubles come back as REAL); a file opened for WRITE doesn't update its label list until reopened | none | Fix now | M | |
| 46 | `VicarLiteFile` can't read or write byte-swapped REAL/DOUB (throws) | test documents it | Accept | — | Rare format; already throws clearly |
| 47 | Writing compressed VICAR (BASIC) through `VicarRasterImage` fails with RTL status -82 | none | Investigate on rifle, then fix or accept | M | May be the frenchpeas VICAR build |
| 48 | AFIDS `gtwarpxd` calls GeoCal's `gtproj2`, which used `IbisColumn.data` (not in the 2.0 wrapper) | `warp_image_test.py` | **Fixed already** (`55998447`, Phase T6: `gtproj2` indexes the `IbisColumn` objects); this row was stale | — | Rechecked 2026-11-12: the real `gtwarpxd` polyfit run passes; the grid warp is #43 |
| 49 | `hdf_file` `read_attribute` needs rank-1 attributes (scalars throw); `vector<string>` of a non-string attribute reads garbage and segfaults; `has_attribute("noslash")` throws | none | Fix now | S | |
| 50 | `GdalMultiBand::close` doesn't release the dataset | none | Fix now | S | |
| 51 | Writing to a read-only `GdalRasterImage` throws from the destructor's flush (abort) | none | Fix now (check first: Phase 1 removed destructors that could throw) | S | |
| 52 | `Geodetic360` map info reads back as `Geodetic` (190E → -170); `Geodetic360.longitude` returns -160 for 200 | none | Fix now | S | Longitude still -160 |
| 53 | `OgrCoordinate(ogr, GroundCoordinate)` overwrites its CF transform result | none | Fix now (cleanup) | S | Harmless |
| 54 | `operator<<` for `ArrayAd<double, 4>` prints "5D Array is not supported" to stderr | none | Fix now | S | |
| 55 | `boost_pcall` with garbage output gives `bad_alloc` | none | Accept | — | Internal helper for one test path |

## 6. Serialization

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 56 | `MemoryDem`, `ImageMaskImage`, `QuickBirdTimeTable`, `MemoryMultiBand`, `HdfOrbit_EciTodBurl_TimeAcs` not registered for serialization | `known_round_trip_failure` (QuickBirdTimeTable), comments in the table | Fix now | S each | Also gives golden archives for them |
| 57 | `VicarCartLabMultifileSetup` can't be read back (`load` reads the directory, which may not exist) | `known_round_trip_failure` | **Accepted** (maintainer, 2026-11-12): fundamental to the class, the directory must still exist | S | It throws today (Boost `filesystem_error`). With the fixes: check the directory first and throw a GeoCal `Exception` naming it; say so in the class comment |
| 58 | `SrtmDem` deserialization reads `ELEV_ROOT` (the default constructor does) | none | Fix now | S | |
| 59 | `AirMspiIgc` pickle fails in `__getstate__` on `title` (SWIG `_v_title` on the python object) | `air_mspi_igc_test.py`, `shelve_airmspi_igc_test.py` xfails | Phase 6 | — | |
| 60 | `Array_double_N` pickle: `NameError _new_from_set` | none | ~~Phase 6~~ **Gone** (Phase 4, 2026-11-15: the class is removed; a `std::array` is a numpy array in python) | — | |

## 7. Crashes from python

| # | Bug | Test | Proposal | Effort | Notes |
|---|---|---|---|---|---|
| 61 | `RasterImage.is_geodetic_360` with no `MapInfo` segfaults | none | Fix now | S | Still there. C++ null check |
| 62 | The `data` property segfaults on rasters that aren't memory rasters (`ScaleImage`, `SmoothImage`, ...); `RasterImageTileIterator.end` segfaults | none | Fix now (find the cause; if it's the SWIG typemap, Phase 6) | M | Still there |
| 63 | `MemoryDem.elevation_data` heap corruption | none | Fix now (find the cause) | M | Not rechecked |
| 64 | `IgcRollingShutter` with no image segfaults on print | none | Fix now | S | Not rechecked |
| 65 | `BoostArrayAutoDerivativeDouble_3[i]` out of range segfaults; `Array_double_N[i]` reads out of bounds | `swig_auto_derivative_test.py` | ~~Phase 6~~ **Fixed** (Phase 4, 2026-11-15): `Array_double_N` is gone; the `AutoDerivative` array is SWIG's `std::array` class, `ArrayAutoDerivativeDouble_3`, which raises `IndexError` | — | |
| 66 | `Quaternion_double.from_matrix(to_matrix())` aborts the process (uncaught C++ exception) | none | Phase 6 (the matrix comes back opaque, #73) | — | Still there |
| 67 | `ImageGroundConnection.initialize` (protected) segfaults with bad arguments | none | Phase 6 | — | |
| 68 | `Exception("hi").what()` returned `"hiah"` | none | **Fixed** (Phase 1 item 6); add a test | S | Returns `'hi'` now |

## 8. SWIG API gaps (all Phase 6 unless noted)

| # | Bug | Test |
|---|---|---|
| 69 | `AutoDerivativeDouble`, `Quaternion_double`, `Quaternion_AutoDerivative_double` define only python 2 `__div__`; no unary minus on `AutoDerivativeDouble` | 4 xfails |
| 70 | `TimeWithDerivative` has no rich comparison and no `+ float` | 2 xfails |
| 71 | `QuickBirdOrbit`, `SpotOrbit` are abstract in the wrapper (can't be constructed) | 2 xfails. **Check first** whether a C++ pure virtual is left unimplemented; if so, fix now |
| 72 | `Vector_X` of shared pointers can't be built or appended from python (so `Combined*Mask.mask_list_set` is unreachable) | xfail (Vector_Camera); still there |
| 73 | About a dozen opaque return types: `Quaternion_*.to_matrix`, `QuickBirdEphemeris.ephemeris`, `QuickBirdAttitude.attitude`, FFTW output arrays, `MspiConfigFile.value_vector_bool`, `TiledFileBase_2` size/read/write, `ci_to_cf(T, matrix)`, `cf_to_ci_with_vel`, `convert_position_and_velocity` | none. Phase 4 (2026-11-15) fixed `TiledFileBase_2` `size`, `tile_size` and the index arguments (numpy and sequences; `read_*`/`write_*` still take raw pointers) and the `double` `convert_position_and_velocity` (returns its outputs) |
| 74 | `GdalBase` `linear_unit_scale`, `linear_unit_name`, `raster_band` raise `AttributeError` | xfail |
| 75 | `RsmPolynomial.set_rpc_coeff` `SystemError`; coefficient array read-only from python | `set_rpc_coeff`: **fixed** in Phase 4 (2026-11-15; takes a list or numpy array, test no longer an xfail). The read-only coefficient array is still open |
| 76 | `number_file_read` missing on `Srtm90mData`, `UsgsDemData`, `VicarCartLabMultifileSetup`; `number_tile` on `MagnifyReplicate`, `SmoothImage` | none |
| 77 | `BlitzArray_*_5..8` constructors take only up to 4 extents | none |

## 9. Python code

| # | Bug | Test | Proposal | Effort |
|---|---|---|---|---|
| 78 | `air_mspi_igc.py` `view_azimuth`: bilinear weights swapped | xfail | Fix now | S |
| 79 | `shape_file.py`: the remove-existing-`.shp` check compares a tuple to `".shp"` (dead code; OGR overwrites) | none | Delete the dead check | S |
| 80 | `abachd` `import_image_ms` uses `i` after its loop | none | Fix now | S |
| 81 | `isis_to_igc_test.py:159` `Path + str`, unreachable behind `if True:` | none | Delete the dead branch | S |

## 10. Expected failures and xfails that aren't library bugs

| Test | What it is | Proposal |
|---|---|---|
| `auto_derivative/derivative_helper_detects_error` (1) | Checks that the finite difference helper catches a wrong derivative: the failure is the point of the test | Keep; it already says why |
| `igc_collection_extension_test.py::test_igc_array_with_igc_collection` | `IgcArray` deliberately no longer takes an `IgcCollection` | Replace the xfail with a test that it raises `TypeError` |
| `geocal_nitf_rsm_test.py::test_modify_rsm_tre` | RSM TREs are regenerated from the `Rsm` on write, so TRE edits are lost (known limitation) | Accept: document it, make it a test of the documented behavior |
| `geocal_nitf_snip_test.py` (pynitf has no `register_des_class`), `geocal_nitf_rsm_test.py` (MSP "Model needs to be a RasterGM model"; sample file `AttributeError` in pynitf) | Problems in pynitf and MSP, seen on rifle | Check on rifle, then fix in pynitf or report to MSP |

## Summary

* **Fix now:** about 58 rows (#1–14, 16–18, 20–24, 26–45 (incl. 32), 49–54, 56, 58, 61–64, 78, 80; #57 also gets a clearer error), nearly all S, a few M. At one
  commit per bug with its test, that is the bulk of the step: roughly 3–5 working sessions.
* **Decided** (maintainer, 2026-11-12): #15 and #57 accepted; #32 fix `MagnifyBilinear` to the centered convention.
* **Phase 6:** #59, 60, 65–67, 69–77.
* **Accept:** #15, 19, 25, 46, 55, 57, and `test_modify_rsm_tre`.
* **Delete:** #79, 81.
* **Fixed already:** #48, #68.
* **Behavior changes** (release note, maybe golden archives): #16, 20, 21, 30, 31, 32, 37.

## Progress (fixes, newest last)

| # | Outcome | Commit |
|---|---|---|
| 1, 2 | Fixed | `2691f9b9` |
| 3 | Fixed | `274bcc14` |
| 4 | Fixed; invalid, short or repeated-axis orders throw | `99758981` |
| 5 | Fixed (exact dates from `std::chrono`; also off by one at the leapsecond itself) | `360e9669` |
| 7 | Not a bug: `SpotOrbit` keeps the attitudes in a `std::map` keyed by time, so the input order doesn't matter | — |
| 8 | Fixed (`ArgusOrbit`, `QuickBirdTimeTable`, `QuickBirdEphemeris`/`Attitude`) | `f82af011` |
| 9 | Not reproduced: no gradient on the parameters with a gradient on the time works in every segment type (`piecewise_linear/time_derivative_without_parameter_gradient` added) | `26bd3381` |
| 6 | Fixed: `image_coordinate` used the full orbit, `ground_coordinate` the interpolated one; round trip now within 0.01 | `bf4233a0` |
| new | Found with #6: the small angle branch of `interpolate_quaternion_rotation` (nearly equal quaternions) gave a non-unit quaternion in the `AutoDerivative` version (derivatives several percent off) and ignored Q2 in the `double` version | `f7cced39` |
| 17 | Fixed: the `.i` declared the wrong return type | `2af298aa` |
| 18 | Fixed: `ArgusCamera`, `QuickBirdCamera` masks sized; `QuaternionCamera` `fit_*` check the index (`MspiCamera` has its own parameters, so they throw there); archives (golden updated, old archives fill in the mask) | `946d41bf`, `c11d4e7a` |
| 13, 14 | Fixed: the inverse undoes refraction then the `Vabb` model; `VelocityAberrationExact::velocity_aberration_reverse` implemented (it threw) | `d2845151` |
| 16 | Fixed: `IgcRayCaster` has an optional intersection accuracy | `e3f72cc7` |
| 10, 11 | Fixed: ground point derivatives by the chain rule; `max_frame_extend` filter; more than one solution accepted as in `time()` | `7fccf57a` |
| 12 | Fixed by a new bug: `convert_position_and_velocity` gave the CI/CF rotation no time derivative (both directions), so every inertial orbit's attitude time derivative lacked the Earth's rotation | `2eef5795` |
| 20, 21 | Fixed: `max_x/y/z` are the last node; `fit` kept the `set_z_range` spacing | `7cf59533` |
| 22 | Fixed: sample values use the column digit count (write and read) | `80cbae06` |
| 23 | Fixed: `fit_start(Data)` sets the section range; test enabled (`lib/test_suites.am`, `Makefile.in` updated) | `20d33cc8`, `57b929bd`, `20c7f11c` |
| 24 | Fixed: ground correction includes full parameter 27 (12 parameters). Not checked against the RSM standard text | `e01d6802` |
| 25 | Accepted as documented: unsupported APTYP G / APBASE Y throw (they misread the TRE; the correction was silently zero) | `3cfa4d46` |
| 26 | Fixed in `root()`: a zero width bracket at the root | `44cb6fa8` |
| 27 | Fixed: `print` with no converter | `b3d55d6b` |
| 28 | Fixed: an area ending at the image edge is inside | `bff18955` |
| 29, 30 | Fixed: the pyramid ends at full resolution (level 0); with finest only, a coarse success goes on | `b92a614b` |
| 31 | Fixed: RPC offsets (`RasterAveraged` centered, `RasterSubSample` k n); also `RasterSubSample`'s `MapInfo` (same problem) | `d8ce3b39` |
| 32 | Fixed: centered, n m pixels, shares `Resampler`'s interpolation. The row was wrong about `MapInfo`: it was corner aligned like the data (only the RPC and igc were centered), so it moved too. `PanSharpen` alignment checked: the smoothed pan and magnified multispectral correlation now peaks within half a pixel of zero offset (was about 1.5 pixels off at factor 4). `pan_sharpen` RPC expected results regenerated | `b45bfdf6`, `48013329` |
| 33 | Fixed: read from a copy; a direction smaller than the window stays truncated (read out of bounds) | `84667e00` |
| 34 | Misdiagnosed: serialization was fine. `GeometricTiePoints::add_point` didn't notify when appending (only replacing). Fixed; `picmtch5` refits itself, so it stops observing (results unchanged: every automatic refit it had was followed by its own refit) | `ca7e8c53` |
| 35 | Fixed: throw for fewer than 3 points; identity until 3 | `ca7e8c53` |
| 36 | Fixed: block reads flush first; block writes flush and drop overlapping cached tiles (they were stale, and a later flush could overwrite the block) | `1b4b949f` |
| 37 | Fixed: shortest exact string, GDAL and VICAR (VICAR had the same `%.4f`) | `5b8d4f76` |
| 38 | Fixed: Nrow x (Ncol/2+1); the old test value at (10, 5) came from the wrong layout | `a96e583e` |
| 39 | Fixed: NaN location and sigmas on failure (`ImageCoordinate` was already zero initialized since Phase 1; the sigmas were not) | `b724013e` |
| 40 | Fixed: the constructors that create a file call `initialize` | `ae98bc00` |
| 41 | Fixed | `ca0145a2` |
| 42 | Confirmed and fixed: off by one | `3c43ec90` |
| 43 | Fixed: the distortion table is in reference image space. The row was wrong that polyfit worked: its test only checked for a nonzero image, and it gave the same wrong output | `667ef984` |
| 44 | Fixed: GLAS/GFM writes `<stem>_glas_gfm.xml`/`.ntf` (the label holds the name, so older files still read) | `7ae64de9` |
| 45 | Fixed: VICAR reports a DOUB label as REAL, so `label<double>` (which compared against a data type value) always threw; REAL labels now read through `zlget` FORMAT DOUB; label list kept current on write; python writes doubles (SWIG ranks a `float` overload ahead of `double` whatever the declaration order, so the python `float` overload is gone) | `7ae64de9`, `0267aca3`, `0b9063a8` |
| 46 | Accepted (no change) | — |
| 47 | Checked on rifle (2026-11-13): not the build. -82 is the RTL refusing compressed writes out of order (in order works for BYTE/HALF/FULL, BASIC and BASIC2); compressed REAL/DOUB segfault in the RTL (`compress_writ_rec`), so `VicarFile` now throws for them. Test `vicar_raster_image/compressed_write` | this commit |
| 49 | Fixed: scalar attributes, fixed length string arrays, non string attribute throws, no group means the root group | `ff2d59be` |
| 50 | Fixed; `close` is no longer const | `d59dfd8c` |
| 51 | Fixed: writes check for update access; the `Gdal` destructor reports a failed flush instead of aborting | `864e4e07` |
| 52 | Half not a bug (`longitude()` is -180 to 180 by contract, `longitude360()` exists). The real problem was a map crossing 180 reading back as `Geodetic`; such a map becomes `Geodetic360` | `864e4e07` |
| 53 | Fixed (missing `return`) | `bf51b6c4` |
| 54 | Fixed: the 5D Jacobian prints one variable at a time | `040eb7c6` |
| 55 | Accepted (no change) | — |
| 56 | Fixed: all 5; golden archives added | `6ca95a95` |
| 57 | Accepted; GeoCal `Exception` naming the directory, class comment | `517fb5eb` |
| 58 | Fixed with `load_construct_data` (the default argument constructor is public API); the round trip registry now unsets `ELEV_ROOT` instead of setting it | `bcb0091c`, `5b7ae6f2` |
| 61 | Fixed: no `MapInfo` is not Geodetic360 | `603e4159` |
| 62 | Fixed: `data_ptr` was protected, so SWIG called it through the director cast, null for a C++ class; now public (also `CalcRasterMultiBand`). `RasterImageTileIterator.end` no longer crashes (fixed earlier) | `603e4159` |
| 63 | Fixed: `elevation_data` was an opaque `boost::multi_array` pointer; now a numpy property (read only copy; assign to set) | `603e4159` |
| 64 | Fixed (the other igc prints already checked) | `603e4159` |
| 68 | Test added | `603e4159` |
| 78 | Fixed | `3a593773` |
| 79, 81 | Deleted | `62857eac` |
| 80 | Fixed | `8dab829b` |
| 66, 72–77 | Phase 6 step 7 (2026-11-17): fixed by the nanobind bindings and tested (`binding_triage_test.py`), or closed with the reason (#75 read only by design, #77 no `BlitzArray_*` classes); see `phase6_intended_changes.md` §2 | step 7 commit |
| §10 | `test_igc_array_with_igc_collection` is a `TypeError` test; `test_modify_rsm_tre` tests the documented limitation (`RsmImageSegmentHook` docstring) | `e693b256` |

Rifle checks from this group: `tie_point_collect_picmtch_test.py` (2 tests use `warp_image` and `picmtch5`; they need
rifle data), and the `picmtch5` bintests (frenchpeas's known `installcheck` issue; they pass with `pytest`).

Rifle checks from group 5: #47 (compressed VICAR through `VicarRasterImage`); `glas_gfm` and RSM NITF writes through
`VicarFile` (need the installed `boost_nitf_rsm`, so only the XML case is in the C++ test).

Status (2026-11-12): every "fix now" row is done. #47 and the §10 pynitf/MSP row were checked on rifle 2026-11-13. Left: the Phase 6 rows
(#59, 60, 65–67, 69–77). Two ruff findings in files not touched here (`serialize_write_error_test.py` PLW1510,
`sqlite_shelf_test.py` I001) show with the current ruff.
