# Finding the remaining bugs: plan (Phase 10 of the modernization plan)

Written 2026-11-19 by the Fable session (geocal-repo-a6) at the maintainer's request. It is the detail behind
"Phase 10" in `cpp_modernization_and_library_plan.md` §5. **Status:** F0 is done (2026-11-19); what each step
did and found is in `bug_hunt_findings.md`.

**The aim is to find bugs, not to fix them.** The phase ends with a list of confirmed findings and a proposed
fix plan. The fixes are a separate piece of work after it.

Contents: 1 why a separate phase; 2 what the bugs found so far show; 3 rules; 4 the steps (F0 to F14); 5 order,
machines and effort; 6 what the phase delivers; 7 decisions for the maintainer; 8 the changes made after the
review of 2026-11-29 (a new step F4b, and changes to F11, F12, F13, F14 and the reruns: **read §8 with §4**).

## 1. Why a separate phase

Every review so far found bugs the one before had missed: review pass 1 (15 defects), review pass 2 (18), its
re-review (7 new findings and about 35 old unchecked sizes and indexes), and then one more
(`RasterImageMultiBand.write`) found by chance while a fix was being checked. The numbers are not falling fast.
So there are more, and another review of the same kind would find some of them and miss others in the same way.

This plan does not repeat the reviews. It asks what kinds of bug the methods used so far could not see, and
adds a method for each.

## 2. What the bugs found so far show

### 2.1 How they were found

| Method | What it found | What it can't find |
|---|---|---|
| Reading the code (passes 1, 2) | Locale in number formatting, a cache flag never set, double delete, the keep-alive of returned arrays | Depends on what the reader thinks to look for. Covers what was read: pass 2 read the diff since pass 1, not all of `lib/` |
| Wide clang-tidy run | Uninitialized members, idioms | Wrong numbers |
| Degenerate argument probes (`None`, empty, default objects, one bad argument at a time), in an ordinary and a sanitizer build | Crashes and out of bounds reads on **invalid** input: about 60 places | Anything wrong on **valid** input. The probe has no idea what the right answer is; it only sees a crash or a sanitizer report |
| The same snippet under 2.0 and 1.28 | Regressions in behavior (subclassing, weak references, `float32` truncation) | Bugs both versions have. Only run on snippets somebody wrote |
| `make mypy` over `python/bin` | Six bugs in programs no test runs | Logic errors |
| Chance | `RasterImageMultiBand.write` (a C++ overload that was never bound) | — |

### 2.2 The gap

Almost all the machine-found bugs are **crashes on bad input**. The two worst bugs of the last review,
`write` truncating a `float32` array and the multiband `write` truncating every float array, were **wrong data
on valid input with no error**. One was found by a comparison with 1.28 that happened to try `float32`, the
other by chance. No method in use looks for this class on purpose, and it is the class that matters most for a
library whose output is geolocation.

*Corrected by F0 (2026-11-19):* the table of fixed bugs shows 40 of the 79 are wrong results on valid input. 33 of
them were found in Phase T by writing tests by hand, class by class; the reviews and probes found 7. So the class
is common, and what finds it is a test that knows the right answer.

To find wrong answers a test needs an *oracle*: something that says what the right answer is without a person
writing it for each case. The main new work in this plan is a set of oracles that need no per-case expected
value (§4, F4 and F5).

### 2.3 What is known about the code (measured 2026-11-19, `6d4c6d94`)

| | |
|---|---|
| C++ library | 52,600 lines of `.cc`, 41,000 of headers, 24,900 of bindings (`*_nb.cc`), 46,700 of C++ tests |
| Python | `python/geocal` 18,000 lines, 63 files in `python/bin` (7,300 lines), tests 23,700 lines |
| Line coverage | 89.4% from the C++ tests, 91.0% with python; about 3,300 executable lines no test runs. Python package 82% (frenchpeas) |
| Bound classes | 357. At the last count (Phase T) 69% of bound methods were called by any python test |
| Programs in `python/bin` | At Phase T, 11 of 49 were named in a test |
| Patterns worth a sweep | `catch (...)` 35; `mutable` 128; `Observer<` 82; `const_cast` 167; `reinterpret_cast` 50; `neverDeleteData` 13; `getenv` 17 (C++) and `os.environ` 58 (python); `isinstance(` 67 and `except` 66 (17 of them broad) in `python/geocal` and `python/bin` |
| Tests changed since `swig-final` | 231 test files (5,074 lines added, 3,937 removed) |
| Tools in the pixi env | valgrind, `scan-build`, clang 22, clang-tidy, gcovr, `coverage`, `pytest-cov`. Not there: `hypothesis`, `pytest-randomly`, cppcheck |

Coverage of 91% says the lines ran, not that the result was checked. F10 looks at that.

## 3. Rules for the phase

1. **Find, don't fix.** No change to `lib/`, `python/geocal`, `python/bin` or `cxx_python_rules/`. The one
   exception: when a crash stops a tool from going on, put the call on the tool's skip list and record it as a
   finding.
2. **Confirm before calling it a bug.** Each finding has a small program that shows it, kept with the list of
   findings. "By inspection" findings are allowed but marked as such.
3. **Classify each finding** the same way:
   * effect: wrong result with no error / crash or hang / wrong or missing error / resource leak / cosmetic;
   * input: valid / invalid;
   * reach: from python / C++ only / only with a rare build or environment;
   * age: old (1.28 has it) / regression (run the same program under 1.28).
