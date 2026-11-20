# Phase 10: fix plan for the cheap steps' findings (fix batch 1)

Written 2026-11-19 by the plan's session (Opus), from `bug_hunt_findings.md` §2 (findings 1 to 20, by the Fable
session geocal-repo-a6, at tree `7b48e822`). Plan §0.12 decision B: these are fixed before Phase 7a, with backport
batch 6. Phase 10's later steps keep the rule of fixing after F13.

The finder (geocal-repo-a6) confirms each fix by rerunning its program in `script/bug_hunt/findings/` (step C7).

## 1. The findings, grouped

| Group | Findings | Kind |
|---|---|---|
| Lifetimes | 1, 2 | Crash on valid python (a C++ reference to an object nothing keeps alive) |
| Wrong results on valid input | 7, 8, 9, 10, 13, 14 | Old |
| Regressions | 12, 17 | New in 2.0 |
| Environment | 11, 16; 13 tests that assume English error text; `undefined_names_test.py` needs a writable directory | Old |
| API | 18, 20 | Old |
| Invalid input | 3, 4, 5, 6, 15 | Old; decision 5 says record, don't chase (see decision D6) |
| Leak on a failed load | 19 | Old, small, error path |

## 2. Decisions for the maintainer

**Decided 2026-11-19: the maintainer accepted all eight recommendations (D1 as revised after review R1; D4 with
the `.` rule).**

