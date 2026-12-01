# GeoCal C++ Modernization and Third-Party Library Plan

**Date:** 2026-10-22 (revised the same day after maintainer feedback; updated 2026-11-07 from the finished skeleton
rehearsal, §0, then from an independent review of this plan, §0.5; updated 2026-11-09 from the skeleton's fresh review
and its serialization/Blitz plan, §0.6)
**Status (2026-11-19):** in progress on `develop_2_0`. Phase T is complete (2026-11-10, tag `phaseT-tests-rc3`:
C++ coverage from the C++ tests alone went from 57% to 88.9% on rifle, 91.8% with Python; Python package 86.5%;
about 40 library bugs fixed). Phase 0, Phase 1 and the "Before Phase 2" step are done (2026-11-13), and Phase 2
(2026-11-14), review pass 1 and Phase 3 (2026-11-15), Phase 4 with its rifle run and the plan review
after it (2026-11-15), and Phase 5 with its rifle run and the plan review after it (2026-11-16). **Phase 6
(nanobind) is done** (2026-11-19, tag `nanobind-1`, local): steps 1 to 10, the end of phase checks, review pass 2
and its fixes R0–R8, its re-review and fixes B0–B6, three rifle runs, and the plan review after it (§0.12). Next:
Phase 10's cheap steps and their fix batch are done (2026-11-20, with the fourth rifle run); Phase 7a is in progress. Phases 7–9 have not started
(Phase 7 reshaped into 7a, scheduled, and 7b, gated, and Phase 9,
a wheel beside the conda package, added, both 2026-11-17; Phase 10, finding the remaining bugs, added
2026-11-19, `bug_finding_plan.md`, its six decisions accepted the same day). What is still open from the finished phases, and who owns it, is in
"Current state and open items" below. The plan was reviewed against the tree on 2026-11-13 (§0.7), after
Phase 2 on 2026-11-14 (§0.8), after Phase 3 on 2026-11-15 (§0.9), after Phase 4 on 2026-11-15 (§0.10),
after Phase 5 on 2026-11-16 (§0.11) and after Phase 6 on 2026-11-19 (§0.12).
**Where the record is:** `modernization_progress_log.md` has what each finished step did, measured and found.
This file is the plan: what each step is for, a one-line status, and what is left. When a step is finished, put
the details in the log and update the status here.
**Where the work starts (2026-10-23):** every step is first rehearsed in the small `swig-rules-skeleton` repository, renamed
`cxx-python-skeleton` on 2026-11-06 (`/home/smyth/Local/cxx-python-skeleton` on rifle,
`/data2/smythdata/cxx-python-skeleton` on frenchpeas; branch
`modernize`), following
`claude_notes/implementation_plan.md` there (its §0 has the status and next step). geocal work begins once the skeleton
has worked out the problems.
**The skeleton has finished its phases (2026-11-07):** S0–S7, then three code review passes, each with a fix plan,
all done (the third, T0–T9, on 2026-11-07). On 2026-11-09 a fourth, fresh review and a plan from it (E0–E9) kept
Boost.Serialization and Blitz, put a macro layer between class code and Boost, switched the stack trace to
`std::stacktrace`, removed the last SWIG names and deprecated the sqlite shelve (§0.6). §0 says what that found and
what it changes here; §0.4 and §0.6 map every item of the skeleton's notes for geocal to a step of this plan.
**Next:** Phase 10's later steps (F3 to F14; the cheap steps were done 2026-11-19; F5, F4, F3, F8 and F10 done 2026-11-28, findings to 72), then Phase 11 (the fixes, once the list is complete; maintainer 2026-11-28), by sessions that didn't write the code under test (maintainer's decision 6 of 2026-11-19), so not by the session that did Phases 8 and 9. Phase 8 done 2026-11-27 (its closing rifle run clean, `phase8_rifle_results3.md`, merged `2683637e1`); Phase 9 (the wheel) done 2026-11-27. Phase 8 steps 8.6 to 8.10 done 2026-11-24 to 27 (`phase8_threading_plan.md`; full check clean at `bf8915e11`'s parent). Steps 8.1 to 8.4, 8.5a (`PerThread<T>`) and 8.5 (groups 1 to 9) done 2026-11-22 to 24, and the rifle run after 8.5 was clean (merged 2026-11-24, `phase8_rifle_results.md`) (detailed plan: `phase8_threading_plan.md`, 2026-11-22). The Phase 10 fix batches 2, 2b and 2c (findings 21 to 23 and 26 to 30; 24 and 25 were fixed before them) are done (2026-11-21, progress log); their old-code fixes are backport batch 7 (`maintain_1.28` `e0d44d2c6`). Phase 7a is done, its rifle run clean (merged 2026-11-21, `phase7a_rifle_results.md`). Decided 2026-11-19 (§0.12): the cheap steps' findings are fixed
before Phase 7a, and Phase 10's later steps come after Phase 9.
**Phase T, test expansion, comes first (added 2026-11-08 at the maintainer's request):** before anything else in
§5, raise geocal's test coverage so the later phases have a safety net. Measured on 2026-11-08: the C++ tests run 57%
of the C++ library (62% with the Python tests), the Python tests 59% of the `geocal` package, and 14% of the wrapped
methods are called from Python. Plan, measurements and targets: `test_expansion_plan.md`. The skeleton's third fix
plan is independent of Phase T; it only had to come before Phase 0 step 9, and is done.
**Scope:** The C++ library (`lib/`), its build system, and the third-party C++
libraries it depends on. Python-only code is covered only where the C++ work
affects it (the SWIG bindings, pickling), except for Phase T's tests, which
cover the Python package too.

This document builds on `CODE_QUALITY_ANALYSIS.md` and `progress.md` (both
from 2026-05-12) and on the other notes in `claude_notes/`. Those earlier
documents get some facts wrong, so every number below was measured from the
current tree (`git ls-files`, generated `*_wrap.cc` excluded) and from the
reference pixi environment at `../geocal-build/build-pixi`.

## Current state and open items (2026-11-19)

Checked against the tree at `f5aa9bdf` (tag `nanobind-1`: Phase 6 done, its third rifle run merged; §0.12).

**Done** (the record of each is in `modernization_progress_log.md`): Phase T; Phase 0, including the real
ECOSTRESS archives (2026-11-14); Phase 1; the "Before Phase 2" step (the bug triage, the rifle checks with MSP
and the JPL data, the first manual sanitizer and clang 22 builds, backport batch 1: 105 commits on
`maintain_1.28`, built and tested with gcc 15.2 and gcc 11.2, not pushed); Phase 2 (library swaps; end of
phase checks passed on frenchpeas 2026-11-14, sanitizer and clang builds included); and **review pass 1**
(2026-11-14): the review and its fixes P1–P6 (`code_review_pass1_2026-11-14.md`), the env update to the new
afids packages (python 3.14, Boost 1.92, gcc 16), the end checks on that env (`check_all.sh` over the five
builds, `make installcheck` with no failure, the sanitizer build), the header rerun of the wide clang-tidy run
(no bug), and backport batch 2 (10 commits on `maintain_1.28`, gcc 15.2 and gcc 11.2, not pushed). rifle's
MSPI-Shared fixes are merged. **Phase 3** (GSL removed, Eigen and Boost instead, §3.4; 2026-11-15): end of
phase checks passed on frenchpeas (`check_all.sh` over the five builds, `make installcheck`, the sanitizer
build, coverage unchanged at 89.0% / 90.9%), **the Phase 3 run on rifle** (2026-11-15, log: the MSP build and
the MSPI-Shared build pass; the ISIS tests are `manual`; ISIS and MSPI-Shared are tested in separate
environments, `CLAUDE.md`) and the plan review after it (§0.9). **Phase 4** (`std::optional`, `std::array`;
2026-11-15): steps 1–5, the end of phase checks on frenchpeas, and **the Phase 4 rifle run** (MSP and
MSPI-Shared builds pass; a small HDF4 AirMSPI file and a test for the HDF4 path) (log, "Phase 4"); no archive
changed; and the plan review after it (§0.10). **Phase 5** (`std::shared_ptr`; 2026-11-16, frenchpeas):
the baseline on the tag `swig-final` (`geocal-build/phase5_baseline`), steps 1–6 and 8 (7, optional, skipped),
ECOSTRESS `geocal_2.0` `4ebd7c1`, the end of phase checks (C++ only; C++ coverage 90.4%, the same
covered lines as the baseline, counted without the wrapper-only header code), and **the Phase 5 rifle run** (both
builds pass, no source change) (log, "Phase 5" and "Phase 5 rifle run"), and the plan review after it
(§0.11). No archive changed. **Phase 6** (nanobind; 2026-11-16 to 2026-11-19): the ten steps, SWIG removed, the
end of phase checks (python tests in the sanitizer and clang builds for the first time), review pass 2 and its
re-review with their fixes (R0–R8, B0–B6), backport batches 4 and 5, three rifle runs (MSP, ISIS `--run-manual`,
AirMSPI, `airmspi_dem --run-long`), tag `nanobind-1` (`f5aa9bdf`), and the plan review after it (§0.12).
**Phase 10's cheap steps** (F0, F1, F2, F6, F10.1; 2026-11-19, by geocal-repo-a6): findings 1 to 20, and **their fix
batch** (`bug_hunt_fix_plan_1.md`, 2026-11-19/20): all but 19 fixed (left, D7), with python and C++ tests; the
finder's reruns confirmed them and found one regression, fixed (`80768ea5`); backport batch 6 (`maintain_1.28`
`b3e5c188`). Findings 21 to 23 from these steps, and 26 to 30 found while fixing them (reviews of the fix batches, a test, missing docstrings), were fixed in fix batches 2, 2b and 2c (2026-11-21); 24 and 25 separately before them. **The fourth rifle run**
(2026-11-20, `phase6_rifle_results4.md`): MSP, AirMSPI and the JPL data pass; two test fixes made there.

**Phase 7a.1** (GDAL RAII), **7a.2** (FFTW → pocketfft), **7a.3** (`read_ptr` → `read_into`) and **7a.4**
(`_GLIBCXX_ASSERTIONS` in release builds) done 2026-11-20.

**Next:** the rifle run for 7a.

**Reminders for the maintainer** (pushes, the shared m4 upstream, package builds): §12, at each phase end.

**Open from the finished phases, each with its owner:**

| Item | Owner |
|---|---|
| ~~The triage's Phase 6 rows (#59, 66, 67, 69–77)~~ Done 2026-11-17 (Phase 6 step 7; log) | — |
| ~~The stack trace test through a python subclass (Phase 1 item 6)~~ Done 2026-11-17 (Phase 6 step 7) | — |
| ~~**rifle has no per test SWIG baseline** (counts only), and it is the only machine with the MSP, ISIS, AirMSPI and JPL data tests~~ Done 2026-11-16, including the ISIS `--run-manual` run (Phase 6 "Before starting" 1) | — |
| ~~The skeleton's converter doesn't run over geocal's `.i` files; the skeleton doesn't have geocal's fixes to the files Phase 6 copies (§11.2), the shelve shim, or samples of seven geocal patterns (§0.11)~~ Done 2026-11-16 (Phase 6 "Before starting" 3; log) | — |
| ~~`api.txt` can't be compared across the change of generator~~ Done 2026-11-16: `script/api_snapshot.py --names`, on both machines | — |
| ~~`unit_test_data/rpc_example.pkl` is a SWIG pickle~~ Done (Phase 6): the stub `geocal_swig` package loads it | — |
| ~~clang-tidy checks that change signatures SWIG sees~~ Done 2026-11-17 (Phase 6 step 10) | — |
| ~~`make_shared` (about 850 sites)~~ Done 2026-11-16 (Phase 5 step 6): 371 sites in 126 files, the rest were already `make_shared` after the script | — |
| ~~`const_pointer` drops `const` (skeleton review §5.4, §0.6): its 7 callers~~ Done 2026-11-16 (Phase 5 step 3): none writes through it; said in its comment | — |
| ~~Backport batch 3~~ Done 2026-11-15 (log): 3 commits on `maintain_1.28` (`dde7e622`), gcc 15.2 and gcc 11.2, not pushed | — |
| ~~A tag on the last SWIG commit~~ Done 2026-11-16: `swig-final` (`10c6204d`), local, not pushed | — |
| ~~Phase 2 on rifle: an MSP build, the Boost ≥ 1.88 path of `boost_pcall.h`, and `ecostress_archive_check`~~ Done 2026-11-14 on rifle (log): MSP build and `ecostress_archive_check` pass; Boost 1.92 builds and passes the C++ tests 214/214 | —. Since then (review pass 1) the test needs ECOSTRESS's `geocal_2.0` branch; rifle pulled it from frenchpeas on 2026-11-15 |
| ~~New afids packages for frenchpeas~~ Done 2026-11-14 (log): the default env is on the `_2` packages (python 3.14, Boost 1.92, gcc 16, automake 1.20; the generated autotools files regenerated), the python 3.14 `forkserver` failures fixed. `env/gcc14` stays at the minimums (Boost 1.84, python 3.13) on its older packages | — |
| The ECOSTRESS sources that `ecostress_archive_check` compiles break as geocal's API changes: ~~one include in Phase 3~~ (done 2026-11-14, ECOSTRESS `geocal_2.0` `77f1cf1`), ~~two lines in Phase 4~~ (done 2026-11-15, `1f54a6c`), ~~then every pointer in Phase 5~~ (done 2026-11-16, `4ebd7c1`; §5 Phases 4–5, "The ECOSTRESS C++ library" steps E3 and E4). Each later API change needs the same | The phase that changes the API, on the `geocal_2.0` branch of `ecostress-level1` (decided 2026-11-14, §10) |
| ~~The 4 bug fixes of Phase 2~~ Ported in backport batch 2 (2026-11-14) | — |
| ~~rifle's MSPI-Shared fixes (`7259d360`) for `maintain_1.28`~~ Ported on rifle 2026-11-14 (log): `maintain_1.28` `11acb154` | — |
| ~~`geocal.pc` assumes a libtool consumer: `-R` in its `Libs`, which gcc rejects~~ Done 2026-11-15 (maintainer: fix it in the shared m4): `-R` is `-Wl,-rpath,` in the shared macros, `geocal.pc.in` and `geocal.am`, and `geocal.pc` names VICAR RTL and carto (`GEOCAL_PC_EXTRA_LIBS`). `pkg-config --cflags --libs geocal` links with conda's g++, the system g++ and clang++. The m4 change has to go upstream (§12) | §12 |
| ~~libblitz build 1002: installs `blitz/llvm/bzconfig.h` too, and never Blitz's Boost.Serialization~~ Done 2026-11-15: in the channel (maintainer), pinned in `env/linux`, `env/gcc14` and `env/newest` (locks: only libblitz changed); the shim is gone from `build-clang` and `script/run_clang_tidy.sh` | — |
| The `env/osx` lock doesn't have Eigen yet (Phase 3 added it to the manifest; locking needs the afids osx packages) | Next time on a Mac |
| rifle's edits to MSPI-Shared (`~/Local/MSPI-Shared`, its own repository): no `libboost_system` (Boost 1.92), GEOS 3.15's `CascadedPolygonUnion`, gcc 16 paths in `libtool.local`. ~~Not committed there~~ Committed by the maintainer 2026-11-15 | — |
| The AirMSPI tests read HDF5 files now (the V001 HDF4 file was regenerated), so the HDF4 path of the AirMSPI readers has no test; `airmspi_dem` has never run past its first step (it stops on #59, a non-strict xfail) | HDF4: the path stays (maintainer, 2026-11-15, §10 "Still open" 17); ~~a small HDF4 test file and a test for it~~ done at the Phase 4 rifle run (`airmspi_synth_hdf4.hdf`, `test_synthetic_hdf4`). ~~`airmspi_dem`: Phase 6, with #59~~ #59 fixed, and `airmspi_dem --run-long` passed on rifle (2026-11-18) |
| The 14 ISIS tests are `manual` (they need large `.cub` files that only exist in a development checkout), so no regular run has them | Note. Run at each phase end that touches them (Phase 6: 48 passed, 3 skipped, rifle 2026-11-18) |
| ~~`pytest.SkipTest` (doesn't exist; `pytest.skip`) in two tests, also on `maintain_1.28`~~ Ported in backport batch 3 (2026-11-15) | — |
| `make -j` right after an `.am` change sometimes stops with "Makefile.in Error 9" once automake has rewritten `Makefile.in`; rerunning make goes on (seen twice in Phase 3, automake 1.20) | Note; look at it if it gets in the way |
| `script/ci_local.sh`'s environments on rifle (the SPICE/Boost clash; log entry of 2026-11-13) | Deferred (maintainer, 2026-11-13): low priority, not to be dropped, blocks nothing |
| The regenerated `bindings/python/msp_swig/msp_wrap.*` differ from the committed ones (rifle, 2026-11-13; only rifle can regenerate them) | ~~Left until Phase 6~~ Gone with SWIG: MSP is the nanobind module `msp_cxx` (Phase 6 step 5) |
| `SQLiteShelf`, `shelve_dir` and the last `.db` uses (Phase 0 step 10) | Phase 6, with the rename to `cxx_shelve` (maintainer, 2026-11-13). *Done 2026-11-17* (step 6); rifle converts `sba_test.py`'s `tp_data.db` |
| Later backport batches to `maintain_1.28` (rifle pulled the branch through batch 2 on 2026-11-15; batches 3, 4 (2026-11-18, review pass 2), 5 (2026-11-19, its re-review) and 6 (2026-11-20, Phase 10 fix plan 1) are on frenchpeas only) | After each review pass (§5 "Review passes") and each Phase 10 fix batch; pending list in the log |
| Phase 10's findings 1 to 20 are fixed (fix plan 1), except 19 (left, D7: Boost.Serialization's pointer loading, with review pass 2 §3.13). New since: 21 (`MaterialDetect.material_raster_image(Class_id)` hidden by the property of the same name), 22 (`VicarLiteFile` of a missing file gives a bare `basic_ios::clear` error), 23 (a bad RSM TRE grid size reaches `resize`: `std::bad_alloc`, an abort in the sanitizer build). All old | The next Phase 10 fix batch |
| Review pass 2 §3.13: `director_load` not exception safe | The skeleton first, then copied back (§11.2) |
| ECOSTRESS's own `L1bGeoQaFile.tpcol()` fails on collection 3 files (their tie point datasets are empty); found 2026-11-14, a bug in ECOSTRESS, not geocal | Downstream (§5 "After this plan") |
| ECOSTRESS's python (`python/ecostress/misc.py`, branch `geocal_2.0`, 4 places) still calls `Vector_Time.push_back`, which 2.0 removed (intended, in the release notes; use `append`); found by the re-review of review pass 2, 2026-11-19 | Downstream (§5 "After this plan") |
| The downstream repositories, the conda package, the merge to `master` | Out of scope (maintainer, 2026-11-13): planned later; advice in §5 "After this plan" |

**Standing rules:** the sanitizer build and a clang 22 build are run by hand at the end of each phase and before
a review pass (maintainer, 2026-11-12; setup in the log's 2026-11-13 entries). A bug fix on `develop_2_0` gets a
line in the log's backport list in the same commit. A phase ends with a run on rifle (MSP and the JPL data in
`build-pixi`, and the MSPI-Shared build `build-mspi-shared` for the AirMSPI classes, added 2026-11-14; they are
two environments, `CLAUDE.md` "Two test environments on rifle"; rifle first pulls `develop_2_0` from frenchpeas
and runs `make update-env`) and a review of this plan (§0.7 to §0.12). What a phase finds that framework or the skeleton should take gets a row in §11
in the same commit. **Keep §11.1 current (maintainer, 2026-11-24):** framework's sessions can't see the Claude memory
of geocal's sessions, only these files. So whenever a lesson is learned, whether it is a maintainer's preference,
a working practice, a tooling trap or a design finding, it gets a §11.1 row then and there (or extends one).
Don't save it only to memory. And at each phase end, as part of the plan review, go through the memory index for
anything framework could use that §11.1 doesn't have yet.

## 0. What the skeleton rehearsal found (added 2026-11-07)

Sources, all in the skeleton's `claude_notes/`: `implementation_plan.md` (§0 status, "Notes for geocal" table,
progress log, §13 decisions), `code_review_2026-11-06.md` with `code_review_fix_plan.md` (steps R0–R9),
`code_review_2026-11-07.md` with `code_review_2026-11-07_fix_plan.md` (F0–F10), and
`code_review_2026-11-07_third.md` with `code_review_2026-11-07_third_fix_plan.md` (T0–T9), and (2026-11-09)
`code_review_2026-11-09_fresh_look.md` with `serialization_blitz_plan.md` (E0–E9) and `local_ci.md`. "Skeleton
decision N" below means item N of that plan's §13, or D1–D30 of the fix plans.

### 0.1 Where the skeleton is

* Phases S0–S7 are done. The skeleton is C++23 with gcc 14 as the minimum (skeleton decision 22), uses
  `std::shared_ptr`, `std::optional` and `std::array`, has nanobind bindings (SWIG was removed in S6.6), and uses
  `mdspan` for raw pointer plus size interfaces (S7).
* Everything named after SWIG was renamed on 2026-11-06 (skeleton decision 23): `swig_rules/` →
  `cxx_python_rules/`, `SWIG_MAPPER_NAMESPACE` → `CXX_PYTHON_RULES_NAMESPACE`, `skeleton_swig` →
  `skeleton_cxx._bindings`. Its notes from before the rename use the old names.
* The order that worked: S0 → ST (test hardening) → S1 → S2 → S3 → **S5 (samples of geocal's class patterns)
  before S4** → S4 (`std::shared_ptr`) → S6 (nanobind) → S7. S5 had to come before S4 because S4 breaks the python
  bindings until S6, and the samples' SWIG results were the S6 target. The bindings were broken for one day.
* After S7, three fresh code reviews, each followed by a fix plan, all done by 2026-11-07 (CI was deferred, and is
  now a local script, §0.6).
* 2026-11-09: a fourth review found the code modern and the foundations (Boost.Serialization, Blitz, autotools)
  deliberately old, and a plan from it (E0–E9) was carried out the same day. §0.6 has its items for geocal.

### 0.2 What each review pass found that the phases had missed

All findings were confirmed with small test programs before being called bugs.

| Pass | Found | Fixed in the skeleton? | geocal today (checked 2026-11-07) |
|---|---|---|---|
| **1** (2026-11-06, after S7) | **Bugs in code that came from geocal and framework:** Blitz serialization scrambles column-major arrays, reads reversed arrays out of bounds, and scrambles a load into a column-major target, with no error in any case; copying an `Observer` copies its self pointer, so registering the copy registers the original; loading an archive `chdir`s the whole process, which is unsafe with threads. **Bugs from the conversion:** `None` for a `shared_ptr` argument crashes python; C++ writes into read-only numpy arrays; the rules library hard-coded `Skeleton::`. **Old idioms:** implicit converting constructors, `typedef`, `const_cast` where `mutable` belongs, `std::map` as a public base, `range_check` macros, two exception types for the same errors, autoconf macros leaking from installed headers, 13 uninitialized members (the review named 4). **Bindings** that still looked generated. | Yes (R1–R9). Bindings rewritten by hand (2,704 → 1,561 lines) and the converter changed to write that style; strict warning flags; `.clang-tidy` grew from 7 checks to 17 plus `bugprone-*`. | The Blitz serialization and Observer copy bugs and the `chdir` are in geocal's code now (same code). The Blitz ones are latent: geocal serializes no column-major, reversed or nonzero-base array (plan review). **`None` for a `shared_ptr` argument crashes geocal's SWIG bindings too** (`ScaleImage(None, 2.0)` segfaults, confirmed 2026-11-07). The rest is code geocal gets in Phases 1 and 6. |
| **2** (2026-11-07) | **Rules-library bugs:** nested serialization (pickling a python subclass object that holds a C++ object) loses every `weak_ptr` written after it; `serialize_shared_ptr.h` has no include guard; XML archives that hold a python subclass aren't text, so the python string functions failed; the type registry key was shared by all projects. **Tooling gaps:** no sanitizer option, and the hand-configured ASan build **turned out not to be compiled with ASan at all** (configure replaced the `CXXFLAGS` given by hand); no UBSan, no `_GLIBCXX_ASSERTIONS`, no clang build, no CI. Thread safety not written down. Comments full of phase and review history. `configure` accepted Boost 1.46. | Yes (F1–F10), except CI (deferred). Found on the way: pytest's temporary directory was in the source tree, shared by every build directory, so two builds testing at once broke each other. | The `weak_ptr` and include-guard bugs are in geocal's `swig_rules/lib` now (the same commented-out code and unused `ptr_serialize_depth`; no guard). No geocal class serializes a `weak_ptr`, so the first affects downstream code, not geocal's own classes. `configure.ac` still asks for Boost 1.46. |
| **3** (2026-11-07) | **Bugs at the boundaries, where the tests only ran the happy path:** a python file object whose `write`/`read` raises is silently ignored by the C++ stream adapters; **an archive write to a full disk reports success for small archives, and hangs forever for `.gz`**; python 3.12 passes `configure` but the code needs 3.13; the `.sample` files geocal copies had drifted from the live files; `from skeleton import *` missed the C++ classes. | Yes (T0–T9, done 2026-11-07). | **The archive write bug is in geocal now, confirmed 2026-11-07** with the installed geocal on frenchpeas: `serialize_write` of an `ImageCoordinate` to `/dev/full`, plain or `.gz`, returns with no error; a 20,000-entry `GenericObjectMap` gives `RuntimeError: output stream error` as a plain file and **hangs** (killed after 25 s) as `.gz`. **Also confirmed** (plan review): writing to a nonexistent directory (`/nonexistent_dir_xyz/a.xml`, also `.xml.gz` and `.bin`) returns with no error; geocal's `OstreamCompress` never checks that the file opened (the skeleton fixed that earlier, in R3.3). Both geocal envs (linux, osx) are on python 3.13.7. geocal has no `__all__`. |

### 0.3 What the passes show, and what it means here

1. **Converting code doesn't find its bugs.** The phases changed types and tools across the whole code and kept all
   tests passing, but the serious bugs found afterwards were old ones the conversion carried along unexamined. geocal
   has the same code, so it has those bugs now. **Here:** fix them early, in a new Phase 0 step 9, rather than in
   whichever phase happens to touch the file.
2. **Each pass found less, and further out.** Pass 1 found bugs and old idioms everywhere, pass 2 the shared rules
   library and the tooling, pass 3 only the boundaries. The third pass still found two bugs that lose data, so one
   review would have been too few. **Here:** review passes are part of the plan (§5 "Review passes").
3. **Most bugs sat where the tests only ran the happy path:** a `BytesIO` that never fails, a disk that never fills,
   the newest python, the live file rather than its copy, valid arguments only. **Here:** when a phase converts a
   feature, add at least one failure-path test for it (a bad argument from python, a failing file, a wrong type, the
   copied file rather than the original).
4. **Checks that didn't check.** The ASan build that wasn't built with ASan; `make check` testing the installed
   library (§6.1); a warning flag tried with `-fsyntax-only`, which never runs it (`-Wnull-dereference`); samples
   nobody compared with the live files; a minimum python no build used. **Here:** when adding a check, break
   something on purpose once and see the check fail (the skeleton did this for `script/check_all.sh` and its
   type-registration test).
5. **Copies drift.** Files copied by hand (between the repositories, or into `.sample` files) drifted within a day.
   The skeleton will generate its samples (third fix plan T4). **Here:** copy from the skeleton only by diffing file by
   file (skeleton decision 15), and take samples only from generated ones.
6. **Baselines made each step checkable.** Each fix plan began with recorded test counts, an API snapshot
   (`script/api_snapshot.py`), a byte-for-byte golden archive comparison and strict-`xfail` reproductions of each bug,
   and ended with a table of checks (mostly `grep -r`) showing each problem gone. **Here:** the same tools come in
   Phase 0 step 4, and each phase records a baseline before it starts.
7. **Fix plans need their own review.** An independent review of the first fix plan found 13 errors and 11 omissions
   before any code changed, for example deleting typedefs that were in use, and a fix that covered only one of three
   related bugs. **Here:** have each geocal phase plan reviewed the same way before starting it.

### 0.4 The skeleton's "Notes for geocal", item by item

The skeleton plan §0 asks a geocal session to check each item of its "Notes for geocal" table against geocal's code
and record where it goes. The second and third fix plans have their own short lists, included here. "Step 4a" and
"step 9" are Phase 0 steps.

**The "geocal today" columns here and in §0.6 are a snapshot of 2026-11-07 and 2026-11-09**, before the work.
Every row whose last column names Phase 0 or Phase 1 is done since, except as "Current state and open items"
says.

| Skeleton item | geocal today | Where in this plan |
|---|---|---|
| `python-install`: uninstall from the prefix first, then `--ignore-installed` (ST.7, decision 17) | Still `--force-reinstall` (`python/python.am`) | Phase 0 step 9 |
| `"blah"` seed in `print_to_string`/`Exception`; the `Exception` copy loses its position (ST.7) | Still in `printable.h`, `geocal_exception.h`, `lib/Msp/msp.h`, `lib/swig_quaternion.i`; the copy uses `s_.str(cp)` | Phase 0 step 9 |
| jsonpickle `DeprecationWarning`: pass `keys=True` | Not passed (`sqlite_shelf.py`) | Phase 0 step 9 |
| `swig_array.i` typemaps crash on bad input (ST.3) | Unfixed copy | Step 4a (regenerate the wrappers) |
| `skip_weak_ptr_handling(true)` used stale marks (ST.5) | Nobody calls it | Step 4a |
| doxygen `DOT_MULTI_TARGETS` obsolete in doxygen 1.18 | Still set (doxygen 1.13), in `swig_rules/doxygen_single.cfg` and `config/doxygen.cfg` | The step 4a copy drops it from `doxygen_single.cfg`; remove it from `config/doxygen.cfg` (which stays for the C++ API docs) when doxygen is updated |
| Measure test coverage (gcovr) | Measured 2026-11-08: C++ 57% (C++ tests), 62% (with Python); Python package 59% (`test_expansion_plan.md` §3) | Phase T |
| Diff `swig_rules/` and `config/m4/` file by file before copying (decision 15) | geocal-only settings exist (`swig_rules/__init__.py`) | Step 4a |
| `make check` tests the installed library: per-target rpath (ST.11, decision 18) | `geocal_test_all_LDFLAGS = -no-install $(OPENMP_CFLAGS)` (`geocal.am`); `LD_PRELOAD` workaround | Phase 0 step 9; closes §6.1 |
| `--enable-debug` with no flags; Blitz's `.pc` flags leak `-DNDEBUG -O2` into every build (`ac_blitz.m4`, `ac_enable_debug.m4`) | geocal's copies are the unfixed ones. Debug builds in activated envs also keep `-DNDEBUG` from conda's `CPPFLAGS` and get no `-DBZ_DEBUG`, in geocal and in the skeleton (plan review; skeleton third fix plan T6.11) | Step 4a, after the skeleton's T6.11 |
| `Exception` (S1.5); its stack trace resolved with `dladdr` and one `addr2line` per module (S6). **Superseded 2026-11-09:** `std::stacktrace` with a Boost.Stacktrace fallback (§0.6); don't copy the `addr2line` code | Vendored `backtrace.hpp` base | Phase 1 item 6 |
| clang-format adopted | Done | — |
| Boost → std inside `swig_rules` (S2) | — | Step 4a |
| `std::optional`/`std::array` typemaps (S3); the Boost #319 workaround in `serialize_shared_ptr.h`; `geocal_serialize_support.h` includes `boost/serialization/array.hpp`; a returned `std::array` is a numpy array | — | Typemaps in step 4a; the rest in Phase 4 |
| An observer registered in `load()` is added twice (S5) | geocal's `Observable` doesn't serialize its list | Nothing now; applies if geocal ever serializes observers |
| SWIG pinned to the committed wrappers' version | `4.4.*` | Until Phase 6 |
| `script/boost_to_std_ptr.py`, `serialize_shared_ptr.h`, aliasing `to_ptr` (S4) | — | Phase 5 |
| nanobind bindings and the eight things found in S6 | — | Phase 6 |
| Golden shelves with python subclass objects, written by the SWIG build | None | Phase 0 step 5 |
| C++23; `mdspan` for `read_ptr` (S7); the `AC_PROG_AWK` bootstrap warning; don't name a member `range_check` | C++17 | Phase 0 step 3a (C++23 and the bootstrap warning); `read_ptr` in Phase 7a.3 |
| Rename `swig_rules` → `cxx_python_rules`, `geocal_swig` → `geocal_cxx` | — | Phase 6 |
| `write_shelve` with a `pathlib.Path` | Already converts (`str(Path(fn))`) | Nothing to do |
| Blitz serialization: column-major, reversed and strided arrays, the load side; throw on a nonzero base (R1.1, D1) | Same code (`isStorageContiguous()` and `resize`), latent in geocal; geocal also serializes `Array<Time,1>` and lacks 4 element types | Phase 0 step 9 |
| Copying an `Observer`/`Observable` (R1.2, D2: delete copying) | Same code. The skeleton's trial build found one failure in geocal: `%copyctor QuaternionCamera` | Phase 0 step 9 |
| `blitz_array.h` hard-coded the skeleton's namespace (R1.3) | — | Phase 6 (take the current files) |
| Archive loading `chdir`s the process → per-thread archive base directory (R4.1); `read_shelve` still changes directory (decision "option 2") | `serialize_read_generic` uses `DirChange` | Phase 6, class by class |
| nanobind: `None` crashes; writes into read-only arrays | `None` crashes the SWIG bindings too (`ScaleImage(None, 2.0)`) | Phase 6: the `None` audit (the converter adds no `.none()` by default) |
| Smaller rules-library fixes: python 3.12 error API, rank-generic Blitz serialization, deduplicated `serialize_function.cc` | — | The Blitz part in Phase 0 step 9; the rest with the Phase 6 copy |
| Configuration header with only project macros, carrying the namespace and serialization macros (R1.3, R2.11) | `geocal_config.h` comes from autoheader; `geocal_gdal.h` `#undef`s `PACKAGE_*`; `SWIG_MAPPER_NAMESPACE` is a `-D` flag in `bindings/python/python.am` and `#define`d by hand in 7 files | Phase 1 item 8 |
| `range_check` as functions with `source_location`; `explicit`, default member initializers, rule of zero, `mutable`, `#pragma once` (R1.8, R2) | Macros (`geocal_exception.h`) | Phase 1 items 6 and 9 |
| Hand-written binding style; updated converter (R6) | — | Phase 6 |
| Strict warnings and a wider `.clang-tidy` (R7, F6.8, F6.9) | geocal's `.clang-tidy` still has the 7 S1.3 checks; the skeleton's has 25 entries, including the groups `bugprone-*` and `performance-*` | Phase 1 items 3 and 5 |
| Second review, serialization (F1, F4): per-write `weak_ptr` marks, include guard, registry key per project; in-memory functions renamed | Unfixed. Callers of the old names: `sqlite_shelf.py`, `mars_igc_test.py`, `rsm_grid_test.cc`, `boost_pcall.h` | Marks and guard in Phase 0 step 9; renames and registry in Phase 6 |
| Second review, library and build (F2, F3, F5–F7): sanitizer option, `_GLIBCXX_ASSERTIONS`, `make golden-check`, `check_all.sh`, pytest temp directory, nothrow `Exception` copies, protected `GenericObject` copy (geocal trial: nothing slices), observer lists as `std::vector`, "Thread safety:" lines | — | Tooling in Phase 0 step 4; classes in Phase 1 items 6, 9, 10; observer lists in Phase 5 |
| Docstring table compile time (`doxy2nanobind.py`: 3 min 24 s → 0.6 s on geocal's headers) | — | Phase 6 |
| Third fix plan T1: python stream errors | — | Phase 6 (with `iostream.h` and the converter's flush) |
| T2: archive write errors and the gzip hang | **Confirmed in geocal** (§0.2) | Phase 0 step 9 (the skeleton's T2 is done) |
| T3: python 3.13 minimum (step 0: check geocal's and framework's envs) | geocal: 3.13.7 (linux and osx locks). framework: `python<3.9`, which it must leave anyway | Phase 6 |
| T4: samples generated from the live files | — | Phase 6 (`277b657` predates T4, so step 4a diffs its samples by hand) |
| T6.6: qualify `polymorphic_[io]archive` | 5 files use the short names | Optional, Phase 1 |
| T6.9: `CacheInvalidatedObserver::this_obj()` returns `const&` | geocal has no `CacheInvalidatedObserver` | Nothing to do |
| T7.1: concepts on `serialize_read<T>`, `get<T>` | — | Phase 6 (run the grep the note asks for first) |
| T7.3: module statics set at import | — | Phase 6 |
| T7.4: configure check that Blitz is thread safe | frenchpeas's build env (conda-forge `libblitz`) defines `BZ_THREADSAFE`; the afids build the env files now name (`*_1000`) is unchecked | Phase 0 step 9 |

### 0.5 Independent review of this plan (2026-11-07)

A fresh reviewer (a subagent with no part in writing it) checked this plan
against geocal's code and build, and against the skeleton's notes, code and
git history. All findings were applied; the main ones were spot-checked again
before applying. What it changed:
* **Ordering.** The step 4a copy from `277b657` needs C++20, so the C++23
  switch moved from Phase 1 to Phase 0 step 3a. The step 9 ports are written
  in C++17 (they are backported, and the format-string `Exception` comes in
  Phase 1). `make golden-check` moved to step 5, which creates the corpus.
  `check_all.sh` starts from a warning and lint baseline, because geocal can't
  be warning- or lint-clean before Phase 1.
* **Bugs in geocal it found or confirmed:** archive writes to a directory that
  doesn't exist "succeed" (added to the T2 row); `None` crashes the SWIG
  bindings today (`ScaleImage(None, 2.0)`); a CRTP typo in `RayIntersect`;
  pytest's temporary directory is in the source tree (this plan had said it
  wasn't); debug builds still get `-DNDEBUG` from conda's `CPPFLAGS`, and no
  Blitz bounds checking (also in the skeleton, now its T6.11).
* **Wrong claims corrected:** the nanobind converter adds no `.none()` by
  default (Phase 6 now has a `None` audit); `.db`/`.json` shelves of C++
  objects break with the module rename (§10 open item 9);
  `--without-swig` still compiles the committed wrappers (Phases 5–6 test with
  `make geocal-check`); the rpath fix doesn't cover the build-tree python tests;
  the class-by-class move off `chdir` needs a temporary `DirChange`.
* **Scope:** the `weak_ptr` and Blitz serialization bugs are latent in geocal's
  own classes; the `maintain_1.28` backports are now specified per row; Phase 1
  item 8 also covers the namespace macros (R1.3); stale C++20, SWIG-pin and
  nanobind-"considered" text fixed.

### 0.6 The skeleton's 2026-11-09 work, item by item

Sources: the skeleton's `code_review_2026-11-09_fresh_look.md` ("the review"), `serialization_blitz_plan.md` and its
"Notes for geocal and framework" table, and `local_ci.md`. The review's verdict: the skeleton's own code reads like
C++ written today; what looks old (Boost.Serialization, Blitz, autotools) is a deliberate trade, confirmed again with
measurements: gcc 16.2, Boost 1.92 and `-std=c++26` build with 0 warnings; compile time is 2–8 s a file; nothing else
does what Boost.Serialization does for these projects (graphs of polymorphic objects, run-time format, the `weak_ptr`
rule, python subclasses, old XML files); Blitz is frozen but builds clean. Checked against geocal on 2026-11-09.

| Skeleton item | geocal today | Where in this plan |
|---|---|---|
| **Stay on Boost.Serialization and Blitz**, with written conditions that would reopen each (E4) | — | Decision, §10; §3.3 |
| **Interface rule:** Blitz inside, `mdspan` at interfaces that pass a buffer (E4) | `read_ptr` already planned that way | Decision, §10; Phase 7a.3 |
| **Reflection later** (C++26, gcc 16): generated `serialize()` bodies for simple classes (`reflection_serialize_probe.cc`) | — | Decision, §10 (not scheduled; Phase 7b) |
| **Minimums build** at gcc 14 **and Boost 1.84** and python 3.13 (E1, D19) | The afids manifest has Boost 1.84; the build env has newer | Phase 0 step 3 |
| **Newest-toolchain canary** (gcc 16, newest Boost, unpinned; reported, not blocking) (E1, D20). conda-forge's `compilers` can't be combined with gcc 16: use `gxx_linux-64`/`gcc_linux-64` | — | Phase 0 step 3b |
| **`ax_python_devel.m4` fails with python 3.15** (conda-forge's has no libpython); fixed in the skeleton's `config/m4` | Same unfixed file | Phase 0 step 4a (take this m4 file from the skeleton's current tree, not `277b657`) |
| **Serialization macro layer**: `GEOCAL_SERIALIZABLE()`, `_SPLIT()`, `_WITH_SPLIT()`, `GEOCAL_BASE_OBJECT_NVP`, `GEOCAL_SPLIT_SAVE_LOAD`; converted by `script/serialize_macros.py --prefix GEOCAL` (E2, D21, D23: convert everything) | 185 files with `friend class boost::serialization::access` (276 lines), `BOOST_SERIALIZATION_BASE_OBJECT_NVP` 147 lines in 103 files, `split_member` 23 in 22, 13 direct `base_object`/`make_nvp` uses in 6 files; the observer macro has `split_member` | Phase 1 item 11 |
| **Guard script** `check_engine_names.py` with geocal's allow-list (E3, D22) | — | Phase 1 item 11 |
| **`std::stacktrace`** with a Boost.Stacktrace fallback (macOS), `-lstdc++exp` linked with `-Wl,--exclude-libs,libstdc++exp.a`, `--without-std-stacktrace`; `addr2line` gone; first trace costs memory (GeoCal: +59 MB debug, +25 MB optimized; skeleton: +87 MB) (E7, D25–D27) | Vendored `backtrace.hpp` | Phase 1 item 6 (replaces the `addr2line` plan) |
| **The last SWIG names** (E8): shelve module `cxx_shelve`, no `all.py` in the `*_cxx` package, no `skelswig`-style aliases; comments reword history and keep facts about data | `sqlite_shelf.py`; `geocal_swig` | Phase 6 rename |
| **`python-install` reinstalls modules deleted from the source** (E8 finding): pip reuses setuptools' `python/build`; fix `rm -rf python/build` before a normal install | geocal has `python/build` (no stale file found today) | Phase 0 step 9 (`python-install` row) |
| **Sqlite shelve deprecated** (maintainer, 2026-11-09): `SQLiteShelf` and `file.db:key` names give a `FutureWarning`; only `.xml`/`.bin` from now on; **start removing `.db` uses now** | Programs `abachd`, `airmspi_dem`, `write_image`, `shelve_dir`, `shelve_show` and the usage text of about 10 others, `python/doc/generate_dem.rst`, and about 270 lines of tests (most of them the T6 program tests) | Phase 0 step 10 (new). Tests: being converted (2026-11-09) |
| **License**: the skeleton's `setup.py` said Apache 2.0, copied by mistake; `LICENSE` (BSD 3-clause, Caltech) is right and `COPYING` stays | **Same mistake:** `python/setup.py` says `license="Apache 2.0"`; `LICENSE` is BSD 3-clause. Also `setup.py` version `1.26.1`, `configure.ac` `2.0` | Phase 1 item 12 |
| **`setup.py` → `[project]` in `pyproject.toml`** | `setup.py` plus `pyproject.toml` | Phase 1 item 12 |
| **CI is a local script**, `script/ci_local.sh` (clean clone of a ref or the staged tree, configurations in parallel, logs, pass/fail table; optional commit status through `gh`), not GitHub Actions; geocal gets a copy with its own configuration list (`local_ci.md`, maintainer 2026-11-09) | No CI | Phase 0 step 4 (replaces "CI on the JPL runner") |
| **Archives are trusted input** (CVE-2026-11460 against Boost.Serialization, no fix) | — | Decision, §10 |
| **`libblitz` package** (E5): a compile-and-run test in the recipe; patches for building only, never the API; code must build against conda-forge's unpatched 1.0.2 | Env files ask for the afids `*_1000` build | §3.3; work in `afids-conda-package` |
| **`init_*` functions without a header** (review §4.4): a header with the declarations | — | Phase 6 (the converter writes them) |
| **Docstring names not checked** (review §5.3): a test that `doc("...")` names exist | — | Phase 6 |
| **`const_pointer` drops `const`** (review §5.4): check the callers | 8 calls in `lib/` | Phase 5 |
| **`Observable` defaults** for `add_observer`/`remove_observer` (review §5.2) | Every observable class writes the two overrides | Optional; only as a change to all three projects |
| **Test code may have less debug information than the library** (E7 finding): a stack trace test checks each frame that has a file | — | Phase 1 item 6 (its tests) |

### 0.7 Review of this plan after Phase 1 (2026-11-13)

The plan was read in full against the tree, the log, framework's plan and the skeleton's notes. Changed:

* **Stale status removed:** the header, "Current state and open items" (rewritten as a table of open items with
  owners; the instructions for a rifle session are gone, since the rifle checks are done), Phase 0 steps 1, 4
  and 9, Phase 1 items 6 and 9, §10's "backports are pending".
* **Items that had no owner now have one:** Phase 2 item 6 (tooling leftovers of Phases 0 and 1); Phase 6 lists
  the triage's Phase 6 rows, the python subclass stack trace test and the MSP wrappers; review pass 2 also
  covers what Phases 3–5 change in `lib/`.
* **A gap:** nothing in the plan released 2.0 or moved the downstream repositories, though §3.4, §9 and §10
  rely on a "downstream migration". The maintainer's answer: out of scope, planned later; §5 "After this plan"
  says so and keeps a list of things to consider.
* **Recommendations:** adopt `-Wconversion` in Phase 2 item 5 (the skeleton's flag set has it, and the
  `-Wsign-conversion` method applies; accepted the same day, as were leaving the MSP wrappers until Phase 6
  and removing `SQLiteShelf` with Phase 6's rename, §10); start collecting the ECOSTRESS archives during
  Phase 2 (done 2026-11-14).
* **Rehearsal in the skeleton** doesn't apply to most of Phases 2 and 3 (§5 "How each phase runs").
* **§11 (new):** what framework and the skeleton should take from geocal's work since framework's sync of
  2026-11-12, with pointers from both of their plans.

The rest of the plan was checked and left: the order of Phases 2–8, the Phase 5–6 window, the review passes,
§3 and §7. Not re-measured: the counts in §2.3, §7 and §8 (they are dated, and Phase 2 item 2 has current ones).

### 0.8 Review of this plan after Phase 2 (2026-11-14)

Read in full against the tree at `4d2a941e`, the log, and the ECOSTRESS, framework and skeleton sources where
the plan names them. Changed:

* **The next step was wrong.** The header and "Current state" said Phase 3 was next. §5 "Review passes" puts
  **review pass 1 after Phase 2**, with backport batch 2 after its fix plan, and nothing had started it. Both
  now say so.
* **Stale status removed:** the header's "Next", "Current state" (tree commit, the struck ECOSTRESS row), §2
  and §3.1, §3.2, §3.6, §3.7 (written as work to do; each now says what Phase 2 did), "How each phase runs"
  (the warning and lint baseline is gone since Phase 2 item 6), Phase 0 step 4 and Phase 1 items 3, 5 and 9
  (their "Left" went to Phase 2 and is done), the Phase 2 section (rewritten as a record, like Phases 0 and
  1), §8.3, §9 (the R-tree risk), Phase 8's list.
* **The ECOSTRESS sources break earlier than Phase 5.** The open item said they stop compiling "when
  `boost::shared_ptr` goes". Checked against the eight sources: `ecostress_image_ground_connection.h`
  includes `geocal_gsl_root.h` (Phase 3 renames or removes it), and `ecostress_orbit.cc` assigns a look
  vector to a `boost::array<double, 3>` (Phase 4). Phases 3 and 4 now have a "Before starting" line for it.
  And Phase 5 is the phase where a real archive matters most (the pointer serializer is replaced) and the one
  where the test would be reduced to one archive, so Phase 5 now asks for a converted copy of the eight
  sources rather than offering "the test configured off" as an equal choice (§10: decided, the branch `geocal_2.0`).
* **§3.4 named functions that already have neutral names:** `root`, `root_with_derivative` and `root_list`
  are not `gsl_*`; only the N-D `gsl_root`, `gsl_fit`, `gsl_invert`, `gsl_check` and the header names are.
  ECOSTRESS calls `root` and `root_with_derivative`. Phase 3 says which names stay.
* **Phase 3 had no start list.** Added: Eigen in all the env files (it is in none), what the golden
  archives' fresh-write entries will do when a fit changes, `GSL_LIBS` in `geocal.pc.in`.
* **Items that had no owner:** `geocal.pc` had no `-pthread`, so a downstream compile against the installed
  2.0 headers stopped in Blitz (fixed with this review, release note); ECOSTRESS's `tpcol()` on collection
  3 files (downstream list); the Phase 2 backports (batch 2).
* **§11 had no rows from Phase 2**, though its own rule asks for them in the same commit. Added (framework's
  F2 does the same swaps).
* **`ci_local.sh` never runs the ECOSTRESS classes**: it builds a clean clone, which has no
  `../ecostress-level1` next to it, so `ecostress_archive_check` is SKIP there. Noted in Phase 0 step 5;
  `CI_CONFIGURE_FLAGS=--with-ecostress-source=DIR` turns it on.

Checked and left: Phases 6–8, the review passes' scope, §4, §6, §7, §8.5, the decisions in §10. Not
re-measured: the counts in §2.3, §7 and §8.

### 0.9 Review of this plan after Phase 3 (2026-11-15)

Read against the tree at `039259a7` (Phase 3 and its rifle run merged), the log, the ECOSTRESS `geocal_2.0`
branch and the skeleton's S3 record. The parts about Phases 4 and 5 were checked line by line against the
code; the rest was searched for what Phase 3 and the rifle run made stale. Changed:

* **Stale status removed:** the header and "Current state" (the rifle run and this review are done, Phase 4
  is next), §2's summary of what has changed since 2026-10-22 (GSL is gone, the env is gcc 16), §3.1's GSL
  row, §9's GSL risk, Phase 3's date, the ECOSTRESS section (the branch is on rifle too; E1 and E2 done),
  Phase 5's "eight sources" (the test compiles all 21 since E1).
* **Phase 4 was written from the skeleton, where the change was small. In geocal it isn't.** Measured:
  `boost::array` is 893 uses in 153 files of `lib/` (322 in 38 headers, 473 in 89 `.cc`, 98 in 26 `.i`;
  §2.3's 701 / 105 is from before Phase T's tests), `boost::optional` 65 uses in 11 files. The Phase 4
  section had one paragraph (one sentence of it twice). It is now a list of steps with what each has to
  check.
* **Three things in Phase 4 that the skeleton never had:**
  1. `boost::array<AutoDerivative<double>, 3>` is a SWIG class, `BoostArrayAutoDerivativeDouble_3`, used by
     about 25 argument and `%extend` sites in `ground_coordinate.i`, `look_vector.i`, `orbit.i` and `ipi.i`.
     The skeleton's `%std_array_template` goes through numpy, which can't hold an `AutoDerivative`. Phase 4
     needs its own answer (step 4 there, with a recommendation; §10 "Still open" 18).
  2. `std::array` typemaps exist only for `double` 3, 12, 14, 20 and `bool` 20. geocal also has
     `array<index, D>` (`TiledFile`, a `std::ptrdiff_t` index, in `tiled_file.i`), `double` 2 and 6, and
     `AutoDerivative<double>` 6 (the last three not in any `.i` file today).
  3. A method that returned an `Array_double_3` returns a numpy array. The member properties
     (`%python_attribute_boost_array`: `position`, `look_vector`, the six `Rpc` arrays) already return a copy
     as a numpy array, so those don't change.
* **The golden archives cover both types, with holes:** `Rpc` (`array<double, 20>`, `array<bool, 20>`),
  `Ecr`/`Eci` and the look vectors (`array<T, 3>`, with `AutoDerivative`), `RsmId` (two set
  `optional<int>`) and `RsmRationalPolynomial` (two empty `optional<double>`) are there. Not there: an empty
  `optional<int>`, a set `optional<double>`, and `LocalRcParameter` (two serialized `array<double, 3>`). The
  skeleton's lesson is to write these with the `boost::` types before converting (Phase 4 "Before starting").
* **ECOSTRESS has two `boost::array` lines, not one** (`ecostress_orbit.cc:113` and
  `ecostress_orbit_l0_fix.cc:176`; step E3 said two, the Phase 4 text and the open item one).
* **The rifle run's findings had no owner:** rifle's uncommitted MSPI-Shared edits (§12), the AirMSPI HDF4
  path that no test reads any more (§10 "Still open" 17), `airmspi_dem` never run past #59 (Phase 6), the
  ISIS tests that are `manual` (a `--run-manual` run before the Phase 6 acceptance), `pytest.SkipTest` on
  `maintain_1.28` (backport list). All are rows of "Current state" now.
* **"How each phase runs"** named one rifle environment. It is two since Phase 3, and rifle has to pull and
  update its env first (it failed at configure this time, without Eigen).
* **A wrong line in the log:** the rifle run's entry said the `env/gcc14` lock wasn't changed. The commit
  does change it (`liblzma-devel`). After the merge both locks were installed on frenchpeas with
  `pixi install --locked` (they match their manifests, libblitz 1002 and `liblzma-devel` together).

Checked and left: Phases 6–8, the review passes (pass 2, after Phase 6, already covers what Phases 3–5
change in `lib/`), §4, §6, §7, §11 (Phase 3's rows are there) and the decisions in §10. Not re-measured: the
counts in §2.3, §7 and §8 other than the two above.

### 0.10 Review of this plan after Phase 4 (2026-11-15)

Read against the tree at `87e2ec2a` (Phase 4 and its rifle run merged), the log, the skeleton's S4 record
and commit (`760c38d`), and the ECOSTRESS `geocal_2.0` branch (`1f54a6c`). Phase 5 was checked line by line:
the migration script was run (dry run) over geocal and over ECOSTRESS, and every statement about the build
in the window was checked against the `.am` files and the build directories. The rest was searched for what
Phase 4 made stale. Changed:

* **Stale status removed:** the header, "Current state", §2's summary, §3.1 and §3.2 (`optional` and `array`
  are done), the Phase 4 section, step E3 of the ECOSTRESS table (done, `1f54a6c`), and the
  `ecostress_archive_check` count: the plan said "8 ok" in six places, the program has reported **9 ok**
  since review pass 1.
* **Phase 5 was a paragraph and a list written before geocal's own measurements. It is rewritten as "the
  window", "Before starting", steps and end checks.** What the check found:
  1. **A maintainer mode build would regenerate every wrapper, and `--without-swig` doesn't stop it.** The
     plan said `--without-swig` "only stops the wrappers being regenerated". In maintainer mode each wrapper
     depends on its `.h` and `.cc` as well as its `.i`, and `geocal-check` depends on `BUILT_SOURCES`, so
     after the conversion the first make in `build-pixi`, `build-gcc14`, `build-newest` or `build-clang`
     (all four are maintainer mode builds) would run SWIG over 224 modules and rewrite the committed
     wrappers. And `--without-swig` leaves `HAVE_SWIG` true with `SWIG=/fake_so_fail` (tried in a scratch
     configure), so with it the make fails instead. Phase 5 now starts with a `configure.ac` fix
     (`have_swig=no`; with the conditional false a dry run runs no SWIG), with "no maintainer mode" as the
     fallback that works today.
  2. **"Copy the skeleton's `serialize_shared_ptr.h`" can't be done as written.** geocal's `swig_rules/lib`
     comes from the skeleton's `277b657`, which is *before* S4, and has diverged (format, review fixes, the
     gcc 16 fix); the skeleton's current file includes `director_hook.h`, the nanobind era director hook.
     Phase 5 applies S4's change (`760c38d`) instead: the script, `BOOST_SP_NOEXCEPT`, and the aliasing
     `to_ptr`/`const_pointer`.
  3. **Things the C++-only check doesn't compile:** `bin/picmtch5.cc` (the script was only pointed at `lib`
     and `swig_rules/lib`; `bin` has 8 uses), `lib/Msp/msp.cc` (a source of the MSP python module, so the
     rifle MSP build would not have compiled it at all), and three wrapper-only headers.
  4. **`script/coverage.sh --cpp-only` runs `make all` and `make install`**, so the phase's coverage check
     could not run in the window. To fix before the conversion.
  5. **The env keeps the last installed `geocal`**, so pytest and the programs keep "working" against the
     old library, and `rsm_nitf_test` and the `boost_pcall` tests run against it (and stop running, with no
     failure, after an env update).
  6. **Work assigned to Phase 5 elsewhere that its section didn't have:** `const_pointer` dropping `const`
     (§0.6), the 19 `owning-memory` reports of review pass 1 (log), six direct `null_deleter()` pointers in
     `argus_orbit.cc`, `make format` after the script, the script's place in geocal's `script/` (§3.2 and
     "After this plan" promise it to downstream), `CLAUDE.md`, a tag on the last SWIG commit (the skeleton's
     `swig-final`), and the Phase 6 target as per test results rather than counts.
  7. **Backports:** "Before Phase 2" step 4 calls the point before Phase 5 the last sensible one for a
     backport batch. The pending list is short; batch 3 before Phase 5 was recommended.
* **Decided the same day (maintainer):** the tag, yes; backport batch 3 before Phase 5, yes; maintainer
  mode stays and `configure.ac` is fixed (done, log).
  8. **The optional observer list change is only tidiness here:** geocal doesn't serialize its observer
     lists, so the byte-identity argument copied from the skeleton doesn't apply.
* **Measured for Phase 5** (replacing §2.3's 2917 / 427 from before Phase T): 4,945 changes in 479 files;
  `shared_ptr` 4,012 uses in 471 C++ files and 833 in 139 `.i` files; `make_shared` candidates about 850
  (580 in tests); ECOSTRESS 370 changes in 43 files. The script reports one line for a person to look at.
  Nothing in geocal needs what the script can't do (no `scoped_ptr`, `using boost::`, unqualified names).
* **Checked and found right:** `make geocal-check`, `golden-check` and `ecostress-archive-check` don't
  depend on `all`; `check_all.sh --cxx-only` builds `libgeocal.la` and runs those; the test programs load
  the build's library (`-no-install` rpath), not the env's; `modernize-make-shared` has its default function; the golden corpus has shared and null pointers (17 and
  42 archives) and the python director shelves; MSPI-Shared's `boost::shared_ptr` are private members, so
  it needs no change; ECOSTRESS has no `weak_ptr`, `to_ptr` or `null_deleter`.

Checked and left: Phases 6–8, the review passes, §4, §6, §7, the decisions in §10. §11 has a row for
framework from this review. Not re-measured: the counts in §2.3, §7 and §8 other than the above.

### 0.11 Review of this plan after Phase 5 (2026-11-16)

Read against the tree at `ee8cc081` (Phase 5 and its rifle run), the log, the baseline in
`geocal-build/phase5_baseline`, the skeleton at `e82e739` (its S6 record, `cxx_python_rules/` and
converter) and ECOSTRESS `geocal_2.0` (`4ebd7c1`). Phase 6 was checked by trying things, as Phase 5 was:
the skeleton's converter was run over geocal's `.i` files (into a scratch directory), the rules library
was diffed against the skeleton's, and the baseline's per test results were read. Changed:

* **Stale status removed:** the header, "Next" and "Current state"; the Phase 5 status; Phase 6's triage
  rows (#60 and #65 are closed), its "geocal's envs are on 3.13.7" (the default env is python 3.14.7
  since review pass 1), its list of callers of the renamed serialization functions (five more), and step
  E5 of the ECOSTRESS table.
* **Phase 6 was a design with no order of work. It now has "Measured", "The window", "Before starting",
  ten steps and "End of phase".** What the check found:
  1. **The converter doesn't run over geocal's `.i` files.** It stops reading 5 of the 227
     (two-parameter class templates, `%define` blocks, a forward declaration of a template). With those
     left out, it loses `ImageGroundConnection` (a director; an `#ifdef` and `%rename` before the class),
     can't write `look_vector`, and has no template for six instances. With all of that skipped it writes
     9,360 lines with 310 of 326 classes and 604 `HAND CONVERT` comments in 214 files, most of them
     constructs it doesn't know (49 enums, 35 `%rename`) rather than hand work. In the skeleton the hand
     work was 4% of the lines. So Phase 6 starts in the skeleton, with the converter.
  2. **"Copy the skeleton's current `cxx_python_rules/`" would undo geocal's fixes.** The skeleton's code
     hasn't changed since 2026-11-09, so none of §11.2's rows is there: the read errors that name the
     file and the write through a temporary file (review pass 1), the gcc 16 fix in
     `our_shared_ptr::reset`, and the rest. Those go into the skeleton first.
  3. **Seven geocal patterns have no sample in the skeleton** (enums, `%rename`, two-parameter and
     non-type templates, a bound quaternion, Blitz arrays of `AutoDerivative`, a class derived from a
     `std::vector`, python operators), and **MSP is a second extension module**, not part of the main
     one: `msp.cc` is a source of the python module. `nanobind.am` builds one module; the skeleton's
     `_skeleton_downstream` is the pattern.
  4. **The env change at the start of Phase 6 removes the installed SWIG package**, and nothing can be
     installed again until the new module builds. Two things need that package and exist nowhere else:
     **rifle's per test results** (rifle has only counts, and it alone runs the MSP, ISIS, AirMSPI and
     JPL data tests; the first three are 69 of frenchpeas's 354 skips), and **an API snapshot that can be compared**
     (`api.txt` is docstrings and `(*args)`; all 16,691 lines change with the generator). rifle's
     installed package is the Phase 4 end state, the same as `swig-final` in `lib/`, `python/` and
     `bindings/`, so it can still make both, until `make update-env` runs there.
  5. **The Phase 6 target is 2,165 passing tests, and 1,534 of them are in the `swig_*_test.py` files**
     Phase T wrote. They were written to carry over, with exceptions now listed (108 tests in
     `swig_containers_test.py`, part of which tests SWIG's own library; a helper that reads SWIG's proxy
     source to tell abstract classes; a `__module__` test). A script that compares two junit files test
     by test, with a file of expected differences, is new in "Before starting".
  6. **`unit_test_data/rpc_example.pkl` is a SWIG pickle** two test files read with plain `pickle.load`;
     the planned shim (a `find_class` in the shelve code) doesn't reach it.
  7. **Docstrings need doxygen at build time under nanobind**; SWIG had them in the committed wrappers. A
     build without doxygen gets an empty table. (Four of the eight frenchpeas builds are
     `--without-documentation`, but they still have `DOXYGEN` set from the env, so they would get the
     docstrings.)
  8. **Step E5 said nothing in ECOSTRESS's `lib/` would change.** Two of its files define
     `SWIG_MAPPER_NAMESPACE`, which Phase 6 renames.
  9. **The skeleton's nanobind code has run on python 3.13, gcc 14 and Boost 1.84 to 1.90**; geocal's
     default env is python 3.14, gcc 16 and Boost 1.92. Its canary has been on python 3.14, but its
     record only says the C++ tests passed. Building the skeleton in geocal's env is in "Before
     starting".
  10. **The sanitizer build has never run the python tests**; §4 asks for the binding tests under
      AddressSanitizer. In "End of phase" (`python.am` already has the preload).
* **For the maintainer** (defaults are in Phase 6 "Before starting" 8, so nothing waits on them): where
  the binding files live, doxygen for docstrings, the MSP module's name, that the session edits the
  skeleton, and whether any plain SWIG pickle files are worth a stub `geocal_swig` package.
* **Checked and found right:** 227 `.i` files, 9 directors, 32 null pointer defaults, 8 classes with two
  bases; no `#ifdef SWIG` in any header and the two `SWIG_` macros only in `geocal_config.h.in`; no
  `shared_ptr(p, null_deleter())` left outside `to_ptr`/`const_pointer`; `GenericObject` has no
  `enable_shared_from_this` yet; geocal's build has no `-fvisibility=hidden`; the golden `.db`/`.json`
  and director shelves are in `unit_test_data/golden/python`; `python/` hasn't changed since
  `swig-final`; the `ThreadPool` users are two files.

Checked and left: Phases 7–8, the review passes (pass 2 follows Phase 6), §4, §6, §7, the decisions in
§10 (one stale python version). §11 has rows for framework and the skeleton from this review, §12 a
reminder for rifle. Not re-measured: §2.3, §7 and §8's counts, and `modernize-avoid-c-arrays`' 280.

### 0.12 Review of this plan after Phase 6 (2026-11-19)

Read against the tree at `f5aa9bdf` (tag `nanobind-1`: Phase 6 with review pass 2, its re-review and the third
rifle run), Phase 10's F0 (`9ced4103`, `bug_hunt_findings.md`) and ECOSTRESS `geocal_2.0` on frenchpeas. Phase 7a's
counts were measured again with `grep`, and the order of Phases 8 to 10 was read against Phase 10's decisions.
Changed:

* **Stale status:** the header, "Next" and "Current state" (seven Phase 6 rows closed, two new open rows),
  Phase 6's status, §5's "C++ only during Phases 5–6", Phase 10's "Nothing has been run".
* **What the check found:**
  1. **The order of the last phases contradicted itself.** Phase 8 said "after all the other phases, including
     the review passes"; Phase 9 said "last: after the review passes"; and Phase 10, which took over review
     pass 3, runs its later steps "at the end" (its decision 1, after Phase 9). Each of the three came last.
     Written now as decision A's default: Phase 10's cheap steps → their fixes → 7a → 8 → 9 → Phase 10's
     later steps, with the cheap steps rerun then.
  2. **Phase 10 fixes nothing until F13, but its reason for running the cheap steps early is that a wrong
     result found now doesn't get built on.** F0 has already found two crashes on valid python, also in 1.28
     (`MaterialDetect`'s raster images and `RasterImageTileIterator` hold C++ references to objects nothing
     keeps alive), and `RasterImageTileIterator` is in `raster_image.h`, which 7a.3 changes. Decision B.
  3. **The re-review's "the probe is clean" covered about half the classes.** Its factory had a real object for
     174 classes: wrong constructor calls and unread golden archives were skipped silently (F0, item 1 of its
     report). A probe that skips what it can't build looks like a pass; `script/bug_hunt/` prints what it
     skips. F1's first item is the sanitizer run with the new factory. (§11.1 row.)
  4. **7a.1:** 11 sites, not 12 (the list always had 11); `GDALOpen` results are held in five files.
  5. **7a.2:** `HAVE_FFTW` is 28 lines, not 23; `Fftw2d*` is in five test files and `known_bugs.tsv`, not three.
     The re-review added size and shape checks to these classes, which the pocketfft classes have to keep.
     Neither ECOSTRESS's `lib/` nor framework uses the names.
  6. **7a.3 changes ECOSTRESS:** `EcostressMemoryRasterImageFloat` overrides `read_ptr`, and it is one of the 21
     sources `ecostress_archive_check` compiles ("check first" answered). 13 overrides in geocal, not "about 14".
  7. **`pytest-randomly` is on in every pytest run** since 2026-11-19 (Phase 10 decision 2). `make installcheck`
     in random order passed (2017, the same as in order); rifle's third run used `-p no:randomly`. A failure
     that depends on order is reproduced with the seed pytest prints (`-p randomly --randomly-seed=N`).
     Added to `CLAUDE.md`.
* **For the maintainer** (defaults written into the phases, so nothing waits on them). **Decided 2026-11-19: the
  maintainer accepted the three defaults** (A, B, and the Fable session runs F1):
  * **A. The order of the last phases.** Default: 7a, 8, 9, then Phase 10's later steps (F3 to F13, with the
    cheap steps rerun), so the bug finding covers the threading code. The other order, Phase 10 before
    Phase 8, finds the old bugs before the threading work builds on them, but leaves Phases 8 and 9 without
    the bug finding.
  * **B. When the cheap steps' findings are fixed.** Default: when F0, F1, F2, F6 and F10.1 are done, a fix plan
    in the reviews' form (written by the plan's session with the finders, as F13 says), the fixes, and backport
    batch 6, all before 7a. Phase 10's later steps keep the rule of fixing after F13.
  * **Who runs F1** (about an hour of machine time for its first item; it uses the build directories read
    only). Default: the Fable session, which wrote F0 and none of the code.
* **Checked and found right:** 7a.4's facts (conda's `-D_FORTIFY_SOURCE=2`, `--enable-debug`'s
  `_GLIBCXX_ASSERTIONS`); `mdspan` is in the tree (`cxx_python_rules/lib/blitz_mdspan.h`) for 7a.3; Phase 8's
  prerequisites (pocketfft from 7a.2, the R-tree from Phase 2); the ECOSTRESS rules; §12's items, with two
  new ones below.

Checked and left: Phase 7b's gates (the minimum compiler is still gcc 14), Phase 9's steps (written against
`build-pixi`; to be reviewed before it starts, as it says), §6 to §10. Not re-measured: §2.3, §7 and §8's
counts.

## Branch strategy and constraints from the maintainer

**Branches.**
* **`develop_2_0`** is where the modernization work happens (the current
  branch, 59 commits ahead of `master` on 2026-11-07). GeoCal 2.0 is
  allowed to **break the API**: `std::shared_ptr`, nanobind, C++23.
* **`master` → `maintain_1.28`** (name confirmed; `configure.ac` on
  `master` is version 1.28). Branch it off before 2.0 lands. It serves the
  **closed gcc 11.2 system** and any other user who needs the 1.x API:
  **bug fixes only**, C++17, current dependencies. If a new feature is ever
  needed on 1.x, it is treated as a **backport**: implement it first on
  `develop_2_0`, then port it back to `maintain_1.28`.
* The gcc 11.2 system is a closed, tightly controlled system. It uses
  conda/pixi, but updating packages there takes a very long time. That makes
  a frozen maintenance branch a better fit than holding the whole project at
  gcc 11.2's feature level.
* Since `maintain_1.28` covers gcc 11.2, **2.0 no longer has the gcc 11.2
  constraint.** The rule for 2.0 is: **stable, current conda-forge
  compilers, nothing cutting-edge** (§7).

**Commits (decided 2026-11-08).** CLAUDE.md says Claude only stages changes and the maintainer commits. The
modernization work in this plan (Phase T and §5, in geocal and in the skeleton) is an exception, since the approach
was tested in the skeleton first: Claude commits as it goes, one commit per step or per batch, unless the
maintainer says otherwise. Other changes to the repository still follow CLAUDE.md (stage, don't commit). Never push.

**Other constraints.**
* **macOS is best-effort.** No sponsor needs it, and it has broken from time
  to time over the years. Keep it working when that is cheap, but it must not
  drive decisions. In particular, libc++ gaps don't block using libstdc++
  features; where two options cost the same, pick the portable one.
* **Boost:** 2.0 can require a current Boost (≥ 1.84, the current
  conda-forge version).
* Replacing GSL is **desirable** if it isn't too expensive.
* Blitz++: we currently use the **conda-forge `libblitz`** package, which is
  sufficient. We maintain our own conda packages in `../afids-conda-package`,
  so we can build our own Blitz there if it is ever needed. (*2026-11-07:* the
  env files now ask for the afids build, `libblitz` `1.0.2.*` build `*_1000`
  from the afids channel, which patches the headers for gcc warnings.
  frenchpeas's current build env still has conda-forge's
  `libblitz-1.0.2-h9c3ff4c_3`.) GeoCal does not
  carry a copy of Blitz.
* General code cleanup is wanted where it is **reasonably mechanical**. We
  don't want a large manual rewrite.

---

## 1. Corrections to the earlier analysis

| Earlier claim (CODE_QUALITY_ANALYSIS.md) | Actual state |
|---|---|
| "Pre-C++11 codebase" / "Adopt C++14" | `config/m4/afids_common.m4` already has `AX_CXX_COMPILE_STDCXX([17], [ext], [mandatory])`, so the build requires **gnu++17**. The *idioms* are still C++98-era, but the language level is not the problem. |
| "No lambda functions", "no `override`" | There are a few of each (for example, `geocal_thread_pool.h` uses a lambda, and `override` appears 31 times). Neither is used consistently. |
| Replace `boost::function`, `boost::bind`, `boost::unordered_map` | **None of these appear in the code at all.** The Boost features that actually need attention are different (§3.2). |
| "Keep Boost for Blitz++ integration" | Blitz++ does not use Boost. The real tie between Boost and Blitz is the custom serialization of `blitz::Array` (`blitz_array_serialize_support.h`). |
| Boost ≥ 1.46 | `configure.ac` still says 1.46, but the code needs much newer: `boost::asio::thread_pool` needs ≥1.66, and `boost_pcall.h` has Boost.Process v1/v2 logic. The `boost_fix/1.56–1.58` workaround directories are dead code. |
| C++17 is "too new" (comment in `geocal.am`, line ~22, about `BOOST_FILESYSTEM_VERSION=3`) | Out of date. C++17 is already mandatory, so `std::filesystem` can be used. |

Recommendations from the earlier documents that **this plan does not
endorse**, or treats as separate decisions to make later: switching SWIG to
pybind11 as a near-term step, switching autotools to CMake as a prerequisite,
moving to "C++14" (we are already past that), and replacing Blitz++. The
reasons are in §3, §4, §6 and §7.

---

## 2. Current state

**This section is the state on 2026-10-22, before the work, kept as the starting point.** Since then (log):
the vendored backtrace is gone (Phase 1); `thirdparty/libsdbx` and with it `thirdparty/` are gone, and
`lib/` has no `boost::filesystem`, `format`, `lexical_cast`, `date_time`, `regex`, `BOOST_FOREACH`,
`noncopyable` or `scoped_ptr` left, and one `multi_array` (the type the MSPI library returns) (Phase 2). The
GSL is gone, with Eigen (header only) in its place (Phase 3). The build env is gcc 16, Boost 1.92 and python
3.14 with the afids `libblitz` (review pass 1). `boost::optional` and `boost::array` are `std::` (Phase 4).
Still as described: `shared_ptr` (now 4,012 uses in 471 C++ files, with Phase T's tests), serialization,
quaternion, Blitz, FFTW, the SWIG wrappers.

### 2.1 Code size (lib/, excluding generated wrappers)

* 655 `.h`/`.cc` files, about 106.5k lines; 230 `.i` SWIG files; 181 `*_test.cc` files.
* About 707 source files in `GeoCalCore` (Implementation 431, Interface 166,
  Support 110). There are smaller trees for CartLab, Mspi, Msp, and Oco3.
* Generated SWIG wrappers are **committed to git** on purpose, so that
  downstream users don't need SWIG (a deliberate trade-off; other repos made
  the opposite choice). They live in `bindings/python/swig/`,
  with 227 `*_wrap.cc` and 226 `.py` files, about 107 MB. Any mass rename
  in the C++ code (for example `boost::shared_ptr` → `std::shared_ptr`)
  regenerates every one of these files, which produces a huge diff.

### 2.2 Toolchains

**Reference development environment** (pixi env `../geocal-build/build-pixi`):

| Component | Version | Notes |
|---|---|---|
| gcc/g++ (conda-forge) | 15.1.0 | |
| Boost | 1.84.0 | conda-forge. |
| Blitz++ | 1.0.2 (conda-forge `libblitz`) | Upstream is in maintenance mode. We can build our own in `../afids-conda-package` if needed. *2026-11-07:* the env files now use the afids build (`*_1000`, patched headers). |
| GSL | 2.8 | **GPL-3.0.** |
| GDAL | 3.11.4 | PROJ 9.6.2. |
| CSPICE | N0067 | |
| HDF5 / HDFEOS5 | 1.14.6 / 5.1.16 | |
| FFTW | 3.3.10 | **GPL-2.0+.** Optional. |
| SWIG | 4.3.1 (4.4.0 in the env since) | `env/pixi.toml` still pins `<4.4.0`, but the 4.4 problem has been fixed and **4.4 can be used now**, so the pin can be dropped. *Update 2026-11-07:* the env files now pin `swig = "4.4.*"`, matching the committed wrappers. |
| Doxygen | 1.13.2 | |
| Python / numpy | 3.13.7 / 2.3.3 | |
| autoconf / automake / libtool | 2.72 / 1.17 / 2.5.4 | |
| fmt, spdlog | 11.2 / 1.15 | Already in the env; GeoCal does not use them. |
| Eigen, nanobind, `mdspan` | **not present** | Add to the pixi env when needed. The skeleton's env has `nanobind` 3.1.0 (pinned `>=3.1,<4`; its forked caster has a `static_assert` on the version) and the Kokkos `mdspan`. `clang-tools` 22 and `clang-22` were added to geocal's env on 2026-11-05. |
| bear | **don't use** | `bear` (and `intercept-build`) don't run on this host (glibc 2.28 is too old for the conda build). Use the skeleton's `script/make_compile_commands.py` and `script/run_clang_tidy.sh` instead (skeleton S0.4). |

**Other environments:**
* The `env/linux` lock file is on gcc/libstdc++ **15.2**, and `env/osx` is on
  **clang 21 / libc++ 21** (osx-arm64). libc++ is slower than libstdc++ to
  implement some library features, but because macOS is best-effort this
  doesn't constrain 2.0.
* **gcc 11.2 (closed system)** is supported by the `maintain_1.28` branch
  only, not by `develop_2_0`.

**Proposed minimum compiler for 2.0:** **gcc ≥ 14**, in **C++23** mode
(decided 2026-11-07; §7.4, §7.5). clang/libc++ is best-effort.

gcc 14 has been available in conda-forge for a long time. Development uses
whatever the pixi locks give (currently gcc 15 / clang 21).

**Newer compilers are an option.** conda-forge has **gcc 16.2.0** (built
2026-09-16), and the maintainer can move the pixi environment to a newer gcc
if it matters. I tested gcc 16.2 in a throwaway env (§7.3, §7.5).

### 2.3 Third-party usage (measured)

Count = occurrences / number of files.

**Boost**

| Feature | Uses / files | Where it appears in the API |
|---|---|---|
| `boost::shared_ptr` | 2917 / 427 | **Everywhere:** the public API, SWIG typemaps (`swig_rules/include/shared_ptr_type_mapper.i`, `my_shared_ptr.i`), and a custom serializer (`swig_rules/lib/serialize_shared_ptr.h`, which handles SWIG directors). Downstream repos use it too. |
| `boost::make_shared` / `dynamic_pointer_cast` / `weak_ptr` | 283 / 64 / 6 | Goes with `shared_ptr`. |
| `boost::serialization` | 428 / 216 | Core feature. Python pickling (`%pickle_serialization`, 245 classes) goes through it. Persisted archives are used in production and in `unit_test_data`. |
| `boost::array` | 701 / 105 | Mostly `array<double,3>` and `array<AutoDerivative<double>,3>`. SWIG typemaps in `swig_boost_array.i`. Serialized. |
| `boost::math::quaternion` | 458 / 70 | Core math type, also used with `AutoDerivative`. |
| `BOOST_FOREACH` | 106 / 39 | |
| `boost::filesystem` | 70 / 23 | Pinned to `BOOST_FILESYSTEM_VERSION=3`. |
| `boost::format` / `lexical_cast` | 62 / 16, 55 / 20 | |
| `boost::multi_array` | 51 / 21 | Mostly tests. |
| `boost::regex` | 37 / 12 | Parsing (time strings, CartLab orbit files, SPICE helper, Mspi config). |
| `boost::optional` | 33 / 7 | RSM classes, `tre_support.h`. SWIG typemap `swig_boost_optional.i`. Serialized. |
| `boost::noncopyable`, `scoped_ptr` | 19 / 16, 7 / 3 | |
| `boost::date_time` | 14 / 4 | `geocal_time.cc` (string parsing) and Msp. |
| `boost::iostreams` | 8 / 3 | `ostream_pad.h` and Mspi (gzip). |
| `boost::asio`, `boost::process` | 1–2 files | `geocal_thread_pool.h`, `boost_pcall.h`. |
| `boost::operators` | 4 headers | Header-only and harmless. |
| `boost::math::tools::toms748_solve` | 1 | `geocal_gsl_root.cc`. |
| Boost.Test | all 181 tests | |
| Vendored "boost::backtrace" | `lib/GeoCalCore/Support/boost/backtrace.{hpp,cpp}` | An old, unofficial library that was never accepted into Boost. `geocal_exception.h` inherits from it. |

**Blitz++**: 1843 `blitz::` occurrences in 232 files, and 2045 `Array<` in
267 files. The most common types are `Array<double,2>` (830) and
`Array<double,1>` (612), but ranks up to 7 are used. Blitz is also part of
the zero-copy numpy typemaps (`swig_rules/include/swig_array_inc.i`),
`AutoDerivative<T>` (1126 uses), and serialization.

**GSL**: 15 files outside the `geocal_gsl_*` wrappers. Details are in §3.4.

**FFTW** (3 files): `geocal_fftw.{h,cc}` and `phase_correlation_matcher.cc`. Optional.

**libsdbx** (`thirdparty/libsdbx`, 467 files / about 68k lines, vendored, 2008):
used **only** by `lib/GeoCalCore/Implementation/location_to_file.h` for an
R*-tree. That class is used by `GdalMultiFile` and `CartLabMultifile`. See §3.6.

**HDF5 C++ API** (`H5::`, 2 files), **GDAL** (528 / 60, already updated for
GDAL 3 axis order), **CSPICE** (31 files, kept behind the
`toolkit_*_interface` classes, not thread-safe), VICAR RTL (optional),
GeoTIFF, MSP (optional), MSPI-shared/HDFEOS5 (optional),
`thirdparty/libraw` (disabled).

---

## 3. What should change: library-by-library trade-offs

### 3.1 Recommendation summary

| Library | Recommendation | Risk | Effort |
|---|---|---|---|
| Boost features that have direct `std` equivalents (filesystem, regex, optional, format, lexical_cast, foreach, noncopyable, scoped_ptr, multi_array) | **Replaced** (Phase 2; `multi_array` by Blitz; `optional` in Phase 4) | Low | S–M |
| Vendored `boost::backtrace` | **Replaced** by `std::stacktrace`, with Boost.Stacktrace as the fallback (done, Phase 1 item 6) | Low | S |
| `boost::array` → `std::array` | **Replaced** (Phase 4, 2026-11-15; 893 uses in 153 files) | Medium | M |
| `boost::shared_ptr` → `std::shared_ptr` | **Replace**, as a coordinated, versioned break (GeoCal 2.0; Phase 5, next) | High (downstream impact) | L |
| `boost::date_time` → `std::chrono` | **Replaced** (Phase 2), in `geocal_time` and in the one Msp use | Low | S |
| Boost.Asio thread pool / Boost.Process / Boost.Iostreams | Keep | — | — |
| `boost::math::quaternion`, Boost.Serialization, Boost.Test | **Keep** | — | — |
| **libsdbx** | **Replaced** by `boost::geometry::index::rtree` (Phase 2) | Low | S |
| **GSL** | **Replaced** by Eigen and Boost.Math (Phase 3) | Low–Medium | M (small to medium) |
| FFTW | Replace with pocketfft (§3.5), mainly so `PhaseCorrelationMatcher` can run in threads, and for the Phase 9 wheel's license: Phase 7a.2 | Low | S |
| Blitz++ | **Keep** (conda-forge `libblitz`; our own build in `afids-conda-package` as a fallback) | — | — |
| HDF5 C++ API | Keep (HighFive closed as not planned, maintainer 2026-11-17) | — | — |
| GDAL, PROJ, GeoTIFF, CSPICE, VICAR RTL | Keep; modernize call sites only | — | S |
| SWIG | Keep until Phase 6, then **replace with nanobind** (the skeleton's pilot worked and SWIG is gone there, §4) | High (whole python layer) | L |
| Autotools | Keep for now (§6) | — | — |

### 3.2 Boost: details

These changes are made on `develop_2_0`, with the 2.0 compiler minimums (§7.4).

**Status 2026-11-14:** done in Phase 2: `filesystem`, `format`, `lexical_cast`, `multi_array`, `date_time`,
`BOOST_FOREACH`, `noncopyable`, `scoped_ptr` (`regex` before it; the backtrace in Phase 1); in Phase 4
(2026-11-15): `optional` and `array`. Left: `shared_ptr` (Phase 5). The bullets below are the analysis from before; where the work
went another way (`GeoCal::string_to<T>` for string to number, Blitz rather than `std::vector` for
`multi_array`, `mkstemp` for the temporary file) the log's Phase 2 entries say so.

* `boost::filesystem` → `std::filesystem` (gcc ≥9 needs no `-lstdc++fs`).
  Mechanical. Drop `-DBOOST_FILESYSTEM_VERSION=3`.
* `boost::regex` → `std::regex` (**done before Phase 2**: `lib/` has no `boost::regex` left, and the MSPI
  config files have a hand-written parser, see `RELEASE_NOTES_2.0.md`). Slower, but every use is parsing small
  headers or config files, so speed doesn't matter. Each regex needs to be
  checked (`std::regex` has no lookbehind, for example).
* `BOOST_FOREACH` → range-for. `noncopyable` → `= delete`. `scoped_ptr` →
  `std::unique_ptr` (§8).
* `boost::format` → **`std::format`** (C++20; gcc ≥13, libc++ ≥17).
  `lexical_cast` → `std::to_string` / `std::from_chars` (or `std::stod`
  where speed doesn't matter, which is also the portable choice for macOS).
* `boost::multi_array` → `blitz::Array` / `std::vector` (mostly in tests).
* `boost::optional` → `std::optional`. Needs a new SWIG typemap, and a
  serializer that writes the same archive layout as `boost::optional`.
* `boost::date_time` → C++20 `std::chrono` calendar types
  (`year_month_day`, `hh_mm_ss`, `sys_time`) for formatting and arithmetic,
  and `std::chrono::parse` (libstdc++ ≥14, which is why the minimum is gcc 14,
  §7.4) for parsing. libc++ has no `parse` yet; because macOS is
  best-effort that is acceptable, but keep the parsing in one function in
  `geocal_time.cc`, so a small fallback parser can be added if macOS ever
  matters.
* **Backtrace**: stored as a member of `Exception` rather than as a base
  class, with `std::source_location` (C++20) for the throw site (§7.1).
  **Revised 2026-11-09 (skeleton E7):** `std::stacktrace` where the standard
  library has it (gcc 14–16 need `-lstdc++exp`, linked with
  `-Wl,--exclude-libs,libstdc++exp.a` so two libraries built by different gcc
  versions in one python don't share its symbols), Boost.Stacktrace as the
  fallback (macOS). Phase 1 item 6.
* **`boost::array` → `std::array`**: the C++ change is mechanical. It needs new
  `swig_rules` typemaps, and the archive layout must be checked with the
  golden archive tests (Phase 0).
* **`boost::shared_ptr` → `std::shared_ptr`**: the largest change. It affects
  the public API, `swig_rules` (shared subtree), the custom
  `serialize_shared_ptr.h` director handling, and `weak_ptr_serialize_support`.
  Do it as GeoCal 2.0, with a migration script for downstream repos and
  wrappers regenerated in a separate commit. Archive compatibility is likely
  (both formats write a `px` NVP) but must be verified.
* **Keep**: Boost.Serialization (no replacement can read existing archives),
  `boost::math::quaternion` (no `std` type; works with `AutoDerivative`),
  Boost.Test, Asio thread pool, Process, Iostreams.
* **`--without-boost-serialization`**: nobody uses it. It is future-proofing,
  so that if GeoCal ever moves to another serialization library, it is clear
  which code to remove. The pattern is cheap: one
  `#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION` per `.cc` file (218 guards in 199
  files, only 5 headers), with `serialize()` only *declared* in headers.
  **It was broken when this was written** (fixed 2026-11-10, Phase 0 step 6;
  `ci_local.sh` has a `no-serialization` configuration). I syntax-checked the tree with the macro
  undefined, and **12 files fail**: `argus_orbit.cc`, `vicar_raster_image.cc`,
  `combine_orbit.cc` and its test, `eci_tod_burl.cc`,
  `iterative_morphological_dilation.cc`, `phase_correlation_matcher.cc`,
  `spice_kepler_orbit.cc`, `spice_orbit.cc`, `tle_orbit.cc`, `map_info.cc`,
  `generic_object.cc`. Errors are serialization code outside the guard
  (`GEOCAL_NVP` etc.), plus `geocal_serialize_support.h` and
  `swig_rules/lib/serialize_shared_ptr.h` assuming Boost serialization.
  **Recommendation:** keep the option, because the cost is small. Fix the
  12 files once, and add a **`--without-boost-serialization` build to the
  regular builds** (just compiling the C++ tests is enough). That cheap
  check is what stops it from rotting again. If it keeps breaking in ways
  that are a pain to fix, that is the signal to drop it.

After this, the compiled Boost libraries GeoCal needs drop to
**serialization, unit_test_framework, iostreams**. (*Done, Phase 2 item 3:* `libgeocal` needs `iostreams`
and `serialization`. `iostreams` is not only Mspi: the compressed archives use it. From Boost 1.88
Boost.Process is a compiled library too, with `filesystem`; no env has that Boost yet, rifle's check is
open.)

### 3.3 Blitz++

**Current situation:** GeoCal uses the conda-forge `libblitz` 1.0.2 package,
which is sufficient; if a patch is ever needed, we can build our own in
`../afids-conda-package`. Blitz is used everywhere (public API,
`AutoDerivative`, zero-copy numpy typemaps, serialization).

**C++20 compatibility check (done, §7.3):** Blitz headers compile cleanly
in gnu++20 with gcc 15. They produce many *deprecation warnings*
(`-Wdeprecated-copy`, and `-Wvolatile` in `memblock.h`) but **no errors**.

| Option | Pros | Cons |
|---|---|---|
| **Keep Blitz** | No work; behaviour already validated; zero-copy numpy typemaps already work. | Small, ageing upstream. |
| Eigen | Large, active upstream; header-only. | `Matrix` is 2-D only (GeoCal uses ranks 3–7); different slicing; column-major by default; would touch about 270 files plus the typemaps, `AutoDerivative`, and serialization. |
| xtensor | numpy-like API. | Uncertain upstream; heavy compile times; the same amount of rewriting. |
| `mdspan` (via the Kokkos reference implementation, §3.3.1) | Standard design (C++23 `std::mdspan`); available **now** for C++17/20 through the conda-forge `mdspan` package; also provides `submdspan` slicing and an owning `mdarray`. | No expression templates or arithmetic, no `AutoDerivative` integration, so it complements Blitz rather than replacing it. |

**Recommendation:** keep Blitz. Do not add new ways for it to leak into the
API. Where new linear-algebra code is needed (including the GSL
replacement), use Eigen locally through `Eigen::Map` over the Blitz data
(no copy), the same way `GslMatrix` wraps Blitz data today. Treat Blitz
headers as system headers (`-isystem`) so their warnings don't hide GeoCal's
own (§8).

**Confirmed 2026-11-09 (skeleton review §9.3, E4):** keep Blitz, as a package geocal treats as its own
(`afids-conda-package/libblitz`): patches only for building, never for the API, and code that builds against
conda-forge's unpatched 1.0.2; a compile-and-run test in the recipe. **Rule:** Blitz inside, `mdspan` at interfaces
that pass a buffer (new and changed signatures only). **What would reopen the question:** a compiler break the
package's patches can't absorb; arrays needing more than 2^31 elements along one dimension; a need for GPU or
explicit SIMD; the standard gaining an owning array with arithmetic. If reopened, prototype framework's `ArrayAd`
first.

#### 3.3.1 mdspan as an interop layer (reference implementation)

conda-forge's **`mdspan`** package is the Kokkos team's reference
implementation of `std::mdspan` (Apache-2.0 with LLVM exception,
header-only, needs C++14 or later). There are two versions:

| Version | Header / namespace | Contents |
|---|---|---|
| `0.6.0` (the last tagged release, older) | `<experimental/mdspan>`, hard-coded `std::experimental` | mdspan, layouts, submdspan, mdarray |
| `0.6.1.dev20260223` (snapshot, 2026) | `<mdspan/mdspan.hpp>`, configurable `MDSPAN_IMPL_STANDARD_NAMESPACE` (default `Kokkos`) and `MDSPAN_IMPL_PROPOSED_NAMESPACE` (`Experimental`) | mdspan, layouts, `submdspan` (P2630), `mdarray` (P1684, owning), `layout_padded` (P2642), `dims` (P2389) |

**Tested** (in a throwaway env, using the 0.6.1 snapshot together with Blitz 1.0.2):
contiguous row-major views of `blitz::Array<double,3>` storage (writes visible
through Blitz), **`layout_stride` views of non-contiguous Blitz slices built
from `stride()`**, `submdspan`, and an owning `mdarray`. All worked with gcc
15.1 in **C++17** and **C++20** and gcc 16.2 in C++23. In C++23 mode it uses
`m[i, j]`; before that it uses `m(i, j)` (macro `MDSPAN_USE_BRACKET_OPERATOR`).

It doesn't forward to the compiler's `std::mdspan` when that exists; it
always defines its own types. So, if we adopt it:
* Add a tiny GeoCal header (for example `geocal_mdspan.h`) with a namespace
  alias, e.g. `namespace gc_md = Kokkos;`. Later it can point at `std` once
  every supported compiler has `std::mdspan` *and* we don't need the extras
  (`submdspan` is C++26, and `mdarray` isn't standardized).
* Pin the snapshot version in `env/pixi.toml`. Upstream hasn't tagged a release
  since 0.6.0, so the dev snapshot is the version that is actually
  maintained (Kokkos itself is built on it). Either pin the snapshot or vendor
  the headers.

**Where it helps GeoCal:**
* **Binding layer:** nanobind's `nb::ndarray` gives pointer, shape and
  strides, which map directly to `layout_stride` mdspan views, with no copy and
  no Blitz `MemoryBlock` tricks. It is a neutral array type between Python and
  C++, independent of Blitz.
* **New interfaces** (raster tiles, GDAL/VICAR buffers, FFT input/output,
  anything currently passing `T*` plus sizes) can take `mdspan` views instead
  of raw pointers or Blitz-specific types. That covers multi-dimensional
  `std::span` cases (§7.1 item 4).
* **Gradual decoupling from Blitz** without a rewrite: Blitz stays for
  arithmetic and `AutoDerivative` work, and mdspan becomes the type used at
  boundaries. Converting either way is zero-copy (pointer, extents, strides).

**Recommendation:** add `mdspan` (pinned snapshot) together with the nanobind
pilot, and use it first at the binding and IO boundaries. It is not needed
for anything before that.

### 3.4 GSL → Eigen + Boost.Math

*Done in Phase 3 (2026-11-14): see the Phase 3 record in §5. The table below is the plan as it was.*

GSL is required and GPL-3.0, while GeoCal is BSD-3. The usage turned out to
be **small and easy to map**. There are five areas, about 15 call sites
outside the `geocal_gsl_*` wrapper files (about 600 lines including tests):

| GSL use | Call sites | Replacement | Risk |
|---|---|---|---|
| 10-point Gauss–Legendre (`gsl_integration_glfixed`) | `refraction_msp.{h,cc}` | `boost::math::quadrature::gauss<double,10>` (header-only, Boost ≥1.66). Same nodes and weights, so results match to rounding. | Very low |
| LU solve / inverse (`gsl_linalg_LU_*`, `gsl_invert`) | `lsm_matcher.cc`, `rsm.cc` | Eigen `PartialPivLU` over `Eigen::Map`. Same algorithm. | Very low |
| Linear least squares (`gsl_fit`, built on `gsl_multifit_linear`, which uses SVD) | `quadratic_geometric_model.cc`, `rsm_low_order_polynomial.cc`, `rsm_rational_polynomial.cc`, `geocal_rpc.cc` (9 uses) | Eigen `BDCSVD`/`JacobiSVD` (or column-pivoted QR). Also return χ² and covariance if callers use them. | Low (only differs for nearly singular systems) |
| 1-D root, Brent (`gsl_root_fsolver_brent`) and `root_list` | `galileo_camera.cc`, `igc_rolling_shutter.cc`, `ipi.cc`, `rsm.cc`, `geocal_rpc.cc`, `glas_gfm_camera.cc` | `boost::math::tools::toms748_solve` (already used in the `AutoDerivative` overload in `geocal_gsl_root.cc`) | Low (different iterates, same root within tolerance) |
| N-D root (`gsl_multiroot_fsolver_hybrids`, `fdfsolver_hybridsj`) | `glas_gfm_camera.cc`, `rsm.cc`, `geocal_rpc.cc` | Eigen `unsupported/NonLinearOptimization` `HybridNonLinearSolver`. This is a port of MINPACK `hybrd`/`hybrj`, the same Powell-hybrid algorithm that GSL's `hybrids`/`hybridsj` implement. Alternatively, a ~50-line damped Newton using the Jacobian from `VFunctorWithDerivative`. | Medium-low (review test tolerances) |
| `gsl_check` / `<gsl/gsl_errno.h>` | `geocal_exception.h` (public header), `lsm_matcher.cc` | Remove. | Downstream code that used it gets fixed with the 2.0 migration. |

Things to watch:
* This adds **Eigen** as a new required header-only dependency (conda-forge
  `eigen`). Because this lands on 2.0 only, the closed gcc 11.2 system
  (`maintain_1.28`) doesn't need Eigen.
* *2026-11-14:* in `geocal_gsl_root.h` only the N-D solver is called `gsl_root`. The 1-D functions are
  already `root`, `root_with_derivative` and `root_list`; they keep their names and signatures (ECOSTRESS
  calls the first two), and only what is behind them changes.
* `gsl_fit`, `gsl_root` and `gsl_invert` are exposed to Python
  (`geocal_gsl_fit.i`, `geocal_gsl_root.i`). **Decision: remove them from
  the API** (C++ and Python) as part of the 2.0 break, with no compatibility
  wrappers. The new functions get library-neutral names (for example
  `linear_least_squares`, `root`, `invert`). Any downstream code that used
  the old names is fixed as part of the 2.0 downstream migration; the
  downstream projects are maintained by the same person.
* `afids-carto`/VICAR may still link GSL, so removing it from GeoCal may not
  remove it from the AFIDS environment.
* Approach: do one row of the table per PR, top to bottom. For the solver
  rows, run old and new code side by side on the unit-test cases before
  deleting the GSL path.

### 3.5 FFTW vs pocketfft

How GeoCal uses FFTW: 2-D r2c/c2r transforms in `geocal_fftw.cc` (plans made
in constructors), and a 2-D complex transform in `phase_correlation_matcher.cc`.
**A new plan is created on every `match` call** (line ~234) on small square
search windows.

What pocketfft would gain:
* **Always available.** A single vendored header (`pocketfft_hdronly.hpp`,
  BSD-3), so there's no configure probe and no `#ifdef HAVE_FFTW`.
  `PhaseCorrelationMatcher` currently throws if GeoCal was built without FFTW.
* **License:** BSD instead of GPL (FFTW is otherwise sold under a commercial
  license from MIT).
* **Thread safety:** FFTW's planner (`fftw_plan_*`) is *not* thread-safe, and
  the matcher creates a plan per call. That is a hidden problem for anything
  using `ThreadPool` or other threads. pocketfft caches plans internally and
  is safe to call from several threads.
* Proven: numpy and `scipy.fft` both use pocketfft.

What we'd lose: raw speed. FFTW with SIMD and a measured plan can be
noticeably faster on large or power-of-two transforms. For phase-correlation
windows that are tens to a few hundred pixels across, the FFT is not the
bottleneck, and planning on every call probably costs more than the
difference in execution time.

**How it is used today:** `PhaseCorrelationMatcher` is not run from threads
now, but running it in threads would be useful. It is usually not a
bottleneck, but can be in some cases, for example **tie-point collection**.
So thread safety is the deciding argument.

| Option | Thread-safe? | Effort | Notes |
|---|---|---|---|
| Keep FFTW, call `fftw_make_planner_thread_safe()` once at start-up (FFTW ≥ 3.3.5) | Yes: planning is serialized behind a lock; executing a plan was already thread-safe | Tiny | Still plans on every `match` call, so threads would contend on the lock exactly in the case we care about. Still GPL and optional. |
| Keep FFTW, create the plan **once per matcher** (or per thread) and reuse it with `fftw_execute_dft` on new arrays | Yes, with the above | Small | Removes the per-call planning cost too. Still GPL and optional. |
| **pocketfft** (BSD, header-only, vendored) | Yes (thread-safe internal plan cache) | Small (3 files) | Always available, GPL-free; somewhat slower than FFTW on large or power-of-two sizes, which doesn't matter for these window sizes. |

**Recommendation:** go to **pocketfft** when threading the matcher becomes
a goal (for example, when tie-point collection is parallelized). It gives
thread safety, availability and licensing in one small change. If that
happens before the FFT work is scheduled, the two FFTW fixes in the table
are a quick interim measure. Either way, add a unit test that runs the
matcher in parallel with `ThreadPool` and compares against serial results.

### 3.6 libsdbx → Boost.Geometry R-tree

**Done 2026-11-13 (Phase 2 item 1).** As planned below, with two differences: the R-tree is in
`location_to_file.cc` behind a private pointer, not in the header (Blitz's `CT` macro breaks
Boost.Geometry's headers), and results are sorted by insertion index (the "optional improvement", a behavior
change in the release notes). The text below is the analysis from before.

libsdbx (2008, about 68k vendored lines, installs its headers into
`$(includedir)/sdbx`) is used only by `LocationToFile`. That class already
hides the R-tree, and its own doc comment says the code could switch to
Boost's R-tree "if libsdbx ever becomes an issue". The Boost.Geometry R-tree
(`boost/geometry/index/rtree.hpp`, Boost ≥1.54) is header-only, maintained,
and part of a dependency we already require. It is present in the env.

Reasons to do it now:
* It removes 467 vendored files, `thirdparty/libsdbx/sdbx.am`, the header
  install, and the doxygen link.
* In the C++20 check (§7.3), libsdbx was the **only** part of the GeoCal
  tree that produced C++20 deprecation warnings (34 ×
  `-Wdeprecated-enum-enum-conversion` in `TreeItem.h`, plus
  `-Wignored-qualifiers`).
* `location_to_file.h` is an installed public header, so currently
  downstream builds also need the sdbx headers.

Implementation notes. The one subtle part is the **interval semantics**:
* `LocationToFile` uses half-open ranges `[x1, x2)`, and sdbx's `overlaps()`
  uses strict `<`, so tiles that share an edge do *not* overlap.
  Boost.Geometry's `intersects` treats touching boxes as intersecting. With
  integer coordinates, store a **closed box `[x1, x2-1] × [y1, y2-1]`** and
  query `[x, x+n-1]`. That gives exactly the old behaviour.
* Use `bgi::rtree<std::pair<box, std::size_t>, bgi::rstar<16>>`. `find`
  takes the first query hit; `find_region` collects all hits.
* Optional improvement: when files overlap, sdbx returns whichever one its
  tree walk reaches first. Sorting hits by insertion index makes the result
  deterministic ("first added wins"). `GdalMultiFile::...find_region(...,1,1)`
  depends on this choice, so record it in the test.
* `location_to_file_test.cc` already exists. Add an edge-adjacency test before
  making the switch.
* `LocationToFile` is not serialized (its owners rebuild it), so archives are
  not affected.

Effort: small (one header, one test, build-file and doc cleanup).

### 3.7 GDAL, HDF5, CSPICE, other vendored code

* **GDAL 3.11**: keep. Modernize call sites: use `GDALDatasetUniquePtr` (RAII)
  instead of raw handles, and the `std::string` versions of WKT export
  instead of `CPLFree` buffers. Phase 7a.1.
* **HDF5 C++**: only 2 files, which work; HighFive closed as not planned (maintainer, 2026-11-17: a new
  dependency for no change in behavior; reopen only if HDF5 drops its C++ API or `hdf_file` needs a rewrite).
* **CSPICE**: keep. Document that it is not thread-safe, next to `ThreadPool`.
* ~~**Remove**: `boost_fix/`, `thirdparty/libraw` (disabled), `unused_code/`.~~ Done (Phase 1 item 2;
  `thirdparty/` itself went with libsdbx).

---

## 4. Python bindings: SWIG, pybind11, or nanobind

**Update (2026-11-07): nanobind is the plan for Phase 6.** The skeleton's pilot (S6) passed the tests recorded from
its last SWIG build, plus four that SWIG had failed. SWIG was removed there (S6.6), and everything was renamed away from SWIG (skeleton decision 23). Two review
passes then reworked the bindings into ordinary hand-written nanobind code and changed the converter to write that
style. The rest of this section is the reasoning as it stood before the pilot; Phase 6 (§5) has the design that came
out of it.

**Stay on SWIG for now** (until Phase 6):
* SWIG 4.4 works now (the env files pin `4.4.*`, matching the committed
  wrappers).
* **Keep committing the generated wrappers.** This is a deliberate
  trade-off so downstream users don't need SWIG. With nanobind the question
  disappears: the bindings are ordinary C++ files compiled by the normal
  build, so there is no generator for downstream users to install and no
  107 MB of generated code in git.
* After the `std::shared_ptr` change, pilot nanobind (which supports only
  `std::shared_ptr`) or pybind11 on a small closed group of classes,
  covering pickling, directors, and numpy arrays. **Update (2026-10-23):**
  the pilot is the skeleton repository's phase S6 (nanobind), on samples that
  copy geocal's patterns (Observer, multiple and virtual inheritance,
  directors, column-major arrays). geocal Phase 6 follows its result.

Reasons not to switch now: 230 `.i` files; 961 `%python_attribute`; 245
pickled classes; 9 directors; RTTI downcasting; Doxygen docstrings; and
downstream repos `%import` GeoCal's `.i` files, so they would all break at
once.

**Update (2.0 branch):** a nanobind move is part of the 2.0 API break
(considered when this was written; decided since, see the 2026-11-07 update above). Two points connect it to the rest of this plan:
* nanobind supports only `std::shared_ptr`, so the `std::shared_ptr`
  migration must come first (§5 Phase 5 → Phase 6).
* **SWIG constrains how much C++20 can appear in headers.** I tested SWIG
  4.3.1 (the env version); repeat the test after moving to 4.4, which may
  parse more. It parses `override`, `= default`, `noexcept`,
  concept *definitions*, constrained template parameters
  (`template<std::floating_point T>`), `std::span` parameters, attributes,
  and `auto` return types. It **fails** on defaulted `operator<=>`,
  `requires` clauses, `consteval`/`constinit`, and `using enum`. While SWIG
  is in use, those must stay out of SWIG-parsed headers (or sit behind
  `#ifndef SWIG`). nanobind does not parse headers at all (bindings are
  written in C++), so after a move to nanobind the headers can use any C++20
  feature. That was another argument for nanobind.
* **C++-only users don't need Python with nanobind either.** Keep today's
  split. Today `libgeocal` has no Python dependency: it only holds abstract
  hooks (`swig_type_mapper_base.h`: `is_python_director_check`,
  `do_swig_python_director_setup`, `to_python` returning `void*`), and the
  `Python.h` code lives in the wrapper library. With nanobind:
  * Bindings, trampoline classes (for Python subclasses) and pickling glue
    are compiled only into the extension module.
  * `libgeocal` keeps the abstract hooks; no nanobind types in its headers
    (`mdspan` is the neutral array type at the boundary, §3.3.1). The build
    enforces this, because nanobind headers need `Python.h`.
  * Linux extension modules don't link `libpython` at all; Python's symbols
    are resolved from the interpreter at import time.
  * The costs are the build and version pinning. nanobind officially supports
    CMake / scikit-build-core; under autotools its runtime is compiled from
    its single `src/nb_combined.cpp`, which was verified to work (§4 probe
    results below). The same nanobind version must be pinned across repos so
    downstream extension modules can share GeoCal types.
  * Packaging can get cleaner: a Python-free `libgeocal` package and a
    separate Python package, possibly one stable-ABI binary for Python ≥ 3.12.
* **`GenericObject` and `Printable` with nanobind: keep both.** Neither is
  needed for its original SWIG purpose, but both still have C++ roles.
  * *Downcasting:* nanobind returns the most-derived registered type for
    polymorphic classes on its own, so the 328 `%geocal_shared_ptr`
    registrations go away. **Correction (probes, 2026-10-23):** this only
    holds when the static type is in the class's *bound* base chain and is not
    a virtual base. Returning `shared_ptr<GenericObject>` (a virtual base)
    gives the right Python type and then segfaults on use, and declaring a
    virtual base as a nanobind base also crashes. So a small type mapper is
    still needed (see the next bullet).
  * *`GenericObject`* is still the polymorphic root for Boost.Serialization:
    `serialize_read_generic` / `serialize_write*` work on
    `shared_ptr<GenericObject>`, and the Python shelve code (`read_shelve` in
    `sqlite_shelf.py`, `misc.py`) uses that to read objects of unknown type.
    It is also used by `GEOCAL_GENERIC_BASE` (186 uses), `GenericObjectMap`
    and `weak_ptr_serialize_support`. It costs essentially nothing (empty
    apart from a virtual destructor). Change its doc comment from "for SWIG"
    to "serialization / heterogeneous-container root".
  * *`Printable<T>`* mostly serves C++: 275 `print(std::ostream&)`
    implementations, `operator<<` used on GeoCal objects in about 104 C++
    places, and the `desc()` hook that lets Python subclasses override
    printing (used in `igc_msp.py`). It is also how most classes get
    `GenericObject` (virtual inheritance), so removing it would mean adding
    `GenericObject` back wherever `GEOCAL_GENERIC_BASE` is used: churn with
    no gain. For 2.0, add a generic `std::formatter` (§7.1 item 1) and a
    nanobind helper that defines `__str__` from it; keep `desc()` or move that
    override into the trampoline classes. Replacing the CRTP template with a
    C++20 concept or deducing `this` (C++23) is possible later but low value.
* **nanobind probe results that affect geocal (2026-10-23).** Throwaway
  modules mimicking geocal's class patterns, nanobind 3.1.0. Full results and
  the test plan are in the skeleton plan
  (`<skeleton>/claude_notes/implementation_plan.md` §2.1; the skeleton path for
  each machine is in `CLAUDE.md` "Machine-Specific Notes"), which works all of this out on the small repository first.
  * *Autotools build works:* plain `g++` with nanobind's `src/nb_combined.cpp`,
    no CMake, no `libpython` link.
  * *Virtual inheritance stays.* geocal has real diamonds
    (`IgcRollingShutter : virtual ImageGroundConnection, virtual
    WithParameterNested`, `WithParameter : virtual GenericObject`), and
    framework has 169 virtual bases, so removing it isn't practical.
  * *The fix is a forked nanobind caster plus a small type mapper.* The rules
    library ships a fork of nanobind's 138-line `stl/shared_ptr.h` with two
    changes: return the most-derived address via `dynamic_cast<void*>`, and use
    `dynamic_pointer_cast` in its `enable_shared_from_this` path. A small
    type-mapper registry, rooted at `GenericObject`, covers parameters typed as
    `GenericObject` or as a secondary base. This is the same "own fork" model
    as today's `my_shared_ptr.i`.
  * *`weak_ptr`:* without `enable_shared_from_this`, nanobind makes a new
    control block for every Python→C++ conversion, so `weak_ptr`s expire
    immediately (for every class). Plan: `GenericObject :
    std::enable_shared_from_this<GenericObject>`. That conflicts with
    `Observer::this_obj = to_ptr(*this)` in `observer.h` (a non-owning self
    pointer would become `weak_this`).
    * *Rejected:* `weak_from_this()`. Observers register mostly in
      constructors (`GlasGfmCamera`, `IpiImageGroundConnection`,
      `OrbitDataImageGroundConnection`) and in serialization `load()`
      (`AirMspiOrbit`), where no `shared_ptr` owns them yet, so it would break.
    * *Fix:* keep the ownership-agnostic `this_obj` but build it, and
      `to_ptr`/`const_pointer` in `null_deleter.h`, with the aliasing
      `shared_ptr` constructor over a `shared_ptr<void>`, which leaves
      `weak_this` alone.
    * Tested: stack, member, `shared_ptr`-owned, Python-constructed and
      Python-subclass observers all work, and `shared_from_this()` returns the
      real owner.
    * No ownership requirement on Observers or Observables. Details: skeleton
      plan §2.4.
  * *Multiple inheritance:* nanobind allows one bound base per class. The 8
    geocal SWIG classes with two bases (`Camera`, `Orbit`, `IgcArray`,
    `IgcMultiplePass`, RSM classes, `TiePointCollection`, `MspiGimbal`) bind
    their primary base and get the other base's methods bound directly.
  * *Directors, Python object identity and exception propagation* worked as
    hoped.
  * Run the binding tests under AddressSanitizer: a wrong pointer adjustment
    returned the right answer by luck in one probe.
* **framework (to follow geocal later; surveyed 2026-10-23).** None of the
  geocal decisions need to change. Points to carry along:
  * The shared rules library ships CMake and automake flavors.
  * Arrays and `mdspan` must support column-major storage (framework has 831
    `ColumnMajor` uses); `layout_left` was tested OK.
  * The GSL replacement stays geocal-only: GSL is core in framework (563
    uses, including the `gsl_multifit_nlinear` solvers).
  * framework already uses Eigen.
  * It has 52 multiple-base SWIG classes and 47 directors, and must first move
    off `python<3.9`, `swig<4` and C++14. (*2026-11-07:* to python ≥ 3.13, the
    minimum of the nanobind rules, skeleton D14.)
  * **Make `Exception::operator<<` a free function, in framework and in the
    skeleton** (maintainer, 2026-11-13: the change is small, so do it in both
    rather than wait for a hang; in framework before its first sanitizer build).
    Found in geocal 2026-11-13 (log entry of that date). With gcc 15's
    `-fsanitize=vptr` (in `-fsanitize=undefined`), a chain `e << a << b << ...`
    on the member `operator<<` takes time doubling with each `<<`: geocal's
    22-`<<` chains in `calc_raster.cc` and `memory_raster_image_float.cc` ran
    11 hours without finishing. framework's `fp_exception.h` has the same member
    `operator<<(const T&)`, and chains of 16 to 20 `<<` (`absco_hdf.cc`,
    `absco_aer.cc`, `ils_grating.cc`, and `auto_derivative.h`, which many files
    include). Do what geocal's `geocal_exception.h` does: the member becomes
    `append`, plus a free `template<class T> Exception& operator<<(Exception&,
    const T&)`, with the comment saying why. The skeleton's
    `skeleton_exception.h`, where geocal's exception came from, has the member
    form too (`lib/skeleton_exception.h`, line 134 on 2026-11-13): change it the
    same way, so projects started from the skeleton begin with the free
    function. Not done yet in either; each has a note,
    `claude_notes/exception_operator_vptr_note.md`, with a pointer in its plan
    (framework: FT0's sanitizer item and F1 step 6; skeleton: §0 handoff).
  * §11 lists everything else from geocal's work since framework's sync of
    2026-11-12 that framework and the skeleton should take.

---

## 5. Phased plan

All phases are on **`develop_2_0`**. Phase T (test expansion) comes before
Phase 0. Each phase leaves the tree buildable
with all C++ and Python tests passing. Phases 0–4 keep the public API mostly
unchanged; the exceptions are the C++23 requirement, the step 9 bug fixes,
Phase 1 (`explicit` constructors, deleted copy operations on classes that own
a resource, string to number conversions that throw, the `Exception`
rewrite; all in `RELEASE_NOTES_2.0.md`), and Phase 3 removing
`gsl_*` from the C++ and python API. Phases 5–6 are the main API break.

**How each phase runs** (what worked in the skeleton, §0.3):
* Before starting: record a baseline (test counts, coverage from
  `script/coverage.sh` (Phase T), a whole `script/check_all.sh` run (Phase
  2's baseline ran only the tests, lint and format, and a check that was
  already failing was seen at the end of the phase),
  `script/api_snapshot.py` output, `make golden-check`), and add any bug
  reproductions as strict `xfail` tests, so the phase shows them going from
  failing to passing.
* A list of intended behavior changes. At the end, the API snapshot and the
  golden comparison may differ only by those, and each goes into
  `RELEASE_NOTES_2.0.md`.
* At least one failure-path test for each feature the phase converts.
* At the end: `script/check_all.sh` over the gcc 15, gcc 14, clang,
  `--enable-werror` and `--without-boost-serialization` builds (the last with
  `--cxx-only`); then `make install` and `make installcheck`. A warning in
  geocal's own code or a lint finding fails it (since Phase 2 item 6; the
  baseline is only for the generated wrappers). Its summary has the
  `ecostress_archive_check` counts: "9 ok, 0 failed, 0 skipped" in the builds configured
  with the ECOSTRESS source. (During Phases 5–6 it ran C++ only,
  `make geocal-check`, until the bindings built again.)
* The steps are rehearsed in the skeleton first; copies from it are diffed file
  by file (skeleton decision 15). *2026-11-13:* this holds for Phases 4–6 and
  for the `std` swaps of Phase 2 item 2 that the skeleton's S2 did
  (`filesystem`, `format`, `lexical_cast`). It can't for what the skeleton
  doesn't have: libsdbx, `multi_array`, `date_time` (Phase 2) and GSL
  (Phase 3). Those are done in geocal directly, each behind its own tests.
* A phase doesn't lower the coverage of the C++ library by the C++ tests alone
  (Phase T target 1).
* Also at the end, by hand (maintainer, 2026-11-12): the sanitizer build and a
  clang 22 build (Phase 0 step 4).
* A bug fix gets a line in the log's list of pending `maintain_1.28` backports
  in the same commit ("Before Phase 2" step 4).
* Last: the run on rifle, a review of this plan against the tree (§0.7 to
  §0.12), and rows in §11 for what framework and the skeleton should take.
  The rifle run (as done for Phase 3, log 2026-11-15): pull `develop_2_0`
  (and ECOSTRESS's `geocal_2.0`) from frenchpeas, `make update-env`, then
  two builds: `build-pixi` (MSP, the JPL data, `ecostress_archive_check`,
  the subprocess and ISIS tools) and `build-mspi-shared` (the AirMSPI
  classes, python tests with `LD_PRELOAD`; `CLAUDE.md` "Two test
  environments on rifle"). Its commit comes back as the branch `rifle` and
  is merged on frenchpeas.

### Phase T: Test expansion (added 2026-11-08)

Before anything else in this plan, test the bulk of geocal's code, so the
later phases (and dependency or environment updates) can't break major
functionality without a test failing. 100% coverage isn't the aim. The full
plan, the measurements and the targets are in **`test_expansion_plan.md`**;
in short:

* **Now** (frenchpeas, 2026-11-08): the C++ tests run 57% of the C++ library's
  lines (62% with the Python tests); 174 of 284 serializable classes
  round-trip in a C++ test; the Python tests run 59% of the `geocal` package;
  14% of the wrapped C++ methods are called from Python; 11 of 49 programs in
  `python/bin` are run by a test. The gaps are spread across most classes, not
  concentrated in a few.
* **Targets**: C++ tests alone ≥ 80% (they are the only tests during Phases
  5–6), ≥ 85% with Python; every serializable class round-trips; Python
  package ≥ 80%; every wrapped class constructed, printed and pickled from
  Python; every program starts; no unconditional skips. Measured on rifle.
* **Steps**: T0 fix what blocks measuring (a `VicarTiledFile` out-of-bounds
  index that aborts unoptimized builds, `script/vicarb.in` for non-env
  installs, pytest's shared temporary directory); T1 `script/coverage.sh` and
  gcovr in the env, rifle baseline; T2 maintainer triage of untested code
  (test, delete, or accept); T3 generic table-driven tests (serialization
  round trip and printing for every class, derivatives against finite
  differences, a Python smoke test for every wrapped class, `--help` for every
  program); T4 targeted C++ tests, ordered by what the later phases change;
  T5 targeted Python tests; T6 program tests; T7 re-measure and record.
* **Effort**: about 16–26 working sessions, split by area so sessions can run
  in parallel; it can stop at any checkpoint with the gain kept.

### Phase 0: Baseline and safety net

**Status (2026-11-13): done.** What is left has an owner in "Current state and open items" at the top. Each
step below has what it is for and its status; how it was done, the measurements and what it found are in
`modernization_progress_log.md`, under the same step number.

1. **The maintenance branch `maintain_1.28`** (`master` → `maintain_1.28`): C++17, the current
   dependencies, bug fixes only; a feature it needs is implemented on 2.0 first and backported.
   *Done 2026-11-10:* the branch exists and the README says which branch serves which systems.
   **Backport batch 1: done 2026-11-13** (105 commits, not pushed; the log's "Backports to `maintain_1.28`"
   says what was ported, ported in part and not ported). Each backport is a re-port by
   hand, not a cherry-pick: `lib/` was reformatted with clang-format only on `develop_2_0`, and 1.28 is
   C++17 for gcc 11.2 (no `ends_with`, no format-string `Exception`). What 1.28 gets from step 9
   (decided 2026-11-07, §10; the full table is in the log):

   | Step 9 fix | `maintain_1.28` |
   |---|---|
   | Archive write errors (full disk, gzip hang, file that can't be opened) | Yes; matters most for production |
   | The `"blah"` seed in `print_to_string` and `Exception` | Yes |
   | `serialize_shared_ptr.h` include guard | Yes |
   | `RayIntersect` CRTP typo | Yes |
   | jsonpickle `keys=True` | Yes, if old shelves still load |
   | Blitz serialization of column-major, reversed and strided arrays | The fixes only, not the nonzero-base throw; low priority (latent) |
   | Nested serialization loses `weak_ptr`s | Low priority |
   | `make check` tests the installed library; `python-install` | Only if 1.28's build has the same problem |
   | Boost minimum | Only up to what 1.28 needs (about 1.66), not 1.84 |
   | Blitz thread safety configure check | Optional |
   | Observer/Observable copies | No (2.0 deleted copying; if 1.28 needs a fix, copies that start unregistered) |

   **Decided (maintainer, 2026-11-12):** the other bug fixes go to `maintain_1.28` too: the about 40
   library bugs Phase T fixed, the dozen Phase 1's warning flags and clang-tidy checks found (for
   example `OffsetImageMask`, `QuaternionOrbitData::interpolate` with derivatives, the
   `RsmIndirectCovarianceB` copy, `DoughnutAverage` without gores, the shared static `boost::format`
   race in the RSM TRE and orbit DES writers, uninitialized `MemoryRasterImage` pixels), and what the
   bug triage fixes. Not the behavior changes (the rows above marked "No" or "the fixes only"). There
   is no deadline; they are done in batches at the points "Before Phase 2" and "Review passes" name,
   and the list of what is pending and done is kept in `modernization_progress_log.md` ("Backports to
   `maintain_1.28`").
2. **Baseline in the env the lock file describes.** *Done 2026-11-08* (`make -C env update-env`; the
   build env has the afids `libblitz` `*_1000`). `make -C env recreate-env` deletes all of
   `geocal-build/build-pixi`, the build tree included.
3. **A minimums build:** gcc 14, Boost 1.84, python 3.13 (`env/gcc14`, `ci_local.sh` configuration
   `minimums`). *Done 2026-11-10.*
3b. **A newest-toolchain canary:** gcc 16 and the newest packages, unpinned, reported but not blocking
   (`env/newest`, configuration `newest`). *Done 2026-11-10.*
3a. **C++23, gcc 14 as the minimum** (`AFIDS_COMMON([23], [noext])` in `configure.ac`). *Done
   2026-11-10.* Only library features gcc 14 has: no range formatting (gcc 15), no `std::mdspan`
   (gcc 16). The SWIG limits on header syntax (§4) apply until Phase 6. The full build with the MSP code
   as C++23 on rifle was done 2026-11-13.
4. **The checking tools.** *Done 2026-11-10:* `--enable-sanitizers`, `-D_GLIBCXX_ASSERTIONS` in debug
   builds, `script/check_all.sh` (warnings and lint compared with a baseline, failing only on new ones;
   a C++-only mode), `script/api_snapshot.py`, `script/ci_local.sh` (configurations `default`, `style`,
   `generated`, `minimums`, `newest`, `no-serialization`, optional `distcheck`). The sanitizer build
   (`build-asan`) passes. **Left:**
   * **The sanitizer and clang builds stay manual** (maintainer, 2026-11-12): they are not
     `ci_local.sh` configurations. Run the sanitizer build (`--enable-sanitizers`, `build-asan`; about
     25 minutes for `make -j12 check`) and a clang 22 build at the end of each phase and before a
     review pass. The first clang 22 build was 2026-11-13 (log entry of that date; its setup is there).
     If a sanitizer compile seems stuck, see the log's 2026-11-13 entry (gcc's `vptr` check and
     long `operator<<` chains on a member operator).
   * `ci_local.sh` on rifle: first run 2026-11-13 (log); its environments' SPICE/Boost clash is
     **deferred** (maintainer, 2026-11-13: low priority, to do eventually).
   * `eigen` is not in `env/linux/pixi.toml`; add it when Phase 3 starts. `nanobind` and the pinned
     `mdspan` snapshot come in Phase 6.
   * ~~`check_all.sh` should stop using its baseline for each warning flag and lint check that is clean
     now.~~ Done in Phase 2 item 6.
4a. **The rules and m4 files copied from the skeleton's last SWIG commit, `277b657`.** *Done
   2026-11-10*, wrappers regenerated with SWIG 4.4. Until Phase 6, anything else copied from the
   skeleton's rules comes from that commit, diffed file by file; its later fixes are ported by hand
   (step 9) or come with the Phase 6 copy. Don't `git subtree pull` from the upstream repositories.
5. **Golden serialization tests.** *Done 2026-11-10:* `unit_test_data/golden/cxx` (148 archives, from
   Phase T's table of one instance per serializable class), `make golden-check` and `golden-update`, the
   byte-identical rewrite test, and `unit_test_data/golden/python`: shelves holding python subclass
   objects (`director_python_*.xml`/`.bin`) and `.db`/`.json` shelves of C++ objects, all written with
   the SWIG bindings, for Phase 6. **The real downstream archives**
   (*done 2026-11-14*, `ecostress_golden_archives_plan.md`): `unit_test_data/golden/ecostress` has archives
   extracted from collection 2 and collection 3 ECOSTRESS `L1B_GEO_QA` files (a whole
   `EcostressIgcCollection` with its orbit, camera and DEM, a `TiePointCollection`, scan mirrors, time
   tables) and three older ones from the ECOSTRESS repository. `ecostress_archive_check` (in `make check`,
   and `make ecostress-archive-check`) reads each and compares what is written back with the archive or
   with what geocal 1.28 wrote. The ECOSTRESS classes are compiled from the `ecostress-level1` source,
   which configure finds next to the geocal source (`--with-ecostress-source`); without it geocal still
   builds, and the test checks the one pure geocal archive and is reported as SKIP. `ci_local.sh` builds
   a clean clone, which has no ECOSTRESS source next to it, so its configurations report SKIP unless
   `CI_CONFIGURE_FLAGS` has `--with-ecostress-source=DIR`.
6. **A `--without-boost-serialization` build** in the regular builds (C++ only, `make geocal-check`).
   *Done 2026-11-10:* `ci_local.sh` configuration `no-serialization`.
7. **Parallel C++ tests, each test case in its own directory.** *Done 2026-11-10:* one `TESTS` entry
   per suite (`lib/test_suites.am`, `make update-test-suites`), `GlobalFixture` runs each test case in
   `test_runs/<suite>/<case>/`. How to use it is in `CLAUDE.md` ("Running Single Tests"); the
   measurements and the design are in the log and in `parallel_test_execution_plan.md`.
8. ~~Add `.git-blame-ignore-revs` for the mass-edit commits.~~ Not done (maintainer, 2026-11-05: the
   2.0 branch changes a lot anyway).
9. **Fix the bugs the skeleton found that geocal has today** (§0.2, §0.4). *Done 2026-11-10*, every
   row, one commit each with the skeleton's test ported (the table and the notes are in the log). The
   fixes were written in C++17 so they can be backported (step 1; backported 2026-11-13). Nothing is
   left: `python-install` with a prefix other than the env is run by every `ci_local.sh` configuration
   and by the coverage build (`--prefix=$PWD/inst`; `CLAUDE.md` gotcha 9 has what that found), and Phase
   T's unfixed bugs, which `test_expansion_plan.md` §8 assigned to this step, were triaged in the "Before
   Phase 2" step.

   Not in step 9, and still open:
   * the archive-load `chdir` (Phase 6, unless threads start reading archives sooner);
   * the python minimum (3.13, needed by the nanobind code, Phase 6);
   * **`None` for a `shared_ptr` argument**, which crashes python **today** (`ScaleImage(None, 2.0)`
     segfaults, exit 139, checked 2026-11-07). The skeleton's fix is on the nanobind side plus null
     checks in C++ (R1.4), so it belongs to Phase 6's audit. Add C++ null checks earlier where a crash
     is reported.
10. **Stop using `.db` shelves** (maintainer, 2026-11-09): only `.xml` and `.bin` (and `.gz` of them)
   are supported from now on. *Done 2026-11-09:* `SQLiteShelf` and `file.db:key` names give a
   `FutureWarning`; geocal's tests and its own code no longer use `.db` (the log has what replaced
   each use). **Left:**
   * still on `.db`: the sqlite shelve itself and its tests, `shelve_dir`, and an external data file
     read by `sba_test.py`. `JobDatabase` is a real sqlite database, not a shelve, and stays;
   * `abachd`, the `pair_ortho*` procs and `pomm_generate_model` pass on rifle (2026-11-13);
     `airmspi_dem` has no test data on either machine;
   * when nothing uses it, remove `SQLiteShelf` and `shelve_dir` (a later decision; Phase 6 renames
     the module to `cxx_shelve` "by then without the sqlite part"; decided 2026-11-13: they go with
     that rename). Check job files and saved runs outside the repository too (ECOSTRESS uses `.json` shelves,
     which this doesn't affect);
   * with no `.db` shelves left, Phase 6's compatibility shim only has `.json` shelves of C++ objects
     to keep loading (§10).

### Phase 1: Cleanup and hygiene

**Status (2026-11-13): done**, including the rifle checks. What is left is for Phase 6 (items 5 and 6).
Details of each item (counts, what each check found, what stays off and why) are in
`modernization_progress_log.md`.

1. ~~Require C++23.~~ Moved to Phase 0 step 3a.
2. **Delete `boost_fix/`, `unused_code/` and the libraw test image.** *Done 2026-11-10.*
3. **Warning flags for geocal's own code** (`config/m4/ac_geocal_warnings.m4`, `--enable-werror`;
   third-party headers are `-isystem`). *In place and clean with `--enable-werror` (2026-11-11):*
   `-Wall -Wextra -Wpedantic -Wnon-virtual-dtor -Wduplicated-cond -Wduplicated-branches -Wlogical-op
   -Wcast-qual -Wformat=2 -Wshadow -Wsuggest-override -Wdeprecated-copy-dtor -Wold-style-cast
   -Wsign-conversion` (the last 2026-11-12); unused
   parameters are marked `[[maybe_unused]]`. Left out on purpose: `-Wnull-dereference`, `-Wextra-semi`.
   `-Wconversion` and `-Wfloat-conversion` were adopted in Phase 2 item 5.
   * **Check a new warning flag with a clean rebuild** (`make clean` in `build-werror`): changing the
     flags doesn't make `make` recompile what is already built.
4. **The real issues the compile check turned up** (§8.2). *Done 2026-11-10* (`MapInfo` copy
   assignment).
5. **clang-tidy checks** (§8.3). *Done 2026-11-11:* `make lint` is clean for everything in
   `.clang-tidy`, which has every check of the skeleton's except those below. Rules that came out of it:
   check every `--fix` that touches a macro; fixes don't reach inside `BOOST_CHECK(...)` (scripts
   working from the finding positions did those); C++ inside `.i` files is not linted, check it by hand.
   * Off, with the reasons in `.clang-tidy`: `bugprone-integer-division`,
     `bugprone-throwing-static-initialization`, `bugprone-empty-catch`,
     `bugprone-easily-swappable-parameters`, `performance-enum-size`,
     `cppcoreguidelines-prefer-member-initializer`.
   * `bugprone-narrowing-conversions` is on since Phase 2 item 5.
   * **Waiting for Phase 6** (they change signatures SWIG sees): `modernize-avoid-c-arrays` (280, mostly
     the `double[3][3]` matrices of the `ci_to_cf`/`cf_to_ci` interfaces and buffers passed to C
     libraries), `performance-unnecessary-value-param`, `modernize-pass-by-value`.
   * `modernize-make-shared` is in the list but doesn't see `boost::shared_ptr` (see Phase 5).
   * The two repositories can share one `.clang-tidy` again only after Phase 6.
6. **`Exception` and `Printable`** as the skeleton has them: `std::stacktrace` with a Boost.Stacktrace
   fallback (`--without-std-stacktrace`), `std::source_location`, the format-string constructor,
   nothrow copies, the range checks as function templates, a `std::formatter` for `Printable<T>`, its
   private constructor. *Done 2026-11-11;* the vendored backtrace is deleted. The debug build memory
   (+59 MB, about 200 ms for the first trace) and the `configure` check in the minimums, canary and
   `--without-std-stacktrace` builds were done 2026-11-13 (log). **Left:**
   * the stack trace test through a python subclass (Phase 6).
   * *Since (2026-11-13):* `operator<<` is a free function calling the member `append` (gcc's
     `-fsanitize=vptr` and long chains; log), and the derived exception classes declare no destructor
     (clang's `-Wdeprecated-copy-with-dtor`).
7. **clang-format** (§8.5). *Done 2026-11-05.* New and changed C++ is formatted with `make format`.
8. **Configuration header with only project macros.** *Done 2026-11-11:* the installed
   `geocal_config.h` is a template with `GEOCAL_*` and the rules library's macros; autoheader's output
   is the private `geocal_build_config.h`.
9. **Class design idioms.** *Done 2026-11-12:* `explicit`, default member initializers, `#pragma once`,
   rule of zero, `GenericObject`'s copy operations `protected` with no moves, `[[nodiscard]]` on the
   `serialize_read*` functions; the `const_cast` review (about 120 of the 180 pass `char*` to C APIs
   and stay; `CombineOrbit` no longer sorts lazily through one; the finite difference jacobians restore
   the parameters if the calculation throws). The two members the review found `mutable` without needing to
   be (`GdalBase::data_set_`, `MemoryMapArray::data_`) were changed in Phase 2.
10. **Thread safety written down:** a "Thread safety:" paragraph in the class comment. The rule: a
   `const` function that changes `mutable` state without a lock is not safe to call concurrently, and
   the comment says so. *Done 2026-11-12:* every class whose `const` functions change `mutable` state
   without a lock has its note, and so do the classes that aren't thread safe because of a C library
   (CSPICE, VICAR). The log lists them, and the few left without a note on purpose. Many could be
   made thread safe by turning scratch members into locals; nothing needs that yet (Phase 8).
11. **Boost's name out of class code:** the `GEOCAL_SERIALIZABLE*` macro layer and
   `script/check_engine_names.py`. *Done 2026-11-11.* When writing a new class, keep `serialize`
   writing the members in declaration order with the `*_NVP_` names where there's no reason not to, so
   it qualifies for reflection later (§10).
12. **Python package metadata** in `[project]` of `python/pyproject.toml`, no `setup.py`. *Done
   2026-11-10.* The license is BSD-3-Clause (decided 2026-11-09, §10 item 11).

### Before Phase 2: bug triage, manual builds, the first backports (added 2026-11-12)

**Status (2026-11-13): done**, all four steps. Decided by the maintainer on 2026-11-12. Steps 1–3 come before
Phase 2; step 4 has no deadline, and this is its natural place.

1. **The rifle checks** ("Current state and open items"). *Done 2026-11-13*, except the CI environments
   (deferred). (Phase 1 item 3, `-Wsign-conversion`, was done 2026-11-12.)
2. **Triage Phase T's unfixed bugs.** The list is `test_expansion_plan.md` §8 with the details in
   `test_expansion_notes.md`; in the tests they are the `expected_failures` lines (19 in 16 C++ test files on
   2026-11-12) and the `xfail` lines (23 in 15 python test files; some of those are for missing data, not
   bugs), plus the crashes that the tests avoid and the notes only describe.
   * First a table, one row per bug, with a proposed outcome for the maintainer: **fix now**; **fix with the
     phase that rewrites that code** (name the phase, and keep the expected failure as the reminder);
     **accept** (document the limit in the class comment and turn the expected failure into a test of the
     documented behavior); or **delete the code** (as Phase T's T2 triage did for untested code).
   * Then the fixes, one commit each, the expected failure becoming a normal test, a line in
     `RELEASE_NOTES_2.0.md`, and a line in the log's backport list.
   * At the end no `expected_failures` or strict `xfail` is left without a phase or a reason next to it.
   * *Table written 2026-11-12:* `bug_triage_2026-11.md` (81 rows). *Fixes done 2026-11-12:* every "fix
     now" row; its progress table lists the commits and what is left (Phase 6 rows; the rifle rows were checked 2026-11-13).
3. **The manual builds:** the sanitizer build and the first clang 22 build of geocal (Phase 0 step 4).
   *Done 2026-11-13:* both pass 213/213; the sanitizer build needed `Exception`'s `operator<<` as a free
   function, and clang's extra warnings were fixed (log entries of that date).
4. **Backport batch 1 to `maintain_1.28`.** *Done 2026-11-13* (the log's "Backports to `maintain_1.28`" has
   what was ported, ported in part, and not ported, and why). Why here: every bug fix known so far exists by now (Phase 0 step
   9, Phase T, Phase 1, the triage), and `develop_2_0`'s library code is as close to 1.28's as it will be
   again. Phase 2 starts replacing libraries, so a fix made after it is more likely to touch code 1.28
   doesn't have. It does not block Phase 2; if it waits, the latest sensible point is before Phase 5, which
   changes every signature.
   * Build the list first, in the log ("Backports to `maintain_1.28`"): the Phase 0 step 1 table, the bug
     fixes in `RELEASE_NOTES_2.0.md`, and `git log` on `develop_2_0` for the fix commits (most start with
     "Fix"). For each: port, port in part (no behavior change on 1.28), or not applicable (the code isn't in
     1.28, or the bug came in on `develop_2_0`).
   * Each port is a re-port by hand in C++17 with its test (Phase 0 step 1), checked by 1.28's own build and
     tests in a separate build directory and env. The gcc 11.2 system is the one that matters: note what
     was only built with a newer compiler.
   * Later batches follow each review pass's fix plan (§5 "Review passes"), where most new bug fixes will
     come from. A bug fix made in between gets a line in the log's pending list in the same commit.

### Phase 2: Small library swaps that are not in the API

**Status (2026-11-14): done** on frenchpeas, items 1–6 and the end of phase checks. The rifle checks (an MSP
build, the Boost ≥ 1.88 path of `boost_pcall.h`, `ecostress_archive_check`) are in "Current state and open
items". How each item was done, what it measured and what it found are in `modernization_progress_log.md`
under the same item number.

1. **libsdbx → Boost.Geometry R-tree** (§3.6). *Done 2026-11-13.* The R-tree is in `location_to_file.cc`,
   not the header (Blitz's `CT` macro breaks Boost.Geometry's headers). Where files overlap, the one added
   first now wins (release notes). This removed the last warnings that came from code in the repository.
2. **`filesystem`, `format`, `lexical_cast`, `date_time` → `std`; `multi_array` → `blitz::Array`.** *Done
   2026-11-13*, one commit per library. String to number is `GeoCal::string_to<T>` (`std::from_chars` with
   `lexical_cast`'s rules). One `multi_array` stays, the type the external MSPI library returns. `DirChange`
   stays as it is (it was never Boost). Found two bugs (the `IpiImageGroundConnection` look vector cache,
   `Time::time_acs` without SPICE).
3. **The compiled Boost libraries no longer needed are off the link line.** *Done 2026-11-13:* `libgeocal`
   needs `iostreams` and `serialization`. With Boost ≥ 1.88 Boost.Process is a compiled library and brings
   `filesystem` back; untested until an env has it.
4. **The small cleanups of §3.2 and §8.3:** `BOOST_FOREACH` → range-for, `boost::noncopyable` → `= delete`,
   `scoped_ptr` → `std::unique_ptr`, `M_PI` → `std::numbers::pi`, `starts_with`/`ends_with`. *Done
   2026-11-13.*
5. **`-Wconversion`, `-Wfloat-conversion` and `bugprone-narrowing-conversions`** (decided by the maintainer,
   2026-11-13: adopt, as the skeleton has them). *Done 2026-11-13;* geocal now has all of the skeleton's
   warning flags. Found a `GlasGfmCamera` bug.
6. **Leftovers of Phases 0 and 1.** *Done 2026-11-13:* `check_all.sh` fails on any warning in geocal's own
   code and any lint finding; two `mutable`s dropped; `DOT_MULTI_TARGETS` out of `config/doxygen.cfg`;
   `polymorphic_[io]archive` qualified.

**End of phase checks** (2026-11-13 and 14): `check_all.sh` over five builds, the API snapshot diff, the
sanitizer build, a clang 22 build, `make installcheck`, coverage (C++ tests alone 89.0%, with Python 90.9%).
They found: a macro missing from the serialization layer (`GEOCAL_SPLIT_INSTANTIATE`), three constructor
docstrings lost to deleted copy constructors (`doxy2swig.py` now skips deleted functions), a null pointer
offset in `Tile::swap` for an empty range (UBSan), four clang-only warnings, and stale objects in the
coverage build.

**For the phases after it:** the four bug fixes are in the log's pending backport list; §11 has what
framework and the skeleton should take.

### Phase 3: GSL removal (§3.4)
***Done 2026-11-15*** (the steps on 2026-11-14, the end checks and the rifle run on 2026-11-15; details in
the log, "Phase 3"). GeoCal no longer uses GSL; Eigen (header only,
`eigen >= 3.4` with its `unsupported/Eigen/NonLinearOptimization`) is required, through
`config/m4_local/ac_eigen.m4` (`-isystem`, not used by any installed header), in all four env files.
* **Before starting:** the baseline (`geocal-build/phase3_baseline`, coverage from a worktree at the baseline
  commit so the phase's edits couldn't leak in); Eigen in the envs; the golden entries a solver change can
  move listed; `script/golden_numeric_diff.py` written for comparing rewritten archives as numbers (not needed
  in the end: no archive changed).
* **One commit per row of §3.4, each compared side by side with GSL** (the installed GSL build against the new
  `libgeocal` preloaded, plus scratch programs calling GSL and Eigen directly):
  1. Gauss-Legendre (`RefractionMsp`): Boost's 10 point table; identical in every bit.
  2. LU: `invert` and `LsmMatcher::solve` on Eigen `PartialPivLU`, with GSL's zero pivot error kept
     (`geocal_linear_algebra.h`; internal `geocal_eigen.h` converts Blitz and Eigen). Inverses agree to
     rounding; LSM matches to 4e-14 pixel.
  3. Least squares: `linear_least_squares` (plain and weighted), with GSL's column balancing and SVD
     truncation. `Rpc.fit` identical to 4e-14 with the same blunders found; `generate_rpc`'s image
     coordinates to 3e-11 pixel (its correlated coefficients move more).
  4. 1-D roots: already Boost's `toms748_solve`; dead GSL code removed.
  5. N-D roots: `root(VFunctor[WithDerivative], ...)` on Eigen's `HybridNonLinearSolver` (the same MINPACK
     method), with **GSL's stopping rule** (first point with sum |f| < `Residual`, tested in the functor
     adapter; the callers ask for 0.1 pixel). `Rpc` and `Rsm` ground coordinates identical in every bit.
  6. GSL removed: `gsl_fit`, `gsl_invert`, `GslMatrix`/`GslVector`, `gsl_check`, `no_gsl_abort` (C++ and
     python, no compatibility wrappers); `geocal_gsl_root.h` renamed `geocal_root.h` (ECOSTRESS's include
     changed on its `geocal_2.0` branch, `77f1cf1`); `AC_GSL(optional)` only for the carto library; GSL not in
     `libgeocal`'s `NEEDED` or `geocal.pc`. The SWIG wrappers regenerated in their own commit.
* **Golden archives: none changed.** API snapshot: only the intended removals and the new `root` overload (and
  five docstrings that gained a period from the regenerated wrappers). Release note: "GSL removed; Eigen
  required".
* End of phase checks and coverage: in the log (2026-11-15, "Phase 3 end of phase checks").
* The rifle run (log, 2026-11-15): MSP build and MSPI-Shared build pass. One MSP test,
  `test_rsm_indirect_cov_msp`, failed from step 3 on and is not a regression (the fit moved by 1e-12, and MSP's
  LE90 solver is at a degenerate point in that test; it checks CE90 now).

### Phase 4: Types that cross into serialization and SWIG
***Done 2026-11-15*** (steps 1–5, the end of phase checks and the rifle
run, which built the MSPI-Shared C++ that changed and passed; details in
the log, "Phase 4"), and the plan review (§0.10). No golden or ECOSTRESS archive
changed. What differed from the plan below: steps 2–4 were one commit (the
whole change built at the first try, so the step 4 trial wasn't needed);
`%python_attribute_std_array` in `swig_rules` now raises `ValueError` for a
wrong length; the plain array members became properties; `TiledFile`'s
index typemaps are in `tiled_file.i`; `state_vector` and the `double`
`convert_position_and_velocity` return their outputs.

`boost::optional` → `std::optional`, then `boost::array` → `std::array`,
each checked against the golden archives. *Rewritten 2026-11-15 (§0.9) from
a measurement of the tree:* `boost::optional` is 65 uses in 11 files of
`lib/` (`rsm_id`, `rsm_rational_polynomial`, `tre_support.h` and their
users); `boost::array` is 893 uses in 153 files (322 in 38 headers, 473 in
89 `.cc` of which 44 are tests, 98 in 26 `.i`). The types: `<double, 3>`
(about 320), `<AutoDerivative<double>, 3>` (about 150), `<index, D>` and
`<index, 2>` (about 125, the `TiledFile` family), `<double, 20>`,
`<bool, 20>`, `<double, 12>`, `<double, 14>`, `<double, 6>`,
`<AutoDerivative<double>, 6>`, `<double, 2>`, and templates on `T`.

The typemaps came with the Phase 0 step 4a copy (skeleton S3:
`%swig_optional_typemaps` for both optional types, `%std_array_template`
and `%python_attribute_std_array` in `swig_boost_array.i`), and so did the
**Boost #319 workaround** in `serialize_shared_ptr.h` (needed as soon as
geocal serializes a `std::optional`). `geocal_serialize_support.h` already
includes `boost/serialization/array.hpp` (the `std::array` serializer) and
`optional.hpp` unconditionally.

**Before starting:**
* The usual baseline ("How each phase runs"): `check_all.sh`, coverage, the
  API snapshot, `make golden-check`, and the python test counts.
* `ecostress_archive_check` passes with the bytes geocal 1.28 writes (Phase
  0 step 5). It is part of `make check`; after each step of this phase it
  has to say "9 ok, 0 failed, 0 skipped".
* **Golden archives written with the `boost::` types first** (the
  skeleton's S3.1; the check after converting is that they load *and* that
  rewriting them gives the same bytes). The corpus has `Rpc`, `Ecr`, `Eci`,
  the look vectors (with `AutoDerivative`), `RsmId` (two set
  `optional<int>`) and `RsmRationalPolynomial` (two empty
  `optional<double>`). Add what is missing: an `RsmId` with the optionals
  empty, an `RsmRationalPolynomial` with the fit errors set, and
  `LocalRcParameter` / `LocalRcConverter` (two serialized
  `array<double, 3>`). Check the list of serialized `boost::array` and
  `boost::optional` members (grep the `serialize` functions) against the
  corpus and add any other class that has none.
* **The list of python-visible changes**, from the `.i` files: which
  methods return a `boost::array` by value or reference (an
  `Array_double_N` object today, a numpy array after), and which take one.
  The member properties (`%python_attribute_boost_array`: `position`,
  `look_vector`, the six `Rpc` arrays) already return a numpy copy and
  don't change. Each change goes into `RELEASE_NOTES_2.0.md`.
* **Two ECOSTRESS lines break here** (step E3): `boost::array<double, 3>
  pos_off` in `ecostress_orbit.cc` (line 113) and
  `ecostress_orbit_l0_fix.cc` (line 176) of the `geocal_2.0` branch.
  Change them there in the session that converts `boost::array`, naming the
  geocal commit. (`std::array` on the branch; `decltype(...)` of the member
  would compile against both geocal versions, but the branch only has to
  build against 2.0.)

**Steps**, one commit each, the SWIG wrappers regenerated in their own
commits:
1. **`boost::optional` → `std::optional`** (11 files, 3 `.i`). `.get()` →
   `*`, `boost::none` → `std::nullopt`, `tre_support.h`'s
   `read_size<boost::optional<T>>`. The golden `RsmId` and
   `RsmRationalPolynomial` archives load and rewrite byte for byte, and
   `make golden-archives` changes no file. Python: `None` in and out as
   before (the same typemap macro).
2. **`boost::array` → `std::array` in the C++**, `lib/` and the tests
   (mechanical; a script, then the compiler). What differs:
   `boost::array::assign` is `std::array::fill` (no use found in `lib/`,
   the compiler finds any), and `std::array` has no `c_array()` (none
   found). Brace initialization (`= {{a, b, c}}`) is the same. Do it as
   one change across `lib/` with the `.i` files (step 3), since the
   headers and the `.i` declarations have to agree; if that is too big to
   review, `TiledFile`'s `array<index, D>` family is separable (it meets
   the rest only in `tiled_file.i`).
3. **The `.i` files** (26): `%python_attribute_boost_array` →
   `%python_attribute_std_array` (9 uses), the declarations, and the
   `%std_array_template` instances geocal needs beyond the skeleton's
   (`double` 3, 12, 14, 20, `bool` 20): the `TiledFile` index arrays
   (`std::ptrdiff_t`, rank 2 at least) and anything the "Before starting"
   list turns up. `double` 2 (`RasterImage::interpolate_derivative`,
   commented out in `raster_image.i`), `double` 6 and
   `AutoDerivative<double>` 6 are not wrapped today and can stay so.
4. **`array<AutoDerivative<double>, 3>` in python.** Today this is a
   wrapped class, `BoostArrayAutoDerivativeDouble_3`
   (`auto_derivative.i`), taken by about 25 argument and `%extend` sites
   in `ground_coordinate.i`, `look_vector.i`, `orbit.i` and `ipi.i`. numpy
   can't hold an `AutoDerivative`, so the skeleton's typemaps don't apply.
   Recommended: the cheapest thing that keeps the tests passing until
   Phase 6 replaces it, SWIG's own `std_array.i` with
   `%template(ArrayAutoDerivativeDouble_3) std::array<GeoCal::AutoDerivative<double>, 3>`
   (the old name goes; release note). If `std_array.i` and the numpy
   typemaps for the `double` arrays get in each other's way, the fallback
   is an in/out typemap pair through the existing
   `blitz::Array<AutoDerivative<double>, 1>` wrapper
   (`ArrayAutoDerivativeDouble_1`), which is what the member property
   already uses. Try it on one `.i` file before step 2 (decided
   2026-11-15, §10 "Still open" 18).
5. **Remove the `boost::` side:** `boost_array.hpp` from
   `geocal_serialize_support.h`, the `boost/array.hpp` and
   `boost/optional.hpp` includes, the `Array_double_N` and `Array_bool_20`
   classes and their tests (`swig_algorithms_methods_test.py`,
   `swig_smoke_table.py` and the others the snapshot shows; triage rows
   about `Array_double_N` indexing close with the class). The `boost::`
   typemaps in `swig_rules/` stay (shared with the skeleton's copy; they
   go with SWIG in Phase 6).
6. **End of phase:** the golden corpus and the nine ECOSTRESS archives
   load and rewrite byte for byte with no golden file changed; the API
   snapshot differs only by the listed changes; a failure-path test for
   each converted feature (a wrong length array from python raises
   `ValueError`, an empty optional round trips as `None`); then the checks
   of "How each phase runs", the rifle run and the plan review (§0.10).

From the skeleton's notes, still to apply: the skeleton fixed
`print_to_string()` of the array classes in its copy (comes with the
`swig_rules/` copy geocal has); a returned `std::array` is a numpy array in
python, not an `Array_double_3` object (release note).

### Phase 5: `std::shared_ptr` (GeoCal 2.0 API break)
**Status (2026-11-16): done**, with the rifle run (log, "Phase 5" and "Phase 5 rifle run") and the plan review (§0.11).
Corrections to the text below, found doing it: the coverage to compare a later `--cpp-only` run with is 90.4%,
not 89.0% (the same covered lines; the total no longer counts header code compiled only into the wrappers); step 6 changed 371 sites, not about 850 (the script had
already turned the `boost::make_shared` calls into `std::make_shared`, and clang-tidy skips some sites); and
`make golden-update` is not a no-op on frenchpeas (it rewrites the three least squares fit archives,
`fresh_write_machine_dependent`, at about 1e-9, with the binary from before the conversion too: the
environment, not Phase 5), so step 4 was checked with `golden_archive/rewrite_identical` and
`make golden-check`.

*Rewritten 2026-11-15 (§0.10) from a dry run of the script over the tree and
a check of what the build does in the window.* `boost::shared_ptr` →
`std::shared_ptr` in the C++ and the serialization (§3.2), with the
skeleton's migration script `script/boost_to_std_ptr.py`, as the skeleton's
S4 did (its commit `760c38d`).

Measured (2026-11-15, `87e2ec2a`): the script's dry run over `lib`, `bin` and
`swig_rules/lib` gives 4,945 changes in 479 files. In the C++ files:
`shared_ptr` 4,012 uses in 471 files, `make_shared` 731, `dynamic_pointer_cast`
109, `weak_ptr` 17 (`observer.h`, the weak pointer serializer and their
tests). There is no `scoped_ptr`, `static_pointer_cast`, `const_pointer_cast`,
`enable_shared_from_this`, `using boost::shared_ptr`, `using namespace boost`
or unqualified `shared_ptr` anywhere, so the script's only report is
`BOOST_SP_NOEXCEPT` in `swig_rules/lib/serialize_shared_ptr.h` line 78. The
139 `.i` files (833 uses) are not changed. No third-party API geocal calls
takes or returns a `boost::shared_ptr` (MSPI-Shared has them only as private
members of its own classes; `lib/Msp` and the GDAL and asio pointers are
geocal's own).

**Decided:** the Python bindings may be broken from Phase 5 until Phase 6
(nanobind), as in the skeleton's S4. Phase 5 converts only C++ and
serialization; the SWIG layer (`my_shared_ptr.i` etc.) is not ported to
`std::shared_ptr`, so `--swig` of the script is not used.

**The window (Phases 5–6): what works and what doesn't.**
* **Test with `make geocal-check`**, not `make` or `make check`.
  `bindings/python/python.am` compiles the 225 committed `*_wrap.cc` files
  (224 in `swig`, one in `msp_swig`), which stop compiling once the C++ uses
  `std::shared_ptr`, and `make check` and `make install` depend on `all`. The
  skeleton used its `make skeleton-check` for the same reason. `check_all.sh`
  runs with `--cxx-only` for every build (`libgeocal.la`, `geocal-check`,
  `golden-check`, `ecostress-archive-check`, then format, engine names and
  lint).
* **The maintainer mode builds must stop regenerating the wrappers before
  the script runs, and `--without-swig` as it is doesn't do that**:
  `build-pixi`, `build-gcc14`, `build-newest` and `build-clang` on
  frenchpeas, and rifle's two. In maintainer mode each wrapper depends on
  its `.i`, `.h` and `.cc` (`swig_rules.am`), and `geocal-check` depends on
  `BUILT_SOURCES`, so the first make after the headers change runs SWIG over
  all 224 modules and rewrites the committed wrappers in the source tree
  (dry run in `build-pixi`, 2026-11-15, with one header marked changed:
  `make -n -W ../../geocal-repo/./lib/GeoCalCore/Support/geocal_time.h
  geocal-check` has 131 SWIG and doxygen lines). `--without-swig` only sets
  `SWIG=/fake_so_fail`: `AX_PKG_SWIG` is called with no version, so it
  takes any non-empty `$SWIG` as found, `HAVE_SWIG` stays true, the rules
  stay, and the make stops at `/fake_so_fail: No such file or directory`
  (tried in a scratch configure). **Fixed 2026-11-15** (maintainer: keep
  maintainer mode, change `configure.ac`): `--without-swig` sets
  `have_swig=no` after `AX_PKG_SWIG`, which is what its help text says. A
  scratch maintainer mode configure with it says "Generate SWIG wrappers:
  no", and the same dry run runs no SWIG and ends without error;
  `build-pixi`, configured as before, still generates. Left for "Before
  starting": reconfigure the six builds with `--without-swig`. The
  fallback, not needed now:
  configure them without `--enable-maintainer-mode` (the rules are inside
  `if MAINTAINER_MODE`; `build-werror`, `build-noser`, `build-asan` and the
  coverage build are such builds and need nothing), and run automake by
  hand after an `.am` change.
* **No `make install`**, so the env keeps the `geocal` and `libgeocal` of
  the last install before the conversion. Two consequences. `pytest` and the
  programs still run, **against that old library**: their results say
  nothing about the tree, so don't run them as a check. And the C++ tests
  that start an installed python program (`rsm_nitf_test`, and
  `boost_pcall_test` and `spice_kernel_list` through `boost_pcall`) keep
  running against it, talking through archives, which is a small cross
  version check as long as the install is there; after a `make update-env`
  (which removes the pip install, CLAUDE.md gotcha 9) `rsm_nitf_test`
  returns without testing. So no env change in the window unless it is
  needed; if one is, note that these tests no longer run.
* **Not compiled by `geocal-check`:** `bin/picmtch5.cc` (build it with
  `make picmtch5`), `lib/Msp/msp.cc` (it is a source of `_msp_wrap.la`, not
  of `libgeocal`; on rifle, `make lib/Msp/_msp_wrap_la-msp.lo` compiles it
  alone), and the headers of `swig_rules/lib` that only the wrappers
  include (`swig_type_mapper.h`, `swig_to_python.h`,
  `python_ref_ptr_cleanup.h`; converted by the script as in S4, deleted in
  Phase 6).
* **Coverage:** `script/coverage.sh --cpp-only` still runs `make all` and
  `make install` first, which fail in the window. Change it before the
  conversion (with `--cpp-only`, build `geocal_test_all` only and skip the
  install), and check it gives the same C++ number as the full run.
* acceptance is the C++ tests, the `--without-boost-serialization` build,
  the golden archives and `ecostress_archive_check` with "9 ok, 0 failed, 0
  skipped".

**Before starting:**
* The baseline of "How each phase runs" on the last SWIG commit, the whole
  thing (`check_all.sh` over the five builds, `make install`,
  `make installcheck`, coverage, `make golden-check`). It is also **the
  Phase 6 target**, so keep more than counts in
  `geocal-build/phase5_baseline`: the result of every python test
  (`--junitxml`, or `-rA`), the API snapshot, and the commit. The golden
  director shelves are written (`unit_test_data/golden/python`, Phase 0
  step 5). rifle's Phase 4 run has the counts for its two environments
  (log); its per test results can be made later from the tag below, in a
  build directory of their own, so they don't hold up the start.
* **A tag on the last SWIG commit**, `swig-final` as in the skeleton
  (decided 2026-11-15; a local tag, made on the last commit before step 1,
  not pushed), so Phase 6 can check out and rebuild the reference.
* ~~**Backport batch 3**~~ Done 2026-11-15 (log, "Backports"): the
  `RsmId` blank field fix, `pytest.SkipTest`, and a `TypeError` instead
  of a `SystemError` from the `boost::array` argument typemaps.
* `script/coverage.sh --cpp-only` as above.
* Copy `script/boost_to_std_ptr.py` into geocal's `script/` (the same file
  as the skeleton's; downstream repositories get it from geocal, §5 "After
  this plan").
* `CLAUDE.md`: a note on the window (use `make geocal-check`; no
  `make install`, `make check` or pytest until Phase 6), and its
  "Prefer Boost smart pointers" line and test example.
* ~~`configure.ac`: `--without-swig` gives `HAVE_SWIG` false~~ (done
  2026-11-15, above). Reconfigure the maintainer mode builds with it last,
  after the baseline, which needs SWIG.

**Steps**, one commit each:
1. **The script**: `script/boost_to_std_ptr.py lib bin swig_rules/lib`
   (dry run first; the totals above). Then by hand: `BOOST_SP_NOEXCEPT` →
   `noexcept`, and the standard includes Boost's headers used to pull in
   (the skeleton found one `<vector>`; the compiler finds them). Then
   `make format`: the shorter name rewraps lines, and `format-check` is part
   of the end checks. Build with `make -k libgeocal.la geocal_test_all` and
   fix what is left.
2. **The serializer and the non-owning pointers**, from the skeleton's S4
   commit (`git show 760c38d -- swig_rules/lib lib/null_deleter.h
   lib/observer.h` there). **Not a file copy**: geocal's `swig_rules/lib`
   comes from the skeleton's `277b657`, which is before S4, and has changed
   since (clang-format, the review pass fixes, the gcc 16 fix in
   `our_shared_ptr::reset`), and the skeleton's current
   `serialize_shared_ptr.h` needs `director_hook.h`, which is Phase 6. So:
   the script converts `serialize_shared_ptr.h` and
   `weak_ptr_serialize_support.h` (same archive format: `px`, version 1,
   `track_never`; the SWIG director hook stays, as in S4), and
   `null_deleter.h`'s `to_ptr` and `const_pointer` get the aliasing
   constructor from a `shared_ptr<void>` (which covers `Observer::this_obj`,
   made by `to_ptr`; §4 probe results). `our_shared_ptr::reset` already uses
   a non-owning aliasing pointer. Also the six
   `shared_ptr<T>(p, null_deleter())` in `argus_orbit.cc` (lines 80–83 and
   130–133) become `to_ptr` / `const_pointer`, so no pointer of that kind is
   left for Phase 6's `enable_shared_from_this` to trip over. Test: the
   skeleton's `observer/shared_from_this_owner` (a test class with
   `enable_shared_from_this`; `shared_from_this()` is the real owner).
3. **`const_pointer` drops `const`** (skeleton review §5.4, §0.6): look at
   its 7 callers (`pyramid_image_matcher.cc`, `feature_detector.cc`,
   `rpc_image.cc`) and make sure none writes through the pointer; say so in
   the function's comment, or take `shared_ptr<const T>` where the callee
   allows it.
4. **The archives:** the golden archives load and each is rewritten byte
   for byte (`golden_archive/rewrite_identical`; `make golden-update`
   changes no file), **and the same of the ECOSTRESS archives.** This is
   the phase that replaces the pointer serializer, and the collection 2
   `EcostressIgcCollection` is the one archive with a production object
   graph (shared camera, orbit and DEM, written once and referenced many
   times). The corpus has what the pointer code needs: 17 golden archives
   with an object referenced more than once, 42 with a null pointer,
   `GenericObjectMap`; no geocal class serializes a `weak_ptr` (the
   observer lists aren't serialized here), so
   `weak_ptr_serialize_support_test.cc` is that code's test.
5. **ECOSTRESS** (step E4; decided 2026-11-14): the same script over `lib/`
   of the branch `geocal_2.0` of `ecostress-level1` (dry run 2026-11-15: 370
   changes in 43 of 63 files, nothing reported; it has no `weak_ptr`,
   `to_ptr` or `null_deleter`), committed there with the geocal commit
   named, not pushed. No reformat there (the ECOSTRESS rules). It is the
   first run of the script on downstream code. Do it in the session of
   step 1: until then `ecostress_archive_check` doesn't build.
6. **`make_shared`** (§8.3; added 2026-11-12). `modernize-make-shared` is
   in `.clang-tidy` with its default `std::make_shared`, so it doesn't
   report the about 850 `boost::shared_ptr<X> p(new X(…))`,
   `boost::shared_ptr<X>(new X(…))` and `.reset(new X(…))` sites today
   (495, 154 and 202; 580 of them in tests). Once the script has changed
   them, expect `make lint` to report them all (check this first, right
   after step 1: lint fails from then until this step is done). Apply the
   check's fixes in their own commit, then `make format`; it skips private
   constructors. This also clears most of the 19
   `cppcoreguidelines-owning-memory` reports of review pass 1's header run
   (log, 2026-11-14). Not in ECOSTRESS (only what the phases need).
7. Optional: the observer lists as `std::vector` (skeleton D13). They are
   not serialized in geocal, so this is only tidiness.
8. **Release notes and `CLAUDE.md`**: the pointer change and the script in
   `RELEASE_NOTES_2.0.md`; `to_ptr`/`const_pointer`.

**End of phase:** the checks of "How each phase runs" in their C++-only
form: `check_all.sh --cxx-only` over the five builds, the sanitizer build
(`make geocal-check`, `golden-check`, `ecostress-archive-check`) and the
clang 22 build, `make picmtch5`, coverage with `--cpp-only` (not below the
baseline's 89.0%). No API snapshot and no `make installcheck` (they come
back in Phase 6). The rifle run is C++ only too: both builds reconfigured
`--without-swig` (with the `configure.ac` fix), `make geocal-check` and
`ecostress-archive-check` in each, and `msp.cc` compiled by hand in
`build-pixi` (above); MSPI-Shared itself needs no change. Then the plan review and §11's rows (framework's
plan has the same conversion ahead of it).

**Keep the broken window short.** In the skeleton it lasted one day. geocal's
Phase 6 is much bigger (227 `.i` files), so start Phase 6 right after Phase 5,
and don't land unrelated python work on `develop_2_0` in between. The skeleton
did its consumer-pattern samples (S5) before S4 for the same reason: geocal's
equivalent is to have tests for its directors, observers, multiple-base classes
and arrays passing under SWIG before Phase 5 (the Phase 0 coverage work, done
in Phase T).

### Phase 6: nanobind
**Status (2026-11-17): steps 1 to 4 done** (log, "Phase 6
steps 1 and 2", "Phase 6 step 3", "Phase 6 step 4"): `libgeocal` on
`cxx_python_rules/lib` (with the temporary `DirChange`), `GenericObject` with
`enable_shared_from_this`, and `geocal_cxx._bindings` from all 223 binding
files, no warnings. `python/geocal` runs on it: `make install` and pytest
work, and against the SWIG baseline nothing is unexpected (1865 passed, 0
failed; the 340 baseline passes that don't pass are expected changes, each
with a reason). The `None` audit, pickling (with a `multiprocessing.Pool`
test, fork and spawn, including a python director), the directors and the
GIL item are done (the `ThreadPool` workers don't call python; the
resampling functions release the GIL anyway). Step 6's shim is done too
(`python/geocal_swig`). The full `check_all.sh` passes over the five builds
(build-gcc14's env had to be updated for nanobind first). *Done on rifle
2026-11-17* (log): step 4's run (`build-pixi` 1951 passed, `build-mspi-shared`
1963 passed with the baseline's 3 `LD_PRELOAD` failures, ISIS `--run-manual`
48 passed, nothing unexpected), two trampoline names found only there
(`WithParameter._v_parameter_mask`, `ImageGroundConnection.desc`), and step 5
(`msp_cxx`). *Step 6 done 2026-11-17* (log): `sqlite_shelf.py` is
`cxx_shelve.py`, `SQLiteShelf`, `shelve_dir` and the golden `.db` shelves
removed (a `file.db:key` name raises a `ValueError` saying how to
convert); rifle converts `sba_test.py`'s `tp_data.db` before pulling it.
*Step 7 part 1 done 2026-11-17* (log): the triage rows #66, #72–#77 (tested
in `binding_triage_test.py`, or closed with the reason), a returned-array
lifetime bug found on the way (rules library), and C++ `TypeError` at the
seven type checks. *Step 7 done 2026-11-17:* the stack trace test through a
python subclass (`exception_stacktrace_test.py`), and `airmspi_dem_test.py`
without its #59 xfail. **For rifle's end of phase run:** `airmspi_dem` has
never run past its first step; run `airmspi_dem_test.py` with `--run-long`
in build-mspi-shared (only rifle has the data), and convert `sba_test.py`'s
`tp_data.db` before pulling step 6 (log). *Step 8 done 2026-11-17* (log: `make mypy` clean through a stub post-processor). *Step 9 done 2026-11-17* (log: SWIG removed, configure requires nanobind). *Step 10 done 2026-11-17* (log: the three clang-tidy checks on, `Matrix<T, D>`). *End of phase checks on frenchpeas done 2026-11-18* (log: all pass after four small fixes; coverage 89.4% C++ alone, 91.0% with python, what is counted changed). *rifle run done 2026-11-18* (`phase6_rifle_results.md`, merged). *Review pass 2 fixed 2026-11-18* (log). *Its re-review fixed 2026-11-19* (log). *The second and third rifle runs done 2026-11-19* (`phase6_rifle_results2.md`, `phase6_rifle_results3.md`, merged). ***Phase 6 done 2026-11-19*** (tag `nanobind-1`, `f5aa9bdf`, local; plan review §0.12).
Checked against the tree in the plan
review after Phase 5 (§0.11), which ran the skeleton's converter over
geocal's `.i` files and added "Measured", "The window", "Before starting",
"Steps" and "End of phase". The paragraphs after those (the copy, the
inherited items, the rename, pickles, the design, the skeleton's findings,
the cleanup items) are the earlier text, corrected where it was stale; the
steps say where each is used.

**Measured (2026-11-16, `ee8cc081`).** `lib/` has 227 `.i` files: 222 that
describe classes or functions of the main module, `geocal_common.i` and
`geocal_shared_ptr.i` (macro definitions only), `swig_quaternion.i`
(the quaternion classes, written with `%extend` and `%pythoncode`: by
hand), `iostream_swig_test.i` (in no `.am`; delete it) and `lib/Msp/msp.i` (the
separate `msp_swig` module). `swig_rules/include` has 17 more, which go.
In the 227:

| | Count |
|---|---|
| `%geocal_shared_ptr` classes | 326 |
| `%python_attribute*` | 970 |
| `%pickle_serialization*` / `%pickle_init` | 244 / 15 |
| directors | 9 (8 with director serialization; not `RsmIndirectCovariance`) |
| `%template` | 53: 17 `std::vector`, 36 class or function templates |
| classes with two bases | 8 (as §4), one of them from a `std::vector` (`TiePointCollection`) |
| enums | 49 |
| `%rename` | 35 |
| `%typemap` | 35, in 8 files |
| `%extend` / `%pythoncode` | 26 in 20 files / 27 in 21 files |
| `OUTPUT` arguments | 196 |
| `shared_ptr` arguments defaulting to null | 32 |

The `.i` files still say `boost::shared_ptr` (832 times; Phase 5 left them
alone) and already say `std::array` and `std::optional` (106). On the python
side `geocal_swig` is named in 63 files under `python/` (53 of them in
`python/geocal`, 180 lines), one test imports a per file module
(`geocal_swig.auto_derivative`, `vector_test.py`), and `igc_msp.py` imports
`msp_swig`. In the C++, `SWIG_MAPPER_NAMESPACE` and
`SWIG_HAVE_BOOST_SERIALIZATION` are only in `geocal_config.h.in` (and
`swig_rules/lib`), and no header has an `#ifdef SWIG`.

**The converter does not run over geocal's `.i` files yet** (dry run of the
skeleton's `i_to_nanobind.py`, `e82e739`, into a scratch directory; it was
written against the skeleton's 20 files):
* The reader stops on 5 files: class templates with two parameters
  (`orbit_array.i`, `hdf_orbit.i`), `%define` blocks (`geocal_common.i`,
  `geocal_shared_ptr.i`; `array_ad.i` and `tiled_file.i` have them too, and
  `array_ad.i` makes its four `ArrayAd` classes with one), and a forward
  declaration of a class template (`observer.i`).
* With those five left out it goes on, and three more things fail:
  `ImageGroundConnection`, a director, is lost (an `#ifdef SWIGPYTHON` and a
  `%rename` in front of the class end up in the class head, so the class
  isn't seen); `look_vector.i` can't be written (a `std::array` attribute
  whose element is a template argument); and six template instances have no
  template to come from (`TiledFileBase<2>`, a non-type parameter;
  `blitz::Array<AutoDerivative<double>, 1>`,
  `boost::math::quaternion<AutoDerivative<double>>` and
  `std::array<AutoDerivative<double>, 3>`, which aren't geocal templates; and
  the two `EciTodBurl` orbits).
* What it writes with all of that skipped: 9,360 lines in 226 files, 310 of
  the 326 classes, and **604 `HAND CONVERT` comments in 214 files**. Most of
  the 604 are not hand work but things the converter doesn't know: the 49
  enums, the `%rename`s, preprocessor lines, pieces of declarations it lost
  track of. 35 `boost::shared_ptr` are left in the output. (In the skeleton
  the hand changes were 92 of 2,327 lines.) Pass it
  `--director-serialization-macro geocal_director_serialization`; its
  default is the skeleton's name.

So the first job is the converter, not the bindings: each construct it
learns comes out of tens of files.

**geocal patterns the skeleton has no sample of** (so not rehearsed; "How
each phase runs" wants them tried there first, or done here behind Phase T's
tests where the skeleton has no use for them):
* enums (`nb::enum_`; none in the skeleton);
* python names that differ from the C++ ones (`%rename`);
* class templates with two parameters or a non-type parameter;
* `boost::math::quaternion` as a bound class (`swig_quaternion.i`), and
  Blitz arrays whose element is `AutoDerivative<double>` (`ArrayAd`,
  `ArrayAutoDerivativeDouble_1`): the skeleton's array caster is for numpy
  dtypes;
* a class derived from a `std::vector` of pointers (`TiePointCollection`);
* python operators on wrapped classes (the `__truediv__`, `__neg__` and
  comparison xfails of the triage);
* a second extension module with C++ of its own: **the MSP module**.
  `msp.cc` is compiled into the python module `msp_swig`, not into
  `libgeocal` (`lib/Msp/msp.am`), so MSP is a module of its own that uses
  the main module's types. The skeleton's `_skeleton_downstream`
  (`lib/lib.am` there) is the pattern, and `nanobind.am` only builds
  `_bindings`. Only rifle builds it, so it is also the one place where
  geocal itself tests the "second module shares geocal's types" case that
  "After this plan" says only downstream can.

**The window in Phase 6.** `CLAUDE.md`'s rules for the window hold until
step 4 below installs the new package. New in this phase:
* **The env has to change at the start** (nanobind, `mdspan`), and a pixi
  env change removes the pip installed `geocal` (gotcha 9). From then on
  `import geocal` fails in the env, the installed programs are gone, and
  `rsm_nitf_test` returns without testing (so do the other tests that start
  an installed python program; note what `geocal-check` reports right after
  the change). Nothing can be reinstalled until the new module builds. So
  **everything that needs the installed SWIG package is done before the env
  change** ("Before starting" 1).
* The same on rifle: its installed `geocal` is the Phase 4 end state, which
  is `swig-final` in `lib/`, `python/` and `bindings/` (nothing there changed
  between `87e2ec2a` and the tag, and `python/` hasn't changed since). It is
  rifle's SWIG reference until `make update-env` runs there.
* The first `make install` of the new package: remove `geocal_swig/` and
  `msp_swig/` from the env's `site-packages` first (item 8 of the skeleton's
  findings below).

**Before starting:**
1. **With the installed SWIG package, before any env change:**
   * *rifle's per test baseline.* Phase 5's baseline has every python test's
     result for frenchpeas only (`phase5_baseline/pytest.xml`). rifle has
     counts (log, Phase 4 rifle run), and it is the only machine with the
     MSP, ISIS, AirMSPI and JPL data tests (on frenchpeas 32 + 21 + 16 of the
     354 skips are those three). In rifle's `build-pixi`: check
     `python -c "import geocal_swig"` still works, then
     `pytest --junitxml` over the whole suite, once more with
     `--run-manual` for the 14 ISIS tests with the cubes in place (the open
     item below; without a SWIG result that run has nothing to be compared
     with), and the API snapshot. The same in `build-mspi-shared` with its
     `LD_PRELOAD`. Keep them in `geocal-build/phase5_baseline` there. If the
     package is no longer importable, build the tag in a directory of its
     own (next item) and run from that.
   * *A names-level API snapshot.* `api.txt` is docstrings and SWIG's
     `(*args)` signatures, so every one of its 16,691 lines changes under
     nanobind and a diff says nothing. Give `script/api_snapshot.py` a mode
     that writes only names (classes with their bases, methods, static
     methods, properties and whether they can be set, module functions and
     constants), and write it from the installed package on both machines
     (rifle's has the MSP classes). That is what Phase 6 is compared with.
     *Done on frenchpeas 2026-11-16:* `api_snapshot.py --names`,
     `phase5_baseline/api_names.txt` (12,099 lines: 504 classes, 7,455
     methods, 3,296 properties, 119 functions), from the installed
     `swig-final` package. *rifle, 2026-11-16* (log): junit runs in
     `build-pixi` (2247 passed, 269 skipped, 16 xfailed) and
     `build-mspi-shared` (2259 passed, 254 skipped, 16 xfailed, 3 known
     `LD_PRELOAD` failures); names snapshots of both (identical to each
     other, 12,099 lines) and of `msp_swig` (899 lines). The
     `--run-manual` ISIS run, at first left for want of the cubes:
     *Done on rifle 2026-11-16* (`--run-manual --run-long` over the 7 ISIS
     related test files, SWIG package, `build-pixi`, with `ISISDATA=/tmp/isd`, a stand-in for what the symlink below does;
     `phase5_baseline/rifle_isis_manual.{log,xml}`): **48 passed, 3 skipped,
     0 failed** (the skips: HRSC `spiceinit` known failure, LRO NAC CDR
     import known not to work, `tom_problem.cub`, whose PDS source is gone).
     The first attempt had 9 failures, all missing inputs: the tests used
     hard coded cubes in `/home/smyth/Local/geocal-repo/python/`. Fixes:
     the tests now take cubes from the `isis_cube` fixture, saved in
     `/bigdata/smyth/IsisTestCubes/` (made from the PDS data in `/raid26`,
     `/raid28`, `/bigdata/smyth/MiplMarsTest`), and
     `--recreate-isis-test-data` recreates them instead of the old
     `if True/else`. `LroPdsToIsis` ran `spiceinit web=true` on the WAC, which
     segfaults in ISIS's `LroWideAngleCamera` when `$ISISDATA/lro/kernels`
     is missing (rifle's `/opt/afids/data/isisdata` has none): it now
     omits `web=true` when the local kernels exist. The LRO kernels are
     Tom's, `/bigdata/tllogan30/isis/isis_data/lro/kernels` (248 GB;
     `/bigdata` is full, so not copied). `/opt/afids/data/isisdata` is a
     symlink to `/bigdata/isisdata`, and `lro/kernels` there is now a symlink
     to Tom's directory (made 2026-11-16), so the default `ISISDATA` works.
     If Tom's tree goes away the link dangles and the WAC import segfaults
     again (`web=true`) until the kernels are put back.
2. *Done on rifle 2026-11-16* (log): `geocal-build/swig-final-src`
   (worktree) and `build-swig-final` (`--with-msp`, prefix `inst/`).
   **A build of `swig-final` that stays** (recommended): a git worktree of
   the tag and a build directory with a prefix of its own (not the env), so
   "what did SWIG return here" can be answered during the phase. SWIG stays
   in the env manifests until the last step for this.
3. *Done 2026-11-16* (log; skeleton `cc41fb7`..`0df7688`, not pushed): the
   §11.2 rows below, the converter (no error on the 227 files, 77 `HAND
   CONVERT` left, all real hand work), the shim (a stub `geocal_swig`
   package, since jsonpickle doesn't go through `find_class`), samples, and
   the skeleton tested in geocal's env plus nanobind 3.1. **In the skeleton
   first** (its `modernize` branch; committed, not pushed;
   §12 gets the reminder):
   * **The §11.2 rows that touch what Phase 6 copies**, or the copy undoes
     geocal's fixes. The skeleton's code hasn't changed since 2026-11-09, so
     none is there: `serialize_function.cc` (read errors that name the file,
     writing through a temporary file and a rename; review pass 1),
     `our_shared_ptr::reset` (the gcc 16 false warning; the skeleton still
     makes the `null_deleter()` temporary), `GEOCAL_SPLIT_INSTANTIATE`,
     `script/boost_to_std_ptr.py` and `make_compile_commands.py`. (The
     other way, copying and then putting geocal's changes back by hand, also
     works, but framework copies from the skeleton too.)
   * **The converter**, until it runs over geocal's files with no error and
     the `HAND CONVERT` list is only real hand work: two-parameter and
     non-type templates, `%define` blocks (or expand them first), forward
     declarations, preprocessor conditionals, `%rename`, enums, the
     `std::array` attribute of a template type, `boost::shared_ptr`
     everywhere a pointer type is read. A test in the skeleton for each.
   * **The shelve shim** ("Pickles and shelves" below says to rehearse it
     there; it hasn't been). The skeleton's `_Unpickler.find_class` handles
     only `copyreg._reconstructor`.
   * Samples for the patterns listed above that the skeleton can use (enum,
     `%rename`, a two-parameter template).
   * **The skeleton built and tested in geocal's default env** (python
     3.14.7, gcc 16.2, Boost 1.92). Its locked envs are python 3.13 with
     gcc 14 and Boost 1.84 or 1.90; its canary has been on python 3.14, but
     the record there only says the C++ tests passed. nanobind 3.1.0 and the
     forked caster on python 3.14 should be seen working on 20 files before
     227.
4. *Done on frenchpeas 2026-11-16* (log): the manifests and the `linux`
   and `gcc14` locks (each only adds `nanobind` 3.1.0 and `mdspan`),
   `GEOCAL_PYTHON_MINIMUM`, frenchpeas' `build-pixi` updated. The update
   only added the two packages, so the installed SWIG `geocal_swig` is still
   there on frenchpeas (gotcha 9 didn't happen). **rifle:** *Done
   2026-11-16:* `make update-env` after its pull (its ISIS run of item 1 was
   done); nanobind 3.1.0 and mdspan 0.6.1.dev20260223 are in, and the
   installed editable `geocal` stayed (gotcha 9 didn't happen).
   **The env:** `nanobind` (3.1: `gc_shared_ptr.h` has a `static_assert`
   on the version) and `mdspan ==0.6.1.dev20260223` in `env/linux`,
   `env/gcc14` and `env/newest` (and the `env/osx` manifest), after item 1.
   A configure check for python ≥ 3.13 in `config/m4_local` (item 10 of the
   skeleton's findings). `env/gcc14` is the python 3.13 build.
5. *Done 2026-11-16* (log): `script/compare_pytest.py`, with the expected
   differences in `script/phase6_pytest_expected.txt` (no entries yet).
   **`script/compare_pytest.py`** (new): a junit file against the
   baseline's, test by test, with a file of expected differences, each with
   its reason. It is the progress measure in step 4 and the acceptance check
   at the end. Don't rename the `swig_*_test.py` files before acceptance, or
   the ids stop matching.
6. *Started 2026-11-16:* `claude_notes/phase6_intended_changes.md` (the
   three lists below, each row open, decided or done).
   **The list of intended behavior changes, started now** ("How each phase
   runs"): the skeleton's "Python API changes" list, the triage rows, and
   the tests that test SWIG itself. Of the baseline's 2,165 passes, 1,534
   are in the `swig_*_test.py` files Phase T wrote, 1,268 of them the table
   driven `swig_smoke_test.py`. They were written against public behavior
   so that they carry over, with these exceptions to settle one by one:
   `swig_containers_test.py` (108 tests; part of it is SWIG's own library:
   `swig_std.cout`, `ios_base` flags, `swig_array.cdata` and `memmove`,
   `Range`); `has_constructor` in `swig_smoke_infra.py` (it reads SWIG's
   "No constructor defined" out of the proxy's source, so under nanobind
   every abstract class would count as constructible);
   `wrapped_classes` (`__module__.startswith("geocal_swig")`); `thisown`.
7. *Settled 2026-11-16:* the stub `geocal_swig` package of item 3 keeps it
   loading, so the file stays as it is.
   **`unit_test_data/rpc_example.pkl`** is a SWIG pickle
   (`geocal_swig.geocal_rpc`) that `image_to_image_connection_test.py` and
   `rsm_polynomial_test.py` read with plain `pickle.load`, which no
   `find_class` override in the shelve code reaches. Default: write the file
   again with the new module. It is also the plain case of "SWIG-era
   pickles break": a stub `geocal_swig` package (the other shim option
   below) would keep such files loading; only worth it if the maintainer
   knows of pickle files worth keeping.
8. **For the maintainer** (defaults in brackets): where the binding files
   live (beside the class, `foo_bar_nb.cc` in place of `foo_bar.i`, as in
   the skeleton, so `make format` and lint cover them); docstrings need
   doxygen at build time under nanobind, where SWIG had them in the
   committed wrappers (as the skeleton: an empty table without doxygen;
   take the API snapshot from a build with it); the MSP module's name
   (`msp_cxx`); the session edits the skeleton (yes, as above).
   **Decided 2026-11-16 (maintainer): the defaults**, all four (binding
   files beside the class like the `.i` files; no strong preference, and
   there is no one standard: the other common layout is a separate
   bindings tree).

**Steps.** Until step 4 installs, each is checked the Phase 5 way
(`check_all.sh --cxx-only`, golden, ECOSTRESS).
1. **The C++ side of the copy, no python yet.** `cxx_python_rules/lib`
   replaces `swig_rules/lib` (`director_hook.h` for
   `swig_type_mapper_base`; the renamed in-memory serialization functions;
   `resolve_archive_path`, with the temporary `DirChange` kept in the read
   functions as described below; `blitz_mdspan`), the macro renames in
   `geocal_config.h.in`, `GenericObject :
   std::enable_shared_from_this<GenericObject>`. geocal's own files that
   came from samples are diffed against the current samples one by one:
   after taking out names and format, `generic_object.h`,
   `generic_object_map.h`, `printable.h`, `geocal_serialize_support.h` and
   the two `blitz_array_serialize_support` files each differ by 30 to 74
   lines, some geocal's own (`geocal_version`, `UNUSED`) and some the
   skeleton's later work. C++ callers of the renamed functions:
   `boost_pcall.h`, `rsm_grid_test.cc`, `weak_ptr_serialize_support_test.cc`.
   All of this is testable in the window: the C++ tests, the golden
   archives byte for byte, `ecostress_archive_check` (step E5: two
   ECOSTRESS files define `SWIG_MAPPER_NAMESPACE`).
2. **The build:** `ac_nanobind.m4`, `nanobind.am`, the `geocal_cxx` package
   files, and a module `_bindings` with only `GenericObject`, the
   serialization functions and the exceptions, importable from the build
   tree. In `include.am` and `include_nested.am` both.
   `--without-python-bindings`; nothing built with
   `--without-boost-serialization`.
3. **Generate.** The converter over the 222 files, its untouched output
   committed first so the hand work is a diff, then every file compiling
   (`HAND CONVERT` items stubbed), the 9 trampolines, the vectors.
4. **`python/geocal` on `geocal_cxx`** (the rename below; the python
   callers of the renamed functions: `sqlite_shelf.py`,
   `boost_nitf_rsm`, `boost_nitf_glas_gfm`, `boost_spice_kernel_list`,
   `mars_igc_test.py`, `kernel_programs_test.py`), until `import geocal`
   works; then the first `make install` and pytest through
   `compare_pytest.py`, and the list worked down: the hand conversions,
   the `None` audit, pickling and the `multiprocessing.Pool` test, the
   directors, the GIL release for functions that call back into python
   from worker threads (the `ThreadPool` users are `resampler.cc` and
   `misc_array_function.cc`). From here on the full `check_all.sh` runs
   again.
5. **The MSP module**, on rifle (`msp.i`, `msp.cc`; `igc_msp.py`), with the
   skeleton's check for guard variables shared between modules
   (`nm -C <module>.so | grep ' u guard'`).
6. *Done 2026-11-17* (log). **Shelves and pickles:** `cxx_shelve`, the shim with the golden `.db`
   and `.json` shelves (`unit_test_data/golden/python`), the director
   shelves, `rpc_example.pkl`.
7. *Done 2026-11-17* (log; `airmspi_dem` runs on rifle at the end of phase). **The inherited and cleanup items** below (the triage rows, `TypeError`,
   the stack trace through a python subclass, `airmspi_dem`).
8. *Done 2026-11-17* (log; `image_coordinate.pyi` and `SWIG_PYI` go in step 9). **Typing and documentation:** the stubs from `nanobind.stubgen`,
   `python/geocal/__init__.pyi`, the mypy overrides in `pyproject.toml`
   that name `geocal_swig`, the hand-written
   `lib/GeoCalCore/Interface/image_coordinate.pyi` and `SWIG_PYI` (gone),
   `type_test.py` (still exactly its two errors), the `# type:
   ignore[attr-defined]` lines of the `*_extension.py` files, `make mypy`
   clean; `help()` shows the doxygen text.
9. *Done 2026-11-17* (log). **Remove SWIG:** the `.i` files, `bindings/` (677 files), `swig_rules/`,
   the configure parts (`--without-swig` with them) and the three
   `ax_*swig*.m4`, `swig` from the env manifests, the wrapper entries of
   `script/check_all_baseline`, `.clang-format-ignore`, the `bindings/`
   filters of `coverage.sh`, the `_swig_wrap.la` target of the lint rule,
   the READMEs, `CLAUDE.md` (the window section goes; the SWIG section and
   the file naming are rewritten; python ≥ 3.13), `RELEASE_NOTES_2.0.md`.
   The maintainer mode builds are reconfigured without `--without-swig`.
   configure fails if nanobind isn't found (build-gcc14's env lacked it in
   step 4, and the build compiled no bindings without saying so).
10. *Done 2026-11-17* (log). **The clang-tidy checks held back for SWIG**, last, since they change
    signatures the new bindings name.

**End of phase:** the full checks of "How each phase runs" again
(`check_all.sh` over the five builds, `make install`, `make installcheck`),
and:
* `compare_pytest.py` against the baseline with nothing outside the list of
  expected differences, and the names snapshot the same way; each
  difference is in `RELEASE_NOTES_2.0.md`. The 13 xfails are each a pass or
  closed with a reason.
* `make golden-check` with the python golden shelves.
* Coverage, the full run: the C++ tests alone against 90.4%, with python
  against 90.9%. The lines counted change again (the wrappers go, the
  binding files arrive), so say in the log what is counted, as Phase 5 did.
* **The python tests in the sanitizer build**, for the first time (§4: a
  wrong pointer adjustment gave the right answer by luck in a probe);
  `python.am` already has `SANITIZER_PRELOAD`. And the clang 22 build.
* rifle: both builds, the MSP module, the ISIS tests with `--run-manual`,
  each compared with rifle's own baseline.
* A tag (`nanobind-1` in the skeleton), the plan review (§0.12), §11's
  rows, then review pass 2.

**The copy.** Follows the skeleton's S6 and the two review passes that
reworked it. **Copy** the skeleton's current `cxx_python_rules/` (its three
fix plans and E0–E9 are done; and "Before starting" 3),
`config/m4/ac_nanobind.m4` and the python package files, replacing
`swig_rules/`. Drop `swig_rules/include` and the SWIG helpers (list in the
skeleton's S6.6 progress row). Take samples only from generated files (T4).

**Inherited from the finished phases** (added 2026-11-13; each has a test or a
note waiting):
* the triage's Phase 6 rows, `bug_triage_2026-11.md` #59, 66, 67, 69–77
  (#60 and #65 were closed by Phase 4, with `set_rpc_coeff` of #75 and part
  of #73): pickling through SWIG's `_v_` methods,
  `Quaternion_double.from_matrix`, `ImageGroundConnection.initialize`, the
  SWIG API gaps of its §8. Their expected failures and xfails (13 in the
  baseline: the missing operators, two orbits that are abstract in the
  wrapper, `GdalBase.linear_unit_*`, the `AirMspiIgc` pickle) become passing
  tests here, or the row is closed with the reason;
* the stack trace test through a python subclass (Phase 1 item 6);
* the MSP bindings (`bindings/python/msp_swig`), which only rifle builds:
  a second extension module (step 5), and the Phase 6 acceptance run has to
  include a rifle build with MSP;
* `SQLiteShelf` and `shelve_dir` are removed with the rename to `cxx_shelve`
  (maintainer, 2026-11-13), keeping only the read side of the shim for old
  `.json` shelves; the external `.db` file `sba_test.py` reads is converted
  first;
* the SWIG-only warnings go with the wrappers (`-Wsometimes-uninitialized`
  in the director code under clang).

**Rename** (skeleton decision 23, "Notes for geocal" rename row): in geocal's own
files `SWIG_MAPPER_NAMESPACE` → `CXX_PYTHON_RULES_NAMESPACE`,
`SWIG_HAVE_BOOST_SERIALIZATION` → `CXX_PYTHON_RULES_HAVE_BOOST_SERIALIZATION`,
`@swigrules@` → `@cxxpythonrules@`, `pkgpythonswig*` → `pkgpythoncxx*`; the
python package `geocal_swig` → `geocal_cxx`, module `geocal_cxx._bindings`
(decided 2026-11-07; `geocal/__init__.py`, the mypy overrides, imports in
scripts). The skeleton's
perl substitutions are in its rename progress row; longest names first. Remove
the old `geocal_swig/` from `site-packages` before installing (a stale
`__init__.pyi` misleads mypy).

**Pickles and shelves** (corrected by the plan review): SWIG-era pickles break,
because they name the old module (a pickled `ImageCoordinate` refers to
`geocal_swig.image_coordinate` and `_new_from_serialization`). That includes
**`.db` and `.json` shelves of C++ objects**, since `sqlite_shelf.py` stores
`pickle.dumps(value)` (and jsonpickle stores the same reduce data). Only `.xml`
and `.bin` shelves, which are Boost archives, keep loading. The payload inside
the pickle is the same Boost binary blob either way, so a small compatibility
shim can keep old shelves readable: a `find_class` override when
`sqlite_shelf.py` unpickles, or a stub `geocal_swig` package mapping
`<module>._new_from_serialization` and `_new_from_init` onto the new support
module. **Decided (2026-11-07): the shim** (§10), not a conversion script.
Rehearse it in the skeleton first. Its golden shelves are only `.xml` and
`.bin` (Boost archives), and its rename (decision 23) accepted breaking
pickles, so first write `.db`/`.json` shelves of C++ objects from a scratch
build of its last SWIG commit `277b657` (module `skeleton_swig.<module>`),
then add the shim and a test there, then here. Test it with
the Phase 0 step 5 golden `.db`/`.json` shelves. Keep it until the maintainer
decides old shelves no longer need to load. The SWIG-era names
that are data stay: `SwigDirector_` in archives and `geocal_object`.
(`IostreamSwig` and `swig_shelve` are the skeleton's names; geocal's shelve
module is `sqlite_shelf.py`, and its only `IostreamSwigTest` is in an `.i`
file no `.am` builds.) **Updated 2026-11-09 (skeleton E8):** use the skeleton's
names so the three projects match: the shelve module becomes `cxx_shelve`
(geocal's `sqlite_shelf.py`; by then without the sqlite part, Phase 0 step 10),
no `all.py` in the `geocal_cxx` package (`geocal/__init__.py` imports from
`geocal_cxx` directly), no module aliases. Comments that mention SWIG: reword
where it's history, keep where it's a fact about data (`SwigDirector_` names in
archives, the pickle form). The three `ax_*swig*.m4` files can go once geocal no
longer uses SWIG. A header declaring the `init_*` functions of the binding files
(review §4.4), and a test that every `doc("...")` name the bindings look up exists
(review §5.3): geocal's docstrings matter.

**Generate the bindings** with the skeleton's current `i_to_nanobind.py`
(`--namespace GeoCal --header-dir lib/... --prefix geocal_nb --out-dir ...
<all .i>`; it needs work before it runs on geocal's files, "Before
starting" 3). It now writes the hand-written style (member pointers,
`nb::overload_cast`, `"name"_a` with the C++ parameter names, a `docs` helper
per class, lambdas only for director dispatch and conversions). **It adds no
`.none()` at all by default** (corrected by the plan review: `.none()` comes
only with `--allow-none`, which adds it to every `shared_ptr` argument, the
old crash-prone behavior). So the bindings need a **`None` audit**: grep the
`.i` files for `shared_ptr` parameters that default to null (32 of them, for
example `Ref = boost::shared_ptr<Refraction>()` in `orbit.i` and `ipi.i`),
and geocal's python and the downstream repositories for `None` passed to
C++; add `.none()` by hand where C++ accepts null, and a null check in C++
where it doesn't. Count this in the Phase 6 effort. (Under SWIG today `None`
crashes some calls: `ScaleImage(None, 2.0)` segfaults.) After the third fix
plan's T1.4 the generator also flushes stream arguments. Keep the pristine output, then hand-fix
the `HAND CONVERT` items (`%extend`, `%pythoncode`, `%typemap`). In the
skeleton the hand changes were 92 of 2,327 lines in 7 files. Rules for the
hand-written files: `cxx_python_rules/nanobind/README.md` "Writing bindings";
for classes python can subclass, `DirectorNotes.md`.

The design carried over from the skeleton:
* the forked `shared_ptr` caster (`gc_shared_ptr.h`, with a `static_assert`
  on the nanobind version) and the `GenericObject`-rooted type registry, with
  the key per project (F1.4, so geocal and framework can be imported together);
* `GenericObject : std::enable_shared_from_this<GenericObject>`;
* primary bound base only, with secondary-base methods bound directly
  (`isinstance(obj, SecondaryBase)` is `False`);
* trampolines for the 9 directors;
* `nb::new_` + `std::make_shared` constructors for plain `GenericObject`
  classes, **not** for director classes;
* `__reduce__` with the Boost binary blob for pickling, with a
  `multiprocessing.Pool` test (geocal uses it in production);
* the pinned `mdspan` reference implementation as the array type between
  `nb::ndarray` and Blitz (§3.3.1); a non-const `blitz::Array&` parameter
  rejects read-only and converted arrays;
* the `TypeError` translation (cleanup item below);
* docstrings from doxygen through `doxy2nanobind.py`, which writes a
  constant-data table and replaces it only when its contents change (on
  geocal's headers a `std::map` initializer took 3 min 24 s to compile; the
  table takes 0.6 s);
* `.pyi` stubs;
* `test_every_class_registered` (catches a missing `register_type`; check
  that it fails with one removed).

**Things found in the skeleton's S6 that apply here** (its "Notes for geocal"
nanobind row, plus later fixes):
1. Compile the binding files **without `-fvisibility=hidden`**, or director
   serialization breaks when reading archives of the base class.
2. `.none()` only on `shared_ptr` arguments C++ accepts as null, added by hand
   (the `None` audit above); check pointers in C++. A blanket `.none()` let
   python crash the interpreter with `None`.
3. No `nb::new_` for director classes.
4. A director class's binding calls the C++ implementation non-virtually for
   python subclasses, or `super()` runs the override twice. These lambdas
   can't be replaced by a helper template (skeleton review 2, §5.5).
5. A function that runs python callbacks on C++ worker threads (geocal's
   `ThreadPool` users) needs `nb::call_guard<nb::gil_scoped_release>()`, or it
   deadlocks. Under SWIG such a callback segfaulted.
6. nanobind crashes on a null docstring.
7. The python tests against the build tree need `LD_PRELOAD` of
   `.libs/libgeocal.so`, as the skeleton's `python-check-build` does: the
   extension modules are installed programs, so the Phase 0 step 9 rpath fix
   (never-installed programs only) doesn't cover them, and their RPATH would
   find the installed `libgeocal` first.
8. Remove an old `geocal_swig/` install directory before installing.
9. Overrides that take a C++ reference (observer `notify_update`) use
   `CXX_PYTHON_RULES_NB_OVERRIDE_REF`, or the python override gets a copy.
10. **Python 3.13 is the minimum** (`Py_IsFinalizing`); add the configure check
    to geocal's local m4 (not the shared `afids_python.m4`). geocal's default
    env is on python 3.14.7 since 2026-11-14, and `env/gcc14` on 3.13.7.

**Also from the skeleton's review passes**, coming with the copy:
* the in-memory serialization functions are renamed (F4):
  `serialize_write_binary(Obj)` → `serialize_write_binary_string`,
  `serialize_read_binary(Data[, Base_dir])` →
  `serialize_read_binary_generic_string`; the python XML string functions use
  `bytes` (F1.3). Callers (checked 2026-11-16): `boost_pcall.h`,
  `rsm_grid_test.cc` and `weak_ptr_serialize_support_test.cc` in C++;
  `sqlite_shelf.py`, the three programs `boost_pcall` runs
  (`boost_nitf_rsm`, `boost_nitf_glas_gfm`, `boost_spice_kernel_list`),
  `mars_igc_test.py` and `kernel_programs_test.py` in python;
* the per-thread **archive base directory** instead of `chdir` during loads
  (R4.1): move each class that opens a file named in an archive to
  `resolve_archive_path(name)`, class by class (`AirMspiIgc`, the GDAL and
  VICAR raster images, DEMs, anything reading a file in `load()` or in a
  constructor called during a load; `spice_helper.cc` uses `DirChange` too).
  `read_shelve` keeps changing to the shelve's directory until all of them do.
  **This can't be gradual by itself** (plan review): the copied
  `serialize_function.cc` has no `DirChange`, so from the copy on, a direct
  `serialize_read_generic`/`serialize_read<T>` of an archive with relative file
  names breaks for every class not yet converted. Keep a temporary `DirChange`
  in geocal's copy of the read functions until the last class uses
  `resolve_archive_path` (as the skeleton's "option 2" did for `read_shelve`),
  or convert all of them in the same step as the copy. Also list the
  process-wide python `chdir`s (`local_target.py`, `vicar_interface.py`,
  `tempdir.py`) in the thread-safety notes;
* the python stream adapters let python errors out (T1), module statics set at
  import (T7.3), concepts on `serialize_read<T>` and `GenericObjectMap::get<T>`
  (T7.1; first grep geocal for uses with a type outside the `GenericObject`
  hierarchy);
* `from geocal import *` must still give the C++ classes. geocal has no
  `__all__`, so it does today; add a test (T5 found the skeleton's broken).

**Python API changes** for `RELEASE_NOTES_2.0.md`: start from the skeleton
plan's list (§10, "Python API changes (done in S6...)"): one extension module,
no `.this`, object identity kept across bases, `isinstance` with a secondary
base `False`, a `weak_ptr` to a python-only director object expires at once,
`Array_double_N` classes gone, SWIG pickles unreadable, exceptions
(`TypeError`, `cpp_exception`, `cpp_source`), keyword names now the C++
parameter names.

With SWIG gone, the remaining SWIG limits on headers go away (§4, §7.2), and
the clang-tidy checks deferred in Phase 1 item 5 can be
taken: `modernize-avoid-c-arrays` (280 findings on 2026-11-11),
`performance-unnecessary-value-param` and `modernize-pass-by-value`. CMake is not needed for geocal: the skeleton's CMake reference build
is for framework.

**Cleanup items for this phase.** These were deferred until the new
bindings exist:

* **C++ type check failures should reach Python as `TypeError`** (deferred
  2026-10-25). On `develop_2_0`, the Python code now raises `TypeError`
  instead of `RuntimeError` when an argument has the wrong type (see
  `RELEASE_NOTES_2.0.md`). The C++ code can't do the same yet, because SWIG
  (`swig_rules/include/swig_exception.i`) turns every `std::exception` into
  `RuntimeError`.
  * *Known case:* `IgcMspImp::ground_coordinate_dem`
    (`lib/Msp/igc_msp.cc`, about line 294) throws `Exception` when the `Dem`
    isn't a `SimpleDem`. The Python `IgcMsp.ground_coordinate_dem`
    (`python/geocal/igc_msp.py`) makes the same check, and now raises
    `TypeError`.
  * *Why it waits:* don't add this to the SWIG rules. The Python bindings
    may be broken from Phase 5 until Phase 6, and the SWIG rules go away with
    nanobind. Do it once the nanobind bindings can turn a C++ exception into a
    Python `TypeError`.
  * *The skeleton has done this* (S6): `Skeleton::TypeError` in
    `skeleton_exception.h`, translated to python `TypeError` by
    `register_exceptions` in `cxx_python_rules_nb.h` (a python override
    returning the wrong type gives `TypeError` too). The class itself comes in
    Phase 1 item 6.
  * *Steps:*
    1. Add a GeoCal exception type for wrong-type arguments, for example
       `TypeError : Exception` in `geocal_exception.h`. It must be a GeoCal
       type, not nanobind's `nb::type_error`, because `libgeocal` stays free
       of nanobind and Python (§4). (Phase 1 item 6.)
    2. Register an exception translator in the binding module that maps it
       to Python `TypeError` (comes with the copied `cxx_python_rules_nb.h`).
    3. Throw the new type from `IgcMspImp::ground_coordinate_dem`.
    4. Change the Python `IgcMsp` code to match. If the C++ error now reaches
       Python as `TypeError`, the Python check duplicates it and can be
       removed. Add a test (it needs an MSP build).
    5. Look for other C++ type checks (typically a failed `dynamic_cast`
       followed by `throw Exception`) that should use the new type, and add
       the change to `RELEASE_NOTES_2.0.md`.

### Phase 7: two parts (reshaped 2026-11-17)

Was a flat list of nine "optional / later" items. Reshaped on 2026-11-17 (maintainer; proposal written by a second
session, merged here): three items can be planned now, one is a measurement, and the rest wait for something
outside this repository or for a later phase. pocketfft is no longer just optional, since Phases 8 and 9 both lean
on it. Counts below are from `grep` over `lib/` at `0533d810` (2026-11-17); redo them when starting.

### Phase 7a: scheduled (after review pass 2, before Phase 8)

Steps 7a.1 to 7a.4, in that order. After Phase 10's cheap steps and their fix batch (§0.12). Counts
remeasured at `f5aa9bdf` (§0.12) where they changed.

#### 7a.1 GDAL call-site RAII (§3.7)

***Done 2026-11-20*** (log, "Phase 7a.1"; ECOSTRESS `geocal_2.0` `35c1cf1`).

Small, C++ only, independent of everything else, so it goes first (and could be done at any time).

* 11 sites in 5 files (remeasured 2026-11-19; this said 12, but the list below has always had 11). The five `GDALClose` calls in `CartLab/cart_lab_multifile.cc` (lines 48 to 82) are the
  ones where an exception between open and close leaks a dataset: `GDALDatasetUniquePtr`.
* The `CPLFree` sites are WKT and similar buffers: `ogr_coordinate.cc` (437, 498, 511), `geocal_gdal.cc` (241),
  `gdal_raster_image.cc` (505, the GCP list), `gdal_raster_image_test.cc` (680). Use the `std::string` export
  functions where GDAL 3.11 has one, a `unique_ptr` with a `CPLFree` deleter otherwise.
* Before starting, widen the search past these names (`OGRFeature::DestroyFeature`, `OSRRelease`, `delete` of an
  `OGRSpatialReference` or coordinate transformation, `GDALOpen` results held in raw members). `GDALOpen`
  is in `gdal_multi_band.cc`, `gdal_raster_image.cc`, `geocal_gdal.{h,cc}` and `cart_lab_multifile.cc` (2026-11-19).
* **Done when:** no `GDALClose`/`CPLFree` outside a deleter; `check_all.sh`; the sanitizer build (it has leak
  checking) shows no new report. About half a day.

#### 7a.2 FFTW → pocketfft (§3.5)

***Done 2026-11-20*** (log, "Phase 7a.2"). Left: the rifle run (with 7a.3's), and the downstream
repositories on rifle for the `Fftw2d*` names.

Promoted from optional, because:

* **Phase 8** lists pocketfft among the prerequisites to check, and `PhaseCorrelationMatcher::match` still makes
  and destroys three FFTW plans per call (`phase_correlation_matcher.cc:231-268`); FFTW's planner is not thread
  safe.
* **Phase 9** ships FFTW (GPL v2 or later) inside the wheel and defers "what redistributing it outside JPL
  needs". With pocketfft (BSD-3) that part of the question goes away. GDAL's chain still has LGPL and other terms,
  so it doesn't settle the whole of it.

Scope: `GeoCalCore/Support/geocal_fftw.{h,cc}`, `geocal_fftw_nb.cc`, `geocal_fftw_test.cc`,
`GeoCalCore/Implementation/phase_correlation_matcher.cc`, `geocal_nb_init.cc`; 28 `HAVE_FFTW` lines (23 before Phase 6's fixes) in `lib/` and
`python/`; the configure probe; `fftw` in the env manifests; `geocal.pc`.

Steps:
1. Vendor `pocketfft_hdronly.hpp` (one header, with its license) and note the version.
2. `PhaseCorrelationMatcher` on pocketfft: the four `fftw_malloc` buffers become ordinary aligned storage, the
   three plan/execute/destroy groups become `pocketfft::c2c` calls.
3. The `Fftw2dForward`/`Fftw2dBackward` classes on pocketfft (`r2c`/`c2r`), **renamed** (maintainer, 2026-11-17: the names
   may change), for example `Fft2dForward`/`Fft2dBackward` in `geocal_fft.{h,cc}`, with a release note. Nothing in
   `python/geocal` or `python/bin` uses them, only five test files (`swig_smoke_table.py`,
   `swig_algorithms_methods_test.py`, `binding_triage_test.py`, `review_pass2_test.py`,
   `review_pass2_rereview_test.py`) and `script/bug_hunt/known_bugs.tsv`. Neither ECOSTRESS's `lib/` nor
   framework uses them (frenchpeas checkouts, 2026-11-19); check the other downstream repositories on rifle.
   **Keep the re-review's checks** (2026-11-19): sizes of at least 1 (`Fftw2dForward(0, 4)` raises), and
   `data_in`/`data_out` setters that refuse another shape (`buffer_property`); `fftw_buffer`'s null check goes
   with FFTW. Step 7 of Phase 6 made the arrays they return keep the object alive because the object
   owned `fftw_malloc` memory; that stays correct either way.
4. Remove `HAVE_FFTW`, the probe and the dependency. `PhaseCorrelationMatcher` no longer throws in a build
   without FFTW, so its tests lose their skip.
5. The test §3.5 asks for: the matcher run in parallel with `ThreadPool` against the serial results.

To check when starting:
* **Results.** FFTW and pocketfft agree to rounding, not bit for bit. Check the matcher's tests, the golden
  data and `tie_point_collect` results for tolerances that assume FFTW's exact output, and say in the log what
  changed.
* **Speed.** Time `match` on the usual window sizes before and after (the per call planning goes away, the
  transform itself may be slower on power of two sizes).
* **Normalization.** pocketfft takes a scale factor; FFTW's transforms are unnormalized. Keep the present
  convention.

**Done when:** no `fftw` in the tree or the env; `check_all.sh` over the five builds and `make installcheck`;
the parallel test passes in the sanitizer build; `RELEASE_NOTES_2.0.md` (FFTW no longer a dependency); Phase 8's
prerequisite list and Phase 9's FFTW lines updated; rifle run. About 2 days.

#### 7a.3 `RasterImage::read_ptr` → an `mdspan` virtual (`read_into`)

***Done 2026-11-20*** (log, "Phase 7a.3"; ECOSTRESS `722edbd`, row E6). Left: the rifle run (AirMSPI has no
`read_ptr` override; `lib/Mspi` was searched).

Its stated prerequisite is met: `mdspan` is in the tree since Phase 6 step 1 (`cxx_python_rules/lib/blitz_mdspan.h`,
`cxx_python_rules_mdspan.h`). The worked pattern is the skeleton's `lib/raster_sample.{h,cc}` (S7.2): the
`layout_stride` virtual, `read_ptr`/`write_ptr` kept as non-virtual wrappers so callers move over gradually, the
contiguity check and temporary for the C library backends (VICAR, GDAL), `read_with_pad` through `submdspan`,
`CalcRaster`'s writable `self.data`.

* Scope: `read_ptr`/`write_ptr` appear in 30 files of `lib/`; 10 non-test `.cc` files call them. Remeasured
  2026-11-19: 13 overrides in 11 headers besides `raster_image.h`'s own 3 declarations (`TiledFile` not
  counted). `MemoryRasterImageFloat` got size checks in the re-review; keep them in `read_into`.
* **Order:** after Phase 6 step 10, whose clang-tidy checks change the same signatures.
* **`TiledFile` is not part of this step** (decided 2026-11-17). It has its own `read_ptr`/`write_ptr`
  virtuals (`tiled_file.h:452`, `:478`), a different interface: `D` dimensional, `(Min_index, Max_index, T*)`,
  with three subclasses (`Gdal<T>`, `VicarTiledFile<T>`, `AirMspiL1b1File`, the last only built on rifle) and one
  bridge from `RasterImage`, `RasterImageTiledFile::read_ptr`. Why it stays:
  * A strided destination gains nothing below that bridge. The backends are GDAL, VICAR and HDF reads into a
    contiguous buffer, so the contiguity check and temporary are needed once, and `RasterImageTiledFile::read_into`
    is the place for it; it then calls `TiledFile::read_ptr` as now.
  * It doesn't prepare Phase 8. `TiledFile::read_ptr` goes straight to `read_tile` and doesn't use the tile cache
    (`cpp_threading_evaluation.md` §3.7); Phase 8 changes `swap()` and the tiles, not this path.
  * Converting it means a rank `D` `mdspan` template and a rifle only subclass, for tidiness.
  Phase 8 edits `tiled_file.h` anyway and can take it then if the cache work wants one buffer type; otherwise it
  stays as it is.
* Downstream: **one ECOSTRESS override** (checked 2026-11-19): `EcostressMemoryRasterImageFloat::read_ptr`
  (`ecostress_memory_raster_image_float.h:46`), one of the 21 sources `ecostress_archive_check` compiles. So
  7a.3 changes ECOSTRESS's `geocal_2.0` in the same session (a row E6 in "The ECOSTRESS C++ library").
* Phase 10 F0's finding 2 (`RasterImageTileIterator`, `raster_image.h:531`) is in the same header; fix it first
  (§0.12 decision B).
* **Done when:** the virtual is `read_into`; every override in geocal converted; the wrappers remain;
  `check_all.sh`, `make installcheck`, golden archives unchanged; a timing of a tile read before and after;
  release note for C++ subclass authors. About 3 to 4 days.

#### 7a.4 Hardening flags: the measurement

The plan says to measure release-mode `-D_GLIBCXX_ASSERTIONS` on the hot loops first. Make that the step:

* What is already on: conda's activation adds `-D_FORTIFY_SOURCE=2` (`ac_enable_debug.m4`, `ac_blitz.m4` comments),
  and `--enable-debug` adds `_GLIBCXX_ASSERTIONS`. So the question is release builds only: `_GLIBCXX_ASSERTIONS`,
  `_FORTIFY_SOURCE=3`, `-fstack-protector-strong`, or gcc's `-fhardened`.
* Measure: the resampler timings of `resampler_threading_plan.md`, `geocal_test_all` wall time, one tie point
  collection, with and without each flag.
* **To decide (maintainer), from the numbers:** which flags, and the slowdown that is acceptable (suggested: adopt
  what costs under 2%).
* **Done when:** the numbers are in the log and the decision in §10. About half a day.

***Done 2026-11-20*** (log, "Phase 7a.4"): `_GLIBCXX_ASSERTIONS` costs nothing measurable (within ±1%),
`-fhardened` about 1–1.5%. `_FORTIFY_SOURCE=3` was not built: the conda sysroot is glibc 2.28 and level 3 needs
2.34, so it is level 2 there; `-fstack-protector-strong` is already in the env's flags. Decided (maintainer,
2026-11-20; §10 open item 19): `_GLIBCXX_ASSERTIONS` in every build (`config/m4_local/geocal_checks.m4`,
`GEOCAL_ASSERT_CPPFLAGS`), no `-fhardened`. Left: the rifle run.

### Phase 7b: not scheduled, each item with its gate

| Item | Gate |
|---|---|
| ~~Deducing `this` for `Printable<T>` (C++23)~~ **Reviewed 2026-11-30 (maintainer's question; a Fable review and the plan's session agree): not the mechanism, and not worth a sweep of its own.** Deducing `this` deduces the static type, so `print` stays virtual and it adds nothing. The real question is template or not, and nothing needs the template: the type registry keys on `typeid` of the concrete class through the polymorphic `GenericObject`, `Printable` is in no `serialize()` or export key (archives unchanged), and the stub generator never names it. If it is ever done, **fold printing into `GenericObject`** (a virtual `print` with a default, `print_to_string`, `desc`, one `operator<<(std::ostream&, const GenericObject&)`), not a separate non-template `Printable`, which would need to be a second virtual base. The only cost of the template today was the three classes with two `Printable` bases; fixed locally the same day (`using` declarations and an `operator<<` in `IgcMapProjected`, `IgcMapProjectedMultiBand`, `RsmAdjustableParameterB`, `RsmIndirectCovarianceB`; their `printable_via` calls are gone) | Only bundled with another edit of the whole hierarchy, skeleton first: about 190 headers across geocal, ECOSTRESS, EMIT and framework (framework still has the older `print_parent` form). The skeleton's notes (`implementation_plan.md` "Later: deducing this", `code_review_2026-11-09_fresh_look.md` §6) updated to match 2026-11-30 (skeleton `a5458dd`). |
| Reflection-generated `serialize()` bodies (C++26), for classes that write their members in declaration order with no versions or split (skeleton `reflection_serialize_probe.cc`; Phase 1 item 11 prepares it) | gcc 16 as the minimum compiler. **The minimum stays gcc 14** (decided 2026-11-17), so this waits until the maintainer raises it. |
| Reassess `std::mdspan` in place of the pinned reference implementation | The same: waits for a gcc 16 minimum. |
| Free-threaded python (the skeleton's `cxx_python_rules/README.md` "Threads" section lists what is left) | Phase 8 (thread safety), and the skeleton's D9. |
| ~~HighFive~~ | **Closed as not planned** (decided 2026-11-17). The HDF5 C++ API is used in two files (`hdf_file.{h,cc}`), which work; HighFive would be a new dependency for no change in behavior. Reopen only if HDF5 drops its C++ API or `hdf_file` needs a rewrite for another reason. |
| ~~CI on the JPL runner~~ | Already struck out (CI is a local script). |

(`std::stacktrace` moved to Phase 1 item 6, 2026-11-09.)

### Phase 8: C++ multithreading (added 2026-11-09)
**Detailed plan (2026-11-22): `claude_notes/phase8_threading_plan.md`**, from two independent redos of the
search below (`phase8_search_8a.md`, `phase8_search_a6.md`). Steps 8.1–8.10.
A separate step after Phase 7a and review pass 2 with its re-review. Phase 10's later steps (which took over
review pass 3) come after Phase 9, over the code as it is then (§0.12 decision A).
It touches much of the same code as the earlier phases (`shared_ptr`,
bindings, serialization, `DirChange`, FFTW), so the detailed plan is
deliberately deferred until then, rather than chasing those changes while
they happen. The evaluation, `claude_notes/cpp_threading_evaluation.md`,
has the scope (about 4–5 weeks of infrastructure, then 1–3 days per
algorithm) and the approach agreed so far:
* Thread safety is **opt-in, by exact class** (a subclass doesn't inherit
  a parent's marking, so downstream and python director subclasses are never
  assumed safe), with three levels (not thread safe / copyable / thread
  safe), combined over composite objects (evaluation §3.6).
* The internal tile caches (`TiledFile`, `RasterMultifile`, `CalcRaster`)
  get a shared tile store plus a small per thread front of pointers into
  it: no lock on the per pixel path, and each tile is loaded once even when
  the threads work in the same area. This makes DEMs, datums and read only images shareable (§3.7–3.8).
* Process wide state (statics, SPICE behind one lock) and the lazy caches on
  the orbit/camera/map path are fixed first (§3.1–3.3).

When starting it: redo the evaluation's search for `mutable` members,
statics and library calls against the code as it is then, and check which of
its prerequisites earlier phases already handled (the "Thread safety:"
comments from Phase 1 item 10, per thread archive base directory instead of
`DirChange`, pocketfft (done 2026-11-20, Phase 7a.2: several `PhaseCorrelationMatcher`s and `Fft2d*` objects
can run in threads at once, tested; one matcher is still for one thread, `correlation_last_match`), the Boost.Geometry R-tree (done in Phase 2:
`LocationToFile`'s const functions can run from several threads), a
sanitizer build that can do TSan). Until then, avoid adding new non-const statics or unlocked
`mutable` caches, so the list doesn't grow. `TiledFile::read_ptr`/`write_ptr` were left as they are by
Phase 7a.3 (maintainer, 2026-11-17); take them here if the tile cache work wants one buffer type.

### Phase 9: A wheel beside the conda package (added 2026-11-17)
Asked for by the maintainer on 2026-11-17, from the packaging work done for framework that day (its
`claude_notes/pip_package_assessment_2026-11-16.md` §8 to §10 and its plan §16.5). Written by framework's
session from a read of the installed `build-pixi` (gcc 16.2, python 3.14, the nanobind module); nothing was
built. **To be reviewed against the tree before it starts**, like every phase.

**What it is.** A second way to deliver geocal, for people who want it in an ordinary python environment
(`pip install` of one file, no conda): a self-contained wheel with `libgeocal.so` and every third-party
library copied in. **The conda packages stay the primary delivery** and nothing about them changes. The
wheel is a target of its own, `make wheel`, beside `make install`. It comes after Phase 8, before Phase 10's
later steps (§0.12 decision A), and it needs nothing from Phase 7 or 8.

**Decided (maintainer, 2026-11-17):**
* Inside JPL at first. What redistributing it outside JPL needs is worked out later. FFTW (GPL v2 or
  later) is no longer part of that question: Phase 7a.2 (done 2026-11-20) replaced it with pocketfft
  (BSD-3, vendored), so `libgeocal` doesn't link it. GDAL's chain still has LGPL and other terms.
* Built **without carto** (below).

**Steps.**
1. **A build for the wheel.** Its own build directory, configured without carto (and without MSP and
   ISIS, which can't be shipped). Without carto there is no OpenBLAS, GSL or `libgfortran` in the wheel:
   `libcarto` is the only library that brings them in (measured: 15 MB of the download, 47 MB
   installed). What is lost, checked 2026-11-17: `EciTodBurl::ci_to_cf` (throws "Need to compile with
   carto library"; `eci_tod_burl_test.cc` with it; the class and the `HdfOrbit<EciTodBurl, ...>` binding are
   still built, under `HAVE_HDF5`, so they are there and throw) and the
   `picmtch5` program, which is a VICAR program and would not run from a wheel anyway
   (`tie_point_collect_picmtch.py` is its only user in `python/geocal`). No other code uses carto.
   Confirm with a `--without-carto` build (`AC_HANDLE_WITH_ARG` in `ac_carto.m4`) that all tests pass or skip.
2. **`make wheel`**: a rule and a script, no change of build system. `pip wheel` of `python/` gives the
   pure python `geocal` wheel; the script adds `geocal_cxx/` (the module, its `.pyi` and `py.typed`)
   and the `python/bin` scripts, and marks it as a platform wheel (one per python version, unless
   nanobind's stable ABI is switched on for this build; decide then).
3. **Repair.** `auditwheel repair` copies `libgeocal.so` and its closure in (88 libraries with carto;
   GDAL's chain is most of them) and sets the RPATHs. `libstdc++`: a gcc 16 build asks for
   `GLIBCXX_3.4.36` (`std::format`), which no distribution has yet, so either the copied `libstdc++`
   is renamed (framework's script; the same file should serve both), or **the wheel is built with the
   gcc 14 configuration**, whose `libgeocal.so` asks for no more than `GLIBCXX_3.4.31` and
   `CXXABI_1.3.15`: that fits `manylinux_2_39` (RHEL 10, Ubuntu 24.04, Debian 13) with the system's
   `libstdc++` and no rename. Choose by the oldest system the users have; RHEL 8 or 9 means the rename.
   Check the gcc 14 environment's other libraries the same way first (only `libgeocal.so` was read).
4. **GDAL and PROJ data.** `share/proj` (11 MB, `proj.db`) and `share/gdal` (4 MB) go inside the
   package, and `geocal_cxx` points GDAL and PROJ at them when it is imported, unless `GDAL_DATA` or
   `PROJ_DATA` is already set. rasterio and pyogrio do this; copy how.
5. **GDAL plugins.** They are loaded at run time, so `auditwheel` doesn't find them. Put the VICAR
   plugin (`gdal_vicar.so`) and the chosen ones of conda's split drivers (HDF5, netCDF, JP2OpenJPEG,
   HDF4: a few MB together) in the package with their own libraries, and set `GDAL_DRIVER_PATH` at
   import. Decide the driver list from what geocal's tests and users read.
6. **Python dependencies that pip can satisfy.** `scikit-umfpack` is a required dependency in
   `python/pyproject.toml` and may have no binary wheel on PyPI (`lm_optimize.py` is the user): make it
   optional or check. `pynitf` has to be installable by pip from somewhere inside JPL. The `osgeo`
   bindings are imported in five modules, inside functions (`shape_file.py`, `misc.py`,
   `air_mspi_igc.py`, `image_ground_connection.py`, `raster_image_extension.py`): in a pip environment
   they are missing or belong to another GDAL, so those functions must fail with a clear message, and
   no `osgeo` object may be passed to `geocal_cxx`.
7. **A test in a bare container** (`python:3.14-slim` or the oldest target system; no conda, no
   compiler): install the wheel and pip's numpy, scipy and h5py, run the python tests that need no
   JPL data, with numpy and h5py imported before and after geocal. Add it to `script/check_all.sh` as
   an optional step (it needs docker). Break it once on purpose.
8. `README.md`: what the wheel is for and what it does not have (below).

**What the wheel does not have, by design:** the C++ headers and `geocal.pc` (a project that compiles
against geocal, such as ECOSTRESS, uses the conda package); MSP and ISIS; AFIDS and VICAR programs and
anything in `python/bin` that runs them; `EciTodBurl` and `picmtch5` (carto); the `osgeo` bindings. SPICE
kernels, AFIDS data and elevation data stay outside and are named by environment variables as now
(`SPICEDATA`, `AFIDS_VDEV_DATA`, `ELEV_ROOT`); CSPICE itself is linked into `libgeocal.so`.

**Size** (measured 2026-11-17 on the installed gcc 16 build; `strip --strip-unneeded`, `gzip -6`; MB):

| Part | Installed | In the wheel |
|---|---|---|
| GDAL and its chain (GDAL 36, ICU data 33, spatialite, PROJ, GEOS, xerces, JPEG XL, curl, crypto, ...) | about 120 | about 50 |
| `libgeocal.so` | 23 | 7 |
| `geocal_cxx/_bindings.so` | 12.5 | 4 |
| HDF5, VICAR RTL, Boost and the small libraries (FFTW was here until Phase 7a.2) | about 20 | about 7 |
| PROJ and GDAL data, plugins, python files | about 28 | about 6 |
| `libstdc++`, if copied | 3 | 1 |
| **Without carto** | **about 205** | **about 75** |
| OpenBLAS, GSL, `libgfortran` (only with carto) | 47 | 15 |

conda-forge's GDAL is the full one. A GDAL built only for the wheel (no xerces and ICU, no spatialite,
JPEG XL or curl), as rasterio keeps for its wheels, would bring the wheel to 45 to 50 MB. Not planned:
it is a build to maintain, and the size matters little inside JPL.

**Not in this phase:** a wheel outside JPL (LGPL and other terms in GDAL's chain; FFTW is gone since
Phase 7a.2); macOS; PyPI; the C++ side for downstream projects.

**Done when:** `make wheel` gives one file; the container test passes; a `--without-carto` build passes
`script/check_all.sh`; the conda package build is unchanged.

**Status (2026-11-27): done** (one session, while rifle ran the Phase 8 close).
* Decided (maintainer, 2026-11-27): the wheel runs on RHEL 8 and 9 too, so it is built from the default gcc 16
  environment with its own renamed `libstdc++` (manylinux_2_28; the closure needs glibc 2.27 at most).
* Step 1: `--without-carto` builds and passes (`8634a11f2`, `00d886053`): two tests included carto's `rpc.h`; the
  serialize tests' `HdfOrbit<EciTodBurl>` entry and the python `require_carto` marker. check_all baseline
  `build-nocarto`, 0 warnings.
* Steps 2 to 5 (`85895a074`, `a1f229afd`, `97588aae4`, `2c069578e`): `make wheel` runs `script/make_wheel.py` (pip's
  pure wheel, plus `geocal_cxx` and the programs as `#!python`, full file modes) and `script/repair_wheel.py` (the
  closure copied in with hashed names, `libstdc++`/`libgcc_s`/`libgomp` included; `patchelf` NEEDED/RPATH;
  `STB_GNU_UNIQUE` -> `STB_GLOBAL`, see 11.1; GDAL/PROJ data and the vicar, HDF5, netCDF, JP2OpenJPEG, HDF4
  plugins, with `_wheel_env.py` setting `GDAL_DATA`, `PROJ_DATA`, `GDAL_DRIVER_PATH`; the glibc check; retag).
  `auditwheel repair` can't be used (it refuses a gcc 16 build for every manylinux tag). 74 MB. env/linux has
  auditwheel and patchelf.
* Step 6 (`08ad59d83`, `ee22d05c0`, `04ae216bc`): `scikit-umfpack` an optional extra (no PyPI wheel for 3.14);
  `tabulate`, `jsonpickle` declared; `seaborn` and `osgeo` not needed by `import geocal`; `import geocal` no longer
  needs `AFIDS_VDEV_DATA` or `SPICEDATA` (binding default values made at import, a bug for everyone); tests skip
  without osgeo, pynitf, seaborn.
* Step 7: `script/wheel_container_test.sh` (podman/docker, quay.io/pypa/manylinux_2_28_x86_64 = AlmaLinux 8): 1958
  passed, 472 skipped, 0 failed, with matplotlib, scipy, h5py, numpy imported before geocal. `check_all.sh --wheel`.
  Broken on purpose: the unrepaired wheel fails (`libgeocal.so.0` not found); without the GNU_UNIQUE change,
  matplotlib first segfaults.
* Step 8: README.md "The wheel". The conda package build is unchanged (it installs the python package with
  `--no-deps`).
* Added after the phase (maintainer, 2026-11-27): python's stable ABI (`a3e760c08`). `--with-python-stable-abi`
  against `env/abi3` (python 3.13 headers) gives one `cp313-abi3` wheel; the container test passes with python
  3.13 and 3.14 (1958 passed each).
* Not done, as the phase says: outside JPL, macOS, PyPI; `pynitf` from a JPL index; the C++ side.

### Phase 10: Find the remaining bugs (added 2026-11-19)
Asked for by the maintainer on 2026-11-19, after three reviews in a row each found bugs the one before had
missed. Written by the Fable session (geocal-repo-a6). **The detail is in `bug_finding_plan.md`**; this is the
summary. **F0 done 2026-11-19** (`9ced4103`: `script/bug_hunt/`, the factory, `known_bugs.tsv` with 79 fixed
bugs, the risk map; six findings, `bug_hunt_findings.md`). **The cheap steps (F0, F1, F2, F6, F10.1) done 2026-11-19**: 20 findings, 2 of them regressions.
Their fix plan is `bug_hunt_fix_plan_1.md` (§0.12 decision B); then Phase 7a.

**The aim is to find bugs, not to fix them.** The phase changes no library code. It ends with a list of
confirmed findings (`bug_hunt_findings.md`) and a proposed fix plan; the fixes and the backport batch are
separate work after it, as after a review pass.

**Why it isn't another review.** Nearly every bug the tools found so far is a crash on *invalid* input (the
degenerate argument probes can only see a crash or a sanitizer report). The worst recent ones were wrong data
on *valid* input with no error (`write` truncating a `float32` array, `RasterImageMultiBand.write`), and those
were found by chance. So the main new work is checks that know the right answer without a person writing it
per case (F4, F5), and a script for what nobody looks at (F6).

**It takes over review pass 3** ("Review passes" item 3), with the items the earlier reviews deferred to it
(agreed with the plan's session, 2026-11-19): steps F9 and F11.

Rules (its §3): confirm each finding with a small program; classify it (effect, valid or invalid input, reach,
old or regression); old bugs count; **test each new method on bugs that are already fixed** (undo a fix in a
scratch worktree and see that the method reports it, §0.3 item 4); after each finding search for its siblings;
record time and findings per step.

| Step | What | Finds what earlier work could not |
|---|---|---|
| F0 | Setup: the findings list; the table of bugs already fixed (about 100), for testing the methods; a risk map per file (uncovered lines, change since `swig-final`, earlier findings); the instance factory extended to realistic objects that 1.28 can build too | — |
| F1 | The existing tests under harder conditions: the python tests in the `BZ_DEBUG` build; valgrind; floating point traps; more sanitizer checks (implicit conversion); leak checking; random order and each suite twice; decimal-comma locale, another time zone, paths with spaces, `python -X dev -W error`; results compared across gcc, clang, `-O0` | Out of range Blitz indexes inside an allocation; uninitialized values; silent NaN; hidden state; locale and path assumptions |
| F2 | Static analysis not yet run: the clang static analyzer, gcc `-fanalyzer`, conversion and sign warnings read for known bug patterns, cppcheck, CodeQL; for python `ruff --select ALL` as a report, pyright, `mypy --strict`, vulture | Path-dependent null and use-after-move; truncating conversions |
| F3 | Pattern sweeps, every hit read: the patterns of bugs already found (array shape checks, `catch (...)`, bounds checks, `int` size products, caches, C API return values, number formatting), the fixing session's list of suspected siblings, and classic ones not yet looked for (members missing from `serialize` or from a copy; setters without `notify_update`; float to `int` pixel conversions; `<` against `<=` at range ends; 0 against 1 based; units; `isinstance` on a virtual C++ base, always `False` in 2.0; `except` clauses against the exception types 2.0 changed) | The siblings of each known bug, everywhere and not only where a probe reached |
| F4 | Conformance tests: the properties of each interface (`Camera`, `Orbit`, `TimeTable`, `Dem`, `RasterImage`, coordinates and `MapInfo`, `ImageGroundConnection`, parameter nesting, `Time`, `AutoDerivative`, serialization) written once and run over **every** concrete class with generated valid input: round trips, derivative against finite difference, edges, tile independence, independent references (SPICE, PROJ, MSP) | Wrong numbers; a sibling class that treats an edge differently |
| F5 | Oracles over all 357 classes, no per-class code: 2.0 against 1.28 on the same valid calls; **an object against its serialized copy** after any sequence of setters (finds stale caches and members that aren't saved); scalar against array forms; the same call twice and in another order; in another process | Regressions in results; stale caches; state that isn't saved or doesn't travel |
| F6 | Header, binding and 1.28 API compared by script: public C++ overloads not bound, default values that differ from the header, argument names that differ from 1.28, copy against reference returns | `RasterImageMultiBand.write`'s class of bug |
| F7 | Files and strings from outside: damaged copies of every test file and libFuzzer harnesses for the string parsers, in the sanitizer build; images over 2³¹ pixels | Parsers have only read correct files |
| F8 | The python layer: every program in `python/bin` run under 2.0 and 1.28; usage text against code; uncovered python read; the python diff since `swig-final`; downstream python checked with mypy against the 2.0 stub, and downstream tests run where they can | Programs no test runs; API changes downstream will hit |
| F9 | Errors from the system and the environment (review pass 3): system calls made to fail under the existing tests (`strace` fault injection); each environment variable unset, empty, wrong; the minimum versions build with the python tests; each `--without-...` build; a `make dist` build; copied files against their originals; resource exhaustion; the deferred items (pass 2 §3.16, the star import's `np`/`scipy`/`matplotlib`) | Failure paths, which the tests don't run |
| F10 | Do the tests check anything: every expected number, tolerance or assertion changed since `swig-final` (231 test files changed) read for its reason; tests without an assertion; tests that run on neither machine; loose tolerances; mutation testing on the 20 riskiest files | A regression accepted as an expected change; code no test pins down |
| F11 | Reading, aimed by the steps before: the riskiest files (about 40) each by two sessions that didn't write or review them; all overrides of a virtual function side by side; comments against code; old `TODO`s, triage rows and issues | What only a reader sees; two readers give an overlap |
| F12 | rifle: real pipelines under 1.28 and 2.0 with outputs compared; RSM and RPC against MSP; real NITF files | Differences that only show at full size |
| F13 | The list without duplicates, the sibling searches, an **estimate of how many are left** (findings per step, and the overlap between independent methods), the proposed fix plan and backport batch, and which tools to keep as regular checks | — |
| F14 | Problems that come from third party libraries (added 2026-11-27, after the VRT/VICAR problem; `third_party_testing_plan.md`): generated formula valued test data (tiers A, B) and real data on rifle (tier C); an old env against new env characterization at every env update; two route and repeated reads; a thread count watch in every test run; sanitizer builds of the VICAR RTL, the plugin, GDAL, CSPICE and HDF5; a changelog review at each update. Its procedure (sections 4 and 7) is followed at every later env update (maintainer, 2026-11-27) | A dependency's new default (threading, resampling, drivers) or silent numeric change that no geocal code change caused |

**Order:** F0, F1; F6, F2; F5, F4; F3, F8, F10; F7, F9; F11; F12; F13. Cheap machine runs first, reading
last so the earlier results aim it.

**Effort:** roughly six to nine weeks of session time, much of it machine time. F0, F1, F2, F6 and the
expected-value audit of F10 are about two weeks together and show whether the rest is worth doing in full.

**Decided (maintainer, 2026-11-19; its §7):** (1) the cheap steps, F0, F1, F2, F6 and the expected-value audit
of F10, run soon, before Phase 7a, and the rest at the end as numbered, with the cheap steps rerun then;
(2) `hypothesis` and `pytest-randomly` go into the pixi env (`make update-env`, on rifle too), cppcheck,
pyright, CodeQL and `mutmut` into a separate tool env; (3) the scripts live in `script/bug_hunt/`, and the
review probes move there; (4) the phase takes over review pass 3; (5) invalid input that 1.28 also crashes on
is recorded, not chased; (6) the work is done by sessions that didn't write the code under test.

**Done when** every step has been run or dropped by the maintainer with a reason, each finding is confirmed
and classified, and the fix plan is written. Finding few bugs is not a condition.

### The ECOSTRESS C++ library (added 2026-11-14)
**In scope (maintainer, 2026-11-14):** `lib/` of `ecostress-level1` (6,191
lines, 21 sources, 23 classes; `ecostress_modernization_assessment.md`),
on its branch `geocal_2.0`, which lives on frenchpeas (rifle pulls it from
there, last on 2026-11-15; it is not pushed to the remote). **The aim is narrow:** the library compiles against
`develop_2_0` at every point, and the real archives read and write the
same bytes. ECOSTRESS as a whole doesn't have to work (its bindings,
python and PGEs are for a later ECOSTRESS plan), and `master` there is not
touched.

Rules:
* **Only what geocal's phases need.** No reformat, no clang-tidy sweep, no
  serialization macro layer: `master` keeps getting fixes, and every line
  the branch changes for style is a merge conflict later. Those belong to
  the ECOSTRESS plan.
* **geocal's build is the check:** `ecostress_archive_check` compiles the
  sources from the branch's checkout. Since E1 it compiles all 21 library
  sources, not only the 8 the archives need, so an API change that breaks
  any of them shows in geocal's `make check`.
* A change goes into ECOSTRESS in the same session as the geocal change
  that needs it, with the geocal commit named in the ECOSTRESS commit.
* ECOSTRESS's own C++ unit tests are not built here (they need its
  build, which needs its SWIG side); the ECOSTRESS plan runs them.

Steps:

| Step | When | What |
|---|---|---|
| E1 | Before Phase 3 | ***Done 2026-11-14*** (`fb87b5d`). The branch; every source compiles against geocal 2.0 without the shim (the range checks qualified, whatever else the compile reports); geocal's test compiles all 21 |
| E2 | Phase 3 | ***Done 2026-11-14*** (`77f1cf1`). The `geocal_gsl_root.h` include is `geocal_root.h` |
| E3 | Phase 4 | ***Done 2026-11-15*** (`1f54a6c`). The 2 `boost::array` uses: `pos_off` in `ecostress_orbit.cc` (line 113) and `ecostress_orbit_l0_fix.cc` (line 176) |
| E4 | Phase 5 | `boost_to_std_ptr.py` over `lib/` (dry run 2026-11-15: 370 changes in 43 files, nothing reported; 244 `shared_ptr`, 67 `make_shared`, 44 `dynamic_pointer_cast`). Phase 5 step 5 |
| E5 | Phase 6 | Small (corrected 2026-11-16; it said nothing was expected): `lib/ecostress_serialize_support.h` and `lib/unit_test_support.h` define `SWIG_MAPPER_NAMESPACE`, which Phase 6 renames, and whatever else the compile reports at step 1. The `.i` files are the ECOSTRESS plan's |
| E6 | Phase 7a.3 | ***Done 2026-11-20*** (`722edbd`). `EcostressMemoryRasterImageFloat::read_ptr` → `read_into(Lstart, Sstart, const GeoCal::RasterView&)`; `ecostress_archive_check` compiles it |

### After this plan: the downstream repositories and the release (out of scope)
**Out of scope (maintainer, 2026-11-13).** Moving the downstream
repositories (`use-geocal-skeleton`, ECOSTRESS, OCO-3 and the others) to
2.0, the conda package and the merge to `master` all have to be done, but
they are planned and carried out later, each repository with its own
detailed plan. Until then anything that needs geocal uses an older version
or `maintain_1.28`. There is no hand-off point: the software is delivered
to ourselves, so 2.0 isn't frozen when this plan ends, and it is fine to
come back and change something here once that work starts. Where §3.4, §9
and §10 say "the downstream migration", they mean that later work.

Things to consider when that planning starts (advice, not steps of this
plan):
* **A migration guide** can be made from `RELEASE_NOTES_2.0.md`: the pointer
  script (`boost_to_std_ptr.py`), the renamed serialization functions, the
  `gsl_*` removals, the python API changes, the shelve shim.
* **A second extension module sharing geocal's types** is something
  geocal's own tests can't exercise: the downstream `.i` files converted
  with the skeleton's converter, the same pinned nanobind version (the
  forked caster has a `static_assert` on it, §4), the per-project type
  registry key, and the guard variable bug the skeleton found between
  extension modules (its "Notes for geocal", third fix plan row).
  `use-geocal-skeleton` is the small place to try this first.
* **Old data read through python is proven only downstream:** ECOSTRESS
  reading its own archives in HDF5 files and its `.json` shelves through
  the shim. (The C++ side of the HDF5 archives is checked in geocal since
  2026-11-14, `ecostress_archive_check`.)
* **ECOSTRESS has a first list of its source changes**:
  the `git log` of its `geocal_2.0` branch (the range checks, a function
  that returned an `Observable` by value, then the root finder header, the
  `boost::array` lines and the pointers as the phases reach them). Found on the
  way: its `L1bGeoQaFile.tpcol()` fails on collection 3 files, whose tie
  point datasets are empty.
* **`None` passed to C++ from downstream python** is part of Phase 6's
  `None` audit only as far as geocal's own code shows it.
* **The conda package** in `afids-conda-package`: Eigen, nanobind and
  `mdspan` in, GSL and SWIG out; whether `libgeocal` and the python package
  are split (§4).
* **`develop_2_0` → `master`**, a tag, `maintain_1.28` pushed, the GitHub
  Pages documentation rebuilt.

### Review passes (added 2026-11-07)
A fresh code review, by someone (or a session) that didn't write the code,
then a fix plan, before moving on. The skeleton needed three after its phases
(§0.2), and the third still found bugs that lose data. For geocal:
1. **After Phase 2** (the C++ library modernized, SWIG still in use):
   `lib/` and `swig_rules/lib/`, for bugs and old idioms, as the skeleton's
   first pass did. Before the API break, so its fixes are cheap.
   ***Done 2026-11-14 (`code_review_pass1_2026-11-14.md`, fixes P1–P6, the
   end checks on the new env, the header rerun, backport batch 2).*** Phase 2's new code
   is part of it (the R-tree `Impl`, `string_to<T>`, the `std::format`
   strings of the TRE and DES writers, `Tile` and `MemoryMapArray` on Blitz,
   the chrono code in `geocal_time.cc`), and so is
   `ecostress_archive_check.cc`.
2. **After Phase 6** (the bindings): the binding files, the rules library,
   the python package and the build, as the skeleton's second pass did.
   *2026-11-13:* also what Phases 3–5 changed in `lib/` (the GSL
   replacements, `std::optional`/`std::array`, the pointer conversion), from
   the diff since pass 1; otherwise no review sees that code.
   *2026-11-18:* written by the Fable session (geocal-repo-a6),
   `code_review_pass2_2026-11-18.md`; fixes R0–R8 by the Opus session.
   **Then a re-review (maintainer, 2026-11-18):** when R0–R8 are done and
   rifle's Phase 6 results are merged, the Fable session reviews again:
   (a) each finding of pass 2 checked as fixed (the fix and its test), and
   (b) a fresh review of everything in pass 2's scope, for issues pass 2
   didn't find (including what the fixes and rifle's commits changed).
   Its findings get a fix plan like pass 2's before the tag and Phase 7a.
   *2026-11-19:* written (`code_review_pass2_rereview_2026-11-18.md`), the
   five decisions accepted, fixed B0–B6 (its §8).
3. **A last pass focused on the boundaries**: I/O errors, the environment
   (minimum versions actually built), copied files, star imports, as the
   skeleton's third pass did.
   *2026-11-19:* Phase 10 takes this pass over (its steps F9 and F11), with
   the items the earlier passes deferred to it.

After each pass's fix plan: the next batch of backports to `maintain_1.28`
("Before Phase 2" step 4).

What worked in the skeleton: read the code; a wide clang-tidy run, report only
(its check lists are in the appendices of its second and third reviews);
confirm each finding with a small program before calling it a bug; then a fix
plan with "Intended behavior changes", decisions for the maintainer, a baseline
step (strict-`xfail` reproductions, API snapshot, golden comparison), and a
final table of checks showing each problem gone. Have the fix plan reviewed
independently too (§0.3 item 7). Use `grep -r` in the checks: on a directory
without `-r`, GNU grep reports an error and finds nothing, which looks like a
pass. The skeleton's reviews were run at a high effort level.

### Phase 11: Fix the Phase 10 findings (added 2026-11-28)

**Decided (maintainer, 2026-11-28):** no fixing until Phase 10 has the full list. Phase 10 only finds and
confirms (its findings, 1 to 72 so far, are in `bug_hunt_findings.md`); Phase 11 then fixes them from the
complete list, in an order and with a plan of its own (the fix plan pattern above: intended behavior changes,
decisions for the maintainer, strict-`xfail` reproductions first, the old-code fixes carried to `maintain_1.28`
as backport batches).

**Planned 2026-11-29: `bug_hunt_fix_plan_2.md`** (Phase 10's F13), for findings 31 to 186; accepted by the
maintainer the same day with the decisions in its §14 (D7a: the error is in `GroundCoordinate`'s comment; D7d:
`time_unix` is documented, not changed; D13: no silent number changes into `maintain_1.28`), and the final
review's additions (`bug_hunt_final_review.md`: a downstream gate and reruns of the phase's tools per batch).
Rifle's Phase 10 findings (F12, F14 T5; `phase10_rifle_brief.md`) join as its step P15. Started 2026-11-29 with
step P0 (the strict xfail tests, `python/tests/unit/bug_hunt_pNN_test.py`).

---

## 6. Build system: autotools vs CMake

Unchanged: **not a prerequisite** for anything above. clang-tidy gets its
`compile_commands.json` from the autotools build with the skeleton's
`script/make_compile_commands.py` (`bear` doesn't run on this host, §2.2).
Revisit CMake if the binding tool changes, or if the sibling AFIDS repos
migrate together.

### 6.1 `make check` runs against the installed library (open, 2026-11-03; fix known 2026-11-05)

**Solved in the skeleton** (its ST.11, decision 18), with a fifth option not
listed below: a per-target rpath on every never-installed program linked to
the library, `-no-install -Wl,-rpath,$(abs_top_builddir)/.libs`. Automake puts
per-target `LDFLAGS` before `$(LDFLAGS)`, so `.libs` comes before conda's env
rpath. Option 4 alone did not fix it there (RUNPATH keeps the same order, and
`-no-install` programs have no libtool wrapper to set `LD_LIBRARY_PATH`). Not for
installed programs (the build directory would end up in their rpath). geocal
applies it in Phase 0 step 9. The original analysis follows.

Found during the Resampler work (`resampler_threading_plan.md`). In the pixi
build, `geocal_test_all` (and the other uninstalled programs) load the
**installed** `libgeocal` from the env, not the one just built in `.libs`:

* conda's compiler activation puts
  `-Wl,-rpath,$CONDA_PREFIX/lib -Wl,--disable-new-dtags` in `LDFLAGS`, so
  the env lib directory is in the RPATH before libtool's `.libs`
  (`readelf -d geocal_test_all`: RPATH
  `.../envs/default/lib:.../build-pixi/.libs`).
* `--disable-new-dtags` gives RPATH rather than RUNPATH, so
  `LD_LIBRARY_PATH` doesn't override it either.
* The prefix is the env itself (`--prefix=$CONDA_PREFIX`), so the env lib
  directory has an older `libgeocal.so.0` after the first `make install`.

Effect: `make check` silently tests the last installed library. With a
new symbol it fails (`undefined symbol: _ZN6GeoCal10ThreadPool7in_taskE`).
With a change to existing code it passes while testing the old code,
which is worse. Before the first install it works, because then there is no
`libgeocal` in the env.

Current workaround (used for the Resampler work):

    LD_PRELOAD=$PWD/.libs/libgeocal.so.0 ./geocal_test_all ...

(run in the build directory, under `pixi run` or `pixi shell`). It prints
harmless `sh: /lib64/libtinfo.so.6: no version information available`
lines, because the preload leaks into subshells the tests start.

Options to look at, none tried yet:
1. Install to a prefix separate from the env (e.g. `$CONDA_PREFIX/../geocal`
   or a directory in the build tree). The env lib directory then never has
   a libgeocal. Simple, but changes the editable install setup and
   `PATH`/`PYTHONPATH` for using the install.
2. Have `lib/test_all.sh` (the `TESTS` driver) run the test through
   `./libtool --mode=execute`, or set `LD_PRELOAD` itself. Libtool's
   wrapper sets `LD_LIBRARY_PATH`, which doesn't beat RPATH, so this
   probably needs the `LD_PRELOAD` (or option 3) anyway. Limited to the
   C++ tests; any other uninstalled program has the same problem.
3. Strip the env rpath from `LDFLAGS` for the build (conda allows
   overriding `LDFLAGS` in the env activation, or configure could filter
   `-Wl,-rpath,$prefix/lib`), so libtool's `.libs` rpath comes first.
   Installed programs then rely on libtool's install-time relink to get the
   prefix rpath, which libtool already does.
4. Link with `-Wl,--enable-new-dtags` (RUNPATH) so `LD_LIBRARY_PATH` from
   the libtool wrapper takes precedence. Smaller change than 3, but
   overrides a conda default for every program.

This affects every project built with `--prefix=$CONDA_PREFIX` in a conda
or pixi env (the downstream ones too), so the fix probably belongs in the
shared `config/m4` / skeleton, and should be tried in the skeleton first.
(*2026-11-07:* done there; the fix is in the `.am` files, not the shared m4,
and geocal applies it in §5 Phase 0 step 9.)

---

## 7. C++20 for GeoCal 2.0

**Update (2026-11-07): decided, C++23, in Phase 0 step 3a** (§7.5, §10). What follows about C++20 still holds; C++23 adds to it.

**Decision (revised):** the gcc 11.2 system is now served by the
`maintain_1.28` branch, so **`develop_2_0` should require C++20**, with the
stable conda-forge compiler minimums in §7.4. The first version of this plan
recommended staying on C++17. That was only because of the gcc 11.2 floor,
whose libstdc++ 11 lacks the most useful C++20 library features
(`std::format`, chrono calendar/parse). Without that floor, the switch costs
almost nothing (§7.3) and the benefits below are real.

### 7.1 What C++20 gives GeoCal, most useful first

Counts are from the current tree.

1. **`std::format`** (libstdc++ 13, libc++ 17). The biggest everyday win.
   * Replaces `boost::format` (62 uses / 16 files) and most of the 20
     `ostringstream` build-a-string helpers.
   * Error messages: there are **163** `Exception e; e << ... ; throw e;`
     blocks (53 files). Add a constructor taking a format string and
     arguments, so these become one line, for example
     `throw Exception("Line {} out of range [0, {})", ln, nline);`. Keep
     `operator<<` working for existing code.
   * Add one generic `std::formatter` for every `Printable<T>` (it calls the
     existing `print()`), so GeoCal objects can be formatted with `{}`.
   * Because the type checks happen at compile time, mismatched arguments
     become compiler errors instead of runtime exceptions from `boost::format`.
2. **`std::source_location`** (libstdc++ 11, libc++ 16). `Exception` can
   record file, line and function of the throw site automatically, through a
   defaulted constructor argument (when combined with variadic format
   arguments this needs a small helper struct, the usual trick). Together
   with Boost.Stacktrace this makes production error reports much more
   useful, without changing any of the existing throw sites.
3. **Concepts** (language). GeoCal has a lot of code that is generic over the
   scalar type `T` = `double` or `AutoDerivative<double>`: `TimeBase<T>`,
   the `quat_rot*<T>` helpers, coordinate conversions, the
   `*WithDerivative` paths. A `GeoCalScalar` concept documents that intent,
   gives readable error messages instead of pages of Blitz/Boost template
   errors, and lets overloads be selected cleanly instead of with
   `enable_if`. Also useful for `ThreadPool::add_task`. Moderate benefit;
   mostly for new code and when code is touched anyway. **SWIG note:** use the
   `template<GeoCalScalar T>` form, which SWIG parses; avoid `requires`
   clauses in SWIG-parsed headers (§4).
4. **`std::span`** (both libraries). There are 178 raw `.data()` uses, many
   paired with a separate length, for example buffers for GDAL `RasterIO`,
   VICAR RTL, FFTW, and raster tile copies. `std::span<double>` as the
   parameter type keeps pointer and length together, gives bounds checks in
   debug builds (`_GLIBCXX_ASSERTIONS`), and can be built from `std::vector`,
   `std::array`, or Blitz `data()`/`size()`. Good for internal interfaces;
   the public array type stays Blitz.
5. **`std::chrono` calendar types** (`year_month_day`, `hh_mm_ss`,
   `sys_days`). These replace the `boost::date_time` formatting and
   calendar arithmetic in `geocal_time.cc`, and `std::chrono::parse`
   (libstdc++ ≥14) replaces its parsing, which removes a compiled Boost
   library. Leave GeoCal's own leap-second / PGS / GPS time handling alone.
   It is validated, tied to SPICE / toolkit data, and the C++20
   `utc_clock`/`gps_clock` would bring a second source of leap-second data.
6. **Threading primitives**: `std::jthread` with `stop_token` (cancellation),
   `std::latch`, `std::barrier`, `std::counting_semaphore`. These would make a
   small `std`-only replacement for the `boost::asio::thread_pool` in
   `geocal_thread_pool.h` simple. Optional; Asio is fine to keep.
7. **Defaulted comparisons / `operator<=>`**: `bool operator==(const X&) const
   = default;` for simple value types (coordinates, `FrameCoordinate`,
   `ImageCoordinate`, …), and `<=>` could replace `boost::operators` in
   `Time`. Small (only about 14 hand-written `operator==`/`operator<` today).
   **SWIG cannot parse defaulted `<=>`**, so this has to wait for nanobind or
   use `#ifndef SWIG`.
8. **Small conveniences:** `std::numbers::pi` replaces the non-standard
   `M_PI` macro (9 uses); `starts_with`/`ends_with` replace
   `substr(0,…)`/`find(...)==0` in parsers (about 11); `contains()` on maps
   and sets; designated initializers for option structs; `std::ssize`
   (fewer signed/unsigned casts in loops); `[[likely]]`; template lambdas;
   `constexpr` `std::vector`/`std::string`.
9. **`<ranges>`**: `std::ranges::sort(v)` and similar algorithms, projections,
   `views::iota`. Useful but small, because most GeoCal loops are index
   loops over Blitz arrays. The C++23 additions (`views::enumerate`,
   `views::zip`) would help those loops more (§7.5).
10. **Not useful for GeoCal now:** modules (build tooling, SWIG and nanobind
    are not ready) and coroutines (no matching use case).

### 7.2 What it costs

* **Code changes needed to compile as C++20: essentially none** (measured,
  §7.3).
* **Downstream projects** that include GeoCal headers must also compile as
  C++20 once those headers use C++20 features. That fits in the 2.0 API
  break anyway.
* **While SWIG is in use**, some C++20 syntax must stay out of SWIG-parsed
  headers (`<=>`, `requires`, `consteval`/`constinit`, `using enum`; tested
  with SWIG 4.3.1, §4). Implementation (`.cc`) files have no such limit.
* **libc++ (macOS) is behind libstdc++** for some library features (§7.4).
  Because macOS is best-effort, that only means some features will need a
  fallback if macOS support is wanted at some point.
* The **gcc 11.2 system cannot build 2.0**. That is handled by `maintain_1.28`.

### 7.3 Is the code ready for C++20? (measured)

I syntax-checked (`-fsyntax-only -Wall -Wextra -Wdeprecated`) all 366
`GeoCalCore`, CartLab and Oco3 `.cc` files with the pixi gcc 15.1, Boost
1.84 and Blitz 1.0.2, once as `-std=gnu++17` and once as `-std=gnu++20`:

* **The same 364 files compile in both modes.** The 2 that don't
  (`gdal_multi_file*.cc`) fail in both because of a missing include path in
  my test harness, not because of the language level.
* **The warning output is identical** in both modes, because
  `-Wdeprecated` already turns on the C++20 deprecation warnings in C++17
  mode. There were no errors from C++20 rewritten comparison operators, the
  usual problem for code using `boost::operators` or expression templates.
* Almost all of the 118,947 warnings come from **third-party headers**
  (Blitz: about 10.8k `-Wdeprecated-copy` and 2.7k `-Wvolatile`; Boost.Asio:
  248 `-Wdeprecated`). The C++20-related warnings inside the GeoCal tree come
  only from **libsdbx**. GeoCal's own code has only 10 `-Wdeprecated-copy`
  warnings plus 1501 `-Wunused-parameter`.
* **C++23 too:** the same harness with `-std=gnu++23` gives the same
  result: the same 364 files compile, and the warning output is identical
  to gnu++20.
* **gcc 16.2, C++23:** same 364 files compile. gcc 16 adds 61
  `-Wunused-but-set-variable` warnings, 60 in Boost headers
  (`concept_check.hpp`, process `utf8.ipp`) and 1 in GeoCal
  (`pan_sharpen_test.cc:96`).
* Not covered: Msp and Mspi (their optional dependencies weren't set up),
  the SWIG wrapper `.cc` files, linking, running the tests, and clang/libc++.
  Phase 0 step 3a (full build and all tests as C++23) closes those gaps.
* **Repeated 2026-11-07, strict C++23** (`-std=c++23`, gcc 15.2,
  `-fsyntax-only`, by the plan review): all 398 library and test files and all
  226 wrappers in frenchpeas's compile database compile. The only warnings are
  the known libsdbx deprecations and one `-Wsign-compare`. Still not covered:
  Msp, gcc 14, linking and running the tests.

### 7.4 Proposed minimum compiler for 2.0

"Stable, readily available in conda-forge, nothing cutting-edge", with
macOS best-effort:

| | Minimum | Why this one | Development (current pixi locks) |
|---|---|---|---|
| Linux, gcc / libstdc++ | **gcc 14** | Completes the C++20 *library* (chrono `parse` and time zones, on top of `std::format` from gcc 13); also has nearly all C++23 language features if we move to C++23 later (§7.5). Released 2024, long available in conda-forge. | gcc 15.2 |
| macOS, clang / libc++ | best-effort | libc++ 21 (current osx lock) has `std::format`, `jthread`, `mdspan`, but no `chrono::parse` and no `std::stacktrace`. | clang 21 / libc++ 21 |
| Standard | **C++23** (`AX_CXX_COMPILE_STDCXX([23], [noext], [mandatory])`; decided 2026-11-07, was C++20) | `noext` (strict ISO): nothing in the skeleton or in geocal's compile database needed GNU extensions | |

The gcc 14 minimum was confirmed on 2026-11-17 (maintainer): it stays, so the
Phase 7b items that need gcc 16 (reflection `serialize()`, `std::mdspan`)
wait until it is raised.

Where a libstdc++-only feature is used (for example `chrono::parse`), keep
it in one place, so a fallback can be added if macOS support is ever
wanted.

### 7.5 C++23: worth considering? (measured, gcc 15.1)

**State of gcc.** The C++23 *language* is essentially complete in gcc 14/15.
The *library* is mostly there in gcc 15 and gcc 16 adds `<mdspan>`. I
tested with the pixi gcc 15.1 (`-std=c++23`, `__cplusplus == 202302`), and
with gcc 16.2 (conda-forge) for `mdspan`:

| C++23 feature | gcc 15.1 | First gcc | Useful to GeoCal? |
|---|---|---|---|
| `std::expected` | ✅ | 12 | **Moderate.** A non-throwing return type for code that fails often, for example `ImageGroundConnection` calls that throw `ImageGroundConnectionFailed`, or solvers throwing `ConvergenceFailure` inside loops. Callers can test the result instead of catching exceptions. Keep exceptions in the public API that Python sees. |
| `views::enumerate`, `views::zip`, `cartesian_product`, `ranges::to` | ✅ | 13 / 14 | **Moderate.** These are the views that actually help with GeoCal-style loops: `for (auto [i, x] : views::enumerate(v))`, zip over parallel arrays, and nested line/sample loops. Check performance before using them in hot raster loops. |
| `std::print` / `println` | ✅ | 14 | Small: GeoCal mostly prints through `operator<<` and `print()`; useful in tools and tests. |
| `std::flat_map` / `flat_set` | ✅ | 15 | Small to moderate: sorted-vector maps for read-mostly lookup tables, such as time-keyed orbit and time-table maps used with `lower_bound`. Faster to search than `std::map`. gcc 15 only. |
| `std::stacktrace` | ✅ with `-lstdc++exp` | 12 (exp) | Would replace Boost.Stacktrace, but `libstdc++exp` is a separate static library that gcc still calls experimental. Not for a shared library yet. **Superseded 2026-11-09:** used, with `-Wl,--exclude-libs,libstdc++exp.a` (Phase 1 item 6, done). |
| Deducing `this` | ✅ | 14 | Could simplify the `Printable<T>` CRTP base and const/non-const accessor pairs. **SWIG 4.3.1 cannot parse it** (tested), so only after nanobind. |
| Multidimensional `operator[]` (`a[i, j]`) | ✅ | 12 | Little: Blitz uses `operator()`. SWIG parses it (tested). |
| `std::mdspan` | ❌ missing in gcc 15.1; ✅ **in gcc 16.2** (tested, rank-3 and `layout_left`) | 16 | The most interesting one for GeoCal, but **it doesn't need C++23 or gcc 16**: the conda-forge `mdspan` reference implementation gives the same thing (plus `submdspan`/`mdarray`) in C++17/20 (§3.3.1). |
| `if consteval`, `[[assume]]`, `static operator()`, `std::unreachable`, `std::to_underlying`, `string::contains`, `std::move_only_function`, `std::out_ptr` | ✅ | 11–14 | Small conveniences. `out_ptr` is handy for C APIs (GDAL, SPICE) that hand back pointers via out-parameters; `move_only_function` suits thread-pool task queues. SWIG parses `if consteval`, `[[assume]]`, `static operator()` (tested). |
| `std::generator` | ✅ | 14 | Little: lazy tile iteration could use it, but nothing needs it. |

**Cost.** Moving from C++20 to C++23 costs no code changes (measured with gcc
15.1 and 16.2, §7.3). The real costs are:
1. The minimum compiler effectively becomes gcc 14 (gcc 15 for `flat_map`,
   gcc 16 for `std::mdspan`). Moving the pixi env to a newer gcc is possible,
   so this isn't a blocker.
2. **ABI caution:** GCC's documentation still describes its C++23 support as
   experimental, meaning the layout of new library types may still change
   between gcc releases. That matters for a shared library: keep C++23
   library types (`std::expected`, `flat_map`, …) **out of the public API**
   until gcc drops the experimental label, or downstream code built with a
   different gcc could break.
3. SWIG can't parse deducing `this` (in addition to the C++20 items in §4).

**Recommendation:** C++23 is **not compelling enough to make it the standard
today**. Most of the real benefit is in C++20, which delivers `format`,
`source_location`, concepts, `span`, and chrono. C++23 adds conveniences
(`expected`, enumerate/zip, `print`, `flat_map`). The most useful new piece
for GeoCal, `mdspan`, can be had in C++20 from the reference implementation,
so it's no longer a reason to move. The ABI is not declared stable either.
However, it would also cost almost nothing. Two reasonable choices:

* **(A, preferred) Require C++20 with gcc ≥ 14 now; move to C++23 later.**
  The switch is one line, because the code already compiles as C++23. A
  natural time is **when SWIG is gone** (nanobind, Phase 6): then deducing
  `this` and the other syntax SWIG can't parse become usable in headers, and
  that is when C++23 pays off most.
* **(B) Require C++23 with gcc ≥ 14 now**, with a written rule: C++23
  library types only in implementation files, not in public headers, until
  the ABI is stable. That gives `expected` and enumerate/zip internally right
  away. It's not wrong, but the gain over (A) is small, and it adds a rule
  everyone has to remember.

**Update (2026-11-07): (B), decided by the maintainer**, at Phase 0 step 3a (first planned for Phase 1; the plan review moved it earlier). The
skeleton moved to C++23 with gcc 14 as the minimum (its decision 22, S7), and
its rules library, which geocal copies in Phase 6, now uses C++23 library
features (`<spanstream>`, `std::ranges::to`, `fold_left`,
`views::cartesian_product`). So geocal needs C++23 by Phase 6 anyway, and
switching in Phase 1 means code written in between can use it too. The limits
the skeleton works within: only gcc 14 library features (no range formatting,
no `std::mdspan`); Kokkos `mdspan` indexes with `m[i, j]` only in C++23 mode,
and inside a macro such as `BOOST_CHECK_EQUAL` that needs extra parentheses;
deducing `this` and `std::expected` not used yet. Keep the ABI rule of (B) for
public headers. The SWIG syntax limits (§4) stay until Phase 6 either way.

---

## 8. General mechanical code cleanup

The goal is changes that are **mostly done by tools, easy to review, and
don't change the public API**. They are done on `develop_2_0` in C++23 mode.
Tooling: clang-tidy, with `compile_commands.json` from the skeleton's
`script/make_compile_commands.py` and the wrapper `script/run_clang_tidy.sh`.
The wrapper adds the conda sysroot and the Blitz config shim clang needs.
Run per directory with `-fix`, followed by a build and the full test suite.

### 8.1 Make warnings useful first
**Status 2026-11-12:** done (Phase 1 item 3): third-party headers are `-isystem`, geocal's own code has its
warning flags and is clean with `--enable-werror`, and unused parameters are marked `[[maybe_unused]]`. The
text below is the analysis from before.

Today, 118,947 warnings bury the roughly 1,560 that come from GeoCal's own
code. (*Correction, 2026-11-07 plan review:* that count came from the
`-fsyntax-only` harness of §7.3, which used `-I` for everything. The real build
in the conda env already treats `$PREFIX/include` as a system directory: a
gcc 15 release build has about 40 warnings, 38 `-Warray-bounds` and 2
`-Wmaybe-uninitialized`, all from Blitz (§8.2). Debug builds add the 1,501
`-Wunused-parameter`, because conda's `DEBUG_CXXFLAGS` include `-Wextra`.) Add third-party include directories with `-isystem` instead of `-I`
(in the `ac_blitz.m4`, `ac_boost.m4`, `ac_gdal.m4`… flags, or with a
GeoCal-side rewrite of the flags). Then decide about `-Wunused-parameter`
(1501): either turn it off, or fix it only in code that is touched anyway.
Unnamed parameters in virtual overrides are normal.

### 8.2 Real issues the compile check found (fix by hand, tiny)
* ~~`lib/GeoCalCore/Support/dir_change.h`: the destructor throws, and the
  constructor leaks `dirhandle` if `chdir` fails.~~ **Done (2026-10-25)**:
  the destructor reports the error to `std::cerr` instead, and the
  constructor closes the handle. Other compiler warnings were fixed at the
  same time; the only ones left in a gcc 15 `-Wall` build are Blitz++
  `-Warray-bounds`/`-Wmaybe-uninitialized` false positives (rank-generic
  slice and reduce code), plus two in SWIG generated boilerplate.
* **Done 2026-11-10** (Phase 1 item 4): `MapInfo` has a user-declared copy constructor but an implicit copy
  assignment (`-Wdeprecated-copy`, seen through `srtm_dem.h` and
  `dem_map_info_offset.h`). Add `operator=` (or `= default` both).

### 8.3 Mechanical modernization (clang-tidy checks, with measured scope)

**Status 2026-11-12** (the counts in the table are from 2026-10-22). Done in Phase 1 item 5: `override`,
`noexcept`, `nullptr`, `= default`, `<cmath>` headers, `typedef` → `using`, container loops, and (not planned
here, done with `-Wold-style-cast`) the C-style casts. Done in Phase 2 item 4 (2026-11-13):
`boost::noncopyable`, `scoped_ptr`, `BOOST_FOREACH`, `M_PI`, `starts_with`. **Not done:** `make_shared`
(Phase 5); the format-string
`Exception` conversions (opportunistic; the constructor exists since Phase 1 item 6, about 180 `throw e;`
sites).

| Change | Scope | Tool / check | Notes |
|---|---|---|---|
| Add `override` to overriding virtuals | Hundreds (387 `virtual …;` declarations, only 31 `override` today) | `modernize-use-override` | Biggest benefit: the compiler catches signature mismatches. SWIG handles `override`. |
| `throw()` → `noexcept` | 15 | `modernize-use-noexcept` | |
| `NULL` → `nullptr` | 63 | `modernize-use-nullptr` | |
| Empty `~X() {}` / `X() {}` → `= default` | 307 / 185 | `modernize-use-equals-default` | SWIG handles `= default`. |
| `boost::noncopyable` → `= delete` | 19 | `modernize-use-equals-delete` + manual | |
| `boost::shared_ptr<X> p(new X(…))` / `p.reset(new X(…))` → `auto p = boost::make_shared<X>(…)` | 261 / 162 | `modernize-make-shared` with `MakeSmartPtrFunction: boost::make_shared` | One allocation instead of two. Fails for private constructors; clang-tidy skips those. Carries over unchanged to `std::` in Phase 5. |
| `scoped_ptr` → `std::unique_ptr` | 7 | manual | |
| Container loops → range-for | ~60 (`.size()` index loops and explicit-iterator loops) + 106 `BOOST_FOREACH` | `modernize-loop-convert`; `BOOST_FOREACH(decl, range)` → `for(decl : range)` with a simple script (macro arguments can't contain unprotected commas, so a regex is safe) | **Leave the ~1000 numeric index loops** (`for(int i = 0; i < number_line; ++i)`) alone: they index Blitz arrays or pixel positions, and range-for doesn't apply. |
| `auto` for iterators, `new`, and casts | 25 iterator declarations + the make_shared sites above | `modernize-use-auto` (default settings only cover iterators/new/casts) | See the Blitz warning below. |
| `<math.h>` etc. → `<cmath>` | 11 | `modernize-deprecated-headers` | |
| `typedef` → `using` | 134 | `modernize-use-using` | Optional: readability only. SWIG 4 handles aliases. |
| `M_PI` → `std::numbers::pi` (C++20) | 9 | manual / sed | Removes a non-standard macro. |
| `substr(0,n) == "..."` / `find("...") == 0` → `starts_with` (C++20) | ~11 | `modernize-use-starts-ends-with` (clang-tidy ≥18) | |
| `Exception e; e << …; throw e;` → format-string constructor (C++20) | 163 / 53 files | **Not mechanical**: convert opportunistically when touching code | Needs the new `Exception` constructor (§7.1 item 1) first. |
| C-style numeric casts → `static_cast` | 413 | — | **Skip**: too noisy for the benefit. |

### 8.4 Things *not* to do
* **No blanket `auto` on Blitz expressions.** `auto x = a + b;`
  (where `a` and `b` are `blitz::Array`) holds an *expression template* that
  refers to its operands, not an `Array`. It evaluates lazily and can dangle.
  The same goes for `auto` on results of `blitz::Range` slices that are
  expected to copy. Restrict `auto` to iterators, `make_shared`, and casts.
* **No `auto` return types or trailing return types in public headers.**
  SWIG parses those headers and can't deduce return types.
* No signature-changing checks (`modernize-pass-by-value`,
  `use-trailing-return-type`, `use-nodiscard`). They change what SWIG and
  downstream code see, causing churn for little gain.
* The codebase-wide reformat is done with clang-format (§5 Phase 1 item 7,
  §8.5), as its own commit.

### 8.5 clang-format: measured impact (2026-10-23, clang-format 21.1.8)

Measured on `lib/` (652 files, 106k lines, generated wrappers and
`thirdparty/` excluded):

| Configuration | Files changed | Lines changed | Non-whitespace lines changed |
|---|---|---|---|
| Whitespace cleanup only (tabs → spaces, trailing whitespace) | — | 13,495 | 0 |
| Stock `LLVM` | 650 | 48,603 | 17,340 |
| Stock `GNU` | 650 | 82,768 | 33,969 |
| **Tuned to geocal** (skeleton `claude_notes/clang_format_trial.clang-format`) | 646 | **38,102 (36%)** | **15,400 (14%)** |

* *The tuned config keeps:* 2-space indent, 80 columns, `if(`/`for(`
  without a space, `X& y`, `template<class T>`, function braces on their own
  line, `public:` at column 0, no namespace indentation, includes not
  reordered, and comments not reflowed (the `//---` Doxygen blocks stay as
  they are).
* *What it can't keep* (these three make up most of the visible change):
  1. The "function name, newline, `(` arguments" layout: 1,046 lines in 262
     files. clang-format always writes `name(` and breaks inside the
     parentheses.
  2. `{ body }` on the line after a short signature: 608 lines. It is either
     joined onto the signature line or expanded to three lines.
  3. The serialization chains (`ar & GEOCAL_NVP_(x)` with each
     `& GEOCAL_NVP` on its own line): 595 continuation lines in 126 files.
     These get packed together, and some configurations even misparse
     `ar & X` as a reference declaration (`ar& X`). Use
     `// clang-format off/on` around them, or accept the packing.
* `ColumnLimit: 0` ("keep my line breaks") is worse: it joins lines (one
  300-character serialization line). The `Macros:` option made the
  serialization chains worse too.
* The rest is normalization of existing inconsistencies: 8.5k lines with
  tabs, 5.9k with trailing whitespace, default arguments written `x=1` vs
  `x = 1`, `Archive & ar` vs `Archive& ar`.
* **Assessment:** the result looks like geocal (same indentation, brace and
  spacing conventions), but it is a large one-time diff. The function
  signature layout changes visibly everywhere.
* **Options:**
  * (a) one-time reformat on `develop_2_0` with a `.git-blame-ignore-revs`
    entry, then `clang-format` as a routine tool (like `ruff format`);
  * (b) format only changed lines (`git clang-format`), so the style converges
    slowly and the code is mixed for a long time;
  * (c) whitespace cleanup only.
* **Recommendation (superseded):** (a), timed with the 2.0 break: after the
  clang-tidy passes, before the `std::shared_ptr` mass edit. Try the config on
  the skeleton first (S1) and review a few geocal files formatted with it
  before deciding. `.i` files are not formatted by clang-format.
* *Earlier decision (2026-11-05), superseded the same day:* no clang-format,
  formatting cleanup by AI instead (skeleton plan §5a).
* **Decided (maintainer, 2026-11-05, final): clang-format**, for geocal and
  the skeleton, with the **same `.clang-format`** in both. The configuration
  was found with `clang-format-auto-infer`, which searches for the options
  that change the existing code least (procedure: skeleton plan §5b). On
  geocal's `lib/` it changes 36,539 of 109k lines (13,925 ignoring
  whitespace, and 14,044 lines are tab/trailing-space cleanup alone). What no
  option keeps: `//---` doxygen blocks inside classes are indented, `/****//**`
  banners become `/****/ /**` (doxygen output unchanged), aligned parameter
  lists are repacked, `ar & X` becomes `ar& X`. Checked 2026-11-05 on
  frenchpeas: full rebuild with no new warnings, all wrappers regenerated
  (one docstring changed, for the better: `TimeTable`), C++ 623/623, Python
  218 passed, 118 skipped. The maintainer's reasoning: like `ruff format`,
  there are things one would do differently, but a standard tool plus all
  code conforming to it counts for a lot.
* Each check is its own commit, and so is each wrapper regeneration. (No
  `.git-blame-ignore-revs`: maintainer, 2026-11-05, the branch changes a lot
  anyway.)

---

## 9. Risks and how to handle them

| Risk | Mitigation |
|---|---|
| Accidentally using features newer than the minimum compiler | Phase 0 minimum-compiler (gcc 14) build, run regularly. |
| Fixes needed on both `maintain_1.28` and `develop_2_0` | Keep 1.x to bug fixes only. Fix on `develop_2_0` first, then re-port to `maintain_1.28` by hand: a cherry-pick doesn't apply, because `lib/` was reformatted only on `develop_2_0` and 1.28 is C++17 (Phase 0 step 1). Keep the list of pending backports there current. |
| `--without-boost-serialization` rots again | A regular C++-only build with the option (Phase 0 step 6); drop the option if it becomes a burden. |
| ~~Threaded `PhaseCorrelationMatcher` hitting FFTW's non-thread-safe planner~~ | Done 2026-11-20 (Phase 7a.2): pocketfft, buffers per thread, and the parallel-vs-serial tests `phase_correlation_matcher/parallel_match` and `geocal_fft/parallel_transforms`. |
| C++20/23 syntax in headers breaks SWIG | Keep `<=>`, `requires`, `consteval`/`constinit`, `using enum` and deducing `this` out of SWIG-parsed headers until nanobind (§4); repeat the SWIG header-syntax test with SWIG 4.4 at the C++23 switch. |
| Old archives or pickles can no longer be read | Golden archive tests, and since 2026-11-14 real ECOSTRESS archives of both collections in production (`ecostress_archive_check`), compared with what geocal 1.28 writes; keep NVP names and layout. |
| The ECOSTRESS sources the archive test compiles stop compiling as the API changes, and the test quietly drops to SKIP | Known break points listed in Phases 3–5; the end of phase check asks for "9 ok, 0 failed, 0 skipped", not for a pass; a converted copy of the sources for Phase 5. |
| Downstream breakage from `std::shared_ptr` | GeoCal 2.0, migration script, convert reference downstream repos first (later work, out of scope here: §5 "After this plan"). Until then downstream uses an older version or `maintain_1.28`. |
| Code only one machine builds (MSP on rifle) breaks unseen during work on frenchpeas | A rifle build and test run at the end of each phase, with the manual sanitizer and clang builds; the first (2026-11-13) found two test bugs and a machine dependent golden archive. |
| ~~Numeric differences after replacing GSL solvers~~ | Done (Phase 3): one solver family at a time, side by side with GSL; no golden archive changed. One MSP test at a degenerate point moved (rifle run, log). |
| ~~Changed tile selection when files overlap after the R-tree swap~~ | Done (Phase 2 item 1): the tests were written and passed against libsdbx first; the file added first wins, in the release notes. |
| clang-tidy edits breaking SWIG parsing | Only SWIG-compatible checks (§8.4); regenerate wrappers and run the Python tests after each check. |
| Huge diffs from regenerated wrappers | Separate commits for wrapper regeneration (the wrappers stay in git by design until a nanobind move removes them). |
| Old bugs carried along unexamined by the mechanical phases (§0.3) | Fix the bugs the skeleton found first (Phase 0 step 9); review passes after Phases 2 and 6 and at the end (§5). |
| Archive writes that fail silently, or hang on `.gz`, in production now | Phase 0 step 9 (port of the skeleton's T2), with `/dev/full` tests. |
| A check that silently doesn't run (the skeleton's ASan build without ASan; `make check` on the installed library) | When adding a check, break something on purpose once and see it fail; check the flags in the build log. |
| Copies of the rules library or samples drifting between the skeleton and geocal | Copy from a named skeleton commit (`277b657` until Phase 6), diff file by file, take samples only from generated ones. |
| A long window with broken python bindings between Phases 5 and 6 | Record the python results and director shelves before Phase 5; start Phase 6 right after; no unrelated python work in between. |
| Tests only on the happy path (most of the skeleton's late bugs) | A failure-path test for each converted feature; coverage measured in Phase 0. |

---

## 10. Decisions and open questions

**Decided (maintainer answers):**
* Maintenance branch `maintain_1.28`: bug fixes only; any feature needed
  there is implemented on 2.0 first and backported.
* macOS: best-effort. Boost: 2.0 requires ≥ 1.84. Newer gcc (up to the
  current conda-forge 16.2) is acceptable if it matters.
* `gsl_check`, `gsl_fit`, `gsl_root`, `gsl_invert`: removed from the API in
  2.0; downstream is fixed as part of the migration.
* SWIG 4.4: the old problem is fixed; 4.4 can be used.
* Generated SWIG wrappers stay committed (deliberate trade-off so downstream
  doesn't need SWIG); nanobind would remove the issue.
* `--without-boost-serialization`: keep while it's cheap; it was
  broken in 12 files (§3.2); fixed, and a regular build keeps it working
  (Phase 0 step 6, done 2026-11-10).
* `PhaseCorrelationMatcher` is not threaded today, but threading it (for
  example in tie-point collection) is desirable, so FFT thread safety matters (§3.5).
* **Python API changes are accepted** for 2.0, as part of the backward-compatibility
  break (decided in the skeleton discussion, 2026-10-23).
* **No `boost::shared_ptr` support** after the conversion; no pointer-type
  parameterization of `swig_rules`.
* **Observers:** no ownership requirement; keep the ownership-agnostic
  `this_obj`, built with the aliasing constructor (§4).
* **`weak_ptr` to an object owned only by Python:** plain classes get
  `nb::new_` + `std::make_shared` constructors; for Python subclasses,
  document that the `weak_ptr` is only valid while C++ also owns the object.
  geocal has no such `weak_ptr` members outside the Observer machinery.
* **Every step is rehearsed in the skeleton first** (skeleton plan §0).
* **Commit policy:** stage only, the maintainer commits (`CLAUDE.md`), except
  for the modernization work (this plan, Phase T included), which is committed
  as it goes, never pushed (decided 2026-11-08, "Branch strategy").
* **Shared rules come from the skeleton:** copy `swig_rules/` and changed
  `config/m4/` files from the skeleton (`swig-rules-skeleton`, now
  `cxx-python-skeleton`) into geocal (§5 Phase 0 step 4a). The upstream
  `swig-rules-repo` (now `cxx-python-rules`) and `autoconf-repo` are left
  alone; merging back may be looked at later.
* **Python bindings may be broken from Phase 5 until Phase 6** (§5 Phase 5).
* **Type check failures raise `TypeError`** in 2.0 (decided 2026-10-25). The
  Python code was changed on `develop_2_0`. The C++ side, starting with
  `IgcMspImp::ground_coordinate_dem` in `igc_msp.cc`, is deferred to a
  Phase 6 cleanup item, once the nanobind bindings can produce a `TypeError`.

**Decided (maintainer, 2026-11-07),** from the skeleton review:
* **C++23 with gcc 14 as the minimum, at the start of the work** (§5 Phase 0 step 3a, moved there from Phase 1 by the plan review; §7.5),
  as in the skeleton (its decision 22).
* **The skeleton's third fix plan goes first, at least T0–T2**, before geocal's
  Phase 0 (plus T6.11, the debug flags, before geocal's step 4a copies
  `ac_enable_debug.m4`). T2 is then ported into geocal's `swig_rules/lib/serialize_function.cc`
  in Phase 0 step 9; the rest of the third fix plan comes with geocal's
  Phase 6 copy.
* **The Phase 0 step 9 bug fixes are backported to `maintain_1.28`** (the
  archive write fix matters most for production). The branch was cut on 2026-11-10; the
  backports were done in batch 1, 2026-11-13 (Phase 0 step 1; widened 2026-11-12, below).
* **Old `.db`/`.json` shelves keep loading after Phase 6 through a
  compatibility shim**, not a conversion script (§5 Phase 6, "Pickles and
  shelves"). They store pickles that name `geocal_swig.<module>`; the shim (a
  `find_class` override where `sqlite_shelf.py` unpickles, or a stub
  `geocal_swig` package) maps those names onto the new support module. The
  payload, a Boost binary archive, is unchanged. Rehearsed in the skeleton
  first. **Narrowed 2026-11-09:** `.db` shelves are deprecated and being
  removed (Phase 0 step 10), so the shim is for `.json` shelves of C++ objects,
  and for any `.db` file still in use when Phase 6 comes.
* **The python module after nanobind is `geocal_cxx._bindings`**, with
  `geocal` still the package users import (§5 Phase 6), as the skeleton's
  `skeleton_cxx._bindings` (its decision 23).

**Decided (maintainer, 2026-11-09),** from the skeleton's fresh review and its
serialization/Blitz plan (§0.6):
* **Stay on Boost.Serialization and Blitz.** Reopen Boost.Serialization only
  if Boost drops or breaks it with no fix in a release, the fork in
  `serialize_shared_ptr.h` fails on a new Boost beyond a small repair, or a
  format Boost can't write is really needed; the exit is vendoring it (Boost
  license) or converting the XML files with a script. Reopen Blitz only for
  the conditions in §3.3. The skeleton's `cxx_python_rules/README.md` ("Why
  Boost.Serialization and Blitz") has the full reasoning; copy it into geocal's
  README with the Phase 6 copy.
* **Blitz inside, `mdspan` at interfaces** that pass a buffer, for new and
  changed signatures only (`read_ptr` first, Phase 7a.3).
* **Class code doesn't name Boost**: the `GEOCAL_SERIALIZABLE*` macro layer,
  the whole tree converted by script, and a guard script (Phase 1 item 11).
* **Reflection later**: not scheduled; needs gcc 16 as the minimum (Phase 7b).
* **Archives are trusted input** (CVE-2026-11460, an unfixed input validation
  report against Boost.Serialization, is the kind of reason). Say so wherever
  geocal reads archives from outside.
* **A minimums build (gcc 14, Boost 1.84, python 3.13) and a newest-toolchain
  canary** that reports but doesn't block (Phase 0 steps 3, 3b).
* **`std::stacktrace` with a Boost.Stacktrace fallback** (Phase 1 item 6).
* **CI is a local script** run when the maintainer decides, not GitHub Actions
  or a self-hosted runner (skeleton `local_ci.md`; Phase 0 step 4).
* **The sqlite shelve is deprecated**: it warns, `.db` uses are removed
  starting now, and the class goes once nothing uses it (Phase 0 step 10).
* **Packaging stays on autotools**; `setup.py` → `[project]` in
  `pyproject.toml` (Phase 1 item 12).
* **The last SWIG names go with Phase 6**, using the skeleton's names
  (`cxx_shelve`, no `all.py`).

**Decided (maintainer, 2026-11-12),** from a review of this plan:
* **All bug fixes go to `maintain_1.28`**, not only Phase 0 step 9's: those of
  Phase T, Phase 1, the bug triage and the review passes too (never the
  behavior changes). No deadline. Batch 1 after the bug triage, later batches
  after each review pass's fix plan; the list is kept in
  `modernization_progress_log.md` (§5 "Before Phase 2").
* **Phase T's unfixed bugs are triaged before Phase 2** (§5 "Before Phase 2").
* **The sanitizer and clang builds stay manual**, not `ci_local.sh`
  configurations; run at the end of each phase and before a review pass
  (Phase 0 step 4).
* **The record of finished steps is `modernization_progress_log.md`**; this
  file keeps the plan, the status and what is left.

**Decided (maintainer, 2026-11-13):**
* **The rifle CI environments** (`ci_local.sh`'s SPICE/Boost clash) are
  deferred: low priority, to do eventually, not blocking Phase 2.
* **`Exception`'s `operator<<` is a free function in all three projects**
  (geocal done; framework and the skeleton each have a note).
* **The ABI changes batch 1 made on `maintain_1.28`** are accepted (a virtual
  function, new members; code compiled against 1.28 is rebuilt).
* **`-Wconversion` and `-Wfloat-conversion` are adopted** (Phase 2 item 5).
* **The MSP wrappers are not kept up to date.** The committed
  `bindings/python/msp_swig` files stay as they are until nanobind replaces
  them (Phase 6); regenerate them on rifle only when a test needs it.
* **`SQLiteShelf` and `shelve_dir` go with Phase 6's rename to `cxx_shelve`.**
* **The downstream repositories and the release are out of scope**: planned
  and done later, with no hand-off point; downstream uses an older version
  or `maintain_1.28` meanwhile, and this plan's results may be changed when
  that work starts (§5 "After this plan").

**Decided (maintainer, 2026-11-14):**
* **The real ECOSTRESS archives are extracted and kept in geocal**
  (`unit_test_data/golden/ecostress`, 7.7 MB, the size accepted), and their
  test lives in geocal.
* **geocal builds without ECOSTRESS**; the test is then skipped (reported as
  SKIP, with the one pure geocal archive still checked).
* **Review pass 1 is done now**, after Phase 2, as planned. Its fix plan's
  five decisions are all as recommended (`code_review_pass1_2026-11-14.md`
  §7.1): archive writes through a temporary file and a rename; negative
  sizes and a zero scale throw; six mechanical clang-tidy checks adopted;
  `create_subset_file` uses GDAL's library functions; the dead cache flag of
  `CameraRadialDistortion` is removed.
* **The ECOSTRESS C++ library is part of this plan** (`lib/` of
  `ecostress-level1`, 6,191 lines; `ecostress_modernization_assessment.md`):
  on the branch `geocal_2.0`, whatever geocal's phases need of it, so it
  compiles against geocal 2.0 and the archive test stays whole. Its
  bindings, python and PGEs are not: a later ECOSTRESS plan covers them, and
  ECOSTRESS doesn't have to work as a whole until then.
* **ECOSTRESS gets a branch `geocal_2.0`** (in `ecostress-level1`; Claude may
  create it and commit to it on frenchpeas, not push). It is created when a
  phase first needs a source change: the include for Phase 3 if a forwarding
  header isn't enough, the `boost::array` line for Phase 4, the pointer
  conversion for Phase 5. From then on `--with-ecostress-source` reads that
  branch's checkout, and `master` is left alone.

**Settled in the skeleton, carried over here (2026-11-07)** (these were
decided by the maintainer for the skeleton, which rehearses geocal; say so if
any should differ for geocal):
* **Phase 6 is nanobind.** The pilot worked and SWIG is gone there (§4).
* **Until Phase 6, rules come from the skeleton's last SWIG commit,
  `277b657`** (§5 Phase 0 step 4a); from Phase 6, from its current
  `cxx_python_rules/`.
* Blitz arrays with a nonzero base: saving throws (skeleton D1). Copying
  observers: deleted (D2). `#pragma once` in every header (D3).
* The in-memory serialization functions are renamed and the old names dropped
  (D8); the python XML string functions use `bytes` (D6).
* Free-threaded python is a long-term goal, not required (D9); thread safety
  is written down per class.
* ~~CI deferred until it can be set up on the JPL runner (D11).~~ Replaced
  2026-11-09: CI is a local script (below).
* Python 3.13 is the minimum from Phase 6 (D14; geocal's default env is 3.14.7, `env/gcc14` 3.13.7).
**Phase 7 (maintainer, 2026-11-17):**
* Phase 7 is split: 7a scheduled between review pass 2 and Phase 8 (GDAL RAII, pocketfft, `read_ptr` →
  `read_into`, the hardening measurement), 7b not scheduled, each item with its gate.
* pocketfft: the `Fftw2d*` names may change.
* `TiledFile::read_ptr` is not in 7a.3; Phase 8 takes it if its cache work wants it.
* HighFive is closed as not planned.
* The minimum compiler stays gcc 14 (§7.4); the 7b items needing gcc 16 wait.

**Still open:**
1. ~~**Downstream archive inventory.**~~ Done 2026-11-14 for ECOSTRESS
   (`ecostress_golden_archives_plan.md`): collection 2 `L1B_GEO_QA` files
   hold an `EcostressIgcCollection` and a `TiePointCollection`, collection 3
   files a scan mirror and a time table per scene; samples of each are in
   `unit_test_data/golden/ecostress`. No other producer of persisted
   archives is known.
2. ~~**When to cut `maintain_1.28`.**~~ Cut 2026-11-10. The backports:
   decided 2026-11-12 (below).
3. ~~**clang-format** adoption (§8.5)~~ Decided 2026-11-05: clang-format
   adopted, same configuration as the skeleton (§8.5, skeleton plan §5b).
4. ~~**Final Python module name** after nanobind.~~ Decided 2026-11-07:
   `geocal_cxx._bindings` (above).
5. ~~**`make check` tests the installed library** in conda/pixi builds
   installed into the env (§6.1). Pick a fix, try it in the skeleton.~~
   Fixed in the skeleton (ST.11, decision 18); geocal applies it in Phase 0
   step 9.
6. ~~**C++23 instead of C++20 in Phase 1.**~~ Decided 2026-11-07: yes (above),
   and moved to Phase 0 step 3a.
7. ~~**Do the skeleton's third fix plan before geocal's Phase 0?**~~ Decided
   2026-11-07: yes, at least T0–T2 (above).
8. ~~**Backport the Phase 0 step 9 bug fixes to `maintain_1.28`?**~~ Decided
   2026-11-07: yes (above). The step 9 table says what 1.28 gets per row
   (not the behavior-changing parts: deleted observer copies, the
   nonzero-base throw, Boost 1.84).
9. ~~**Old `.db`/`.json` shelves of C++ objects after Phase 6.**~~ Decided
   2026-11-07: a compatibility shim (above).
10. ~~**`shelve_dir` with `.db` deprecated.**~~ Decided 2026-11-09:
   `shelve_dir` goes when `SQLiteShelf` goes; until then it warns
   (`FutureWarning`). `shelve_show` stays (it reads `.xml`/`.bin`).
11. ~~**License of the python package.**~~ Decided 2026-11-09: `LICENSE`, BSD
   3-clause, is right; `setup.py` fixed the same day (license `BSD-3-Clause`,
   version `2.0` from `configure.ac`; `1.26.1` was the maintenance branch's).
12. ~~**The MSP wrappers.**~~ Decided 2026-11-13: left until Phase 6 (above).
13. ~~**When `SQLiteShelf` and `shelve_dir` go.**~~ Decided 2026-11-13: with
   Phase 6's rename (above).
14. ~~**A release and downstream phase.**~~ Decided 2026-11-13: out of scope
   (above; §5 "After this plan").
15. ~~**`-Wconversion`.**~~ Decided 2026-11-13: adopt (above).
16. ~~**The ECOSTRESS sources for the archive test in Phases 5–6.**~~ Decided
   2026-11-14: a branch `geocal_2.0` of `ecostress-level1` (above).
17. ~~**The HDF4 path of the AirMSPI readers**~~ (2026-11-15, Phase 3 rifle
   run: the test data was regenerated as HDF5, so nothing tests HDF4 input
   any more). Decided 2026-11-15 (maintainer): keep the path. It probably
   won't be used again, but old historical data may still need it. A small
   HDF4 test file may be made for it; that has to happen on rifle, the only
   machine that builds the AirMSPI classes (open items table).
18. ~~**`array<AutoDerivative<double>, 3>` in python during Phase 4**~~
   (2026-11-15, §0.9). Decided 2026-11-15 (maintainer): as recommended,
   SWIG's `std_array.i` class under a new name, with typemaps through
   `ArrayAutoDerivativeDouble_1` as the fallback (Phase 4 step 4). It lasts
   only until Phase 6.
19. ~~**Hardening flags for release builds**~~ (Phase 7a.4, measured 2026-11-20; log). Medians of 10 rounds on
   frenchpeas, change from today's release build (`-O2`, the env's `-D_FORTIFY_SOURCE=2 -fstack-protector-strong`);
   round to round noise is about ±1% (test run) and ±1–3% (tie points):

   | | `_GLIBCXX_ASSERTIONS` | `-fhardened` | `-fhardened`'s rest, no assertions |
   |---|---|---|---|
   | `geocal_test_all`, serial (40.6 s) | +0.3% | +1.6% | −0.1% |
   | tie point grid, 20 x 20 (1.98 s) | −1.6% | +0.9% | +3.7% |
   | resampler steps (10 timings) | −1.0% to +1.0% | −1.6% to +0.8% | −3.4% to +0.1% |

   (The third column is `-ftrivial-auto-var-init=zero -fstack-clash-protection -fcf-protection=full`. Its tie
   point number above `-fhardened`'s, which includes the same flags, suggests code layout noise of a few percent.)
   **Recommendation:** add `-D_GLIBCXX_ASSERTIONS` to release builds (in `configure.ac`, beside what
   `--enable-debug` does): no measurable cost, and an out of range `operator[]`, `front()` on an empty container
   and the like abort with a message instead of reading wrong memory. It doesn't change the ABI, so downstream
   builds without it still link. `-fhardened` is also under the suggested 2%, but most of what it adds over the
   env (auto-var zeroing, stack clash probes, CET) guards against attacks on a program reading hostile input,
   which is not geocal's use; and it needs the env's `-D_FORTIFY_SOURCE=2` removed. Suggest not adopting it.
   **Decided (maintainer, 2026-11-20):** as recommended: `_GLIBCXX_ASSERTIONS` in release builds, not
   `-fhardened`. Done the same day (`GEOCAL_ASSERT_CPPFLAGS` in `config/m4_local/geocal_checks.m4`; release note).

---

## 11. For framework and the skeleton (added 2026-11-13; Phase 2's rows 2026-11-14)

framework's plan was synced with geocal on 2026-11-12 (its §13.1–13.3), and
the skeleton's `framework_prototype_plan.md` (P1) carries geocal's Phase 1
findings back. This section lists what geocal found **after** that sync, and
the few earlier things neither picked up. Details are in
`modernization_progress_log.md` under the dates given. Both plans point here.
When a later geocal phase finds something for either, add a row here in the
same commit. framework's sessions read only these files, not the memory of geocal's sessions, so lessons recorded
only in memory (preferences, working practices) must be copied here too; check the memory index at each
phase end (the standing rules, "Current state and open items").

### 11.1 For framework

| From geocal | Log entry | What framework does with it |
|---|---|---|
| gcc's `-fsanitize=vptr` and long `e << ...` chains on a member `operator<<`: compiles that take hours | 2026-11-13, sanitizer build | Already noted there (`exception_operator_vptr_note.md`; FT0 and F1 step 6): make it a free function before the first sanitizer build |
| **Setting up a clang build against conda's gcc libstdc++:** compiler flags in one-word wrapper scripts (conda's pkg-config wrapper runs `basename $CC`); that wrapper adds the system's `.pc` files when `CC` isn't a target triplet, which mixed the system HDF5 and glibc into the link; a `blitz/llvm/bzconfig.h` shim forwarding to the gnu one | 2026-11-13, clang 22 build | F0 step 5. CMake's `pkg_check_modules` goes through the same wrapper, so check which `hdf5` and `gsl` it found before trusting the build |
| **What clang reported that gcc didn't:** a defaulted destructor on derived exception classes deprecates their implicit copy (`-Wdeprecated-copy-with-dtor`); locals shadowing a static member; sign conversions through `size_type`; `auto_derivative.h` defining `BZ_HAVE_IEEE_MATH` when Blitz's config already does | same | F1 step 3. framework's `fp_exception.h` has `virtual ~Exception() throw() {}`: when F1 step 6 rewrites it, give the derived classes no destructor. Check its `auto_derivative.h` for the same clang-only define |
| **A test that compared two exceptions made on different lines** failed only in the debug build, where the printed stack traces have line numbers | 2026-11-13, sanitizer build | F1 step 6's tests: compare an exception with itself, or compare `what()` without the trace |
| **Golden archives differ between machines** for anything that comes out of a least squares fit or a solver (`RsmLowOrderPolynomial` joined two others as `fresh_write_machine_dependent`): reading the golden file is checked everywhere, the fresh write only where it was made | 2026-11-13, rifle checks | F0 step 6 already expects BLAS dependent entries; expect the same between machines, and give the corpus a way to mark them from the start |
| **A second machine found what the first couldn't:** code built only there (MSP) had a test that had never run; a test compared `warning.filename` with `__file__`, which differ under an installed-test run with a relative path; the local CI script needed a clean environment (`env -i`), an explicit channel path, and not several new environments at once (the shared package cache raced) | 2026-11-13, rifle checks, both parts | FT and F0 step 4: run the whole suite once on the JPL machine early, not only at the end; the `ci_local.sh` notes apply as they stand |
| **A bug triage with 81 rows was worked off in one day** once each row had an outcome (fix now, fix with a named phase, accept and document, delete). A fix that needs the old wrappers was not made in SWIG; it waits for the bindings phase with its xfail as the reminder | `bug_triage_2026-11.md`, progress table | F0 step 9a |
| **Backporting 105 fixes by hand** took a day. Each port was checked by running its new test against the unfixed installed library first (it must fail). It changed the ABI in three places (accepted). It found two bugs in the old release nobody had reported, and one more (`DirChange`'s throwing destructor) only when built with the old compiler. The old branch's doxygen settings put anonymous-namespace functions into SWIG docstrings SWIG then couldn't parse: use `static` functions in ports | 2026-11-13, backport batch 1 | F0 step 9a's backport offer: the cost per fix is small while the code is close, and the old compiler has to be in the check |
| **`std::stacktrace` costs:** first trace +59 MB and 200 ms in a debug build, +25 MB and about 130 ms optimized, nothing after; the symbol hiding (`--exclude-libs`) checked in three builds | 2026-11-13, Phase 1 item 6 leftovers | F1 step 6: nothing to change; the table is the expected size (framework's library is larger) |
| **`-Wsign-conversion` by script:** gcc's SARIF ranges, what they get wrong (macros, direct initialization, compound assignment), and the plain `-fsyntax-only` pass after each round | 2026-11-12 | F1 step 3 has this from §13.2; the log entry is the full method |
| **A plan review after each phase** found stale status in a dozen places, four leftovers with no owner and a missing release phase (§0.7 here) | — | §1 rule 8 covers owners; add the review to the phase-end stop |
| **The second plan review** (after Phase 2, §0.8) found that the plan's "Next" skipped its own review pass, and that a downstream source the tests compile breaks two phases earlier than the open item said | — | The same phase-end review; check "what is next" against the phase overview, not against the last status line |
| **Boost → `std` swaps, what differed from "mechanical"** (geocal Phase 2 item 2): `std::filesystem`'s `path::string()` returns a copy, so a getter returning `const std::string&` from it dangles; there is no `unique_path` (`mkstemp`); string to number went to one function over `std::from_chars` that keeps `lexical_cast`'s rules (whole string, sign, `inf`/`nan`, throws), and one python test matched Boost's message text; the old time code used `mktime`, so the local time zone took part in UTC arithmetic; code that only compiles in a configuration nobody builds (no SPICE) was checked by compiling the file with a shim config header, and had a bug | 2026-11-13, Phase 2 item 2 | F2 (`lexical_cast`, `filesystem`, `posix_time`/`gregorian`): the same checks; one commit per library made each easy to bisect |
| **`boost::noncopyable` → `= delete` lost constructor docstrings:** doxygen lists the deleted copy constructor, `doxy2swig.py` wrote an empty docstring for it, and SWIG keeps the last one for a name. Found only by the API snapshot diff at the end of the phase. `swig_rules/doxy2swig.py` now skips deleted functions. `cppcoreguidelines-special-member-functions` then asks for a destructor on the classes the base had hidden | 2026-11-13, Phase 2 item 4 and end of phase checks | F2 (`noncopyable`, 11): take geocal's `doxy2swig.py` change first; diff the API snapshot |
| **`BOOST_FOREACH` → range-for:** the one case that differs is a reference into a temporary in a chained call (`f().g()`); list the range expressions and look. `performance-for-range-copy` and `-Wrange-loop-construct` then find the copied loop variables | 2026-11-13, Phase 2 item 4 | F1 step 5 did the conversion; check it for chained calls if that wasn't done |
| **Compiled Boost libraries:** `--as-needed` had already dropped some from `NEEDED` while they were still on the link line; Boost.Process v2 uses `boost::filesystem` unless `BOOST_PROCESS_USE_STD_FS` is defined (header only before Boost 1.88, a compiled library from 1.88) | 2026-11-13, Phase 2 item 3 | F2's last step: check with `readelf -d`, not the link line |
| **Blitz next to other libraries:** `blitz/tau.h` defines a function-like macro `CT`, which breaks Boost.Geometry's headers when Blitz is included first (keep Boost.Geometry in a `.cc` behind a pointer); an empty `blitz::Array` has a null data pointer and `resize` adds an offset to it (UBSan); `boost::multi_array` zero fills and Blitz doesn't | 2026-11-13, Phase 2 items 1 and 2, end of phase checks | F2's single `geometry` use; anything that moves storage to Blitz |
| **`-Wconversion` by script:** 149 warnings, one real bug (a `double` cached in an `int`). Warnings measured before a hand edit have stale columns, and the script garbled two lines: measure again after any hand edit | 2026-11-13, Phase 2 item 5 | F1 step 3 |
| **The coverage build kept objects and `.gcno` files of deleted sources**, and gcovr's merge then failed. `script/coverage.sh` deletes them after building | 2026-11-13, end of phase checks | Take `coverage.sh` from geocal at `10703ee0` or later |
| **A check that was failing before the phase started** (`check_engine_names.py`, from triage work) was only seen at the end of phase run: `check_all.sh` wasn't run at the baseline | same | Run the whole `check_all.sh` at each phase's baseline, not only the tests |
| **Real downstream archives as a test** (`ecostress_archive_check`, `ecostress_golden_archives_plan.md`): archives taken out of production files, the downstream classes compiled from the downstream source tree if configure finds it (SKIP otherwise), stand-in files for the production paths an archive names, and the expected bytes taken from the old release, not from the current build. The old release and the 2.0 branch wrote identical bytes | 2026-11-14 | F0 step 6: do the same with archives refractor-muses has written, if any are kept; the downstream sources are also an early compile check of every API change |
| **Review pass 1** (`code_review_pass1_2026-11-14.md`): the analyzer and a wide clang-tidy run found no bug; what did were probes at the boundaries, each in its own process: a `de_DE` locale built with `localedef` into a scratch directory and `LOCPATH` (numbers written with `snprintf` and read with `strtod` were silently wrong), negative sizes (a blitz array with a negative extent is a segmentation fault), copies of half-built objects (null pointer members), archive reads of missing and damaged files | 2026-11-14, review pass 1 | Review pass 1 there: the same probes. `grep -rn "strtod\|atof\|sscanf\|snprintf\|std::stod\|std::to_string" lib` finds the locale dependent conversions; framework writes numbers into HDF5 attributes and Lua configuration the same way if it uses these |
| **Applying clang-tidy fixes one check at a time from one export garbled two files:** the offsets of the later checks were for the file before the first check's fixes and the reformat. Apply all exported fixes in one `clang-apply-replacements` run, or export again after each | same | F1 step 5 |
| **`readability-make-member-function-const` is wrong for this kind of code:** it asks for `const` on a setter that changes state through a pointer member, and on a function that writes a file | same | Leave it off; apply its right findings by hand |
| **The `.pc` file had no `-pthread`**, and a downstream compile with strict `-std=c++23` stopped in Blitz's thread safety check (the library's own build gets the flag from `AX_PTHREAD`) | 2026-11-14 | Check what framework's `.pc` or CMake config exports once it builds as strict C++23 |
| **GSL → Eigen and Boost (geocal Phase 3):** to get GSL's answers back, not just a root: least squares with GSL's power of 2 column balancing and SVD truncation at machine epsilon (coefficients then agree to 1e-14); the N-D solver is Eigen's `HybridNonLinearSolver` (the MINPACK method GSL's hybrids use), but GSL stops at the first point with sum \|f\| below the residual while Eigen stops on step size and runs several iterations per `solveOneStep`, so the residual test goes in the functor adapter (returning -1 stops Eigen; the functor must be `const`, with mutable state); with that, ground coordinates were identical in every bit. Side by side meant: the installed old build against the new library preloaded (`LD_PRELOAD`), plus scratch programs calling both libraries; a rank deficient test matrix isn't a fair comparison of two truncated SVDs. `config/m4_local/ac_eigen.m4` gives `-isystem` | 2026-11-14, Phase 3 | If framework uses GSL (its own GPL issue), the same mapping; take `ac_eigen.m4` and `geocal_eigen.h` (Blitz ↔ Eigen) |
| **The env update to python 3.14, Boost 1.92 and gcc 16:** `multiprocessing` defaults to `forkserver`, so code that relies on `fork` (pools created at a script's top level, workers writing into a shared `np.memmap`, `Process` subclasses with unpicklable state) failed or would silently lose output; gcc 16 gives a false `-Warray-bounds` through a temporary `shared_ptr` with a null deleter (`our_shared_ptr::reset`); the env's automake moved from 1.17 to 1.20, so the committed autotools files had to be regenerated once | 2026-11-14, env update and the two entries after it | framework's python: ask for `get_context("fork")` where it relies on fork. Its own move to python 3.14 and gcc 16 will meet the rest |
| **Before the pointer conversion (geocal plan review after Phase 4, §0.10):** in a maintainer mode build with SWIG found, every wrapper depends on its `.h` and `.cc`, so the first make after the script runs SWIG over every module and rewrites the committed wrappers, and `--without-swig` doesn't prevent it (`HAVE_SWIG` stays true with a fake `SWIG`, so the make fails instead); `--cpp-only` coverage still ran `make all` and `make install`; sources that only a python module compiles (geocal's `msp.cc`) and programs outside `lib/` aren't in the C++-only check; the env's installed package keeps working against the old library | 2026-11-15 | Before framework's `std::shared_ptr` step (if its bindings break for a window as geocal's do): take geocal's `configure.ac` fix or build without maintainer mode, list what the C++-only check doesn't compile, and don't read pytest results in the window |
| **Before the bindings phase (geocal plan review after Phase 5, §0.11):** the converter, written against the skeleton's 20 `.i` files, stopped on geocal's (two-parameter templates, `%define` blocks, `#ifdef` and `%rename` before a class, enums); the copy of the rules library would have undone fixes made in geocal's copy; the env change that adds nanobind removes the installed SWIG package, the last thing that can produce a per test baseline and a comparable API snapshot on a machine that has only counts; a snapshot of docstrings can't be compared across generators; 71% of the python tests to match were written in the test expansion, a few against SWIG's own library | 2026-11-16 | Before framework's F-phase for bindings: run the converter over all 324 `.i` files early (a dry run takes a second) and fix it in the skeleton; write the per test results and a names-level API snapshot on every machine while the SWIG build is still installed; keep the list of tests that test SWIG itself |
| **The bindings phase, as it went (geocal Phase 6, 2026-11-16 to 2026-11-19):** a test by test comparison of the junit results against the last SWIG run, with a file of expected differences each naming its reason (`script/compare_pytest.py`, `script/phase6_pytest_expected.txt`, `phase6_intended_changes.md`), was what made a change of generator over 2,000 tests reviewable. What the tests passed and the reviews found: nanobind's overload resolution picks a bound `int` overload for a float array in its converting pass, so a float image was truncated on `write` (the rules library now refuses float to integer arrays); python subclasses of director classes couldn't be constructed; no object could be weakly referenced or take new attributes (`dynamic_attr` with `is_weak_referenceable` on every root class). A probe's factory that skipped classes it couldn't build reported "clean" over half the classes | log 2026-11-16 to 2026-11-19; `code_review_pass2_rereview_2026-11-18.md` §4, §8 | framework's bindings phase: the per test comparison from the start; take the skeleton's rules library after it has geocal's re-review changes (§11.2); a probe prints the classes it skipped |
| **Finding and fixing bugs was one of the most valuable parts of geocal's modernization (maintainer, 2026-11-19), and needs its own phase in framework's plan, not only a review at the end of a phase.** It found more real defects than the code changes did. Phase T fixed about 40 library bugs; the bug triage had 81 rows; 105 fixes went back to 1.28 in the first backport batch, with four batches since. Review pass 1 found locale, copy and crash bugs at the boundaries. Review pass 2 found 3 regressions that lost or falsified data with no error (a file left unflushed by a held array, a NaN least squares fit returning zeros, an empty fit crashing), 86 crashing calls in 29 classes, and 6 broken programs in `bin/` (by running mypy over them). Its re-review found a float32 image `write` silently truncated to integers, 3 more regressions, and about 30 unchecked sizes and indexes that read outside arrays (most also in 1.28). Most were found by probes, not by reading code or by clang-tidy (the wide clang-tidy and analyzer runs found nothing in either pass). What worked: every bound class called with degenerate and then type-correct arguments, each call in its own process, also under ASan/UBSan; the same lines run under the old and the new release; reviewers that hadn't written the code (a separate session). geocal now has Phase 10 for the rest (`bug_finding_plan.md`: finding only, the fixes after it) | `code_review_pass1_2026-11-14.md`, `code_review_pass2_2026-11-18.md` and its re-review `code_review_pass2_rereview_2026-11-18.md` (§8 of each: what the fixes found), `bug_finding_plan.md`; log 2026-11-18 and 2026-11-19 | **Consider this in framework's plan:** give bug finding its own phase, modeled on geocal's Phase 10 and its probes (`script/bug_hunt/` once Phase 10 moves them there). Run it after the bindings phase, and at the baseline too, so old bugs are told apart from regressions. Plan for its fix plans and backports. Have the review passes and the bug phase done by a session that didn't write the code. **refractor-muses** (python only; it uses framework) should get the same treatment, as its own piece of work outside framework's plan. Being python only makes it simpler: no sanitizer builds and no binding layer. It needs the typed-argument and old-against-new probes, mypy over its scripts (which found 6 broken programs in geocal), hypothesis-style generated input, and a check of the expected values in its tests |
| **How long the full check takes, and where the time goes (maintainer, 2026-11-24):** by Phase 8 a full check (seven builds: gcc 15, gcc 14, clang, `-Werror`, no serialization, ASan+UBSan, TSan; plus install and the python tests) took about 2.5 hours, and the clean rebuilds of five of them were about 105 minutes of it. A clean build only adds catching build-system staleness (a stale generated file, an object of a deleted source, a configure change), which C++ edits don't cause; automake's dependency tracking rebuilds what a header change touches. So the check after each commit group became incremental, with `--clean` kept for changes to `.am`, `configure.ac`, m4 or the scripts, the end of a phase step, and before a rifle run. Correct testing stays first: nothing was dropped, only the rebuilds. The sanitizers can't share one build (the compilers refuse ASan with TSan: each needs its own shadow memory layout), but UBSan goes in the ASan build at no cost. Also: two builds started at once in one build directory race on the dependency files (`mv: cannot stat .Tpo`), which looks like a compile failure; and a test binary not relinked after a header change (`make all` doesn't relink the test program) hangs on the old layout | log 2026-11-24 (Phase 8 step 8.5, group 9); `phase8_threading_plan.md` (checks rule) | Plan framework's full check the same way from the start: list its builds and time each step once, run per-change checks incrementally and clean at milestones, put UBSan with ASan and TSan on its own. Give the check script one switch for clean versus incremental instead of editing it, and never edit it while it runs (bash reads the script as it goes). Build the test program explicitly with the library |
| **Tests skipped by the environment, not by design (2026-10-25):** importing OpenCV (`cv2`) prepends the conda lib directory to `LD_LIBRARY_PATH`; on a machine whose `/bin/sh` links a newer libreadline, every `subprocess(..., shell=True)` after that failed, `cmd_exists()` became false, and 40 tests skipped themselves with no error. Nothing failed, the skip count just grew. `tie_point_collect.py` now restores `LD_LIBRARY_PATH` after `import cv2` (CLAUDE.md gotcha 8) | 2026-10-25 (frenchpeas setup) | Record the expected skips per machine with their reasons (framework's F0 already lists tests that never run) and compare the count after every env change, not only the failures. If framework or refractor-muses imports `cv2`, restore `LD_LIBRARY_PATH` the same way. A test that skips when a tool is missing should say which tool |
| **Tool upgrades are for the new findings (maintainer, 2026-10-25):** after ruff grew its default rules (10 → 681 reports), pinning the old rule set was offered and refused: the point of the upgrade is to find new issues and fix them. A rule is turned off only where the code is deliberately right, with a comment saying why; unsafe autofixes are checked by hand (`%d` → `{:d}` raises on floats) | 2026-10-25 | The same for framework's ruff, mypy, clang-tidy and compiler upgrades: fix the findings in the code |
| **Working practices for the Claude sessions doing the work:** (1) a wait loop that looks for a process with `pgrep -f PATTERN` matches its own shell (the pattern is in its command line) and never ends; this happened several times. Run long commands in the background and wait for their exit, or wait on a PID or a file the command writes. (2) A shell with one project's pixi env active leaks it into another project's build: a maintainer mode `config.status --recheck` baked geocal's flags into the skeleton's Makefile. Run other projects' builds through `env -i`. (3) `cp` is aliased to `cp -i` on the maintainer's machines, so scripts use `/bin/cp -f`. (4) Don't edit sources while a build or check runs on them, and never edit a running bash script (bash reads it as it goes). (5) Builds of two sessions in one build directory race (see the full check row); give each session its own builds or take turns | 2026-11-10, 2026-11-16, 2026-11-24 | Put these in framework's `AGENTS.md` or CLAUDE.md before its sessions start, not after each has been hit once |
| **Upstream code is fixed where it is found (maintainer, 2026-11-15)**, in geocal's copy (the shared m4 in `config/m4`, the rules library, anything vendored), each time said in the report and added to §12's reminders with the files and the repository to push to; the pushes come at the end of the plan. Work made on the home machine reaches the JPL machine by a `git pull` run there (the firewall lets ssh out, not in), so before each rifle check, list the branches (geocal, ECOSTRESS, the 1.28 backports) that rifle must pull | 2026-11-15; §12 | framework: keep a reminders section like §12 from the start, and a line in each rifle handoff naming the branches to pull |
| **Threading (geocal Phase 8, from steps 8.1 to 8.5; update at 8.10):** (1) Prove each fix: run the new test against the old code under TSan, where it must report the race, then the new code clean. (2) TSan can't see inside libraries that aren't instrumented (GDAL, PROJ), so the tests also compare answers bit for bit with a serial run and check object identity (every thread gets the same cached object; per thread copies are distinct). (3) Lazy caches in `const` functions were the main source of races. Either lock them or fill them eagerly; eager is better when filling has side effects. In group 9 a lazy fill constructed an observer, which registers with a shared observed object through an unlocked `push_back`, and a per object lock couldn't cover two objects sharing that observable (`subset()`). Look for `const` functions and `const` factories that construct observers. (4) Eager filling moves errors earlier (construction, loading). Decide what loading does: geocal keeps loading and throws the stored error when the bad entry is used, so an archive can be loaded and repaired. Make setters exception safe (build the new state first, then swap). (5) A `const` function that changes state through `const_cast` and puts it back isn't shareable: make it non-`const`. (6) GDAL's coordinate transformations aren't thread safe: clone one per thread (`PerThread<T>`), and give the spatial reference `AssignAndSetThreadSafe` (GDAL 3.10 or later). (7) A reviewer who didn't write the fix found real problems three rounds running in one group | `phase8_threading_plan.md`; log 2026-11-22 to 2026-11-24 (8.5 groups 1 to 9) | framework's F8, if done: the same proof per fix and the same identity checks. framework serializes its observer lists (its plan, Phase F4 step 5), so the observer-construction race and the load behavior apply directly |
| **A targeted lint before a full check runs it the way the full check does (2026-11-24, Phase 8.6 group 1):** clang-tidy run on just the changed `.cc` files, without check_all's `--warnings-as-errors='*'` and `--config-file`, passed. The full check then found 5 errors, most in a changed header (reported through every file that includes it), plus a clang-only warning and a test that didn't compile in the build without serialization. Each failed full check costs hours | log 2026-11-24 | Give framework one script for the targeted pre-check with the same flags and build variants as the full check (at least the header findings, the clang build and the no-serialization build for any new test file), so the quick check can't pass what the full one fails |
| **Relative file names in archives without changing the directory (geocal Phase 8 step 8.7, 2026-11-25):** a load that changed the process's current directory hid every place that opened a file by the name as written; removing it found more (a memory map, sidecar XML lookups, per frame images) than the inventory of saved names did. The design that worked: each object keeps the name as written and the resolved path (`ArchivePath`), resolved when it is made against a per thread archive base directory, saved relative to a per thread write directory comparing physical paths, absolute for a string write (pickles, copies); the archive format unchanged; python classes and python subclasses' pickled state use the same object | 2026-11-25, Phase 8.7 groups 0 to 5 | framework's serialization (F-phase for threads): add the base and write directories with the rules library update, then grep for every open of a member file name and use the resolved one; run the tests with no directory change before converting class by class, so the list of failures is the inventory |
| **Timing a change to a hot path (geocal Phase 8 step 8.8):** (1) build the reference and the change the same way: a library from the normal maintainer mode build against one built separately showed +11 % on cases the change doesn't touch; (2) even built alike, code layout moves untouched cases by about +-6 % between builds, so a 5 % criterion is at the noise floor, and the timing needs untouched cases to read the change against; (3) a per pixel read is about 7.5 ns, so anything per call counts: `std::this_thread::get_id` and a `thread_local` in a shared library are each a function call (+16 % here), the thread pointer register (`__builtin_thread_pointer`) is one instruction; (4) time before fixing: the baseline found a `FlushCache` per area read that made small reads of a compressed file 500 times slower than needed | 2026-11-26, Phase 8.8 groups 0 and 1 | framework's performance work: export each commit (`git archive`), configure both alike into their own prefixes, link one small timing program against each, run them alternately (several runs of 10 rounds, medians), and include cases the change doesn't touch |
| **Threading a per pixel path (geocal Phase 8 step 8.8):** (1) a `shared_ptr` returned by value inside a per pixel loop (an accessor such as `igc->image()`, or `position_cf()`) is an atomic count on a control block every thread shares: invisible serially, it held `image_coordinate` to 1.10x at 2 threads (1.95x once taken once per call); (2) without a profiler, find contention by scaling: check the machine first (a pure compute loop, 1.97x at 2 threads), then swap parts for simple stand ins (`SimpleDem`, a memory image, a geodetic map) and time each per pixel call alone from 1, 2, 4 threads; (3) a shared tile cache costs a per pixel thread lookup: a "last hit" check first made the common case free (+10 to +15 % down to about 0); (4) a cached fill tile that overlaps a real file makes results depend on read order once it is shared; (5) a pattern for a callback that may fill a shared cache entry: run it with nested parallel calls made serial (`RunSerially`) | 2026-11-26, Phase 8.8 groups 1 to 5 | framework's threading phase: grep for by value `shared_ptr` accessors used in loops before marking a class; keep the per pixel path inline for the serial case; build the timing so the parts can be swapped |
| **Threading algorithms (geocal Phase 8 steps 8.9, 8.10):** (1) profile with `perf` (`pixi exec --spec linux-perf`, `--call-graph dwarf`; no frame pointers) before guessing: the per pixel cost of a threaded `IgcMapProjected` was in UTM conversions (a `shared_ptr` copy per point, and a lat/lon round trip, each GDAL transform taking GDAL's global PROJ context lock); (2) a python loop with one C++ call per item (SBA equations, tie point matching) gains twice from a batch C++ entry point: the serial run drops the python overhead (2x), and the batch splits over the pool (5x at 8 threads); keep the batch's arithmetic the same as python's (`* (1/sigma)`, not `/ sigma`) so results stay bit for bit; (3) scratch members (`mutable` work arrays in matchers) are cheaper to make per call locals than to clone the object per thread; (4) a lock added to a low level call (the VICAR RTL) can invert with an existing lock taken around its callers: run TSan over the callers' suites, which found it; (5) a result that differs by 1e-11 between two objects on the same projected file makes "same result at any thread count" tests compare runs of one object | 2026-11-26, Phase 8.9 and 8.10 | framework's threading phase: same order (profile, batch, then threads); TSan over the callers whenever a lock goes into shared low level code |
| **Third party libraries thread on their own:** GDAL 3.10 started reading VRT sources in threads by default (`VRT_NUM_THREADS=ALL_CPUS`); the JPL VICAR plugin wasn't thread safe, so reads failed or silently gave wrong pixels (EMIT, ECOSTRESS; fixed in vicar-gdalplugin 1.14 with a process wide RTL lock, and with `VRT_NUM_THREADS=1` in geocal's `create_subset_file`). geocal's own thread safety marking didn't help: it only governs geocal's threads | 2026-11-26, Phase 8.9 (EMIT's VRT/VICAR note, `gdal_3_10_to_3_13_review.md`) | Read the NEWS of a dependency's version jump for new default threading; check every non thread safe plugin or driver framework loads (its own GDAL drivers, if any) |
| **A wheel with a renamed libstdc++ (geocal Phase 9):** renaming the bundled `libstdc++` (and every bundled library, with a hash, as auditwheel does) isn't enough: `libstdc++` and C++ code mark template statics (`std::num_put<char>::id`, Boost.Serialization singletons) `STB_GNU_UNIQUE`, which the dynamic linker merges by name across the whole process. With matplotlib or scipy imported first (their C++ extensions load the system gcc 8 `libstdc++` on RHEL 8), geocal's gcc 16 `libstdc++` used the system's locale facet ids and segfaulted writing an archive. Fix: change every `STB_GNU_UNIQUE` in the bundled files to `STB_GLOBAL` (one byte per `.dynsym` entry; `script/repair_wheel.py`); python loads extension modules `RTLD_LOCAL`, so they resolve within the package. framework's 2026-11-17 container test loaded only numpy and h5py (C), so it didn't see this. Also: pip makes a wheel's script executable only from a full `st_mode` (`S_IFREG \| 0755`) and with a `#!python` first line; `auditwheel repair` refuses a gcc 16 build for every manylinux tag, so the repair is a script of our own | 2026-11-27, Phase 9 | framework's wheel (plan §16.5): use geocal's `script/repair_wheel.py` (the plan says one file should serve both), and import a C++ extension package (matplotlib, scipy) before the package in its container test |
| **An env update is where third party changes arrive (geocal, after the VRT/VICAR problem):** keep the previous env (lock and directory), build the same commit in both, run a characterization suite in each (pixel digests and numbers of reads, subsets, coordinate conversions, SPICE, HDF5, the downstream command lines) and compare; before adopting the update, diff `pixi.lock` and read the release notes of every changed package geocal calls, for new defaults (threading), removed options and numeric changes. Until the scripts exist, do the review by hand, as `gdal_3_10_to_3_13_review.md` did. Test data with formula values (exact truth) catches silent wrong values that a crash test doesn't | 2026-11-27, Phase 10 F14 (`third_party_testing_plan.md` sections 4 and 7; CLAUDE.md gotcha 11) | Follow the same procedure at framework's env updates (its third party libraries: GSL, OpenBLAS, HDF5, LIDORT); a6 left `env_update_third_party_checks.md` in refractor-framework for the maintainer |

### 11.2 For the skeleton

P1 of its `framework_prototype_plan.md` already covers `.clang-tidy`, the
two serialization macros, the Blitz copy rule and `[[maybe_unused]]`. Not
yet there:

| From geocal | State in the skeleton (checked 2026-11-13, `4922e97`) | Change |
|---|---|---|
| `Exception::operator<<` as a free function | Member form, `lib/skeleton_exception.h` line 134; noted in its §0 | As its note says. It matters there now: the skeleton's `ci_local.sh` has an `asan` configuration |
| A warning test that compares `x.filename == __file__` fails under `make installcheck` with a relative test path | `python/tests/unit/cxx_shelve_test.py` line 294 does this (and its `.sample`) | Compare resolved paths, as geocal's `sqlite_shelf_test.py` now does; regenerate the sample |
| `CC`/`CXX` with spaces break conda's pkg-config wrapper, which then also adds the system's `.pc` files | `script/ci_local.sh` `clang` configuration sets `CC="clang-22 $tc"` | Wrapper scripts, and `PKG_CONFIG` pinned to conda's files. The skeleton has fewer pkg-config dependencies, so it may not have failed yet |
| `afids_common.m4` always adds `/opt/afids_support/lib/pkgconfig`, so on a machine that has it a build in a conda env can take SPICE (and then Boost headers) from there | Same file (`config/m4/afids_common.m4`, line 100) | Don't add it when `CONDA_PREFIX` is set, or put it last. This is geocal's deferred rifle CI item; the fix belongs in the shared m4 and comes back with the next copy |
| One `TESTS` entry per suite and a run directory per test case (Phase 0 step 7): found four tests that read another test's files; `make check` went from about 55 s to 20 s | Not there (one test program run) | Optional: worth it for the autotools flavor projects start from; framework takes it from geocal directly (prototype plan §2) |
| `script/coverage.sh` and gcovr | Not there (prototype plan P4 says it comes from geocal) | Copy when P4 is done |
| A phase-end check on a second machine, and a plan review at each phase end | — | For its `implementation_plan.md` §0 if the skeleton gets another round of phases |
| Anonymous-namespace functions reach the docstrings when doxygen has `EXTRACT_ANON_NSPACES = YES` | `doxygen_nanobind.cfg` has `NO` | Nothing to do; keep it `NO` |
| Deleted functions in the docstrings (geocal Phase 2, 2026-11-13) | `doxy2nanobind.py` already skips them (`is_deleted`; checked 2026-11-14, `e82e739`) | Nothing to do |
| `GEOCAL_SPLIT_INSTANTIATE(...)`: the explicit instantiations of a class template's `save`/`load` without naming the engine (variadic, as a template's name has commas) | `skeleton_serialize_support.h` has `SKELETON_SPLIT_IMPLEMENT` only | ~~Add it when a sample has a serialized class template; geocal's `HdfOrbit` needed it~~ Done 2026-11-16 (skeleton `cc41fb7`) |
| `.clang-tidy`: `modernize-use-starts-ends-with`, and `modernize-use-std-numbers` with `DiffThreshold: 1e-10` (the default flags test data near 1/pi) | Neither is in its `.clang-tidy` | Add both, so the two files can be the same again after geocal's Phase 6 |
| `script/coverage.sh` deletes objects whose source is gone | Not there yet (P4) | Copy from geocal at `10703ee0` or later |
| `serialize_function.cc`: read errors name the file (the `if(!is)` check after `IstreamCompress` can't fire: the stream's state is the filter chain's, not the file's), and `serialize_write` goes through a temporary file and a rename (geocal review pass 1, 2026-11-14) | Its `InputFile` already checks that the file opened (checked 2026-11-14). Not there: a damaged, empty or wrong kind of archive still gives Boost's "input stream error" or `std::bad_alloc` without the file name, and `OutputFile` writes the destination directly | ~~Take the `catch` clauses of geocal's `read_file` and `OstreamCompress::create_temporary` (`swig_rules/lib/serialize_function.cc`), with the tests in `generic_object_map_test.cc`; they come back to geocal with the Phase 6 copy~~ Done 2026-11-16 (skeleton `cc41fb7`, with the tests) |
| `.clang-tidy`: `modernize-use-emplace`, `modernize-min-max-use-initializer-list`, `modernize-use-scoped-lock`, `readability-container-size-empty`, `readability-redundant-*` | Not in its `.clang-tidy` | Add them, with the two from Phase 2 |
| An empty `blitz::Array` and `resize`: an offset added to a null pointer (UBSan) | Its `asan` configuration would report it; no known site | Only if a sample resizes an array to an empty range |
| `afids_common.m4`'s "is CXX on the system" check tested the whole `$CXX`, which `AC_PROG_CXX` may have extended with `-std=gnu++11`; with `CXX` given as a full path (geocal's werror, noser and asan builds) configure stopped with "Could not find a c++ compiler" once gcc 16 made autoconf add the flag (2026-11-14) | Same check in `config/m4/afids_common.m4` line 14 and `config/m4_local/skeleton_common.m4` line 17 (checked 2026-11-14, `e82e739`) | Test the first word, `${CXX%% *}`, as geocal's `afids_common.m4` now does; the shared m4 comes back with the next copy |
| `our_shared_ptr::reset` built a temporary `shared_ptr(r, null_deleter())` only for the director check; gcc 16 gives a false `-Warray-bounds` through it (2026-11-14) | `cxx_python_rules/lib/serialize_shared_ptr.h` line 99 has a `null_deleter()` temporary too | ~~If its gcc 16 build warns there, use a non-owning aliasing `shared_ptr` (empty owner), as geocal now does~~ Done 2026-11-16 (skeleton `cc41fb7`) |
| `env/Makefile`: `make update-env PIXI_LOCKED=no` fails, because make exports the variable and pixi 0.83 reads `PIXI_LOCKED` itself (2026-11-14) | Its env directory has no `Makefile` (checked 2026-11-14) | Nothing, unless it copies geocal's: take the `unexport PIXI_LOCKED` line with it |
| **Phase 4 (2026-11-15), `std::array` in SWIG:** `%python_attribute_std_array` was an alias of the boost macro, whose setter raises `RuntimeError` for a wrong length; geocal's copy now returns `std::array` and has a separate setter (`_v_NAME_set`, not an overload, which would make it a `TypeError`) through the argument typemap, so a wrong length is a `ValueError` and the member is left alone. Also: an array of a type numpy can't hold works with SWIG's own `std_array.i` next to the numpy typemaps; `std::ptrdiff_t` arrays need their own typemaps (no numpy converter); a non-const `std::array&` output argument needs an `OUTPUT` typemap, or python can't call the function | The skeleton is on nanobind; its last SWIG copy (`277b657`) has the alias | Nothing for the skeleton's nanobind code. For a SWIG project that takes `swig_rules` from geocal or `277b657` (framework): take geocal's `swig_boost_array.i` and `swig_boost_array_inc.i` |
| **Phase 5 (2026-11-16):** geocal's ruff (FURB167, FURB188) flags `script/boost_to_std_ptr.py`: `re.M` → `re.MULTILINE`, the `.sample`/`.in` suffix strip → `str.removesuffix`. Behavior unchanged (same dry run totals) | The skeleton's copy has the old spelling | ~~Take geocal's copy, so the two files are the same again~~ Done 2026-11-16 (skeleton `cc41fb7`) |
| **Phase 5 (2026-11-16):** `script/make_compile_commands.py` (so `make lint`) found no source file in a maintainer mode build: make runs the rules that remake the Makefile even under `-n`, and with `-B` that reruns aclocal and automake, which fails, so no compile line is printed. Fixed with `-o Makefile`. (Also ruff: import order, `max` for `sorted()[-1]`.) | The same file (`script/make_compile_commands.py`) without `-o Makefile` | ~~Take geocal's copy~~ Done 2026-11-16 (skeleton `cc41fb7`; the skeleton's copy also drops `-Werror` for clang, so geocal takes the skeleton's back in Phase 6) |
| **Phase 6 preparation (2026-11-16, §0.11): `i_to_nanobind.py` on geocal's 227 `.i` files.** The reader stops on class templates with two parameters (`template<class A, class B> class X`), `%define ... %enddef` blocks and a forward declaration of a class template; a class with `#ifdef SWIGPYTHON` / `%rename(...) X::y;` in front of it is lost; a `%python_attribute_std_array` whose element type is a template argument fails when written; `%template` of a non-type parameter (`TiledFileBase<2>`) or of a type that isn't one of the project's templates (`blitz::Array<AutoDerivative<double>, 1>`, `boost::math::quaternion<...>`) has no template; enums and `%rename` become `HAND CONVERT`; `boost::shared_ptr` survives in some output | The converter handles the skeleton's 20 files | ~~Fix each with a test, before geocal's Phase 6 step 3; framework's 324 files will have the same~~ Done 2026-11-16 (skeleton `70d612f`, `11b4d01`): no error, 341 classes, 77 `HAND CONVERT` (`%pythoncode`, `%extend`, the bytes and index array typemaps, three library templates, msp's `%exception`, a 2-D C array member); `CXX_PYTHON_RULES_NB_OVERRIDE_REFS` for the 46 overrides with reference arguments |
| **The same review: no sample** of an enum, a `%rename`d name, a two-parameter class template, a class derived from a `std::vector` of pointers, or python operators (`__truediv__`, `__neg__`, comparisons) | — | ~~Samples for the ones a new project would meet (enum, rename, operators)~~ Done 2026-11-16 (skeleton `11b4d01`, `binding_patterns_sample.h`): enum, rename, operators, two-parameter template |
| **The same review: the copy back to geocal.** geocal's Phase 6 copies `cxx_python_rules/` | None of the rows above that change `serialize_function.cc`, `serialize_shared_ptr.h`, `serialize_support.h.sample`, `script/` is in the skeleton yet (its code is as of 2026-11-09) | ~~Take them before geocal's Phase 6 step 1 (Phase 6 "Before starting" 3), and the shelve shim rehearsal of geocal's Phase 6 "Pickles and shelves"~~ Done 2026-11-16 (skeleton `cc41fb7`; the shim `a8b7ebe`, a stub `skeleton_swig` package) |
| **The same review:** is the skeleton's nanobind code tested on python 3.14 with gcc 16 and Boost 1.92 (geocal's default env)? Its locks are python 3.13; the canary's record names only the C++ tests | — | ~~Build and run its python tests in geocal's `build-pixi` env; record it~~ Done 2026-11-16 (log): passes in a copy of geocal's env plus nanobind 3.1 |
| **Review pass 2 (2026-11-18):** `to_numpy` keeps `self` alive only for a view of memory blitz doesn't own (a copy doesn't keep a file open); `abstract_init` for abstract classes with a trampoline; §3.13: `director_load` hands python an unconstructed object and leaves a `pending_director` entry if construction or the `__dict__` update throws (not changed in geocal) | The skeleton has step 7's keep-everything form, no `abstract_init`, the same `director_load` | Take geocal's `blitz_array.h` and `cxx_python_rules_nb.h` changes with tests; fix §3.13 there (with a test whose `__dict__` can't be restored), then geocal copies it back **Done 2026-11-21:** the skeleton took geocal's files (its `c4970bf`) and fixed §3.13 there: the python object is a reference until the C++ object is constructed and its state restored (nanobind's trampoline constructor needs the python object first, so "construct before taking ownership" would abort), and `DirectorReadScope` drops unclaimed `pending_director` entries; geocal copied it back in `f05fe07ca` with tests (`orbit_derived_test.py`) |
| **The re-review of pass 2 (2026-11-19):** `blitz_array.h` refuses float or complex to integer/`bool` array conversion (a float array picked a bound `int` overload and was truncated); `std_array.h` returns read only arrays; `unhashable`; `override_result` and nanobind's `NB_OVERRIDE_NAME`/`NB_OVERRIDE_PURE_NAME` redefined so a wrong override result names the override; `dynamic_attr` with `is_weak_referenceable` on every class without a nanobind base (also `bind_vector`) | The skeleton converts float to int, returns writable `std::array` copies, gives `std::bad_cast`, and its converter (`i_to_nanobind.py`) writes `dynamic_attr()` alone | Take the four header changes and their tests; `i_to_nanobind.py` to write `nb::is_weak_referenceable()` with `nb::dynamic_attr()` |
| **Phase 10 F1 (2026-11-19), finding 12:** `register_exceptions` gives the python `RuntimeError` an attribute `cpp_exception` holding the C++ exception object, which can't be pickled. A library error raised in a `multiprocessing` pool reaches the parent as `MaybeEncodingError`, with the real message lost (SWIG delivered the `RuntimeError`) | The skeleton's `cxx_python_rules_nb.h` has the same `register_exceptions` | **Done in geocal (fix plan 1, 2026-11-19, `503b34b2`):** `exception_pickle(c)` in `cxx_python_rules_nb.h` gives the bound exception class a `__reduce__` that rebuilds it from its message (no stack trace), so `cpp_exception` pickles, copies and crosses `fork`/`spawn` pools and `ProcessPoolExecutor` (checked by the finder). Copy `exception_pickle`, its call in the exception binding, and the test (`bug_hunt_fix1_test.py::test_library_error_*`) to the skeleton |
| **Phase 10 fix plan 1 (2026-11-19), findings 1 and 2: an object holding a C++ reference to another** (`MaterialDetect`'s distance images, `RasterImageTileIterator`) read freed memory once python dropped the owner. `nb::keep_alive` doesn't work for these: with `nb::new_` it also applies to `__init__`. The fix is in C++: the holder keeps `std::shared_ptr<const GenericObject> owner = Ri.weak_from_this().lock()` (empty for an object not owned by a `shared_ptr`, which then works as before). The finder checked it for an object constructed, returned from C++, unpickled, subclassed in python, and handed to a C++ holder | The skeleton's samples have no class that holds a reference | Note the pattern in its developer notes for a sample that holds a reference; nothing to copy now |
| **Added to the skeleton's plan (2026-11-20, by the a6 session; staged there, not committed):** its `implementation_plan.md` §0 block "Open (2026-11-20, from geocal)" and `framework_prototype_plan.md` step P11. (1) Sync `cxx_python_rules/` geocal → skeleton: at geocal `4d8f69aa1` / skeleton `50c06c7` eight files differ (332 lines) and `stub_postprocess.py` is only in geocal; it covers the rows above from review pass 2 on. (2) P11: `script/bug_hunt/` made project independent, each tool tested on a planted bug, run on the skeleton first; framework's bug-finding phase copies it. (3) A decimal-comma locale configuration in its `ci_local.sh`. (4) Two checks from findings 21 and 19: the converter reports a name bound twice in one class (method then property), and an archive whose `load` throws, under the leak check | Staged in the skeleton | Done when the `cxx_python_rules/` diff is empty or each difference has a reason in both plans. The skeleton session tells geocal before (1) starts |
| **The sync of 2026-11-21 (skeleton `c4970bf`, `156d817`, `4513b08`; its `claude_notes/geocal_rules_sync_2026-11-21.md`):** besides §3.13, `Range` and `rational_int` lacked `dynamic_attr`/`is_weak_referenceable`; `stub_postprocess.py` dropped the type arguments of evaluated annotations; a new `check_binding_names.py` (a name bound twice in one class: finding 21 and `Camera.number_band`, finding 24); archives and `Exception` text in the classic locale (finding 25, found by its decimal comma CI configuration) | Done there, with tests | **Done in geocal 2026-11-21:** `f05fe07ca` (the sync), `b549df2e3` (finding 24, `_v_number_band`), `8179815a6` (finding 25). `diff -r` of the two `cxx_python_rules/` shows only geocal's `DirChange`. Still to come: `check_binding_names.py` in `check_all.sh` (with finding 21's fix), the skeleton's `Range` constructor checks (its bug_hunt P11) and `chmod +x doxy2nanobind.py`. geocal has no nanobind base at a non-zero offset (the skeleton's `CameraLike` sample did): checked 2026-11-21, the one candidate, `RsmAdjustableParameterB`, has `RsmAdjustableParameter` at offset 0 (`RsmBParameterDesc` is a virtual base) |

Still true and not new: until geocal's Phase 6, geocal copies only from the
skeleton's last SWIG commit `277b657` (Phase 0 step 4a), so none of the
skeleton changes above come back to geocal before then.

## 12. Reminders for the maintainer (added 2026-11-15)

Things only the maintainer can do, kept here so they aren't lost. Remind
the maintainer of these at each phase end until they are done.

**Upstream code may be changed in place (maintainer, 2026-11-15).** While
working this plan, fix code that belongs to an upstream repository where
geocal has a copy, as needed: the shared autoconf m4 (`config/m4`,
`autoconf-repo`), the rules library (`swig_rules`, from cxx-python-rules /
the skeleton), and anything else shared or vendored. Each time: say so in
the report to the maintainer, and add an item below naming the files and
the upstream repository. The maintainer does the push and the copies to
other repositories.

* **Push the shared m4 changes upstream, then copy them to the other
  repositories** (maintainer, 2026-11-15: eventually, not now; remind at
  the end of the plan, together with the next item). `config/m4` is a git subtree of `autoconf-repo`
  (`config/m4/README.md`; this checkout has no `autoconf-repo` remote yet).
  geocal has changed it since the last copy:
  * `afids_common.m4`: the "is CXX on the system" check tests the first
    word of `$CXX` (2026-11-14, `89ba560f`).
  * `-R<dir>` replaced by `-Wl,-rpath,<dir>` (2026-11-15) in `ac_carto.m4`,
    `ac_hdfeos5.m4`, `ac_msp.m4`, `ac_mspi_shared.m4`, `ac_search_lib.m4`,
    `ac_spice.m4` and `ac_vicar_rtl.m4` (and a comment in `ac_boost.m4`).
    `-R` is libtool's flag, so a `.pc` file or a plain gcc or clang link
    that gets these variables fails ("unrecognized command-line option
    '-R'"); `-Wl,-rpath,` works with libtool, gcc and clang, and gives the
    same RPATH (checked with `readelf -d libgeocal.so`).
  * `ac_blitz_threadsafe.m4` (new in geocal, Phase 0 step 9; from the skeleton's
    `SKELETON_BLITZ_THREADSAFE`): its warning says that geocal's `thread_safety()` is then `NOT_THREAD_SAFE`
    for every object and the tests expecting `THREAD_SAFE` fail (2026-11-25, Phase 8.6, a6's group 4 review).
    That sentence is geocal's: drop it, or make it generic, for the other repositories.
  * `ac_nanobind.m4`: `--with-python-stable-abi=DIR`, which sets `NB_PYTHON_CPPFLAGS` (the python headers in DIR
    and `Py_LIMITED_API` for their version) and `NB_STABLE_ABI_PYTAG`, and the conditional `NB_STABLE_ABI`
    (2026-11-27, Phase 9, the abi3 wheel). Goes with the `nanobind.am` change in the next item.
  * Push with `git subtree push --prefix config/m4 autoconf-repo master`,
    then `git subtree pull` in each repository that has the subtree: on
    frenchpeas `cxx-python-skeleton` (and `maintain_1.28`, if the fixes
    are backported); on rifle check framework and the other AFIDS
    repositories.
* **autoconf m4: `ac_spice.m4` for conda-forge's `cspice`** (2026-11-28, the env update to the new afids packages;
  `claude_notes/env_update_2026_11_28_cspice.md`). conda-forge's `cspice` has its headers in `include/cspice` and a
  shared `libcspice.so`; the local spice package had them in `include/` with a static library. Push upstream with
  the other m4 changes. (`aa00b359c`.)
* **cxx-python-skeleton: the stable ABI flags in `nanobind/nanobind.am`** (2026-11-27, Phase 9). geocal's copy,
  `cxx_python_rules/nanobind/nanobind.am`, compiles nanobind's core and the module with `$(NB_PYTHON_CPPFLAGS)`
  instead of `$(PYTHON_CPPFLAGS)`. It needs the `ac_nanobind.m4` change above (which defines
  `NB_PYTHON_CPPFLAGS`, equal to `$(PYTHON_CPPFLAGS)` unless `--with-python-stable-abi`), so push both together;
  a repository that takes one without the other compiles the module without the python headers.
  The same file also has `nb_python_flags.stamp`, which recompiles the core and the module when those flags
  change (a build switched to the stable ABI kept objects compiled without it, and the mixed module hung in
  nanobind's type lookup).
* **After the m4 push: the carto and vicar-rtl repositories, then the
  afids channel** (maintainer, 2026-11-15: eventually; remind at the end
  of the plan). Pull the
  updated `config/m4` into the afids-carto and vicar-rtl repositories, then
  rebuild afids-conda-channel. (Their `carto.pc` and `vicar-rtl.pc` no longer
  have rpaths: vicar-rtl `3ae50d3`, afids-carto `fdad20a`, 2026-11-28, so the
  packages need rebuilding; geocal strips rpaths from `geocal.pc` either way.)
* **autoconf m4: conda package build leaks and pkg-config rpaths** (2026-11-28, from rifle's
  `claude_notes/conda_build_configure_leaks.md`, done with the afids-repo session, which has the same changes as
  afids-repo `313d518`, `2c20133`, `8584529`, `9e7a754`). New `afids_search_dirs.m4` (`AFIDS_SEARCH_DIRS`: in a
  conda package build only `$prefix $PREFIX` are searched, never `/opt/afids*` or the system); `ac_search_lib.m4`
  (the search dirs, static `.a` accepted, the first module's prefix, and `-Wl,-rpath` added for the non-system
  `-L` directories of a library found through pkg-config, outside conda builds); `ac_hdf5.m4` (`hdf5_cpp hdf5_hl
  hdf5`, since conda's `hdf5.pc` has only `-lhdf5`); `ac_spice.m4` (`-isystem`, conda-forge layout through
  `AC_SEARCH_LIB`); `afids_common.m4`, `ac_hdfeos5.m4`, `ac_boost.m4`, `ac_msp.m4`, `ac_mspi_shared.m4`,
  `ac_afids.m4`, `ac_afids_data.m4`, `ac_vicar_gdalplugin.m4`. geocal's and afids' `ac_search_lib.m4` are
  identical; push with the other m4 changes. Also `geocal.pc` has no rpaths in 2.0 (configure strips them; ECOSTRESS's
  `afids_location.m4` adds its own), and `maintain_1.28` writes them as `-Wl,-rpath` (`172bf7d7c`). The leak fixes are ported to `maintain_1.28` too (`a83963ac6`): push both branches.
* ~~**libblitz build 1002**~~: done 2026-11-15 (in the channel, pinned in
  `env/`). Still to do: the `env/osx` lock, on a Mac (it doesn't pin
  libblitz; macOS Blitz always had the llvm header).
* ~~**rifle's MSPI-Shared edits are not committed**~~ Done 2026-11-15
  (committed by the maintainer). (2026-11-15, Phase 3
  rifle run; `~/Local/MSPI-Shared` on rifle, its own repository):
  `libboost_system` removed from its `Makefile` (Boost 1.92 has none),
  `cleanup_polygon` in `Support/src/simplify_polygon.cc` for GEOS 3.15,
  gcc 16.2 paths in `libtool.local` (backups `*.bak_p3`). Review and commit
  them there; `build-mspi-shared` depends on them.)
* ~~**rifle needs a pull after this merge**~~ Done 2026-11-15 (pulled,
  env updated). (2026-11-15: `develop_2_0` on
  frenchpeas now has the rifle run merged with the `geocal.pc` and libblitz
  1002 commits, so rifle's `develop_2_0` should fast-forward to it before
  the next rifle work (then `make update-env`: libblitz 1002).)
* **`swig_rules` was changed in place (Phase 4, 2026-11-15):**
  `swig_rules/include/swig_boost_array.i` (`%python_attribute_std_array`
  with its own setter, raising `ValueError`; the `Array_double_N` and
  `Array_bool_20` instantiations removed) and `swig_boost_array_inc.i`
  (the wrong length message). Its upstream is the skeleton's SWIG era
  rules (`277b657`), which the skeleton itself no longer uses (it is on
  nanobind), so there is nothing to push unless another SWIG project
  (framework) takes its rules from there; §11.2 has the row.
* **ECOSTRESS `geocal_2.0` has new commits** (Phase 4, `1f54a6c`, the two
  `std::array` lines, which rifle pulled for the Phase 4 run; Phase 5,
  `4ebd7c1`, the script over `lib/`, 2026-11-16). Not pushed; rifle has
  `4ebd7c1` (Phase 5 rifle run).
* **`swig_rules/lib` was changed in place (Phase 5, 2026-11-16):**
  `serialize_shared_ptr.h` (`std::shared_ptr`, `noexcept` for
  `BOOST_SP_NOEXCEPT`, `<memory>`, a comment on the unchanged archive
  format), `weak_ptr_serialize_support.h` (a comment), and the script's
  conversion of the rest of `swig_rules/lib`. Its upstream is the
  skeleton's SWIG era rules (`277b657`); the skeleton did the same
  conversion in its S4 (`760c38d`) and is on nanobind now, so as for
  Phase 4: nothing to push unless a SWIG project (framework) takes its
  rules from there. Phase 6 replaces `swig_rules` anyway.
* ~~**Before rifle's Phase 5 run**~~ Done 2026-11-16 (rifle had the commits; both builds reconfigured). (Plan review after Phase 4, §0.10): rifle
  needs a pull of `develop_2_0` (with the tags, `git pull --tags`:
  `swig-final`, the last SWIG commit `10c6204d`, is a local tag on
  frenchpeas) and of ECOSTRESS `geocal_2.0` (`4ebd7c1`), and its two builds a reconfigure with
  `--without-swig` (which only works with the `configure.ac` fix of
  2026-11-15). `maintain_1.28` has backport batch 3 (`dde7e622`,
  2026-11-15), so it needs the same pull.
* ~~**rifle: don't run `make update-env` before its SWIG baseline is written**~~
  Written 2026-11-16, ISIS run included (Phase 6 "Before starting" 1); `make
  update-env` on rifle after its next pull. The old reminder:
  (plan review after Phase 5, §0.11). rifle's installed `geocal` is the last
  SWIG build, and the only place the MSP, ISIS, AirMSPI and JPL data tests
  can still be run under SWIG. Phase 6 "Before starting" 1 writes its per
  test results (with `--run-manual` for ISIS, cubes in place) and a
  names-level API snapshot from it; the env update for nanobind removes
  the package. rifle needs a pull of `develop_2_0` first for the snapshot
  script.
* **The skeleton gets commits from geocal's Phase 6 preparation** (converter
  fixes, geocal's rules library fixes, the shelve shim, samples; §11.2), on
  its `modernize` branch, not pushed. Done 2026-11-16 (`cc41fb7`..`0df7688`; the reminder about the
  skeleton's own stage-only rule is the next item).
* **The skeleton has new commits on `modernize`** (2026-11-16, for geocal's
  Phase 6 "Before starting" 3: `cc41fb7`, `70d612f`, `a8b7ebe`, `11b4d01`,
  `0df7688`), committed as the geocal plan says although the skeleton's own
  `CLAUDE.md` says to stage only. Not pushed. They include changes to its
  `cxx_python_rules/` (the rules library, the converter,
  `cxx_python_rules_nb.h`, `_nanobind_support.py`), which is a subtree of
  `cxx-python-rules`; the skeleton's rule is not to push it there.
  Phase 6 steps 1 and 2 added `d02d4fc` (the open error says "for
  reading") and `bb389fe` (`serialize_shared_ptr.h` with geocal's lint
  changes), the same kind.
* **Phase 6, upstream edits** (2026-11-16, not pushed): geocal's
  `config/m4` (a subtree of the shared m4 repository) has a new
  `ac_nanobind.m4`, copied from the skeleton's; ECOSTRESS `geocal_2.0` has
  `eb9f34b` (two dead `SWIG_MAPPER_NAMESPACE` defines removed; rifle pulls
  it). The skeleton's `cxx_python_rules/cxx_python_rules.am` names the
  skeleton's own variables (`libskeleton_la_SOURCES`, `skeleton_cxx`), so
  geocal can't include it and lists `cxx_python_rules/lib` in
  `lib/lib.am`; worth making it project neutral before framework copies it.
* **geocal's rules library copy has a fix the skeleton lacks** (Phase 6
  step 7, 2026-11-17, not pushed): `cxx_python_rules/nanobind/blitz_array.h`
  makes a numpy view returned from a method keep `self` alive
  (`NumpyViewOwner`), since a blitz array can wrap memory the object frees
  itself (`neverDeleteData`) and the view then read freed memory. Copy it
  to the skeleton's `cxx_python_rules/` (with a test there), and from there
  to cxx-python-rules when the skeleton's rules go upstream. Step 8 added
  more of the same kind: `cxx_python_rules_nb::cxx_bases` (a class's C++
  bases that aren't its nanobind base, in `_cxx_bases`) and
  `nanobind/stub_postprocess.py` (C++ bases, `GenericObject` through
  `register_type`'s `_cxx_generic_object`, python added members, vector
  arguments, `_v_` property types; `NB_STUB_*` variables), run by
  `nanobind.am` after stubgen with `-P`. Review pass 2 (2026-11-18) changed
  the step 7 fix and added more: `to_numpy` keeps `self` only for memory
  blitz doesn't own (`BlockMember`; `3051bb11`), so a held copy no longer
  keeps a file open; `cxx_python_rules_nb::abstract_init` (`7f9d8773`), an
  abstract class with a trampoline that raises `TypeError` unless
  constructed as a python subclass; the unchecked array conversion
  documented (`a262b5b9`). Pass 2's §3.13 (`director_load` not exception
  safe) is to be fixed in the skeleton first and copied back (§11.2 row).
* **`stub_postprocess.py` skips enum classes** (Phase 8 step 8.6 group 1, 2026-11-24, not pushed; geocal's
  `cxx_python_rules/nanobind/stub_postprocess.py`, which was identical to the skeleton's before this).
  `add_python_members` took the `enum` module's functions that nanobind puts in a module level enum's
  dictionary for methods our python added, so the stub's `array_local_edge_handle` (and the new `ThreadSafety`)
  listed `_generate_next_value_`, `__new__`, `__str__`, `__repr__`. Also `nanobind.am`: the stub depends on
  `stub_postprocess.py`, so a change to it remakes the stub. Copy both to the skeleton's `cxx_python_rules/`.
* **The archive write directory** (Phase 8 step 8.7, 2026-11-25, not pushed; geocal's
  `cxx_python_rules/lib/serialize_function.{h,cc}`): `archive_write_directory`, `set_archive_write_directory`,
  `ArchiveWriteDirectory` and `archive_save_path`, the write side of the per thread archive base directory.
  `write_file` sets the directory of the file being written (string writes leave it as it is: empty at the top
  level); an object saves a relative file name unchanged if it still names the same file from there, otherwise
  relative to it comparing physical paths, or absolute with no write directory or only the root in common (a6's
  review). Copy to the skeleton with a test (geocal's are in `archive_path_test.cc`), together with the removal of
  the "GEOCAL ONLY" `DirChange` when 8.7 removes it. geocal's `ArchivePath` (`lib/GeoCalCore/Support/`) is the
  per class part; the skeleton might want it too. Group 5 (8.7, not pushed) also: `DirChange` removed from
  `serialize_function.cc`; `set_archive_base_directory` stores an absolute directory (an empty one stays empty);
  `serialize_read_binary_generic_string(Data, Base_dir)` leaves the base as it is for an empty `Base_dir`;
  `pickle_serialization_dir` (`cxx_python_rules_nb.h`) records no directory inside a write with a write directory;
  `_nanobind_support.py`/`__init__.py`: `archive_write_directory_scope`; the README paragraph on relative names;
  and geocal's `lib/serialize_function_nb.cc` binds `set_archive_write_directory`, `archive_write_directory` and
  `archive_save_path` (the skeleton's copy of that file needs the same).
* **The 2.0 env manifests no longer use `afids-development-tools`**
  (2026-11-17, `0070e53b`, not pushed): env/linux, env/gcc14, env/newest and
  env/osx list its dependencies instead, without `swig` (and without `gsl`,
  which still comes through `afids-carto`), so SWIG is out of the locks. The
  locks lost only `afids-development-tools` and `swig`. The metapackage's
  pins (python 3.14.7, numpy 2.5.2, Boost 1.92) are now held only by the
  locks: on an unlocked update Boost stays (the afids packages need it), but
  python and numpy may move. env/osx is edited but not solved (its compiler
  package names are a guess), like its missing Eigen. Each machine needs
  `make -C env update-env` and `make install` after pulling it.
* **Evaluate `afids-development-tools` in the other repositories that still
  name it** (maintainer), and whether to remove the metapackage completely:
  the geocal 1.28 line (`maintain_1.28` env/linux, env/osx; it still needs
  swig), ecostress-level1 (env/linux/pixi.toml, requirements.txt; its
  `geocal_2.0` branch should follow geocal), maia-misc-tools (pixi.toml), and
  afids-conda-package itself (the recipe, Manifest_linux.yml,
  Manifest_osx.yml, pommos/meta.yaml, pixi-osx, Makefile, README). The
  skeleton and framework don't use it.
* **The tag `nanobind-1`** (`f5aa9bdf`, 2026-11-19) is local on frenchpeas, like `swig-final` and the Phase T
  tags. rifle gets it with `git pull --tags`; push it with the branch.
* **The re-review changed the rules library again** (2026-11-19, not pushed): `cxx_python_rules/nanobind/
  blitz_array.h` (float or complex to integer/`bool` arrays refused), `std_array.h` (read only arrays),
  `cxx_python_rules_nb.h` (`unhashable`, `override_result`, nanobind's `NB_OVERRIDE_NAME` and
  `NB_OVERRIDE_PURE_NAME` redefined) and `i_to_nanobind.py` (writes `is_weak_referenceable`). Copy them to the
  skeleton with their tests (§11.2 row), then cxx-python-rules.
* **Phase 10 fix plan 1 changed the rules library too** (2026-11-19/20, not pushed): `cxx_python_rules/nanobind/
  cxx_python_rules_nb.h` has `exception_pickle` (`503b34b2`, §11.2 row for finding 12), and `df60c1bb` dropped a
  redundant `typename` in it (clang-tidy). Copy with the re-review's changes above.
* **Phase 11 (fix plan 2, step P1) changed the rules library** (2026-11-29, not pushed):
  `cxx_python_rules/nanobind/cxx_python_rules_nb.h` has `copy_const_ref_v` and a `type_caster` specialization
  for it: a property getter returning a `const T&` of a bound `GenericObject` class that can be copied gives
  python a copy, not nanobind's default `reference_internal` view (geocal finding 112). Copy it to the skeleton
  with a test there (a `const&` getter, a set, the saved value unchanged; `f *= 2` doesn't write through), §11.2
  row, then cxx-python-rules. geocal's `script/check_binding_sweeps.py` (the sweep for what the rule doesn't cover,
  and for output arguments) could go with it, as `check_binding_names.py` did. Also (finding 94, `af97a5311`):
  `cxx_python_rules/nanobind/nanobind.am` distributes `py.typed` (`dist_pkgpythoncxx_DATA`) and the six nanobind
  headers (`EXTRA_DIST`), so a `make dist` tarball builds; `cxx_python_rules.am`'s `install-python-2` names the
  renamed target.
* **Phase 11 (fix plan 2, step P3, finding 115) changed the rules library** (2026-11-29, not pushed):
  `cxx_python_rules/lib/blitz_mdspan.h` has `is_c_contiguous(blitz::Array)` (the strides say C order, contiguous,
  ascending), and `to_blitz`'s comment says its result keeps blitz's default (C) storage order whatever the strides,
  so `ordering()` and `isStorageContiguous()` don't say whether `data()` is in C order (true for a Fortran order
  or transposed numpy array). `lib/blitz_array_serialize_support.cc.sample`'s `row_major` tests `is_c_contiguous`
  (an archive of a member that kept a Fortran order numpy view was transposed). D4's other option, `to_blitz`
  setting the storage order from the strides, was not taken: `copy()` keeps the storage order, so every copy of
  a Fortran array would then be Fortran order, and code handing `copy().data()` to C would break. Copy to the
  skeleton with its test there (a Fortran order and a transposed array through a C++ function that uses `data()`
  and through a pickle), §11.2 row, then cxx-python-rules. geocal's own `to_c_order_const` (`blitz_c_order.h`)
  uses it too.
* **Phase 11 (fix plan 2, step P12, finding 76) changed the rules library** (2026-11-30, not pushed):
  `cxx_python_rules/lib/serialize_function.cc` checks the end of an XML archive before making the
  `xml_iarchive` (`xml_archive_end_ok`: the top object's end tag, then `</boost_serialization>`, white space
  only between and after). boost doesn't check the top level end tag, so an archive that lost it was read and
  the archive's destructor then threw (`windup`), which ended the process. `serialize_read_generic_string`
  raises `std::runtime_error`; `serialize_read_generic` reads the (decompressed) file into memory first and
  raises with the file name. Copy to the skeleton with a test there (geocal's is
  `generic_object_map/xml_archive_lost_top_end_tag`), then cxx-python-rules.
* **Backport batch 6** is on `maintain_1.28` (`b3e5c188`, 2026-11-20, frenchpeas, not pushed), after batches 4 and
  5 (`10e2f0de`, `4a3ba257`). Rifle can pull it with `develop_2_0`.
* **The env has `hypothesis` and `pytest-randomly`** (2026-11-19, `5654708e`; rifle updated it in its third
  run). Other machines need `make -C env update-env` and `make install`.
* **The VICAR GDAL plugin reads numbers with `atof`** (Phase 10 F1 finding 11, 2026-11-19): its
  `vicar-gdalplugin/src/vicar_file.cc` is an old copy of geocal's `vicar_file.cc`, from before geocal's locale
  fix, so under a decimal comma locale every VICAR file read through GDAL gets a truncated map corner. Another
  repository: fix it there (geocal's `string_to<T>` or `std::from_chars`), then rebuild the afids package.
* **Phase 9's wheel outside JPL** (maintainer, 2026-11-17: later): the wheel
  carries GDAL's chain (LGPL and other terms); FFTW is gone (Phase 7a.2).
  Decide what giving it outside JPL needs before it leaves JPL.
* **Branches reach rifle by a pull from rifle**, never a push from
  frenchpeas (JPL's firewall allows ssh out, not in). On 2026-11-15 rifle
  pulled `develop_2_0`, `maintain_1.28` and ECOSTRESS's `geocal_2.0`; later
  commits on frenchpeas need the same pull before the rifle checks.
* **Move pocketfft to afids-conda-package** (maintainer, 2026-11-20: later, no hurry). Phase 7a.2 vendored
  `pocketfft_hdronly.h` in `thirdparty/pocketfft/` because conda-forge has no package for it. Make a pocketfft
  package in afids-conda-package (header only, the `cpp` branch; the vendored copy is commit `4d865cba`), add it
  to the env manifests, and switch geocal to it. In geocal: `geocal_pocketfft.h` keeps the configuration macros;
  the `-isystem $(srcdir)/thirdparty/pocketfft` line in `geocal.am` becomes the env's include directory (or a
  configure check); remove `thirdparty/pocketfft` and its `EXTRA_DIST` lines; update `README.developer`,
  `CLAUDE.md` (Key Dependencies) and the release note "FFTW replaced by pocketfft".
* **The skeleton has staged plan changes to commit** (2026-11-20, from the a6 session, at your request):
  `../cxx-python-skeleton/claude_notes/implementation_plan.md` §0 (block "Open (2026-11-20, from geocal)") and
  `framework_prototype_plan.md` (new step P11). Staged, not committed (its CLAUDE.md). §11.2 has the row.
* **framework's plan, §11 table, P5 row** still says the RT interface `.i` files "must convert with no hand work";
  framework's 2026-11-19 decision reversed that (noticed by the a6 session, not changed). Fix it there.