4. **Old bugs count.** The question is what is wrong in 2.0, not what the modernization broke. Invalid-input
   crashes that 1.28 also has are recorded but are the lowest priority.
5. **Test each method before trusting it** (plan §0.3 item 4, "checks that didn't check"). There are now about
   100 fixed bugs, each with a fix commit and a test. For each new method, take a few of the fixed bugs it
   ought to find, undo the fix in a scratch worktree, and see whether the method reports it. A method that
   finds none of its own kind is broken or pointless, and that is cheaper to learn before running it over
   everything.
6. **After each finding, look for its siblings.** One unchecked array size meant 30. Each finding is turned into
   a search pattern and the pattern is run over all the code (F13).
7. **Keep count.** Each step records how long it took and what it found. That gives the yield per step, and with
   the overlap between steps (the same bug found two ways) a rough estimate of how many are left (§6).
8. Everything else as usual: never push; don't run `make` in another session's build directory; other pixi
   envs through `env -i`; probes must leave `unit_test_data` unchanged (check with `git status`).

## 4. The steps

Each step says what it does, what kind of bug it can find that earlier work could not, and what it costs.
"Factory" means the instance factory of review pass 2 (`geocal-build/rereview_fix/probes/factory.py`), which
builds a real object of each bound class. The typed probe is beside it (`typed_one.py`, `typed_drv*.py`,
`misc_one.py`); it is run again at the end of the phase, since it is the check for the invalid-input class.

### F0. Setup

1. **The findings list**: `claude_notes/bug_hunt_findings.md`, one row per finding with the classification of
   §3.3, and a directory of the small programs (outside the test suite).
2. **The known-bug set** for rule 5: a table of the fixed bugs (triage, pass 1, pass 2, re-review) with fix
   commit, test, and class. About a day, from the review documents.
3. **A risk map**: per source file, the uncovered lines, lines changed since `swig-final`, earlier findings,
   size, and whether downstream code uses it. It orders F3, F10 and F11. From `coverage/`, `git log --numstat`
   and the review documents.
4. **The factory, extended**: for each class, more than one instance where the class has modes (a camera with
   and without distortion, a map with north up and rotated, an orbit from each file type), read from the
   golden archives and `unit_test_data` where possible. It must build the same objects under 1.28, because F5
   compares the two. Classes it can't build are listed, not skipped silently.
5. **Where the tools live**: decision 3 in §7.

### F1. The existing tests under harder conditions

Cheap: nothing new is written, the tests that exist are run in ways they haven't been.

