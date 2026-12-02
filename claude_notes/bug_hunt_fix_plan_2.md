# Phase 10 F13: putting it together, and the fix plan for findings 31 to 161 (fix plan 2)

Written 2026-11-29 by a sub-agent of the plan's session (Opus), at tree `d51026802`, from `bug_finding_plan.md`
(§3, §4 F13, §6, §7, §8) and `bug_hunt_findings.md` (findings 1 to 161, the candidates, the step records).
**Status: draft, for the plan's session to review and the maintainer to decide.** It is the plan for Phase 11
(`cpp_modernization_and_library_plan.md`, "Phase 11"). Rifle's findings (F12, F14 T5; numbered from 201 in
`bug_hunt_findings_rifle.md`) come later and are added as their own steps (P15).

Nothing here changes code. The form is fix plan 1's (`bug_hunt_fix_plan_1.md`).

Contents: 1 what is done and what this plan covers; 2 duplicates, clusters and the sibling searches; 3 the
estimate of what is left; 4 decisions for the maintainer; 5 intended behavior changes; 6 the steps, with the
findings of each; 7 final table of checks; 8 the backport batch for `maintain_1.28`; 9 the phase's tools; 10
what is still open outside this plan.

## 1. What is done, and what this plan covers

**Fixed already (no step here):**

| Findings | Fixed in | Note |
|---|---|---|
| 1 to 18, 20 | fix batch 1 (`bug_hunt_fix_plan_1.md`, `503b34b2` to `80768ea5`), backport batch 6 | 20's ISIS `min_height`/`max_height`: no change needed (plan 1 §8) |
| 21, 22, 23 | fix batch 2 (`9c3372dbb`) | |
| 24, 25 | `b549df2e3`, `8179815a6` (the other session) | |
| 26, 27, 28 | fix batch 2b (`98c9012f4`) | |
| 29, 30 | fix batch 2c (`5b797856f`, `7b3dbe6c4`); 21 to 30's old-code fixes are backport batch 7 | **30 is not all done:** a `///` block followed by `namespace {` is still lost in five RSM files (P1) |

