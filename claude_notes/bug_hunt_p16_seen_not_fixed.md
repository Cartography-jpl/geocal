# Phase 11 P16: problems seen and not fixed

Date 2026-12-01. Source checked: branch `develop_2_0` at `052643f71`.

This gathers every item that a Phase 11 batch (or rifle) noticed and left, from `bug_hunt_fix_plan_2.md` (§18 batch
records, §10, §12) and `rifle_session_dec2026_2.md`. The maintainer decides, item by item, what to do. Nothing was
built or run: "still present" comes from reading the current source, so "yes" means the code still has the pattern the
batch described. Where I only looked briefly I say so. Line numbers are from today's tree.

Kinds: wrong result, crash, error message, documentation, test only, performance, another library's.
Actions: fix, document, leave, or "decision" with the question.

Items already decided or done are not listed: the GeoTIFF silent write error (documented, decided 2026-11-30), the
1.28/2.0 `tp_collect` 96/98 and `dem_generate` 3 cm differences (accepted, not traced), 186 and 207 to 211 (fixed by
"P15 after rifle"), the ThreadErrors sweep (done), D5 and 124 (done).

## 1. Wrong result

| # | What | Where | Seen by | Still present | Kind | Suggested action |
|---|---|---|---|---|---|---|
| S1 | `MemoryMultiBand` (multi-band in-memory copy) still stores `int`, so real values are truncated. | `lib/GeoCalCore/Implementation/memory_multi_band.h:18,24` (`Array<int,3>`) | P2/P3 | yes | wrong result | Decision: make it float (twice the memory) or a second class for real values? D6 made the single band copies float; this one was left. A real fix, I lean fix. |
| S2 | `RsmGrid::fit` with `have_z_range_` uses `z_start + number_z * z_delta` for the top z; should be `number_z - 1`. | `lib/GeoCalCore/Implementation/rsm_grid.cc:497` | P7 | yes | wrong result | Fix. One-token error, but check the test that would then change (the z range of a fit grid is one delta too high). |
| S3 | `RsmMultiSection` section boundaries truncate `nline_sec * i` (and `floor(Line / nline_sec)` at 487), so the boundary can disagree with a line at the exact edge. | `lib/GeoCalCore/Implementation/rsm_multi_section.cc:324,325,340,341,487` | P7 | yes | wrong result | Decision: probably leave (sub-pixel, border covers it); fix only if a case shows an error. |
| S4 | `Rsm::fill_in_ground_domain_vertex` finds the lower left corner by a heuristic that falls back to the bounding box for rotated footprints, so the ground domain is larger than needed. | `lib/GeoCalCore/Implementation/rsm.cc:629` (calls it; the function is in `rsm_id.cc`) | P7 | yes (not re-read) | wrong result (loose domain, not wrong geometry) | Leave or document: the domain stays valid, only looser. |
| S5 | `Time::unix_time()` casts the pgs time to `int`, so it overflows after 2061 (a 32-bit limit on a 64-bit `time_t`). | `lib/GeoCalCore/Support/geocal_time.h:243-247` | P5 | yes | wrong result (far future) | Fix: round to `long`/`std::time_t` directly. Cheap. |
| S6 | Rolling shutters with 1e-5 s lines are limited to about 0.012 line by `Time`'s double precision. | `lib/GeoCalCore/Support/geocal_time.h` (`time_pgs_` is a double) | P5 | yes (design limit) | wrong result (small) | Leave, document. Needs a different time type to fix. |
| S7 | `IgcArray::image_coordinate_jac_parm_fd` (now `ImageGroundConnection::image_coordinate_jac_parm_fd`) restores the parameters without their gradients. | `lib/GeoCalCore/Interface/image_ground_connection.cc:356` | P5 | yes (not re-read in detail) | wrong result (derivative lost after the call) | Fix: save and restore the AutoDerivative parameters. Small. |
| S8 | `OffsetImageGroundConnection(igc, l, s, nl, ns)` keeps the full size when the underlying igc has no image (`number_line` falls through). Also the "subset constructor with no image loses `Number_line`/`Number_sample`" of P5 (same constructor). | `lib/GeoCalCore/Interface/image_ground_connection.h:645-700` | P5, D5 follow-up | yes (not re-read in detail) | wrong result | Fix: store the given size in the object. One item, seen twice. |
| S9 | `Offset`/`Averaged`/`MagnifyBilinear` connections copy the inner DEM at construction, so a DEM set later on the inner connection never reaches their `ground_coordinate`. | `lib/GeoCalCore/Interface/image_ground_connection.h:652,671` (`Ig_original->dem_ptr()`) | 124 follow-up | yes | wrong result | Decision: share the DEM pointer live (one line each), or document "set the DEM before wrapping". I lean fix. |
| S10 | `RpcImageGroundConnection::parameter` setter writes every numerator term regardless of the `fit_*` flags. | `lib/GeoCalCore/Implementation/rpc_image_ground_connection.cc` (setter) | 124 follow-up | yes (not re-read) | wrong result | Fix: honour the flags, as the getter does. |
| S11 | `Rsm` image to ground differs from the evaluator at the mm level inside the domain (solver tolerance, probably). | `lib/GeoCalCore/Implementation/rsm.cc` | P7 follow-up | can't tell | wrong result (mm) | Leave; note. Rifle's MSP compare shows 4 mm total. |
| S12 | `ImageGroundConnection::cover` uses the corner pixel centres, not the outer corners, so the cover can miss up to half a pixel. | `lib/GeoCalCore/Interface/image_ground_connection.cc:261-269` | P4 | yes | wrong result (half pixel) | Fix, or document. D2's convention says an image's extent is its outer corners; this should follow it. |
| S13 | `LsmMatcher` edge check has `CcorrMatcher`'s old off-by-one (the check uses `li + 1 >= extent` on `floor`). | `lib/GeoCalCore/Interface/lsm_matcher.cc:147-149` | P4 | yes (probably; not tested) | wrong result (match refused or accepted one pixel off at the edge) | Fix as P4 did for `CcorrMatcher`; add the same edge test. |
| S14 | `Ipi` accepts lines by `[min_time, max_time)` of the time table, not by the line area, so a point just off the image can be accepted. | `lib/GeoCalCore/Interface/ipi.cc:87,117,155` | P4 | yes | wrong result (edge) | Decision: matches the time table's half-open range on purpose? Leave unless an edge case is seen. |
| S15 | `region_masked` says "outside" for a region that is only partly outside the mask image. | `lib/GeoCalCore/Implementation/ground_mask_image.cc` (and `ground_mask.h:61`) | P4 | yes (not re-read) | wrong result (edge) | Decision: which answer does `FeatureDetector` (`feature_detector.cc:69`) need? Document the choice at least. |
| S16 | `set_rpc` / `set_map_info` on an overview (reduced size) object would write the full resolution metadata into the file. | `lib/GeoCalCore/Implementation/gdal_raster_image.cc:455,553` | P4 | yes (no scaling in either) | wrong result (metadata) | Fix (scale before writing, as the readers do since 120) or raise on an overview. |
| S17 | `GdalRasterImage.set_map_info` on one band object doesn't reach band objects of the same file opened separately. | `lib/GeoCalCore/Implementation/gdal_raster_image.cc:455-459` | P7 | yes | wrong result (stale metadata) | Document ("open the bands after setting"), or have it notify. |
| S18 | `VicarRasterImage` keeps its own copy of the map info (181 fixed `VicarFile` only). | `lib/CartLab/` or `lib/GeoCalCore/Implementation/vicar_raster_image.*` | P7 | can't tell (file moved) | wrong result (stale) | Fix like 181. |
| S19 | `RsmGrid::clone` drops the image identifier, edition, section numbers and the grid's extent (it builds a fresh object with `""`, `"fake-1"` and 1, 1). | `lib/GeoCalCore/Implementation/rsm_grid.h:64-70` | P7, P8 follow-up, F5 question | yes | wrong result | Fix, as the maintainer suggested for F5: copy like `RsmRationalPolynomial`. |
| S20 | `number_x(k)`, `x_offset(k)`, `initial_guess` of an `RsmGrid` plane describe the padded box, not the plane. | `lib/GeoCalCore/Implementation/rsm_grid.cc` | P12 | yes (not re-read) | wrong result (accessors) | Document or fix the accessors. |
| S21 | `tre_string` trims a plane to its valued nodes, so a plane with blank edge nodes shrinks on a round trip. | `lib/GeoCalCore/Implementation/rsm_grid.cc:~904` | P12 | yes | wrong result (round trip) | Decision: is shrinking on write acceptable (the reader fills NaN)? Document if so. |
| S22 | After a refused RSM fit the object holds the refused coefficients (documented). | `rsm_rational_polynomial.cc`, `rsm_grid.cc` | P12 | yes (documented) | documentation | Leave. |
| S23 | Other `MapInfo::subset` callers (`SubRasterImage`) could leave a Geodetic map past 180 degrees. | `lib/GeoCalCore/Interface/map_info.cc:401,420`; `sub_raster_image` | P8 | yes (not re-read) | wrong result (date line) | Fix: normalize in `subset`, as the caller that was fixed. |
| S24 | `lite` (VICAR lite file) takes VAX reals when there is no `REALFMT` label. | `lib/CartLab/vicar_lite_file.cc:303-322` | P8 | yes (old behaviour kept on purpose, line 304) | wrong result (old files) | Leave: a comment says it is deliberate. |
| S25 | `MapInfoImageGroundConnection` and the python `GdalImageGroundConnection` / `VicarImageGroundConnection` pickle their constructor arguments and lose `platform_id`, `payload_id`, `sensor_id`. | `lib/GeoCalCore/Implementation/map_info_image_ground_connection_nb.cc:55` (`pickle_init`) | P9 | yes | wrong result (lost on pickle) | Fix: pickle through the C++ serialization, or add the ids to the init args. |
| S26 | `GlasGfm.igc` still sets `dynamic_range` and `glas_gfm_covariance` as python attributes (lost on pickle). | `python/geocal/glas_gfm.py:96,173` | P9 | yes | wrong result (lost on pickle) | Decision: make them C++ members like the ids, or leave. |
| S27 | The `Vector_*` classes have no pickle. | bindings of the `Vector_*` types | P9 | can't tell (no `pickle` in the vector bindings found) | wrong result? (pickle fails) | Decision: needed? A clear error would do. |
| S28 | A GDAL/ENVI problem: the ENVI driver reads `units=Feet` as international feet for both CRSs even when the CS string says US survey foot or metre. | GDAL | P10 | yes (GDAL's) | another library's | Report to GDAL, or leave. |
| S29 | A GDAL/PDS problem: the PDS driver ignores `UNIT`. | GDAL | P10 | yes (GDAL's) | another library's | Same as S28. |

## 2. Crash or hang

| # | What | Where | Seen by | Still present | Kind | Suggested action |
|---|---|---|---|---|---|---|
| S30 | `VicarFile::open_unit`'s other throws leak the VICAR unit. | `lib/CartLab/vicar_file.cc:56,162,369` | P12 | yes (not re-read) | crash (unit exhaustion after many failed opens) | Fix: close the unit in the failing branches (RAII guard). |
| S31 | A failed IBIS column write during `close` leaks the handle. | `lib/CartLab/ibis_file.cc` | P10 | yes (not re-read) | crash (handle leak) | Fix with S30 (same pattern). |
| S32 | After a failed IBIS close, `zvread` on unit -1 raises an RTL "Undefined unit" error (not a crash). | `lib/CartLab/ibis_file.cc` | P10 | yes | error message | Leave or map to a clear message. |
| S33 | `vicar_ogr.cc`'s tag loops call `substr(npos)`, which raises `out_of_range` without naming the file. | `lib/CartLab/vicar_ogr.cc:101,116,131` | P12 | yes | error message / exception | Fix: check `npos` and name the file. |
| S34 | The three `catch(...)` sites in the tests throw the message away. | `tle_orbit_test.cc:138`, `rsm_id_test.cc:266`, `spice_helper_test.cc` | P16 sweep | yes | test only | Leave. |
| S35 | A throw on the main thread between thread start and join still terminates (`~thread`). | the test files of the sweep | P16 sweep | yes | test only | Leave; a test that throws there fails anyway. |
| S36 | Several pool tests restore `number_thread` by hand, so a throw skips the restore (`ipi` and `igc_map_projected` use RAII). | thread pool tests | P16 sweep | yes | test only | Fix with an RAII guard if a failure was ever seen to cascade; else leave. |
| S37 | `OrbitArray` doesn't check that the position and attitude ranges overlap. | `lib/GeoCalCore/Implementation/orbit_array.h:156` (range check only at use) | P13 | yes | error message (late error) | Fix: check in the constructor. |
| S38 | `CameraRadialDistortionAndTransform` keeps `ccd_off_`/`ccd_cen_` by reference (shared with the caller's array). | `lib/GeoCalCore/Implementation/camera_radial_distortion_and_transform.h:27` | P13 | yes | wrong result (aliasing) / crash if the caller's array is freed | Fix: `.copy()` in the constructor. |

## 3. Error message

| # | What | Where | Seen by | Still present | Kind | Suggested action |
|---|---|---|---|---|---|---|
| S39 | `MspiConfigFile::value_string`'s "keyword is not found" does not name the keyword. | `lib/Mspi/mspi_config_file.cc:259` | P8 | yes | error message | Fix: add `Keyword` to the message. One line. |
| S40 | `QuaternionCamera.parameter(...)` notifies four times for one set. | `lib/GeoCalCore/Implementation/quaternion_camera.cc:~310-324` (comments say `euler` notifies) | P7 | yes (not re-read in detail) | performance | Leave unless profiling shows it. |
| S41 | The other `AutoDerivative` operators (`+=`, `*=`, ...) don't check gradient sizes. | `lib/GeoCalCore/Support/auto_derivative.h:329-402` | P11 (C16) | **fixed**: `check_same_number_variable` is in `+=` and `*=` (`be1f6fce9`, finding 156) | error message | None. |
| S42 | `tp_collect --add-tp` still catches `RuntimeError`, so a corrupt existing `.xml` output is silently replaced. | `python/bin/tp_collect:369` | P9 | yes | wrong result (silent replace) | Fix: catch only the missing-file case. |
| S43 | Two debug `print`s left in `_bad_pixel_detection_python`. | `python/geocal/linear_gradient_bad_pixel_detection.py:126-127` | P13 | yes | documentation (noise) | Fix: delete them. |

## 4. Other (documentation, design, ISIS, MSPI, ECOSTRESS, test only)

| # | What | Where | Seen by | Still present | Kind | Suggested action |
|---|---|---|---|---|---|---|
| S44 | `OrbitQuaternionList::sc_look_vector(Time, const CartesianFixed&)` is ambiguous with `Orbit`'s defaulted overload (a `using` was added, line 151). | `lib/GeoCalCore/Implementation/orbit_quaternion_list.h:149-152` | P11 | can't tell (a `using Orbit::sc_look_vector;` is there; ambiguity may be gone) | wrong result? | Check with a call that uses the defaulted overload; if it compiles, close. |
| S45 | `QuickBirdOrbit` with no `.EPH` in the name uses the ephemeris file as the attitude file. | `lib/CartLab/quickbird_orbit.h` | P11 | yes (not re-read) | wrong result (bad input) | Fix: raise a clear error. |
| S46 | Doxygen warnings on `\r`, `\f` in the comment of `ifstream_cs.cc`. | `lib/Mspi/ifstream_cs.cc` | P11, P15 | yes (not re-read) | documentation | Fix: escape the comment. |
| S47 | `IgcRayCaster` doesn't observe its connection. | `lib/GeoCalCore/Implementation/igc_ray_caster.*` | 124 follow-up | yes | wrong result (stale after a change) | Decision: make it an observer, or document. |
| S48 | `GeometricModel` isn't observable, so `GeometricModelImage` needs a manual `clear_cache`. | `lib/GeoCalCore/Interface/geometric_model*.h` | 124 follow-up | yes | wrong result (stale) | Decision: same as S47. |
| S49 | `HrscIsisToIgc` is a copy of the CTX handler (MRO clock, `ctx_camera`, "TODO"). | `python/geocal/isis_to_igc.py:267,301,335,381` | P15 | yes | wrong result? (HRSC timing uses MRO's) | Decision: needs HRSC data; leave until someone uses HRSC. Document. |
| S50 | `LroWacIsisToIgc` ignores the subset's samples. | `python/geocal/isis_to_igc.py:447` | P15 | yes (not re-read) | wrong result (subsets) | Fix like HiRISE/NAC (71, 157). |
| S51 | The HiRISE handler calls `hirise_camera(ccd)` without the summing mode, so a binned image raises. | `python/geocal/isis_to_igc.py:941` | P15 | yes | error message | Fix, or document. |
| S52 | `AirMspiL1b1File::read_tile` always reads field `"I"`, so a Q or U row after a band change can't be read. | `lib/Mspi/air_mspi_l1b1.cc:230` | P15 | yes | wrong result (missing feature) | Decision: is Q/U ever read through this class? Needs MSPI data. |
| S53 | An `AirMspiL1b1` made earlier from a shared file keeps its old size after a row change (documented). | `lib/Mspi/air_mspi_l1b1.*` | P15 | yes (documented) | documentation | Leave. |
| S54 | RSMECB's time correlation flag and NSEG are unchecked (unused). | RSMECB TRE code (`python/geocal/` or `lib/GeoCalCore/Implementation/rsm_*`) | P12 | can't tell | error message | Leave: unused. |
| S55 | D5's tolerance is not in the user facing doc comments. | `lib/GeoCalCore/Support/rational_fit.h`, `rsm_rational_polynomial.h` | P7 | can't tell (D5 later added a doc) | documentation | Check; add one sentence if missing. |
| S56 | `test_f110` at degree 1 may no longer tell the old section fit from the new (both 0.0012 px). | `python/tests/unit/bug_hunt_p07_test.py` (test of 110) | P7 | yes | test only | Find a case that does, or weaken the claim. P16's own task. |
| S57 | `gdal_raster_image/nitf_driver_round_trip` fails in every `without_builds.sh` build (perhaps `GDAL_PAM_ENABLED=NO` in its environment). | `lib/GeoCalCore/Implementation/gdal_raster_image_test.cc:502` | P1 | can't tell (no run) | test only | Run it under `without_builds.sh` and check the env var. |
| S58 | A forked child that ends with `os._exit` leaves its small SPICE link directory in /tmp. | `python/geocal/spice_*` (search `os._exit`) | P1 | can't tell (no match in `python/geocal`) | test only | Leave; or clean the directory in the test. |
| S59 | `kernel_data_array_long` test doesn't reset its kernel. | `lib/GeoCalCore/Implementation/spice_helper_test.cc` | P13 | yes (not re-read) | test only | Fix: reset in the test (a `SpiceHelper` reset or RAII). |
| S60 | `RpcImage::set_ref_img` raises when the reference image doesn't cover the new one (it went on with a negative size). Recorded "for the maintainer". | `lib/GeoCalCore/Implementation/rpc_image.cc` | P14 | done (behaviour change) | documentation | Confirm in release notes, then close. |
| S61 | ECOSTRESS `EcostressOrbitOffsetCorrection` doesn't observe the `OrbitOffsetCorrection` it holds; ECOSTRESS's connection setters don't notify. | `ecostress-level1` (`geocal_2.0` branch) | P7, 124 follow-up | yes | another library's | Fix in ECOSTRESS, on that branch (own commit). |
| S62 | Downstream: ECOSTRESS and EMIT `rotated_map` and `GaussianStretch` copies still carry the old bug patterns (31 and 32768). | ECOSTRESS / EMIT repositories | P5, P9 | yes | another library's | Fix there; list the files. |
| S63 | Rifle: the `AIRMSPI_CAMERA_*.xml` camera updates don't load ("class version St6vector...", probably an old archive format; not pursued). | MSPI-Shared data | rifle Dec 2 | yes | another library's / old data | Leave unless someone needs those files. |
| S64 | Rifle: `py_mspi.sh` imports sometimes fail once with `undefined symbol PyErr_SetRaisedException` and work on a retry. | rifle `build-mspi-shared` | rifle Dec 2 | can't tell | test only | Leave; recheck on the next rifle visit. |
| S65 | Rifle did not test: a geocal-written RSM with no ground domain (geocal refuses to write it), trimmed planes or x/y offsets in a geocal-written RSMGGA, and IGEOLO on an RSM NITF. | MSP compare | rifle Dec 2 | open | test only | Leave; add if the RSM writer changes. |

## 5. Duplicates and items I could not place

* S8 is two entries in the plan: P5's "Offset's subset constructor with no image loses `Number_line`/`Number_sample`"
  and the 45th follow-up's `OffsetImageGroundConnection(igc, l, s, nl, ns)`. Same code.
* S19 is one item from P7 (`RsmGrid::clone` drops the section numbers), one from the follow-up (also image identifier
  and edition), and F5's first question in D12. The maintainer's suggestion in D12 (copy like
  `RsmRationalPolynomial`) covers all three.
* S47, S48 and S9 are one theme: the observer work of 124 covered `ImageGroundConnection` only; decide the rule once.
* S30 and S31 are the same leak pattern (VICAR RTL unit or IBIS handle not released on a throw).
* S61 and S62 are another library's: they are in ECOSTRESS and EMIT, not here.
* S1 belongs with D6's real values. S5 is the same family as 44's leap seconds (time functions).
* F5's other two questions are not "seen, not fixed" entries but are still open in D12: `rpc` on a read only
  `GdalRasterImage` (suggestion: raise), and an `IbisFile` pickled before a flush (suggestion: flush first). I did not
  check whether they were answered.
* Open actions that are not problems in the code: the pynitf `tre_order` branch (maintainer confirms "UDID no longer
  filled", releases pynitf 1.17, env update, drops the xfail); the env update from rifle's session (done); the
  rebuild of rifle's env from the lock.
* Not placed or not found: S18 (`VicarRasterImage`'s map copy: the header moved), S27 (no pickle file for `Vector_*`
  found), S54 and S58 (no source matched). These need a second look by whoever fixes them.

Counts: 65 rows. Fixed since the batch: S41 (`AutoDerivative` sizes, `be1f6fce9`) and S60 (done). Also fixed but not a row:
P2/P3's `IpiImageGroundConnection::cf_look_vector` without refraction (`090ccd765`, finding 173; the header now uses
`cf_look_vector_corrected`, `ipi_image_ground_connection.h:107-119`). Still present or unchecked: 62 of the rows.