| # | Run | Finds |
|---|---|---|
| 1 | The **python** tests and the typed probe in the `--enable-debug` build (`BZ_DEBUG`: Blitz checks every array index; `_GLIBCXX_ASSERTIONS`). `check_all.sh` runs the C++ tests there; the python tests have not been run with Blitz's checks | Out of range Blitz indexes on valid input. ASan only sees a read outside the allocation; a wrong row inside the array is invisible to it |
| 2 | The C++ tests under valgrind memcheck | Use of uninitialized values, which ASan and UBSan don't report. Pass 1 found uninitialized members by reading |
| 3 | The C++ and python tests with floating point traps on (`feenableexcept` for invalid, divide by zero, overflow, set from an environment variable in the test fixture and a `usercustomize.py`) | Every place a NaN or infinity is made and then carried on silently. Each is a line to look at: some are meant, some hide a bug |
| 4 | A sanitizer build with more checks than now: clang's `-fsanitize=implicit-conversion,float-cast-overflow,float-divide-by-zero`, `-ftrivial-auto-var-init=pattern` | Silent integer truncation and sign changes (the `write` overflow of the re-review was one); results that depend on an uninitialized local |
| 5 | Leak checking on (`detect_leaks=1` with `script/lsan.supp`) for both suites | Leaks, and reference cycles between python and C++ objects |
| 6 | The tests in random order, and each suite twice in one process | Hidden state: statics, caches, a test that passes only after another |
| 7 | The whole suite in each of these environments: `LC_ALL=de_DE.UTF-8` (decimal comma); `TZ=Asia/Kolkata`; build and temporary directories with a space and a non-ASCII character in the path; `python -X dev -W error`; `HOME` unset; a read only current directory | The locale bug of pass 1 was this class. Time zone and path assumptions |
| 8 | The outputs of one long list of calls (F5's) compared across builds: gcc `-O2`, gcc `-O0`, clang, sanitizer | A result that changes with the compiler or optimization level is undefined behavior or an uninitialized value, even when no tool reports it |

Cost: about two days, mostly machine time. Triage of row 3 may take longer.

### F2. Static analysis that hasn't been run

clang-tidy has been run widely twice. Not yet run:

1. **The clang static analyzer** (`scan-build`, in the env) over `lib/`: path-sensitive, so it finds null
   dereferences and use after move along a particular path.
2. **gcc `-fanalyzer`** on the C parts and the simpler C++ files (weak on C++, cheap to try).
3. **Warning flags as a report, not a gate**: `-Wconversion -Wsign-conversion -Wfloat-conversion -Wshadow
   -Wfloat-equal -Wduplicated-cond -Wlogical-op -Wnull-dereference -Wcast-align -Wimplicit-fallthrough`. There
   will be thousands. They are not all read: the report is filtered for the patterns that have been bugs
   (a `double` image coordinate cast to `int`, where truncation toward zero is wrong for negative values; an
   `int` product of two sizes; `==` between doubles) and those are read.
4. **cppcheck** and, if it can be had, **CodeQL** (free for a public repository; run locally with its CLI), in
   a separate tool env so the build env doesn't change (CLAUDE.md gotcha 9).
5. **Python**: `ruff check --select ALL` as a report, read for the bug rule groups (`B`, `PLE`, `PLW`, `RUF`,
   `BLE`, `TRY`, `ARG`, `ERA`); pyright as a second type checker over `python/geocal` and `python/bin`
   (it reports different things from mypy); `mypy --strict` as a report; `vulture` for code nothing calls.

Each tool's report goes through `script/compare_findings.py` against the earlier clang-tidy lists so only new
items are read. Cost: about three days.

### F3. Pattern sweeps

For each pattern: find every place, read every place, record the ones that are wrong. This is reading, but with
a question fixed in advance, which is what made the unchecked-size sweep of the re-review work.

**From bugs already found:**

| Pattern | The bug it stands for |
|---|---|
| Every public C++ function with a `blitz::Array` parameter: is the shape checked before it is indexed? | Re-review §5 found about 30, but only where the probe reached. This is all of them |
| Every `catch (...)` (35): what is swallowed, and is the state right afterwards? | `Rsm.mapping_matrix`: diagnostics swallowed, then a crash |
| Every `range_check` and hand-written bounds test: both ends, right variable | `time_table.h:310` (`range_check(i, i, ...)`) |
| Every size product and offset in `int` | `MemoryRasterImageFloat.write`, `MapInfo.scale(0, 0)` |
| Every cache: `mutable` members (128) and "is it filled" flags | `CameraRadialDistortion`'s flag never set. F5 tests these too |
| Every binding overload set, and every C++ overload set against what is bound | The two `write` bugs. F6 automates this |
| Every use of a C API's return value (GDAL `CPLErr`, HDF5 `herr_t`, SPICE `failed_c`, VICAR status, `fftw`) | `OstreamCompress` never checked that the file opened |
| Every place a number is formatted or parsed (`atof`, `strtod`, `sscanf`, streams, `std::format`, `to_string`) | Locale (pass 1 §3.1) |

**From the session that made the fixes (geocal-repo-8a, 2026-11-19): one case fixed, siblings suspected:**

| Pattern | Fixed so far |
|---|---|
| Bounds checks that can overflow, of the form `Lstart + A.rows() > number_line()` | Only `MemoryRasterImageFloat` (`read_double`, both `write`s). The other raster images and the tiled files likely have it |
| One-sided checks: `range_max_check`, or `Index < size`, on an `int` that can be negative | `TiledFile::swap` |
| Functions with two or more `blitz::Array` parameters used together in one Blitz expression | `Rpc`, `MapInfo`, the camera transform setters (`same_shape_check` in `blitz_shape_check.h`) |
| `def_rw` and `def_prop_rw` setters in the bindings that assign into an existing buffer | `Fftw2d*` read past a smaller array |
| Division by a count that can be 0 or 1 | `Rpc::generate_rpc`, `Rsm::mapping_matrix` (`Nline_fit - 1`), framelet sizes. Not yet: `Rsm::fit`, `RsmGrid`, the `RsmMultiSection` fit counts, the `generate_*` helpers |
| A `throw` inside a `try` whose `catch (...)` ignores it, and results that may be empty used after it | `Rsm::mapping_matrix` |
| Binding lambdas that call an unchecked `operator()`, and `__getitem__` in `binding_extension.py` | `ArrayAd` `read`/`write` |
| C libraries with fixed buffers | VICAR names at 2048 characters. GDAL, HDF and SPICE string limits not looked at |

**Classic for this kind of code, not yet looked for:**

| Pattern | What can be wrong |
|---|---|
| `serialize` functions against the class's members | **A member that isn't saved**: the object works until it is pickled, then silently differs. Checked by script: the member names in the class body against the names in its `serialize`. F5's copy oracle checks the same thing by behavior |
| Hand-written copy constructors, `operator=`, `clone`-like functions | A member not copied; a pointer shared where a copy was meant (the `Observer` self pointer, the `TiePoint` copy crash) |
| Every setter and every `parameter` setter in a class that is `Observable` or holds a cache | `notify_update` not called, or the cache not cleared |
| Float to integer conversions of image and tile coordinates | `(int) x` against `floor` against `round`, half pixel conventions (pixel center or corner), negative coordinates |
| `<` against `<=` at the end of time ranges, image edges, tile edges | Intervals are `[a, b)` here (CLAUDE.md); one off at the last line or last time |
| 0 based against 1 based | VICAR, IBIS, RPC, NITF and SPICE are 1 based |
| Degrees against radians; longitude in ±180 against 0–360; geodetic against geocentric latitude | One call in the wrong unit gives a plausible number |
| Default argument values in the bindings against the header | They are written twice by hand. F6 automates this |
| `isinstance(x, C)` in python where `C` is a virtual or second C++ base (67 `isinstance` calls) | **Always `False` in 2.0** (CLAUDE.md), `True` in 1.28. The code takes the other branch with no error |
| `except RuntimeError` and the other narrow handlers in python (66 `except`) against the exception types 2.0 changed | An error that used to be caught and handled now goes past the handler, or the reverse |
| Python attributes set on a bound object that is then held only by C++ (`igc.platform_id`) | The attribute is gone when the object comes back, if the python wrapper was collected in between |
| Statics and process-wide state (22 static members, `DirChange`, the SPICE toolkit) | Results that depend on call order; listed for Phase 8 too |

Cost: about a week. It is the largest reading step, and F0's risk map orders it.

### F4. Conformance tests: each interface over every concrete class

Today each class has its own tests, written by whoever wrote the class, checking what they thought of. A
conformance test is written once per **interface** and run over **every** implementation, with generated valid
input (a seeded random generator, or `hypothesis` if the maintainer allows it in the env: decision 2).
Inconsistent siblings show at once: the camera that handles a point off the detector differently from the other
29.

| Interface | Properties checked for every implementation |
|---|---|
| `Camera` | `frame_coordinate(sc_look_vector(fc)) == fc` for every band, at corners, edges and off the detector; the `_with_derivative` value equals the plain one; the jacobian equals a finite difference; `parameter` set then get; `parameter_mask` and the subset agree |
| `Orbit` | Velocity equals the finite difference of position; the same at `min_time`, just inside `max_time`, at a sample and between samples; outside the range raises; quaternions are unit; inertial and fixed frames agree through the `Time`; `_with_derivative` as for `Camera` |
| `TimeTable` | `image_coordinate(time(ic)) == ic`; monotonic; first and last line; outside raises |
| `Dem`, `Datum` | `intersect` returns a point on the ray and on the surface; height continuous across tile edges; the same value whatever the tile size; outside coverage behaves as documented |
| `RasterImage` | A whole read equals the reads of any partition into pieces; `read`, `read_double` and `interpolate` agree at integer points; write then read for every element type and each driver; `SubRasterImage` offsets; multiband against per band |
| `GroundCoordinate`, `CoordinateConverter`, `MapInfo` | Round trips at the poles, the equator, the date line, zone edges, negative heights, other planets; `subset`, `scale`, `cover`, `intersection` and `map_union` obey their algebra; rotated and flipped maps |
| `ImageGroundConnection` | `image_coordinate(ground_coordinate(ic)) == ic` over the image and at its edges; `image_coordinate_jac_parm` equals a finite difference; `cf_look_vector` agrees with the two points; RPC and RSM fits agree with what they were fitted to, to their stated error |
| `IgcCollection`, `WithParameter` nesting | Setting the collection's parameter equals setting each part's; each column of the jacobian is the right parameter (finite difference per column). Parameter bookkeeping across nested objects is a classic place for an off by one |
| `Time` | Parse and format round trip in every format; leap seconds; before 1972; the SPICE and the Unix toolkits agree (pass 1 found a one second difference) |
| `AutoDerivative`, `ArrayAd` | Every operator and math function: gradient against a finite difference, including at 0, negative arguments, `pow` with integer and negative exponents, `atan2` in each quadrant |
| Every serializable class (284) | XML, binary and pickle round trip from a **non-default** state, loaded through a base class pointer; the loaded object *behaves* the same (F5's oracle), not only prints the same. Phase T left 110 classes whose serialization no C++ test ran; recount first |

Where an independent implementation exists it is used as a reference: SPICE for time and frames, GDAL/PROJ for
map projections, MSP for RSM and RPC on rifle.

Cost: one to two weeks. This is the step most likely to find wrong numbers.

**F4b (added 2026-11-29, §8.1):** the algorithm classes (matchers, feature detection, resampling, ray casting,
the tie point to bundle adjustment chain) against truth made for the purpose.

### F5. Oracles that need no knowledge of the class

These run over all 357 classes through the factory, calling every method whose arguments can be generated
(the typed probe already reads the argument types from `__nb_signature__`; here the arguments are **valid**
ones).

| Oracle | The check | Finds |
|---|---|---|
| **2.0 against 1.28** | The same object, the same valid calls, in both versions; results compared numerically | Any regression in a result. So far this was done only for hand-written snippets |
| **An object against its own copy** | After any sequence of calls and setters, the object must give the same results as a copy made by serializing and loading it (which starts with empty caches) | **Stale caches** (the object gives the old answer) and **members that aren't serialized** (the copy gives a different answer), with one test and no per-class code |
| **Scalar against array** | Where a method has a per-point form and an array form, or `x` and `x_with_derivative`, they agree | A fix or a convention applied to one form only |
| **Twice, and in another order** | The same call twice gives the same result; so do two calls in swapped order | Hidden state |
| **In another process** | A result computed after pickling the object to a worker (the `multiprocessing` start methods, `forkserver` included) equals the local one | State that doesn't travel: SPICE kernels, working directory, attributes |
| **Without its parent** (added by F0, findings 1 and 2) | An object got from a property or method of another, or built from another, is used after the other is dropped and garbage collected; in the sanitizer build | A C++ object holding a plain reference or pointer to one that python no longer keeps alive |
| **Across builds** | F1 row 8 | Undefined behavior |

Cost: about a week, most of it making the factory's objects and arguments realistic enough that calls succeed.
The share of calls that succeed is reported: a probe where 90% of calls raise is testing little.

### F6. Header, binding and 1.28 API compared by script

`RasterImageMultiBand.write` was a public C++ overload that was never bound, in either version. Nothing looks
for that. A script compares three lists:

* the public members of each class in the headers (from the doxygen XML the build already makes for the
  docstrings, or libclang);
* what is bound (`__nb_signature__` of every class in the installed module);
* what 1.28 bound (the same from the 1.28 install).

It reports: a public C++ method or overload with no binding; an overload bound for fewer argument types than
C++ has; a **default value** that differs between header and binding; an argument name that differs from 1.28
(keyword callers break); a property in one version and a method in the other; a return that is a copy in one
and a reference in the other (re-review §4.7, `ecr.position[0] = 5`); enum values and constants; a class
`isinstance` relation that changed. Each difference is then either in `RELEASE_NOTES_2.0.md` already, or
intended and added to the list of known differences, or a finding.

Phase 6's API snapshot compared names. This compares signatures. Cost: three days.

### F7. Files and strings from outside

Parsers were tested with the files in `unit_test_data`, all of them correct. To list first: the archive
readers (XML and binary), `Time::parse`, the NITF TRE and DES string readers (RSM, GLAS/GFM, `PosCsephb`,
`AttCsattb`; fixed width fields), RPC text, IBIS, VICAR and PDS labels, the MSPI configuration file reader,
the HDF orbit readers, the `.json` shelve.

1. **Damaged copies of real files**: each test file truncated at several lengths, with single fields replaced
   by extremes, with bytes flipped; read in the sanitizer build with a time limit. The right result is an
   exception that names the file. A crash, a hang, or a successful read of nonsense is a finding.
2. **libFuzzer harnesses** (clang 22) for the pure string parsers, a few hours each.
3. **Large but valid**: an image with more than 2³¹ pixels and a file over 2 GB (sparse, or a VRT), for `int`
   overflow in offsets.

Cost: four days.

### F8. The python layer and the programs

1. **Every program in `python/bin`** (63 files): `--help`; then one small real run each with `unit_test_data`,
   under 2.0 and under 1.28, outputs compared. A program that can't be run on frenchpeas (MSP, ISIS, Mars
   kernels) goes on rifle's list. At Phase T only 11 were named in a test, and `make mypy` over this directory
   found six bugs.
2. **Usage text against code**, by script: an option in the docopt text that the code never reads, and the
   reverse.
3. **The uncovered statements of `python/geocal`** (about 18% on frenchpeas, less on rifle): each uncovered
   function read once.
4. **The 1.28 python against the 2.0 python**, file by file (`git diff swig-final..HEAD -- python/geocal
   python/bin`): each change in logic is either one the conversion needed or a question.
5. The python rows of F3 (`isinstance`, `except`, attributes) are done here.
6. **Weak tests named by the fixing session**, for F10: `swig_smoke_table` checks only construction, `str` and
   properties; many subprocess tests in `review_pass2*_test.py` check only that an exception is raised.
7. **Downstream code against the 2.0 stub**: run mypy over the python of the repositories that use geocal
   (ECOSTRESS on frenchpeas; MAIA, MSPI, OCO-3 and others on rifle) with the 2.0 stub. Every use of a name or
   signature that 2.0 no longer has is reported, as `Vector_Time.push_back` would have been. These are findings
   for the downstream plans, and each also tests whether the change is in the release notes. mypy can't see
   one change: a float array given for an integer array parameter now raises `TypeError` (re-review decision
   1). Only running the downstream tests against 2.0 finds those, so where a downstream test suite can run, run
   it.

Cost: about a week.

### F9. Errors from the system, and the environment (takes over review pass 3)

The plan's review pass 3 was to be "a last pass focused on the boundaries". It is this step.

1. **Failing system calls under the existing tests**: `strace -e inject=...` makes the Nth `write`, `open`,
   `read`, `mmap` or `rename` of a test fail (`ENOSPC`, `EIO`, `EACCES`, `EMFILE`) with no change to the code.
   The right result is an exception. Wrong: a crash, a hang, success with a damaged file, or the file that was
   there before destroyed (pass 2 §3.11). Run for every test that writes a file.
2. **Each environment variable the code reads** (17 `getenv`, 58 `os.environ`): unset, empty, a path that
   doesn't exist, a very long path.
3. **The builds nobody runs fully**: the python tests in the minimums build (`build-gcc14`: python 3.13, Boost
   1.84); each `--without-...` option of `configure` built and tested; a build from a `make dist` tarball in a
   clean directory (files missing from the distribution); a normal install against the editable one.
4. **What the reviews deferred to pass 3**, so it isn't lost:
   * pass 2 §3.16: a forked child uses the parent's SPICE link directory (with `spice_dir_length.md`);
   * the rest of the re-review's decision 3: whether `from geocal import *` keeps exporting `np`, `scipy` and
     `matplotlib`;
   * pass 3's own list in the plan: I/O errors (item 1), the minimum versions actually built (item 3), and
     **copied files**: every file that is a copy of one elsewhere (the rules library against the skeleton's,
     `config/m4` against the shared macros, `.sample` files, the env manifests against each other) compared
     with its original.
5. **Running out**: many open files (GDAL, HDF5 and VICAR handles, and VICAR's fixed unit table) and a loop of
   10⁵ constructions and calls per class watching memory and descriptor counts; `Ctrl-C` during a long C++
   call.

Cost: about a week.

### F10. Do the tests check anything?

1. **Every expected value changed since `swig-final`**: 231 test files changed. Most changes are syntax
   (pointer types, the new bindings). The script lists the hunks where a **number, a tolerance, or an
   assertion** changed or was removed, and each is read: is there a recorded reason? A regression accepted as
   an "expected change" would be here. The same for `script/phase6_pytest_expected.txt` (84 lines), the
   `check_all_baseline` files, and each golden file that was written again. The fixing session knows of none
   changed without a reason; each entry of `phase6_pytest_expected.txt` names its reason, so the audit starts
   there and with the golden archive diffs.
2. **Tests that assert nothing**: python tests with no `assert` and no `raises`; C++ test cases with no
   `BOOST_` check; C++ tests that return early when data is missing and count as passed.
3. **Tests that run nowhere**: skipped on frenchpeas and on rifle both; unconditional skips; `xfail`s left.
4. **Loose tolerances**: every `BOOST_CHECK_CLOSE` and `approx` with a tolerance looser than the computation
   warrants, listed by size.
5. **Mutation testing on a sample**: a script makes a few hundred small changes (an operator swapped, a
   constant changed, a line removed) one at a time in the 20 files the risk map puts first, builds, and runs the
   tests. A change no test notices marks code whose behavior nothing pins down. That code is then read. About
   two minutes per change, so it runs overnight. For `python/geocal`, `mutmut` on a sample.

Cost: four days and two nights of machine time.

### F11. Reading, by people who haven't read it

**Changed 2026-11-29 (§8.3): the unfinished F3 sweeps over the files not reached come first.**

After the machine steps, because their results say where to read.

1. The files the risk map ranks first (about 40 files, 15,000 lines) are read in full, each by **two sessions
   that did not write or review it**, with different questions: one for the numbers (conventions, units, edge
   geometry), one for lifetime, errors and state. Two independent readers also give an overlap for the estimate
   of §6.
2. **Siblings side by side**: for each virtual function, all its overrides read together. Differences in how
   they treat the same edge case are questions.
3. **Comments against code**: where a doxygen comment states a unit, a range, an index base or an exception,
   check that the code does it.
4. The 9 `TODO`/`FIXME` comments, the open rows of `bug_triage_2026-11.md`, and the open GitHub issues, each
   checked against 2.0.

Cost: one to two weeks.

### F12. Real work, end to end, on rifle

**Changed 2026-11-29 (§8.2): the checks against truth are the main part, the 1.28 comparison a smoke test.**

Small tests can all pass while a real run differs. With the data only rifle has:

1. The real pipelines under 1.28 and 2.0 with outputs compared numerically: `sba`, `igc_project`,
   `dem_generate`, RSM generation, tie point collection, the AirMSPI and ISIS paths.
2. RSM and RPC results against MSP, an independent implementation.
3. Real NITF files (also `/data2/smythdata/NitfSamples` on frenchpeas: IKONOS, QuickBird, WorldView-2) read and
   written back.
4. ECOSTRESS: the archive check covers the C++; a real L1B geolocation run is the downstream plan's, but its
   inputs can be read and the results of the geocal calls compared between versions here.

Cost: about a week, and it needs a rifle session.

### F14. Problems that come from third party libraries (added 2026-11-27)

Added by the maintainer's decision after the VRT/VICAR plugin problem was found by accident in EMIT (GDAL 3.10
changed a default; `vrt_multithread_vicar_plugin_issue.md`). The detail is in `third_party_testing_plan.md`:
generated test data with exact truth (small in `make check`, large in a separate target) and real data on rifle
that skips when absent; the old env against the new one, starting with a rebuilt GDAL 3.9.2 env; two route and
repeated reads; a thread watch in every test; sanitizer builds of the libraries; the inventory of process wide
libraries; and a changelog review. Its steps T0 to T7 are this step's parts. Unlike the other steps it leaves a
**procedure to follow at every later env update** (T7), and it is passed on to framework, EMIT and ECOSTRESS.
It shares F9 item 5 (running out) and F12's rifle session.

Cost: about four weeks, of which T1 to T3 (about eight days) give most of the value.

### F13. Putting it together

**Added 2026-11-29 (§8.6): before item 1 the candidates table is run down; after item 5 a final review.**

1. Remove duplicates; for each finding, the sibling search of rule 6.
2. The estimate of what is left (§6).
3. A **proposed fix plan** in the form the reviews used: decisions for the maintainer (which to fix in 2.0,
   which to leave, which to backport to `maintain_1.28`), intended behavior changes, a baseline step that turns
   each small program into a strict `xfail` test, steps, and a final table of checks.
4. The backport batch for `maintain_1.28` is proposed with the fix plan, as after each review pass (plan §5
   "Review passes").
5. A list of which of the phase's tools are worth keeping as regular checks (in `check_all.sh` or the test
   suite) and which were one-time. Adding them is part of the fix work, not this phase.