**Carried, by earlier decision:** 19 (leak of a half loaded object; plan 1 D7: left, recorded); 11b (the VICAR
GDAL plugin's `atof`, another repository) and 11c (`test_synthetic_hdf4` under a decimal comma locale, not located).

**This plan covers** 19, the rest of 30, and 31 to 161: **132 findings**. By the columns of the findings list:

| | Valid input | Invalid input | Environment | Build |
|---|---|---|---|---|
| W wrong result | 75 | 3 | 2 | |
| C crash or hang | 7 | 10 | 2 | |
| E wrong or missing error | 16 | 3 | 1 | 2 |
| L leak or lost data | 4 | 1 | 3 | |
| A API | 3 | | | |

Ten are new in 2.0: 87, 88, 93, 94, 112, 113, 114, 117, 159, and the rest of 30 (98 is "old or new not checked").
Everything else is old (in 1.28 too, or 1.28 not run).

## 2. Duplicates, clusters and the sibling searches (F13 items 1 and rule 6)

### 2.1 Clusters: findings one fix closes together

| Cluster | Findings | One fix |
|---|---|---|
| C1 Real values read as integers | 52, 53, 118, 136, 152 (and 51, the same root: `read` is `int`) + new siblings 1 to 3 of §2.3 | D6: one "real valued" flag that `read_double`, `copy` and the in-memory copies consult |
| C2 Output arguments bound directly | 113, 114 (+ sibling 7) | a lambda returning the results, as `index_to_coordinate` does |
| C3 `const&` getters alias the member | 112 (+ `InterestPoint.image_coordinate`, the two `*WithDerivative.line`, old) | D3 |
| C4 The VICAR readers disagree | 129, 130, 134, 135 (+ 77; 66's `VicarFile` map cache; F11's "cached map not reset by `label_set`") | One step (P8) over `vicar_lite_file.cc`, `vicar_ogr.cc`, `vicar_file.cc`, with a test that reads each file by the three routes (`f161`, `f162`). I read the brief's "129/161a" as 129 with its programs `f161`/`f162`, which also show 130 |
| C5 The last element taken for outside (`i + 1 >= n`) | 95, 100 (+ `region_masked`'s `ceil(max) >= number_line`), and 60 (`interpolate` excludes the last centre) | D2, one convention |
| C6 Half pixel conventions | 58, 119, 122, 129 (pixel-is-point), 156 (`Ipi.image_coordinate`), 102 (K4, K7), 100's outer half pixel | D2 |
| C7 `Rpc::generate_rpc` | 68, 72, 158 (+ sibling 8) | one rework of the fit grid, then D5's pole check |
| C8 `IpiImageGroundConnection` | 141, 142, 143; **142 is a duplicate of 66's `Ipi` part** (66 had it by reading, 142 confirmed it) | one step |
| C9 Caches and observers | 31, 64, 65, 66, 98, 124, 126, 128, 131, 142 | P6 |
| C10 The RSM TRE path loses data | 104, 105, 107, 111 | P7, with the rifle MSP check |
| C11 RSM valid ranges | 106, 108, 109, 110 | P7 |
| C12 SPICE helper | 86, 87, 150 | P1 (87) and P11 |
| C13 Geodetic against geocentric latitude | 47, 59 (+ `LnLookVector::enu_to_cf`, `SpiceDem::surface_point`, by reading in 59) | D7a |
| C14 ISIS subsets | 71, 157 | after rifle |
| C15 Geoid edges | 48, 133 (+ `DidDatum::undulation` at -90 and 180, in 56) | P4 |
| C16 `AutoDerivative` gradients of different sizes | 46, 151, 156 (mixed sizes) | P5 and P10 |
| C17 A VICAR file whose write or close failed | 74, 75, 83 | mark the state after a failure, so the destructor doesn't repeat it |
| C18 The ends of a time range | 132, 146, 147 (and 42) | P11 |
| C19 Archives (trusted input) | 76, 78, 81, 19 | D10 |
| C20 Lifetime | 32 (the kind of 1 and 2) | P10 |
| C21 Wrapper connections that don't forward | 144 + new sibling 6 | P5 |
| C22 `int` size products | 127, 56's `Lstart + Number_line`, `misc_array_function.cc:153` | P10 |
| C23 A NaN no data value | 125 + new sibling 4 | P8 |
| C24 MSPI | 137, 138, 139 | after rifle (P15) |
| C25 `ArrayAd` extents | 34 + new sibling 5 | P5 |
| C26 Division by a sigma of 0 | 159 + sibling 9 | P1 |
| C27 Options accepted and ignored | 67 (the kind of 20) | P9 |
| C28 Build and distribution | 88, 94, 30 | P1 |

### 2.2 Rule 6 per finding

Every finding's sibling search is in the step tables of §6, column "Siblings". The values:

* **done (step)**: the step that found it searched for the pattern (the findings list or record says so);
* **done now**: a grep done for this plan; "none" or what it found;
* **NEW**: a new instance found by reading for this plan; listed in §2.3, not run, not added to the findings
  list;
* **not done**: with the reason.

### 2.3 New instances found by reading for this plan (not run)

| # | Sibling of | Where | What |
|---|---|---|---|
| 1 | 152 | `map_reprojected_image.h` (no `copy_needs_double`) | **new, by reading.** `GeoCal::copy` of a `MapReprojectedImage` of a float image goes through the `int` buffer (`raster_image.cc:283`), so the fractions are lost, as 53 is for `read_double` |
| 2 | 136, 152 | `raster_multifile.h` (no `copy_needs_double`) | **new, by reading.** The same for a multifile of real valued tiles |
| 3 | 118 | `rpc_image.cc:45`, `:163` | **new, by reading.** `RpcImage` with averaging copies `RasterAveraged` into an integer `MemoryRasterImage` (averages truncated; a float image becomes integers); `RpcImage::fit`'s reference image is an integer copy of a `SubRasterImage` (C++ only) |
| 4 | 125 | `quick_mosaic.cc:75` | **new, by reading.** `Res(i, j) == fill_value_` is never true for a NaN fill value, so with a NaN fill no image is copied and the mosaic is all fill. (It also takes the overlap from `MapInfo::intersection`, finding 58) |
| 5 | 34 | `array_ad_nb.cc:107`, `:209` | **new, by reading.** `depth` is bound for the rank 1 and rank 2 `ArrayAd` too (and `cols` for rank 1, `:104`, which is 34): the extent read is past the array's rank |
| 6 | 144 | `raster_averaged.h`, `magnify_bilinear.h` | **new, by reading.** `AveragedImageGroundConnection` and `MagnifyBilinearImageGroundConnection` don't override `has_time` and `pixel_time` (only `ImageGroundConnectionCopy` forwards them, `image_ground_connection.h:818`): over a time based connection both say `has_time` False. A forward needs the line scaled to the raw image |
| 7 | 114 | `rsm_adjustable_parameter_a_nb.cc:29`, `rsm_adjustable_parameter_b_nb.cc:175` | **to check in P0.** `adjustment_with_derivative` is bound directly with `ArrayAd&` and `AutoDerivative&` outputs. These are bound classes, so the C++ may write into the caller's objects (unlike 114's `double&` and `shared_ptr&`); if so it works, with an awkward API |
| 8 | 68 | `rpc_image.cc:445` to `:448` | **new, by reading, minor.** `ceil(number_line() / fgs)` of two `int`s (the `ceil` does nothing) and `sqrt(npoint / max_point)` with an integer quotient: the coarse fit's point limit of 100 can be passed by up to about 2 times |
| 9 | 159 | `geocal_rpc.cc:519` (C++ only), `simultaneous_bundle_adjustment.py:374` | **new, by reading, old.** `Rpc::fit` weights by `1.0 / Line_sigma`; the bundle adjustment's GCP term divides by its sigma. A sigma of 0 gives an infinite weight (or `ZeroDivisionError` for a python float) |

Sweeps done for this plan that found nothing new: `numeric_limits<double>::min()` (only 62); "Right now don't
handle derivatives" (exactly 43's six); `root(..., 0.1)` (only 39's two); `add_observer` inside a `serialize`
(only 98; `Ipi`'s is already load only); `zldel` (14 calls; only 134's four have the swapped arguments);
`lower_bound(...) == begin()` (146's four; `orbit_quaternion_list.cc:67` is right); `== no_data` (only 125, and
sibling 4); `FlushCache` and `GDALClose` (84's three); `SetGeogCS` (only 121); `make_iterator` (only 116);
`% nline_framelet` (only 141); `*ground_location()` unchecked (only 155); the blitz copy of a `transform()` (119's
two); the greedy `(.*)(\d+)` (148's two); python number patterns without a sign (97's function only); `os.remove`
before a copy (153 only); `32768` (70 only); the UTM zone formula (61 only); `Resolution / d` (35 only);
`ground_coordinate(i, j)` with swapped indexes (57 only; `dem_match.cc:76` is right); raw `open` (99's
`memory_map_array.h:61`; `DirChange` closes on error); the classes exported for serialization with no pickle in
their binding (beyond 117: `SubCamera` inherits `Camera`'s; `MemoryMultiBand` was not pickled in 1.28 either).

**The two binding sweeps the F11 record asked for, as scripts** (draft scripts, the form for §9's tool):

* `const&` getters of a value type bound with nanobind's default policy: 149 properties; 72 are strings, vectors
  and optionals (copied by their casters: fine); **20 return a bound value class** (`Time` 7, `AutoDerivative` 3,
  `MapInfo` 3, `RsmPolynomial` 4, `SpiceKernelList` 2, `Geodetic` 1: `KeplerOrbit.epoch`, `TleOrbit.epoch`,
  `PosExportOrbit.file_epoch`, `PosCsephb.min_time`, `AttCsattb.min_time`, `SpiceDem.time`,
  `GlasGfmCamera.focal_length_time`, the `focal_length_with_derivative` and `line_pitch_with_derivative` of
  `QuaternionCamera` and `GlasGfmCamera`, `RasterImage.map_info`, `DemMapInfo.map_info`, `Resampler.map_info`,
  the four `RsmRationalPolynomial` polynomials, `SpiceDem.kernel_list`, `SpicePlanetOrbit.kernel_list`,
  `AircraftOrbitData.position_geodetic`); **about 50 return a `const blitz::Array&`** (`MemoryRasterImageFloat.data`,
  `RsmGrid.line_grid`, the MSPI transform matrices, ...). The script sees only getters declared in the class's
  own header, so virtual getters declared in a base (most cameras) are not in these counts; 112's "about 55" is
  the reader's list. All are 112.
* Functions with a non-const reference argument bound directly: 113, 114, sibling 7, `Rpc.fit`'s `std::set<int>&`
  (F11 "seen", as in 1.28); the rest take a bound object by reference on purpose (`VicarOgr.to_vicar(VicarFile&)`,
  `Rpc.rpc_project(RasterImage&)`, `add_observer`). Nothing else.

## 3. The estimate of what is left (plan §6)

**Findings per step** (session hours as the records give them; machine time apart where stated):

| Step | Findings | Hours | Per hour | Kind |
|---|---|---|---|---|
| F0 | 6 | ~4 | 1.5 | probe with a real factory |
| F1 | 11 | not recorded (~2 days planned) | — | tests under harder conditions |
| F2 | 1 | not recorded | — | static tools: used up for C++ |
| F6 | 2 (and 93, passed over) | not recorded | — | API script |
| F10.1 | 0 | not recorded | — | expected values changed |
| Fix batch reviews, the other session | 10 (21 to 30) | incidental | — | |
| F5 | 5 | 5 (+6 lost) | 1.0 (0.45 with the loss) | oracles, no expected value |
| F4 | 17 | 7 | 2.4 | conformance |
| F3 | 15 | 4 | 3.8 | pattern sweeps, reading |
| F8 | 5 | 3 | 1.7 | programs, python |
| F10 | 1 | 5 (3.5 machine) | 0.2 | do the tests check |
| F7 | 12 | 9 (6 machine) | 1.3 | damaged input, fuzzing |
| F9 | 8 | 6 (4 machine) | 1.3 | system errors, builds |
| F14 T0 to T3 | 0 | ~3 | 0 | third party (it found the VRT case, not a numbered finding) |
| F4b | 1 | 4 | 0.25 | algorithms against truth |
| §8.4 binding probes | 1 | 1 | 1 | trampolines |
| Candidates (two run downs) | 12 | ~1.5 | 8 | items read earlier, run |
| Reruns | 0 | ~1 | 0 | |
| F11 part 1 | 38 | ~2.3 (4 readers ~20 min each, then running again and recording) | ~16 | aimed reading, a program per suspicion |
| F11 part 2 | 17 | ~1 | ~17 | the same, over files F3, F4 and F5 had covered |

**The trend does not fall.** The last steps had the highest yield of the phase. F11's readers found about 55 in
about 3.5 hours, and 17 of those in the files at the top of the risk map, which F3 read and F4 and F5 had covered
by behaviour; part 1's 38 were in files F3 hadn't reached, but whose classes F4 and F5 had run (RSM, raster, GDAL,
CartLab). The machine methods that know the answer (F4, F4b) found what their checks asked; the readers found
what no check asked (a second band, a nonzero start, the last cell, a setter, a default meant for another class).

**Overlap between independent methods (capture and recapture).** The plan meant to have two independent readers
per file in F11; that wasn't done (one reader per set, and part 2's readers had part 1's findings first), so the
best overlap measure is missing. What there is:

* Truth checks (F4, F4b, the F5 oracles, the trap run: about 19 findings of the W/V kind) against reading (F3,
  F11, F8.3, the candidates read and then run: about 60 of the W/V kind). Found by both, independently: **2**
  (60: F3 and F4b; 90: F3's K1 and F4b). Chapman's estimate, (19+1)(60+1)/(2+1) - 1, is **about 400** of this
  kind in all, so about 320 not found.
* F11 part 2 against what was known in its files: it confirmed one earlier finding without being pointed at it
  (66's `Ipi` cache, as 142) while finding 17 new. One recapture in 17 says the same thing: most of what is there
  hasn't been seen.
* 93 was in F6's report and found again by the §8.4 probe (1 in 2): that kind (constructors lost) looks covered.

**How rough.** Very. An overlap of 2 gives a 95% range from about 150 to over 1,000. The two methods don't look
at the same population (the truth checks see interface methods of classes with a factory object; the readers
see the files they were given), which pushes the estimate up; bugs that are easy for every method push it down.
What the numbers support:

* **The W/V kind is far from exhausted: at least as many again as were found, more likely a few hundred**, and
  of the same sort: old, in boundaries and second cases, most of them small in effect, a few large (118, 143, 84
  were found in the last two days). The phase did not reach the point where new methods stop finding things.
* **New-in-2.0 problems are few and in the binding layer**: 10 of 132, found by sweeps over the bindings. The
  scripted sweeps of §9 can close each such pattern, so this kind is the one most nearly done once those run as
  checks.
* The 2.0 against 1.28 comparisons (about 11,000 numbers) found no numeric regression; that part of the
  question ("did the modernization break results") has a good answer. The rest is the old code.
* Reading pays most per hour, aimed by pattern and with a program per suspicion. If more is wanted after Phase
  11, the cheapest next step is more F11-style readers over the files not yet read in full (the 223 binding
  files line by line, the rest of `Mspi/` and `CartLab/`, the python not read), two per file this time, so the
  overlap can be measured.

## 4. Decisions for the maintainer

| # | Decision | Recommendation |
|---|---|---|
| D1 | **Which findings to fix in 2.0 and which to leave recorded** | **Fix every V and ENV finding, all ten new ones, and the I findings whose input comes from outside** (TRE and DES strings, VICAR labels: 77, 79, 91, 92, the TRE parts of 56) or that are already found and are one check each (33, 35, 42, 45, the six confirmed parts of 56, 140, 156's mixed sizes, 160's sizes; plan 1 D6's reasoning). **Leave recorded:** 19 (plan 1 D7), 78 and 81 (archives are trusted input), 73 and 80 (inside the VICAR library: reported, D11), the "by reading" parts of 56 that no one reaches. Decision 5 stands: no more searching for C with I |
| D2 | **One edge convention** (60, 95, 100, 58, 109, 156, 102's K4 and K7, and 122) | **Pixel i covers [i - 0.5, i + 0.5).** A point read or interpolation is valid at every centre, 0 to n - 1 inclusive (60's `interpolate`, 95's last row and column, 100's last centres); an area covers -0.5 to n - 0.5, so the outer half of an edge pixel is inside (100's open half; `MapInfo.intersection` and `map_union` use the outer corners, 58; `Ipi.image_coordinate` and `QuickBirdTimeTable` accept -0.5 to 0, 156, 102). For 95's height between the last centre and the edge: the same handling as before the first centre (one sided), so the two edges agree. 109: a fitted z range is closed at both ends. Written once in `RasterImage`'s and `MapInfo`'s class comments, which the code then follows |
| D2b | 122: NITF corners, written at the outer corners and read as centres | **Write and read them at the centres of the corner pixels**, as GDAL reads `NITF_CORNERLAT`/`LON`; the reading side is right. To check against MIL-STD-2500C's IGEOLO wording before the fix (I am not sure which the standard says); either way both sides use the same one |
| D3 | **Binding policy for `const&` getters** (112) | **Copy for value types**: every getter returning `const T&` of a bound value class (`Time`, `AutoDerivative`, `MapInfo`, the coordinates, `RsmPolynomial`, `SpiceKernelList`) is bound with `nb::rv_policy::copy`, including the three old coordinate cases. **Arrays** returned by `const&` stay views (the release notes promise views, and some are large) but **read only** (numpy `writeable=False`), so `f *= 2` can no longer write past a setter; a view that changes after a later set is then documented. Best done once in the rules library (a default for `const T&` of a registered value class) rather than in 20 to 55 bindings, with §9's sweep as the check |
| D4 | **Fortran order** (115), in `cxx_python_rules` (upstream) | **Fix in cxx-python-skeleton first** (`to_blitz` builds the blitz storage order from the numpy strides, or `to_c_order_const` and `row_major` test the strides themselves, not `isStorageContiguous()`), with its test there, then copy back as in `f05fe07ca`, with a §11.2 row and a §12 push reminder. The geocal test writes `a.T` and `np.asfortranarray(a)` through `RasterImageMultiBand.write` and pickles a camera built from one |
| D5 | **158: an RPC with a pole inside the image** | **Rework the fit grid first (68, 72), then check**: after `fit_all`, evaluate both denominators over the image and height range on a grid finer than the fit's; if either changes sign (or comes within a tolerance of 0), raise with a message that says so. Optionally (the maintainer's call) refit with the denominator limited to first order before raising, which is what RSM practice does for small chips. Not a silent fallback. rifle: compare with MSP's RPC generation if MSP has one (F12 item 1). **2026-11-30: the remedy is a ridge regularized fit (maintainer); experiment, review and proposal in `d5_regularized_fit_experiment.md`; not backported to 1.28; τ = 0.01 px, `error_bias`/`error_random` filled in, optional tolerance (decided)** |
| D6 | **Real valued images** (C1: 52, 53, 118, 136, 152, new siblings 1 to 3, and 51) | **One virtual, "this image holds real values"** (rename `copy_needs_double` or keep it), true in every class whose values aren't integers (the 12 classes of F3's sweep, the memory float images, the multifiles of real tiles, `MapReprojectedImage`, the wrappers forwarding their input's). The base `read_double` then reads through `unchecked_read_double` for those, `copy` copies in double, and the in-memory copies in `IgcMapProjected`, `IgcSimulated`, `RasterAveraged` and `RpcImage` are `MemoryRasterImageFloat` when the source is real (twice the memory of `int` for those: a release note). A C++ conformance test over every `RasterImage` class with a Float32 source checks `read_double` against `interpolate` at whole pixels and `copy` keeps fractions, so a new class can't miss it. **51** (`read` of `UInt32` above 2^31): document that `read` is `int` and `read_double` is for other ranges; don't change `read` |
| D7 | **Contracts that change results.** (a) 47: `Geocentric.latitude` and `height_reference_surface` are geocentric where the interface says geodetic. (b) 38: RPC and RSM `cf_look_vector` points up. (c) 101: `change_to_geodetic360` on a map across 0. (d) 44: `Time.time_unix` and `unix_time` change by the leap seconds | (a) **Make `Geocentric` keep the interface** (geodetic latitude, height above the ellipsoid), with `geocentric_latitude()` and the radius for the old values, and fix 59's callers anyway; 2.0 prefers the correct design. (b) **Point down from the top of the RPC's or RSM's height range**, as every other connection; `Dem.intersect` and `IgcRayCaster` then work. (c) **Raise** for a map that crosses 0 (it can't be one contiguous range in 0 to 360), rather than move half of it. (d) **Fix** (leap second aware), with the size of the change in the release note |
| D8 | **43: six orbits drop derivatives** | **The two wrappers (`OrbitTimeShift`, `OrbitScCoorOffset`) pass the derivatives of the orbit they wrap through; the four SPICE and TLE orbits get the time derivative from their velocity** (position gradient = velocity × the time's gradient), which is exact to first order and is what a jacobian needs. Raising instead, as `SpotOrbit` does, would break bundle adjustments that use them |
| D9 | **Other ambiguous contracts**: 154 (`WithParameterShare`'s mask), 137 (`GroundMspiOrbit`'s angles), 100's outer half pixel and 95's last centre (in D2), 122 (D2b) | 154: **read the objects' masks live, as `WithParameterNested` does**, and let the shared object's mask setter set the objects'. 137: **after rifle** (real MSPI configurations say which reading they were written for); until then document the code's zenith angle |
| D10 | **Outside input and archives** | Fix 77, 79, 91, 92 and the TRE parts of 56 (P12). Archives: 78 and 81 recorded; **take 76** (a lost closing tag ends the process: check the end of the stream before constructing the archive, cheap, and a cut copy can produce it) |
| D11 | **Third party and test code** | 73 and 80: **report to the VICAR RTL's maintainers**; geocal doesn't work around them. 86: **geocal refuses a NaN state from `spkezr`** (a check, cheap). 11b: the plugin's `atof` in the plugin's repository. The 1.x conda recipe gets `vicar-gdalplugin >= 1.14` (findings §4). 161: fix the test code (a `try` in each test thread body, no kernel reload in a destructor) |
| D12 | **Items seen and not chased**: about 45 in the F11 records ("Seen, not chased"), F5's three questions (`RsmGrid.clone()`, `rpc` on a read only `GdalRasterImage`, an `IbisFile` pickled before a flush), F10.3's "RasterGM" MSP refusal, candidates K15, K17, K27 | **Put the F11 items in the candidates table as K30 onward and run them in P0** (about a day, as the first run down took), so each lands in its group's step as a finding or closed. F5's questions: the maintainer answers (my suggestion: `RsmGrid.clone()` copies like `RsmRationalPolynomial`; `rpc` on a read only image raises; an unflushed `IbisFile` flushes before it pickles). K15, K17, the RasterGM question: rifle |
| D13 | **Backport batch 8 to `maintain_1.28`** | **The fixes of old findings that are C++ or python logic** (§8), not the binding fixes (1.28 is SWIG), not the 2.0 regressions, and not the contract changes of D7 (a), (b), (c) and D2b in 1.28 (fix their callers there: 59). D7 (d) (`time_unix`) and D6's in-memory copies change numbers silently: recommend them for 1.28 too, as wrong results, with a line in 1.28's notes; the maintainer's call |
| D14 | **How Phase 11 is batched** | **One batch per step (P1 to P14)**, each reviewed by the finder before the next, as fix plan 1 was; P0 first and alone. Rifle's findings (P15) are a batch of their own when they come |

## 5. Intended behavior changes (for `RELEASE_NOTES_2.0.md`)

Under "Phase 10's second fix batch" (or one entry per step), as plan 1 did:

* **Bindings (P1):** properties returning a value object (`Time`, `MapInfo`, `AutoDerivative`, coordinates,
  RSM polynomials) return a copy; array properties returned by `const` reference are read only views (D3).
  `MapInfo.coordinate_to_index(x, y)` with arrays returns the two index arrays; `RsmBase.initial_guess` and
  `RsmAdjustableParameter*.adjustment` return their results. `WithParameterNested` and `WithParameterShare` pickle.
  A python subclass of `OrbitCorrection` can pass its orbit to `super().__init__`. A tie point sigma of 0 or less
  raises. A child process made by `fork` keeps working with a long `SPICEDATA`. Fortran order and transposed numpy
  arrays are read in the right order (D4).
* **Real values (P2, D6):** `read_double` and `copy` of every real valued image keep the fractions (through
  `read_all_bands`, `RasterSubSample`, `MapReprojectedImage`, the memory images, the multifile DEMs);
  `IgcMapProjected`, `IgcSimulated`, `AveragedImageGroundConnection(..., True)` and `RpcImage` keep a real image
  in double (more memory) and no longer truncate averages.
* **Edges (P4, D2):** the convention of D2, and with it: `interpolate` accepts the last pixel centre; the map
  projection classes fill the edge pixels; `DemMapInfo` slope and aspect are right at the last row and column and
  the aspect goes through north; `GroundMaskImage` masks the border; `MapInfo.intersection` and `map_union` are
  right for maps of another pixel size; NITF corners (D2b). `MagnifyBilinear` and `MagnifyReplicate` no longer
  change the map of their input, and `MagnifyReplicate`'s map moves by (m-1)/(2m²) of a raw pixel.
  `to_utm` at longitude 180 is zone 60; nearest neighbour `PosCsephb`/`AttCsattb` take the nearest sample;
  `change_to_geodetic360` raises for a map across 0 (D7c); `DatumGeoid96` is continuous at the date line and
  answers at the poles; `GdalRasterImage.overview(n)` has the overview's map and RPC; `mars_fix_projection`
  works south of the equator.
* **Geometry (P5):** the jacobians of `CameraRadialDistortion` include the distortion (about 2% change at the
  detector edge); `ArgusCamera.frame_coordinate` uses the principal point; RPC and RSM `cf_look_vector` point down
  (D7b); `Rpc` and `Rsm` `ground_coordinate` round trip to 0.01 pixel; the default `image_coordinate_jac_cf` is a
  central difference; the six orbits of 43 give derivatives (D8); `Time.time_unix` and `unix_time` are documented as PGS plus a
  fixed offset, not POSIX time (no change in value; D7d as decided in §14); the comments on latitude and height in `GroundCoordinate` say each class returns its own (D7a, as decided in §14);
  `IgcArray.image_coordinate_jac_parm` has a column per parameter of the collection; `DemMapInfo.height_range` is
  right; `IpiImageGroundConnection`'s fast look vectors, and its collinearity residual includes refraction and
  aberration (bundle adjustments with refraction change by up to a pixel); wrapper connections report the size
  and time of what they wrap; `KeplerOrbit` at its epoch; `SpiceHelper::parse_time` fractions; `WithParameterShare`
  masks (D9).
* **State (P6):** setters notify (`KeplerOrbit`, `OrbitOffsetCorrection`, `SensrbCamera`, ...); wrapping orbits
  and cameras follow the inner object; caches (`OrbitListCache`, `CalcRaster`, `Ipi`) follow changes; a DEM set on
  an averaged or magnified connection survives pickling; saving no longer slows later updates.
* **RSM and RPC (P7):** `generate_rpc` samples the whole image and height range and raises for an RPC with a pole
  in it (D5); a single section `RsmGrid` read from a TRE is usable; `RsmGrid.tre_string` refuses a value its field
  can't hold (or widens the digits); FULLR/FULLC and the ground domain; grid fits are right at the image edge; z
  ranges are closed; section fits use only the section; `RsmDirectCovarianceA.add_image` is in python.
* **Files (P8):** a planetocentric map is written to GDAL files; a NaN no data value is recognized; VICAR lite reads
  pixel-is-point maps and RPC error terms; VICAR map labels round trip; an RSM label of the other kind is deleted;
  `VicarLiteFile` refuses files it can't read, so the library fallback is taken; MSPI configuration read errors
  raise; **a write error through GDAL raises** (84; programs that ended with status 0 and a damaged file now
  fail); an RPC that a driver can't keep raises.
* **Python and programs (P9):** the GLAS/GFM ids survive pickling; `shelve_image --multi-band` with a GDAL file;
  the options of 67; `GaussianStretch` maximum; `VicarImageGroundConnection` band ranges; `vicar_update_glas` in
  place.
* **Crashes and errors (P10 to P13):** each crash listed in those steps raises a python exception instead, and the
  errors of P11 name the file or the cause.

## 6. The steps

Order: P0; then P1 (the regressions); then the W/V steps (P2 to P9); then C/V (P10); then the rest (P11 to P14);
rifle's (P15); the end (P16 to P18). Within a step, a finding's test from P0 is turned from `xfail` to pass in the
same commit as its fix.

Columns: **Class** effect/input; **Siblings** rule 6 (§2.2); **1.28** whether the fix goes to backport batch 8
(§8).

### P0. Baseline

1. **Each finding's program becomes a strict `xfail` test**: `python/tests/unit/bug_hunt_fix2_test.py` (and C++
   test cases beside the class's tests for 161 and the C++ only parts), each checked to fail for its own reason,
   from `script/bug_hunt/findings/` and `script/bug_hunt/candidates/`. Crashes (C) run in a subprocess, so the
   `xfail` doesn't take pytest down (the `review_pass2` tests' form). The environment findings: 84 and 83 with a
   file size limit (`resource.setrlimit`, `full_disk.py`'s method), 85 and 86 with `strace -e inject` (skipped
   without `strace`), 87 and 150 with `fork`. Rifle only (71, 139, 157) skip without their data.
2. **Sibling 7 of §2.3 run** (does `adjustment_with_derivative` write into the caller's objects?).
3. **D12's candidates K30 onward run** by the finder; each confirmed one joins its group's step.
4. A known-good baseline: `check_all.sh --clean`, `installcheck` in pixi, asan and clang, `compare_pytest`'s
   reference, the typed probe in the sanitizer build, `api_dump.py`.

### P1. New in 2.0 (early, own batch)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 112 | `const&` getters alias the member | W/V | done now, by script (§2.3) | D3 | no (binding) |
| 113 | `coordinate_to_index` with arrays returns `None` | W/V | done now, by script: 113, 114, sibling 7 only | lambda returning the arrays; refuse a wrong size | no |
| 114 | `initial_guess`, `adjustment` lose their results | A/V | as 113 | lambdas returning tuples | no |
| 117 | `WithParameterNested`/`Share` don't pickle | A/V | done (F11 factory sweep; and now exported against pickled: nothing more) | `pickle_serialization` | no |
| 93 | `OrbitCorrection(orb)` not bound | A/V | done (F6 read again: the only one) | bind the constructor for the trampoline | no |
| 159 | sigma 0 gives inf | E/I | done now: sibling 9 (old) | raise for sigma <= 0 in `TiePoint` and its residual; the siblings likewise | the siblings: yes |
| 87 | forked child and the long `SPICEDATA` link | E/ENV | done (F9 read `spice_helper.cc`) | a child whose creator's link is gone makes its own | no |
| 88 | tests don't compile without HDF5 | build | done (each `--without` build) | include `calc_raster.h` | no |
| 94 | `make dist` can't be built | build | done (the 168 files listed) | the `.am` lists; a dist build in `check_all.sh --clean` (§9) | no |
| 30 (rest) | docstrings lost after `namespace {` in five RSM files | A | done (batch 2c reruns) | move the anonymous namespace below the documented function, or doxygen's input | no |

### P2. Real values read as integers (W/V, D6)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 52 | `read_all_bands` float bands: `read_double` truncated | W/V | done F3 (12 classes) | D6 | yes |
| 53 | `RasterSubSample`, `MapReprojectedImage` `read_double` | W/V | done F3 | D6 | yes |
| 118 | `IgcMapProjected`, `IgcSimulated`, `RasterAveraged`: integer in-memory copy | W/V | done now: **NEW** sibling 3 (`RpcImage`) | D6 | yes |
| 136 | multifile DEMs read integers | W/V | F11 (`RasterMultifile::read_double`); now **NEW** sibling 2 | `read_double`; D6 | yes |
| 152 | `MemoryRasterImageFloat` copy truncates | W/V | done now: **NEW** siblings 1, 2; `MemoryRasterImageRef` in the finding | D6 | yes |
| 51 | `UInt32` `read` wraps | W/V | done F4 (every driver) | D6: document | yes (doc) |

### P3. Fortran order (W/V, D4, upstream)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 115 | Fortran order arrays taken for C order | W,L/V | done F11 (10 functions) | D4 | no (SWIG typemaps differ; recorded for 1.28) |

### P4. Edges and pixel conventions (W/V, D2)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 60 | `interpolate` refuses the last centre; resamplers drop edges | W/V | done (5 resamplers in the finding) | D2 | yes |
| 95 | `DemMapInfo` gradient at the last row and column | W/V | done (candidates record: 5 places) | D2 | yes |
| 100 | `GroundMaskImage` border | W/V | done (+ `region_masked`, F11) | D2 | yes |
| 96 | `slope_and_aspect` aspect through south | W/V | not done (other angle interpolations; cheap: `atan2` results averaged) | interpolate the vector, not the angle | yes |
| 58 | `intersection`, `map_union` half pixel | W/V | done now: `map_info.cc:235`, `:264` only; `QuickMosaic` is a caller | outer corners | yes |
| 119 | `Magnify*` change the input's map; `MagnifyReplicate` corner | W/V | done now: the two | `transform().copy()`; the corner | yes (1.28's `MagnifyBilinear` offset differs: port with care) |
| 156 | `Ipi.image_coordinate` half pixel | W/V | done (the extended form is right) | D2 | yes |
| 122 | NITF corners written at outer corners, read as centres | W/V (small) | not needed (one writer, one reader) | D2b | no (convention) |
| 90 | `CcorrMatcher` searches one pixel short; truncates the reference location | W/V | done F4b (every matcher against truth) | the last offset; match at the fractional location (or report its offset) | yes |
| 123 | `RayCasterResampler` with `Start_sample` not 0 reads the wrong samples | W/V | by reading in F11: the `int` `final_rad_step` also lacks the range check of the double one | add the start sample; the range check | yes |
| 102 | K4 (`QuickBirdTimeTable` edges), K7 (resampler at an exact half pixel) | E,W/V | done (candidates) | D2 | yes |
| 61 | `to_utm(180)` zone 0 | W/V | done now: one formula | clamp to 60 | yes |
| 63 | nearest neighbour takes the sample before | W/V | done now: `orbit_des.cc:188`, `:236` only | round | yes |
| 101 | `change_to_geodetic360` across 0 | W/V | not done (cheap: `change_to_geodetic` the other way; K25 found the other boundaries right) | D7c | yes |
| 48, 133 | `DatumGeoid96`: step at the date line; raises at the poles | W,E/V | done (56's `DidDatum` by reading) | wrap the sample, clamp the line; `DidDatum` likewise | yes |
| 120 | `overview(n)` has the full resolution map and RPC | W/V | not done (other objects made from a dataset with a band's size: `GdalMultiBand` to check) | scale map and RPC | yes |

### P5. Geometry and derivatives (W/V)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 36 | `CameraRadialDistortion` derivatives drop the distortion | W/V | done F4 (13 cameras) | carry `dr_over_r`'s gradient | yes |
| 37 | `ArgusCamera.frame_coordinate` ignores the principal point | W/V | done F4 | use it | yes |
| 38 | RPC/RSM look vector points up | E/V | done F4 (12 connections) | D7b | no (direction change) |
| 39 | `root(..., 0.1)` where 0.01 is stated | W/V | done now: the two | 0.01 | yes |
| 40 | rolling shutter: bracket at the end; 0.2 pixel | E,W/V | done F4 | inclusive bracket; tolerance in pixels | yes |
| 41 | default `jac_cf`: one sided 0.1 m | W/V | done F4 (users listed); RSM's own 10 m one sided step (F11 "seen") | central difference, larger step | yes |
| 43 | six orbits drop derivatives | W/V | done now: exactly six | D8 | yes |
| 44 | `time_unix`, `unix_time` leap seconds | W/V | done F4 | D7d | D13 |
| 46 | `pow(x, 0)` gradient NaN at 0 | W/V | partial (F4 checked operators with full gradients; 151 found later) | special case | yes |
| 47, 59 | `Geocentric.latitude` geocentric | W/V | done F3 (callers; `enu_to_cf`, `SpiceDem` by reading) | D7a | callers only |
| 49 | `OffsetImageGroundConnection.parameter_with_derivative` size | E/V | done F4 (75 classes) | size from its own gradient | yes |
| 50 | `IgcArray.image_coordinate_jac_parm` columns | W/V | done F4 | place the columns | yes |
| 57 | `height_range` swaps x and y | W/V | done now: none other | swap | yes |
| 62 | `numeric_limits::min()` as lowest | W/V | done now: one | `lowest()` | yes |
| 141 | `cf_look_vector_arr` framelet line | W/V | done now: one `% nline_framelet` | use the frame coordinate | yes |
| 143 | Ipi collinearity residual without refraction | W/V | by reading: `IgcRollingShutter` stores `refraction_` and doesn't use it | apply as `image_coordinate` does | yes |
| 144 | wrappers don't forward sizes and time | W,A/V | done now: **NEW** sibling 6 | forward (scaled for averaging) | yes |
| 145 | `KeplerOrbit` 0/0 at the epoch | W/V | not done (cheap: other `/ sin(` in `orbit.cc`) | the singularity free form | yes |
| 149 | `parse_time` takes the first ".ddd" | W/V | not done (other hand parsers of time strings) | fraction only after the seconds field | yes |
| 154 | `WithParameterShare` mask copied once | W/V | n/a | D9 | yes, after D9 |
| 34 | `ArrayAd_double_1.cols` garbage | W/V | done now: **NEW** sibling 5 | bind only the extents of the rank | no (binding) |

### P6. Stale state (W/V)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 31 | DEM set on averaged/magnified connection lost by pickling | W/V | done F5 (the only two) | save `dem_` | yes |
| 64 | `OrbitListCache` never observes | W/V | done F3 | `add_observer`, pass the change on | yes |
| 65 | `KeplerOrbit` setters don't notify (+ others by reading) | W/V | done F3 | `notify_update` in each | yes |
| 66 | wrapping orbits and `SubCamera` don't observe (the `Ipi` part is 142) | W/V | done F3 | observe; re-observe on replacement | yes |
| 142 | `Ipi` camera replaced: cache and observer stale | W/V | duplicate of 66's `Ipi` part | re-observe in the `Ipi` setters; key the cache on band | yes |
| 98 | an observer added on every save | L/V | done now: none other (`Ipi`'s is load only) | on load only | yes |
| 124 | `CalcRaster` pixel reads stale | W/V | done F11 | observe, or drop the tile cache when an input changes | yes |
| 126 | `GdalMultiBand.set_map_info`/`set_rpc` don't reach the bands | W/V | not done (cheap) | push to the bands | yes |
| 128 | `CartLabMultifile` keeps the old lookup | W/V | not done (`VicarCartLabMultifile` is a subclass) | empty and reset | yes |
| 131 | `IbisFile.set_column_type` | E,L/V | — | update `col_type`; the flush keeps `U_FORMAT` | yes |

### P7. RSM and RPC (W/V, and 103 C/V)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 68, 72, 158 | `generate_rpc` grid; pole inside the image | W/V | done now: **NEW** sibling 8 (minor) | the grid; D5 | yes |
| 103 | `Rsm` planet `SimpleDem` segfault | C/V | done now: the only such cast | `pdem` | yes |
| 104 | single section `RsmGrid` from TRE: range 0 | W,E/V | read by F11 (RP, multi section right) | set from the TRE's domain | yes |
| 105 | `RsmGrid.tre_string` `int` overflow | W/V | read by F11 (the RSM files in full) | refuse, or widen | yes |
| 106 | multi section truncates the section size | W/V | F11 | real arithmetic | yes |
| 107 | `fill_in_ground_domain_vertex` slips | W/V | F11 | the three lines | yes |
| 108 | grid fit wrong at the image edge | W/V | F11 | call the grid's `extrapolate_*` in `fit` | yes |
| 109 | z range ends refused | E,W/V | F11 | D2 (closed range) | yes |
| 110 | section fit keeps outside points | W/V | F11 | the range test of `generate_data` | yes |
| 111 | `RsmDirectCovarianceA`: `add_image` unbound; TRE ignores NPART | L,A/V | F11 | bind; write what NPART says | the C++ part |
| 140 (second half) | `RsmAdjustableParameterB` powers, no parameters | C/I | 56 | size checks | yes |

rifle (F12 item 1) checks 104, 105, 107, 109, 110 and 158 against MSP; its results may change these rows.

### P8. Files and readers (W/V, E/V, and the environment ones)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 129 | `VicarLiteFile`: pixel-is-point; RPC error terms | W/V | done F11 (`f161`, three readers) | honour `GTRASTERTYPEGEOKEY`; read the terms | yes |
| 130 | VICAR map labels past 180; old tags kept | W,E/V | not done (other `MapInfo::subset` callers that need `latitude_range_correct`) | apply it in `subset`; delete the other kind's tags | yes |
| 134 | `zldel` arguments swapped | W/V | done now: 14 calls, the four named | swap | yes |
| 135 | lite opens files it can't read | E/V | — | refuse in the constructor | yes |
| 121 | planetocentric map lost (flattening for inverse) | L/V | done now: one call | `inverse_flattening` | yes |
| 125 | NaN no data never recognized | W,E/V | done now: **NEW** sibling 4 (`QuickMosaic`) | `isnan` when the no data value is NaN | yes |
| 84 | GDAL write errors silent | L/ENV | done now: the three calls | check `FlushCache`, `GDALClose`, `CPLGetLastErrorType` after writes; raise | yes |
| 85 | MSPI configuration read error gives zeros | W/ENV | partial (82 names the readers with bare stream errors) | check `bad()`; require the keys | yes |
| 89 | RPC lost with PAM off | L/ENV | the read only case is D12's question | raise when the driver can't keep it | yes |
| 99 | `MemoryMapArray` leaks its descriptor | L/I | done now: the only raw `open` | close on throw | yes |

### P9. Python and programs (W/V, E/V)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 54 | GLAS/GFM ids as python attributes | E/V | done F3 (40 places) | pass the ids explicitly, or a C++ member | yes |
| 55 | `shelve_image --multi-band` with GDAL | E/V | done (the `pickle=False` list) | serialize `GdalMultiBand` | yes |
| 67 | options accepted and ignored | W,E/V | done F8 (42 programs) | each | yes |
| 70 | `GaussianStretch` 32768 | W/V | done now: one | 32767 | yes |
| 97 | `mars_fix_projection` south | W/V | done now: the one function | `-?` in the patterns | yes |
| 148 | greedy band range pattern | W,E/V | done now: the two | non greedy | yes |
| 153 | `vicar_update_glas(f, f)` deletes the file | L/V | done now: one | skip the copy when the names are the same | yes |
| 69 | `IbisFile` column out of range | C/I (valid python) | done now: `IbisFile.__getitem__` (`ibis_file_extension.py:77`) to check with it | `IndexError` | yes |

### P10. Crashes on valid input (C/V)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 32 | `MemoryMultiBand` band after the parent is gone | W,C/V | done (fix batch 1's reference member sweep; the `drop_root` probe) | the bands share the buffer, as `read_all_bands` does | yes |
| 74, 75, 83 | VICAR: a refused write rewritten in the destructor; lite write on a read only map; close repeated | C/V, C/ENV | done now: `~VicarTiledFile` flushes (`vicar_tiled_file.h:43`, 74's path), `~IbisFile` (83); `GdalRasterImage` catches | clear the dirty mark on failure; check access; mark closed after a failed close | yes |
| 116 | `TiePointCollection` appended while iterated | C/V | done now: the only `make_iterator` | `extend` iterates a snapshot; the iterator checks the size | the python part |
| 127 | `int` products for buffer sizes | C/V | done F3/F5: `misc_array_function.cc:153`, 56's sums | `size_t` before the product | yes |
| 151 | `atan2` with one constant operand | C/V | partial (C16) | handle a size 0 gradient | yes |
| 155 | `TiePoint.ic_pred` with no ground location | C/V | done now: the one unchecked use | raise | yes |

### P11. Errors, leaks and the rest on valid input (E, L, A)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 82 | bare `iostream error` from four readers; `IkonosReflectance` | E/I | done F7 | name the file and the field | yes |
| 86 | SPICE read error gives NaN | W/ENV | — | D11: refuse a NaN state | yes |
| 150 | a failed kernel breaks forked children | E/V | — | add to the list only after `furnsh_c` succeeds | yes |
| 132 | `AirMspiOrbit` last interval | E/V | done now: only this class | allow it | yes |
| 146 | `OrbitOffsetCorrection` first and last point | E/V | done now: its four sites | `[first, last]` both inclusive as documented | yes |
| 147 | `OrbitDes.convert_to_cf` with attitude past the positions | E/V | — | evaluate within the orbit's range | yes |
| 160 | `k_distort` sizes; `Ipi.image_coordinate_extended` unbound | E,A/V,I | — | check in the constructor (1 and 2 padded); bind | the C++ part |
| 102 | K8 (`OrbitQuaternionList` of one point), K10, K11 (`RpcImage::fit` writes into the current directory) | E,L | done (candidates) | check; temporary directory | yes |
| 156 | `OgrWrapper` takes any "mars" GEOGCS for Mars | A/V | — | match the datum, not the name | yes |
| 133 | (in P4) | | | | |

### P12. Invalid input from outside (D10)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 91 | DES interpolation type unchecked | W/I | done F7 (fuzzed every TRE and DES reader) | check; rerun the DES fuzz targets after (F7 couldn't get past it) | yes |
| 92 | RSM TRE numbers to `int` | C/I | done F7 (siblings of 23, 26, 29) | check | yes |
| 79 | VICAR `RECSIZE` against `NS` | C/I | — | compare on open | yes |
| 77 | GeoTIFF tags in a VICAR label parsed unchecked | W/I | done now: the other `istringstream`s in `vicar_lite_file.cc` (`:439` to `:533`) are the same function family: check each | `parse_double` as `VicarFile` does | yes |
| 56 (TRE parts) | `rsm_adjustable_parameter_b.cc:126`, `:133`, `:148`; `rsm_indirect_covariance_b.cc:367` | C/I | in 56 | check | yes |
| 76 | XML archive without its closing tag | C/I | archives | D10: check the stream end first | yes |

### P13. Invalid input, the cheap checks (D1)

| # | What | Class | Siblings | Fix | 1.28 |
|---|---|---|---|---|---|
| 33 | `area_any_masked` with no lines | C/I | done F5 | check | yes |
| 35 | `Dem.intersect` resolution 0 hangs | C/I | done now: one | require > 0 | yes |
| 42 | `SpiceKeplerOrbit` range unchecked | E/I | done F4 | check | yes |
| 45 | `SubRasterImage`, `VicarLiteRasterImage` reads unchecked | W/I | done F4 (36 classes) | check | yes |
| 56 | the six confirmed sizes and shapes | C,W/I | it is a sweep | check | yes |
| 140 (first half) | percentile 100 | E/V | — | accept 100 | yes |
| 156 | `AutoDerivative` of mixed sizes; `ArrayAd_double_1(3, 4, 2)` | W/I | C16 | check sizes; bind the rank's constructor | C++ part |

Recorded, no step: 19, 78, 81 (and the "by reading" parts of 56 nobody reaches).

### P14. Third party and test code (D11)

161 (test code: `try` in thread bodies, no reload in `struct Reset` destructors); 86's guard is in P11; 73 and 80
reported to the VICAR RTL; 11b to the plugin; the 1.x recipe's plugin pin. 161 is 2.0 test code: no backport.

### P15. After rifle

137, 138, 139 (MSPI), 71 and 157 (ISIS subsets and kernels), K15, K17, and rifle's own findings (201 onward),
with the rows above that rifle's MSP comparison changes. Planned when `bug_hunt_findings_rifle.md` comes back.
**137 decided 2026-12-01 (maintainer): the code is right** (a zenith angle; the azimuth convention is MSPI's own):
fix the header's "elevation" and the documentation, and make the unit test compare signed values so the convention
is pinned. **Done on frenchpeas before rifle (maintainer, 2026-12-01: do what can be done without rifle):** 71, 157
and 138/139/137 from the code and rifle's December numbers, with stand-in tests; rifle checks them on real data. K15 and K17 also done here (`2952647fc`). Left for after rifle: rifle's
new findings, if any, and the rows its checks change.

### P16. End checks

As plan 1's C7: `check_all.sh --clean` over the six builds; `installcheck` in pixi, asan and clang;
`compare_pytest` against P0's reference (every change named in §5); `make mypy`. The finder reruns every finding
program (each gives the right answer or a python error), the typed probe in the sanitizer build (plain and with
`BH_DROP_ROOT=1`), `cxx_suites.sh fptrap` (suites that stop trapping are named: 145's `KeplerOrbit`, 46), the
conformance and oracle runs (`conform_drv.py`, `oracle_drv.py`, and the 1.28 comparison, whose differences must
all be §5's), `api_dump.py`/`api_compare.py` (only P1's and P5's binding changes), §9's new sweeps (empty or every
line accepted), `expected_changes.py` over the batches, the DES fuzz targets after 91, `fault.py` on the GDAL and
VICAR suites after 83 and 84, and a rifle run.

### P17. Backport batch 8 (D13, §8)

With the tests, built with gcc 15.2 and gcc 11.2 as before.

### P18. Records

`RELEASE_NOTES_2.0.md` (§5); §11.2 and §12 rows for D3 and D4 (upstream); the log; the plan's status; §9's tools
added where decided.

## 7. Final table of checks

| Findings | Check after the fix |
|---|---|
| 112 | `t0 = orb.epoch; orb.epoch = t0 + 10; orb.epoch - t0 == 10`; `f = cam.focal_length_with_derivative; cam.focal_length = 200` leaves `f`; `f *= 2` raises or doesn't touch the camera; §9's getter sweep reports no value class with the default policy |
| 113, 114 | the results come back; a wrong sized output raises; §9's reference argument sweep is empty |
| 117, 93 | pickle round trip; a python `OrbitCorrection` subclass corrects its orbit |
| 159 | sigma 0 raises `ValueError`/`RuntimeError` naming the tie point |
| 87, 150 | a forked child after the parent exits loads the kernels; a failed kernel in the parent doesn't stop the child |
| 88, 94 | `without_builds.sh nohdf5` and `dist` build and pass `make check` |
| 52, 53, 118, 136, 152, siblings 1 to 3 | a Float32 image through every route (`read_double`, `copy`, `save`, the in-memory copies, the multifile DEMs) keeps 1.75, -2.5, 0.25; the new C++ conformance test over every `RasterImage` class |
| 115 | `a.T` and `np.asfortranarray(a)` write and pickle as `a`; the skeleton's test passes |
| 60, 95, 100, 58, 156, 102, 109 | the D2 convention test per class: last centre accepted, outer half pixel inside, the two edges symmetric; `MapReprojectedImage(m, m.map_info)` returns `m` with no zero column |
| 90, 123 | `match_truth.py`: a move of 14 pixels after the guess is found, a reference location of 100.7 gives the right match; `ray_caster_project` against `RayCasterResampler` with a start sample of 100 |
| 119, 122, 129, 130 | the input map unchanged; NITF corners round trip; the three VICAR readers agree on `f161`/`f162`'s files |
| 36, 37, 41, 43, 46, 50, 141, 143 | F4's derivative and round trip checks pass for every class (`conform_drv.py`; `conform_accepted.tsv` loses those rows) |
| 38, 39, 40 | `Dem.intersect` and `IgcRayCaster` work on RPC and RSM connections; round trips to 0.01 pixel |
| 44, 47, 59 | `time_unix(1709251200)` is 2024-03-01T00:00:00Z; `Geocentric(...).latitude` equals the `Geodetic`'s; `Rpc.image_coordinate` of a `Geocentric` point equals the `Geodetic`'s |
| 31, 64, 65, 66, 98, 124, 126, 128, 131, 142 | F5's set oracle: the object set later, its pickled copy and a fresh object agree; one update after 1,000 saves takes as long as before |
| 68, 72, 158 | the generated RPC's grid reaches the last line and the top height; the pole cases raise (or refit, D5) |
| 103 to 111 | each program gives the right number; rifle's MSP comparison agrees |
| 84, 83, 85, 86 | `fault.py` on the GDAL and VICAR suites: an exception for every injected write error, no crash; `full_disk.py`: every writer raises |
| 125, sibling 4 | a NaN no data DEM and a NaN fill mosaic |
| 54, 55, 67, 70, 97, 148, 153 | each program's case right |
| 32, 74, 75, 116, 127, 151, 155, 69 | each raises or works, in the sanitizer build too |
| 91, 92, 79, 77, 76 | each raises; the DES fuzz targets run past the old check with no new report |
| 33, 35, 42, 45, 56, 140, 156, 160 | each raises a python exception (the sanitizer build too) |
| 161 | `cxx_suites.sh` fault runs: no `terminate` |
| All | P16's list; mypy clean; `compare_pytest` changes all in §5; rifle |

## 8. The backport batch for `maintain_1.28` (batch 8)

**Goes to 1.28** (old findings, C++ or python logic; built with gcc 15.2 and 11.2): P2 (D6's flag, done the 1.28
way; 51's note), P4 (60, 95, 96, 100, 58, 119 with care, 156, 90, 123, 102, 61, 63, 101 only if D7c's raise is wanted
there, 48, 133, 120), P5 (36, 37, 39, 40, 41, 43, 46, 49, 50, 57, 62, 141, 143, 144, 145, 149, 154 after D9; 59's
callers), P6 (all), P7 (all but 111's binding), P8 (all), P9 (all), P10 (32, 74, 75, 83, 127, 151, 155; 116's
python `extend`), P11 (all but 160's binding), P12 (all), P13 (C++ parts), and 159's two old siblings. 44 and D6's
in-memory copies by D13.

**Doesn't go:**

| Findings | Why |
|---|---|
| 87, 88, 93, 94, 112, 113, 114, 117, 159, 30 | new in 2.0 |
| 34, 111 (binding), 115, 116 (iterator), 156 (`ArrayAd` constructor), 160 (binding), 112's three old coordinate cases | binding fixes: 1.28 is SWIG; 115's SWIG typemaps would need a fix of their own (recorded for 1.28) |
| 38, 47 (the class change), 122 (D2b) | contract changes (D7, D2b); 1.28 gets 59's callers fixed |
| 161 | 2.0 test code |
| 19, 73, 78, 80, 81 | recorded, or another library's |

## 9. The phase's tools: keep as regular checks, or one time (F13 item 5)

Adding them is fix work (P18), the maintainer deciding which.

| Tool | Keep? | Where |
|---|---|---|
| **New: binding sweeps** (the two scripts of §2.3, made one `script/check_binding_sweeps.py`): `const&` getters of a bound value class with the default policy; bindings with a non-const reference argument of a cast type; classes exported for serialization with no pickle in their binding or a python base; `RasterImage` classes that are real valued without the D6 flag | **keep** | `check_all.sh` beside `check_binding_names.py`, with a file of accepted lines |
| `check_binding_names.py` (a name bound twice) | keep | `check_all.sh` (copied from the skeleton) |
| `api_dump.py`, `api_compare.py` | keep, with a file of accepted lines so a rerun shows only what is new | `check_all.sh` report, and after every binding change |
| `typed_drv.py` (typed probe), plain and sanitizer, `BH_DROP_ROOT=1` | keep | at milestones (an hour) |
| `conform_drv.py` / `conform_one.py` (F4) and `conform_files.py` | keep: move the checks into the test suite (a pytest per interface over the factory), `conform_accepted.tsv` with them | `installcheck` (1.5 minutes with 11 processes) |
| `oracle_drv.py` (F5: copy, set, twice, another process, 1.28) | keep the copy and set oracles as tests; the 1.28 comparison at milestones while 1.28 is maintained | test suite / milestone |
| `match_truth.py`, `resample_truth.py`, `sba_truth.py`, `feature_truth.py` (F4b) | keep, small versions as tests (they are the first tests of these classes that know the answer) | test suite |
| `trampoline_probe.py` | keep as a test | test suite |
| `serialize_members.py` | keep (cheap) | `check_all.sh` report |
| `expected_changes.py` | keep | each fix batch's review |
| `tier_a.py`, `env_char.py`, `env_compare.sh` (F14) | keep: `third_party_testing_plan.md` T7's procedure; tier A small in `make check`, large in its own target | env updates |
| `bin_usage.py`, `bin_help.py` | keep as tests (usage text against code; `--help` of every program) | test suite |
| `without_builds.sh` (each `--without`, `make dist`) | keep | `check_all.sh --clean` (catches 88 and 94's kind) |
| fuzz harness (`fuzz_*`) for TRE, DES, VICAR labels, time strings | keep for outside input; the archive targets were one time | after changes to those parsers |
| `cxx_suites.sh` (traps, valgrind, random order) | traps at milestones; valgrind at releases (hours) | milestones |
| `fault.py`, `full_disk.py` | keep the script; run at releases and after I/O changes | releases |
| `tests_check.py`, `mutate.py`, `pymutate.py` | occasional reports (before a review) | — |
| `damage.py` | one time for archives (trusted); keep for outside formats | — |
| `known_bugs.tsv`, `risk_map.py` | one time; rerun the risk map before the next review | — |
| `large_file.py`, `runout.py`, `env_probe.py`, `extra_warnings.py`, `asan.sh` probes of F2 | one time | — |

## 10. Still open outside this plan

* Rifle's F12 and F14 T5 (`phase10_rifle_brief.md`): findings 201 onward, and the rows rifle settles (P15).
* D12: the ~45 "seen, not chased" items, F5's three questions, F10.3's RasterGM question, K15, K17, K27.
* The final review of plan §8.6 item 2 (a session that took no part reads everything and says what wasn't
  looked at), after this plan and before the maintainer decides.
* Not findings, kept for later: the GDAL 3.11 against 3.13 `gdalwarp` difference (F14 T3); one lock in the VICAR
  RTL shared by geocal and the plugin (findings §4); the dead code under `#ifndef HAVE_SPICE` (K24); the
  `PhaseCorrelationMatcher` acceptance test that doesn't exist (F4b).
* **Env update from rifle's December session (maintainer, 2026-11-30: do it, after the other work unless needed
  sooner).** Rifle updated its build-pixi env only (`claude_notes/rifle_session_dec2026.md`, on branch `rifle`):
  `vicar-gdalplugin` `hac6b8dd_0` to `hb0f4dca_3` (the destructor exception fix behind `test_f84_gdal_vicar_write_error`'s
  abort), and `expat >=2.11.0,<3` added (the old plugin was the only thing pulling it in; `gdal.pc` links `-lexpat`).
  Put both in `env/linux/pixi.toml` and the committed lock, following the env update procedure (gotchas 9 and 11:
  keep the old env, release notes, compare; rifle's like for like `env_compare` showed only the plugin differs).
  **Done 2026-12-01 (plan's session):** the plugin `hb0f4dca_3` was already in the committed lock (`9452018f9`,
  2026-11-29; rifle's env predated it). `expat` added to `env/linux/pixi.toml` and the lock: no other package
  moved (`libexpat` stays 2.11.0; it adds `libexpat.so`, `expat.h` and `xmlwf`), so no comparison was needed.
  frenchpeas build-pixi: check 225/225 after it. Rifle: rebuild its env from the lock (`make update-env`).
* **P16 candidates from rifle's 1.28 against 2.0 pipeline run (maintainer, 2026-11-30: trace at P16):**
  `tp_collect` finds 96 tie points in 1.28 and 98 in 2.0 (perhaps P4's `CcorrMatcher` change), and `dem_generate`
  heights are 3 cm higher in 2.0, systematic (min, max and mean). `script/bug_hunt/pipeline_compare.py`.

## 11. The plan's session's review (2026-11-29, geocal-repo-8a, Opus)

Read in full against the findings and the step records. The groups, the clusters, the step order (P1 first, then
W/V) and the recommendations are as I would have written them; the estimate says plainly how rough it is. Three
points, none of which changes a step:

1. **D12, the ~45 items seen and not chased.** I'd run them as candidates K30 onward **at the end of Phase 10**,
   as the first candidates were (plan §8.6 item 1), not in P0: then Phase 10 ends with every suspicion run or
   closed, and the fix plan gets their findings before the maintainer decides. About a day of a sub-agent's time.
2. **The final review (plan §8.6 item 2) is still to do**, by a session that took part in none of this: after
   this plan, before the decisions. The session geocal-repo-cd (Fable) is waiting and has seen none of the work;
   the maintainer chooses whether it does it.
3. **Small:** whether 98 is old or new is one run of `k12` under `py128.sh` (P0); the draft's reading of
   "129/161a" (finding 129, with programs `f161` and `f162`) is what I meant.

## 12. Findings 162 to 186, added after the draft (2026-11-29, the plan's session)

The maintainer chose to run D12's items before deciding (§11 point 1). They gave findings 162 to 186
(`bug_hunt_findings.md`). Where each goes; none needs a new decision, except as noted:

| Step | Findings | Note |
|---|---|---|
| P1 (new in 2.0) | 169 (`AutoDerivativeDouble.gradient`, the `+=` case) | with 112, by D3: a read-only copy, or a copy |
| P2 (real values, D6) | 183 (`MapReprojectedImage`, `RasterMultifile`), 184 (`QuickMosaic` NaN fill), 186's `RpcImage` copies | 183 joins cluster C1; D6's conformance test covers them |
| P4 (edges) | 174 (`footprint_geometry`), 171 (Lagrange ends) | D2 |
| P5 (geometry) | 162, 165, 166, 167, 172, 173, 175, 177 | 173: D7(b)'s reasoning applies (one convention for the ray and `ground_coordinate`); 177: **a decision**, recommended: take the height unit from the band's unit type when it has one, otherwise metres, not the horizontal unit |
| P6 (stale state) | 181 (`VicarFile`'s map cache), 176 (wrappers' time, with 144) | |
| P7 (RSM and RPC) | 162 (with 158's check), 163, 164, 168 | 168: bind `Rpc.fit` with a python set |
| P8 (files) | 182 (VICAR lite REALFMT), 180 (`ArgusOrbit` duplicates) | |
| P9 (python) | 178 (`dem_generate` with a pool), 166, 167 | |
| P10 (crash on valid input) | 170 (`OrbitDes` of one record) | |
| P11 to P13 (errors, invalid input) | 185 (the small ones), 186's `MaterialDetect` and `msp_model_list` | |
| P15 (rifle) | K53 (LRO NAC `SpatialSumming`), K54, 186's `Srtm90mDem` question | |

Two notes for the steps: finding 108's fix can use the trilinear interpolation of the cell's own nodes (0.3 to
0.005 pixel against 31 to 3.5, from the run's side note); and 179's averaging must come from the scale of the
map transform, not from one diagonal step.

The estimate of §3 doesn't change: 30 confirmed of 56 items seen in passing is the same story.

## 13. The final review (plan §8.6 item 2)

Done 2026-11-29 by geocal-repo-cd (Fable), which took no part: `bug_hunt_final_review.md`. It agrees with the
order and most recommendations, and differs on D7a (leave `Geocentric` as it is: planet classes are planetocentric
by documented convention; fix 59's callers and the comment), D13 (no silent number changes into 1.28 unless a
user asks), the number in §3's estimate (say "more than found, no upper bound", and add severity), and adds a
**downstream gate** per batch (ECOSTRESS, EMIT, MAIA get the list of intended number changes and a before and
after run) and per batch reruns of the conformance, oracle and F4b tools. Its other points are in the file. The
maintainer decides with both in hand.

## 14. Decided (2026-11-29, the maintainer)

* **Fix plan 2 accepted; Phase 11 starts now** (rifle's findings join as P15 when they come).
* **D7a: the error is in the comment, not in `Geocentric`.** `ground_coordinate.h:61`'s statement that the
  Earth's latitude is geodetic is wrong as a contract: each class returns its own latitude (geocentric for
  `Geocentric`, planetocentric for the planet classes, geodetic for `Geodetic`). The fix: correct that comment
  (and `:80`'s height), leave `Geocentric` as it is, and fix the callers that need a geodetic latitude from any
  `GroundCoordinate` (finding 59: `Rpc::image_coordinate`, `rpc_image_ground_connection.cc:126`,
  `LnLookVector::enu_to_cf`, `SpiceDem::surface_point`) to convert first; check every other `latitude()` call
  in `lib/` and `python/` (54 in `lib/`) for the same assumption. Finding 47 becomes a documentation fix plus 59.
* **The review's additions taken in:** the downstream gate per batch, per batch reruns of the conformance, oracle
  and F4b tools, 84 and 143 beside P2, and §3's estimate read as "more than found, no upper bound", with the
  severity list of the review.
* **D7d (finding 44), reviewed at the maintainer's question: not changed in 2.0, documented instead.**
  `time_unix` and `unix_time` are not POSIX time and are not meant to be: they are a fixed offset from PGS
  (`unix_time == pgs + 725846400`), a linear scale with no leap second handling. That is a convention used on
  purpose: `UnixToolkitTimeInterface` relies on it (`time_unix` then its own leap second table,
  `geocal_time.cc:152`), the test pins it (`swig_time_quaternion_test.py:26`), the serialization fixtures use it,
  and framework's own `fp_time.h` uses the same offset. Changing it would break those and change every stored
  value. The fix is the comments: say that it is PGS plus a fixed offset, equal to POSIX time only before the
  first leap second after 1993, and that a POSIX time (from `time.time()`, a file's time) goes through
  `Time.parse_time` of its UTC string. §5's release note line about `time_unix` is withdrawn.
* **D13: no silent number changes into `maintain_1.28`** unless a 1.28 user asks; the other old fixes go as usual.
* **P0's 1.28 runs** (the final review's (b) 7): the 19 findings counted old without a 1.28 run were run under
  1.28. 18 are old as recorded. **135's compressed geoid part is new in 2.0** (1.28 reads the compressed grid,
  2.0 raises; probably `f6da172d7`, `DatumGeoid96` made thread safe through `VicarLiteFile`): it moves to P1.
  (1.28's VICAR double labels lose precision, which 2.0 fixed: not a finding.)
* **P0 done (2026-11-29):** the tests (`8de848d2b`, 268 in `bug_hunt_p01` to `p13`), the 1.28 runs, and the
  baseline at `8de848d2b`: `check_all.sh --clean` on build-pixi all ok (warnings 0, golden, ECOSTRESS 9 ok,
  format, the name checks, lint); `installcheck` 2154 passed, 287 skipped, 266 xfailed, and one XPASS of
  `test_f110` (its section was too close to the test's factor 2: changed to the section where the difference is
  17 times; now xfails every run). Asan, clang and the typed probe baseline: at P1's end, against this.

## 15. Rifle's findings (P15; merged 2026-11-29, `d3cff761f`)

Rifle ran items 1 to 3 and part of 5 of `phase10_rifle_brief.md`; items 4 (F4b on a real scene), 5 (the real
pipelines against 1.28) and 6 (F14 T5) were not run, nor the thread sanitizer on the AirMSPI classes. Its findings:

| # | What | Step | Fix |
|---|---|---|---|
| 201 | the RSM forward solve stops at 0.1 pixel, the comment says 0.01 | P7 | tolerance 0.01 as documented (check the cost) |
| 202 | NGA's multi-section grid RSMs with a nonzero RSMGGA offset can't be read; a bare `AttributeError` | P7 (and P11 for the message) | read the offsets (STDI-0002 allows them); `geocal_nitf_rsm.py` raises a clear error for a TRE it can't parse |
| 204 | not a geocal bug: MSP shifts NITF 2.0 RPCs by half a pixel | P18 | a line in the documentation |
| 205 | a degree 3 `RsmRationalPolynomial` fit has a denominator zero crossing, written with no check (MSP refuses it; F10.3 explained) | P7, with 158 and 162 | **D5 extended**: after every RSM and RPC fit, check the denominators over the domain (`check_zero_crossing`, fixed by 162) and raise; the test fixtures' degree 3 choice reviewed |
| 207, 208 | NGA's grid RSMs: variable point counts per plane and RP plus a multi-section grid refused (207); `RsmGrid`'s "cubic" is a 3 point quadratic and the order is ignored on read (208) | P7, with 202 and 206 | read variable sizes and offsets; let `RsmRpPlusGrid` hold a multi-section grid; for 208 and 206 see §16's note |
| 206 | grid RSMs are written with RSMGGA interpolation order 1 while geocal interpolates cubically; MSP honors the field (0.16 to 0.47 m) | P7 | **decided 2026-11-29 (maintainer):** write the order geocal uses and honor the field when reading (or refuse an order geocal doesn't implement); remove the comment that says it must be 1 |

Settled on real data: 104 and 105 hold (MSP is right, geocal's reader and writer are wrong), 71 and 157 hold
(HiRISE 832 m, LRO NAC 3374 m, CTX sample subset 1105 m; `pck00009.tpc` dropped from every cube), 139 partly;
107 and 109 have no effect in MSP; 136 is moot for AFIDS's Int16 Copernicus tiles (stands for Float32 sources);
137 and 138 need a real MSPI configuration with an extra file. P15's tests: the rifle programs as strict xfails
that skip without rifle's data, written when P7 starts.

**Still open from Phase 10:** rifle items 4, 5 and 6, and the AirMSPI classes under the thread sanitizer: left open
for now (maintainer, 2026-11-29).

## 16. No rifle until next month (maintainer, 2026-11-29)

rifle's monthly limit is used up: nothing runs there until December 2026. So Phase 11 goes on without it, and
what needs rifle is collected for one rifle session when it can run again:

* **Fixable here, checked on rifle later.** The RSM fixes of P15 (201, 202, 205, 206, with 104 and 105) are
  made in P7 with frenchpeas's programs and the rifle programs that run without MSP (`0202` needs the NGA sample
  files: copy the small ones to frenchpeas if the maintainer can, otherwise build an equivalent RSMGGA with a
  nonzero offset in a test); MSP's agreement is the rifle check. 71 and 157 (ISIS subsets and the kernel list)
  are fixed from the code and the rifle numbers, with python tests on a stand-in where possible, and checked on
  the real cubes later. 139 (`l1b1_file_name`, `band`) is fixed by reading and checked in `build-mspi-shared`.
* **The downstream gate per batch** (§14): ECOSTRESS through `ecostress_archive_check` and, where it builds
  here, its `geocal_2.0` branch's tests; EMIT on frenchpeas (`/data2/smythdata/emit`) against the batch's list of
  intended number changes; MAIA and OCO-3 wait for rifle (recorded per batch as "not run: rifle").
* **The rifle session when it can run** (one brief, kept here and added to as batches land): the rifle brief's
  open items 4 to 6 and the AirMSPI classes under the thread sanitizer; P16's rifle run (build-pixi and
  build-mspi-shared, the ISIS and MSP tests); the MSP rechecks of P7's RSM fixes (`rsm_samples_compare.py`,
  `rsm_fit_msp_compare.py`, `rpc_msp_compare.py`); 71 and 157 on the real cubes (`0214`, `0215`); 139 with
  MSPI-Shared; MAIA and OCO-3 against the intended changes. From P2: ECOSTRESS `l1b_proj.py`'s land/water mask
  (`MapReprojectedImage(lwm_norot).read_all_double() > 0.5`) on real granules, 2.0 before and after P2. From P4: ECOSTRESS L1B products (edge pixels of
  `GeometricModelImage` and `MapReprojectedImage`, `CcorrMatcher` tie points) and EMIT's obs and camera model
  matching, before and after P4. From P5: build-mspi-shared (154's new virtual `parameter_mask` setter, which the
  MSPI headers override); `SpiceDem::surface_point` on the Ceres data (47/59); EMIT's `SubCamera` camera fit
  (`l1b_correct.py:72-86`, `fit_*` on the wrapper or `full_camera`) on a real scene. From P6: EMIT's
  `EmitIgcCollection.camera` setter (`emit_igc.py:108`, `ipi.camera = cam`) with loc/GLT on a real scene, before
  and after P6. From P7: MSP against geocal written RSMs (FULLR, the real ground domain, RSMGGA
  with offsets and trimmed planes, degree 1 fits); MSP on `i_6130e` read through geocal; `rpc_msp_compare.py` with
  the new grid and the pole check; `rsm_samples_compare.py`; whether real RPCs and RSMs (MSP's own fits, NGA's
  samples) pass D5's check. From P8: `AirMspiIgc` and `AirMspiIgcCollection` load with real AirMSPI
  camera models in build-mspi-shared (85's required gimbal keys). From P9: `golden-check` in build-mspi-shared (the hand
  edited `AirMspiIgc.xml`, 54's ids). From P10: MAIA and OCO-3 against one-record `PosCsephb` (now
  raises) and `MemoryMultiBand` bands (now share the parent's memory). From 122 and the RPC pixel convention
  (`rpc_and_nitf_corner_pixel_convention.md`): use MSP, if it can, as another vote on both questions: where MSP puts
  RPC line/sample (0, 0) (pixel centre, as geocal and GDAL 3.13, or corner, as afids' `rpcfwd`), and which point of
  the corner pixels it takes IGEOLO to be (outer corners, as afids and geocal after 122, or centres, as GDAL); mind
  CSM's own image coordinate convention and what `IgcMsp` converts. From rifle's December session (after `24cf26889` and D5): `rsm_fit_msp_compare.py` again (the grid should go from 0.158 m to about 4 mm against MSP; degree 3 `rp3`/`ms_rp3`, refused for a pole at `cf253627c`, should now fit; compare with MSP), `0206_intord.py`, and after the grid edge follow-up the NGA cases with MSP at the edges. From 124: build-mspi-shared compiles the Mspi connections' new `notify_change` binding lines (not compiled on frenchpeas), and `AirMspiIgc` notifies through its Ipi. From P11: `AirMspiOrbit` (132) against real AirMSPI data in
  build-mspi-shared; 186's `msp_model_list` null check on `findPlugin` (MSP). From 206/208: which window MSP uses
  for an RSMGGA order 2 grid (geocal's nodes i-1, i, i+1 or the 3 centred on the nearest node). From P15 before rifle
  (`e418137ee`): build-pixi: `0214_071_subset.py` on the HiRISE, LRO NAC and CTX cubes (time about 0, ground well
  under a metre for line and line+sample subsets; HiRISE line+sample no longer raises); 157 with
  `read_kernel_from_isis` on every `/bigdata/smyth/IsisTestCubes/*.cub` (each has `pck00009`; `0215` reads only the
  label and still prints "(dropped)"), and isis_to_igc results unchanged by the added `pck00009.tpc`;
  `pytest --run-manual` on `isis_to_igc_test.py`, `isis_support_test.py`, `mars_igc_test.py`, `bug_hunt_p15_test.py`.
  build-mspi-shared: `check_all.sh --clean` (golden with the AirMspi archives remade on frenchpeas, lint);
  `0212_139_airmspi.py`, `0212_139_band.py`, `0213_airmspi_band_range.py` (real `l1b1_file_name`; a band change
  changes `number_line`, the time table and the Ipi's time range where rows differ; out of range bands raise; a
  row not in the file raises "Row number not assigned"); 138 on a real master config with
  `extra_initial_camera_model` against a one-file camera with the merged values.

**206/208 decided 2026-11-30 (maintainer): implement RSMGGA interpolation orders 1 to 3, honour the field on read,
write 3 by default.** Measured first (plan's session, `scratchpad/regfit/gridorder.py`): for grids geocal fits, order
3 against 2 matters only on a coarse grid over a curved mapping (the real RPC at 15 x 15 x 6: max 0.015 to 0.0097
px, rms 3 times better); elsewhere they agree to 1e-4 px, and on `igc_staring2` (kinked attitude) higher order is
slightly worse; order 1 is the big loss (1.45 px on the real RPC at 15 x 15). Was: **208 changes 206's fix (to confirm with the maintainer):** geocal's grid interpolation is a 3 point quadratic,
not cubic. "Write the order geocal uses" would write 2, and NGA's samples use 3 (rifle's patched order 2 and 3
both agreed with MSP to the 201 tolerance). Recommended: implement the orders the field allows (at least 1, 2
and 3, with the 4 point Lagrange for 3) and honor the field on read, writing 3 by default; NGA's case 4 then
checks the cubic against the independent evaluator here, and MSP on rifle.

## 17. Decision 177 (`GdalDem` height units): **decided 2026-11-30 (maintainer): C, plus the height scale argument**

Decided: option C below (the height unit the file states, from the band's unit type or a vertical CRS, else the
horizontal unit as today), and an optional height scale argument that overrides both (for a mislabelled file).
P5's `test_f177_*` is rewritten to C (its "no unit" case in a feet projection gives 30.48, not 100).


`GdalDem` multiplies every height by the projection's horizontal linear unit (`linear_unit_scale()`,
`GetLinearUnits()`, `geocal_gdal.cc:176`, used at `gdal_dem.h:92`; since 2014, so 1.28 too): 1.0 for metre and
geographic projections, 0.3048 for a US state plane in feet. The class comment says the values are heights in
metres (`gdal_dem.h:11`). Right for a feet projection with feet heights (common for US county lidar), wrong by
3.28 for a feet projection with metre heights (finding 177's case: 100.0 stored, 30.48 returned). GDAL can tell
when the file says: the band's unit type (`GetUnitType()`: "m", "ft", "US survey foot", or empty) or a vertical
CRS in a compound CRS. Many files say neither.

| Option | File states a height unit | File doesn't |
|---|---|---|
| A. Keep, fix the comment | ignored: horizontal unit | horizontal unit |
| B. (§12's first recommendation) | used | metres |
| C. **Revised recommendation** | used | horizontal unit, as today |

C fixes the files that say what they hold and changes nothing for those that don't; B would silently turn every
feet projection DEM without unit metadata (mostly US data with feet heights) from x0.3048 to x1. Metre and
geographic DEMs (SRTM, Copernicus, the AFIDS DEMs, UTM products) are unchanged in every option. Independent of
the choice: an optional height scale argument so a caller can override a mislabelled file. With C the comment
says: heights in the band's stated unit, or the vertical CRS's, otherwise the horizontal unit; converted to
metres. P5's test `test_f177_*` (written to B) is rewritten to the decision.

## 18. Progress

* **P1 done (2026-11-29, an Opus sub-agent; `fd7d1328f` to `d76c63327`).** 112 and 169 (D3, in the rules
  library: a `type_caster` default copies a `const T&` of a bound copyable class, 28 getters; arrays were already
  read only views; `CalcRaster.data` stays writable), 113, 114, 117, 93, 159 with its siblings (and 185's sigma
  part), 87, 88, 94, 135's compressed geoid. 30's rest doesn't reproduce: closed. New: `script/check_binding_sweeps.py`
  in `check_all.sh` (9 accepted lines; it finds the old bindings at the parent). Checks: `check_all.sh` all ok,
  installcheck 2173 passed, 287 skipped, 248 xfailed (the baseline plus 19 fixed), mypy clean; the finders'
  programs rerun by the plan's session give the right answer or a clear error. Rules library edits: plan §12 row.
  Seen on the way, for P0's list: `gdal_raster_image/nitf_driver_round_trip` fails in every `without_builds.sh`
  build (perhaps `GDAL_PAM_ENABLED=NO` in its environment); a forked child that ends with `os._exit` leaves its
  small SPICE link directory in /tmp. Downstream: ECOSTRESS archive check 9 ok; EMIT and ECOSTRESS python use none of the changed APIs (grep for `coordinate_to_index`, `initial_guess`, `adjustment`, writes through `*_with_derivative` and `gradient`: none); MAIA and OCO-3
  not run (rifle).

* **P2 and P3 done (2026-11-29, an Opus sub-agent; `876906dd0` to `b1a4700e5`), apart from 84 for GeoTIFF.**
  D6: `copy_needs_double` is kept as the name and documented as "this image holds real values"; for those images
  the base `read_double` reads `unchecked_read_double` and `copy` copies in double, and a new
  `memory_raster_image_copy` gives a `MemoryRasterImageFloat` (used by `IgcMapProjected`, `IgcSimulated`,
  `AveragedImageGroundConnection` and `RpcImage`). Real valued now: `MemoryRasterImageFloat`,
  `MemoryRasterImageRef<float/double>`, float `TiledFile`s (so `RasterImageTiledFile`, `AirMspiL1b1`),
  `RasterMultifile` (always), `MapReprojectedImage` (its input's answer). Fixed: 52, 53, 118, 136, 152, 183, 186's
  `RpcImage` copies; 51 documented (`read` unchanged); 184 (NaN fill); 143 (residual and jacobian with
  refraction and aberration, ground columns by central difference with a correction; `IgcRollingShutter`'s
  `refraction_` is unused, so it was already consistent); 84 where GDAL reports the error (VICAR). P3, 115:
  `to_c_order_const` and `row_major` test the strides (`is_c_contiguous` in `blitz_mdspan.h`; rules library, plan
  §12 row); `to_blitz` keeps the default storage, since `copy()` keeps the storage order. New C++ suite
  `raster_image_conformance_test.cc` (22 cases; it scans `lib/` headers, so a new `RasterImage` subclass fails
  until it is added or listed with a reason).
  **Not fixed, for the maintainer:** 84 for GeoTIFF. GDAL 3.13.3 never sees the write error: libtiff prints it on
  stderr and `FlushCache` and `Close` both return success (reproduced with plain `osgeo.gdal`). The two GTiff tests
  stay strict xfail. A geocal workaround (a libtiff error handler) or leaving it to GDAL is the maintainer's call. **Decided 2026-11-30 (maintainer): documented, not fixed** (`gdal_gtiff_write_error_silent.md`, CLAUDE.md gotcha 12; a full disk would eventually be caught).
  **Intended number changes:** `read_double` and copies of real images keep their fractions; averaged in memory
  copies of integer images are no longer truncated (up to +0.9 DN, +0.45 on average; `IgcMapProjected`'s default
  when the map is coarser than the image, `AveragedImageGroundConnection(..., True)`, `RpcImage`;
  `rpc_image_test` expected values +0.5); those copies take 8 bytes a pixel, not 4; the collinearity residual
  changes by up to about 1 pixel with refraction or aberration; a real image copied into an integer output may
  round where it truncated.
  Checks: `check_all.sh` all ok (format and lint after `b1a4700e5`), installcheck 2196 passed, 287 skipped, 226
  xfailed (22 marks off plus the new jacobian test), mypy clean. The finders' programs rerun by the plan's session
  (`f130`, `f142`, `f169`, `f193`, `f194`, `f222`, `f258`, `k80`, `k81`, `k83`) all give the right answer.
  Downstream: ECOSTRESS archive check 9 ok; EMIT unaffected (integer SRTM DEMs, no refraction or aberration,
  `create_subset_file` copies integer bases); ECOSTRESS has its own residual, `MemoryRasterImageFloat` and
  resampler, but `l1b_proj.py` thresholds `MapReprojectedImage(lwm_norot).read_all_double() > 0.5`: if that
  reprojection averages, the land/water mask may change (towards what its TODO asks for); check on real granules on
  rifle (added to §16). MAIA and OCO-3 not run (rifle).
  Seen, not fixed: `MemoryMultiBand` (multi-band in memory copies) is still `int`;
  `IpiImageGroundConnection::cf_look_vector` leaves out refraction. Both go to P16's candidate list.

* **P4 done (2026-11-30, an Opus sub-agent; `32551acea` to `c69f5c251`).** Every P4 finding fixed: 60, 95, 96,
  100, 174 (the D2 convention, written in `RasterImage`'s and `MapInfo`'s class comments; helpers
  `pixel_area_contains` and `clamp_to_centres` in `bilinear_interpolate.h`, which no longer reads a neighbour of
  weight 0), 58, 101 (D7c raise), 119, 156, 120 (`GdalBase::map_info` and `rpc` scale to a band of another size;
  `GdalMultiBand` unaffected), 122 (D2b, corners written at the corner pixel centres), 90, 123 (new virtual
  `RayCaster::start_sample()`), 102 (K4, K7: `floor(x + 0.5)`), 61, 63 with 171 (Lagrange window shifted at the
  ends), 48, 133 and 56's `DidDatum` part. 170's `AttCsattb` test passes through 63 (mark removed; `PosCsephb`'s
  row -1 velocity stays for P10). Tests changed: two P4 tolerances that were under one ulp of the value (1e-9 to
  1e-7); `dem_map_info`, `igc_map_projected`, `datum_geoid96`, `ground_mask_image` expectations moved to D2;
  `surface_image_to_image_match_test` by 90 (sample 1022.133 to 1022.150, line 1032.539 to 1032.432);
  `tie_point_collect_test::test_tie_point_grid_no_aoi` bound 1.0 to 1.5 (90 finds a 15th point with a 1.42 pixel
  residual; the raw images are misregistered by about a pixel, checked with a build without 90).
  **122 decided 2026-11-30 (maintainer): the outer corners, as afids writes and reads them; P4's change reversed, `VicarFile` and `map_info_from_nitf_corner` made to match** (`rpc_and_nitf_corner_pixel_convention.md`). Was: **For the maintainer:** 122's evidence is GDAL's `NITFDataset::CreateCopy` (it writes IGEOLO at
  `origin + 0.5 * pixel` and `+ pixel * (n - 1)`, the centres); MIL-STD-2500C's wording was not found. 96 (**confirmed 2026-11-30 by the maintainer: the gradient vector; the small changes are fine for EMIT**)
  interpolates the gradient vector (not unit aspect vectors): the aspect moves by up to 0.06 degrees off the
  angle interpolation, and across north it is now right (was 180 for 0).
  **Intended number changes:** the resamplers of 60 (`MapReprojectedImage`, `GeometricModelImage`,
  `IgcMapProjected` and its multiband form, `IgcSimulated`, `RpcImage`, `Rpc::rpc_project`,
  `RayCaster::next_radiance`) fill the last row and column and the outer half pixel with the edge value, not 0 or
  fill; DEM heights within half a pixel outside the edge centres give the edge value (they raised or gave the
  datum); gradient, slope and aspect: full at the second to last row and column, half slope at the edges;
  `GroundMaskImage` masks the one pixel frame; `intersection` and `map_union` move one pixel when pixel sizes
  differ; `MagnifyReplicate`'s map by (m-1)/(2m²) raw pixel; NITF corners written half a pixel inward;
  `CcorrMatcher` by the reference location's fraction (up to 0.5 pixel; LSM results with it; tie point counts can
  change); `RayCasterResampler` with a start sample takes the right samples; `Resampler` at an exact half pixel
  goes to the next pixel; nearest neighbour `PosCsephb`/`AttCsattb` the nearest sample; Lagrange 3 at the first and
  last interval 0.54 m to mm; `DatumGeoid96` within one cell of the date line (up to 8 cm) and at the poles;
  `overview(n)` map and RPC; `footprint_geometry` half a pixel outward.
  Checks: `check_all.sh` all ok, installcheck 2239 passed, 287 skipped, 183 xfailed (P4's 42 plus 170's), mypy
  clean. The finders' programs rerun by the plan's session (`f131`, `f134`, `f136`, `f166`, `f228`, `k02`, `k04`,
  `k06`, `k07`, `k20`, `k25`, `k44`, `k48`) give the right answer; `k25` now catches 101's raise. `f132`'s RPC
  line still prints WRONG by 0.25: its synthetic RPC is half a pixel off its own map (against the file's own RPC
  the overview's is exact); the program needs fixing, not the code.
  Downstream: ECOSTRESS builds, archive check 9 ok. EMIT: `slope_and_aspect` (`emit_obs_calc.cc`,
  `aviris_ng_obs.py`) changes slightly and at DEM edges; its `CcorrMatcher`/`CcorrLsmMatcher` matches move
  slightly; `IgcRayCaster`, `SrtmDem`, `DatumGeoid96` only near DEM edges or the date line;
  `change_to_geodetic360` only for date line maps; `emit_resampler.cc` magnifies data arrays only. ECOSTRESS:
  `GeometricModelImage` (band to band, rad apply) and `MapReprojectedImage` (`l1b_proj.py`, `l2ct_generate.py`)
  now fill edge pixels; `MapInfo.intersection` in `l1b_proj.py` one pixel if sizes differ;
  `CcorrMatcher(15, 15, 9, 9, ...)` in `ecostress_igc_extension.py` matches move slightly; its own resampler and
  its `Magnify*` uses (data only) unaffected. Real granule checks added to §16. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's candidate list): `ImageGroundConnection::cover` uses corner centres, not outer corners;
  `set_rpc`/`set_map_info` on an overview would write the full resolution metadata; `LsmMatcher`'s edge check
  (`lsm_matcher.cc:245`) has `CcorrMatcher`'s off by one; `Ipi` accepts lines by `[min_time, max_time)`, not the
  line area; `region_masked` says "outside" for a region partly outside.

* **P5 done (2026-11-30, an Opus sub-agent; `d45d4afd6` to `759ef98df`, 24 commits).** Fixed: 34 (and 185's
  `ArrayAd` part), 36, 37, 38 (D7b: the RPC look vector from `height_offset + scale` down through the range, the
  RSM one from max to min z), 39, 40 with 172, 41 (1 m central difference, one sided at the image edge), 43 (D8;
  new `Orbit::orbit_data_time_derivative_from_velocity`), 44 (D7d, comments only), 46, 47 and 59 (D7a as in §14:
  comments; new `Rpc::rpc_lat_lon_height`; `enu_to_cf`, `TiePointCollection::data_array`, `SpiceDem::surface_point`
  and three python callers convert; the other `latitude()` calls checked and fine), 49, 50 (new
  `IgcArray::image_coordinate_jac_parm`), 57, 62, 141, 144 (Averaged's time is 176, P6), 145, 149, 154 (D9; new
  virtual `WithParameter::parameter_mask(M)` that raises by default; the MSPI headers `override` it and are built
  only on rifle), 165, 166, 167, 173 (new `OrbitData::cf_look_vector_corrected`; refraction through the height 0
  point), 175 (observer forwarding when the full camera changes is P6). Not touched: 162 (P7), 177 (decision),
  137 (rifle). `test_f158` (P7) passes now that the fit data are right (0.002 px, was 31/165 px); its mark is off,
  but P7's pole check is still owed (the denominator z terms are -2.03 and -1.55). **39 probably closes 201**
  (rifle's 0.1 tolerance): P7 to confirm.
  Tests changed: `test_f050` (its 1e-3 finite difference was outside the linear range; now checks the column
  placement against each image's own jacobian), `igc_collection_test`, the RSM look vector test ("up"),
  `vicar_lite synthetic_rpc` (a Mars RPC given an Earth point now raises), `ray_intersect` (0.04 m, D7b), RPC
  `resolution_meter` (5e-6 relative, 39). Golden archives remade: RSM classes (39), `KeplerOrbit` data (145),
  `IgcRollingShutter` (40).
  **Intended number changes:** `CameraRadialDistortion` derivatives (about 2% at the detector edge); Argus
  `frame_coordinate` with a moved principal point; RPC/RSM `cf_look_vector` (two ray intersections about 0.04 m);
  RPC/RSM `ground_coordinate` round trips up to 0.03 px; `IgcRollingShutter` round trip (was 0.2 px for fast
  images; line 0 works); default `jac_cf` 1 to 33%; jacobians through the six orbits (had none); `pow` NaN gone;
  anything given a `Geocentric` point (was 20 km off; a planet RPC given an Earth point raises); `IgcArray`
  `image_coordinate_jac_parm` shape; `height_range` with a geoid datum; Ipi `cf_look_vector_arr` framelet lines
  up to 3 px, Ipi and OrbitData look vectors with aberration (0.2 to 21 m) or refraction (2.8 m); wrapper sizes;
  `KeplerOrbit` at perigee; `parse_time` of "JD" and "mm.f" strings; `WithParameterShare` mask; RSM jacobian with
  an adjustment 3 to 20%; `rotated_map` resolution 6 to 22% away from latitude 15; TLE years before 2000;
  `SubCamera` fits its camera's parameters.
  Checks: `check_all.sh` all ok, installcheck 2282 passed, 287 skipped, 140 xfailed (P5's 41 marks, 185's and
  158's), mypy clean. Finders' programs rerun by the plan's session (`f220`, `f223`, `f224`, `f250`, `f255`,
  `k36`, `k38`, `k46`, `k47`, `k49`) right; `f220`'s 0.007 px at one line is `arccos` round off; `k46` gives
  0.0118 line in every case, the `Time` precision floor; `k39`'s "expected 1998-09-20" is the program's error
  (day 264.5 of 1998 is 09-21).
  Downstream (by reading; ECOSTRESS archive check 9 ok): **EMIT: if its `camera.xml` is a `SubCamera` of
  `GlasGfmCamera`, `sba`/`fit_camera` now fit the camera's parameters (before, nothing), and `l1b_correct.py:72-86`
  sets `fit_*` on what may be the wrapper (probably needs `cam.full_camera`): check on a real scene.** Tie point
  `RayIntersect3` covariances move slightly (both repos, through `jac_cf`); ECOSTRESS's `L1bRadSimulate` Ipi only
  off a framelet multiple (simulation). Both repos keep their own copies of the old `rotated_map` algorithm
  (`emit_glt.py:94`, `aviris_ng_loc.py:112`, `ecostress/misc.py:802`), so they don't get 166. MAIA and OCO-3 not
  run (rifle).
  Seen, not fixed (P16's list): `Time::unix_time()` casts pgs to `int` (overflows after 2061); rolling shutters
  with 1e-5 s lines are limited to about 0.012 line by `Time`'s double precision;
  `IgcArray::image_coordinate_jac_parm_fd` restores parameters without their gradients; Offset's subset
  constructor with no image loses `Number_line`/`Number_sample`; the downstream `rotated_map` copies.

* **P6 done apart from 124 (2026-11-30, an Opus sub-agent; `05e050efa` to `29d8c1156`, 12 commits).** Fixed: 31
  (`AveragedImageGroundConnection` saves its DEM, archive version 1, version 0 still loads;
  `MagnifyBilinearImageGroundConnection` now has boost serialization, old 2.0 pickles of its arguments still load;
  golden: Averaged remade, MagnifyBilinear added), 176 (Averaged and MagnifyBilinear forward `has_time` and
  `pixel_time` at the raw position), 65 (`KeplerOrbit`'s 7 setters and the others found by reading notify; new
  `CountObserver<T>` in `unit_test_support.h`), 64, 66, 98 (`OrbitCorrection` and subclasses, `OrbitTimeShift`,
  `OrbitScCoorOffset`, `OrbitQuaternionListOffset`, `CombineOrbit`, `SubCamera` observe what they wrap;
  `OrbitListCache` registers itself; all register on load only), 142 (`Ipi` observable, the Ipi connection
  re-observes a replaced camera through a weak pointer and keys its look vector cache on band; `Ipi` now
  non-copyable in C++), 126, 128 (new protected `RasterMultifile::reset_file_cache`), 131 (values written before
  the change kept), 181, and by reading: a `SpiceKernelList.kernel_list` set after load gets loaded;
  `IgcRayCaster` no longer starts from a cache resized by a setter or load. `swig_misc_methods_test::test_ibis_columns`
  pinned 131's old behavior: changed.
  **124 (`CalcRaster` pixel reads stale) not fixed, for the maintainer:** images, DEMs and connections can't be
  observed. Options: (a) no persistent tiles for pixel reads (always right; pixel loops on a gridded
  `IgcMapProjected` 4 to 4g² times slower); (b) make `ImageGroundConnection` observable and have the igc based
  `CalcRaster`s observe it (covers 124's DEM case, not `RasterAveraged` over an image written later); (c) a public
  `clear_cache()` and a documented "inputs must not change". The agent suggests (b) plus (c). **Decided 2026-11-30 (maintainer): (b) and (c).**
  **Intended number changes** (all were stale results): pickled Averaged/MagnifyBilinear connections use their
  DEM; results after a setter or inner change follow it (the orbits, wrappers, `SubCamera`; fits through the
  wrappers now see their parameters move); Ipi `cf_look_vector_arr` and the ray casters after `ipi.camera = ...` or
  a band change (29 arcsec in the finding's case); `IgcRayCaster` after a subpixel setter or a load;
  `GdalMultiBand` band metadata, multifile DEMs after a 360 change, `IbisFile` columns, `VicarFile` maps. 98: no
  number change (an update after 600 saves 39 us, was 70 ms).
  Checks: `check_all.sh` all ok, installcheck 2299 passed, 287 skipped, 123 xfailed, mypy clean; the oracle and
  conformance tools on the changed classes show nothing new. Finders' programs rerun by the plan's session
  (`f141`, `f160`, `f221`, `k12`, `k56`, `k75`) right; `f197` keeps its values and its last line still raises,
  correctly (`U_FORMAT` isn't stored in the file).
  Downstream: ECOSTRESS builds, archive check 9 ok, no changed results. **EMIT: `emit_igc.py:108`
  (`EmitIgcCollection.camera` setter) does `ipi.camera = cam`, 142's case**: the igc now follows the new camera
  and later fits of it; ray cast loc/GLT (`emit_loc.py`, `aviris_ng_loc.py`) changes only if the look vector cache
  was filled before. Real scene check added to §16. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's list): ECOSTRESS `EcostressOrbitOffsetCorrection` doesn't observe the
  `OrbitOffsetCorrection` it holds; `GdalRasterImage.set_map_info` on one band object doesn't reach band objects
  opened separately; `QuaternionCamera.parameter(...)` notifies 4 times for one set; `VicarRasterImage` keeps its
  own map copy (181 covers `VicarFile` only).

* **P7 done apart from 206 and 208 (2026-11-30, an Opus sub-agent; `470b5505a`, `48071995a`, `44f8dedfd`).**
  Fixed: 68, 72 (the fit grid covers line 0 to the last line, `Min_height` to `Max_height` inclusive), 158 with D5
  (after `fit_all` both denominators are checked on a grid 4 times finer than the fit's, interpolated from the fit
  nodes; a sign change or `|min| < 0.05 |max|` raises, `Rpc.denominator_tolerance`; shared helper
  `lib/GeoCalCore/Support/denominator_check.h`), sibling 8, 162 (scale free; new
  `RsmPolynomial.min_max_on_grid`), 205 (the RSM rational polynomial fit checked over the fit domain, not the
  bounding box, which flagged sound fits through corners outside the image), 103, 104 (new `RsmGrid.image_range`),
  105, 106, 107 (FULLR/FULLC are the image size), 108, 109 (D2, closed z range), 110, 111, 140, 163, 164 (and K30's
  `cconv`), 168, 201 (closed by P5's 39: forward error against the xls radian columns 1.3 to 3.4 mm, 0.01 px is
  3.75 mm; rifle saw 2.9 cm), 202 and 207 (RSMGGA plane offsets and variable point counts, grid held NaN padded
  and written trimmed with offsets; `RsmRpPlusGrid` holds a multi-section grid, archive version 1; NGA's `i_6130e`
  reads and agrees with the independent evaluator to 9 mm / 0.0009 px, the rest being 206/208; `i_6130d` gives a
  clear error). Golden archives remade: Rsm, RsmId, RsmImageGroundConnection, RsmMultiSection, RsmRpPlusGrid.
  Checks: `check_all.sh` all ok, installcheck 2329 passed, 287 skipped, 96 xfailed, mypy and ruff clean.
  **D5's check fires on many synthetic fits, for the maintainer (decision 2 of the open list):**
  `Rpc.generate_rpc` on the 2 m push broom test fixture (1024², 0 to 2000 m) now raises (line denominator -1.2 to
  3.4, checked by the plan's session with `k21`), although the old RPC reproduced the connection to 0.002 px on a
  41³ grid (the numerator has nearly the same zero: an ill conditioned fit with a near common factor, not a
  visible blow up at those points). Degree 3 RSM denominators raise for small images, the sections of a
  multi-section RSM, a frame camera and the stereo test image's real RPC. The fixtures were switched to degree 1
  denominators, `(3,3,3,1,1,1,3,1)`, and the `igc_to_rpc` bintests use the fixture RPC's own image, with a new test
  that the push broom raises with "pole" in the message. Not done, per D5: the optional first order refit, or a
  regularized fit (ridge / Tikhonov, the usual RPC practice). Users of `generate_rpc` and `igc_to_rpc` will hit the
  raise on ordinary push brooms, so the choice should be made before 2.0 ships.
  **Intended number changes:** `generate_rpc`'s fuller grid, and a raise where it returned an RPC with a pole;
  `RsmRationalPolynomial` z offset/scale include the exact heights (about 1e-3 m), section fits more accurate,
  fits with a pole raise; `RsmGrid` fits right at the edge cells (up to 13 px before), TREs carry extrapolated
  nodes instead of blanks; RSMIDA FULLR/FULLC up by 1, ground domain vertices the real domain; RSMGGA of a grid with
  NaN edges trimmed with offsets.
  Tests changed: the P7 fits, `bug_hunt_p05`'s `test_f165`, `rsm_polynomial_test`, `geocal_nitf_rsm_test::test_rsm_cov`,
  `rsm_fixture.py`, `run_bin_program.py`, C++ `rsm_multi_section_test` and `serialize_all_instances_rsm` use degree
  1 denominators; `test_f068` accepts the pole raise (the grid recorded before it); `test_f168` uses the true RPC;
  `rsm_with_domain` uses fixed Ecr orbit data (under installcheck's SPICE setup the KeplerOrbit footprint rotated
  and the corner ordering fell back to the bounding box). **`test_f110` at degree 1 may no longer tell the old
  section fit from the new (both 0.0012 px): P16 to find a case that does.**
  Finders' programs: right or a clear error (`f100`, `k92` checked by the plan's session). Many (f101, f104, f106,
  f107, f109, f110, f111, k31, k32, k21, k40) fit degree 3 on the push broom and now stop at D5; with degree 1 they
  show the fixes. f103 still hits a pole in 65 px sections at degree 1; f102 assumes an array shape the trimmed
  round trip changes; f107 never calls `add_image`, so the NPART check refuses it. These programs need updating
  when D5's remedy is decided.
  Downstream: EMIT and ECOSTRESS use none of the changed RSM/RPC classes (only generated SWIG type tables);
  ECOSTRESS builds, archive check 9 ok. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's list): `Rsm::fill_in_ground_domain_vertex`'s lower left corner heuristic falls back to
  the bounding box for rotated footprints; `RsmGrid::fit` with `have_z_range_` uses `z_start + number_z * z_delta`
  (should be `number_z - 1`); `RsmGrid::clone()` drops the section numbers; `RsmMultiSection` boundaries truncate
  `nline_sec * i`; D5's tolerance is not in the user facing doc comments.

* **P8 done (2026-11-30, an Opus sub-agent; `9dc80bab1` to `f83f5f85f`), with a P7 follow-up by the plan's session
  (`d24f58615`).** Fixed: 99 (`MemoryMapArray` closes on throw), 129 (lite honours pixel-is-point on the
  MODELTRANSFORMATIONTAG path; RPC `error_bias`/`error_random` read), 182 and 135's rest (real data take their byte
  order from REALFMT; byte swapped REAL and DOUB read and written; REALFMT=VAX refused so `vicar_open` falls back
  to the RTL; lite still opens compressed files, which its tests and `DatumGeoid96` use for labels; big endian
  reals are swapped, not refused, since `test_f182` asks lite to read them), 130 (not in `MapInfo::subset`, which
  the tile code uses to extend one pixel past 180: `VicarOgr::from_vicar` builds the map with the `MapInfo`
  constructor; `to_vicar` deletes every geokey and the tie point, scale and matrix labels before writing, keeping
  RPC, NAIF and RSM labels), 134 (`label_delete`), 121 (inverse flattening; an empty WKT raises), 89 (`gdal_rpc`
  raises with `GDAL_PAM_ENABLED=NO` for drivers other than GTiff, MEM, VRT: **a judgement call for the maintainer**; **2026-11-30: list approved, VICAR to be added** (checked by the plan's session: the JPL VICAR driver keeps the RPC in the file with PAM off; it is refused today), and the other create-capable drivers tested),
  125 (`DemTiledFile`), 85 (`MspiConfigFile` raises on a read error; `MspiGimbal` requires its three keys), 180
  (`ArgusOrbit` keeps the second duplicate, as its warning says). 84 for GeoTIFF left (open decision).
  Tests changed: `test_f180` (used a nonexistent `Quaternion.quaternion`), `test_f99` (counted every descriptor of
  the process; now those on its file), the C++ tests that expected swapped reals to raise, the two that pinned
  `MspiGimbal`'s zeros, the C++ test that accepted the lost planetocentric map.
  **P7 regression, fixed by the plan's session:** `Rsm.fill_in_ground_domain_vertex(igc, ...)` of an exactly north
  up image stopped its lower left corner search at the upper left corner (ties), so the RSMIDA writer refused the
  vertex order; P7's domain check fix had removed the bounding cube fallback that hid it. The search is now strict;
  new `test_p7_north_up_ground_domain_vertex`; P8's `test_f134` workaround removed; `f167` runs through.
  **Intended number changes:** lite pixel-is-point transformation matrix maps move half a pixel up and left,
  `is_point` True; lite RPCs carry their error terms; lite reals whose REALFMT differs from INTFMT, and byte
  swapped reals, read right; `VicarFile`/`VicarRasterImage` maps across 180 are Geodetic360 (they raised); a file
  whose map changed between north up and rotated reads the new map; NaN no data DEM pixels are 0 m or raise, not
  NaN; planetocentric GDAL files carry their map; Argus `nav` returns the second duplicate.
  Checks (after `d24f58615`): `check_all.sh` all ok, installcheck 2343 passed, 287 skipped, 83 xfailed, mypy clean.
  Finders' programs rerun by the plan's session (`f133`, `f161`, `f167`, `k13`, `k73`) right. In the same I/O run
  83 still crashes (139) and 86 returns NaN: other steps.
  Downstream: ECOSTRESS builds, archive check 9 ok; it and EMIT read VICAR lite (tie point references, HALF files),
  write VICAR, use `DatumGeoid96` and `SrtmDem`, all with geocal written north up or RTL written x86 files, so no
  change expected; neither uses `GdalDem` NaN no data, planetocentric GDAL, `set_rpc`, `MspiGimbal`, `ArgusOrbit`
  or VICAR RSM labels. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's list): other `MapInfo::subset` callers (`SubRasterImage`) could leave a Geodetic map past
  180; `MspiConfigFile::value_string`'s "keyword is not found" doesn't name the keyword; lite still takes VAX reals
  when there is no REALFMT label.

* **P9 done (2026-11-30, an Opus sub-agent; `9cf7b0780` to `d75c55a7a`, 11 commits).** Fixed: 54 (`platform_id`,
  `payload_id`, `sensor_id` are C++ members of `ImageGroundConnection`, empty by default, bound on every igc class
  through `igc_extras`, serialized as archive version 1 with version 0 still loading; `GlasGfm.create` raises
  `ValueError` for an empty id; 17 golden archives remade with `make golden-update`, `AirMspiIgc.xml` edited by hand,
  and ECOSTRESS `c2_38184_igccol_sba`'s MANIFEST size +990 bytes), 55 (`GdalMultiBand` boost serialization; its
  first band now takes the constructor's tiling), 67 (every ignored option implemented, none removed; **user
  visible: `rsm_improve` runs `sba` quietly unless `--verbose`, as its usage text says: the maintainer may want the
  old default** (**2026-11-30: the quiet default kept, maintainer**); `rsm_improve` with the output equal to the input updates in place, 153's sibling; new bintest
  `program_options_test.py`, 47 tests, checks every usage text option of the 42 `docopt_simple` programs is read),
  70, 97, 148, 153, 69 (`IbisColumn` range check in C++; python negative indexes and `len()`), 178 (the pool splits
  the region the serial path covers). New bug found and fixed: a `TiePointCollection`, `Vector_Time` or
  `ArrayRasterImage` written to `.json` came out empty (jsonpickle treats a class with `__getitem__` and `append`
  as a list); `cxx_shelve.py` registers a handler that goes through `__reduce__`. Tests changed: `test_f148` (wrong
  multiband `read` signature), `test_f55` (asked for `number_line` on the multiband image); new
  `test_p9_json_list_like`, `test_f54_glas_gfm_create_needs_ids`.
  **Intended number changes:** `GaussianStretch` maximum 32767 (was -32768); `mars_fix_projection` of a southern
  HiRISE file; `DemGenerate.height_all` with a pool gives the serial point set; `VicarImageGroundConnection` with a
  two digit band range reads the right files; every igc archive has three more (empty) tags.
  Checks: `check_all.sh` all ok (engine names after `d75c55a7a`), installcheck 2402 passed, 287 skipped, 73
  xfailed (10 marks off, 49 new tests), mypy and ruff clean. The finders' programs (k16, k66, k67, f227, f259,
  0069/0070) right; f227's first line prints its own copy of the old regex.
  Downstream: ECOSTRESS builds, archive check 9 ok after the MANIFEST update; EMIT's `GdalMultiBand(fname, 4,
  "ENVI")` tiling 4 equals the default; neither uses the changed programs, `VicarImageGroundConnection`, `IbisFile`,
  `DemGenerate`, `mars_fix_projection`, the ids or `.json` shelves of those classes. Both keep their own copies of
  `gaussian_stretch.py` with the 32768 bug. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's list): `MapInfoImageGroundConnection` and the python `GdalImageGroundConnection` /
  `VicarImageGroundConnection` pickle their constructor arguments and lose the ids; `GlasGfm.igc` still sets
  `dynamic_range` and `glas_gfm_covariance` as python attributes; the `Vector_*` classes have no pickle;
  `tp_collect --add-tp` still catches `RuntimeError`, so a corrupt existing `.xml` output is silently replaced;
  the downstream `GaussianStretch` copies.

* **P10 done (2026-11-30, an Opus sub-agent; `19f4a0ed7` to `2ecc7d8e9`, 7 commits).** Fixed: 32
  (`MemoryRasterImageRef` shares a `blitz::Array`'s memory; `MemoryMultiBand` bands keep their data after the
  parent goes), 74 (`VicarTiledFile` refuses the write before a tile is marked changed; a failed `write_tile` drops
  the tile in `flush`/`swap`, new `TiledFile::drop_tile`; `~VicarTiledFile` prints a failed flush, as `~Gdal`), 75
  (`VicarLiteFile` writes on a `READ` file raise), 83 (`VicarFile::close`/`reopen_file` mark the unit closed when
  `zvclose` fails; the finding's case failed in `reopen_file`; `IbisFile::close`/`flush` likewise; 5
  `VicarException` messages reordered), 116 (`TiePointCollection.__iter__` by index, as nanobind's `bind_vector`;
  `extend(self)` ends), 127 (`read_all_bands` sizes in `size_t`; `ray_cast_ground_coordinate` raises past 2^31 - 1
  pixels), 151 (`atan2` with exactly one constant operand; gradients of different non-zero sizes raise), 155
  (`TiePoint::ic_pred` raises with no ground location), 170's `PosCsephb` part (`pos_vel` of one record raises;
  `AttCsattb::att_q` of one record gives the record, not row -1). C++ tests for each except 127 (needs a 2 GB
  buffer) and the IBIS close (`/dev/full` fails IBIS at open). Test changed: `test_f151_euler_with_derivative_constant_component`
  compared the gradient as the string `[1.0]`; now numbers to 1e-12.
  **Intended number changes:** none for input that worked; where it crashed or read garbage: `atan2` with one
  constant operand, `AttCsattb` of one record, reads after a failed tile write give the file's values.
  Checks: `check_all.sh` all ok, installcheck 2418 passed, 287 skipped, 57 xfailed (16 marks off), mypy and ruff
  clean; `bug_hunt_p10_test.py` 17 of 17 under asan (`build-asan` rebuilt), no reports; `geocal_test_all` not run
  under asan. Finders' programs right or a clear error, plain and asan (f195, f252, k43 rerun by the plan's session).
  Downstream: ECOSTRESS builds, archive check 9 ok; `ecostress_scan_mirror.h` `quat_to_euler` with derivatives
  changes only where it would have crashed; both repos' `res.extend(tpcol)` (ECOSTRESS `l1b_tp_collect.py:312`,
  EMIT `l1b_tp_collect.py:254`) unchanged; `VicarLiteRasterImage` read only in both. MAIA and OCO-3 not run (rifle).
  For the maintainer: `UPDATE` access still can't write a pixel through `VicarRasterImage` (kept, now refused
  earlier with a clearer message).
  Seen, not fixed (P16's list): the other `AutoDerivative` operators (`+=`, `*=`, ...) don't check gradient sizes
  (C16); a failed IBIS column write during `close` leaks the handle; after a failed close, `zvread` on unit -1
  raises an RTL "Undefined unit" error (not a crash).

* **P11 done (2026-11-30, an Opus sub-agent; `0c038feb9` to `e2cddd2f2`, 10 commits; the release note section was
  repeated in the intermediate commits `4efb79ef6` to `2c2fcabe8` and put back to one copy in `ce30a67fb`).** Fixed:
  82 (`QuickBirdEphemeris`/`Attitude`/`TimeTable` and `ArgusOrbit` name the file and what was read; `ArgusOrbit`
  reads a last line with no newline; `IkonosReflectance` raises `ValueError` naming the field), 86 (a state that
  isn't finite is refused), 150 (a kernel joins the fork reload list only after `furnsh_c` succeeds), 132
  (`AirMspiOrbit`: it compiles here; the last interval works, velocity by backward difference), 146 (`[first,
  last]` inclusive in all four sites), 147 (`OrbitDes` converts a sample outside the orbit's range with the orbit
  data at the nearest end), 160 (`k_distort` of 1 or 2 coefficients as the 3 term model, size 0 refused;
  `Ipi.image_coordinate_extended` bound), 102 (K8: one point `OrbitQuaternionList` gives its point; K10; K11:
  `RpcImage::fit` takes `Diagnostic_dir`, default none, instead of a temporary directory: **a design choice for the
  maintainer to see**), 156 (a planet name counts only if the semi-major axis is within 2%; EPSG:4732 is Earth),
  185 (`kernel_data_array_double` sized by `dtpool_c`; `TiePointCollection.data_array` uses the largest image
  count; the QuickBird `.ATT` name; `IfstreamCs` and quoted `#`). Left: 185's `ImageCoordinate ==` tolerance and
  186's `MaterialDetect` (P13's tests), 186's `msp_model_list` (MSP, rifle). Test changed:
  `camera_radial_distortion/failure_paths` asserted the old size 2 bug.
  **Intended number changes:** none for input that worked; where it raised or was wrong: `AirMspiOrbit`'s last
  interval, `OrbitDes` outside the other DES's range, 1 or 2 coefficient radial distortion, one point
  `OrbitQuaternionList`, `kernel_data_array_double` past 1000 values, `data_array` NaN padded columns, EPSG:4732,
  MSPI values with a quoted `#`, `OrbitOffsetCorrection` at its first point.
  Checks: `check_all.sh` all ok, installcheck 2439 passed, 287 skipped, 36 xfailed (21 marks off), mypy and ruff
  clean. Finders' programs right (k08 and f164 rerun by the plan's session).
  Downstream: `OrbitOffsetCorrection` (EMIT, ECOSTRESS) with the default `outside_is_error=false`, unchanged;
  `OrbitQuaternionList` multi-point in both; `OgrWrapper` Earth systems only; ECOSTRESS builds, archive check 9 ok.
  MAIA and OCO-3 not run (rifle).
  For the maintainer: `spice_setup` with `SPICEDATA` unset sets the pid before throwing, so later calls run
  without `geocal.ker` (150's "not run" variant; left, code may rely on the second call).
  Seen, not fixed (P16's list): `OrbitQuaternionList::sc_look_vector(Time, const CartesianFixed&)` is ambiguous with
  `Orbit`'s defaulted overload; `QuickBirdOrbit` with no `.EPH` in the name uses the ephemeris file as attitude;
  doxygen warnings on `\\r`, `\\f` in `ifstream_cs.cc`'s comment.

* **Decisions 177, 89, 122 and 84's comment done (2026-11-30, an Opus sub-agent; `39a02a262`, `cbe32865e`,
  `f62d2a0d8`).** 177 (§17, option C plus the argument): `GdalDem` takes `Height_scale` (optional, last, saved:
  class version 1, a version 0 archive loads as "not given"); otherwise the band's unit type if it is a length unit
  (metre, international foot, US survey foot names; any other non-empty unit raises, naming `Height_scale`; "km" is
  deliberately not in the table), then a vertical CRS's unit, then the projection's unit as before. New
  `gdal_length_unit_scale`, `GdalBase::unit_type`, `GdalBase::vertical_linear_unit_scale`,
  `GdalDem::height_scale`. `MolaDemFile` unchanged (GDAL's PDS driver sets no unit). 89: the PAM whitelist is now
  GTiff, COG, VICAR, TileDB, MEM, VRT, from a survey of every GDAL 3.13.3 raster driver with PAM off (table in
  `cbe32865e`'s message; NITF and JP2OpenJPEG keep it only through CreateCopy, which the MEM path covers). 84:
  `gdal_flush_dataset`'s comment fixed. 122 (outer corners): `gdal_rpc` and `VicarFile`'s RPC setter write -0.5 and
  size - 0.5, `map_info_from_nitf_corner` reads them as the outer corners; **beyond the brief**, `nitf_to_vicar`
  computed its corners at 0.5 and size - 0.5 (neither convention) and now uses the outer corners (no test runs it).
  **Intended number changes:** `GdalDem` only for files stating a height unit other than the projection's (a US foot
  projection with band unit "m": 30.48 to 100); NITF corner labels half a pixel outward (`VicarFile` from the corner
  centres, `gdal_rpc` back to before P4); `map_info_from_nitf_corner` maps half a pixel larger on each side;
  `nitf_to_vicar`'s approximate map moves one pixel, onto the true corners.
  Checks: `check_all.sh` all ok (224/224, lint fixed in the test file), installcheck 2443 passed, 287 skipped, 34
  xfailed (+4 passed, 2 marks off), mypy clean. Finders: `k64` 100.0 in all three rows (was 30.4801 for US foot);
  `f134` ok, 0.000 pixel. Downstream: EMIT and ECOSTRESS use none of the changed APIs (their `SrtmDem` is VICAR
  CartLab); ECOSTRESS builds, archive check 9 ok.
  Seen, not fixed (P16's list; GDAL's, not geocal's): GDAL's ENVI driver reads `units=Feet` as international feet
  for both CRSs even when the CS string says US survey foot or metre; GDAL's PDS driver ignores `UNIT`.

* **124 done (2026-11-30, an Opus sub-agent; `950941ac6`), (b) and (c) as decided.** `ImageGroundConnection` is
  `Observable` (notify under a recursive mutex; `notify_change()` bound, for changes it can't see, such as an
  `Rpc`/`Rsm` changed in place through `rpc()`); observers not saved, re-registered on load; new `observe_replace`
  in `observer.h` (weak pointers). Notifying: the base setters (`dem`, `image`, `image_multi_band`, masks), the Ipi
  connection (its `Ipi`, camera and now orbit), orbit data and rolling shutter connections (orbit, camera, their
  setters), Rpc/Rsm `parameter`, and the wrappers (`Offset`, `Copy`/`Scale`, `Averaged`, `MagnifyBilinear`)
  forward their inner connection. `IgcMapProjected` (and multiband), `IgcSimulated`, `IgcSimulatedRayCaster`
  observe their connection and drop their tiles; `IgcMapProjected`'s in memory or averaged copy is remade when the
  DEM, image or masks it was made from are replaced (**beyond the finding**: with the defaults even `read_double`
  used the construction time DEM). (c): `clear_cache()` on `CalcRaster` and `CalcRasterMultiBand`, bound; the rule
  (cached reads; an unobserved input, e.g. an image written to or a file changed on disk, needs `clear_cache()`)
  in the class comments. The Mspi binding lines are not compiled here (rifle, §16's MSPI build covers it).
  **Intended number changes:** only stale results: pixel reads of those `CalcRaster`s after a notified change
  (finder: 1280 to 955), and `IgcMapProjected` area reads after a DEM/image/mask set on the connection.
  Checks: `check_all.sh` all ok (224/224), installcheck 2451 passed, 287 skipped, 33 xfailed, mypy clean. The
  finders `f137`/`f138` were never saved as programs; the agent wrote equivalents
  (`scratchpad/d124/finders/`), rerun by the plan's session: all OK, `RasterAveraged` stale until `clear_cache()`
  as documented. Downstream: ECOSTRESS builds, archive 9 ok; its `EcostressImageGroundConnection(Subset)` orbit
  and camera setters don't notify, but nothing caches on them; EMIT's `EmitIgc` inherits the Ipi notifications,
  uses no affected `CalcRaster`. No downstream results change. MAIA and OCO-3 not run (rifle).
  Seen, not fixed (P16's list): `Offset`/`Averaged`/`MagnifyBilinear` connections copy the inner DEM at
  construction (a DEM set later on the inner one doesn't reach their own `ground_coordinate`); `IgcRayCaster`
  doesn't observe its connection; `GeometricModel` isn't observable (`GeometricModelImage` needs `clear_cache`);
  `RpcImageGroundConnection::parameter` setter writes every numerator term regardless of the `fit_*` flags;
  ECOSTRESS's connection setters don't notify.

* **206 and 208 done (2026-11-30, an Opus sub-agent; `24cf26889`), orders 1 to 3, 3 by default.** `RsmGrid` takes
  `Interpolation_order` (last constructor argument, property `interpolation_order`, kept by `clone`); one Lagrange
  routine for value and jacobian; `tre_string` writes the order, `read_tre_string` honours INTORD (anything but 1
  to 3 raises). Class version 3; version 2 and older archives load as order 2. Golden `RsmGrid`, `RsmRpPlusGrid`
  remade. Window: STDI-0002's wording not found, so the independent evaluator's `window()` (odd orders the nodes
  around the point; order 2 the 3 centred on the nearest node), said in the code comment; MSP's window is §16's
  rifle check. Near NaN nodes and at the grid edges it falls back to a lower order, as before (the evaluator shifts
  its window instead; they differ only in edge cells and outside the domain, 1.09 px at NGA case 4's outside
  corner).
  **Intended number changes:** every grid evaluation (real RPC 15x15x6: max 0.0152 to 0.0097 px; 35x35 and the
  frame/push broom cases 1e-4 px or less; `igc_staring2` slightly worse, 42 to 51 px at 15x15); NGA case 4 forward
  0.17 to 0.0216 px, inverse 0.31 to 0.001 px; grids read from NITF use their INTORD, so **files geocal wrote
  before say 1 and are now linear** (1.45 px max on the real RPC at 15x15; as MSP already reads them); old archives
  close but not identical (the order 2 window is now centred: 0.0012 px inside, up to 0.18 px in edge cells of the
  golden 40x40 grid); `mars_rsm` correction grids (3 x nodes: the first x cell now quadratic; not run here).
  Checks: `check_all.sh` all ok, installcheck 2456 passed, 287 skipped, 33 xfailed, mypy clean. Finders: `k91`
  case 4 and 5 now the order 3 evaluation (case 5 0.0109 to 0.00195 px against the spreadsheet); point by point
  against the independent evaluator inside the domain 7e-5 px or less; `rsm_samples_compare.py` unchanged; the
  plan's session reran `gridorder.py` against the code: geocal orders 1 and 3 equal numpy to 2e-11 px.
  `0206_intord.py` needs MSP (rifle, §16). Downstream: EMIT and ECOSTRESS use no RSM class.
  **Decided 2026-11-30 (maintainer):** (1) old archives: close is fine (no legacy mode); (2) old geocal NITF files
  read linear: honour the file, as MSP does; (3) edges: shift the window back inside the grid as the evaluator does
  (full order at the edges; NaN nodes still fall back), a follow-up batch after D5.
  Seen, not fixed (P16's list): `RsmGrid::clone` drops the image identifier, edition and section numbers; `Rsm`
  image to ground differs from the evaluator at mm level inside the domain (solver tolerance, probably).

* **D5 done (2026-11-30, an Opus sub-agent; `e85d1438b`, `696dd5e35`), as `d5_regularized_fit_experiment.md`.**
  New `lib/GeoCalCore/Support/rational_fit.{h,cc}` (namespace `RationalFit`, Tao and Hu 2001 cited): ridge rows
  √n·λ on the denominator columns only, λ₀ = 0.01 px / scale, ×10 until pole free (cap 10), then 3 decades on, the
  smallest validation max kept; line and sample searched separately. Validation points: `generate_rpc` the fit grid
  cell centres (about twice the igc calls), `RsmRationalPolynomial::fit` the first pass cell centres; with no igc
  (`Rpc::fit_all`, `fit_data`) one point in 5 held out to pick λ, then all refit (**a choice the note left open**).
  `FitConditioning` (diagnostic, never raises; "involves the denominator" means over 1% of the direction's
  squared norm). `generate_rpc` takes `Max_error` (default none; `igc_to_rpc --max-error`), fills `error_bias`
  and `error_random` (metres, per axis RMS of the mean and about the mean); RSM fits fill RFEP/CFEP
  (`line_fit_error`, `sample_fit_error`).
  **Numbers** (validation max, px; rerun by the plan's session with `scratchpad/d5/check_d5.py`, same values): RPC
  push broom 2 m 0.00049 (was 0.015, and 0.088 through the TRE's 7 digits; now 0.00047), 0.5 m 0.0018, chip
  0.00041 (was 0.076), frame 4.6e-8, real RPC 0.0080, `igc_staring2` 2.9, `igc_staring` 1.9e3 (pole free, returned,
  `error_random` 124 m); RSM single section push broom 0.00042, 3x2 sections 0.00045 (the experiment had a pole,
  0.47), frame 1.1e-5 to 1.5e-5, real RPC 0.0086, `igc_staring2` 0.84 one section, 0.44 (RMS 0.028) in 3x2,
  `igc_staring` 1.4e3 (recorded fit error 215 px). Flat directions 9+9 at λ=0, 0+0 at λ₀. Exactly rational cases
  pay up to 1e-5 px (frame RSM), 0.0015 px (`fit_recovers_rational_polynomial`). `test_f110`'s 0.15 px came from
  the ill conditioning; with the fit both ways agree.
  **Intended number changes:** new coefficients for every `generate_rpc`, `fit_all` and RSM rational fit (better
  between fit points); `error_bias`/`error_random` and RFEP/CFEP now non-zero; `rpc/basic_test`'s `fit_all` check
  on image coordinates (0.01 px) not coefficients; golden `RsmMultiSection`, `RsmRpPlusGrid` remade (1.6e-7 px).
  Checks: `check_all.sh` all ok, installcheck 2470 passed, 288 skipped, 32 xfailed, mypy clean. Finders f101, f103
  (no pole at 65 px sections), f104, f106, f109, f110, f111, k21 (0.0016 to 0.008 px), k31, k32, k40 run at degree 3;
  f102 and f107 still fail for P7's other reasons (grid shape after the trimmed round trip; no `add_image`).
  Downstream: EMIT and ECOSTRESS use none of these; ECOSTRESS builds, archive 9 ok.
  For P12: `test_f56`'s strict xfail removed (the NPARM read already raised since 140/163; its degree 3 fit hit a
  pole first). Open for the maintainer: `igc_staring` comes back pole free but 1.5e3 px off with no raise unless
  `Max_error` is given.
  Seen, not fixed (P16's list): `OffsetImageGroundConnection(igc, l, s, nl, ns)` keeps the full size when the
  igc has no image (`number_line` falls through).

* **Rifle's December session merged (2026-11-30, `0a11f7525`; `claude_notes/rifle_session_dec2026.md`).** At
  `cf253627c`: installcheck 2513 passed, 0 failed after the VICAR plugin update (rifle's env only; §10); MSPI build
  2534 passed, 3 explained; `env_compare` like for like: only the plugin differs; AirMSPI under TSan clean; MSP
  agrees with P7's RSM fixes to mm (201 fixed), case 4's NGA sample is damaged (not geocal's); `igc_to_rpc` 1.28
  against 2.0 differs by the intended full range fit grid (both 1e-6 px); `copernicus_dem/near_dateline` expected
  value 2.5585 (D2). Pipelines 1.28 against 2.0: two differences for P16 (§10). MAIA and OCO-3 stay on
  `maintain_1.28` for now (maintainer).

* **206/208 edge follow-up done (2026-11-30, an Opus sub-agent; `30c676a12`; `43a11d6de` formats D5's
  `rational_fit` files, which failed `format-check`).** `RsmGrid` shifts its window inside the grid at the edges
  (an axis with too few nodes uses all of them); NaN nodes still fall back. Where the window has no NaN, geocal and
  the independent evaluator agree to 5e-12 px (case 4) and 1.2e-10 px (case 5), edge cells and past the last node
  included. Fitted grids, edge cells only, change by about 1e-5 px (real RPC 35x35 RMS 1.15e-4 to 5.2e-5); old
  archives in edge cells 0.13 px (was 0.18). `mars_rsm` style 3 node axis works. Checks: `check_all.sh` ok,
  installcheck 2470 / 288 / 32, mypy clean. Still different: NGA case 4's points outside the domain (1.09 px): its
  planes have their own extents, padded with NaN in geocal.
  **Decided 2026-11-30 (maintainer):** a plane's extent counts as an edge (shift the window inside each plane, as
  the evaluator does); and, for D5, **a default maximum fit error of 1 px** for `generate_rpc` and the RSM fits
  (None turns it off). Both in the next batch.

* **Plane extents and the 1 px default done (2026-11-30, an Opus sub-agent; `08e9aced2`, `50c166213`).** A:
  `RsmGrid` stores each plane's extent (from the TRE's offsets and sizes; the whole grid for fitted grids and
  `clone`) and clamps the x/y window inside it; the z window picks planes by index, each plane extrapolating in its
  own extent (the evaluator's `plane_value()`). Class version 4; version 3 and older load with whole grid planes
  (as before). NGA cases 4 and 5 read raw now agree with the independent evaluator to 2e-12 px everywhere
  (`scratchpad/d5b/pointwise_raw.py`, rerun by the plan's session; was 1.09 px at case 4's outside points). The
  repo's `k91`, `pointwise.py`, `tight.py` still pad the TRE with blank nodes (a different grid: blanks are missing
  nodes), so they don't show it; the raw copies are in `scratchpad/d5b/`. B: `generate_rpc` `Max_error` 1.0 by
  default (None turns it off; `igc_to_rpc --max-error=none`); `RsmBase::fit` (virtual, `= 1.0` on every override)
  checks the validation maximum in `RsmRationalPolynomial::fit`, `Rsm::fit` and per section in `RsmMultiSection`
  (the message names the section); `RsmRpPlusGrid`'s rational part and `RsmGrid` ignore it; `fit_data`,
  `fit_all`, `Rpc::fit` have none. Tests that fit hard cases on purpose pass `None` (listed in the commit). Checks:
  `check_all.sh` ok, installcheck 2472 / 288 / 32, mypy clean. Downstream: no callers in EMIT or ECOSTRESS.
  **Behaviour change:** a fit over 1 px now raises (e.g. `igc_staring2` as one RPC, 2.9 px).
  Seen, not fixed (P16's list): `number_x(k)`, `x_offset(k)`, `initial_guess` describe the padded box, not the
  plane; `tre_string` trims a plane to its valued nodes, so a plane with blank edge nodes shrinks on a round trip;
  after a refused RSM fit the object holds the refused coefficients (documented).

* **P12 done (2026-12-01, an Opus sub-agent; `affe898aa` to `7b50a11e0`, 7 commits).** 91: `PosCsephb`/`AttCsattb`
  `des_read` refuse codes outside the spec's (quality 0/1, interpolation 0 to 2, Lagrange order 1/3/5/7 when the type
  is Lagrange (the values geocal's `LagrangeOrder` can hold), source 0 to 2, frame 0/1, time step > 0), naming the
  DES and field (new `read_code` in `tre_support.h`); DES fuzz rerun: the 12,142 old failing inputs raise cleanly,
  600 s per target (`des_pos`, `des_att`, `tre_ms`, `tre_grid`) found nothing new, coverage past F7's stop (1435 to
  1559). 92: `RsmMultiSection` refuses RSSIZ/CSSIZ not > 0 or overflowing and RNIS/CNIS 0; `RsmGrid` refuses
  TNUMRD/TNUMCD < 1, a plane with more nodes than characters left, and plane offsets spreading the padded box over
  more than max(10 x nodes read, 1e6) nodes (**the agent's bound**). 56's TRE parts: already checked since P7;
  added RSMAPB NISAP = NISAPR + NISAPC and RSMECB's original parameter count against its subgroups. 79:
  `VicarFile::open_unit` refuses RECSIZE != NBB + NS (NB for BIP) x pixel size, freeing the unit. 77:
  `vicar_lite_file.cc` reads GeoTIFF keys and tags with `parse_int`/`parse_double`, naming file and label; a bad one
  means no map info (a non numeric GTRASTERTYPEGEOKEY used to read as pixel is area). 76 (D10): **rules library
  edit**, `cxx_python_rules/lib/serialize_function.cc` checks an XML archive ends with `</geocal_object>` and
  `</boost_serialization>` before parsing (`serialize_read_generic` reads the decompressed file into memory first);
  bullet added to §12 of the modernization plan (copy to the skeleton, then cxx-python-rules).
  **Intended number changes:** none for valid input.
  Checks: `check_all.sh` ok, installcheck 2482 passed, 288 skipped, 22 xfailed (10 marks off), mypy clean. Finders
  (`0076`, `0091` rerun by the plan's session; `damage.py` cases) raise with named fields. Downstream: EMIT and
  ECOSTRESS use no DES or RSM class; their VICAR files are consistent; ECOSTRESS builds, archive 9 ok.
  Seen, not fixed (P16's list): `VicarFile::open_unit`'s other throws leak the unit; `vicar_ogr.cc`'s tag loops
  `substr(npos)` (out_of_range without the file); RSMECB's time correlation flag and NSEG unchecked (unused).

* **P13 and P14 done (2026-12-01, an Opus sub-agent; `5ea704c9c` to `9b31a123b`, 8 commits).** 33 (empty area
  False, negative raises), 35 (`intersect_start_length` resolution finite and > 0, every DEM), 42
  (`SpiceKeplerOrbit` range), 45 (`SubRasterImage.read_double`, `VicarLiteFile` block reads, naming the file), 56's six
  (`SubRasterImage` negative size; `CameraRadialDistortionAndTransform` shapes and bin mode >= 1; `SpotOrbit` >= 2
  points; `OrbitArray` >= 1; `GdalRasterImage` copy band; `PosCsephb` and `ConstantSpacingTimeTable` already raised),
  140 (percentile 100 gives the largest difference, as numpy; under 2x2 raises), 156 (`AutoDerivative` compound and
  binary operators and `jacobian()` raise for mixed gradient sizes, constants still combine; `ArrayAd_double_N`
  binds only its own rank's constructor and `resize`, 32 bindings removed, other ranks are a `TypeError`; checked by
  the plan's session), 185 (the 0.02 `ImageCoordinate ==` tolerance documented: deliberate since 2015,
  `1cd3e3f72`), 186 (`MaterialDetect` sizes and the IBIS file). P14: 161 (`ThreadErrors` in
  `unit_test_support.h` for the five sites plus two; `with_kernel_reset` replaces the `struct Reset` destructors;
  `k26` under strace: no terminate). Upstream report texts in `claude_notes/phase11_upstream_reports.md` (VICAR RTL
  80 and 73, plugin 11b; not posted: the maintainer sends them); the 1.x recipe pin should be
  `vicar-gdalplugin >=1.14` in `afids-conda-package/geocal/recipe.yaml` host (l.76) and run (l.105), as `geocal-2`.
  19, 78, 81 recorded only.
  **Intended number changes:** none for input that worked; `linear_gradient_bad_pixel_detection` at percentile
  >= ~99.98 returns where it raised; side effect, `FeatureDetector::ip_grid` gives no point for an empty cell.
  Checks: `check_all.sh` ok (225/225), installcheck 2502 passed, 288 skipped, 2 xfailed, mypy clean. Downstream:
  EMIT and ECOSTRESS use these with valid sizes; ECOSTRESS builds, archive 9 ok.
  For the maintainer: `RpcImage::set_ref_img` raises when the reference image doesn't cover the new one (it went on
  with a negative size). About 40 other test thread bodies in 25 files have no `try` (a `ThreadErrors` sweep; P16).
  Seen, not fixed (P16's list): `CameraRadialDistortionAndTransform` keeps `ccd_off_`/`ccd_cen_` by reference;
  `OrbitArray` doesn't check the position and attitude ranges overlap; two debug `print`s in
  `_bad_pixel_detection_python`; `kernel_data_array_long` test doesn't reset its kernel.

* **P15 before rifle done (2026-12-01, an Opus sub-agent; `553a46a25` to `e418137ee`, 6 commits).** 71 and 157
  (`isis_to_igc.py`): HiRISE and LRO NAC subsets start at their first line's time (`tstart += sline * tspace`); CTX,
  LRO NAC and HiRISE subsets start at their first sample (new `_subset_camera`: the camera itself for a full width
  subset, else a `SubCamera`; out of range raises); LRO NAC no longer ignores the subset's samples, a HiRISE sample
  subset works (raised), GLAS focal lengths from the full camera; `mars_igc.py` uses all four subset values.
  157 (`isis_support.py`): `read_kernel_from_isis` skips only "Table" entries (new exported
  `kernel_list_from_isis_label`); `find_isis_kernel_file` uses `curl -fsSL`, a failed download removes the partial
  file and raises. Stand-in tests `bug_hunt_p15_test.py` (15; 13 fail on the old python, checked by the plan's
  session). 137: documentation only, as decided ("Start zenith angle", the azimuth convention stated), the unit test
  checks signed ENU components for two azimuths and both signs. 138: new
  `MspiParaxialTransform(const MspiConfigFile&, file_name)`, `MspiCamera::read_config_file` builds it from the
  merged configuration. 139: `l1b1_file_name` is the time table's; `band(B)` range checks, switches the L1B1 row
  (file resizes, keeps `max_l1b1_line`: `AirMspiL1b1File` class version 1, 0 loads), the time table rereads, the
  image is remade, and the Ipi's time range is set (new public `Ipi::time_range(Tmin, Tmax)`, bound); `AirMspiOrbit`
  has a `gimbal` getter/setter and now notifies its own observers on a gimbal change; `AirMspiIgc`'s second
  constructor and `AirMspiIgcCollection::set_gimbal` set the orbit's gimbal (**side effect: changes the orbit the
  caller passed**, documented; **kept, maintainer 2026-12-01**). Golden AirMspi archives remade.
  **MSPI compiled on frenchpeas for the first time** (`claude_notes/mspi_shared_frenchpeas_build.md`; the MSPI-Shared
  install is in the scratchpad, so it goes if `/tmp` is cleaned): `build-mspi-shared` check 225/225 with every MSPI
  suite, clang-tidy clean on the MSPI files; python with the preload 2509 passed, 23 failed (all preload
  subprocess failures), 273 skipped. The test L1B1 file's rows all have the same times, so the time table part of
  139 is checked only on rifle.
  **Intended number changes:** ISIS HiRISE and LRO NAC line subsets move by `sline*tspace` (rifle: 832 m, 3374 m);
  CTX and LRO NAC sample subsets by the first sample (CTX 1105 m), an LRO NAC subset is `subset[3]` wide; kernel lists
  gain `pck00009.tpc` (loads before `mars_iau2000`, rifle confirms no move); `MspiCamera` with an extra file setting
  Y0 or coefficients; `AirMspiIgc` after `band = B`; a different gimbal given to `AirMspiIgc` or the collection; an
  `AirMspiOrbit` gimbal parameter change now reaches the Ipi caches (results after a gimbal fit may change where
  they were stale).
  Checks: `check_all.sh` ok (225/225), installcheck 2517 passed, 288 skipped, 2 xfailed, mypy and ruff clean.
  Downstream: EMIT and ECOSTRESS use none of these; ECOSTRESS builds against the new `ipi.h`, archive 9 ok.
  Seen, not fixed (P16's list): `HrscIsisToIgc` is a copy of the CTX handler (MRO clock, `ctx_camera`, "TODO");
  `LroWacIsisToIgc` ignores the subset's samples; the HiRISE handler calls `hirise_camera(ccd)` without the
  summing mode, so a binned image raises; `AirMspiL1b1File::read_tile` always reads field "I" (a Q or U row after a
  band change can't be read); an `AirMspiL1b1` made earlier from a shared file keeps its old size after a row
  change (documented); doxygen warnings in `ifstream_cs.cc`. (LRO NAC `SpatialSumming` timing is K53.)

* **K15 and K17 done (2026-12-01, the plan's session; `2952647fc`).** K15: `TiePointCollectPicmtch` converts the
  second image's match to ground with the second surface image (`img1.ground_coordinate(sic2)` was right only when
  both surface images are on one map, as the generated ones are); the constructor reads `surface_image_fname` by
  image index (it tested positions 0 and 1); a list too short for the indexes raises `ValueError`; no surface image
  and no `map_info` against a reference image raises a clear error (was `UnboundLocalError`). K17: new
  `isis_support._run_spiceinit`, a failed `spiceinit web=true` (CTX, HiRISE, LRO NAC, LRO WAC without local
  kernels) raises a `RuntimeError` naming the ISIS web service; the LRO WAC link uses the bare cube name and
  `DummyPdsToIsis` an absolute target, so both resolve outside the current directory. No change to whether the web
  is used. Tests `bug_hunt_k15_k17_test.py` (8, stand-ins for picmtch5 and ISIS; all fail on the old code);
  `tie_point_collect_picmtch_test.py` (real picmtch5) passes. **Intended number changes:** image to image picmtch
  tie points when the two given surface images are on different maps (EMIT uses the reference image mode, index
  by scene, unchanged). Installcheck 2525 passed, 288 skipped, 2 xfailed; mypy, ruff clean. Rifle: K17's offline message on a PDS conversion, if convenient.

* **P16 (part), the `ThreadErrors` sweep, done (2026-12-01, an Opus sub-agent; `8da7b6c67`, `7f893bbe5`).** Every
  `std::thread` body in 23 C++ test files goes through `errs.wrap` with `errs.rethrow()` after the join; where
  threads wait on each other (latches, flags in `ogr_coordinate`, `per_thread`, `shared_tile_cache`,
  `geocal_thread_pool`), a failing thread releases the others first, so a failure can't hang. Left alone: the three
  `catch(...)` counting sites (`tle_orbit`, `spice_helper:623`, `rsm_id`), the seven P14 sites, ThreadPool task
  lambdas (the pool rethrows on `wait_tasks_finish`); no OpenMP or `std::async` in the tests. No test checks
  anything different. Demonstrated with temporary throws in three bodies (fails with the message, no abort or hang;
  `scratchpad/p16a/demo.log`). `check_all.sh` ok, 225/225; the two `lib/Mspi` edits compiled and their suites pass
  in frenchpeas's build-mspi-shared (checked by the plan's session).
  Seen, not fixed (P16's list): the three `catch(...)` sites throw the message away; a throw on the main thread
  between start and join would still terminate (`~thread`); several pool tests restore `number_thread` by hand,
  so a throw skips the restore (ipi and igc_map_projected use RAII).

* **Rifle's second December session merged (2026-12-01, `40278d732`; `claude_notes/rifle_session_dec2026_2.md`).**
  Env matched to the lock (rifle's was older than the plugin and expat: also cspice and the afids rebuilds).
  build-pixi check 225/225, installcheck 2599 passed / 0 failed (`test_f84` passes). Everything the brief listed came
  out as expected: the grid RSM against MSP 0.158 m to 4.5 mm, `rp3`/`ms_rp3` fit and agree to 4 mm, INTORD honoured,
  D5 refuses no real RSM or RPC, MSP puts RPC (0, 0) at the pixel centre (geocal's convention; no IGEOLO vote), ISIS
  subsets 0 to 0.2 mm (were 832 m to 3.4 km), `pck00009` loaded with no ground change, the MSPI checks (124, 132,
  137, 138, 139, ThreadErrors) pass, real-scene checks show only intended changes (1.28 segfaults on the
  `MemoryMultiBand` case 2.0 fixes). The brief's "every cube True" for 157 was wrong for the Mars cubes (a single
  scalar entry, never dropped). New findings 207 to 211 and 186 (a segfault), with the maintainer's decisions in the
  session file: 186 fix, 207 document, 208 comment only (MSP's order 2 y window is wrong, geocal is right), 209 fix
  (plane order), 210 option b, 211 option b; no reports outside JPL; the 1.28/2.0 `tp_collect` 96/98 and
  `dem_generate` 3 cm differences **accepted, not traced** (removed from P16). Rifle fixed a `-Wshadow` in
  `orbit_array_test.cc` from P13 (the maintainer approved). Fixes for 186 and 207 to 211: the "P15 after rifle"
  batch (an Opus sub-agent, running).

* **P15 after rifle done (2026-12-01, an Opus sub-agent; `91e484763` to `5cf980a63`, 9 commits).** 186:
  `msp_model_list` raises "Could not find the MSP plugin" (was a segfault). 207: `MspiCamera` documents the current
  format only, and a missing `sample_pitch`/`row_numbers`/`X0`/`Y0` names the file and says it may be the old
  `origin<row>` format (MSPI suites pass in frenchpeas's build-mspi-shared). 208: `rsm_grid.cc`'s comment says what MSP
  does (no code change). 210: `RsmImageGroundConnection` without an image takes FULLR/FULLC, else one past the RSM's
  last line/sample (NGA `i_6130a`: 10246 x 10059, `generate_rpc` then works); `generate_rpc` refuses an empty image.
  211: `IgcMsp` takes NROWS/NCOLS from the NITF image subheader through GDAL, in python (`msp.cc` can't link GDAL;
  pynitf would run geocal's RSM hooks); falls back to MSP's size for a non-NITF. 209: **the cause is pynitf**
  (`prepare_tre_write` first-fit into IXSHD then UDID, which precedes IXSHD in the file, then the overflow DES; reads
  put the DES first). Maintainer decided option (a): fixed in a local pynitf clone, `/data2/smythdata/pynitf` branch
  `tre_order` `00760ed` (from tag 1.16; not pushed): fill IXSHD in order, everything from the first TRE that doesn't
  fit goes to the overflow DES, UDID/UDHD no longer filled, reads header data then DES; pynitf test
  `test_tre_overflow_order`, its suite 128 passed. geocal: `test_rsm_grid_plane_tre_order`, strict xfail while pynitf <
  1.17 (passes with the clone on PYTHONPATH, checked by the plan's session). **Maintainer:** confirm "UDID no longer
  filled" (a deviation from "fill in file order", which would put TREs in UDID first in every file), merge and push,
  release pynitf 1.17, rebuild the conda package, env update (gotcha 11), then drop the xfail.
  Checks: `check_all.sh` ok, 225/225, installcheck 2528 passed, 291 skipped, 3 xfailed, mypy clean.
  **Intended number changes:** `IgcMsp` size (Dallas 3744 x 5616, was 4390 x 6030); `RsmImageGroundConnection`
  without an image, 0 x 0 to the RSM's size. Downstream: EMIT and ECOSTRESS use none of these.
  Plan's session after: the `rsm_sample_data` fixtures also look in `/data2/smythdata/SampleRsm`, so the NGA tests run
  on frenchpeas (`geocal_nitf_rsm_test.py`, `bug_hunt_p07_test.py`: 69 passed, 11 skipped for MSP).
  **Rifle (next visit):** build-pixi `make -j 20 all`, `make install`; `tests/unit/igc_msp_test.py` (6 tests run);
  `0219_msp_model_list_unknown.py NoSuchPlugin` prints RAISED; `p17r_msp/sz.py` gives 3744 x 5616 for the Dallas RPC;
  `geocal_nitf_rsm_test.py` on `/bigdata`.
* **P16 end checks run (2026-12-01, an Opus sub-agent, at `052643f71`; outputs `geocal-build/bug_hunt_fix2/p16_*`).**
  `check_all.sh --clean` over the six builds all ok (warnings 0 new, golden, ECOSTRESS 9 ok, lint, binding sweeps 8
  accepted). installcheck in pixi, asan and clang identical: 2535 passed, 283 skipped, 4 xfailed (the NGA samples now
  found here: `test_rsm_sample_file_e` xfails on pynitf; the two 84 GTiff tests; 209's plane order). mypy clean.
  `compare_pytest` against plan 1's C7: all changes explained (Fftw to Fft2d rename, 113's test id, new tests).
  `api_compare` and `expected_changes` (`8de848d2b..`): nothing unrecorded. Typed probe (asan, plain and
  `BH_DROP_ROOT=1`) identical, no lifetime crash; D5's fits are very slow under asan (not a defect). fptrap: `rsm`
  stopped trapping; two new traps are Phase 11 tests feeding NaN on purpose (`gdal_dem/nan_no_data`,
  `simple_dem/intersect_resolution`), accepted. Conformance failures 38 to 6. DES fuzz 0 failures; `fault.py` 641
  experiments, 0 crash (many before), 0 hang. The load ran high once (a judging sub-agent started its own oracle run
  and fuzz build beside a `-j 12` build); rerun one heavy job at a time.
  **Found:** a regression from 174 (`footprint_geometry` raises on time table connections: it asks for line -0.5);
  finding 30 regressed (`RsmGrid.tre_string` lost its docstring, `08e9aced2`); 179 was never put in a step; the
  DatumGeoid96 south pole varies with longitude (0.11 m, 166's clamp); `MemoryRasterImageFloat(int, int)`
  uninitialized; a possible `MspiCamera` round trip problem (f171); D7a/D7d rows missing from
  `conform_accepted.tsv`. All go to P16 fix batch A (E1 to E7). Finder programs out of date with recorded changes
  (f102, f107, f132, ...) left as they are.
* **P16 "seen, not fixed" (2026-12-01):** `bug_hunt_p16_seen_not_fixed.md` (65 items, `dfe9c39bf`); the maintainer's
  decisions in `bug_hunt_p16_decisions.md` (`990be5f04`; S49, S51, S52 confirmed "fix", not refuse). Two fix batches:
  A (C++ rows, documentation rows, E1 to E7), then B (python, ISIS, MSPI, pickles). **Rifle (maintainer): one session
  after both batches**, with the P15 checks above, rifle's own end-check run, and B's real data checks.
* **P16 batch A done (2026-12-02, an Opus sub-agent; `b34f41c5a` to `345174127`, 21 commits).** E1: the rolling
  shutter time table takes lines -1 to max+1 like the others (D2), and `footprint_geometry` falls back to the corner
  pixel centre for a corner the connection refuses (the Ipi golden orbit starts at line 0's time). E2: `tre_string`'s
  docstring back, and `test_docstring_from_cc_every_method` over four classes. E3 (179): `MapReprojectedImage`'s
  averaging from the jacobian of the map transform (k69: 1 x 1 at every angle). E4: one value at each pole of
  `DatumGeoid96`. E5: `MemoryRasterImageFloat(int, int)`, `ArrayAd`'s sized constructors, `DemMatch` counts start at 0.
  E6: not a bug (the test configs' forward and inverse MSPI transforms aren't fitted to each other). E7: D7a/D7d rows
  accepted. S rows fixed: S1 (`MemoryMultiBand` int or double, `is_real`, `data_double`; class version 1), S5, S7
  (`restore_parameter`), S8 (class version 1), S15, S16, S19, S23 (only a start at or past 180 is shifted: the tile
  code subsets at -0.5), S27, S30/S31 (leak shown: 1000 failed opens exhaust the units), S33, S37, S38, S39, S43, S45,
  S44's test. Documented: S9/S47/S48, S12, S21, S3, S4, S6, S11, S17, S18, S20, S28/S29, S32, S54. Checks:
  `check_all.sh` all ok, installcheck 2549 passed, 283 skipped, 4 xfailed, mypy clean. Plan's session: the P16 tests
  pass; **S15 as written makes a region partly outside the mask `True` even when its inside part is unmasked**, which
  contradicts "true means all masked" in `GroundMask`'s comment; asked the maintainer.
  1.28: E1, E3, E4, E5, S1, S5, S7, S8, S15, S16, S19, S23, S30/S31, S33, S37, S38, S39, S43, S45; number changes
  for D13 (maintainer to decide): E3 (rotated maps), S1, S15, E4. Downstream: ECOSTRESS `l1b_proj.py:186`, `:199`
  reprojects to a rotated `res.map_info`, so E3 changes its averaging (land/water threshold): rifle on a real
  granule. Seen, not fixed: the VICAR RTL's `IBISFileUnit` leaks an IBIS id for a non VICAR file (upstream, D11);
  S44's two argument ambiguity; conformance 34/17 and the SpiceKeplerOrbit tolerance; `swig_smoke_table.py`'s
  `Vector_*` could now test pickling.
* **P16 batch B done (2026-12-02, an Opus sub-agent; `451c3d36c` to `37749d3a0`, 10 commits).** S26: `dynamic_range`
  and `glas_gfm_covariance` are C++ members of `ImageGroundConnection` (class version 2; 16 golden archives, the
  AirMspiIgc one and the ECOSTRESS manifest remade; the stub types the covariance `Any`, see `geocal_nb_extras.h`).
  S25: the three connections pickle the ids, dynamic range and covariance (old pickles load). S42 (`tp_collect`), S46,
  S57 (`without_builds.sh` unsets `GDAL_PAM_ENABLED`; not rerun), S59, S56 (`test_f110_section_fit_ignores_outside`),
  S52 (`AirMspiL1b1File` reads the swath's field: Q, U, else I), F5 (`rpc` on a read only `GdalRasterImage` raises;
  `IbisFile` flushes before it pickles), S50 (WAC sample subset), S51 (HiRISE summing and TDI from the label: **the
  handler always used TDI 128, so other TDI cubes were off by (128 - TDI)/2 lines**), S49 (HRSC nadir channel:
  registered, line times from the `LineScanTimes` table, `hrsc_camera()`, MEX orbit; other channels and summing
  raise, geocal has no camera for them; the half line convention is unchecked against ISIS), S60's release note.
  Checks: `check_all.sh` all ok, installcheck 2564 passed, 283 skipped, 4 xfailed, mypy and ruff clean,
  build-mspi-shared 225/225 and its python tests 28 passed. Plan's session: the P16 tests pass (24).
  1.28: S42, S50, S51, F5's two; not S25, S26, S52, S49 (maintainer to decide for S49 and S52), test/doc rows.
  D13 number change: HiRISE TDI not 128. Seen, not fixed: `AirMspiIgc`, `IsisIgc`, `SpiceIgc`, `IgcMsp` pickle
  without the GLAS/GFM values; `map_info` set on a read only `GdalRasterImage` doesn't raise; `read_tile` opens three
  readers per tile; `make lint` doesn't see the `HAVE_MSPI_SHARED` branches.
* **P17 part 1 done (2026-12-02, an Opus sub-agent; on `maintain_1.28`, `1d41dbb4e` to `656f96b64`, 16 commits, not
  pushed): §8's P2 to P9, under D13 (only fixes that change no result for valid input).** Ported: 51 (comment), 46
  (NaN gradient becomes 0), 145 (guarded: the singularity free form only where the old one is 0/0, so no other
  velocity changes, unlike 2.0), 49 (only the case that raised), 98, 103, 104, 105, 109 (round off tolerance; snap
  only where it was NaN), 140, 163, 99, 133 and 56's `DidDatum` part (out of range inputs only), 135 (lite reads fall
  back to the RTL), 121, 89, 84 (ENVI test: the 1.28 env's VICAR plugin aborts on a write error, `terminate` through
  GDAL), 85's read error, 131's `U_FORMAT` part, 69, 55 (`GdalMultiBand` serialization), 153. Held for D13 (number
  changes, maintainer to decide): P2/D6 52, 53, 118, 136, 152; P4 60, 95, 96, 100, 58, 119, 156, 90, 123, 102, 63,
  120, 48's date line, 61 (`to_utm(180)`), 101; P5 36, 37, 39, 40, 41, 43, 50, 57, 62, 141, 143, 144, 149, 154, 59's
  callers; P6 31, 64, 65, 66, 142, 124, 126, 128, 131's f197 part; P7 68, 72, 158, 106, 107, 108, 110, 109's z range;
  P8 129, 130, 134, 125, 85's gimbal keys, 135's VAX part; P9 67, 70, 97, 148. Not ported: 111 (SWIG 1.28 doesn't bind
  `add_image`, so the NPART check would make every python RSMDCA `tre_string` raise), 54 (C++ id members and archive
  versions, too different for 1.28), and §8's "doesn't go" rows. Tests: `python/tests/unit/bug_hunt_backport2_test.py`
  (24) and C++ cases; gcc 15.2 and gcc 11.2 both C++ no errors, python 237 passed, 81 skipped (batch 6: 186/81); no
  new warnings. Plan's session: spot checked the commits and 145's guard.
* **P17 part 2 done (2026-12-02, an Opus sub-agent; `maintain_1.28` `cfd9c21fd` to `5e0855587`, 17 commits, not
  pushed): §8's P10 to P13, 159's two old siblings, the P15 and P16 1.28 lists, under D13.** Ported: P10 32, 74, 75,
  83, 127, 151, 155, 170, 116's python `extend`; P11 82, 86, 150, 132, 146, 147, 160 (C++), 102 K8 and K10, 185's
  QuickBird `.ATT` name; P12 91, 92 (TNUMRD/TNUMCD and length checks; 1.28 already refuses plane offsets), 56's TRE
  parts, 79, 77, 76; P13 33, 35, 42, 45, 56's six sizes, 140, 156 (AutoDerivative), 185 (doc), 186 (MaterialDetect);
  159's `Rpc::fit` and SBA sigmas; P15 157 (download), 137 (comments), 207, 186 (`msp_model_list`, not compiled
  here: rifle), 210's `generate_rpc` check; P16 E5, S5, S16, S30/S31, S33, S37, S38, S39, S43, S45, F5's `IbisFile`
  part. Held for D13: 156 OgrWrapper (EPSG:4732 Mars becomes Earth); 185's `kernel_data_array_double` (over 1000
  values), `TiePointCollection.data_array`, `#` in quoted MSPI config values; P15 71 (ISIS subsets move, up to
  3374 m), 157's kernel list, 138, 139, 210's RSM connection size, 211 (IgcMsp size), K15; P16 S7, S8, S19, S23, S50
  (the plan listed it for 1.28, but it moves WAC ground positions), F5's `set_rpc` (1.28 with PAM stores the RPC in
  `.aux.xml`, which works), and E3, E4, S1, S15, S51. Not ported: 102 K11 (stops writing the diagnostic files: a
  behaviour change), 156's `ArrayAd` `static_assert`s (break the SWIG instantiation), K17 (changes the exception
  type), 208 (no RSMGGA orders in 1.28), 209 (pynitf), E1 (174's regression, not in 1.28), S42 (1.28's output may be
  `file:key` in a shelve, so the existence check would stop `--add-tp`), §8's "doesn't go" rows; S49 and S52 await
  the maintainer. Seen: 1.28's `CalcRasterMultiBand::read_double` updated its cache key before its range check
  (stale data after a failed read; K10's reorder fixes it); `GdalBase::raster_band_` was uninitialized until
  `initialize()`. Tests: 73 more python cases (97 in `bug_hunt_backport2_test.py`) and C++ cases; gcc 15.2 and 11.2
  both C++ no errors, python 309 passed, 81 skipped; no new warnings. Recorded as batch 8 in the progress log's
  "Backports to `maintain_1.28`". **P17 done; the held list waits for the maintainer (D13).**
