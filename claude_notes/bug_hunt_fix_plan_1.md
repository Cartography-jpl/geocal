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

| # | Decision | Recommendation |
|---|---|---|
| D1 | Finding 9: what `reference_surface_intersect_approximate` does when the look vector misses the surface, or points away from it | **Raise, in every coordinate class, as `Ecr` already does**, and reject the root behind the observer. The callers (`Ipi`, `Orbit`, `Dem`, `IpiImageGroundConnection`) already work with `Ecr`'s error. A NaN position or the far side of the planet is never a right answer |
| D2 | Finding 10: is `DoughnutAverage.cvdnorm`'s band 0 based or 1 based | **1 based, as the code reads it** (`band - 1`, `band == 1`): the check becomes bands 1 to `number_band()`, so 0 raises and 2 becomes allowed. Every user passes 1 |
| D3 | Finding 12: how a library error becomes picklable | **Make the `GeoCalException` object picklable** (rebuilt from its message and stack trace text), so `cpp_exception` stays and `multiprocessing` delivers the `RuntimeError` with its text. The other way, dropping `cpp_exception`, changes the API that `exception_stacktrace_test.py` uses. In the rules library, so it goes to the skeleton too (§11.2 row exists) |
| D4 | Finding 11(a): the VICAR library formats `label_set`'s double under the process locale | **Switch the thread to the C locale (`uselocale`) around the VICAR library's label calls** in `vicar_file.cc`, and remove the two `BOOST_LEXICAL_CAST_ASSUME_C_LOCALE` defines that do nothing. `uselocale` is per thread, so it is safe for Phase 8. Finding 11(b) is the GDAL plugin's, another repository (§12) |
| D5 | Finding 20: arguments accepted and ignored | **Use the argument where the intent is clear, otherwise raise when a caller passes a value other than the default**, case by case: `IgcMsp.ground_coordinate` uses its DEM; `_create_image_chip` passes `error_threshold` on; `TiePointCollect`'s `use_intersection` and the ISIS `min_height`/`max_height` are read against the 1.28 history to see what they were meant to do. The `ic1 = None` slip and `tre_struct.py`'s `__get__` are fixed |
| D6 | The invalid-input findings 3, 4, 5, 6, 15 | **Fix them**: each is a single check (key number, label name length, pixel range, tiles of at least 1 line, IBIS band numbers, string key type, subset indexes), and they are already found. Decision 5 was about not searching for more of this kind |
| D7 | Finding 19, the leak when an archive's object fails to load | **Leave it**, recorded: it is inside Boost.Serialization's pointer loading, it is small and on an error path, and pass 2 §3.13 (`director_load`) is the same question; take both together in the skeleton |
| D8 | Backport batch 6 to `maintain_1.28` | **Every fix of an old finding except 18** (a new binding) **and D1's change from NaN to an error** (in 1.28 only the root behind the observer is rejected). 12 and 17 are 2.0 only |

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

**C0. Baseline.** A test per finding, from its program, as a strict `xfail` (python,
`python/tests/unit/bug_hunt_fix1_test.py`) or a failing C++ test case next to the class's tests; each checked to
fail for its own reason. For 12, a `multiprocessing` pool test. For 11, a test that runs in a child process with a
German locale built with `localedef` (review pass 1's method), skipped if `localedef` is missing. For 1 and 2, the
tests drop the parent and collect garbage; they are also run in the sanitizer build in C7.

**C1. Lifetimes (1, 2).** Bindings only: `nb::keep_alive<0, 1>()` on `MaterialDetect`'s three raster image
methods and `nb::keep_alive<1, 2>()` on `RasterImageTileIterator`'s constructor. C++ callers own their objects as
before. Then the sweep of `bug_hunt_findings.md` §4: the 25 reference members in `lib/` (`IbisColumn`'s `IbisFile`,
`AutoDerivativeRef`, `ThreadPool`'s helper first), each checked for a binding that hands python an object holding
one; fix what it finds the same way.

**C2. Wrong results (7, 8, 9, 10, 13, 14).**
* 7: `PosExportOrbit::init` processes the first line once.
* 8: the sums in `CcorrMatcher::correlate` in `double` (`sum(cast<double>(...))`); check `CcorrLsmMatcher` and
  the other matchers for the same `int` sums.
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

**C6. Invalid input (3, 4, 5, 6, 15).** D6: the checks, each with its test.

**C7. End checks.** `check_all.sh --clean` over the six builds; `make installcheck` in build-pixi, build-asan and
build-clang; `compare_pytest.py` against B6's results; `make mypy`. The finder reruns every finding program (each
gives the right answer or the error under 2.0), the typed probe in the sanitizer build, and the python tests under
the German locale and from a read-only directory (F1 rows 7). A rifle run (a fourth Phase 6 style run, short).

**C8. Backport batch 6** (D8), with the tests, built with gcc 15.2 and gcc 11.2 as before.

**C9.** `RELEASE_NOTES_2.0.md`; §11.2 rows (D3; the `keep_alive` pattern for objects that hold references); the
log; the plan's status.

## 5. Final table of checks

| Finding | Check after the fix |
|---|---|
| 1, 2 | Their tests pass in build-pixi and in the sanitizer build; the finder's programs and the probe show no use after free |
| 7 | The first point's velocity is finite and matches the second point's within the file's sampling |
| 8 | The pair matches at the same place with the values times 30 (and times 1000) |
| 9 | Every coordinate class raises for a miss and for a look pointing away |
| 10 | Band 0 raises; band 1 unchanged |
| 11 | The label reads back as 1.5 under the German locale |
| 12 | A failing worker's `RuntimeError` reaches the parent with its message |
| 13, 14 | valgrind on `map_info` and `rsm_grid` suites: no uninitialized value |
| 16 | `vicar_wrap_test.py` passes from a read-only directory; no `ResourceWarning` under `PYTHONDEVMODE=1` |
| 17, 18 | `QuickBirdTimeTable.time(ic)` returns the pair; `write(1, 1, 1.5)` works |
| 20 | Each argument changes the result, or raises |
| 3, 4, 5, 6, 15 | Each raises a python exception, in the sanitizer build too |
| Tests | The python tests pass under the German locale and from a read-only directory |
| All | `check_all.sh` over the six builds; installcheck 3 builds; nothing unexpected in `compare_pytest`; mypy clean; rifle |