## 5. Order, machines and effort

Order by what is cheap and likely to find most first:

| Order | Steps | Why here |
|---|---|---|
| 1 | F0, F1 | Setup; then the cheap machine runs |
| 2 | F6, F2 | Scripts and tools, no test writing |
| 3 | F5, F4 | The oracles: the main step for wrong results |
| 4 | F3, F8, F10 | Sweeps and audits, ordered by what 1 to 3 found |
| 5 | F7, F9, F14 (T0 to T3; T4 and T6 only if time is left, §8.5) | Outside input, the environment and the third party libraries |
| 5b | F4b, the two binding probes (§8.1, §8.4) | Added by the review of 2026-11-29: where a larger bug could still hide |
| 6 | F11 | Reading, aimed by everything before |
| 7 | F12, F14 (T5) | rifle, once frenchpeas has nothing new |
| 8 | F13 | The list and the fix plan |

All but F12 and parts of F4, F8 and F9 run on frenchpeas. Total: roughly six to nine weeks of session time,
much of it machine time that can run beside other work. Steps F1, F2, F6 and F10.1 together are about two
weeks and would already show whether the rest is worth doing in full.

The work divides well between sessions, since the steps are independent and none changes the library. The
session that wrote a piece of code should not be the one that reads it in F11.

## 6. What the phase delivers