| # | Decision | Recommendation |
|---|---|---|
| D1 | Finding 9: what `reference_surface_intersect_approximate` does when the look vector misses the surface, or points away from it | **Raise, in every coordinate class, as `Ecr` already does, for a miss; and for the root behind the observer only when the observer is outside the surface.** (Changed after review R1: `Dem::intersect` calls it with `Max_height`, so an observer below 9000 m is inside that surface and the root behind it is used for its distance; that is right and stays.) The callers already work with `Ecr`'s error; `Ipi`'s `false_root` has no `try`, so for `PlanetFixed` a NaN it used to take becomes an error (a C0 test there) |
| D2 | Finding 10: is `DoughnutAverage.cvdnorm`'s band 0 based or 1 based | **1 based, as the code reads it** (`band - 1`, `band == 1`): the check becomes bands 1 to `number_band()`, so 0 raises and 2 becomes allowed. Every user passes 1. Band 2 has no caller or test: C0 adds one that pins what it returns (input band 1, no doughnut difference), read against the code's comment |
| D3 | Finding 12: how a library error becomes picklable | **Make the `GeoCalException` object picklable** (rebuilt from its message and stack trace text), so `cpp_exception` stays and `multiprocessing` delivers the `RuntimeError` with its text. The other way, dropping `cpp_exception`, changes the API that `exception_stacktrace_test.py` uses. In the rules library, so it goes to the skeleton too (§11.2 row exists) |
| D4 | Finding 11(a): the VICAR library formats `label_set`'s double under the process locale | **VICAR labels always use `.` for decimals: a comma is wrong, not an alternative (maintainer, 2026-11-19).** The locale is fixed for these calls, not taken from the user. **Switch the thread to the C locale (`uselocale`; it uses `.` like a US locale, and unlike `en_US` it exists on every system) around the VICAR library's label calls** in `vicar_file.cc`, reading as well as writing, and around `zvp` and IBIS text conversion if they go through the locale; remove the two `BOOST_LEXICAL_CAST_ASSUME_C_LOCALE` defines that do nothing. `uselocale` is per thread, so it is safe for Phase 8. Finding 11(b) is the GDAL plugin's, another repository (§12); 11's third part (`test_synthetic_hdf4` 7.7 lines off under the locale) is located in C4 or carried as open |
| D5 | Finding 20: arguments accepted and ignored | **Use the argument where the intent is clear, otherwise raise when a caller passes a value other than the default**, case by case: `IgcMsp.ground_coordinate` uses its DEM; `_create_image_chip` passes `error_threshold` on; `TiePointCollect`'s `use_intersection` and the ISIS `min_height`/`max_height` are read against the 1.28 history to see what they were meant to do. The `ic1 = None` slip and `tre_struct.py`'s `__get__` are fixed |
| D6 | The invalid-input findings 3, 4, 5, 6, 15 | **Fix them**: each is a single check (key number, label name length, pixel range, tiles of at least 1 line, IBIS band numbers, string key type, subset indexes), and they are already found. Decision 5 was about not searching for more of this kind |
| D7 | Finding 19, the leak when an archive's object fails to load | **Leave it**, recorded: it is inside Boost.Serialization's pointer loading, it is small and on an error path, and pass 2 §3.13 (`director_load`) is the same question; take both together in the skeleton |
| D8 | Backport batch 6 to `maintain_1.28` | **Every fix of an old finding except 18** (a new binding), **1 and 2** (their C++ fixes need `weak_from_this`, which 1.28's `GenericObject` lacks; recorded for 1.28. Finding 2 was to be a `keep_alive` in the binding; that is fragile with `nb::new_`, so it became the same C++ fix as 1) **and D1's change from NaN to an error** (in 1.28 only the root behind an observer outside the surface is rejected). 12 and 17 are 2.0 only |

## 3. Intended behavior changes (for `RELEASE_NOTES_2.0.md`)

* `reference_surface_intersect_approximate` raises when the look vector misses the surface or points away from it,
  for every coordinate class (D1).
* `DoughnutAverage.cvdnorm` takes bands 1 to `number_band()`; band 0 raises (D2).
* A library error raised in a `multiprocessing` worker reaches the parent as the `RuntimeError` (D3).
* `QuickBirdTimeTable.time(ic)` returns `(Time, FrameCoordinate)`, like every other time table (17).
* `RasterImage.write(line, sample, value)` takes a float value (18).
* `MapInfo()` and an unfitted `RsmGrid` hold defined values (zero for the transform; NaN or zero for the grid,
  chosen in C2) (13, 14).
* `VicarInterface` makes its temporary directory in the system temporary directory, not the current one (16).
* The arguments of D5 are used, or raise when given.
* The checks of D6: what crashed or returned garbage now raises.

## 4. Steps

**C0. Baseline.** With the additions of §6 "C0 and C7". A test per finding, from its program, as a strict `xfail` (python,
`python/tests/unit/bug_hunt_fix1_test.py`) or a failing C++ test case next to the class's tests; each checked to
fail for its own reason. For 12, a `multiprocessing` pool test. For 11, a test that runs in a child process with a
German locale built with `localedef` (review pass 1's method), skipped if `localedef` is missing. For 1 and 2, the
tests drop the parent and collect garbage; they are also run in the sanitizer build in C7.

**C1. Lifetimes (1, 2).** 1 in C++ (review R4: `keep_alive` on the methods doesn't cover a band taken from the
multi band image): `RasterImageWrapClosest` and `RasterImageWrapMaterial` hold a `shared_ptr<const
MaterialDetect>` from `weak_from_this()`, which covers every path. 2: `nb::keep_alive<1, 2>()` on
`RasterImageTileIterator`'s constructor (C++ callers own their objects as before). Then the sweep of `bug_hunt_findings.md` §4: the 25 reference members in `lib/` (`IbisColumn`'s `IbisFile`,
`AutoDerivativeRef`, `ThreadPool`'s helper first), each checked for a binding that hands python an object holding
one; fix what it finds the same way.

**C2. Wrong results (7, 8, 9, 10, 13, 14).**
* 7: `PosExportOrbit::init` processes the first line once, and the first point gets the first interval's
  velocity (review R3: once alone leaves it zero). Also: two lines with the same time raise instead of giving NaN,
  and the last line of a file without a final newline is read (a test for each).
* 8: the casts on the operands, before any product (review R2: `sqr` and `tsub * templ` overflow per element
  above 46340): `sum(sqr(cast<double>(templ)))`, `sum(cast<double>(tsub) * cast<double>(templ))`, and `mean`
  over `double` too. Check `CcorrLsmMatcher` and the other matchers for the same `int` arithmetic. Test with
  values of 60000.
* 9: D1, in `eci.cc`, `eci_tod.cc`, `eci_tod_burl.cc`, `planet_coordinate.cc` (two) and `ecr.cc` (the root behind
  the observer).
* 10: D2.
* 13: `MapInfo()` sets `param` to zero; 14: `RsmGrid`'s sized constructor fills its arrays.

**C3. Regressions (12, 17).** D3 in `cxx_python_rules_nb.h`; 17: `QuickBirdTimeTable.time(Ic)` bound as a
function returning the pair, as the other time tables' bindings do.

**C4. Environment (11, 16, tests).** D4. 16: `tempfile.mkdtemp()` without `dir`, the pipe closed, the three pools
closed (`with`). The 13 tests that match English system error text match the text of `os.strerror(errno.X)`
instead; `undefined_names_test.py` runs ruff with `--no-cache`.

**C5. API (18, 20).** 18: bind `write(int, int, double)` before the `int` form (the re-review's rule: the `double`
overload first, so a float isn't refused). 20: D5.

**C6. Invalid input (3, 4, 5, 6, 15).** D6: the checks, each with its test. Finding 5's `read_int`/`read_double`
are inline per pixel under every height lookup: check in `VicarLiteDem::elevation` (where python enters), or
measure a DEM heavy test before and after a check in the reader.

**C7. End checks.** `check_all.sh --clean` over the six builds; `make installcheck` in build-pixi, build-asan and
build-clang; `compare_pytest.py` against B6's results; `make mypy`. The finder reruns every finding program (each
gives the right answer or the error under 2.0), the typed probe in the sanitizer build, and the python tests under
the German locale (the tests that still fail because of the GDAL plugin, 11b, named in advance) and from a
read-only directory (F1 rows 7), and the further reruns of §6 "C0 and C7" (traps, the whole valgrind and leak
runs, `api_compare`, the `drop_root` probe over every class reached through another, `MALLOC_PERTURB_`,
`expected_changes` over the batch). A rifle run (a fourth Phase 6 style run, short), which also tests D5's
`IgcMsp` and ISIS parts.

**C8. Backport batch 6** (D8), with the tests, built with gcc 15.2 and gcc 11.2 as before.

**C9.** `RELEASE_NOTES_2.0.md`; §11.2 rows (D3; the `keep_alive` pattern for objects that hold references); the
log; the plan's status.

## 5. Final table of checks

| Finding | Check after the fix |
|---|---|
| 1, 2 | Their tests pass in build-pixi and in the sanitizer build; the finder's programs and the probe show no use after free |
| 7 | The first point's velocity is finite and equals the first interval's |
| 8 | The pair matches at the same place with the values times 30 and with values up to 60000 |
| 9 | Every coordinate class raises for a miss, and for a look pointing away from outside the surface; `Dem.intersect` from below `Max_height` unchanged |
| 10 | Band 0 raises; band 1 unchanged |
| 11 | The label reads back as 1.5 under the German locale |
| 12 | A failing worker's `RuntimeError` reaches the parent with its message |
| 13, 14 | valgrind on `map_info` and `rsm_grid` suites: no uninitialized value |
| 16 | `vicar_wrap_test.py` passes from a read-only directory; no `ResourceWarning` under `PYTHONDEVMODE=1` |
| 17, 18 | `QuickBirdTimeTable.time(ic)` returns the pair; `write(1, 1, 1.5)` works |
| 20 | Each argument changes the result, or raises |
| 3, 4, 5, 6, 15 | Each raises a python exception, in the sanitizer build too |
| Tests | The python tests pass under the German locale, except the named plugin ones, and from a read-only directory |
| All | `check_all.sh` over the six builds; installcheck 3 builds; nothing unexpected in `compare_pytest`; mypy clean; rifle |

## 6. The finder's review (geocal-repo-a6, 2026-11-19, of the plan at `af68d6d9`)

Read against the code and the finding programs. Four points change what a step does (R1 to R4); the rest are
additions. Nothing here is decided: R1 changes D1's recommendation, so it is the maintainer's.

### Points that change a step

**R1. D1, "reject the root behind the observer", breaks `Dem.intersect` for an observer below `Max_height`.**
`Dem::intersect` (`dem.cc:36`) calls `Cf.reference_surface_intersect_approximate(Lv, Max_height)` with
`Max_height` 9000 m by default. For an observer below that height (a low aircraft, a camera on the ground) the
observer is *inside* the surface, the root the code takes is behind the observer, and `intersect` uses only its
distance as a starting length and then marches in either direction. That works today. Tried on the present tree:
an observer at 5000 m and at 100 m looking down, `SimpleDem` at 0, 2000 and 4000 m: `intersect` returns the right
height each time, and the function itself returns the point at 9000 m above the observer. With every negative
distance rejected, all of these raise.
The two cases are different and can be told apart: with the observer **outside** the surface (`dot(pci, pci) > 1`)
and both roots negative, the look points away and raising is right; with the observer **inside**, one root is
behind and one ahead, and the present answer must stay (or `Dem::intersect` must stop calling the function in that
case and start at length 0). Proposed: raise only for outside and behind; C0 gets a test of `Dem.intersect` from
below `Max_height` that passes before and after. The same goes for the 1.28 backport in D8, where this half is the
only part taken.
The miss half of D1 (raise instead of NaN in the five other classes) I see no reason against. One thing to know:
`Ipi`'s `false_root` (`ipi.cc:300`, `:499`) has no `try`; with NaN the comparison was false and the root was
accepted, now the error leaves `Ipi`. For `Ecr` that is already so. A C0 test with a `PlanetFixed` orbit and a
point near the limb would show whether a Mars `Ipi` call changes from a (wrong) answer to an error, which belongs
in the release notes if it does.

**R2. Finding 8: the cast has to be on the operands, not on the result.** `templ` and `tsub` are `Array<int, 2>`.
`sqr(templ)` overflows per element above 46340 (so for unsigned 16-bit data) and `tsub * templ` likewise, before
any sum. `sum(cast<double>(sqr(templ)))` would still be wrong; it must be `sum(sqr(cast<double>(templ)))` and
`sum(cast<double>(tsub) * cast<double>(templ))`, or the two windows converted to `double` arrays once. `mean()` of
an `int` array also sums in `int` (Blitz's sum type): it overflows for 16-bit data once a window has more than
32768 pixels, so cast there too. The check in §5 ("values times 30 and times 1000") is good; add one image with
values of 60000.

**R3. Finding 7: "process the first line once" gives the first point a velocity of zero, not a right one.**
`process_line` gives the first point `vel = {0, 0, 0}` on purpose (the map is empty) and the second pass over the
same line then overwrote it with 0/0. Processing it once leaves zero, which is finite and wrong, and does not meet
§5's own check ("matches the second point's"). The first point needs the velocity of the first interval (the
difference to the second point). Two more of the same kind in that function, for C2 to look at: two lines with the
same time give NaN again, and the loop tests `eof` before using the line, so a file without a final newline may
lose its last point (not tried).

**R4. Finding 1: `keep_alive` on the three methods does not cover the multi band form.**
`material_raster_image()` returns a `RasterImageMultiBandVariable` whose bands are the `CalcRaster` objects.
`img = md.material_raster_image.raster_image(0)`, then dropping `md` and the multi band object, leaves `img`
with the dangling reference: the band's python object has no tie to `md`. A fix in C++ covers every path: the two
wrapper classes hold a `std::shared_ptr<const MaterialDetect>` (from `weak_from_this().lock()`, with the plain
reference kept for an object nobody owns). `MaterialDetect` doesn't store the images, so no cycle. It also fixes
C++ callers. `GenericObject` only has `enable_shared_from_this` since Phase 6, so 1.28 needs its own answer, or 1
is left out of batch 6. C0's test for 1 should include the band taken from the multi band image, and the image
handed to a C++ holder with every python name dropped.
For 2, `keep_alive<1, 2>` on the constructor is enough: nothing else hands out the iterator.

### Smaller points

* **D2:** agreed that 1 based is what the code does. What `cvdnorm(2, ...)` should return is not established by
  any test or caller (it returns band 2 unchanged). Either write its test from the AFIDS definition or keep 2
  refused until someone needs it.
* **D3:** no reason against. Facts that help: python pickles an exception as its class, `args` and `__dict__`, so
  `cpp_exception` and `cpp_source` both travel; the translator stores `ExceptionT(e)`, the base class, so only
  `GeoCalException` itself needs pickling, not the subclasses. Test with `pickle` directly, `copy.copy`,
  `multiprocessing.Pool` and `concurrent.futures.ProcessPoolExecutor`, and for a subclass (`ConvergenceFailure`,
  `VicarException`).
* **D4:** no reason against `uselocale`. Scope: the finding shows the write (`zladd`); whether the VICAR library
  also *reads* a real label, a real parameter (`zvp`, for `VicarArgument`) or an ASCII IBIS column through the
  locale was not tried. C0 should have both directions (a file written under the C locale and read under the
  German one), and the guard should go around every VICAR library call that turns text into a number or back,
  not only the label writes.
* **Finding 11 has a third part the plan does not mention:** `air_mspi_igc_test.py::test_synthetic_hdf4` is 7.7
  lines off under the locale and was not located. Either locate it in C4 or carry it as open. And §5's "the python
  tests pass under the German locale" can't be met while the GDAL plugin (11b) is another repository's: the check
  should name the tests that are expected to still fail (the VICAR-through-GDAL ones, and the HDF4 one if left).
* **D5:** `IgcMsp` and the ISIS function can't be run on frenchpeas; their tests are for the rifle run.
* **D6, finding 5:** `read_int` and `read_double` are inline, per pixel, under every `VicarLiteDem` height lookup.
  Put the check where python enters (`VicarLiteDem::elevation`), or measure a DEM heavy test before and after.
* **§1:** finding 14 is invalid input by my table (a grid used before it is fitted), not valid; no effect on the
  steps.

### C0 and C7

C0, to add: `Dem.intersect` below `Max_height` (R1); values of 60000 for 8 (R2); the first two points' velocities
for 7 (R3); the band from the multi band image for 1 (R4); both directions for 11; pickling as above for 12.

C7, to rerun beyond what is listed (all are scripts in `script/bug_hunt/`, I run them):
* `cxx_suites.sh fptrap`: the `pos_export_orbit`, matcher and coordinate suites should stop trapping; the list
  of suites that trap must otherwise be the same 16 less those.
* `cxx_suites.sh valgrind` and `vgleak`, all suites, not only `map_info` and `rsm_grid`: the 13 with reports
  should become 11, and nothing new.
* `api_dump.py` and `api_compare.py`: findings 17 and 18 gone from sections C and F, and no new line anywhere
  (C1, C3 and C5 all touch bindings).
* The probe with `drop_root=True` in the sanitizer build over every class that has an object reached through
  another (105 today): this is C1's sweep done by machine, and it is the check that would have found 1 and 2.
* The python tests with `MALLOC_PERTURB_=165` (for 13, 14) and in random order with two seeds.
* `expected_changes.py` over the batch's commits: every changed expectation should be one this plan names.

## 7. The review taken in (2026-11-19, the plan's session)

R1 to R4 and the smaller points of §6 are in §2 (D1, D2, D4, D8) and §4 (C0, C1, C2, C6, C7). D1 changed, so the
maintainer decides it as revised. Finding 14 is invalid input, as §6 says.

## 8. Progress (2026-11-19, the plan's session)

* C0 to C6: `dfa66d98`, `0621dd1e`, `503b34b2`, `b213bb95` (finding 4's limit is the VICAR library's
  `MAX_STRING_SIZE`, 132, not 2048), `92536649`.
* C7 end checks at `92536649` (`geocal-build/bug_hunt_fix1/c7_*`): the six builds clean except lint; installcheck
  2055 passed in pixi, asan and clang, with 3 failures, all of `swig_smoke_test`'s `MaterialDetect` (its IBIS file had
  band numbers 0, which finding 1's check now rejects). Fixed with the lint findings in `df60c1bb`. Nothing else
  unexpected in `compare_pytest` against `rereview_fix/b6_pytest.xml`.
* C++ tests for findings 1, 2, 7, 8, 9, 13 and 14, as the finder asked, and the test pools in `with` blocks:
  `61672944`. C++ 215/215 in pixi and asan.
* **Finding 20's ISIS part needs no change.** `min_height` and `max_height` of the LRO WAC and NAC handlers
  (`isis_to_igc.py`) are the RSM settings of the interface every handler shares (`IsisToIgcHandleSet` passes the
  same keywords to each). Every handler uses them only with `rsm=True`, and WAC and NAC raise for that ("We don't
  support RSM"). So they never give a result made with other settings than asked for. Raising when they are given
  would break a caller that passes them for whatever handler takes the cube.
* The finder's reruns (`bug_hunt_findings.md`, "Fix batch 1: the finder's reruns", `2d6a4564`) found one
  regression: finding 14's NaN fill wrote outside an `RsmGrid` made with a negative size. Fixed in `80768ea5` (the
  sizes are checked first). Against `80768ea5` everything else confirms the fixes:
  * the probe, plain and with every parent dropped, is clean;
  * German locale: 11 failures, the 10 VICAR-through-GDAL ones and `test_synthetic_hdf4`, as named in advance;
  * a read-only directory, the heap pattern and two random orders: 2058 passed;
  * valgrind: no new reports, and the `rsm_grid`, `serialize_all` and `cart_lab_multifile` ones are gone.

  `write(line, sample, float)` on an integer image truncates, like the C++ `write`; that is documented, not
  changed. New findings 21 to 23, all old, are for the next batch.
* C8: backport batch 6, `maintain_1.28` `b3e5c188` (log, "Backports"). C9: `3a705ec3`.
* Left: the rifle run (`phase6_rifle_handoff4.md`). Then the plan is done.