* `bug_hunt_findings.md`: every confirmed finding, classified, with its small program.
* Per step: time spent, findings, and for each new method the result of the known-bug test (rule 5).
* **An estimate of what is left**, from two things: the trend of findings per step, and the overlap between
  independent methods (if two methods each find 20 bugs and 10 are the same, about 40 exist; if only 2 are the
  same, about 200). The estimate is rough, but it is the only way to answer "are we done" with something other
  than "the last review still found some".
* The proposed fix plan (F13).

**Done when** every step has been run or dropped with a reason by the maintainer, each finding is confirmed
and classified, and the fix plan is written. It is not a condition that few bugs are found.

**When to stop early**: if a step's method fails the known-bug test and can't be repaired in a day, drop it. If
steps 1 to 3 of the order find almost nothing, say so and ask the maintainer before the reading steps.

## 7. Decisions for the maintainer

**Decided 2026-11-19: the maintainer accepted all six recommendations.** So: F0, F1, F2, F6 and F10.1 run soon,
before Phase 7a, and the rest at the end; `hypothesis` and `pytest-randomly` go into the pixi env (a
`make update-env`, on rifle too), the other tools into a separate tool env; the scripts live in
`script/bug_hunt/` and the review probes move there; the phase takes over review pass 3; invalid input that
1.28 also crashes on is recorded, not chased; the work is done by sessions that didn't write the code under
test.

| # | Decision | Recommendation |
|---|---|---|
| 1 | When the phase runs. It is numbered last, after Phase 9 | **Run F0, F1, F2, F6 and F10.1 soon**, before Phase 7a and before the downstream work starts: they are cheap, they don't depend on the later phases, and a wrong-result bug found now doesn't get built on. Run the rest at the end as numbered, over the code as it is then, and rerun the cheap steps then too (they will be scripts by that time) |
| 2 | `hypothesis` and `pytest-randomly` in the pixi env (a `make update-env`, and rifle's too) | **Add them.** `hypothesis` shrinks a failing input to the smallest one, which saves most of the confirmation work in F4. Otherwise a seeded numpy generator does the job with more hand work. cppcheck, pyright, CodeQL and `mutmut` go in a separate tool env, not the build env |
| 3 | Where the phase's scripts and conformance tests live | **`script/bug_hunt/` in the repository**, not run by `make installcheck` during the phase. The fix work moves the ones worth keeping into the test suite. (The review probes are still in `geocal-build/`, outside the repository; they should move there too) |
| 4 | Review pass 3 | **This phase takes it over** (F9 and F11) rather than running it separately |
| 5 | How far to go on invalid input that 1.28 also crashes on | **Record, don't chase.** The re-review covered this class well; the time goes to wrong results on valid input |
| 6 | Who does it | **Sessions that didn't write the code under test**, more than one for F11. The session that owns the plan keeps the list and writes F13's fix plan with the finders |

## 8. Changes after the review of 2026-11-29

The maintainer asked, with F0 to F10 done and F7, F9 and part of F14 run, whether the 87 findings say the rest
of the phase should change. The finder and a session that had read none of it (given the plan, the findings
and the step records, and no opinion) came to the same reading; the maintainer agreed to the changes below.

**What the findings show.** Every wrong number found is old (in 1.28 too); the five findings new in 2.0 (12,
17, 24, 30, 87) are binding and infrastructure behaviour. The comparison of 2.0 with 1.28 found no numeric
difference in about 11,000 comparisons; checks that know the right answer found about 25 wrong results, F4
and F3 about 12 each. F7 and F9 gave mostly crashes on damaged input (the one that matters is 84, write errors
through GDAL are silent). So the modernization looks sound for numbers, and what is still hidden is most
likely old and in a place where nothing knows the answer.

### 8.1 New step F4b: the algorithm classes against truth

The gap. `conform_one.py` has no interface for `ImageMatcher`, `FeatureDetector`, the resamplers, the ray
casters, `Ipi`, the RSM pieces or `DemMatch`. In the F5 comparison every `match` and `match_mask` call of the
matchers "worked" and returned NaN with success false, in both versions (`oracle_args_2.0/CcorrMatcher.json`),
`ForstnerFeatureDetector` returned an empty list, `RayCasterResampler` and `DemMatch` returned nothing: one
failure compared with another. `PhaseCorrelationMatcher` is where FFTW became pocketfft. The tests are thin
here (`tp_collect_test.py`: `len(tpcol) > 90`; `sba_bin_test.py`: `chisq < 2.5`; `sba_end_to_end_test.py`: no
check), the bundle adjustment residuals and the serial tie point path moved from python to C++ in 2.0, and
finding 8 came from this area by chance.

1. **Matchers** (`CcorrMatcher`, `LsmMatcher`, `CcorrLsmMatcher`, `PhaseCorrelationMatcher`,
   `IgcImageToImageMatch`, and `picmtch5` where it runs): a textured image and the same image shifted by a
   known amount (whole pixels and fractions, both axes; a small rotation and scale for the least squares
   ones), at 8 bit, 16 bit and larger value ranges, with and without noise, near the image edge, with a mask.
   The match is right to the accuracy the class states, the reported uncertainty is of the size of the real
   error, and failure is reported where there is no texture.
2. **Feature detection**: `ForstnerFeatureDetector` on synthetic corners at known places; the grid functions
   (`ip_grid`) cover the image and stay inside it.
3. **Resampling and projection**: `Resampler`, `IgcMapProjected`, `RayCasterResampler`, `MapReprojectedImage`
   and the averaged and magnified forms against a pixel by pixel computation in python from `image_coordinate`,
   `ground_coordinate` and `interpolate`, over a simulated connection with a known DEM; `IgcRayCaster` against
   `ground_coordinate` of each pixel; `DemMatch` on a simulated stereo pair with a known surface.
4. **The chain**: a simulated bundle adjustment. Known orbit, cameras and DEM; images made with
   `IgcSimulated`; tie points collected (`TiePointCollect` and the serial C++ path); the parameters disturbed
   by a known amount; `sba` returns to the truth within what the tie point noise allows, and the jacobians it
   uses agree with finite differences. This also runs the python only numerical code that so far was only
   read (`tie_point_collect.py`, `simultaneous_bundle_adjustment.py`, `dem_generate.py`).
5. The argument oracle reports "returned, but a failure flag, NaN or an empty result" apart from "worked",
   and the classes where every call was of that kind are listed (they have had no check at all).

Rule 5: each part is first shown to catch a known bug of its kind (finding 8 for the matchers, 60 for the
resamplers, 36 or 50 for the jacobians). Cost: three to four days on frenchpeas.

### 8.2 F12: truth first

The pipelines of 1.28 against 2.0 stay, as a smoke test: that comparison is the one that found nothing, and it
can't see an old bug. The main part of the rifle session becomes:

1. MSP against geocal for RPC and RSM (item 2 as written), including the F10.3 question of the multi-section
   RSM that geocal writes and MSP refuses.
2. `conform_drv.py` and `oracle_drv.py` run on rifle over real objects: real orbits, cameras and RSMs, the
   AirMSPI classes (never run in this phase, and not under the thread sanitizer either), the ten classes that
   need JPL data, the classes with no factory object.
3. Finding 71 and the open F8.3 questions that need ISIS or VICAR data.
4. F4b's chain on a real scene where there is ground truth to compare with.

About two days more than planned.

### 8.3 F11: finish the sweeps first

F3 gave the most wrong results per hour and read about half of what its greps listed (130 of 318 range checks,
120 of 300 coordinate casts, 50 of 105 `mutable` members, 50 of 280 array function bodies). Not reached: the
`rsm_*` files, `resampler.cc`, `tiled_file.h`, `shared_tile_cache.h`, `geocal_gdal`, the HDF files, `Oco3/`,
most of `Mspi/` and `Msp/`, the CartLab VICAR files, most binding lambda bodies. F11 starts with those, one
reader per pattern, for the patterns that paid: line and sample against x and y, the half pixel, `<` against
`<=` at the last element, a setter that doesn't notify, a wrapper that doesn't observe, `read_double` not
overridden. The two readers over the top of the risk map come after, and skip the files that F3, F4 and the
mutation runs already covered well. No change in cost.

### 8.4 The binding layer: two probes still open

The regressions that were found are here. (a) Python subclasses through the trampolines (the note in
`bug_hunt_findings.md` §4 from finding 24): for every class with `NB_TRAMPOLINE`, a subclass that overrides
only what is pure, used from python and through a C++ holder, then one that overrides each virtual. (b) Code
the sessions didn't write: the ECOSTRESS python tests (`/data2/smythdata/ecostress-level1`, branch
`geocal_2.0`) run against 2.0, if it installs here; MAIA and OCO-3 on rifle. Half a day each.

### 8.5 Where less is spent

* **Reruns.** F2's C++ tools are not run again (no finding, used up); vulture and ruff's unused argument
  report are (cheap, 20 findings). Of F1 only the sanitizer run of the typed probe and the trap run; not
  valgrind, the random order, the time zones or the paths. F6 as planned (scripted).
* **F7.** Archives are trusted input (maintainer, 2026-11-29): no more archive damage or fuzzing after the
  run in progress. Fuzzing stays for what comes from outside (TRE and DES strings, VICAR labels, time strings).
* **F14.** T0 to T3 and the procedure (T7). T4's many tile case and T6 (sanitizer builds of the libraries)
  only if time is left: they guard against env changes, they don't find present bugs.
* **F10 items 2 to 4** get no more time; the lists go to the fix plan.

### 8.6 F13: the candidates, and a final review

1. **The candidates table.** About 25 items seen by reading and never run are only in step records (F3: 13,
   among them `CcorrMatcher::match_mask` and the last offset, `ConstantSpacingFrameletTimeTable` and the half
   line, the resampler's two half pixel rules, `RsmMultiSection::clone` and the z range; F8.3:
   `TiePointCollectPicmtch` and image 2's map, `mars_fix_projection` in the southern hemisphere; F5: three open
   questions; F10: `dem_generate.py:330`, `dem_map_info.cc:74` and `:256`). They get a numbered table in
   `bug_hunt_findings.md` now, and each is run as a small program (or closed as not a bug) before F13 starts.
   About a day.
2. **A final review**, as the last thing: a session that took no part reads the full findings list, the step
   records and this plan and is asked what was not looked at and which "not done" lines matter. Its answer
   goes to the maintainer with the fix plan.

Net cost: about six days added, about the same taken out.
