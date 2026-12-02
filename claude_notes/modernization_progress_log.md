# GeoCal modernization: progress log

**What this is:** the record of the finished steps of `cpp_modernization_and_library_plan.md` ("the plan"): what
was done, when, the measurements, what each step found and why some things were left as they are. The plan
itself keeps only what each step is for, a one-line status, and what is left.

**How to use it:**
* When a step of the plan is finished (or partly), add a dated entry here under its phase and step number, and
  update the one-line status in the plan and its "Current state and open items" block.
* Entries are a record: don't rewrite old ones. If one turns out to be wrong, add a dated correction.
* Machine paths: `CLAUDE.md` "Machine-Specific Notes". Phase T's record is in `test_expansion_plan.md` and
  `test_expansion_notes.md`.

**Contents:** the text of the plan's Phase 0 and Phase 1 sections as they stood on 2026-11-12 (commit
`bf16da84`), moved here unchanged when the plan was split. They mix the original instructions for each step
with the "Done" notes added as the work went, so "the plan below", "as planned below" and similar phrases in
them refer to text in this file. Section references (§3.2, §8.3, ...) are to the plan. Phase 0 steps 1, 2, 3,
3a, 3b, 4 and 5 were never given a "Done" note in that text; their commits are all dated 2026-11-10 ("Phase 0
step 1: README says which branch serves which systems", "Phase 0 step 3a: require C++23", "Phase 0 steps 3
and 3b: minimums (gcc 14) and canary (gcc 16) environments", "Phase 0 steps 4 and 5: sanitizer and debug check
options, golden archives"), and the plan's condensed Phase 0 has their status.

---

## Phase 0: Baseline and safety net (as of 2026-11-12)
1. **Create the maintenance branch:** `master` → `maintain_1.28`. It stays
   C++17, keeps the current dependencies, and gets bug fixes only; any
   feature it needs is implemented on 2.0 first and backported. Document in
   the README which branch serves which systems. **The step 9 bug fixes are
   backported to it** (decided 2026-11-07, §10), so it must exist by the first
   backport at the latest. Each backport is a re-port by hand, not a
   cherry-pick: `lib/` was reformatted with clang-format only on `develop_2_0`
   (for example, `blitz_array_serialize_support.cc` differs by 515 lines), and
   `maintain_1.28` is C++17 for gcc 11.2 (no `ends_with`, no format-string
   `Exception`). The step 9 table says what 1.28 gets for each row.
2. Do a clean build and run all tests in the pixi env; record the baseline.
   **First recreate the build env from the committed lock**, so the baseline
   matches what the env files describe. On frenchpeas (2026-11-07) the build
   env is older than `env/linux/pixi.lock`: it has conda-forge's
   `libblitz-1.0.2-h9c3ff4c_3`, while the env files ask for the afids build
   (`1.0.2.*`, build `*_1000`, locked as `libblitz-1.0.2-hb0f4dca_1000`).
   * **Done on frenchpeas, 2026-11-08:** the build env was updated from the
     committed lock with `make -C env update-env` (added that day). It has
     the afids `libblitz-1.0.2-hb0f4dca_1000`, so the blocker below is
     resolved. The C++ baseline still needs a clean build and test run.
   * Recreate it with `make -C env recreate-env`, from a fresh shell. That
     copies `env/linux/pixi.{toml,lock}` into the build directory (filling in
     the local afids channel, `../afids-conda-package/afids-conda-channel`)
     and runs `pixi install --frozen`. A plain `pixi install --frozen` in the
     build directory would reuse the build directory's own, older copy of the
     lock. **`recreate-env` deletes all of `geocal-build/build-pixi`**, the
     configured build tree included, so then configure again
     (`../build_pixi.sh`; the arguments are also at the top of the old
     `config.log`).
   * **Blocker on frenchpeas (2026-11-07):** the local afids channel has no
     `libblitz` package, and frenchpeas's `afids-conda-package` checkout has
     no `libblitz` recipe (its local `master` has no commits, and none of the
     fetched remote branches has the recipe). Build the afids `libblitz` there
     first, or `pixi install --frozen` fails. The env file's comment points to
     `afids-conda-package/libblitz`; that recipe is presumably on rifle (not
     checked).
   * Then check that `BZ_THREADSAFE` is defined in the new env's
     `blitz/gnu/bzconfig.h` (step 9), and that the build has the patched
     headers' fewer Blitz warnings (the `check_all.sh` warning baseline of
     step 4 is recorded after this).
3. **Add a minimum-compiler build:** a pixi environment pinned to the 2.0
   minimum (`gxx_linux-64 14.*`, §7.4), run regularly so features newer than
   the minimum are caught when they are added. An occasional osx build is
   optional (macOS is best-effort). (The skeleton's gcc 14 env needed
   `python = "3.13.*"` pinned: a fresh solve gave a python configure couldn't
   link against.) **Pin Boost to 1.84 too** (skeleton D19): this build is "everything
   at its minimum" (gcc 14, Boost 1.84, python 3.13). The afids manifest has
   Boost 1.84 while development envs move ahead, so it's the build that keeps
   1.84 working. In the skeleton gcc 14, Boost 1.84 and python 3.13 solved
   together (2026-11-09).
3b. **A newest-toolchain canary** (skeleton E1, D20): one build with the
   newest gcc, Boost, python, numpy (and later nanobind) from conda-forge,
   unpinned, refreshed (`pixi update`) before each run. A failure there is a
   finding to record, not a broken tree. Start from the skeleton's
   `build-newest/pixi.toml`: conda-forge's `compilers` metapackage can't be
   combined with gcc 16, so pin `gxx_linux-64`/`gcc_linux-64` to `16.*`.
   Expect python 3.15, which has no `libpython`, to stop `configure` until
   step 4a brings the fixed `ax_python_devel.m4`; geocal's SWIG targets that
   embed python (if any) would still need a libpython. Also compile once with
   `-std=c++26` to see what is coming (the skeleton: 0 warnings).
3a. **Require C++23 with gcc 14 as the minimum** (decided 2026-11-07; §7.5,
   §10; moved here from Phase 1 by the plan review). It has to come before
   step 4a: the skeleton switched to C++20 in S1.1, before `277b657`, and that
   commit's rules use C++20 in code compiled into `libgeocal`
   (`Fname.ends_with(".gz")` in `serialize_function.cc`, `operator<=>` in
   `swig_type_mapper_base.h`), while geocal is still
   `AX_CXX_COMPILE_STDCXX([17], [ext], …)` (`config/m4/afids_common.m4`). It
   costs nothing: strict `-std=c++23` syntax-checks all of geocal's compile
   database (§7.3). The skeleton did the same in its decision 22, and its
   current rules library uses C++23 library features (`<spanstream>`,
   `std::ranges::to`, `fold_left`). Only use library features gcc 14 has: no
   range formatting (gcc 15), no `std::mdspan` (gcc 16). SWIG parses header
   syntax, not the `-std` flag, so the SWIG limits on headers (§4) still
   apply until Phase 6; repeat §4's SWIG header-syntax test with SWIG 4.4.
   * `config/m4` is a subtree shared with the other AFIDS repos
     (`autoconf-repo`), so put the requirement in GeoCal's own macros (the
     skeleton put `AX_CXX_COMPILE_STDCXX([23], [noext], [mandatory])` in its
     local `skeleton_common.m4`) or coordinate a change to `afids_common.m4`.
   * Then a full build, `make check`, `make install` and `make installcheck`,
     including the SWIG wrappers compiled as C++23, and the Msp code (rifle).
   * Expect libsdbx's `-Wdeprecated-enum-enum-conversion` in about 20 library
     and test files and 9 wrappers until Phase 2 removes libsdbx.
   * Check for the bootstrap warning `AC_PROG_AWK was expanded before it was
     required`; the skeleton fixed it with `AC_REQUIRE([AC_PROG_AWK])` at the
     top of its common macro.
4. Add `eigen` to `env/pixi.toml` (not `bear`, see §2.2; use the skeleton's
   `script/make_compile_commands.py` and `script/run_clang_tidy.sh`).
   `clang-tools` was added on 2026-11-05 and SWIG is pinned to `4.4.*`.
   `nanobind` and the pinned `mdspan` snapshot are added in Phase 6. Then the
   skeleton's checking tools (its second fix plan F2, first fix plan R0),
   adapted to geocal:
   * **`--enable-sanitizers[=address,undefined]`** in geocal's local m4 (the
     skeleton's is in `config/m4_local/skeleton_common.m4`): ASan and UBSan
     flags added after `AC_ENABLE_DEBUG`, a leak suppression for the accepted
     Boost truncated-archive leak (skeleton decision 20), and the python tests
     preloading both runtimes. Check that the flags really appear on the
     compile lines: the skeleton's earlier hand-configured ASan build turned
     out not to use them. On frenchpeas, configure it in an env with conda's
     compiler activation (skeleton `CLAUDE.md`). This replaces the
     hand-written recipe of the old step 4b.
   * **`-D_GLIBCXX_ASSERTIONS`** in `--enable-debug` builds (bounds checks in
     the standard containers; no ABI change). It doesn't depend on `NDEBUG`.
   * **A clang 22 build** with conda gcc's libstdc++ (`--gcc-install-dir`,
     `--sysroot`, as `run_clang_tidy.sh` passes). In the skeleton it found
     `-Wundefined-var-template` and a macro redefinition that gcc didn't
     report.
   * **`script/check_all.sh <build directories>`** (build, warnings, `make
     check`, `make golden-check` once step 5 has it, `format-check`, `lint`,
     one summary table). **It can't be zero-tolerance in geocal yet:**
     `make lint` has 2,016 findings for the 7 existing checks (fixed in
     Phase 1 item 5); the gcc 15 build has about 40 Blitz warnings (38
     `-Warray-bounds`, 2 `-Wmaybe-uninitialized`, §8.2); libsdbx warns after
     step 3a until Phase 2; and conda's `DEBUG_CXXFLAGS` include `-Wextra`, so
     `--enable-debug` builds bring back the 1,501 `-Wunused-parameter`. So
     record a baseline of warnings and lint findings, fail only on new ones,
     and switch each to zero-tolerance as Phase 1 items 3–5 make geocal clean.
     It also needs a C++-only mode (`make geocal-check`) for the
     `--without-boost-serialization` build and Phases 5–6. Break a test on
     purpose once and see it fail.
   * **`script/api_snapshot.py`**: every python class and function with its
     signature, docstring and properties. Run before and after each phase.
   * **Moved to Phase T (2026-11-08):** coverage (T1) and the pytest
     temporary directory (T0). The two items below are kept for their
     detail.
   * **Coverage** (gcovr; the system `lcov` 1.14 can't read gcc 15 data;
     recipe in skeleton plan §4a), C++ and python, especially of what
     Phases 4–6 convert (`swig_rules` typemaps, serialization, directors). The
     skeleton raised its line coverage from 52% to 82% (91.7% counted with
     gcovr's `--merge-lines`) in its phase ST, before converting anything;
     geocal should know its number and add tests where a phase will change
     untested code.
   * **pytest's temporary directory is in geocal's source tree** (correction
     2026-11-07): `python/tests/pytest.ini` has `addopts =
     --basetemp=./pytest_tmp`, so `cd python; pytest` uses `python/pytest_tmp`
     and installcheck uses `build-pixi/pytest_tmp`. pytest empties basetemp
     when it starts, so two runs from the same directory break each other,
     the bug the skeleton found. Pass `--basetemp=$(abs_builddir)/pytest_tmp`
     from `python.am`, as the skeleton's `python-check-build` does.
   * **CI is a local script** (decided for the skeleton and geocal,
     2026-11-09, skeleton `local_ci.md`; replaces the JPL runner plan): copy
     the skeleton's `script/ci_local.sh` with geocal's own "Configuration"
     section. It clones a ref (or the staged tree) clean, runs each
     configuration in its own build directory in parallel, keeps one log per
     configuration and prints a pass/fail table; optionally posts a commit
     status with `gh`. geocal's list: default (build, check, install,
     installcheck), the minimums (step 3), the canary (step 3b, not
     blocking), `--without-boost-serialization` (step 6), the sanitizer and
     clang builds, style (`format-check`, `lint`), `generated` (`./bootstrap`
     changes nothing), and `check_all.sh`'s engine-name step once Phase 1
     item 11 has it. A clean clone also catches files missing from
     `EXTRA_DIST` and untracked files. Data directories (`/raid`, MSP, ISIS)
     come in through the environment; run directories go on `/home` on rifle
     (`/ldata` is nearly full). The skeleton's script was written on
     frenchpeas and still needs its first rifle run.
4a. **Copy the rules and m4 files from the skeleton** (decided), after step 3a.
   * **Done 2026-11-10 (frenchpeas).** `swig_rules/` is the skeleton's
     `277b657` tree, except geocal's `__init__.py` (`if True:`, the mypy
     comment) and `swig_rules.am`, which keeps geocal's stale-module removal
     and gets the skeleton's `-Wno-cast-function-type` for the wrappers.
     From the skeleton's current `config/m4`: `ac_enable_debug.m4` (T6.11:
     `DEBUG_CPPFLAGS`, no `-DNDEBUG`, `-DBZ_DEBUG`), `ac_blitz.m4` (only the
     `.pc` include directories, as `-isystem`), `ac_boost.m4`
     (`--without-boost-serialization`). Kept geocal's `afids_common.m4`
     (C++23 argument, `AC_PROG_AWK`) and `ax_python_devel.m4` (already the
     skeleton's current one). Not taken: `AX_CODE_COVERAGE` in
     `afids_common.m4` (geocal has `script/coverage.sh`). All 445 wrapper
     files regenerated with SWIG 4.4 in a separate commit (note: `cp -a`
     keeps the skeleton's older file times, so `touch` the copied files or
     make regenerates almost nothing). `make -j12 check` 211/211, full
     python suite 2150 passed. The new build warnings are only the expected
     ones (libsdbx's 70 `-Wdeprecated-enum-enum-conversion`, one Blitz
     `-Warray-bounds`) plus three old ones in test files.
     *Debug build checked 2026-11-10* (`build-debug`: `--enable-debug`,
     `-DBZ_DEBUG -Og`, no `-DNDEBUG`; the sanitizer build leaves out
     `-DBZ_DEBUG`, so it doesn't check this): 4 suites aborted in Blitz's
     checks, all empty or uneven `Range`s, which release builds accept.
     Two in the library: `Rpc::image_coordinate_jac_parm` with no line or
     no sample parameters flagged (`Range(0, -1)`), and
     `OrbitDataImageGroundConnection::image_coordinate_jac_parm` with no
     parameters (slicing an empty dimension); both now skip the empty
     part (`rpc/fit_recovers_known_rpc` checks the first). Two in
     `geocal_gsl_matrix_test.cc`: `Range(0, 3, 2)`, whose stride doesn't
     divide the length (now `Range(0, 2, 2)`, the same elements). Then
     212/212 in the debug build. The sanitizer build passed 211/211 too.
   **Until Phase 6, copy from the skeleton's last SWIG state, commit
   `277b657`** ("Step S5", suggested tag `swig-final`), not from its current
   tree. The current `cxx_python_rules/` has no `.i` files, needs
   `std::shared_ptr` and C++23, and uses the new names. At `277b657` the
   directory is still `swig_rules/` with `SWIG_MAPPER_NAMESPACE`, so no renames
   are needed.
   * It brings the fixes from the skeleton's ST, S1, S2 and S3: array typemaps
     that crashed on bad input, the `std::optional`/`std::array` typemaps,
     Boost → std inside the rules, stale `weak_ptr` marks, the Boost #319
     workaround. (Checked by the plan review. It does **not** have the
     include guard, F1.2, or the write-side open check, R3.3; step 9 adds
     those.)
   * From `config/m4`: `ac_blitz.m4` (Blitz's `.pc` flags no longer go into
     every build), `ac_enable_debug.m4` and `ac_boost.m4`
     (`--without-boost-serialization`). **Also `ax_python_devel.m4` from the
     skeleton's current tree** (2026-11-09, not in `277b657`): it linked
     `-lpython3.x` in its consistency check, which fails with conda-forge's
     python 3.15 (no libpython); now it accepts the headers alone. It is an m4
     file, not rules code, so the newer copy is safe here.
   * **That alone doesn't fix geocal's debug builds** (found by the plan
     review; checked in the skeleton's build directories, not fixed there
     yet). In an env with conda's compiler activation, which geocal's has,
     `AC_ENABLE_DEBUG` (geocal's and `277b657`'s) replaces `CXXFLAGS`/`CFLAGS`
     with conda's `DEBUG_*` flags but leaves `CPPFLAGS`, where the activation
     put `-DNDEBUG -D_FORTIFY_SOURCE=2 -O2`. So debug builds keep `-DNDEBUG`
     (it only switches off `assert()`s in library headers such as Boost's;
     geocal calls no `assert()` itself), and, since conda's `DEBUG_CXXFLAGS`
     have no `-DBZ_DEBUG`, they get **no Blitz bounds checking**. The skeleton
     added the fix to its third fix plan as **T6.11** (use `$DEBUG_CPPFLAGS` or
     strip `-DNDEBUG`; add `-DBZ_DEBUG` in both branches). The skeleton did
     it on 2026-11-07; copy its current `ac_enable_debug.m4`. Check: a debug
     compile line has `-DBZ_DEBUG` and no `-DNDEBUG`. The first debug build
     with Blitz bounds checks may find out-of-bounds accesses in geocal; fix
     them as part of this step.
   * As of 2026-11-07, geocal's `swig_rules/` differs from `277b657` in 41
     files and `config/m4` in 3 (geocal last synced on 2026-10-23); 18 of the
     41 differ only in whitespace, because the skeleton's copy is
     clang-formatted. Format geocal's copy first (or diff with `-w`), then
     diff file by file: geocal-only settings such as `swig_rules/__init__.py`'s
     `if True:` must survive. `277b657` is older than the skeleton's generated
     samples (T4), so its `.sample` files are diffed by hand too.
   * Regenerate the wrappers in a separate commit. `277b657`'s typemaps were
     only regenerated with SWIG 4.5 in the skeleton; geocal uses 4.4, so run
     the full python suite after regenerating.
   * The copy's `doxygen_single.cfg` drops `DOT_MULTI_TARGETS`;
     `config/doxygen.cfg` also sets it, and that file stays for the C++ API
     docs.
   * The skeleton's later fixes (its review passes) went into files that
     already used `std::shared_ptr` and nanobind, so they can't be copied into
     geocal while it still uses SWIG. Step 9 ports the bug fixes among them by
     hand, and Phase 6 copies the rest.
   * Don't use `git subtree pull` from the upstream repositories (now
     `cxx-python-rules` and `autoconf-repo`); they are left alone.
5. **Golden serialization tests** (use Phase T's table of one instance per
   serializable class, T3(a)): existing `unit_test_data` archives and
   pickles of the main classes. Real downstream archives come mainly from
   **ECOSTRESS, where they are embedded in HDF5 files**. Extracting those
   is deferred until the serialization-related phases (4 and 5), and must
   be done before them. geocal has no golden archive generator or corpus yet,
   so this step adds both, and **`make golden-check`** (write the golden
   archives into a temporary directory and compare byte for byte; moved here
   from step 4). Include:
   * every Blitz element type and rank geocal serializes, including
     `blitz::Array<Time,1>` (a `PiecewiseLinear` archive);
   * **shelves holding python subclass objects** (SWIG directors), written
     now with the SWIG bindings, so Phase 6 can check that nanobind reads them
     (the skeleton's `unit_test_data/golden/director_python*.xml`);
   * **`.db` and `.json` shelves holding C++ objects**, written with the SWIG
     bindings. They store python pickles that name `geocal_swig.<module>`;
     Phase 6's compatibility shim (decided 2026-11-07) has to keep them
     loading, and these shelves are its test;
   * a **byte-identical rewrite test**: load each golden archive, write it
     again, compare (`golden_archive/rewrite_identical` in the skeleton). It
     caught a planned change that would have altered archives (pruning dead
     observers, skeleton F7.2).
6. Add a **`--without-boost-serialization` build** to the regular builds,
   after fixing the 12 `.cc` files that break it today (§3.2) by guarding
   them, the skeleton's S0.6 pattern. The rest of that pattern is already
   there or comes with step 4a: `-DSWIG_HAVE_BOOST_SERIALIZATION` is already
   conditional (`bindings/python/python.am`), and the
   `serialize_shared_ptr.h` guard and the `ac_boost.m4` change come with the
   copy. It covers only the C++ library and its tests, not the python
   extension (skeleton decision 19), so it is checked with
   `make geocal-check`: plain `make` compiles the committed wrappers too.
   * **Done 2026-11-10 (frenchpeas).** After step 4a, only 2 of the 12 files
     still failed: `combine_orbit.{h,cc}` (`BOOST_CLASS_EXPORT_KEY` instead
     of `GEOCAL_EXPORT_KEY`, and `serialize()` outside the guard) and
     `map_info.cc` (used `boost::make_shared` without including it; the
     serialization headers had pulled it in). The others had been fixed
     since §3.2 was written. One test needed a skip: `rsm_nitf/basic_test`
     passes the `Rsm` to `boost_nitf_rsm` as an archive. The rules
     library's "not built with boost::serialization" message printed the
     macro name `SWIG_MAPPER_NAMESPACE`; it now names the project
     (`BOOST_PP_STRINGIZE`). The skeleton no longer has that code. Build
     `build-noser` (`--without-boost-serialization
     --without-documentation`): `make geocal-check` 211/211. Added to
     `script/ci_local.sh` as the `no-serialization` configuration.
7. **Parallel C++ tests, each test isolated in its own directory**
   (reevaluated 2026-11-10 at the maintainer's request; was optional,
   `parallel_test_execution_plan.md` has the October analysis).
   * **Done 2026-11-10 (frenchpeas).** As planned below, with these
     details:
     * `make check` has 211 `TESTS` entries: `cxx_test/<suite>.cxxtest`
       for the 210 suites (`lib/test_suites.am`, run by
       `lib/run_test_suite.sh`) and `lib/check_test_suites.sh`, which fails
       if the list is out of date. `lib/test_all.sh` is no longer in
       `TESTS`. `script/test_suites.py write` (`make update-test-suites`)
       times each suite once (~1 min) and writes the list longest first, so
       the long suites start first; `--no-time` keeps the order and puts new
       suites first. `.PRECIOUS` keeps make from deleting the stamp files.
     * **Disabled test cases:** naming a suite in `--run_test` also runs
       its test cases marked `disabled()` (checked:
       `rsm_multi_section/fit_by_section_from_data` ran). So the list also
       has `GEOCAL_TEST_DISABLED`, and the runner adds
       `--run_test=!<suite>/<case>` for each.
     * **Isolation is per test case only.** `GlobalFixture` changes into
       `test_runs/<suite>/<case>/` (emptied first, kept afterwards, with an
       empty `test_out/`), so the runner needs no per suite directory; all
       processes run in the build directory. A `GlobalFixture` made inside a
       test case that already has its directory (e.g.
       `serialize_test_data_dir()`) does nothing, and so does one made
       outside a test case. `GEOCAL_TEST_RUN_DIR` moves the top directory.
       Only `orbit_quaternion_list_offset` doesn't use `GlobalFixture`, and
       writes no files.
     * **What isolation found:** four test cases read files another test
       case wrote (`gdal_raster_image/map_info_round_trip`, `rpc_round_trip`
       and `print_and_serialize_files`; `mspi_paraxial_transform/bad_config`).
       They write their own now. The VICAR fixture's `argv[0]` is
       `<srcdir>/lib/dummy`, so VICAR reads the source tree's `dummy.pdf`;
       the build no longer copies `dummy.pdf` or makes
       `test_out/vicar_copy.img` (unused since Phase T). The whole program
       passes in `--random` order.
     * **`make geocal-check`** runs the same harness (only the C++ entries),
       or `test_all.sh` when `run_test`, `valgrind`, `gdb` or `log_test` is
       set. `check_all.sh` and `ci_local.sh` already passed `-j` to it and to
       `make check`.
     * **Measured (frenchpeas):** the whole program serially 55 s;
       `make check-TESTS` 15 s at `-j12`; `make -j12 check` 20 s, `-j6`
       22 s (`make check` also spends ~4 s checking that `all` is up to
       date). Process startup is about half of the 104 s CPU time, so
       grouping small suites would cut CPU, not wall time; the long pole is
       `rsm_multi_section` (7.6 s alone).
     * **Sanitizer build (`build-asan`, 2026-11-10):** `make -j12 check`
       took 24 min, with 8 suites failing. The whole program run serially
       (the old `make check`) fails the same way, and UBSan stops it at
       `resampler` after 50 min, so these predate step 7 (they come from
       tests added since the morning's sanitizer run, which took 8 min).
       **Fixed 2026-11-10** (now 211/211 in both builds):
       * UBSan: signed overflow in the test's reference `init`
         (`resampler_test.cc`), which subtracted the offset from missing
         points (`INT_MIN`); the library only shifts valid points.
       * `MemoryRasterImage(nl, ns)` and `MemoryRasterImage(MapInfo)` left
         the pixels uninitialized, so the `GroundMaskImage` and
         `QuickMosaic` golden archives held leftover memory (and differed
         under ASan, whose fill is `0xbe`). They fill with 0 now; the two
         archives were regenerated. `rpc_image/rpc_bounding` only passed
         because that memory happened to be nonzero; it fills its input.
       * Leaks fixed in geocal: `PhaseCorrelationMatcher::lsqfit` (every
         match), `GdalRasterImage::map_info_from_nitf_corner` (no
         `GDALDeinitGCPs`, and the error path), `HdfFile` variable length
         string reads (`H5free_memory`), `array_ad_test` `move_test`.
       * Suppressed (`script/lsan.supp`): the AFIDS VICAR GDAL plugin's
         `VicarFile::set_metadata`, and the Boost load-error leak (skeleton
         decision 20) for the two tests that load an archive whose file is
         gone.
   * **Why reopen it.** In October `make check` took ~41 s and process
     parallelism gave 2x (22 s), not worth a script. Phase T took the tests
     from 559 to 1,278 cases and `geocal_test_all` to ~93 s (frenchpeas),
     and most of the new tests are single threaded. The slow builds gain
     most: the sanitizer build's `make check` took 8 min, rifle's `-O0`
     coverage run ~20 min, and `ci_local.sh`/`check_all.sh` run `make check`
     in every configuration.
   * **Measured (frenchpeas, 6 cores / 12 threads, 2026-11-10):**
     * Half of the 93 s was kernel time in the RSM suites: `RsmFixture`
       allocated and zero-filled a 630 MB `MemoryRasterImage` for every test
       case, only to give an igc its size. A `ConstantRasterImage` instead
       (commit "RsmFixture: use a ConstantRasterImage") took the serial run
       to 47 s.
     * OpenBLAS's threads don't help any test: `rsm_multi_section` takes
       10.8 s with `OPENBLAS_NUM_THREADS=1` (7.5 s CPU) and 12.7 s with all
       threads (73 s CPU, spinning). In parallel runs they oversubscribe the
       machine, so the parallel runner sets `OPENBLAS_NUM_THREADS=1` (and
       `OMP_NUM_THREADS=1`) unless the caller set them. The fitted RSM
       values also depend on the BLAS thread count (last bits), which is why
       two golden entries skip the fresh write comparison (step 5).
     * One process per top-level Boost suite (210 suites), each in its own
       directory, longest first: 17 s with 4 jobs, 12 s with 6, 11 s with
       12. All suites pass alone (one needed `dummy.pdf` linked into its
       directory). Process startup is ~0.25 s, 210 × 0.25 s ≈ 50 s CPU, about
       4 s of wall time at 12 jobs. The long pole is `rsm_multi_section`
       (8–11 s in parallel); splitting it would get the run below 10 s.
   * **Use automake's harness, not a standalone script.** geocal already
     uses it (the parallel harness is automake's default since 1.13; this
     is 1.17), but `TESTS` has one entry, `lib/test_all.sh`, so nothing runs
     in parallel. Giving it one entry per suite gets, for free: `make -jN
     check` runs them in parallel; one `.log`/`.trs` per suite plus
     `test-suite.log`; `make check TESTS=...` and `make recheck` (rerun
     only the failures); `AM_TESTS_ENVIRONMENT` (the sanitizer options)
     applies to each. The plan:
     * `TESTS += $(GEOCAL_TEST_SUITES:%=cxx_test/%.cxxtest)` with
       `TEST_EXTENSIONS = .cxxtest` and `CXXTEST_LOG_COMPILER = $(SHELL)
       $(srcdir)/lib/run_test_suite.sh`. The `.cxxtest` files are empty
       stamps made by a pattern rule in the build directory (the harness
       needs a file per test); the runner takes the suite name from the
       file name.
     * `GEOCAL_TEST_SUITES` is a committed, generated list
       (`lib/test_suites.am`, from `geocal_test_all --list_content`; a
       script writes it), not computed at make time: `TESTS` has to be known
       before `geocal_test_all` is built. A test (or the runner, with a
       `make check` step) compares the list with `--list_content`, so a new
       suite that isn't listed fails instead of silently not running.
     * Small suites can share one process (several names in one entry, or
       group by source file) if the startup cost matters; measure first.
     * `lib/test_all.sh` and `make geocal-check` stay for running the whole
       executable at once (debugger, valgrind, `run_test=`).
     * The October prototype's `xargs -P` script is the fallback if the
       harness turns out to be awkward (for example, the stamp files or the
       generated list). It isn't expected to be.
   * **Isolation: a C++ version of the python `isolated_dir` fixture.**
     35 test files use about 440 `test_out/...` paths relative to the
     current directory, so tests that run at the same time from the same
     directory overwrite each other's files. Test data paths are absolute
     (`abs_top_srcdir`), so changing directory is safe. Two levels:
     * Per suite (needed for parallel runs): the runner runs each suite in
       `test_runs/<suite>/`, with its own `test_out/` and links to the
       build directory files tests expect in the current directory
       (`dummy.pdf`, `test_out/vicar_copy.img`). No test code changes; this
       is what the measurements above used.
     * Per test case (the `isolated_dir` equivalent): `GlobalFixture`, which
       every test suite already uses, creates
       `test_runs/<suite>/<case>/test_out/`, changes into it for the test
       case (`DirChange`) and changes back afterwards; the directory is
       kept, so a failed test's files can be looked at. Test cases then
       can't depend on files left by an earlier test case, and the order
       doesn't matter (Boost's `--random`). Doing it in `GlobalFixture`
       rather than in a separate fixture means no test files change; any
       test that relies on another test's files (or on files in the build
       directory) shows up as a failure to fix. A separate
       `IsolatedDirFixture` that tests opt into is the fallback if that
       turns out to be too many.
   * Python tests are already parallel (`pytest -n 10`) and isolated
     (`isolated_dir`).
   * `check_all.sh` and `ci_local.sh` then run `make -jN check`.
8. ~~Add `.git-blame-ignore-revs` for the mass-edit commits.~~ Not done
   (maintainer, 2026-11-05: the 2.0 branch changes a lot anyway).
9. **Fix the bugs the skeleton found that geocal has today** (§0.2, §0.4).
   One commit each, each with the skeleton's test ported. **Write the fixes in
   C++17** (`Exception e; e << …; throw e;`, no `ends_with`), even though
   `develop_2_0` is C++23 by now: they are backported to `maintain_1.28`
   (decided 2026-11-07), and the format-string `Exception` only arrives in
   Phase 1 item 6. The skeleton's versions use both, so they are re-written,
   not copied.

   | Bug | Skeleton fix and test | geocal notes | `maintain_1.28` |
   |---|---|---|---|
   | Archive write errors are lost (a small archive to a full disk "succeeds"); a gzip write error hangs at 100% CPU; **a file that can't be opened** (nonexistent directory) "succeeds" too | Third fix plan T2: a sink in the Boost.Iostreams chain that throws on a short write and records the error (Boost swallows exceptions during `flush`/`close`); a `close()` that checks the record; **no** exception mask on the archive's stream (the XML archive writes its closing tag in its destructor); `/dev/full` tests run in subprocesses with a timeout. Plus the write-side open check from R3.3/F3.9 (`Trouble opening file … for writing: <reason>`), which T2 doesn't cover | **All three confirmed in geocal** (§0.2). geocal's class is `OstreamCompress`, not the skeleton's `OutputFile` (that came in R3.3, after S4), so T2 is re-implemented on geocal's structure. Add a nonexistent-directory test next to the `/dev/full` tests. The skeleton did T2 on 2026-11-07 (decided: skeleton first, then port, §10). | Yes; matters most for production. |
   | Nested serialization loses `weak_ptr`s | F1.1: a per-thread stack of mark sets (`PtrSerializeScope`); `serialize_nested_test.py` and a two-thread C++ test | Same code in `weak_ptr_serialize_support.cc` (the commented-out "outermost lock" logic, an unused `ptr_serialize_depth`). Port by hand (the skeleton's file is from after S4). **No geocal class serializes a `weak_ptr`** (checked by the plan review), so this affects downstream code that does, not geocal itself, and the test needs a test-only class. The bottom set keeps geocal's three tests that write archives directly (`image_coordinate_test.cc`, `igc_rolling_shutter_test.cc`, `blitz_array_serialize_support_test.cc`) working. | Low priority. |
   | `serialize_shared_ptr.h` has no include guard | F1.2 | `#pragma once`; move the `shared_ptr_helper.hpp` include inside the serialization `#ifdef`; drop `<iostream>`. | Yes. |
   | Blitz serialization of column-major, reversed and strided arrays; loading into a column-major target | R1.1, then R3.2: the rank-generic `blitz_array_serialize_support.{h,cc}.sample` (one template instead of 37 typedefs and macro lines; archives byte-identical); tests for each case | Same code (`isStorageContiguous()` and `resize`), but **latent in geocal** (plan review): no `ColumnMajor`/`fortranArray` in `lib/`; the only nonzero bases (`reindexSelf` in `igc_map_projected.cc`, `CalcRaster`'s swap tiles) and reversed arrays (locals in `rsm_grid.cc`) aren't serialized, so the nonzero-base throw (skeleton D1) breaks nothing. geocal's list has types the sample lacks: add `blitz::Array<Time,1>` (`PiecewiseLinear`) and the float, unsigned, short and unsigned short types that have typedefs but no `BOOST_SERIALIZATION_SPLIT_FREE` line (the skeleton's ST bug 5). The sample's nonzero-base error uses the format constructor; write it with `<<`. Golden archives must stay identical (step 5). | The column-major, reversed and load fixes only, not the nonzero-base throw (a behavior change); low priority, since latent. |
   | Copying an `Observer`/`Observable` copies the self pointer | R1.2: delete copying (`Observable() = default;` is then needed); `static_assert` tests | The skeleton's trial build found one failure in geocal: `%copyctor QuaternionCamera` (`quaternion_camera.i`). Drop it, or give `QuaternionCamera` a copy constructor that starts with no observers. The trial used frenchpeas's compile database, which has no MSP: repeat it on rifle. | No: deleting copies removes python `QuaternionCamera(other)`. If 1.28 needs a fix, copies that start unregistered (the skeleton's option A). |
   | `"blah"` seed in `print_to_string` and `Exception` (outputs shorter than 4 characters come out wrong); the `Exception` copy constructor leaves the stream at position 0 | ST.7: a plain `std::ostringstream`; `s_ << E.s_.str()`; a test with a 1-character `print` | `printable.h`, `geocal_exception.h`, `lib/Msp/msp.h`, `lib/swig_quaternion.i`. Phase 1 item 6 rewrites `Exception` anyway, but this is a bug now. | Yes. |
   | `RayIntersect : public Printable<ImageGroundConnection>` (CRTP typo; C++ `operator<<` on it is undefined behavior) | Found by the plan review, the kind of mistake Phase 1 item 6's private `Printable` constructor turns into a compile error | `ray_intersect.h` line 11 → `Printable<RayIntersect>`. Python is unaffected (its `.i` doesn't expose `print_to_string`). | Yes. |
   | `make check` tests the installed library (§6.1) | ST.11 (skeleton decision 18): `-no-install -Wl,-rpath,$(abs_top_builddir)/.libs` on never-installed programs | `geocal_test_all` (`geocal.am`), the only `check_PROGRAMS`. Then drop the `LD_PRELOAD` workaround (§6.1, `resampler_threading_plan.md`). Check with `readelf -d`. The build-tree python tests still need `LD_PRELOAD` (Phase 6 item 7). | If its build has the same problem. |
   | `python-install` with `--force-reinstall` (leaves a stale copy when switching to editable; can uninstall the env's copy) | ST.7 (skeleton decision 17): a guarded uninstall from the prefix, then `pip install --ignore-installed` | `python/python.am`. Verify both switching directions as in `python_editable_install_plan.md`, and that the env's own install survives. **Done in part 2026-11-09** (Phase T): `--ignore-installed` when the prefix isn't the running python's. **Also (skeleton E8 finding):** `rm -rf python/build` before a normal install, since pip reuses setuptools' `python/build` and reinstalls modules deleted from the source. Separately, `make install` never removes an installed SWIG module that was deleted (`geocal_swig/paint_class.py` after `PaintClass` was removed, 2026-11-09), so `import geocal` failed until it was deleted by hand. | If it has the same rule. |
   | jsonpickle `DeprecationWarning` | `keys=True` | `sqlite_shelf.py` (lines 102, 165); check that old `.json` shelves still load. | Yes, if old shelves still load. |
   | `configure` accepts Boost 1.46 | F3.1 | `configure.ac` line 54 → 1.84 (was Phase 1 item 2). | Only up to what 1.28's code needs (about 1.66, for `asio::thread_pool`, §1), not 1.84. |
   | Blitz thread safety only assumed | T7.4: configure warns if `BZ_THREADSAFE` isn't defined | frenchpeas's current build env (conda-forge `libblitz-1.0.2-h9c3ff4c_3`) defines it; the env files now ask for the afids build (`*_1000`), which hasn't been checked. geocal's `ThreadPool` users copy Blitz arrays on worker threads, so the check matters more here than in the skeleton. | Optional. |

   Done (frenchpeas, one commit each):
   * *jsonpickle `keys=True`* (2026-11-10): `read_shelve`/`write_shelve`
     pass it, so non-string dict keys round trip
     (`sqlite_shelf_test.py::test_json_shelve_non_string_keys`); the golden
     `.json` shelves still load. jsonpickle 4.1.1 gave no
     `DeprecationWarning` for geocal's uses without it, so the change is for
     the keys.
   * *Archive write errors* (2026-11-10): the skeleton's T2 on geocal's
     `OstreamCompress` (`swig_rules/lib/serialize_function.cc`): a
     `CheckedSink` at the end of the chain that throws on a short write and
     records it, `close()` after the archive is destroyed, the recorded
     error rethrown in place of Boost's "output stream error", and the open
     check (`Trouble opening file … for writing: <reason>`). Tests:
     `generic_object_map/write_full_disk` and `write_unopenable_file`
     (C++), `serialize_write_error_test.py` (each case in a subprocess with
     a timeout; all 10 failed before, the `.gz` ones by hanging).
   * *The `"blah"` seed* (2026-11-10): plain `std::ostringstream` in
     `printable.h`, `geocal_exception.h`, `lib/Msp/msp.h` and
     `lib/swig_quaternion.i`. geocal's `Exception` copy constructor already
     moved to the end (`seekp`); `msp.h`'s didn't, and now streams the
     message in. Tests: `printable/short_output`,
     `geocal_exception/short_message`.
   * *`python-install`* (2026-11-10): the skeleton's rule: uninstall from
     the prefix if it has a `geocal-*.dist-info`, then `pip install
     --ignore-installed` (both modes), and `rm -rf python/build` before a
     normal install. Checked in build-pixi (prefix = the env): editable →
     normal → editable, `geocal.__file__` right each time and no copy left
     in site-packages. Not checked here: a build with another prefix (the
     logic only touches that prefix). The stale SWIG module problem
     (`make install` doesn't remove a deleted `geocal_swig/*.py`) is not
     fixed by this; it goes away with Phase 6's pip-built package.
   * *`serialize_shared_ptr.h` include guard* (2026-11-10): `#pragma once`,
     no `<iostream>`, and its Boost includes (and those of
     `weak_ptr_serialize_support.h`) inside the serialization `#ifdef`.
     `generic_object_map_test.cc` includes it twice (the old header gave 8
     errors that way).
   * *`RayIntersect` CRTP typo* (2026-11-10): `Printable<RayIntersect>`;
     `ray_intersect/basic_test` prints it.
   * *`make check` rpath*: already done in Phase 0 steps 4–5 (`ca47356c`):
     `geocal_test_all_LDFLAGS = -no-install -Wl,-rpath,$(abs_top_builddir)/.libs`;
     `readelf -d` shows `.libs` first in the RPATH. The only `LD_PRELOAD`
     left in the build is the sanitizer runtime (`python.am`).
   * *Boost minimum and Blitz thread safety* (2026-11-10, one commit: both
     regenerate `configure`): `AC_BOOST(required, 1.84.0)`; new
     `config/m4/ac_blitz_threadsafe.m4` (`AC_BLITZ_THREADSAFE`, the
     skeleton's T7.4 check: compile test for `BZ_THREADSAFE`, a warning if
     missing, "Blitz thread safe" in the summary). frenchpeas: yes. The
     afids Blitz build (`*_1000`) is still unchecked; the warning will show
     it. README and CLAUDE.md say Boost 1.84.
   * *Observer copies* (2026-11-10): the skeleton's R1.2: `Observer` and
     `Observable` copying deleted (`Observable() = default;` added),
     `static_assert`s in `observer_test.cc`. Two things broke: the plan's
     `%copyctor QuaternionCamera`, and a C++ test that copies a
     `QuaternionCamera` (`igc_rolling_shutter/replace_components`), both
     through `Camera`. Fixed with the plan's other option rather than an
     API break: `Camera` has a protected copy constructor that starts with
     no observers, so `QuaternionCamera`'s implicit copy (and python's
     `QuaternionCamera(other)`) works and doesn't copy registrations. No
     other copies on frenchpeas (no MSP: repeat the build on rifle).
   * *Blitz serialization* (2026-11-10): the skeleton's rank-generic
     version (R1.1, R3.2), written with `<<` for the nonzero-base error:
     one `save`/`load` template and a generic `serialize` instead of the
     typedefs and `BOOST_SERIALIZATION_SPLIT_FREE` lines (so float,
     unsigned, short and unsigned short arrays can now be serialized as
     members; they had instantiations but no `serialize`); `Time` rank 1
     kept. Save writes row-major from any storage (column-major, reversed,
     strided), load makes a new row-major array, a nonzero base throws.
     The skeleton's tests ported, plus `std::string` and `Time` round
     trips. `make golden-check` passes (archives byte-identical); the
     no-serialization build too. The `swig_rules/lib/*.sample` copies are
     left as they are (Phase 6 replaces the rules library).
   * *Nested `weak_ptr` marks* (2026-11-10): the skeleton's F1.1 by hand:
     a per-thread stack of mark sets, `PtrSerializeScope` (replaces
     `PtrSerializeLock` and its process-wide mutex) in each
     `serialize_write*`; the bottom set is used outside any write.
     New suite `weak_ptr_serialize_support` with test-only classes (a
     target that marks itself, a `weak_ptr` holder, and a class whose
     `save` writes a second archive, as pickling does): round trip,
     `weak_ptr` after a nested write (string, binary, file), and two
     threads writing at once. With the old behavior put back for a run,
     the nested and two-thread tests failed (`bad[0]` 50 of 50).
     No python test: geocal has no python subclass that pickles a C++
     object inside an archive. framework has its own rules copy, so its
     `PtrSerializeLock` is unaffected.

   **Step 9 done** (frenchpeas, 2026-11-10): every row above.

   Not in step 9:
   * the archive-load `chdir` (Phase 6, unless threads start reading archives
     sooner);
   * the python minimum (3.13, needed by the nanobind code, Phase 6);
   * **`None` for a `shared_ptr` argument**, which crashes python **today**
     (`ScaleImage(None, 2.0)` segfaults, exit 139, checked 2026-11-07). The
     skeleton's fix is on the nanobind side plus null checks in C++ (R1.4), so
     it belongs to Phase 6's audit. Add C++ null checks earlier where a crash is
     reported.

10. **Stop using `.db` shelves** (maintainer, 2026-11-09, from the skeleton;
   python only, can start any time, independent of the C++ steps). The sqlite
   shelve is deprecated: only `.xml` and `.bin` (and `.gz` of them) are
   supported from now on.
   * *Done 2026-11-09:* the warning, as in the skeleton: `SQLiteShelf` and
     `file.db:key` names in `read_shelve`, `write_shelve` and
     `shelve_time_after` give a `FutureWarning` naming the caller's line (a
     `DeprecationWarning` is shown only under `__main__` and pytest);
     `shelve_dir` warns too. `sqlite_shelf_test.py::test_sqlite_deprecated`
     checks it, and that `.xml`/`.bin` give none. The code stays (maintainer:
     something downstream may depend on it); geocal doesn't use it itself
     beyond its own tests.
   * *Done 2026-11-09:* the tests use `.xml`/`.bin` (`.bin` for images), except
     the tests of the sqlite shelve itself (`sqlite_shelf_test.py`,
     `shelve_igccol_test.py` with `shelve_dir`), and those of the code below.
   * *Done 2026-11-09 (maintainer accepted the risk to downstream users):*
     geocal's own code no longer uses `.db`. `parallel_process_image` and
     `shelve_job_run` (and `write_image`'s torque/gnu-parallel path) use a job
     directory with one pickle per job, `<dir>/job_N.pkl` (jobs are python
     `functools.partial` objects, which `.xml`/`.bin` can't hold; env
     `SHELVE_JOB_DIR`, the old `SHELVE_DATABASE_FILE` still accepted);
     `surface_image_project` writes a `GenericObjectMap` (keys "0".."n-1") that
     `tp_show` reads (a plain list from old files still works); `airmspi_dem`,
     `abachd` and the VICAR procs `pair_ortho.pdf`, `pair_ortho2.pdf` write
     `.xml`/`.bin` files; usage text and `generate_dem.rst` say `.xml`/`.bin`.
     The full suite passes with `-W error::FutureWarning`. Left on `.db`: the
     sqlite shelve itself and its tests, `shelve_dir`, `JobDatabase` (a real
     sqlite database), and an external data file read by `sba_test.py`. Not
     testable on frenchpeas: `airmspi_dem` (data), `abachd`, the
     `pair_ortho*.pdf` procs.
   * Change every use to one `.xml` or `.bin` file per object (a
     `GenericObjectMap` in one file where several objects must share
     identity): `git grep -n -E "SQLiteShelf|\.db[:\"']|:[a-z_]+[\"']\)"`.
     Found 2026-11-09: programs that build `.db` names themselves (`abachd`,
     `airmspi_dem`, `write_image`), `shelve_dir` (lists a `.db`'s keys) and
     `shelve_show`, the usage text of about 10 programs (`file:key`, "e.g.
     my_data.db:igc"), `python/doc/generate_dem.rst`, and the tests (being
     converted, 2026-11-09). `JobDatabase` is a real sqlite database, not a
     shelve, and stays.
   * When nothing uses it, remove `SQLiteShelf` (a later decision). Until then
     its own tests stay. Check job files and saved runs outside the repository
     too (ECOSTRESS uses `.json` shelves, which this doesn't affect).
   * With no `.db` shelves left, Phase 6's compatibility shim only has `.json`
     shelves of C++ objects to keep loading (§10).

## Phase 1: Cleanup and hygiene (as of 2026-11-12)
1. ~~Require C++23.~~ Moved to Phase 0 step 3a (plan review, 2026-11-07): the
   step 4a copy from `277b657` already needs C++20.
2. Delete `boost_fix/`, the disabled libraw, and `unused_code/`. (The Boost
   minimum moved to Phase 0 step 9.)
   * **Done 2026-11-10.** `boost_fix/` (Boost 1.56–1.58 headers; the
     minimum is 1.84) with its `ac_boost.m4` checks, `unused_code/`
     (old MSPI and picmtch4 code nothing built), and
     `unit_test_data/cannon_raw.cr2` (17 MB, libraw's test image; the
     libraw code itself was already gone). References removed from
     `.clang-format-ignore`, `.clang-tidy`, `script/coverage.sh` and
     CLAUDE.md.
3. Show third-party headers with `-isystem` (Boost, GDAL; Blitz is done by the
   Phase 0 `ac_blitz.m4` copy) so GeoCal's own warnings are visible (§8.1).
   Then the skeleton's warning flags, **one at a time**, each only once geocal
   is clean for it: `-Wall -Wextra -Wpedantic -Wshadow -Wold-style-cast
   -Wsuggest-override -Wnon-virtual-dtor -Wconversion -Wsign-conversion`
   (skeleton R7.1), then `-Wduplicated-cond -Wduplicated-branches
   -Wlogical-op -Wcast-qual -Wformat=2 -Wdeprecated-copy-dtor` (F6.9). Left
   out there, with reasons: `-Wnull-dereference` (false positives in
   libstdc++'s `shared_ptr` in optimized builds), `-Wextra-semi` (macro
   style). clang 22 needs `-Wno-c2y-extensions` for the Boost.Test files.
   Add `--enable-werror` for `check_all.sh` and later CI. Decide what to do
   about geocal's 1501 `-Wunused-parameter` first (§8.1); conda's
   `DEBUG_CXXFLAGS` already include `-Wextra`, so debug builds show them
   today. As each flag becomes clean, `check_all.sh` stops using the Phase 0
   warning baseline for it.
   * **Started 2026-11-10.** Measured with every flag above at once
     (`-fsyntax-only` over `compile_commands.json`, library and tests,
     geocal's own files): `-Wsuggest-override` 1241, `-Wsign-conversion`
     1200, `-Wold-style-cast` 716, `-Wunused-parameter` 454 (release
     build; 1501 was the debug build with the wrappers),
     `-Wdeprecated-copy-dtor` 202, `-Wshadow` 114, `-Wconversion` and
     `-Wfloat-conversion` 180, and 6 others. Already clean:
     `-Wpedantic`, `-Wnon-virtual-dtor`, `-Wduplicated-cond`,
     `-Wlogical-op`, `-Wformat=2`.
   * Done: `config/m4/ac_geocal_warnings.m4` (`AC_GEOCAL_WARNINGS`, the
     skeleton's pattern with `AX_CHECK_COMPILE_FLAG`) sets
     `GEOCAL_WARN_CXXFLAGS` for `libgeocal` and `geocal_test_all` (not the
     SWIG wrappers): `-Wall -Wextra -Wno-unused-parameter -Wpedantic
     -Wnon-virtual-dtor -Wduplicated-cond -Wduplicated-branches
     -Wlogical-op -Wcast-qual -Wformat=2`; `--enable-werror`;
     `-Wno-c2y-extensions` for the tests where the compiler has it. libsdbx
     is `-isystem` now (its 70 warnings are gone). Clean with
     `--enable-werror` (`build-werror`, 212/212). Getting there found two
     bugs: copying an `RsmIndirectCovarianceB` left its
     `RsmBParameterDesc` part default constructed (`-Wextra`), and
     `SmoothImage` with half size 0 fell through to the 3x3 smoothing
     (`-Wimplicit-fallthrough`); both fixed with tests. The rest were
     small: `Printable`'s C-style casts (now `static_cast<const T*>`, which
     needed `const` on the FFTW classes' `print`), a `const_cast` for
     GDAL's `RasterIO`, an unused test function, `Dl_info info = {}` in
     the vendored backtrace, an ambiguous getter/setter call and a
     no-op ternary in tests, and a gcc `-Warray-bounds` false positive
     on a constant out-of-range index in a test (`volatile`).
   * *`-Wunused-parameter` done 2026-11-11* (maintainer's decision): the
     452 unused parameters (199 the `version` argument of `serialize`,
     most of the rest virtual functions' parameters an implementation
     doesn't need) are marked `[[maybe_unused]]`, which gcc and clang
     both honor and SWIG 4.4 ignores (the names stay, so the Python
     signatures and docstrings are unchanged). Inserted by a script at
     each warning's location; `-Wno-unused-parameter` is gone. Code
     compiled only on rifle (MSP) or with other optional libraries may
     still have some; the rifle `--enable-werror` build will show them.
   * *`-Wshadow` done 2026-11-10* (114 in 40 files): locals renamed
     from their declaration to the end of their scope (helper scripts;
     the semantics are unchanged by construction), constructor and
     function parameters named after members renamed (`X`, `Pos_ci`,
     `Diagnostic_code`; SWIG doesn't use keyword arguments, so python is
     unaffected), test locals that shadow fixture members renamed
     `local_<name>`. It found a bug: `QuaternionOrbitData::interpolate`
     with a `TimeWithDerivative` took the inertial position's z from the
     fixed position (test `orbit/quaternion_orbit_data_interpolate`).
     Clean with `--enable-werror`.
   * *`-Wconversion` reviewed 2026-11-10, not adopted yet* (182: 101
     `-Wconversion`, 81 `-Wfloat-conversion`). Found a bug:
     `OffsetImageMask::mask` passed the sample offset as the sample
     (`Sample = sample_offset_`), and its `mask_ic` truncated the shifted
     coordinate; `OffsetImageGroundConnection` (subsetting an igc) uses it.
     Fixed (both now ask the original's `mask_ic` about the shifted
     coordinate; `area_any_masked` delegates for whole offsets), test
     `image_mask/offset_image_mask`. Three were tests casting
     out-of-range ints to enums (unspecified behavior): `VicarFile::compression`
     and `LocalRcParameter::CoordinateCreation` now have `: int`. The rest
     are benign size, index and pixel conversions (container sizes to
     `int`, `floor(...)` to `int`, GDAL's `int` arguments): adding casts
     to ~170 places is churn better done with Phase 2–4's library changes
     (Blitz `sizeType`, `std::vector` sizes). `IgcMapProjected`'s grid
     branches checked the image mask at the truncated pixel of a fractional
     image coordinate (`mask(ln, smp)` with doubles) although they then
     interpolate with the neighbors; changed to `mask_ic` 2026-11-11 (the
     maintainer's decision), with a test.
   * *`-Wsuggest-override` and `-Wdeprecated-copy-dtor` added
     2026-11-11:* both were 0 after item 5's `modernize-use-override` and
     `modernize-use-equals-default` fixes.
   * *`-Wold-style-cast` added 2026-11-11:* clang-tidy's
     `google-readability-casting` fixes (580, mostly `static_cast`, some
     `reinterpret_cast`, redundant casts removed), then a script for the
     ~160 inside `BOOST_CHECK` macros and uninstantiated templates, which
     clang-tidy can't fix, and a few by hand (an `ArrayAd&&` cast is
     `std::move`). Casts with a template comma inside a test macro need
     their own parentheses. Not built here: the MSP code (rifle).
     **Check a new warning flag with a clean rebuild** (`make clean` in
     `build-werror`): changing the flags doesn't make `make` recompile
     what is already built, so the first `--enable-werror` check only saw
     the files the change touched; the clean rebuild found 23 more
     (`geocal_gsl_matrix_test.cc`, `geocal_gsl_root_test.cc`, ...).
   * Next: `-Wsign-conversion` (1280 in 174 files).
4. Fix the real issues the compile check turned up (§8.2).
   * **Done 2026-11-10:** `MapInfo` has a copy assignment matching its
     copy constructor (deep copy of the parameters), test
     `map_info/assignment`.
5. Mechanical idiom fixes with clang-tidy (§8.3), one directory per commit,
   with wrapper regeneration in separate commits. First clean geocal for the
   7 checks already in `.clang-tidy` (2,016 findings in 273 files as of
   2026-11-05). Then take the skeleton's added checks one at a time, each only
   after geocal is clean for it (the skeleton's `.clang-tidy` says so):
   `google-explicit-constructor`, `cppcoreguidelines-pro-type-member-init`
   (in the skeleton it found 13 uninitialized members where a review had seen
   4), `cppcoreguidelines-prefer-member-initializer`, `modernize-use-using`,
   `modernize-use-default-member-init`, `readability-container-contains`,
   `modernize-use-ranges`, `bugprone-*` without
   `bugprone-easily-swappable-parameters`, `modernize-concat-nested-namespaces`,
   `modernize-avoid-c-arrays`, `modernize-use-designated-initializers`,
   `readability-redundant-typename`, `readability-redundant-inline-specifier`,
   `performance-*` with `-performance-unnecessary-value-param` (below),
   `misc-use-anonymous-namespace`,
   `cppcoreguidelines-special-member-functions` (with the skeleton's two
   options). **Wait until Phase 6** for the checks that change signatures SWIG
   sees (`modernize-pass-by-value`, `performance-unnecessary-value-param`,
   §8.4). Check every `--fix` that touches a macro: in the skeleton, merging
   nested namespaces expanded `CXX_PYTHON_RULES_NAMESPACE` to `Skeleton`.
   C++ inside `.i` files (for example `lib/swig_quaternion.i`) is only seen
   in the generated wrappers, which lint skips, so clang-tidy can't fix it:
   check it by hand (skeleton S1.3). The two repositories can share one
   `.clang-tidy` again only after Phase 6: the skeleton's file has the two
   signature-changing checks and a `HeaderFilterRegex` naming
   `cxx_python_rules/`.
   * *The 7 checks in `.clang-tidy` done 2026-11-11.* clang-tidy over the
     430 files of `libgeocal` and `geocal_test_all` with
     `--export-fixes`, then `clang-apply-replacements` once (it merges the
     header fixes that every file reports), then `make format`: 295 files,
     mostly `override` (which also clears most of `-Wsuggest-override`),
     `= default`, `noexcept` for `throw()` and `nullptr`. One loop by hand
     (`vicar_lite_file.cc`). clang found a real problem gcc accepted:
     `rsm_multi_section.cc` defined `boost::serialization::save`/`load` for
     a rank-2 Blitz array with qualified names that matched no
     declaration (after Phase 0 step 9's generic Blitz serialization), so
     they are now explicit specializations of the generic ones, same
     archive format. `make lint` is clean; `--enable-werror`, `make check`,
     golden-check, the no-serialization build and the python suite pass.
     Next: the skeleton's added checks, one at a time.
   * *Measured 2026-11-11* (report only, the skeleton's added checks with
     its `cppcoreguidelines-special-member-functions` options, distinct
     findings in `lib/` and `swig_rules/lib/`): `pro-type-member-init`
     450, `readability-container-contains` 351, `modernize-avoid-c-arrays`
     282, `google-explicit-constructor` 245, `bugprone-narrowing-conversions`
     172, `modernize-use-using` 126, `misc-use-anonymous-namespace` 114,
     `modernize-use-designated-initializers` 85,
     `bugprone-throwing-static-initialization` 71, `performance-enum-size`
     68, `prefer-member-initializer` 68, `bugprone-integer-division` 68,
     `modernize-use-ranges` 57, `bugprone-unchecked-string-to-number-conversion`
     55, `readability-redundant-inline-specifier` 45,
     `modernize-use-default-member-init` 45, `special-member-functions` 44,
     `bugprone-implicit-widening-of-multiplication-result` 34,
     `bugprone-float-loop-counter` 28, `bugprone-empty-catch` 27,
     `bugprone-std-namespace-modification` 26, `performance-*` 67 more, 13
     `modernize-concat-nested-namespaces`, and 1–9 each for about 20 more
     `bugprone-*` checks (`copy-constructor-init`,
     `unhandled-self-assignment`, `copy-constructor-mutates-argument`,
     `pointer-arithmetic-on-polymorphic-object`, `exception-escape`,
     `branch-clone`, `inc-dec-in-conditions`, ...), which are the ones
     most likely to be bugs and so the place to start. About 3,000 in all.
   * *`bugprone-*` started 2026-11-11.* `.clang-tidy` now has
     `bugprone-*` with the checks that still have findings excluded. The
     ~20 small ones are clean, and found: `DoughnutAverage` with
     `Allow_gore` false tested the whole tile instead of the window (the
     Phase T expected failure `no_gore_is_window_based`, now fixed);
     `WithParameter::add_identity_gradient` not virtual, so `IgcArray`'s
     version was skipped through a base pointer; a planetocentric
     `SetGeogCS` result compared with `CE_Failure` instead of
     `OGRERR_NONE`; destructors of `VicarFile`, `IbisFile` and
     `ErdasBands` that could throw (now print to stderr; `save_to_erdas`
     calls `close()` itself so its errors are exceptions);
     `PiecewiseLinear`'s `std::lower_bound` over `Time*` (an index search
     now); `SubRasterImageMultiBand::write` hid the base's (removed, the
     base's does the same through the `SubRasterImage` bands; new test).
     Kept with NOLINT and a reason: `system()` for the GDAL tools, the
     default random seeds (reproducible), SWIG's `SwigValueWrapper` copy,
     `RASTER_FOREACH`'s loop variable names, `MspiCamera::line_pitch`
     hiding on purpose, `RsmIndirectCovarianceB`'s copy constructor.
     `CheckedSwapFunctions` leaves out `swap` (geocal's
     `swap(Line, Sample)` members swap tile caches). Side fix: configure
     rewrote `geocal_config.h` every time `config.status` ran (e.g. from
     the maintainer-mode rules), which rebuilt everything; it now writes
     a `.tmp` file and copies it only when it changed.
     **`bugprone-integer-division` stays off:** all 68 are the intended
     center pixel (`number_line() / 2` to an `ImageCoordinate`).
     *`throwing-static-initialization` reviewed 2026-11-11, stays off:*
     60 of its 71 were file-level `static boost::format` objects in the
     RSM TRE and orbit DES writers, which formatting modifies, so writing
     from two threads raced (a new test, `rsm_id/tre_string_concurrent`,
     failed every time). They are functions returning a new format now.
     The rest are deliberate globals that only throw on out of memory
     (the toolkit interfaces, `Rpc::default_coordinate_converter`, the
     `ThreadPool`, `Time`'s valid range, test strings), some of them
     public static members.
     *Done 2026-11-11:* `float-loop-counter` (integer counters; in
     `RsmPolynomial`'s zero crossing check, `root_list` and tests),
     `implicit-widening-of-multiplication-result` (size and offset
     products done in `size_t`/`ptrdiff_t`), `unchecked-string-to-number-conversion`
     (new `string_to_number.h`, `parse_double`/`parse_int`, which throw
     where `atof`/`atoi` returned 0), `std-namespace-modification` (one
     NOLINT block: Blitz calls `std::sqrt` and the like qualified).
     *`empty-catch` stays off:* all 26 are deliberate (skip a failed
     point, fall back), each with a comment.
     Was to do, now only: `narrowing-conversions` (168, the
     `-Wconversion` sites, deferred with them). The old list was `unchecked-string-to-number-conversion` (55),
     `implicit-widening-of-multiplication-result` (34), `float-loop-counter`
     (28; `RsmPolynomial`'s fit grid can lose its last row to rounding),
     `std-namespace-modification` (26, the `AutoDerivative` math overloads
     Blitz needs in `std`), `empty-catch` (26).
   * *Done 2026-11-11:* `readability-container-contains`,
     `readability-redundant-typename`, `readability-redundant-inline-specifier`
     and `performance-*` (167 files). clang-tidy's fixes don't reach inside
     `BOOST_CHECK(...)`, so the ~320 `s.find("...") != std::string::npos`
     in tests were converted to `contains` by a script working from the
     finding positions. `performance-unnecessary-copy-initialization`'s fix
     turned 5 deliberate copies in tests (copy constructor, slicing to the
     base class) into references, which failed
     `rsm_indirect_covariance_b`; they are copies again with a NOLINT.
     *`performance-enum-size` stays off:* a `uint8_t` base type makes
     `operator<<` print an enum value as a character.
   * *Done 2026-11-11:* `modernize-use-using` (125) and
     `modernize-concat-nested-namespaces` (13), all by clang-tidy's fixes;
     no macros involved. The regenerated SWIG wrappers are unchanged.
   * *Done 2026-11-11:* `misc-use-anonymous-namespace` (101 file-level
     `static` functions and variables, by script: clang-tidy has no fix),
     `modernize-use-ranges` and `modernize-use-default-member-init`.
     `swig_rules/doxygen_single.cfg` now has `EXTRACT_ANON_NSPACES = NO`
     (like `EXTRACT_STATIC = NO`): with it on, doxy2swig wrote
     `anonymous_namespace{orbit_des.cc}::...` docstrings SWIG can't parse.
     8 `use-ranges` sites stay `std::` with a NOLINT block: `Time` and
     `InterestPoint` define only `operator<`, and `CombineOrbit`'s searches
     compare a `Time` with an orbit, which `std::ranges` (needing
     `totally_ordered`/`strict_weak_order` both ways) doesn't accept.
     *`cppcoreguidelines-prefer-member-initializer` stays off:* its fixes
     moved assignments ahead of the code they depend on (the `Fftw2d*`
     plan before its buffers are allocated, and outside `#ifdef
     HAVE_FFTW`; `QuaternionOrbitData`'s `sc_to_cf_with_der` before
     `sc_to_cf_` is set), which compilers don't warn about, and gave
     overlapping fixes in constructors with several. Not worth 66 sites
     by hand for style.
     *For `special-member-functions` (next):* use
     `AllowMissingMoveFunctions`. Blitz arrays share data when
     copy-constructed but copy elements on assignment, so defaulted move
     operations on classes holding them (`AutoDerivative`, `ArrayAd`, ...)
     would break `std::swap` (the temporary shares the storage that
     the next assignment overwrites). Those classes stay copy-only.
   * *Done 2026-11-11:* `cppcoreguidelines-special-member-functions`
     (`AllowSoleDefaultDtor`, `AllowMissingMoveFunctions`). 25 classes
     owning a resource (VICAR/IBIS units, GDAL/OGR handles, GSL and FFTW
     objects, temporary files, memory maps, directory handles, scope
     guards) had a destructor but implicit copy operations, so a copy
     would release the resource twice; their copies are deleted now
     (nothing copied them). `PiecewiseLinear`, `RsmIndirectCovarianceB`,
     `RsmPolynomial`, `LsmMatcher` and `QuaternionOrbitData` had a deep
     copy constructor but the implicit, shallow (or, for Blitz arrays,
     same-shape-only) copy assignment; that is deleted (unused).
     `MapInfo`, `ArrayAd`, `AutoDerivative` declare `~X() = default`.
   * *Done 2026-11-11:* `cppcoreguidelines-pro-type-member-init` (442).
     clang-tidy's fixes: `{}` default member initializers (289 fields
     some constructor left uninitialized, mostly default constructors
     used before loading an archive) and `{}` on 153 local
     `boost::array`s and C structs (all small; zeroing costs nothing).
     Header fixes reported from several translation units under
     different path spellings came out doubled (`x{} {}`), fixed by
     hand. Enum members (33, no automatic fix) got the default the
     constructors use (`READ`, `LINEAR`, ...); `Rpc()` left `rpc_type`
     undefined, now `RPC_B`.
   * *Done 2026-11-11:* `google-explicit-constructor` (233, clang-tidy's
     fixes). Kept implicit with a NOLINT: the conversions the math relies
     on (a value to `AutoDerivative`/`ArrayAd`/`TimeWithDerivative`/
     `FrameCoordinateWithDerivative`/`ScLookVectorWithDerivative`,
     `AutoDerivativeRef`, a `blitz::Array` to `GslMatrix`/`GslVector`
     for `gsl_fit`, the tile proxy's `operator T()`, `our_shared_ptr`).
     Made explicit at the call sites instead: `GroundCoordinate` to
     `Geodetic` (`AircraftOrbitData`) and `VicarImageCoordinate` to
     `ImageCoordinate` (`TiePointCollection` reading IBIS files).
     SWIG has no `%implicitconv`, so Python is unchanged. Not built here:
     the MSP code (check on rifle).
   * *Done 2026-11-11:* `modernize-use-designated-initializers` (85,
     clang-tidy's fixes; GDAL color entries, test tables).
     **`modernize-avoid-c-arrays` (280) moved to Phase 6:** most are the
     `double[3][3]` matrices in the SWIG-wrapped `ci_to_cf`/`cf_to_ci`
     interfaces (and their `.i` files) and the buffers passed to SPICE,
     HDF5, VICAR and `snprintf`, so it changes signatures SWIG sees. With
     that, item 5 is done: every skeleton check is in `.clang-tidy` except
     `prefer-member-initializer`, `performance-enum-size` (off, reasons in
     `.clang-tidy`), `avoid-c-arrays`, `performance-unnecessary-value-param`
     and `modernize-pass-by-value` (Phase 6), and `bugprone-narrowing-conversions`
     (with `-Wconversion`).
6. **`Exception` and `Printable`**, as the skeleton ended up after S1.4–S1.5
   and its review fixes (`lib/skeleton_exception.{h,cc}`, `lib/printable.h`):
   * **The stack trace as the skeleton has it after its E7 (2026-11-09)**,
     with `std::source_location` for the throw site, replacing the vendored
     backtrace (§3.2, §7.1 item 2). Not the earlier `dladdr`/`addr2line`
     code: don't copy that. `configure` links a test program with
     `std::stacktrace::current()`, plain, then with `-lstdc++exp` (gcc 14–16
     need it), adding `-Wl,--exclude-libs,libstdc++exp.a` on `libgeocal`'s
     own link line only: geocal and framework, possibly built by different
     gcc versions, share one python, and the static library otherwise exports
     its `__glibcxx_backtrace_*` symbols (check: `nm -D --defined-only
     .libs/libgeocal.so | grep -c __glibcxx_backtrace` is 0).
     `--without-std-stacktrace` forces the fallback, Boost.Stacktrace
     (addresses and exported names), which is also what macOS gets (libc++
     has no `<stacktrace>`). `Exception::Data` holds the trace as
     `std::shared_ptr<const void>`, so the header includes neither. A frame
     without debug information prints its address and ` in <module>` from
     `dladdr` (skeleton D26). Costs: the first trace turned into text loads
     the debug information of every module in it and keeps it (skeleton +87
     MB; several times that for geocal; measure once and record), and later
     traces are 0.5 ms instead of 2 s. Avoid it with
     `Exception::capture_stacktrace(false)`. No `binutils`/`addr2line` needed
     at run time. Tests: a trace names the test's source file in some frame
     (check each frame that has a file: the test program may have less debug
     information than the library), and one through a python subclass, run
     in a subprocess. The same `configure` check in the minimums, canary and
     a fallback build.
   * A format-string constructor (`ExceptionFormat` with a `consteval`
     `std::format_string` and a defaulted `std::source_location`), constrained
     to at least one argument so `Exception("50%")` stays literal. Keep the
     doxygen `\cond` around the template constructor, or doxy2swig breaks the
     python constructor's docstring.
   * `operator<<` keeps the stream state between calls (framework relies on
     `e << std::setprecision(8) << ...`).
   * **Copies can't throw** (F5.1): message, location and trace in a
     `std::shared_ptr<const Data>`, copied on write by `operator<<`;
     `static_assert`s on nothrow copy. An exception class derived from
     `Exception` that adds its own `std::string` member loses the guarantee;
     say so in its comment.
   * `range_check`, `range_check_inclusive`, `range_min_check`,
     `range_max_check` become function templates with a defaulted
     `std::source_location` (the caller's file and line), `T` deduced from the
     value only (`std::type_identity_t` for the bounds), message as before
     (R1.8). geocal's macros of the same names go. Don't name a member
     `range_check` while the macro exists.
   * A generic `std::formatter` for `Printable<T>` (the `PrintableObject`
     concept), `static_cast` instead of the C-style casts, `Printable<T>`'s
     constructor private with `T` a friend
     (`bugprone-crtp-constructor-accessibility`).
   * A `TypeError : Exception` class for wrong-type arguments (the skeleton
     has one). The python translation comes in Phase 6.
   * *`Printable` done 2026-11-11:* the `std::formatter` for
     `PrintableObject`, the private constructor with `friend T` (it found
     no CRTP mistakes beyond `RayIntersect`, fixed in Phase 0 step 9; no
     MSP on frenchpeas), `static_cast` (done with item 3). Test
     `printable/format`.
   * *`Exception` done 2026-11-11:* the skeleton's header and `.cc`
     with geocal's names (`geocal_exception.{h,cc}`), keeping geocal's
     derived classes, its `print` with the stack trace, its NaN check in
     the range checks (`nancheck` is now one `if constexpr` template) and
     a non-`explicit` string constructor (as before). `gsl_check` is a
     function with a `source_location` too. `config/m4/ac_geocal_stacktrace.m4`
     (`AC_GEOCAL_STACKTRACE`, `--without-std-stacktrace`): on frenchpeas
     `STACKTRACE_LIBS = -lstdc++exp -Wl,--exclude-libs,libstdc++exp.a`,
     and `nm -D --defined-only .libs/libgeocal.so | grep -c
     __glibcxx_backtrace` is 0. The vendored `lib/GeoCalCore/Support/boost/`
     (backtrace) is deleted, with its exclusions in `.clang-format-ignore`,
     `.clang-tidy` and `coverage.sh`. The skeleton's tests ported to
     `geocal_exception_test.cc` (format constructor, manipulators, source
     location, stack trace and its source file, copy on write), plus NaN
     and caller-location checks. Not done here: the python-subclass stack
     trace test (Phase 6), measuring the debug information memory, and the
     same configure check in the minimums/canary/fallback builds.
7. **clang-format, adopted** (decided 2026-11-05, §8.5): `.clang-format`
   (the same file as swig-rules-skeleton's), `.clang-format-ignore`,
   `make format` / `make format-check`, and `make lint` (clang-tidy with
   `.clang-tidy`). The one-time reformat of `lib/` was done 2026-11-05 and is
   committed (`f5ea8926`, `62dc9874`); no `.git-blame-ignore-revs`
   (maintainer, 2026-11-05). New and changed C++ is formatted with
   `make format`.
8. **Configuration header with only project macros** (skeleton R1.3 and
   R2.11). *The namespace and serialization macros* (R1.3):
   `SWIG_MAPPER_NAMESPACE` and `SWIG_HAVE_BOOST_SERIALIZATION` are `-D` flags
   only in `bindings/python/python.am`, and `#define SWIG_MAPPER_NAMESPACE
   GeoCal` is repeated by hand in `vicar_lite_file.cc`, `vicar_file.cc`,
   `rsm_nitf.cc`, `boost_pcall.h`, `unit_test_support.h`,
   `geocal_shared_ptr.i` and `swig_quaternion.i`. Installed headers
   (`weak_ptr_serialize_support.h`, `serialize_function.h`) depend on them,
   so downstream code has to define them too. Define both in the new
   `geocal_config.h` template and delete the scattered defines. *The
   configuration header itself* (R2.11):
   the installed `geocal_config.h` becomes a small template
   (`AC_CONFIG_FILES`) defining only `GEOCAL_*` macros, and the autoheader
   output (`PACKAGE`, `HAVE_*`, ...) becomes a private build header. Then the
   `#undef PACKAGE_*` in `geocal_gdal.h` can go. Release builds get
   `BOOST_DISABLE_ASSERTS` on the command line, defined empty (a different
   definition warned in the skeleton). geocal has a second generated header,
   `geocal_external_config.h`; decide where its macros go.
   * **Done 2026-11-11**, as the skeleton: autoheader writes the private
     `geocal_build_config.h` (47 `.cc` files include it instead of
     `geocal_config.h`); `geocal_config.h` is a hand-written template
     (`AC_CONFIG_FILES`) with `SWIG_MAPPER_NAMESPACE`,
     `GEOCAL_HAVE_BOOST_SERIALIZATION` and `SWIG_HAVE_BOOST_SERIALIZATION`
     (commented out by `--without-boost-serialization`) and
     `GEOCAL_VERSION`. `geocal_external_config.h` stays, and just includes
     it (downstream code includes it). The `-D` flags in
     `bindings/python/python.am` and the seven scattered
     `#define SWIG_MAPPER_NAMESPACE GeoCal` (five C++ files, two `.i`) are
     gone, and so is the `#undef PACKAGE_*` in `geocal_gdal.h`. The
     `boost_array.hpp` check went too (always there since Boost 1.64).
     Release builds get `-DBOOST_DISABLE_ASSERTS=` on the command line
     (`GEOCAL_RELEASE_CPPFLAGS`).
     The rules library's `create_python_init.py` included
     `<module>_config.h` in the generated `swig_wrap.cc` for its `HAVE_*`
     tests; it now includes `<module>_build_config.h` (found because the
     C++ tests passed but `import geocal` failed: the conditional GDAL and
     HDF5 modules were left out). Wrappers regenerated (only the removed
     define). `--enable-werror`, `make check`, golden-check, the
     no-serialization build (its `geocal_config.h` has the serialization
     macros commented out) and the python suite pass.
9. **Class design idioms** from the skeleton's reviews (R2, F5), mostly through
   item 5's checks: `explicit` constructors; default member initializers;
   rule of zero (no `~X() override = default;` below the first virtual
   destructor); `#pragma once` in every header (skeleton D3; also prevents
   include guard clashes between geocal and framework headers); `mutable`
   instead of `const_cast`; `GenericObject`'s copy operations `protected` and
   no move operations (F5.2: a defaulted move assignment in a virtual base
   gives `-Wvirtual-move-assign`; the skeleton's trial over all 624 geocal
   files found nothing that slices, but that compile database has no MSP, so
   repeat it on rifle); `[[nodiscard]]` only where ignoring the
   result is always a mistake (the `serialize_read*` functions, for example).
   All of these are SWIG-safe.
   * *Done 2026-11-12:* `explicit` and default member initializers came
     with item 5. `#pragma once` replaces the include guards in all 257
     headers that had one (and `boost_pcall.h`, which had none;
     `geocal_doxygen.h` and the rules library's `python_lib_init.h` are
     left as they are). Rule of zero: 336 `~X() override = default;` lines
     (and their "Destructor." comments) removed; kept, as
     `special-member-functions` requires, in the 15 classes that declare
     their own copy operations (`Camera`, `MapInfo`, `AutoDerivative`,
     `QuaternionOrbitData`, ...). Without the declared destructor those
     classes' implicit moves exist now; Blitz arrays have no move
     operations, so a Blitz member still copies. `GenericObject`'s copy
     operations are `protected` and it has no moves (as in the skeleton).
     `[[nodiscard]]` on the `serialize_read*` functions. The wrapper
     changes are docstrings only.
   * *`const_cast` review done 2026-11-12* (180 uses outside tests). About
     120 pass `char*` to C APIs (VICAR RTL, SPICE, GDAL options) and stay.
     The GDAL/OGR ones (`GetMetadataItem`, `Transform`, `GDALRasterBand`
     getters) work around GDAL's non-const API; the OGR accessors are in
     the SWIG interface, so they stay too. Others are C callbacks (GSL
     `params`, `null_deleter` wrapping `this`) or Blitz views of const
     data. Changed: `CombineOrbit` sorted its list lazily through a
     `const_cast` on a non-`mutable` member; it now sorts in `add_orbit`
     and on load (no more `is_sorted_`). `Rsm::image_coordinate_jac_parm`
     cast a pointer that was already non-const. The finite difference
     jacobians of `ImageGroundConnection` and `IgcCollection` keep their
     `const_cast` (logically const: the parameters are put back), but
     they, and `Rsm`'s, left the parameters changed if the calculation
     threw; they now restore them (test in `image_ground_connection_test`).
     Candidates for later: `GdalBase::data_set_` and `MemoryMapArray::data_`
     are `mutable` without needing to be.
10. **Thread safety written down** (F7.1): a "Thread safety:" line in the
   class comment, starting with the classes `ThreadPool` users touch (the
   Resampler work) and the shared Support classes. The skeleton's rule: a
   `const` function that changes `mutable` state without a lock is not safe
   to call concurrently, and the comment says so. Free-threaded python is a
   long-term goal there (D9), not required now.
   * **Started 2026-11-11.** "Thread safety:" paragraphs in the class
     comments of `MapInfo` (its `resolution_x`/`_y` cache without a lock),
     `DemMapInfo` (`intersect`, though `const`, changes
     `outside_dem_is_error_` while it runs), `Dem`, `CoordinateConverter`
     (the geodetic converters are stateless), `OgrWrapper` (GDAL's
     transformations aren't thread safe), `Resampler`, `ThreadPool`,
     `Observer`/`Observable` and `GenericObjectMap`; `Exception` and
     `Printable` have theirs from item 6.
   * *Image classes done 2026-11-12:* `RasterImage` (depends on the
     derived class; read into an array in one thread to share, as
     `Resampler` does), `CalcRaster`, `CalcRasterMultiBand`,
     `RasterMultifile` (and so the `*DemData` classes and DEMs on it),
     and `TiledFile` (and so `RasterImageTiledFile`, `GdalRasterImage`,
     `VicarTiledFile`/`VicarRasterImage`): reading fills or swaps cached
     tiles without a lock, so they aren't safe to read from several
     threads at once. No `ThreadPool` task reads a `RasterImage` today
     (`Resampler` reads first).
   * *Done 2026-11-12:* every class whose `const` functions change
     `mutable` state without a lock has a note: `QuaternionOrbitData`
     (the CI to CF rotation), `OrbitQuaternionList`, `OrbitCorrection`,
     `TleOrbit`, `CombineOrbit`, `CameraRadialDistortion`, `Ipi`,
     `IpiImageGroundConnection`, `IgcCollectionOrbitData`,
     `IgcCollectionRollingShutter`, `AirMspiIgcCollection`,
     `IgcMapProjectedBase`, the matchers (`LsmMatcher`, `CcorrMatcher`,
     `PhaseCorrelationMatcher`: scratch arrays, so one per thread),
     `DemMatch`, `RefractionMsp`, `LocationToFile` (the libsdbx R-tree),
     `IterativeMorphologicalDilation`, `ArgusOrbitData`, `MspiGimbal`,
     `AirMspiOrbit`. Not thread safe because of a C library: `SpiceHelper`
     (CSPICE; the note lists what calls it), `SpicePlanetConstant`,
     `SpiceKernelList`, `VicarFile`, `IbisFile`. Left without a note:
     `TiledFile` and `CalcRaster` subclasses (covered by the base class
     notes), `AutoDerivativeRef::grad` (a reference, not a cache),
     `SensrbCamera` (its cache isn't used), `GdalBase` and
     `MemoryMapArray` (their `mutable` isn't needed), `VicarOgr` and the
     MSP comparison library. Many of these could be made thread safe by
     turning scratch members into locals; nothing needs that yet.
11. **Boost's name out of class code** (skeleton E2–E3, 2026-11-09; D21–D23).
   Needs Phase 0 step 5's golden archives first.
   * Take the macros from the skeleton's `generic_object.h.sample` and
     `serialize_support.h.sample` with the `GEOCAL_` prefix:
     `GEOCAL_SERIALIZABLE()` (the `friend` line and the `serialize`
     declaration), `GEOCAL_SERIALIZABLE_SPLIT()` (`save`/`load` with Boost's
     split `serialize`), `GEOCAL_SERIALIZABLE_WITH_SPLIT()` (a `serialize`
     that writes and then splits, as the observer classes do), in the header
     next to `GEOCAL_EXPORT_KEY`; `GEOCAL_BASE_OBJECT_NVP(BASE)` and
     `GEOCAL_SPLIT_SAVE_LOAD(ar, version)` in `geocal_serialize_support.h`.
     The first three expand to nothing without serialization, which also
     helps Phase 0 step 6.
   * Convert the whole tree (D23: everything, not just new classes) with the
     skeleton's `script/serialize_macros.py --prefix GEOCAL`, which leaves
     anything it doesn't recognize exactly and lists it. Measured
     2026-11-09: `friend class boost::serialization::access` in 185 files
     (276 lines), `BOOST_SERIALIZATION_BASE_OBJECT_NVP` 147 lines in 103
     files, `split_member` 23 in 22 (including geocal's observer macro), and
     13 direct `base_object`/`make_nvp` uses in 6 files, converted by hand.
   * The archives can't change (the macros expand to the same code):
     `make golden-check` byte for byte before and after, the API snapshot
     identical (if doxygen shows a macro as a member, the `PREDEFINED`
     route), the `--without-boost-serialization` build still passing.
   * Then the guard: the skeleton's `script/check_engine_names.py` with
     geocal's allow-list (the serialization support headers, the rules
     library, the golden archive generator, tests that write archives
     directly), run by `check_all.sh` and CI. Add a `friend class
     boost::serialization::access;` once and see it fail.
   * When writing a new class, keep `serialize` writing the members in
     declaration order with the `*_NVP_` names where there's no reason not
     to, so it qualifies for reflection later (§10).
   * **Done 2026-11-11.** The macros in `generic_object.h`
     (`GEOCAL_SERIALIZABLE()`, `_SPLIT()`, `_WITH_SPLIT()`) and
     `geocal_serialize_support.h` (`GEOCAL_BASE_OBJECT_NVP`,
     `GEOCAL_SPLIT_SAVE_LOAD`, and two the skeleton doesn't have:
     `GEOCAL_BASE_OBJECT(BASE)` for a base written without a name of its
     own, as `TiledFile` does, and `GEOCAL_EXPORT_IMPLEMENT(NAME)` for
     classes that instantiate their own `serialize`). The skeleton's
     `serialize_macros.py --prefix GEOCAL lib` changed 292 files (442
     places); by hand: `RsmPolynomial` (a friend line between the
     declarations), `HdfOrbit` (a base with a comma in its type, through a
     local typedef), `TiledFile`, and the export lines of `HdfOrbit`,
     `SimpleDatum`, `SimpleDemT`. Archives unchanged (`make
     golden-check`), python API snapshot identical, `--enable-werror` and
     the no-serialization build pass. `script/check_engine_names.py`
     (the skeleton's, with geocal's allow-list: the macro headers, the
     Blitz and quaternion serializers, `RsmMultiSection`'s array of
     pointers, `GdalRasterImage`'s construct data, `ArrayAd`'s
     registration, and four tests that write archives directly) runs in
     `check_all.sh` and the `style` configuration of `ci_local.sh`; a
     trial file with a `friend class boost::serialization::access;`
     line made it fail.
12. **Python package metadata** (skeleton review §4.2–4.3, 2026-11-09):
   `python/setup.py` says `license="Apache 2.0"`, but geocal's `LICENSE` is
   BSD 3-clause (Caltech), the same mistake the skeleton had; `COPYING` (the
   JPL notice) stays next to `LICENSE`. Its version is `1.26.1` where
   `configure.ac` has `2.0`. Move the metadata into `[project]` in
   `python/pyproject.toml` (license `BSD-3-Clause`, version from
   `configure.ac`, `requires-python >= 3.13`) and delete `setup.py`, as the
   skeleton did; check a normal and an editable install, `make install` and
   `make installcheck`, and whether pip then needs the network for
   setuptools (it did in the skeleton). Maintainer to confirm the license.
   * **Done 2026-11-10.** `setup.py` already had the BSD license and 2.0
     (fixed earlier); its metadata is now `[project]` in
     `python/pyproject.toml` (`license = "BSD-3-Clause"`, `version = "2.0"`
     by hand as in the skeleton, `requires-python = ">=3.13"`, setuptools
     >= 77 for the SPDX license) and `setup.py` is gone. Checked: normal
     and editable installs both ways (package data, `*.pyi`, `py.typed`
     installed), `importlib.metadata` shows the license and python
     minimum, full python suite (2161 passed). pip still builds in an
     isolated environment, so it fetches setuptools from PyPI as before.
     **Still for the maintainer:** confirm the license is BSD-3-Clause.

---

## Backports to `maintain_1.28`

All bug fixes go to `maintain_1.28` (maintainer, 2026-11-12; never the behavior changes), by hand, in
batches: the plan's §5 "Before Phase 2" step 4 says how. When a bug is fixed on `develop_2_0`, add it under
"Pending" in the same commit.

**Pending** (batch 5 below took the re-review's, per its decision 5). Later batches follow each
review pass (plan §5); a bug fixed on `develop_2_0` gets a line here in the same commit.
* Not ported, by decision 7 of review pass 2: its §3.7–3.9 null and empty checks other than
  `change_to_geodetic` (port them only if asked). By decision 5 of the re-review: its §5 rows other than the three
  in batch 5 (the same).

**Done: batch 8, 2026-12-02** (frenchpeas; `maintain_1.28` `1d41dbb4e` to `5e0855587`, 33 commits on `8c1797a9f`,
nothing pushed; Phase 11 step P17, fix plan 2 §8 plus the P15 and P16 1.28 lists):
* **Rule D13 (maintainer): no silent number changes into 1.28.** Only fixes that change no result for valid input
  were ported (crashes and errors become exceptions, missing checks, leaks, messages, comments). About 90 fixes that
  change a number or a result are **held** for the maintainer; the full list, ported / held / not ported, is in
  `bug_hunt_fix_plan_2.md` §18 ("P17 part 1", "P17 part 2").
* Differences from 2.0: 145 (`KeplerOrbit` at perigee) uses the singularity free form only where the old one is
  0/0, so no other velocity changes. 92: 1.28 already refuses plane offsets. 76 is in 1.28's own
  `swig_rules/lib/serialize_function.cc`. Python additions in `%pythoncode` use docstrings (SWIG reads `#` as a
  directive). Write error tests use ENVI: the 1.28 env's VICAR GDAL plugin aborts the process on a write error.
* Tests: `python/tests/unit/bug_hunt_backport2_test.py` (97 cases) and C++ cases beside the classes (the QuickBird,
  SpotOrbit and atan2 ones are C++ because SWIG 1.28 can't make those objects from python).
* gcc 15.2 and 11.2: the C++ suite passes; python 309 passed, 81 skipped (batch 6: 186/81). No new compiler
  warnings. Regenerated SWIG wrappers that differed only in comments or the SWIG runtime were restored; those with
  docstring changes are committed. Build scripts `bp8.sh` and `p2.sh` in both 1.28 build directories.

**Done: batch 6, 2026-11-20** (frenchpeas; `maintain_1.28` `b3e5c188`, nothing pushed; Phase 10 fix plan 1, decision
D8):
* The fixes of findings 3 to 11a, 13 to 16 and 20 (`bug_hunt_fix_plan_1.md`). Finding 9 only rejects the
  intersection behind an observer outside the surface; a miss stays NaN in 1.28 (except `Ecr`, which already
  raised). `Ipi`'s `false_root` treats the new error as a false root. `RsmGrid` takes the negative size check of
  `80768ea5` too. Not ported: 1 and 2 (they need `weak_from_this`), 12, 17 and 18 (2.0 only), 19 (left, D7).
* Differences from 2.0: `key_check` in `geotiff_file.cc` is `static`, not in an anonymous namespace (1.28's
  doxygen then put the file's `extern "C"` declarations in that namespace, and SWIG failed on the doc file).
  `std::find` for `std::ranges::find`. The no-op `BOOST_LEXICAL_CAST_ASSUME_C_LOCALE` defines stay.
* Tests: `python/tests/unit/bug_hunt_backport_test.py` (2.0's `bug_hunt_fix1_test.py` without the findings not
  ported), and C++ cases in `pos_export_orbit`, `ccorr_matcher`, `map_info`, `rsm_grid`, `ground_coordinate` and
  `air_mspi_igc_collection` (the last only with MSPI-Shared).
* gcc 15.2 and 11.2: the C++ suite passes and python 186 passed, 81 skipped. No new compiler warnings; three
  doxygen warnings on old comments appear because the doc files were regenerated. The regenerated SWIG wrappers
  (4.4.0 here, 4.4.1 committed) differed only in SWIG's runtime and path comments and were restored.
* **1.28's `make check` runs the test program against the installed `libgeocal` when there is one** (its rpath
  lists the env's `lib` before `.libs`): new library code is only tested after `make install`. Batch 6's first
  check run failed for that reason and passed after the install.

**Done: batch 5, 2026-11-19** (frenchpeas; `maintain_1.28` `4a3ba257`, nothing pushed; the re-review of review pass
2, decision 5):
* `MeasuredTimeTable::time_list`'s range check had the index as its own lower bound (2.0 `41c25fcd`).
* `Rpc::image_coordinate` and the `MapInfo` array conversions check that their arrays have the same shape.
* `Rsm::mapping_matrix` checks its counts, reports an empty jacobian with `Ignore_igc_error_in_fit` (it crashed),
  and throws when no point was usable.
* Tests in `review_pass2_backport_test.py`. The regenerated SWIG wrappers differed only in `@SWIG:` comments and
  were restored. The C++ suite passes; python 156 passed, 79 skipped.

**Done: batch 4, 2026-11-18** (frenchpeas; `maintain_1.28` `7c8cee1c`, `10e2f0de`, nothing pushed; review pass 2
decision 7):
* `change_to_geodetic`/`change_to_geodetic360` on a raster image without map info throws (2.0 `3996ceb4`).
* `sba` and `write_image` import `sys` and `pickle` (2.0 `7f9d8773`).
* A `.json` `write_shelve` goes through a temporary file; a failed write keeps the old file (2.0 `7f9d8773`).
* `spice_long_path_test` handles a `geocal.ker` without `PATH_VALUES`, which made the 1.28 installcheck fail
  as the end-of-phase log entry expected (2.0 `5f0554c4`).
* `7c8cee1c`: 1.28's `doxy2swig.py` leaves out anonymous-namespace symbols. Regenerating `spice_helper_wrap.cc`
  failed after the SPICE long path backport.
* Tests: `review_pass2_backport_test.py`. Build `geocal-build-1.28/build-pixi` with swig 4.4.0
  (`pixi exec -s swig==4.4.0`; 4.3.1 regenerates every wrapper differently). The full C++ suite passes; python
  152 passed, 79 skipped. `spice_long_path` failed once in a full C++ run and passed alone and in the next full
  run (intermittent, not chased).

**Done: batch 3, 2026-11-15** (frenchpeas; 3 commits on `maintain_1.28` after `11acb154`, `b11d2992` to
`dde7e622`, nothing pushed; done before Phase 5, plan §0.10):
* `RsmId::read_tre_string`: a partly blank timing group or ground reference point is an `Exception`
  (`fca3cec6`), with a test, `rsm_id/tre_partly_blank` (1.28 has no `failures` case). Run against the unfixed
  installed library the test fails (no exception raised).
* `pytest.SkipTest` → `pytest.skip` in `isis_support_test.py` and `geocal_nitf_snip_test.py` (`29284010`).
* **`RsmPolynomial.set_rpc_coeff` and `SystemError` (triage #75), looked at:** on 1.28 a list or a numpy
  array works. The `SystemError` is for an argument numpy can't convert (an `Array_double_20` object, a
  string): the `boost::array` argument typemaps in `swig_rules/include/swig_boost_array.i` returned NULL
  with no python error set (`to_numpy` clears it). They now raise `TypeError`; test in
  `swig_crash_fixes_test.py`; the 15 wrappers that use the typemap regenerated (swig 4.4.1, so they also
  have its runtime changes; the other wrappers, which differed only in version and path comments, were
  restored). SWIG renames typemap locals (`a`, `numpy`) inside comments and string literals too, and then
  misses later uses, so the typemap's new text avoids those words.
* **The ISIS tests' hard coded `.cub` paths and the AirMSPI data paths, looked at, not ported:** they are
  about which tests run on a development machine with ISIS or the AirMSPI data (rifle), not library bugs.
  2.0 marks the ISIS ones `manual`, a marker 1.28's `conftest.py` doesn't have, and the AirMSPI tests on
  1.28 were already handled by the MSPI-Shared backport below. Without ISIS they skip.
* Checked: the 1.28 env's gcc 15.2 build and the gcc 11.2 build both pass the full C++ suite and the
  python tests (147 passed, 79 skipped; one more than before, the new test).

**Done: MSPI-Shared fixes (`7259d360`), 2026-11-14, on rifle**, `maintain_1.28` `11acb154` (made in the rifle
worktree `/ldata/smyth/geocal-1.28-wt`, pushed as `rifle_maintain_1.28`, fast-forwarded into `maintain_1.28` on
frenchpeas; there the full C++ suite passes and python 146 passed, 79 skipped, the AirMSPI tests skipping without
MSPI-Shared): `AirMspiL1b1`'s first/last line arguments, the chain test camera
model, and the python `AirMspiIgc` GRP support (`_hdfeos5_grid_vrt_options`) with the C++ and python tests. 1.28
isn't ruff formatted, so it is a hand port, not a cherry-pick. Built with MSPI-Shared in
`/ldata/smyth/geocal-build/build-1.28-mspi` (the develop pixi env, `env -u LD_LIBRARY_PATH`, `SWIG=` from the env,
`LD_PRELOAD=.libs/libgeocal.so.0`): the AirMSPI C++ suites pass; the full C++ run's one failure is `rsm_nitf`
(needs an installed python `geocal`, gotcha 3); `air_mspi_igc_test.py` 4 passed, 1 skipped (the Hanford V005 file
test ran against the real data). The 1.28 harness runs `lib/test_all.sh`, which a build dir doesn't have, so run
`geocal_test_all` directly. Not skipped: the golden archives (new in 2.0, no 1.28 counterpart).

**Done: batch 2, 2026-11-14** (frenchpeas; 10 commits on `maintain_1.28` after `033cc4c7`, `7805d264` to
`f7c43932`, nothing pushed). Every item of the list below, ported:
* As listed, with these differences: the locale fix is a new `locale_number.h` (`c_strtod`/`c_atof` with
  strtod's rules, so 0 for no number as before, and `c_format` over `std::to_chars`), used for every `atof`
  of a double in labels and metadata, `PosExportOrbit` and the writers; the Unix toolkit also rejects dates
  that don't exist (a `timegm` round trip); §3.13 (the temporary file) after the maintainer said yes
  (2026-11-14), on `boost::filesystem`; the `fork` fix for the python code.
* Each port has its test (the Ipi extents fix aside: develop has no test for it either). The §3.13 test was run
  against the unfixed code and fails there.
* Found while porting: 1.28's `OgrWrapper` pointers had no initializers (init set them first), so the ported
  `clear_transform()` at the start of `init` deleted garbage; they now start null. The 1.28 builds use the
  develop env's swig, now 4.4.1, so the regenerated wrappers differed only in the SWIG version and were
  restored.
* Built and tested with gcc 15.2 (`geocal-build-1.28`) and gcc 11.2 (`geocal-build-1.28-gcc11`): full C++
  suite passes, python 144 passed, 78 skipped, no new warnings (one gcc 11 `-Wformat-truncation` in the port,
  fixed).

* `1d3f3b7b` (Phase 2 item 2, `date_time`): without SPICE, `Time::time_acs` gave `parse_time` a string with
  no "Z", which the Unix toolkit rejects. Port: add the "Z" (one line).
* `1d3f3b7b`: the Unix toolkit's `parse_time` used `mktime`, so the local time zone took part in what is UTC
  arithmetic (it cancels only if the zone's offset is the same as in January 1970). Port in part: C++17 has no
  calendar types, so `timegm` (glibc and macOS have it) instead of `mktime` and the `unix_ep` member.
* Phase 2 item 2 (`multi_array`): `IpiImageGroundConnection::cf_look_vector_arr` compared extents 1 and 2 of
  its `sc_look_vector_cache` (sample, subpixel line) with the subpixel counts, instead of extents 2 and 3. Port:
  `shape()[2]` and `shape()[3]` (two characters).
* Phase 2 item 5: `GlasGfmCamera`'s field alignment code cached `delta_sample_pair` (a `double`) in an `int`.
  Port: make the cache a `double`, `floor` for the index, `double ibase`.

* Review pass 1, §3.1 (locale): `parse_double` used `strtod`, and `to_s2` (`geocal_gdal.cc`, `vicar_file.cc`),
  `vicar_ogr.cc` and `pos_export_orbit.cc` used `snprintf`/`strtod`, all of which follow `LC_NUMERIC`. Port in
  part: 1.28 is C++17 with gcc 11.2, which has `std::from_chars` for `double` but no `std::format`; write with
  `snprintf` into a buffer and replace the locale's decimal point, or `std::to_chars` with
  `std::chars_format::scientific` and a precision. Check 1.28's `parse_double` call sites (it used `atof`
  before `28c586e0`'s port).
* Review pass 1, `vicar_ogr.cc`: `MODELTRANSFORMATIONTAG` wrote elements 6, 7, 14 and 15 with `%12g` instead
  of `%.12g`. Port: the format string.
* Review pass 1, §3.2: `TiePoint`'s copy constructor and `operator=` dereferenced a null `ground_location_`;
  `operator=` kept old image coordinates. Port as is.
* Review pass 1, §3.3: `RasterImage::read`/`read_double` and their overrides with a negative size made a blitz
  array with a negative extent (segmentation fault). Port: `check_read_size` and its calls. The
  `MemoryRasterImage` constructors and `MapInfo::scale` checks are behavior changes for input that was already
  wrong; port them too (they turn a crash or garbage into an exception).

* Review pass 1, §3.4: archive read errors didn't name the file, and the `if(!is)` check could not fire. Port
  `read_file` and the `IstreamCompress` check (`swig_rules/lib/serialize_function.cc`).
* Review pass 1, §3.13: archive writes through a temporary file and a rename. A behavior change the maintainer
  chose for 2.0; for 1.28 the maintainer said yes (2026-11-14).
* Review pass 1, §3.5: `boost_pcall` split its command at white space, so NITF file names with a space
  failed. Port the vector overloads and `rsm_nitf.cc`. Not §3.6 (`create_subset_file` on GDAL's library
  functions): 1.28 keeps running the programs; if anything, quote the names there.

* Review pass 1, §3.9: the Unix toolkit's `to_string` printed a time one second early when the fraction
  rounded up to 1.000000, and `parse_time` accepted "T25:61:61". Port: round to microseconds first (no
  `std::format` in 1.28: `snprintf` with `%06lld`).
* Review pass 1, §3.7: `check_end_of_stream` (`tre_support.h`) printed its whole buffer. Port as is.
* Review pass 1, §3.11: `OgrWrapper::init` deleted its transformations and threw without clearing them. Port
  `clear_transform`.
* Python 3.14 (`forkserver` default): geocal's parallel code asks for `fork` (`JobHandle`, `parallel_process_image`,
  the `--number-process` pools of the bin scripts). Port as is; 1.28 has the same code.

**Done: batch 1, 2026-11-13** (frenchpeas; 105 commits on `maintain_1.28` after `e6577fe0`, nothing pushed;
`git log e6577fe0..maintain_1.28` lists them, each naming its `develop_2_0` commits).
* How it was checked: a separate 1.28 env and build (`/data2/smythdata/geocal-build-1.28/build-pixi`, env run
  with `env -i` so the develop shell's variables don't leak in). Each port has its test (one exception:
  `abachd`, a one name change in a program that needs rifle data). Most new C++ tests were also run against
  the unfixed installed library and failed there; that wasn't possible for header-only fixes, or for the last
  batch, whose test program needs new symbols. At the end: the full 1.28 C++ suite passes, and the python
  tests pass (141 passed, 78 skipped).
* Built and tested with the 1.28 env's gcc 15.2 in C++17 mode, and with gcc 11.2 (the system that matters;
  see the 2026-11-13 entry below): both pass.
* ABI changes (accepted by the maintainer, 2026-11-13): `WithParameter::add_identity_gradient` is virtual,
  `ThreadPool` has new members, `GdalRasterImage` overrides the write functions, and functions were added.
  Code compiled against 1.28 that uses these classes should be rebuilt.
* **Ported:** Phase 0 step 9 (archive write errors, the `"blah"` seed, `RayIntersect` and the include guard,
  jsonpickle `keys=True`, Blitz serialization storage order, the per-write `weak_ptr` marks); the Phase T
  library, python and program fixes; the Phase 0 and Phase 1 fixes in the old pending list (`Rpc`/
  `OrbitDataImageGroundConnection` empty jacobians, `MemoryRasterImage` zero fill, sanitizer leaks,
  `RsmIndirectCovarianceB` copy, `SmoothImage`, `QuaternionOrbitData::interpolate`, `OffsetImageMask`,
  `IgcMapProjected` mask, `DoughnutAverage`, `add_identity_gradient`, `SetGeogCS`, throwing destructors,
  `PiecewiseLinear`, the static `boost::format`s, the `RsmPolynomial` float loop counter, the finite
  difference jacobians putting their parameters back, `CombineOrbit` sorting); the release notes items
  `MeasuredTimeTable.time` past the end, `ThreadPool`, `safe_matplotlib_import`, `IbisFile.column`,
  `VicarInterface` log file, `tiepoint_to_error`, `gtproj2` (it failed on every run in 1.28 too); triage
  #1-#6, #8, #10-#14, #16-#18, #20-#28, #31, #33-#45, #47, #49-#52, #54, #58, #61-#64, #78, #80.
* **Ported in part:** `Observer`/`Observable` copies (copies start unregistered rather than being deleted);
  the static `boost::format`s (`static thread_local`); Blitz serialization (no nonzero-base exception, no
  generic rank code); #13 (the unrefracted point helper is a static function, `orbit.h` unchanged); #16 (a
  second `IgcRayCaster` constructor instead of a defaulted argument, the python interface unchanged); #25
  (the throws and class comment); #29 (without #30's full resolution level); #50 (`close` stays `const`,
  the dataset pointer is `mutable`); `28c586e0` (the float loop counter only).
* **Not ported:**
  * Behavior changes: #30 (`PyramidImageMatcher` full resolution level: different matches, slower); #32
    (`MagnifyBilinear` centered: it goes with the `Resampler` centering, an API breaking change in 2.0 that
    1.28 doesn't have); string to number parsing that throws (`parse_double` and friends, `28c586e0`); the
    `Resampler` `Fill_value_threshold` argument; the other "No" rows of the plan's Phase 0 step 1 table.
  * Not a 1.28 bug: #56 (those five classes never had serialization in 1.28; it would be a new feature);
    `MapInfo` assignment (its parameter vector is always 6 elements there); `SubRasterImageMultiBand::write`;
    configure's check for a python without libpython (1.28's envs have it).
  * No visible effect: #53 (`OgrCoordinate`: the overwritten result was the same value); #57 (an accepted
    limitation, only the error message changed); #79, #81 (dead code).

---

## Entries after the split (newest last)

### 2026-11-12: Phase 1 item 3, `-Wsign-conversion` adopted

The maintainer chose to adopt it now (rather than leave it off or move it to Phase 2 item 5) after seeing the
measurement: 1,317 warnings (1,102 locations) in 176 files; about 1,190 were a `std::vector` or `boost::array`
indexed with an `int` counter, often the same counter that indexes Blitz arrays (`int`). The other ~130
(sizes passed to GSL, FFTW and `std::vector`, `int`/`unsigned` tile counts, `std::streamsize`, `Py_ssize_t`,
iterator offsets, `lseek`) were reviewed and had no bugs.

* How: gcc's SARIF output (`-fdiagnostics-format=sarif-stderr`) gives each warning's source range. Loop
  counters that only index containers became `std::size_t` (160 loops, before and after the casts); every
  other range got a `static_cast` to the target type (744 casts). The template parameters of
  `MemoryMapArray` and `QuickBirdFile` that are only array sizes are `std::size_t` now. By hand:
  `std::streamsize`, `Py_ssize_t` (`swig_rules/lib/swig_to_python.h`), `off_t`, iterator offsets, the
  `multi_array` shape/index mixes in `tile.h` and `tiled_file.h`, and `substr(t + 1, -1)` →
  `substr(t + 1)` in `orbit_des.cc` (the same thing). No behavior change.
* What went wrong with the script, for next time: gcc's range is the declared name for a direct
  initialization (`std::vector<T> buf(n)`), the macro name for a conversion inside a macro's expansion
  (`BOOST_CHECK_CLOSE(a[i], ...)`, 171 of them), and the operator for some binary expressions; one range
  covered a whole `*=`. The SARIF collection drops errors, so after each pass run a plain
  `-fsyntax-only` over every file that prints errors too. Conversions inside macro arguments have the
  right column in the text output. clang-tidy's `bugprone-misplaced-widening-cast` then wanted
  `static_cast<std::size_t>(i) + 1` rather than `static_cast<std::size_t>(i + 1)` (31).
* Checked with a clean `--enable-werror` rebuild (`make clean` in `build-werror` after reconfiguring),
  plus the full set: 213/213 C++ suites, lint clean, no-serialization build, python 2162 passed.
* Rifle: the MSP and other optional-library code is not compiled here, so the rifle `--enable-werror`
  build may find more.
* `check_all.sh` can stop using its baseline for `-Wsign-conversion` (Phase 0 step 4).

### 2026-11-12: "Before Phase 2" step 2, triage table

`bug_triage_2026-11.md`: one row per bug Phase T found and didn't fix (81 rows, from `test_expansion_plan.md` §8,
`test_expansion_notes.md` and the expected failures and xfails), each with a proposed outcome. Status checked
against `4007b6cc`: the expected failures and strict xfails all still fail; a probe script (one python process per
case) confirmed 11 of the python segfaults are still there and that `Exception("hi").what()` is fixed (Phase 1
item 6). Proposed: about 60 fix now, 15 Phase 6, 5 accept, 2 delete, 4 for the maintainer to decide.

### 2026-11-13: "Before Phase 2" step 3, sanitizer build; `Exception` `operator<<` made a free function

* **The sanitizer build hung.** `make -j12 check` in `build-asan` (`--enable-debug --enable-sanitizers`,
  gcc 15.2) ran 11 hours with two compiles never finishing: `calc_raster.cc` and
  `memory_raster_image_float.cc`. Compiling `calc_raster.cc` alone: about 12 s with no sanitizer or with
  `-fsanitize=address`; more than 10 minutes with `-fsanitize=undefined`. One UBSan check at a time: 16
  of them about 6 s, **`vptr`** more than 2 minutes. Turning off var-tracking, `-O0`, alignment or the null
  checks didn't help.
* **The cause:** long `Exception` message chains, `e << "..." << x << ...`, with `operator<<` a member
  template returning `Exception&`. `vptr` checks the object of each member call on a polymorphic class;
  in a chain that object is the whole chain to its left, and the compile time doubles with each `<<`.
  Measured in `MemoryRasterImageFloat::read_double`: 17 `<<` 8 s, 20 `<<` 25 s, 23 `<<` more than 4 min.
  The same chain in a file including only `geocal_exception.h` compiled in 3 s even at 26 `<<`, so the
  constant depends on what else is in scope (blitz here). A gcc bug, not a problem in the code (not
  reported upstream). `std::ostream` chains aren't affected (non-member `operator<<` for strings).
  Affected: the four 22-`<<` chains (`calc_raster.cc` one, `memory_raster_image_float.cc` three), and
  `memory_map_array.h`'s 15-`<<` chain, a template `memory_map_array_test.cc` instantiates three times
  (over 5 minutes with 12 jobs running). These are geocal's longest chains on an `Exception`.
* **The fix:** the member is now `Exception::append`, and `operator<<(Exception&, const T&)` is a free
  template calling it (`geocal_exception.h`, with a comment saying why). With it, the 23-`<<` test file
  compiles in 4 s and the two real files in 5 s each, with `vptr` on. Same behavior: derived exception
  classes still work (a derived lvalue binds to `Exception&`), nothing used `<<` on a temporary
  `Exception`, and SWIG doesn't wrap the operator. Splitting a chain into two statements also works (4 s),
  but would have to be done for every long chain from now on. New test `geocal_exception/long_chain`.
* Run that found it, with a wrapper compiler that retried a file without `vptr` after 5 minutes
  (`build-asan/vptr_cxx.sh`, not kept): 212/213 suites passed, no sanitizer reports. The one failure was
  a test bug: `geocal_exception/format_constructor` compared two `Exception("inner")` objects made on
  different lines, and their printed stack traces differ in a debug build (line numbers). It now
  compares with the same object.
* **Sanitizer build result (`08650bd4`, no wrapper):** `make -j12 check` in `build-asan` compiles everything
  with `vptr` on, and passes 213/213 suites with no ASan, UBSan or LeakSanitizer report. 93 minutes, sharing
  the machine with `maintain_1.28` builds (about 25 alone). This is "Before Phase 2" step 3's sanitizer
  build.
* framework (`fp_exception.h`) and the skeleton (`skeleton_exception.h`) have the same member
  `operator<<`. Both should get the same change (maintainer: the change is small, no reason not to);
  recorded in the plan's §4 framework notes. Not done yet in either.

### 2026-11-13: "Before Phase 2" step 3, the first clang 22 build

* `build-clang` (frenchpeas): clang 22.1.8 (conda-forge) with conda gcc 15's libstdc++, configured by
  `build-clang/configure_clang.sh` (not in the repository). `make all` builds, and `make check` passes 213/213.
* **Setup problems, for the next clang build (and framework's):**
  * Pass the compiler flags (`--gcc-install-dir`, `--sysroot`, `-Qunused-arguments`) through small wrapper scripts
    (`bin/clang`, `bin/clang++`) so `CC` and `CXX` are one word. conda's `x86_64-conda-linux-gnu-pkg-config` runs
    `basename $CC`, which fails with spaces in `CC`.
  * That pkg-config wrapper also limits itself to conda's `.pc` files only when `basename $CC` looks like a target
    triplet; for `clang` it adds the system's `/usr/lib*/pkgconfig`. configure then found Gentoo's `hdf5.pc`
    (`-L/usr/lib64 -lhdf5`), and the link mixed the system glibc into conda's sysroot (`GLIBC_PRIVATE` and
    `__libc_csu_init` undefined, `H5::` undefined). Fix: `PKG_CONFIG` set to a wrapper that runs conda's pkg-config
    with `CC=x86_64-conda-linux-gnu-cc`.
  * `shim/blitz/llvm/bzconfig.h` forwards to the gnu config (conda's Blitz has only that one).
* **Warnings (61 in the first build, beyond gcc's):** fixed in our code:
  * `-Wdeprecated-copy-with-dtor`: the eight derived exception classes declared `~X() noexcept override = default`,
    which makes their implicit copy deprecated. The declarations are gone (rule of zero; the base's destructor is
    already `noexcept`).
  * `-Wshadow`: two `std::smatch m` locals in `spice_helper.cc` shadowed the static `SpiceHelper::m` (renamed `mt`).
  * `-Wsign-conversion`: `memory_dem.h`, `int * multi_array::shape()[1]` (gcc doesn't report these through the
    `size_type` operand); the column count is an `int` now.
  * `-Wmacro-redefined`: `auto_derivative.h` defined `BZ_HAVE_IEEE_MATH` for clang (a Mac workaround) even when
    Blitz's config already does; now only if it isn't defined.
  Left: `-Wsometimes-uninitialized` in SWIG's generated director code (`camera_wrap.cc`; the branch raises, which
  clang can't see), and `-Wdeprecated-anon-enum-enum-conversion` in the vendored libsdbx (Phase 2 replaces it).
  After the fixes the clang build has only these 4.

### 2026-11-13: rifle checks ("Before Phase 2" item 2), first part

Run on rifle (`/ldata/smyth/geocal-build/build-pixi`, MSP, afids Blitz, gcc 15.2) at `08650bd4a`.

* **C++23 build with MSP** (Phase 0 step 3a): `make -j 20 all` 8m50s, no errors. Warnings: only the
  `-Wdeprecated-enum-enum-conversion` ones from `thirdparty/libsdbx` (18, all one header). The regenerated
  `bindings/python/msp_swig/msp_wrap.*` differ from the committed ones (a swig 4.4 difference in
  `__all__ = []` whitespace and the wrapper text); not committed, to decide.
* **"Blitz thread safe: yes"** in `config.log` (configure, afids Blitz): done.
* **C++ tests** `make -j 20 check`: 2m23s, 212 of 213 suites. The failure was `golden_archive`:
  `RsmLowOrderPolynomial` (a least squares fit) differs from the golden archive written on frenchpeas.
  It is now `fresh_write_machine_dependent` like `RsmRpPlusGrid` and `RsmMultiSection`; reads of the golden
  file still pass.
* **Python tests** `pytest -n 20 tests` (installed, editable): 1 failure at first, then 2257 passed,
  275 skipped, 17 xfailed. The failure, `test_rsm_indirect_cov_msp` (needs MSP, never run before), was a
  test bug: its `IgcArray` holds an `OrbitDataImageGroundConnection` whose parameters live in the separate
  `IgcParameter`, so it must be made with `Assume_igc_independent=False` (the default `True` asks each igc
  for its own, empty, jacobian: "Need to have a nonempty jacobian for Igc").
* **Triage #47**: see `bug_triage_2026-11.md`.
* **pynitf/MSP xfails** (§10): `test_snip_create` (pynitf has no `register_des_class`),
  `test_rsm_ms_rp_with_msp` (MSP "Model needs to be a RasterGM model") and `test_rsm_sample_file_e` (pynitf
  `TreWarning` for RSMGGA with a nonzero offset, then an `AttributeError`) still xfail on rifle, with the
  reasons the tests give. They are in pynitf and MSP, not geocal.
* **`tie_point_collect_picmtch_test.py`**: the 2 tests skip on rifle too (the data directories
  `/home/smyth/Local/MiplMarsTest/run`, `/home/smyth/Local/MarsRsmProblem` and `/raid26` aren't here).

### 2026-11-13: rifle checks, second part (done on rifle; item 2 of "Before Phase 2" is finished)

* **`--enable-werror` build with MSP** (`/ldata/smyth/geocal-build/build-werror`, `--enable-werror
  --with-msp`): builds with no error (unused parameters, old-style casts, `explicit` constructors, the
  private `Printable` constructor all clean, MSP and optional code included). The same 18 libsdbx
  warnings are `-isystem`-free third party code.
  This also covers "nothing copies an `Observer`" (its copy operations are deleted) and "nothing slices a
  `GenericObject`" (its copy operations are protected): either would fail to compile in the MSP code
  (noted 2026-11-13 on frenchpeas).
* **`make installcheck`**: 2247 passed, 1 failed, 284 skipped, 17 xfailed. The failure,
  `sqlite_shelf_test.py::test_sqlite_deprecated`, compared `warning.filename` with `__file__`, which are
  different spellings under installcheck's relative test path. It compares resolved paths now. The 12
  `picmtch5` bintests pass on rifle (the frenchpeas-only `installcheck` issue doesn't happen here).
* **Programs after the `.db` removal**: `abachd`, the `pair_ortho*` procs and `pomm_generate_model`
  (with `--run-long`) pass; `airmspi_dem` still skips (3 AirMSPI files in `/raid3/test_data`, not on rifle).
* **RSM and GLAS/GFM NITF written through `VicarFile`** with the installed `boost_nitf_rsm` and
  `boost_nitf_glas_gfm`: the C++ `vicar_raster_image` test covers RSM NITF (it runs on rifle); new test
  `test_vicar_file_glas_gfm_nitf` covers GLAS/GFM NITF. Both pass.
* **`script/ci_local.sh`, first rifle run** (`--staged`): needs these on rifle, none are repository bugs:
  run it from a shell outside the pixi env (`env -i ...`); set `AFIDS_CONDA_CHANNEL=/home/smyth/Local/afids-conda-package/afids-conda-channel`
  (the default, `../afids-conda-package` next to the repository, doesn't exist on rifle, and a cached env made
  with a wrong channel needs `--fresh-env`); don't run several configurations that need new pixi envs at once
  on a cold cache (the shared rattler cache raced: "failed to interact with the package cache layer").
  With that, `generated` passes. The builds then failed because configure's SPICE check found
  `/opt/afids_support/lib/pkgconfig/spice.pc` (on `PKG_CONFIG_PATH` through `afids_common.m4`) and put
  `-I/opt/afids_support/include` in front of the env's Boost; its Boost 1.7x headers and the env's
  Boost 1.8x `boost/process/v2` clash (`error_code::assign`). `--with-spice=<env>` isn't enough, the env's
  `SpiceUsr.h` is a dangling link to `../cspice/include` (the conda package's layout, `cspice` isn't in the CI
  env). **Open:** the CI environments need working SPICE headers, or `afids_common.m4` shouldn't add
  `/opt/afids_support` when `CONDA_PREFIX` is set. The `newest` environment failed on the same channel
  path. Not fixed here; `default`, `style`, `minimums` and `no-serialization` haven't had a rifle run.

### 2026-11-13: "Before Phase 2" step 4, backport batch 1 done

104 commits on `maintain_1.28` (frenchpeas, not pushed). The list with ported / ported in part / not ported is
in "Backports to `maintain_1.28`" above. Notes for the next batch:
* The 1.28 build: `/data2/smythdata/geocal-build-1.28/build-pixi`, configured with the develop env's swig 4.4
  (`SWIG=`); its pixi env must be run with `env -i` from a develop shell. Regenerated wrappers that differ only
  in the `@SWIG:` path comments are restored rather than committed.
* 1.28's doxygen config documents anonymous namespaces (`EXTRACT_ANON_NSPACES`), which put their functions in
  the SWIG docstrings, which SWIG can't parse: use `static` functions there.
* The 1.28 test program links the installed library by rpath; `LD_PRELOAD=$PWD/.libs/libgeocal.so.0` tests the
  build. Running a test program against the old installed library stops working once a test needs a new
  symbol.
* Found while porting: 1.28's `gtproj2` failed on every run (`IbisColumn.data` doesn't exist there either), and
  its `ThreadPool` gave wrong results with more than one task. Both ported.
* **gcc 11.2 build (2026-11-13):** a throwaway pixi env, `/data2/smythdata/geocal-build-1.28-gcc11/build-pixi`
  (the 1.28 env's `pixi.toml` with `gcc_linux-64`, `gxx_linux-64` and `gfortran_linux-64` pinned to 11.2;
  conda-forge's gcc 11.2.0 with the env's newer libstdc++ runtime; delete the directory when done with it).
  `maintain_1.28` builds with no errors and passes the full C++ suite and the python tests (144 passed, 78
  skipped). Its 8 warnings: 5 in the generated SWIG wrappers and old code (unused variables, a string
  constant to `char*`), and `DirChange`'s destructor throwing (`-Wterminate`), a bug the earlier
  "destructors that could throw" port had missed; ported (`033cc4c7`, from `develop_2_0` `a7252a3a`, with a
  test), and the gcc 11 build then passes again.

### 2026-11-13: Phase 1 item 6 leftovers, stack trace memory and the `configure` check

* **Memory of the first stack trace.** A small program (linked against the build's `libgeocal.so`) times
  `GeoCal::Exception("test").stacktrace()` three times and prints `ru_maxrss` before and after. gcc 15.2:

  | Build | First `stacktrace()` | Later calls | `libgeocal.so` |
  |---|---|---|---|
  | Debug (`build-debug`, `--enable-debug`, `-Og -g`) | +59 MB `ru_maxrss` (62.6 → 121.4 MB); about 200 ms, 815 ms with a cold file cache | 0.03–0.07 ms, no growth | 403 MB |
  | Optimized (`build-pixi`) | +25 MB; 120–140 ms | 0.025 ms | 32 MB |

  The cost is libbacktrace reading the library's DWARF once; it is paid only when something asks for a
  trace, and only once per process. The skeleton measured +87 MB. Nothing to change.
* **Stacktrace `configure` check**, each build `make all` and `make check`:

  | Build | `configure` | `STACKTRACE_LIBS` | `make check` | `__glibcxx_backtrace` exported |
  |---|---|---|---|---|
  | `build-gcc14` (minimums) | `std::stacktrace` | `-lstdc++exp -Wl,--exclude-libs,libstdc++exp.a` | 213 pass | 0 |
  | `build-newest` (canary, gcc 16.2) | `std::stacktrace` | same | 213 pass | 0 |
  | `build-nostdtrace` (`--without-std-stacktrace`, gcc 15.2) | Boost.Stacktrace | empty | 213 pass | 0 |

  `build-nostdtrace` is new (`/data2/smythdata/geocal-build/build-nostdtrace`, the develop env); it can be
  deleted. Phase 1 item 6 has only the python subclass test (Phase 6) left; the rifle private `Printable`
  check was done in the rifle `--enable-werror` build.
* The rifle CI environment issue (`script/ci_local.sh`'s SPICE/Boost clash) is deferred: the maintainer
  (2026-11-13) says it is low priority, to do eventually, and it doesn't block Phase 2.

### 2026-11-13: Phase 2 baseline

At `976a2d1d`, frenchpeas, `build-pixi` (gcc 15.2, Boost 1.84). Logs and the API snapshot are in
`/data2/smythdata/geocal-build/phase2_baseline/` (not in the repository; `api.txt` is the snapshot to diff at the
end of the phase).

* `make check` 213/213 suites (it also ran the two new `location_to_file` test cases of item 1, written before the
  swap so they ran against libsdbx; both passed). `make golden-check` passes.
* Python (`pytest -n 10 tests`, installed editable): 2178 passed, 358 skipped, 14 xfailed.
* `make lint`: one finding, `misc-use-anonymous-namespace` for the `static check_compression_type` that triage #47
  added to `vicar_file.cc` (on rifle, where `make lint` wasn't run). Moved into an anonymous namespace
  (`ea21864d`). `make format-check` clean (apart from the new test lines, formatted before committing).
* Coverage wasn't rerun for the baseline: the last measurement (Phase T's end) stands, and Phase 2's coverage
  check is run at the end of the phase.

### 2026-11-13: Phase 2 item 1, libsdbx → Boost.Geometry R-tree

* `LocationToFile` now keeps a `boost::geometry::index::rtree<std::pair<box, std::size_t>, rstar<16>>`. The
  half-open ranges `[x1, x2)` are stored as closed integer boxes `[x1, x2 - 1]`, which gives exactly libsdbx's
  overlap test (`a1 < b2 && b1 < a2`), also for regions of size 0 or less (Boost's box intersects is a per-axis
  comparison, so a box with min > max still works). New tests written and passed against libsdbx first:
  `shared_edges` (tiles sharing an edge or corner) and `empty_region` (zero and negative sizes).
* **Behavior change:** results are sorted by insertion index, so where files overlap `find` gives the file added
  first and `find_region` lists files in the order added (libsdbx gave tree walk order). `overlapping_regions`
  now checks this. `RELEASE_NOTES_2.0.md` has it.
* **The R-tree is in `location_to_file.cc`, behind a private `Impl` pointer**, not in the header. Two reasons
  found while building: (1) Blitz's `blitz/tau.h` defines an empty function-like macro `CT(obj)`, and
  Boost.Geometry uses `CT` as a template parameter name, so any file including Blitz before
  `boost/geometry/...` fails to compile (the SWIG wrapper did); (2) `rtree.hpp` doesn't include the Cartesian
  strategies it needs, so it needs most of `boost/geometry.hpp`. `location_to_file.h` is included by the
  multifile headers and their wrappers, so the header now has only `printable.h`, `geocal_exception.h` and the
  standard headers. Copy (deep) and move are defined, with a test (`copy_and_move`); a moved-from object is
  empty and usable. The const functions can now run from several threads at once (the class comment says so).
* Removed: `thirdparty/libsdbx` (467 files; `thirdparty/` is now gone), `sdbx.am` and its includes,
  `srcsdbx`, `SDBX_ISYSTEM`, the doxygen `TAGFILES` link and `thirdparty` exclude, the `.clang-format-ignore`,
  `.clang-tidy` and `coverage.sh` excludes, the README.developer and `geocal_doxygen.h` sections, and the
  CLAUDE.md mention. The `sdbx/` headers and libsdbx docs are no longer installed.
* Results: `make check` 213/213, 0 warnings in a full rebuild of the affected files; Python 2178 passed, 358
  skipped, 14 xfailed (same as the baseline); `make lint` and `make format-check` clean. The 18
  `-Wdeprecated-enum-enum-conversion` warnings (gcc) and clang's libsdbx warnings had only this code as their
  source; the clang build at the end of the phase confirms.

### 2026-11-13: Phase 2 item 2, Boost → `std` (and Blitz)

One commit per library, each with `make check` 213/213, python 2178 passed (as the baseline) and
`make format-check`; release notes for each.

* **`filesystem`** (`e26a613c`): mechanical, plus by hand: the CartLab directory loops (a `BOOST_FOREACH` over an
  iterator pair) are a range for; `GeoCal::lexically_normal`, a 2016 copy of Boost 1.61's, now wraps
  `std::filesystem::path::lexically_normal` and drops a trailing separator, which keeps its results (only `"/.."`
  changes, to `"/"`); `GeoCalTempFile` creates its file with `mkstemp` (`std` has no `unique_path`, and `std`'s
  `path::string()` returns a copy, which the old `const std::string&` getter would have returned dangling).
  `-DBOOST_FILESYSTEM_VERSION=3` is gone. `libgeocal` still references `boost::filesystem` through Boost.Process
  (item 3).
* **`lexical_cast`** (`495297b8`): number to string is `std::to_string` (every use was an integer, checked; one
  test message uses `std::format`). String to number is the new `GeoCal::string_to<T>` in `string_to_number.h`
  (`std::from_chars` with `lexical_cast`'s rules: the whole string, optional sign, `inf`/`nan`; throws
  `Exception`), with tests. `tre_support.h`'s readers are built on one `read_field` (no fixed 1000 character
  buffer). One python test matched Boost's message text ("bad lexical cast"); it matches the new one.
* **`format`** (`ef96973e`): the TRE and DES writers. A script turned each format factory into a `constexpr`
  `std::format` string: printf right justifies strings, so `%Ns` → `{:>N}` (`std::format` left justifies
  strings by default), `%-Ns` → `{:<N}`; `%|N$...|` positional specs became plain ones in order. Enum arguments
  needed `static_cast<int>` (the compile errors found them all). Checked that no untyped field gets a double
  (`boost::format` prints those with 6 significant digits, `std::format` with the shortest round trip). Checked
  byte for byte with a scratch program (not kept) that writes every TRE of the RSM golden archives (plus each
  `RsmId` with the TRE writable converters, filled and blank optional fields) and the CSEPHB/CSATTB records of
  the DES test orbits, before and after: 33 records, 153,106 bytes, identical.
* **`date_time`** (`1d3f3b7b`): `geocal_time.cc`'s Unix toolkit (used when neither SPICE nor SDP is available)
  uses `sys_days` and `std::format("{:%FT%T}")` instead of `mktime` (local time) and `boost::posix_time`;
  invalid dates throw. The non-SPICE `Time::acs` and `Time::time_acs` use the same helpers; they don't compile in
  a SPICE build, so they were checked by compiling the file with `HAVE_SPICE` undefined (a shim config header
  first on the include path). That showed `time_acs` gave `parse_time` a string without the "Z" the Unix toolkit
  needs (fixed), and four unused parameters there (marked `[[maybe_unused]]`). `msp.cc`'s day of year
  conversion uses `std::chrono`; MSP builds only on rifle, so the snippet was compiled and run on its own
  (day 60 of 2016 is 2016-02-29). **Rifle:** build with MSP.
* **`multi_array`** (`a2863712`): replaced by `blitz::Array`, not `std` (§3.2 allowed either; Blitz is already
  geocal's array type and has arbitrary bases, which `Tile` needs, and external storage with any ordering,
  which `MemoryMapArray` needs for VICAR's BSQ/BIL/BIP). Things to know: copying a `blitz::Array` shares the
  data, so `Tile` has deep copies; `multi_array` zero fills and Blitz doesn't, so `MemoryDem` fills with 0 (a
  python test caught it; a C++ check is added); Blitz indexes with `int` and its `TinyVector` with `unsigned`,
  so `ptrdiff_t` indexes need casts. `RasterImage::read_array` is removed (`read()` returns a Blitz array).
  Found a bug: `IpiImageGroundConnection`'s look vector cache compared the wrong extents, so it was rebuilt on
  almost every call (fixed; the wrong-result case needs a subpixel count equal to the camera's sample count,
  so it has no test). The one `multi_array` left is in `air_mspi_l1b1.cc`, the type the external MSPI library
  returns (built only with that library).
* Not done here: `lint` runs at the end of the phase.

### 2026-11-13: Phase 2 item 3, compiled Boost libraries

* `libgeocal.so` `NEEDED`: `libboost_iostreams`, `libboost_serialization` (was also `libboost_filesystem`;
  `regex` and `date_time` were already dropped by `--as-needed`). `_swig_wrap.so`: `libboost_serialization`.
* The last `boost::filesystem` references came from Boost.Process v2 (`boost_pcall.h`, used by `rsm_nitf.cc`
  and `spice_kernel_list.cc`), which uses `boost::filesystem` unless `BOOST_PROCESS_USE_STD_FS` is defined.
  `boost_pcall.h` defines it for Boost < 1.88, where Process v2 is header only. From 1.88 Process is a compiled
  library and the way it was built decides (defining the macro against a library built without it would change
  `path` in function signatures), so it is left alone there. No env here has Boost ≥ 1.88 (the canary has 1.84
  too), so that case is untested; `BOOST_FILESYSTEM_LIB` stays on the link line because configure adds
  `boost_process` to it for 1.88 and later. `rsm_nitf_test.cc` includes `boost_pcall.h` rather than Boost.Process
  directly, so the setting is in one place.
* `geocal.am` and `geocal.pc.in` no longer link `BOOST_REGEX_LIB` and `BOOST_DATETIME_LIB`. The shared
  `config/m4/ac_boost.m4` still looks for them (the skeleton and framework use the same file); not changed.
* Results: 213/213 (with `boost_nitf_rsm` installed, so `rsm_nitf_test` runs Boost.Process), python 2178 passed.

### 2026-11-13: Phase 2 item 4, small cleanups

* **`BOOST_FOREACH`** → range for (99 uses, script; unused `boost/foreach.hpp` includes removed too). Every
  range expression was listed and checked for the one case where a range for differs (a reference into a
  temporary in a chained call, `f().g()`, which dangles before gcc 15's C++23 lifetime extension): the only
  chained one, `orbit_underlying()->orbit_data_map`, is a copy of a pointer the object owns. Loop variables keep
  their declared types; gcc's `-Wrange-loop-construct` (4) and clang-tidy's `performance-for-range-copy` (21)
  then made the copied `shared_ptr`s, strings and map entries `const&` (clang-tidy's own fixes), plus one
  `reserve`.
* **`boost::noncopyable`** (16 classes) → deleted copy operations, plus `~X() override = default` where
  `cppcoreguidelines-special-member-functions` wanted it (the base hid the copy operations from it before).
  Seven classes already had deleted copies from Phase 1. `RsmPolynomial` derived from `noncopyable` but also
  defines a copy constructor (a user copy constructor default constructs the base, so it was copyable all along);
  it keeps it.
* **`scoped_ptr`** → `std::unique_ptr` (4 left, `geocal_gdal.cc`; the others went with items 1 and 2).
* **`M_PI`** → `std::numbers::pi` (15, all tests); `constant.h`'s `pi` literal too.
* **`starts_with`/`ends_with`**: 3 found by grep, 1 more (`ifstream_cs.cc`) by clang-tidy.
* `.clang-tidy`: `modernize-use-starts-ends-with` and `modernize-use-std-numbers` are on, the latter with
  `DiffThreshold: 1e-10` so it flags only exact spellings (at the default, 0.001, it flagged quaternion test data
  near 1/pi, and 3.14159 in a stream precision test).
* Results: 213/213, python 2178 passed, `make lint` and `make format-check` clean.

### 2026-11-13: Phase 2 item 5, `-Wconversion` adopted

* Measured at `4d366772` (gcc 15.2 SARIF over the compile database, geocal's own files): 149 warnings at 148
  places in 39 files (83 `-Wconversion`, 66 `-Wfloat-conversion`); Phase 2's swaps had removed some of the 182
  of 2026-11-10. Each was looked at; most are container sizes and counts to `int` (Blitz shapes, GDAL and
  `MapInfo` arguments), `floor`/`ceil`/`round` results to `int`, sizes to `double` in averages, and `double`
  line/sample bounds passed to the RSM `fit` functions' `int` parameters in tests.
* **Found a bug:** `GlasGfmCamera` cached `delta_sample_pair` (a `double`, the setter only requires > 0) in an
  `int`, so 2.5 acted as 2 and anything below 1 divided by zero. The cache is a `double` now (`floor` for the
  pair index); whole numbers give the same results. New test `fractional_delta_sample_pair` (compared with the
  equivalent `QuaternionCamera`), checked to fail with the old `int` cache (42 errors).
* Looked at and left as they were (a cast keeps the behavior): `QuaternionCamera` takes `double` line and
  sample counts (its SWIG signature) into `int` members; `geocal_rpc.cc` calls `mask()` with `double`s that are
  always whole numbers; `AirMspiIgcCollection` keeps its DEM resolution as a serialized `double` and passes it to
  an `int`; `PanSharpen` truncates the overlap's size; `median_calc`'s vector is never empty (the window has its
  own pixel); `LsmMatcher`'s unsigned subtraction is the template size minus 6.
* How: the SARIF ranges, with a script that wraps a range in `static_cast<target>` when it is a balanced
  expression (129), and by hand for the rest (ranges that are `)`, `]`, a macro name, or span lines: compound
  assignments, the GDAL `RasterIO` calls, two `-Wconversion`s inside `BOOST_CHECK`). Warnings measured before
  a hand edit have stale columns: the script garbled two lines in `glas_gfm_camera.cc` that had been edited
  after measuring (caught by checking for `static_cast<...>)`).
* Adopted: `-Wconversion` in `ac_geocal_warnings.m4` (geocal now has all the skeleton's flags), and
  `bugprone-narrowing-conversions` in `.clang-tidy`, which found 3 more (`boost::array` sizes, a compile time
  constant that gcc doesn't warn about) and a float loop counter in the new test.
* Results: a clean rebuild (`make clean` first; the flags don't trigger recompiles) has no warnings;
  213/213; python 2178 passed; `make lint` and `make format-check` clean.

### 2026-11-13: Phase 2 item 6, leftovers of Phases 0 and 1

* `check_all.sh`: lint is zero tolerance (`make lint` must pass), and so is any compiler warning in geocal's own
  code (`lib/`, `swig_rules/lib/`): `compare_findings.py compare` reports those as new whatever the baseline
  says. The warning baseline remains only for code geocal doesn't write, the generated SWIG wrappers (clang
  reports a few in SWIG's director code). Checked with a fake log. The lint baseline (`lint.txt`) is no longer
  used.
* `GdalBase::data_set_` is no longer `mutable` (it builds; nothing const changes it). `MemoryMapArray::data_`
  lost its `mutable` in item 2's rewrite.
* `DOT_MULTI_TARGETS` removed from `config/doxygen.cfg` (obsolete in doxygen 1.18).
* The optional one, done: the four files that named `polymorphic_[io]archive` unqualified, and
  `swig_rules/include/director_serialization.i` (the generated wrappers used the names too; the skeleton no
  longer has SWIG rules to copy from), now say `boost::archive::`, and `geocal_serialize_support.h`'s global
  `using` declarations are gone (release note). `geocal_quaternion.cc` keeps its own file-level `using`s.
* Results: 213/213, python 2178 passed.

### 2026-11-13: Phase 2 end of phase checks, fixes found by them

* `check_all.sh` over build-pixi (gcc 15), build-gcc14, build-clang, build-werror and build-noser
  (`--cxx-only`): every build, `make check`, golden, format and lint passed; the engine-names step failed.
  * Item 6's `boost::archive::` qualification in `hdf_orbit.cc` named the engine in class code. New macro
    `GEOCAL_SPLIT_INSTANTIATE(...)` in `geocal_serialize_support.h` (variadic, as a template's name has commas;
    `GEOCAL_SPLIT_IMPLEMENT` uses it), used for the five `HdfOrbit` instantiations.
  * `srtm_dem.h` and `gdal_raster_image.h` (from the triage #58 and #51 work, so this step was already failing
    before Phase 2) have `load_construct_data` and friends for classes without a default constructor: engine
    code, added to `check_engine_names.py`'s `ALLOWED` like `gdal_raster_image.cc`.
* clang warned in four of geocal's own files (now zero tolerance): an unused counter in `golden_archive_test.cc`,
  one in `pan_sharpen_test.cc` (now printed), an unused lambda capture in `geocal_thread_pool_test.cc`, an unused
  parameter in `serialize_all_instances.h`. Fixed; the baselines in `script/check_all_baseline/` (added to the
  repository, as `check_all.sh` needs them) only list wrapper (`camera_wrap.cc`, clang) and Boost.Geometry
  R-tree (`-Wmaybe-uninitialized` in `stl_heap.h`, gcc 14 only) warnings.
* The API snapshot diff against the Phase 2 baseline found three constructor docstrings (`IgcRayCaster`,
  `PosCsephb`, `RsmBParameterDesc`) that had lost their text in item 4: doxygen lists the deleted copy
  constructor that replaced `boost::noncopyable`, `doxy2swig.py` wrote an empty `%feature("docstring")` for it,
  and SWIG keeps the last one for a name. `swig_rules/doxy2swig.py` now skips deleted functions (as it skips
  non-public ones). Moving the deletes within the class doesn't help (doxygen orders the members itself).
  `GeoCalTempFile`'s constructor gained its docstring the same way. The API diff is now only the intended
  `GeoCalTempFile` and `LocationToFile` doc changes (and `__firstlineno__`).
* Sanitizer build (`build-asan`, `make -j12 check`, 76 min): 211/213. UBSan reported "applying non-zero offset
  to null pointer" in blitz's `resize` (`tile` and `tiled_file` suites): item 2's `Tile::swap` resized to an
  empty range (`clear_tile`, `TiledFile`'s empty swap), and an empty `blitz::Array` has a null data pointer to
  which blitz adds the old base's offset. `Tile::swap` now makes a fresh empty array for an empty range (its
  `min_index()` is then zeros; nothing uses an empty tile's). `tile_layout` also checks an empty range away
  from 0 and refilling the tile. New in Phase 2, so not a backport. Both suites then pass under the sanitizers
  with no report.
* `make installcheck`: only the 12 known `picmtch5` failures (frenchpeas only). Python tests (`pytest -n 10`):
  2178 passed, 358 skipped, 14 xfailed, as at the baseline. A full sanitizer rerun after the `Tile` fix:
  213/213, no report.
* Coverage (`make coverage`) first failed in gcovr's merge ("Got function `~SwigTypeMapperBase()` on multiple
  lines"): the coverage build still had the objects and `.gcno` files of `PaintClass` (removed in Phase T2)
  and an old `boost/backtrace`, compiled against an older header. `script/coverage.sh` now deletes the objects
  and `.gcno` files whose source is gone after building. Result: C++ tests alone 89.0% (was 88.2% at the
  2026-11-09 measurement), with Python 90.9% (was 90.1%); one Python failure, the known
  `rsm_tiepoint_test` timeout at `-O0`.
* **Phase 2 is done** on frenchpeas. Left for rifle: an MSP build (`msp.cc` changed), the Boost ≥ 1.88 path of
  `boost_pcall.h`, and the ECOSTRESS archives (in the plan's open items).

### 2026-11-14: the real ECOSTRESS archives (Phase 0 step 5, the part that was left)

Details and reasoning in `ecostress_golden_archives_plan.md`.

* Three `L1B_GEO_QA` files looked at (the ECOSTRESS unit test one, a collection 3 and a collection 2
  production sample). Archives are gzip compressed XML in opaque datasets under `/PythonObject`. Collection 3
  has a scan mirror and a time table per scene and empty per pass datasets; collection 2 has the whole
  `EcostressIgcCollection` (72 MB of XML) and the tie points.
* `unit_test_data/golden/ecostress/`: 5 archives extracted with the new `script/extract_ecostress_archives.py`
  and 3 older ones from the ECOSTRESS repository, with `MANIFEST` and `README.md` (7.7 MB).
* `ecostress_archive_check` (new program, in `make check`; `make ecostress-archive-check`): reads each
  archive, checks the class, compares the rewrite. `configure --with-ecostress-source` (found by default at
  `../ecostress-level1`) compiles eight unchanged ECOSTRESS sources for it; `ecostress_archive_shim.h` holds
  what they need for geocal 2.0 (`range_check` only, so far). Without the source: one archive checked, the
  rest skipped, exit 77 (SKIP). `check_all.sh` reports the counts.
* The collection 2 `igccol` names production files. With stand-ins for them the whole archive reads and
  writes; its rewrite differs from the archive only in the orbit time range (from the stand-in orbit) and a
  class version, so the expected value is the hash of what geocal 1.28 wrote.
* Baseline: geocal 1.28 and `develop_2_0` at `10703ee0` write the same bytes for all 8. 8 ok on frenchpeas.
* Open: Phase 5 breaks the ECOSTRESS sources (needs an ECOSTRESS branch); the python path in Phase 6; a run
  on rifle; `geocal.pc` lacks `-pthread` (Blitz needs it; found building against the installed 2.0).

### 2026-11-14: rifle, `ecostress_archive_check`

* ecostress-level1 at `27fabc7` (`/ldata/smyth/ecostress-level1`, linked at `/ssdata/smyth/ecostress-level1`).
  `make -j 20 all` in `build-pixi` (8.5 min) shows `ECOSTRESS archive test source: yes`; all eight ECOSTRESS
  sources compile with `ecostress_archive_shim.h` unchanged.
* `make ecostress-archive-check`: `8 ok, 0 failed, 0 skipped`, so the `igccol` rewrite hash is the same on
  rifle as on frenchpeas. `make -j 20 check`: 214/214, `ecostress_archive_check` PASS (not SKIP).
* Needs `LD_LIBRARY_PATH` unset on rifle (see the rifle memory note).
* The production `l1_osp_dir/camera.xml` (from `/home/smyth/Local/ecostress-test-data/latest`, 2025-06) is in the
  corpus as `l1_osp_camera.xml` (no paths in it, expect `same`): 9 ok.
* MSP build (`--with-msp`): compiles, the C++ suites pass in the 214/214, and after `make install` the Python
  tests pass (`pytest -n 10 tests`: 2258 passed, 275 skipped, 17 xfailed, 0 failed).
* Boost >= 1.88 path of `boost_pcall.h`: not exercised. rifle has Boost 1.84 (pixi env) and 1.75
  (`/opt/afids_support`), so it needs a newer Boost than either machine has.

### 2026-11-14: rifle, Boost 1.92 (`build-newest`)

* `/ldata/smyth/geocal-build/build-newest`, from `env/newest` with local edits to its `pixi.toml` (not
  committed): `libboost-devel = "1.92.*"` and `python = "3.14.*"`, since only the afids channel's py314 builds
  allow Boost 1.92 (the py313 ones pin 1.84). `afids-development-tools` 1.07 py314 depends on the nonexistent
  `types-seaborn-stubs` (conda-forge has `types-seaborn`), so its dependency list is in the manifest instead.
  Solved to Boost 1.92.0, gcc 16.2, python 3.14.7, GDAL 3.13.3, numpy 2.4, swig 4.4.1. Configured
  `--without-documentation`; run through `run_clean.sh` there (clean environment, `LD_LIBRARY_PATH` unset).
* **Boost >= 1.88 path of `boost_pcall.h`: done.** configure finds `-lboost_process`, `libgeocal.so` needs
  `libboost_process.so.1.92.0`, and `rsm_nitf_test` runs the installed `boost_nitf_rsm` (4 s, so it really
  runs). Build: 4 warnings, all one gcc 16 `-Warray-bounds` in Boost's `shared_ptr_helper` reached from
  `our_shared_ptr::reset` (`ground_mask.cc`), presumably a false positive.
* `make -j 20 check`: 212/214 at first; `cart_lab_multifile` and `landsat7_global` failed in `gdalbuildvrt`
  ("ungeoreferenced image"). Cause in vicar-gdalplugin, not geocal: GDAL 3.12 made
  `GetGeoTransform(GDALGeoTransform&) const`/`SetGeoTransform(const GDALGeoTransform&)` the virtuals, so the
  plugin's `double*` versions no longer override and VICAR files lose their geotransform. Fixed in
  `/home/smyth/Local/vicar-gdalplugin` (both signatures under a GDAL version check, marked `override`; builds
  against GDAL 3.11 too). The plugin's link also needs `liblzma.so` from `gdal-config --dep-libs` (recipe gets
  `xz` in host). With the fixed plugin installed in the env: 214/214.
* Python (`pytest -n 20 tests`): 9 failed, 2215 passed, 311 skipped, 15 xfailed. All 9 are python 3.14, not
  Boost: `multiprocessing` now defaults to `forkserver` on Linux. `job_handle_test.py` (3) can't pickle local
  classes and `_weakref`; `rsm_project`, `rsm_tiepoint`, `surface_image_project`, `igc_raycast_project` and
  `write_image` with `--number-process` (6) fail with "start a new process before the current process has
  finished its bootstrapping phase" (the `bin/` scripts have no `if __name__ == "__main__"`). Not fixed yet.
* **New afids packages (later the same day).** Every recipe in afids-conda-package got a build number bump and
  was rebuilt (`_2`; libblitz `1001`). The recipe fixes: vicar-gdalplugin builds from `0846161e3` (the GDAL
  ≥ 3.12 geotransform fix) with `xz` in host; afids-development-tools lists `types-seaborn`; libblitz's
  recipe test includes the headers with `-isystem` (with `-I`, gcc 16 `-Wextra` gives about 280 warnings
  inside Blitz, conda-forge's unpatched build too, so the package went to `broken/`). Fresh env
  `/ldata/smyth/geocal-build/build-newpkgs` from `env/newest` with the same local edits as `build-newest`, but
  the real afids-development-tools, `libblitz` `*_1001`, and the `_2` builds pinned; no workarounds needed.
  geocal: 4 warnings (the same `-Warray-bounds`), `make -j 20 check` 214/214, and the same 9 python 3.14
  failures (2215 passed). The `env/linux`, `env/gcc14` and `env/newest` pins moved to `libblitz` `*_1001`; the `linux` and `gcc14` locks were updated for libblitz only (`pixi update libblitz`), and the locked `linux` env installs. Next steps for
  frenchpeas are in the plan's open items table.

### 2026-11-14: plan review after Phase 2

The plan was read in full against the tree at `4d2a941e`; what changed is listed in its §0.8.

* The plan's "Next" said Phase 3. Its own §5 puts review pass 1 after Phase 2, with backport batch 2 after
  the fix plan. Corrected; review pass 1 is the next step.
* The eight ECOSTRESS sources `ecostress_archive_check` compiles were checked against what Phases 3–5 change:
  one include (`geocal_gsl_root.h`, Phase 3), one `boost::array` line (`ecostress_orbit.cc`, Phase 4), then
  every pointer (Phase 5). The phases have the steps; the Phase 5 choice is open item 16 of §10.
* `geocal.pc.in` now has `PTHREAD_CFLAGS` and `PTHREAD_LIBS`. Reproduced first: a one line program including
  `geocal/geocal_time.h`, compiled with `-std=c++23` and `pkg-config --cflags geocal`, stopped at Blitz's
  `#error` about thread support; with the regenerated `geocal.pc` it compiles. The library's own build was
  never affected (`AX_PTHREAD` adds the flag to `CXXFLAGS`). Not a backport: 1.28's `geocal.pc` has the flag.
* §11 got the rows for framework and the skeleton from Phase 2 and from the ECOSTRESS archive work.
* `ci_local.sh` builds a clone with no ECOSTRESS source next to it, so its configurations skip the ECOSTRESS
  classes unless `CI_CONFIGURE_FLAGS` has `--with-ecostress-source=DIR`. Noted in Phase 0 step 5, not changed.

### 2026-11-14: review pass 1, the review

`code_review_pass1_2026-11-14.md` has the findings, what was and wasn't covered, and a proposed fix plan.

* Method: a wide clang-tidy run with the static analyzer over all 436 files (863 findings, no memory or logic
  error in geocal's code); pattern searches with every hit read; `swig_rules/lib` and Phase 2's new code read
  in full; 65 probes from python with degenerate input, each in its own process; archive reads of bad files;
  file round trips under a `de_DE` locale built with `localedef` into a scratch directory (`LOCPATH`); every
  installed header compiled alone.
* Confirmed: numbers in VICAR labels and GDAL metadata follow the process locale, so RPCs and map projections
  are silently wrong under a decimal comma; copying a `TiePoint` with no ground location is a segmentation
  fault; `RasterImage::read` with a negative size is a segmentation fault; archive read errors don't name the
  file; `MapInfo::scale(0, 0)`.
* Most of `Implementation/`, `CartLab/` and `Mspi/` was covered by tools and searches, not read.
* Nothing fixed yet: the fix plan has decisions for the maintainer.
* Also written: `ecostress_modernization_assessment.md` (ECOSTRESS's C++ library is 6,191 lines and fits in
  this plan; its bindings, python and PGEs are a separate exercise after Phase 6).

### 2026-11-14: review pass 1, fixes P1–P6; ECOSTRESS branch; rifle merged

* The fixes of `code_review_pass1_2026-11-14.md` §7.3, steps P1–P6, one commit per step (`27fd7910` to
  `9b9fc66b`); its §8 has what differed from the plan (a check not adopted, two wrong clang-tidy fixes taken
  back, a sixth number format bug). Results: `make check` 215/215, no warnings, lint and format clean, python
  2178 passed (the baseline).
* **The wide clang-tidy run of the review didn't report header findings** (its header filter didn't match the
  paths in the compile database). To redo for the bug oriented checks.
* **ECOSTRESS** (`2d59dbfb`; ECOSTRESS `fb87b5d` on its new branch `geocal_2.0`, not pushed): the range checks
  qualified, `band_to_band_tie_points` returns a `shared_ptr` (an `Observable` can't be copied in 2.0).
  configure accepts only that branch, the shim header is gone, and all 21 library sources are compiled by
  geocal's `make check`.
* **The rifle branch is merged** (`fc292748`): the Phase 2 rifle checks are done, the production camera archive
  is in the corpus (9 ok here too), and the env files pin `libblitz` `*_1001`.
* **Left for the pass:** the env update to the new afids packages, then P7's end checks on that env, the
  header rerun, backport batch 2.

### 2026-11-14: frenchpeas env updated to the new afids packages (review pass 1, the env step)

* `make -C env update-env PIXI_LOCKED=no` then `make update-lock`: the default env (`env/linux`) now solves to
  python 3.14.7, Boost 1.92.0, gcc 16.2, GDAL 3.13.3, numpy 2.5.2, OpenCV 5.0, swig 4.4.1, the afids `_2`
  packages and libblitz `_1001`. `pixi.toml` unchanged; only the lock moved. With that the default env is
  what rifle's canary was, so `env/newest` only differs once conda-forge moves past it (README updated).
* `env/Makefile`: `make update-env PIXI_LOCKED=no` failed ("invalid value 'no' for '--locked'"): make exports a
  variable given on its command line, and pixi 0.83 reads `PIXI_LOCKED` itself. `unexport PIXI_LOCKED`.
* **`env/gcc14` stays at the minimums** (gcc 14, Boost 1.84, python 3.13), on its old `_0` afids packages with
  libblitz `_1001`; that is its purpose, and its lock still resolves against the channel.
* The 9 python 3.14 failures (rifle, `build-newest`): geocal's parallel code depends on `fork`, so it now asks
  for it. `JobHandle` derives from `multiprocessing.context.ForkProcess`; `parallel_process_image` and the
  `--number-process` pools of `rsm_project`, `surface_image_project`, `igc_raycast_project` and `tp_collect` use
  `get_context("fork").Pool`. Under `forkserver` the scripts failed at start (no `__main__` guard), and
  `parallel_process_image`'s workers would have written into pickled copies of the output `np.memmap`, losing
  the output silently. Release note; backport line.
* mypy on the new env (mypy 2.4.1, scipy-stubs 1.16.1, matplotlib now typing `cm.hot`): an unused ignore in
  `ply_file.py`, and `spice_igc.py`'s two `minimize_scalar` calls now say `method="bounded"` (what scipy picks
  for `bounds=` anyway) and `args=()` (the stubs' `bounds=` overloads have no default for `args`).
* Results, `build-pixi` (full rebuild): 4 warnings, all gcc 16 `-Warray-bounds` inside Boost's
  `shared_ptr_helper`, reached from `our_shared_ptr::reset` (`swig_rules/lib/serialize_shared_ptr.h`) in
  `ground_mask.cc` (next entry); `make check` 215/215; python 2178 passed, 358 skipped, 14 xfailed (the
  baseline, so the 9 are fixed); `make mypy` clean.

### 2026-11-14: gcc 16 `-Warray-bounds` in `our_shared_ptr::reset`

* The 4 warnings of the new env (rifle's `build-newest` had them too): gcc 16 inlines `our_shared_ptr::reset`
  (`swig_rules/lib/serialize_shared_ptr.h`) into `ground_mask.cc` and confuses the 32 byte control block of
  the temporary `shared_ptr(r, null_deleter())` with the `shared_ptr_helper` that Boost's `sp_ms_deleter`
  destroys. A false positive, but it would fail `build-werror` and the zero warning rule. The temporary
  only exists so `is_python_director` can look at the object (every caller only uses the pointer), so it is
  now a non-owning aliasing `shared_ptr` with an empty owner: no control block, no allocation, no warning.
  Full rebuild: 0 warnings, `make check` 215/215, python 2178 passed (the director serialization tests go
  through this path).

### 2026-11-14: review pass 1 end checks (P7) on the new env, what they found

* **configure stopped in the werror, noser and asan builds** ("Could not find a c++ compiler"):
  `afids_common.m4` tests `test -f "$CXX"`, and with gcc 16 `AC_PROG_CXX` appends `-std=gnu++11` to `CXX`;
  with a full path in `CXX` (those three builds) both the file test and the PATH search failed. It now tests
  the first word, `${CXX%% *}`. `config/m4` is shared with the other AFIDS repositories: §11.2 row.
* **automake 1.17 → 1.20:** the new env has automake 1.20, and the committed `configure`, `Makefile.in` and
  `aclocal.m4` were made with 1.17, so maintainer mode couldn't regenerate them (`aclocal-1.17: command not
  found`). Regenerated once with `./bootstrap` (autoconf 2.72, automake 1.20, libtool 2.5.4; about 3,000 lines,
  no `config/` aux file changed). The generated files now come from the default env. `env/gcc14` still has
  automake 1.17: its builds only rerun `config.status` (the generated files are newer than their sources),
  but a `.am` change built only there would need `aclocal-1.20`.
* `check_all.sh --clean` over build-pixi, build-gcc14, build-clang, build-werror, and build-noser
  (`--cxx-only`): builds, golden, format, engine names and lint passed; three findings:
  * **gcc 16 `-Warray-bounds` in `observer_test.cc`** (build-pixi and build-noser warnings, build-werror's test
    build): gcc speculatively devirtualizes the hook calls on every `ObserverTest` to `ObserverHooks`' overrides,
    inlines them in the guarded branch, and warns that the counters lie past an `ObserverTest`. A false
    positive; moving `ObserverHooks` out from under `ObserverTest` didn't help (gcc speculates over the whole
    `Observer` hierarchy). The four hooks are `[[gnu::noinline]]`, with a comment.
  * **`ecostress_archive_check` didn't link in build-clang** (`typeinfo for EcostressOrbitOffsetCorrection`):
    `ecostress_igc_collection.o` (linked) uses that class, whose source was only compiled. The gcc builds
    linked because conda's `-ffunction-sections`/`--gc-sections` drop the function that uses it; the clang
    build has neither. `ecostress_orbit_offset_correction.o` is now linked (it needs nothing from HDF-EOS).
    First found now because the 21-source change (`2d59dbfb`) came after Phase 2's clang run.
  * build-noser's ECOSTRESS line was empty: without serialization the program prints "nothing to check" and no
    counts. `check_all.sh` shows the last line then.

### 2026-11-14: review pass 1, the header rerun of the wide clang-tidy run; installcheck and sanitizer

* **Headers:** the review's wide run again (`review1/wide.sh`'s checks), over the 438 library and test `.cc` files,
  with the header filter `.*/(lib|swig_rules/lib)/.*` that matches the compile database's
  `../../geocal-repo/./lib/...` paths (52 min, 6 jobs). 519 distinct findings in geocal's headers
  (`review1/hdrrun/hdr_findings.txt`, not in the repository). **No bug.** By check: `portability-avoid-pragma-once`
  255, the `Exception e; throw e` idiom 58, `misc-multiple-inheritance` 49 (by design), `cert-dcl58-cpp` 27
  (the `std::` overloads for `AutoDerivative`, long-standing; `printable.h`'s `std::formatter` specialization is
  allowed), `portability-template-virtual-member-function` 26, parameter names 23, `owning-memory` 19 (Phase 5),
  and small counts of the rest. Looked at one by one: the self-assignment and unconventional `operator=` reports
  (`RsmBSubgroup`, `RsmBUnmodeledCovariance`, `ArrayAd`, `AutoDerivative`, `AutoDerivativeRef`) are all safe
  (copy before reference, or an array copied onto itself; `AutoDerivativeRef`'s `const` assignment is
  intended); `TleOrbit`'s "uninitialized field" is `epoch_`, filled lazily and only read through the accessor
  that fills it, and not serialized; the 10 virtual calls in constructors mean the class's own function (as
  in §5 of the review); `make-member-function-const` stays off.
* **Parameter names (the review's "fix by hand", not done in P1–P6):** clang-tidy's own fix renames the
  declaration to match the definition, which went the wrong way in half the cases (`Number_line` → `Nline`,
  `Raw_data` → `d`), so by hand, keeping the clearer name: the definitions of `PosExportOrbit::process_line`,
  `CalcRaster::read_double`, `AirMspiNavData`, `IfstreamCs`; the headers (and `.i` files, so python keyword
  names, release note) of `Rpc::generate_rpc` (`Nln`/`Nsmp`: grid divisions, not latitude and longitude),
  `RsmBUnmodeledCovariance` (the typo `Cow_`) and `OgrWrapper::add_spatial_reference`; `VicarFile::rpc`/`rsm`'s
  header takes the definition's `V`, since VICAR RTL's `defines.h` defines a macro `R`; the forward
  declarations of `pow`/`pow2`. Left: the 9 `VicarFile`/`VicarLiteFile` `label<>` specializations, whose
  `(K, P)` differ from the primary template's `(F, Property)` (11 small bodies to rename for a style check
  that isn't adopted). The regenerated wrappers are SWIG 4.4.1 (the new env's).
* **`make installcheck`** (build-pixi, the new env): 2178 passed, 358 skipped, 14 xfailed, **no failure**. The 12
  `picmtch5` failures accepted as frenchpeas-only (CLAUDE.md) are gone with the new env.
* **Sanitizer build** (`build-asan`, `make -j12 check`): 214/215. `generic_object_map`'s new
  `read_errors_name_the_file` (review pass 1) reads an XML archive as binary, which makes Boost ask for a huge
  allocation; ASan stops the program there instead of throwing `std::bad_alloc`. That one check is skipped
  under `__SANITIZE_ADDRESS__` (as `boost_pcall_test.cc` does). Not a bug.
  Rerun of that suite after the change (and the parameter renames and the rifle merge): passes, no sanitizer
  report. **Review pass 1 is done**; next is Phase 3.

### 2026-11-14: rifle's MSPI-Shared fixes merged

* `rifle` at `7259d360` ("Fixes for MSPI-Shared only code", on top of the earlier rifle merge `b2162d30`), merged
  into `develop_2_0` with no conflicts. From a new MSPI-Shared build on rifle (`build-mspi-shared`): the
  `AirMspiL1b1` off by one line, the chain test camera model, the python `AirMspiIgc` for 8 grid GRP files
  (GDAL reads only `StructMetadata.0`; details in `test_expansion_plan.md`), value checks and image round trips
  in the AirMSPI tests, and the 5 AirMSPI golden archives (`no_orphan_files` allows them without MSPI-Shared).
  Release notes came with it.
* Checked here on the new env (no MSPI-Shared, so the AirMSPI tests skip): build, `make check`, golden check,
  ruff, mypy and the python tests: 0 warnings, `make check` 215/215, golden check ok, mypy clean, python 2180
  passed, 359 skipped, 14 xfailed (2 tests more than before the merge, 1 more skip: the GRP test needs rifle's
  data). ruff 0.x of the new env flagged `subprocess.run` without `check` in `serialize_write_error_test.py`
  (older code, not the merge): `check=False`, since the tests look at the exit status.
* Docs: CLAUDE.md's machine table has the MSPI-Shared build, the plan's phase-end rifle run includes it, and the
  backport list has the three fixes (to port on rifle). The mistakenly pushed `rifle_fix` (at the old `master`,
  `e6577fe0`, nothing new) is deleted.

### 2026-11-14: Phase 3 (GSL removal), before starting

* **Baseline** at `23f47840` (`geocal-build/phase3_baseline`, its `run.sh`): `make check` 215/215, golden check ok,
  python 2180 passed, 359 skipped, 14 xfailed, format and lint clean, `api.txt` (the API snapshot). Plus the
  `check_all.sh` runs and the sanitizer build of review pass 1, on the same tree less the rifle merge. Coverage:
  `script/coverage.sh` run from a worktree at the baseline commit (`/data2/smythdata/geocal-p3base`, build
  `geocal-build/build-coverage-p3base`), so the source edits of the phase can't leak into it.
* **Eigen** (`eigen >=3.4`, conda-forge has 5.0.1) in `env/linux`, `env/gcc14`, `env/newest` and `env/osx`; the
  `linux` and `gcc14` locks only gained eigen (`pixi install` on the edited manifest, then `make update-lock`).
  The `osx` lock isn't updated (needs the afids osx packages; do it on a Mac). Eigen 5.0.1 still has
  `unsupported/Eigen/NonLinearOptimization` (`HybridNonLinearSolver`). `config/m4_local/ac_eigen.m4`:
  `--with-eigen=DIR`, else `$CONDA_PREFIX/include/eigen3`, `/usr/include/eigen3`, `/usr/local/include/eigen3`;
  checks for the NonLinearOptimization module and compiles a test; `EIGEN_CFLAGS` is `-isystem DIR`. Required;
  in the configure summary. Used by the library and the tests, not by the installed headers (so not in
  `geocal.pc`).
* **What is GSL now** (call sites): N-D `gsl_root` (`glas_gfm_camera.cc`, `rsm.cc`, `geocal_rpc.cc`), `gsl_fit`
  (`quadratic_geometric_model.cc`, `rsm_low_order_polynomial.cc`, `rsm_rational_polynomial.cc`, `geocal_rpc.cc`,
  weighted in `Rpc::fit_no_blunder`, whose chi squared drives its blunder detection), LU (`lsm_matcher.cc`,
  `gsl_invert` in `rsm.cc`), the 10 point Gauss-Legendre table (`refraction_msp.{h,cc}`), `gsl_check` and
  `no_gsl_abort` (`geocal_exception.h`, public, and python), `GslVector` in `Rpc::fit_no_blunder`'s signature
  (`geocal_rpc.h`). **The 1-D roots are already Boost's `toms748_solve`**; only an unused Brent solver class is
  left of GSL there. No caller uses the covariance `gsl_fit` returns. ECOSTRESS includes `geocal_gsl_root.h`
  and nothing else of it. `libcarto` links GSL itself, and `ac_carto.m4` needs `have_gsl`, so GSL stays in
  the AFIDS env (as §3.4 expected).
* **Golden archives a solver change can move** (fresh writes): the fits `RsmRationalPolynomial` (not marked
  machine dependent, so its fresh write is checked byte for byte now), `RsmLowOrderPolynomial`,
  `RsmRpPlusGrid`, `RsmMultiSection` (marked), `RsmGrid`; and what is built from the fitted
  `rp_from_rpc`: `RsmAdjustableParameterA`, `RsmAdjustableParameterB`, `RsmIndirectCovarianceB`. Each step runs
  the golden check; an entry that changes is compared with `script/golden_numeric_diff.py` (new: numbers
  compared as numbers, any other difference is structural) after `make golden-update`, and only then
  committed. Reading the golden files and the ECOSTRESS archives must not change.

### 2026-11-14: Phase 3 step 1, Gauss-Legendre

* `RefractionMsp`'s fixed 10 point Gauss-Legendre quadrature: `boost::math::quadrature::gauss<double, 10>` in place
  of `gsl_integration_glfixed`. The table pointer member, its destructor code and the C adapter are gone.
* Side by side: the corrected ground distance for 27 cases (3 wavelength/temperature/pressure settings, 3 orbit
  times, 3 samples), through the installed GSL build and then the new one: **identical in every bit**.
  `refraction_msp` and the golden check pass, 0 warnings.

### 2026-11-14: Phase 3 step 2, LU

* New `geocal_linear_algebra.{h,cc}` (installed header, no Eigen in it): `invert`, an LU decomposition with
  partial pivoting (Eigen `PartialPivLU`), throwing for a matrix that isn't square or is singular. New internal
  header `geocal_eigen.h` (not installed): copies between Blitz (any strides and base) and Eigen, and
  `lu_singular` (a zero pivot, the check GSL's LU made, which geocal reported as an error). `LsmMatcher::solve`
  and `Rsm::mapping_matrix` (the old `gsl_invert`) use them. New suite `geocal_linear_algebra`, with the error
  cases and a strided view with a nonzero base.
* Side by side: a scratch program, GSL's `LU_decomp`/`LU_invert` against Eigen on 300 random and normal
  equation matrices (n = 2 to 31, condition numbers to 1e4): the inverses differ by at most 0.5 of
  condition number times machine epsilon; on an exactly singular matrix GSL returns an error and Eigen a zero
  pivot. `LsmMatcher.match` on synthetic shifted images, 108 matches through the installed GSL build and the
  new one: image coordinates differ by at most 4e-14 pixel, sigmas and success flags identical.
* `make check` 216/216 (the new suite), golden check unchanged, 0 warnings. Step 1's `refraction_msp.cc`
  wasn't clang-formatted (a blank line left by the removed adapter); fixed here.
* Seen twice: `make -j` right after an `.am` change stops with "Makefile.in Error 9" once automake has
  rewritten `Makefile.in`; rerunning make goes on. Not reproduced on purpose (a `-j8` run after `touch`ing an
  `.am` worked). Automake 1.20 is new with the env update; left as a note.

### 2026-11-14: Phase 3 step 3, linear least squares

* `linear_least_squares(X, Y, &chisq)` and the weighted `linear_least_squares(X, W, Y, &chisq)` in
  `geocal_linear_algebra.h`, returning the coefficients. They do what GSL's `gsl_multifit_linear`/`wlinear` did:
  rows scaled by sqrt(W), columns scaled by powers of 2 to norms near 1, a (Jacobi) SVD with singular values below
  machine epsilon times the largest dropped, so a rank deficient system gives the minimum norm solution; chi
  squared is the (weighted) sum of squared residuals. New: an exception for mismatched sizes and negative
  weights. No caller used the covariance GSL returned, so there is none. Callers: `QuadraticGeometricModel`,
  `RsmLowOrderPolynomial`, `RsmRationalPolynomial`, `Rpc::generate_rpc` and `Rpc::fit` (its private
  `fit_no_blunder` takes a `blitz::Array` instead of a `GslVector`, and `geocal_rpc.h` no longer includes
  `geocal_gsl_matrix.h`). Tests: exact fit, chi squared of both forms, the effect of a weight, a rank deficient
  system, the error cases.
* Side by side: (1) a scratch program, GSL against the new code on 200 polynomial design matrices like the RPC
  and RSM fits (up to 35 distinct monomials, n up to 440, half weighted): coefficients within 1.4e-14 relative,
  chi squared within 8e-13; GSL also accepts fewer rows than columns, and a rank deficient system gives the same
  minimum norm solution (2, 1.5, 1.5) in both. (An earlier try with repeated design columns, condition number
  1e35, isn't a fair comparison: which numerically zero singular values fall under the threshold is noise.)
  (2) A program built against the installed GSL build and run again with the new `libgeocal` preloaded: `Rpc.fit`
  with and without blunder detection (the test's 245 points with noise and 2 gross errors) gives the same
  coefficients to 4e-14 relative and the **same blunders** (7 and 150 at threshold 0.8; 3, 7, 8, 150 at 1.0);
  `QuadraticGeometricModel` (linear and quadratic) within 1.3e-13 absolute; `Rpc::generate_rpc`'s individual
  coefficients move by up to 1.4e-7 (16% of a tiny coefficient: the 39 term rational fit's coefficients are
  strongly correlated), but its image coordinates over the footprint and height range agree to **3e-11 pixel**
  (363 points).
* **Golden archives: unchanged**, including `RsmRationalPolynomial`, whose fresh write is checked byte for byte.
  `make check` 216/216, python 2180 passed, 0 warnings.
* Found on the way: `geocal.pc`'s `Libs` has `-R${libdir}` (gcc rejects `-R`) and lacks `-lvicar_rtl` and
  `-lcarto`, so a downstream program linking through `pkg-config --libs geocal` fails. Looked at after step 6:
  the `-R` comes from the m4 macros (`HDF5_LIBS` has it too) and assumes a libtool consumer, and the missing
  libraries resolve with conda's `LDFLAGS` (`-rpath-link`). Not changed; an open item for the maintainer (see the
  plan's open items).

### 2026-11-14: Phase 3 step 4, 1-D roots

* Nothing to replace: `root`, `root_with_derivative` and `root_list` already use Boost's `toms748_solve` (an
  earlier change). Removed what was left of GSL there: the unused `GslFsolver` (Brent) class, its C adapter and
  the `gsl_roots.h` include. 216/216, 0 warnings.

### 2026-11-14: Phase 3 step 5, N-D roots

* `root(const VFunctor&, Initial, Residual)` and `root(const VFunctorWithDerivative&, ...)` (overloads of the
  1-D `root`) replace `gsl_root`, with Eigen's `HybridNonLinearSolver` (MINPACK `hybrd`/`hybrj`, the algorithm
  GSL's `hybrids`/`hybridsj` implement). **The stopping rule is GSL's**: the first point, after the starting
  guess, where the sum of |f| is below `Residual`. Eigen's `solveOneStep` runs several iterations per call and
  stops on step size, so the test is in the functor adapter (it records the point and returns -1, which stops
  the solver); `xtol` is 0. The callers ask for a coarse residual (0.1 pixel in `Rpc` and `Rsm`), so running
  Eigen to convergence instead would have moved their answers by up to that much. Exceptions from the
  function pass through; other failures (no progress, too many evaluations) throw `ConvergenceFailure` as
  before. Callers: `GlasGfmCamera` (finite differences), `Rsm::ground_coordinate_z`, `Rpc::ground_coordinate`.
  The SWIG declaration (it had a default residual of 1e-6, the C++ 1e-8) is now `root` with 1e-8.
* Side by side, the installed GSL build against the new `libgeocal` preloaded: `Rpc::ground_coordinate` and
  `Rsm::ground_coordinate_z` over 363 points (11 x 11 image points x 3 heights) **identical in every bit** (the
  two MINPACK ports take the same iterates and the residual stop picks the same point); `GlasGfmCamera`'s
  frame coordinates over 441 points within 6e-14. The existing tests (Rosenbrock with and without the
  Jacobian, the failure cases, the initial guess unchanged) pass, including the one that expects 1e-8 accuracy
  from a 1e-7 residual.
* Golden archives unchanged. `make check` 216/216, python 2180 passed, 0 warnings.

### 2026-11-14: Phase 3 step 6, GSL removed

* Removed: `geocal_gsl_fit.{h,cc,i}` (`gsl_fit`, `gsl_invert`) and `geocal_gsl_matrix.{h,cc}` (`GslMatrix`,
  `GslVector`), with their tests (the new `geocal_linear_algebra` tests cover what they checked); `gsl_check`
  and `no_gsl_abort` from `geocal_exception.h` (and the SWIG module's call of `no_gsl_abort` at import, and
  the python test of it). `geocal_gsl_root.*` is renamed `geocal_root.*` (suite `geocal_root`); ECOSTRESS's
  include changed on its `geocal_2.0` branch (`77f1cf1`, not pushed).
* Build: `AC_GSL(optional)`, only because the shared `ac_carto.m4` uses carto only if GSL was found (carto links
  GSL itself, through `CARTO_LIBS`); `libgeocal_la_LDFLAGS` and `geocal.pc` no longer have `GSL_LIBS`.
  `readelf -d libgeocal.so`: no GSL in `NEEDED`. No GSL include or call is left in `lib/` or `swig_rules/lib`.
* Release notes: "GSL removed; Eigen required" (API breaking changes), with the replacements.
* Results: `make check` 214/214 (two suites fewer), `ecostress_archive_check` passes (it compiles ECOSTRESS
  against `geocal_root.h`), golden check unchanged, python 2179 passed (one test fewer), ruff and mypy clean,
  0 warnings. API snapshot against the baseline: only the removed functions and modules, the new `root`
  overload, and five docstrings that gained a final period. Those come from regenerated wrappers: every
  wrapper was regenerated (`geocal_exception.i` is imported by all of them) with the env's SWIG 4.4.1 and
  doxygen; the wrappers are in their own commit.

### 2026-11-15: Phase 3 end of phase checks (frenchpeas)

* `check_all.sh --clean` over `build-pixi`, `build-gcc14`, `build-clang`, `build-werror`, and `build-noser`
  (`--cxx-only`): build, `make check`, warnings (no new ones), golden and `ecostress_archive_check` (9 ok) pass
  in every build, format and engine names too. Lint found one thing, in new code:
  `bugprone-implicit-widening-of-multiplication-result` on `maxfev` in `geocal_root.cc`; fixed (`73416e36`).
* `make install`, `make installcheck`: 2179 passed, 359 skipped, 14 xfailed, no failure.
* Sanitizer build (`build-asan`, `make -j12 check`): 214/214.
* Coverage: 89.0% C++ tests alone, 90.9% with Python, the same as the baseline
  (`phase3_baseline/coverage_summary_before.md`); 158 fewer lines (the GSL wrappers). `geocal_root.cc` 104 of
  109 lines run, `geocal_linear_algebra.cc` 56 of 58. The coverage build's Python run has one failure,
  `rsm_tiepoint_test` timing out at `-O0`; the baseline coverage run had it too (with 6 more).
* Cleanup: the baseline worktree `geocal-p3base` and its coverage build removed; the summary and API snapshot
  stay in `geocal-build/phase3_baseline`.
* Still to do: the plan review (the rifle run is done, see its entry below).

### 2026-11-15: `geocal.pc` and `-R` (maintainer: fix it in the shared m4)

* `-R<dir>` (libtool's flag; gcc and clang stop with "unrecognized command-line option '-R'") replaced by
  `-Wl,-rpath,<dir>` in the shared macros (`ac_carto`, `ac_hdfeos5`, `ac_msp`, `ac_mspi_shared`,
  `ac_search_lib`, `ac_spice`, `ac_vicar_rtl`), in `geocal.pc.in` and in `geocal.am`. `libgeocal.so`'s RPATH
  is the same as before (`readelf -d`).
* With `-R` gone, a link through `pkg-config` still failed with conda's linker: it looks for `libgeocal`'s
  `NEEDED` `libcarto.so.1` and `libvicar_rtl.so.1` under its sysroot, so it doesn't find them through the
  RPATH (native linkers do; conda's `LDFLAGS` have `-rpath-link` for this). `configure.ac` now puts their link
  flags in `geocal.pc` (`GEOCAL_PC_EXTRA_LIBS`: `VICAR_RTL_LIBS` and `CARTO_LIBS` without their `$(...)` make
  references, and with the `-R` the afids `carto.pc` and `vicar-rtl.pc` give converted).
* Checked: a small program (`Geodetic`, `invert`) built with only `pkg-config --cflags --libs geocal`, no conda
  `LDFLAGS`, links and runs with conda's g++ 16, the system g++ 16 and clang++ 22. With the old `geocal.pc`,
  g++ fails on `-R`.
* clang needed the `build-clang` shim for `blitz/llvm/bzconfig.h`. Fixed in our libblitz package instead
  (afids-conda-package `libblitz`, build 1002, staged there): `build.sh` runs configure a second time with
  clang++ and installs the llvm header. Building it on frenchpeas also showed that configure took Gentoo's
  system Boost (`/usr/include`, `/usr/lib64/libboost_serialization.so`) and turned on Blitz's serialization;
  `--with-boost=no --with-boost-serialization=no` now, and `blitz_test.cc` fails if it comes back. Built with
  rattler-build into a scratch directory: tests pass with gcc and clang; the gnu header is build 1001's apart
  from the date and host.
* The upstream push of `config/m4` and the copies to other repositories: plan §12.

### 2026-11-15: libblitz build 1002 in the envs

* The maintainer built libblitz 1002 into the afids channel. `env/linux`, `env/gcc14` and `env/newest` pin
  `*_1002`; the linux and gcc14 locks were re-solved from the old locks (`pixi install` without `--frozen`,
  then `make update-lock`): only the libblitz entry changed. `env/newest` has no lock.
* The `blitz/llvm/bzconfig.h` shim is gone: `build-clang` (`configure_clang.sh`, `shim/` deleted) and
  `script/run_clang_tidy.sh` (`make lint`), which now stops with a message if the header is missing. The
  skeleton's copy of `run_clang_tidy.sh` keeps its shim on purpose: the skeleton builds against conda-forge's
  libblitz (see afids-conda-package `libblitz/README.md`).

### 2026-11-15: Phase 3 rifle run (MSP, JPL data, MSPI-Shared)

* **Env:** rifle's `build-pixi` predated Eigen, so configure failed. `make update-env` (locked) fixed it. Both
  builds also need `liblzma-devel` to link against GDAL (`gdal-config --dep-libs` asks for `-llzma`), so it is now
  in `env/linux/pixi.toml` and `env/newest/pixi.toml`, and `env/linux/pixi.lock` has that one package more
  (`osx` not tested). *Corrected at the merge:* the commit changes `env/gcc14` too (its manifest and lock have
  `liblzma-devel`, and liblzma 5.8.3).
* **MSP build (`build-pixi`):** 0 warnings, `make check` 214/214, `ecostress_archive_check` PASS. Python
  (`--run-long`, installed): 11 failed at first, then none (below).
* **`test_rsm_indirect_cov_msp`:** MSP "Unable to calculate LE90". Bisected in a scratch build on the new env:
  passes at the Phase 3 parent and at step 2 (LU), fails at step 3 (least squares). Not a regression: the
  fitted RSM differs by about 1e-12 relative and the ground covariance MSP receives is the same to 9 digits. In this
  test LE90 is about 1e-7 m (almost no vertical error), a degenerate case where MSP's solver fails or not at
  different points and heights (it fails at (10, 10, 100) and works at (10, 10, 110)). CE90 is stable at 77.14.
  The test now checks CE90 only, from the first of a few heights that MSP can do.
* **ISIS tests (10 failures):** they hard code `.cub` files under `/home/smyth/Local/geocal-repo/python` that
  aren't there (large, development only). All 14 ISIS tests of `isis_to_igc_test.py`, `isis_igc_test.py` and
  `isis_support_test.py` are marked `manual` now (skip unless `--run-manual`). `pytest.SkipTest` doesn't exist
  in this pytest: `pytest.skip` in `isis_support_test.py` and `geocal_nitf_snip_test.py`.
* **MSPI-Shared (`~/Local/MSPI-Shared`, separate repo, edits not committed):** did not build or link on the new
  env. (1) Boost 1.92 has no `libboost_system`: removed from its `Makefile` (`Makefile.bak_p3`). (2) GEOS 3.15's
  `CascadedPolygonUnion` has a different constructor and no instance `Union()`: `cleanup_polygon` in
  `Support/src/simplify_polygon.cc` now builds a `GeometryCollection` and calls `Geometry::Union()` (same
  cascaded union; should work on older GEOS, but only compiled against 3.15). (3) `libtool.local` had gcc 15.2.0
  paths, now 16.2.0 (`libtool.local.bak_p3`). Its installed `.pc` is a make target that doesn't regenerate:
  delete it before `make install`.
* **MSPI-Shared build (`build-mspi-shared`):** `make check` 214/214. Python tests (needs `LD_PRELOAD` of its
  `libgeocal`, since it installs into its own prefix): 5 failed, 2284 passed, 246 skipped, 17 xfailed. The AirMSPI tests
  ran (`test_hanford_v005` 67 s). The 5 failures (`misc_test` run_tee x2, `job_database_check_and_run`,
  `pomm_generate_model` x2) are the preload: it is inherited by `/bin/sh` and `/opt/isis/bin/mroctx2isis`, which then
  load the env's libraries (a `libtinfo` message on stderr; `mroctx2isis` exit 1). The same 5 pass in `build-pixi`
  (18 passed, 2 skipped, no preload). **Decision (maintainer):** ISIS and MSPI-Shared are tested in separate
  environments; no need to combine them. CLAUDE.md and the release notes say so and say how to combine them
  later.
* **AirMSPI data (added later 2026-11-15):** `/bigdata/smyth/afids-data/airmspi/` now has all 9 views of the Hanford
  granule, ELLIPSOID and TERRAIN (V005, about 10 GB). New fixture `airmspi_test_data` (skips if the directory is
  missing). `test_hanford_v005` uses it (was `/home/smyth/Local/afids-test-data`). `test_airmspi_dem` uses the
  ELLIPSOID 286F, 000N and 286A views (was a glob of `/raid3/test_data`, with no ordering guarantee), no longer
  needs `/raid1`. **First real run of `airmspi_dem`**: it fails in its first step, `shelve_airmspi_igc`, on the
  known `AirMspiIgc` pickle bug (`self.title`, triage #59, Phase 6), so it is a non-strict xfail with that reason;
  nothing past that step has run. `test_air_mspi_igc` now uses the HDF5 nadir view (`000N`) instead of the old V001 HDF4 file in `/raid3/test_data` (the HDF4 files were regenerated as HDF5, so the HDF4 path isn't tested); it no longer checks the pickle round trip, which is #59.
* Not run: the rest of `airmspi_dem` (blocked by #59), the coverage build.
* Plan: the rifle run for Phase 3 is done. Next: the plan review (§0.9), then Phase 4.

### 2026-11-15: Phase 3 rifle run merged; plan review after Phase 3 (plan §0.9)

* **Merge:** `rifle` (`29284010`) into `develop_2_0` as `039259a7`. Two conflicts, both kept from each side:
  this log (the `geocal.pc` and libblitz entries, and the rifle run entry), and the machine table of
  `CLAUDE.md` (rifle's MSPI-Shared row, frenchpeas's ECOSTRESS row, since rifle has pulled the `geocal_2.0`
  branch).
* **Checked on frenchpeas after the merge:** `make update-env` for `build-pixi` and `build-gcc14`, then
  `pixi install --locked` in both (the merged locks match their manifests: libblitz 1002 from one side,
  `liblzma-devel` from the other). In `build-pixi`: `make -j 12 all` with 0 warnings, `make install`,
  `make -j 12 check` 214/214, `make -j 12 installcheck` 2179 passed, 359 skipped, 14 xfailed, no failure.
  The rifle commit changes only tests, env files and notes, so the other builds weren't rerun.
* **Plan review (§0.9):** stale status removed; Phase 4 rewritten from a measurement of the tree
  (`boost::array` 893 uses in 153 files of `lib/`, `boost::optional` 65 in 11) as a "Before starting" list
  and six steps. Found for Phase 4: the SWIG class for `array<AutoDerivative<double>, 3>` has no numpy
  equivalent (step 4, §10 question 18); `std::array` typemaps are missing for the `TiledFile` index arrays;
  the golden corpus lacks an empty `optional<int>`, a set `optional<double>` and `LocalRcParameter`;
  ECOSTRESS has two `boost::array` lines, not one. The rifle run's loose ends got owners (open items table,
  §12, §10 question 17, the backport list above).
* **Next:** Phase 4 "Before starting".

### 2026-11-15: Phase 4 (`std::optional`, `std::array`), before starting

* **Baseline** at `2176520c` (`geocal-build/phase4_baseline`, its `run.sh`): `make check` 214/214, golden
  check ok, python 2179 passed, 359 skipped, 14 xfailed, `api.txt` (API snapshot). `make lint` there found no
  files (the build's compile database was empty); `check_all.sh` builds its own. The `check_all.sh` baseline
  is the libblitz 1002 run of the same morning (`check_all_baseline.log`): no C++ changed between it and the
  baseline commit. Likewise coverage: the Phase 3 end of phase run (89.0% C++ tests alone, 90.9% with
  python) is on the same C++ (`coverage_summary_before.md`).
* **Both serializers write the same layout** (Boost 1.84 and 1.92): `boost/serialization/optional.hpp` has one
  `save_impl`/`load_impl` and class version 1 for `boost::optional` and `std::optional`; `std::array`
  (`array.hpp`) and `boost::array` (`boost_array.hpp`) both write the C array as `elems`.
* **Golden archives written with the `boost::` types** (`6e10dd94`): `RsmId_optional_empty`,
  `RsmRationalPolynomial_fit_error`, and the local rectangular coordinate classes, which had no entry at all
  (`LocalRcParameter`, with its `array<double, 3>` `cf_offset`; `LocalRcConverter`;
  `LocalRectangularCoordinate`; `LocalZDem`), built from fixed numbers so the bytes don't depend on the
  machine. The serialized `boost::array`/`boost::optional` members, checked against the corpus: every array
  type is in it (`double` 3 in the coordinates, `AutoDerivative` 3 in the look vectors and in
  `OrbitOffsetCorrection`'s `map<Time, array>`, `double`/`bool` 20 in `Rpc`), except `TiledFile`'s
  `array<ptrdiff_t, 2>`, which only `AirMspiL1b1File` serializes (its golden file is written on rifle).
  257 exported classes have 158 golden entries; the others with an array are abstract bases or need data,
  and their arrays are the types above.
* **ECOSTRESS:** the two `pos_off` lines.

### 2026-11-15: Phase 4 step 1, `boost::optional` → `std::optional`

* 11 files (`rsm_id`, `rsm_rational_polynomial`, `tre_support.h`, the RSM TRE readers, their tests and 2
  `.i`), by `sed` (no `.get()`, `boost::none` or `get_value_or` was used). Commits `1c6546f8` (wrappers
  `81369bfe`), and `2da2a5dc` (clang-format of `rsm_id.h`, missed in the first commit and found by
  `make format-check` later).
* `make check` 214/214 (golden read and rewrite of both `RsmId` and both `RsmRationalPolynomial` archives byte
  for byte; `make golden-update` changes no file but the three machine dependent fits, which are only
  read), 0 warnings. Python: `None` in and out as before (the same typemap macro); new
  `test_rsm_optional_members` (empty and set, through pickle, a wrong type is a `TypeError`).

### 2026-11-15: Phase 4 steps 2-4, `boost::array` → `std::array`

Done as one change (`21bb3ae3`, wrappers `59888b7d`), since the headers and the `.i` files have to agree. The
trial of step 4 on one `.i` file first wasn't needed: SWIG's `std_array.i` and the numpy typemaps didn't get
in each other's way, and the whole change built at the first try.

* **C++:** `sed` over 155 files of `lib/` (`boost::array` → `std::array`, `<boost/array.hpp>` → `<array>`),
  then clang-format (`std::array` is shorter, lines reflow). No `assign()` or `c_array()` was used. One new
  warning: `res.reserve(static_cast<int>(a.size()))` in `rpc_image_ground_connection.cc`, silent before
  because `boost::array::size()` is static and folded to a constant (fixed: no cast).
* **SWIG:**
  * `%python_attribute_boost_array` → `%python_attribute_std_array` (9 uses), and that macro for the members
    that were plain SWIG members (`LocalRcParameter.cf_offset`, `LocalRectangularCoordinate.position`,
    `AirMspiNavData` `velocity`, `ypr`, `ypr_rate`): they were `Array_double_3` objects into the C++ object,
    now numpy copies like the other array properties.
  * **`swig_rules` (shared with the skeleton's SWIG copy):** `%python_attribute_std_array` was an alias of
    the boost macro, whose setter threw `std::runtime_error` (a python `RuntimeError`) for a wrong length.
    It now returns `std::array` (numpy through the out typemap) and its setter, named `_v_NAME_set` rather
    than an overload (SWIG's overload dispatch would make a wrong length a `TypeError`), takes
    `const std::array&`, so the argument typemap raises `ValueError` and the property is left as it was.
    `to_std_array`'s message names both sizes ("Array has size 2, expected 3"). Plan §11.2 row.
  * `array<AutoDerivative<double>, 3>`: SWIG's `std_array.i`,
    `%template(ArrayAutoDerivativeDouble_3)` (was `BoostArrayAutoDerivativeDouble_3`; §10 question 18). It
    accepts a list or tuple of three `AutoDerivativeDouble`, raises `IndexError` past the end (#65 closed),
    and a returned one is a python tuple. So `look_vector` of the `...WithDerivative` look vectors is now a
    tuple (it was an `ArrayAutoDerivativeDouble_1` through the boost macro); one test helper used `.read(i)`.
  * `TiledFile`'s index arrays: numpy has no `std::ptrdiff_t` in `swig_rules`' converters, so `tiled_file.i`
    has its own typemaps (any sequence of integers in, through `PyNumber_Index`; a numpy `intp` array out),
    and declares the methods with `std::ptrdiff_t` instead of the member typedef `index` so they match.
    `size`/`tile_size` were opaque objects before (triage #73).
  * `std::array<double, 3>& OUTPUT` (in `ground_coordinate.i`): `SpiceHelper.state_vector` returns
    `(position, velocity)` (it filled two `Array_double_3` arguments), and the `double`
    `convert_position_and_velocity` overloads return the converted coordinate and velocity (they took a
    `shared_ptr&` and an array reference python couldn't make; #73). The `AutoDerivative` overloads still
    fill `ArrayAutoDerivativeDouble_3` arguments, as they did `BoostArrayAutoDerivativeDouble_3`.
  * `QuickBirdEphemeris.ephemeris`/`attitude` (`vector<std::array<double, 12/14>>`) stay opaque, as before
    (#73).
  * The AirMSPI `.i` change passes SWIG here; its module builds without MSPI-Shared, so it is also compiled
    and in the API snapshot. The MSPI-Shared C++ (`air_mspi_l1b1`, `air_mspi_orbit.cc`) is only compiled
    on rifle.
* **ECOSTRESS** `geocal_2.0` `1f54a6c` (not pushed): the two `pos_off` lines (step E3).
* Results: `make check` 214/214, 0 warnings, `ecostress_archive_check` 9 ok, golden archives read and rewrite
  byte for byte, `make golden-update` changes no file (but the three machine dependent fits). Python 2182
  passed, 359 skipped, 14 xfailed. New tests: wrong lengths (`ValueError`, or `TypeError` from an
  overloaded function), list/tuple/numpy arguments, the AD array class, `TiledFile` indices,
  `state_vector`, `convert_position_and_velocity`.

### 2026-11-15: Phase 4 step 5, the `boost::` side removed

* `geocal_serialize_support.h` no longer includes `boost/serialization/boost_array.hpp`. No `boost::array`,
  `boost::optional` or their headers are left in `lib/` (the `boost::` typemaps and the `boost::array` class
  declaration in `swig_rules/include/swig_boost_array.i` stay until Phase 6, as planned).
* The `Array_double_3/12/14/20` and `Array_bool_20` classes are no longer instantiated
  (`swig_boost_array.i`). Their tests and smoke table rows went; triage #60 (their pickle) closed with them.
  `RsmPolynomial.set_rpc_coeff` works with a list or numpy array (triage #75's `SystemError`; the strict xfail
  is a test now). Backport list: #75 on 1.28 needs its own look (the fix came from the typemaps).
* Commits `f569de39`, wrappers `a1cb34e4`. `make check` 214/214, python 2164 passed, 354 skipped, 13 xfailed
  (the removed classes' tests: 18 fewer passed, 5 fewer skipped, 1 fewer xfail).
* API snapshot against the baseline (class by class, docstrings aside): the six array classes removed,
  `ArrayAutoDerivativeDouble_3` added, the `_v_NAME_set` setters behind the array properties, the
  `LocalRcParameter`/`LocalRectangularCoordinate`/`AirMspiNavData` members that became properties, two
  docstrings that gained a period (regenerated wrappers, as in Phase 3). The `state_vector` and
  `convert_position_and_velocity` changes show only in their docstrings (SWIG functions have no signature).

### 2026-11-15: Phase 4 end of phase checks (frenchpeas)

* `check_all.sh --clean` over `build-pixi`, `build-gcc14`, `build-clang`, `build-werror`, then `build-noser`
  (`--cxx-only`): build, `make check`, warnings (no new ones), golden and `ecostress_archive_check` (9 ok)
  pass in every build; format and engine names pass. **Lint found new things**, because clang-tidy models
  `std::optional` and `std::array` and didn't model the Boost types:
  * `bugprone-unchecked-optional-access` in `RsmId::read_tre_string`: **a bug.** Only the first of the four
    timing fields, and the first of the three ground reference point fields, was checked before all of
    them were dereferenced, so a partly blank group was undefined behavior (with `boost::optional` too). A
    partly blank group is now an `Exception`; test in `rsm_id_test.cc`; release note; backport line. In the
    tests, `*opt` and `opt.value()` (both "unchecked" to the check; it doesn't see `BOOST_REQUIRE` as a
    guard) became `opt.value_or(-1)`, which fails the comparison when empty.
  * `modernize-loop-convert`: two index loops over `Rpc`'s fit flags in `rpc_image_ground_connection.cc`.
  Fixed in `fca3cec6`; clang-tidy over the five changed files is clean (run with a compile database made
  from the build log: `make lint` in an incremental maintainer mode build gets no files, since its
  `make -n -B` tries to remake `Makefile.in`; it works after `check_all.sh --clean`). `build-noser`'s lint
  step reports "no source files" for the same reason, as in Phase 3; lint runs in the first (gcc) build.
* After the fix, in `build-pixi`: `make format-check` ok, 0 warnings, `make check` 214/214, `make install`,
  `make installcheck` 2164 passed, 354 skipped, 13 xfailed, no failure.
* Sanitizer build (`build-asan`, `make -j12 check`): 214/214.
* Coverage (`make coverage`, on `fca3cec6`): 89.0% C++ tests alone, 90.9% with python, the same as the baseline
  (69 more lines, the new tests' and the TRE checks'). The coverage build's python run has its usual one
  failure, `rsm_tiepoint_test` timing out at `-O0` (Phase 3 too). Summaries in `geocal-build/phase4_baseline`.
* API snapshot: in the step 5 entry. Release notes: "`std::optional` and `std::array` instead of the Boost
  types", and the RSMIDA fix under "Other changes".

### 2026-11-15: Phase 4 rifle run (MSP, JPL data, MSPI-Shared, HDF4 test file)

* **Tree:** `a1cb34e43` (Phase 4 steps 1-5), ECOSTRESS `geocal_2.0` at `1f54a6c` (`boost::array` -> `std::array`).
  `pixi install --locked` in `build-pixi` (no env change needed beyond the lock).
* **`build-pixi` (MSP, JPL data):** `make all`, `make install`, `make check` 214/214 including
  `ecostress_archive_check`. Python (`--run-long`, installed): 2260 passed, 254 skipped, 17 xfailed, no failure.
* **`build-mspi-shared`:** `make all` (the only warnings are in MSPI-Shared's `hdf5_meta.h`, unused parameter),
  `make install`, `make check` 214/214. Python with `LD_PRELOAD`: 5 failed, 2271 passed, 239 skipped, 17 xfailed.
  The 5 are the known preload ones (`misc_test` run_tee x2, `job_database_check_and_run`, `pomm_generate_model`
  x2), which pass in `build-pixi`. MSPI-Shared itself needed no change (no `boost::array`/`optional`/geocal use).
* **HDF4 AirMSPI path now has a test:** `unit_test_data/airmspi_synth_hdf4.hdf` (60 KB, HDF-EOS 2 grid
  `555nm_band` with `I`, `I.mask`, `View_zenith`, `View_azimuth`, same layout as the HDF 5 `synthetic_hdf`,
  georeferenced (-120, 37) to (-119, 36)), made by `script/make_airmspi_synth_hdf4.c` (HDF-EOS2 C API from the pixi
  env). `test_synthetic_hdf4` in `air_mspi_igc_test.py` reads it through `AirMspiIgc` (skips if GDAL has no HDF4
  driver). Pickling is still #59.
* Not run: `--run-manual` (ISIS cubes), the rest of `airmspi_dem` (#59), coverage.
* Merged on frenchpeas as `0a9e1e5a`. The rifle tree was before `fca3cec6` (the lint fixes: `RsmId`'s TRE
  reader and tests, nothing MSP or AirMSPI specific), which was checked on frenchpeas only.
  `air_mspi_igc_test.py` on frenchpeas: 9 passed, 2 skipped (the HDF4 test runs here too: GDAL has the HDF4
  driver).

### 2026-11-15: plan review after Phase 4 (plan §0.10)

* Read the plan against the tree at `87e2ec2a`, the skeleton's S4 record and commit (`760c38d`) and the
  ECOSTRESS `geocal_2.0` branch (`1f54a6c`). Nothing in `lib/` changed; the plan did (§0.10 has the list).
* **Phase 5 was checked by trying things, not only by reading:**
  * `boost_to_std_ptr.py --dry-run lib bin swig_rules/lib`: 4,945 changes in 479 of 716 files, one line
    reported (`BOOST_SP_NOEXCEPT`, `serialize_shared_ptr.h` line 78). ECOSTRESS `lib`: 370 changes in 43 of
    63 files, nothing reported.
  * `make -n -W ../../geocal-repo/./lib/GeoCalCore/Support/geocal_time.h geocal-check` in `build-pixi` (a
    header marked as changed): 131 SWIG and doxygen command lines. So a maintainer mode build regenerates
    the wrappers as soon as Phase 5 touches the headers.
  * A scratch configure with `--enable-maintainer-mode --without-swig` (removed afterwards): `SWIG =
    /fake_so_fail -c++`, "Generate SWIG wrappers: yes", and the same dry run has 2,231 `/fake_so_fail`
    lines, so that make would stop. With `HAVE_SWIG` switched to false in its `config.status`: no SWIG
    line, dry run exit 0. The same dry run in `build-werror` (not maintainer mode): no SWIG line.
  * `coverage.sh --cpp-only` runs `make all` and `make install` (read, not run).
* Phase 5 in the plan is rewritten from this ("the window", "Before starting", 8 steps, end checks). New
  before the conversion: a `configure.ac` fix so `--without-swig` gives `HAVE_SWIG` false, `coverage.sh
  --cpp-only` without `make all`, the script copied into `script/`, a per test python baseline as the Phase
  6 target, a tag on the last SWIG commit (maintainer), backport batch 3 (recommended; maintainer).
* Also fixed in the plan: `ecostress_archive_check` is "9 ok" (the plan said 8 in six places), step E3 is
  done, §2 and §3 said `optional` and `array` were still to do.

### 2026-11-15: `--without-swig` turns the wrapper rules off (Phase 5, before starting)

* Maintainer's decisions on the plan review: tag the last SWIG commit (`swig-final`), backport batch 3
  before Phase 5, keep maintainer mode and fix `configure.ac`.
* `configure.ac`: after `AX_PKG_SWIG`, `--without-swig` sets `have_swig=no` (the macro, called with no
  version, takes the fake `SWIG` as found). `configure` regenerated by the maintainer mode build (7 lines;
  the first make stopped at "Makefile.in Error 1" once, the known automake 1.20 thing, and went on when
  rerun).
* Checked: a scratch configure `--enable-maintainer-mode --without-swig` now reports "Generate SWIG
  wrappers: no", `HAVE_SWIG` false, and `make -n -W <geocal_time.h> geocal-check` has no SWIG or
  `/fake_so_fail` line and exits 0 (27 compile lines for the header). `build-pixi` (no option) is
  unchanged: `HAVE_SWIG` true, `geocal_test_all` builds.

### 2026-11-16: Phase 5, before starting (baseline, `swig-final`)

* Phase 5 handed over from the session that did the plan review, the `configure.ac` fix and backport batch 3
  (all committed by `fc31da55`).
* **Baseline on `fc31da55`** (the last SWIG tree; the commit after it, tagged `swig-final`, changes only
  `script/` and notes), in `geocal-build/phase5_baseline` (`run.sh`, its logs, `commit.txt`). It is also the
  Phase 6 target:
  * `check_all.sh --clean` over `build-pixi`, `build-gcc14`, `build-clang`, `build-werror`: build, `make
    check`, warnings (no new ones), golden, `ecostress_archive_check` 9 ok, 0 failed, 0 skipped in each;
    format, engine names and lint ok. `build-noser` (`--cxx-only`): all ok but lint, which reports "no source
    files" there, as in Phases 3 and 4 (lint runs in the gcc build).
  * `build-pixi`: `make install`, `make golden-check` ok; `make installcheck` and pytest 2165 passed, 354
    skipped, 13 xfailed. **Per test results in `pytest.xml`** (junit) and `pytest.log` (`-rA`). API snapshot
    `api.txt`.
  * Coverage: 89.0% C++ tests alone (32,398 of 36,393 lines), 90.9% with python
    (`coverage_summary.md`). The python run has its usual `rsm_tiepoint_test` timeout at `-O0`.
* `coverage.sh --cpp-only` builds only `geocal_test_all` (no `make all`, no install). Checked with `make
  coverage COVERAGE_FLAGS=--cpp-only`: the same 89.0% (32,398 lines), and `make.log` not rewritten.
* `script/boost_to_std_ptr.py` copied from the skeleton (`56d00cf`), with geocal's ruff fixes (§11 row).
  Dry run: 4,945 changes in 479 of 716 files, as in the plan.
* `CLAUDE.md`: a section on the Phase 5–6 window.

### 2026-11-16: Phase 5 steps 1–4 (the conversion, the pointers, the archives)

* **Before step 1:** `build-pixi`, `build-gcc14`, `build-newest` and `build-clang` reconfigured with their own
  arguments plus `--without-swig` (rerun from `config.status`'s `ac_cs_config`). Each says "Generate SWIG
  wrappers: no", and `make -n -W <geocal_time.h> geocal-check` has no SWIG line and no `_wrap.cc` (60 compile
  lines). `build-werror`, `build-noser`, `build-asan` and the coverage build aren't maintainer mode.
* **Step 1** (`6b335646`): the script, 4,945 changes in 479 files. By hand: `BOOST_SP_NOEXCEPT` → `noexcept`
  and `<memory>` in `serialize_shared_ptr.h`, and `<vector>` in `rsm_rational_polynomial.h` (the only file
  that needed an include; Boost's header used to bring it). `make format` (rewraps only in the 479 files).
  Build: no error, no warning. `geocal-check` 213/213 (the baseline's 214 less `ecostress_archive_check`,
  which runs separately), `golden-check`, `make picmtch5`, `format-check` ok.
* **Step 5, done with step 1** (ECOSTRESS `geocal_2.0` `4ebd7c1`, not pushed): the script over its `lib`, 370
  changes in 43 files, nothing reported, not reformatted. `ecostress_archive_check` 9 ok, 0 failed, 0
  skipped.
* **Step 2** (`d87e8a66`): `to_ptr` and `const_pointer` use the aliasing constructor from a
  `shared_ptr<void>`. The new test `observer/shared_from_this_owner` (the skeleton's, with a stack object
  passed to `to_ptr` and `const_pointer` too) failed before the change: on an object no `shared_ptr` owns,
  they set its `weak_this`. `argus_orbit.cc`: the six `shared_ptr(p, null_deleter())` are `const_pointer`,
  and its own `null_deleter` struct is gone. `serialize_shared_ptr.h`: comment on the unchanged archive format
  (`our_shared_ptr::reset` already used an empty-owner aliasing pointer, Phase 2's gcc 16 fix). Its own
  `boost::serialization::null_deleter` is now unused; left, as in the skeleton.
* **Step 3** (`d9253f03`): the 7 `const_pointer` callers only read (each wraps the pointer in a local
  `SubRasterImage`, `RasterAveraged` or `ImageMaskAveraged` read through const references:
  `interest_point_detect`, `match_mask`, `set_ref_img`, which copies). The callees can't take
  `shared_ptr<const T>` (those classes can also write), so the function's comment says so.
* **Step 4** (no change): `golden-check` passes (all archives load, and are rewritten byte for byte,
  `rewrite_identical`). `GEOCAL_GOLDEN_UPDATE=1 make ecostress-archive-check`: 9 ok, no file changed.
  **`make golden-update` is not a no-op, and the plan was wrong to expect it:** it rewrites the three
  `fresh_write_machine_dependent` archives (`RsmLowOrderPolynomial`, `RsmMultiSection`, `RsmRpPlusGrid`,
  least squares fits) from fresh objects, which differ at about 1e-9 from the files written on 2026-11-10.
  The pre-conversion `geocal_test_all` (`build-werror`, built from `fc31da55` by the baseline) writes the
  same bytes as the converted one for all three, with or without one BLAS thread. So the difference is the
  environment since 2026-11-10, not Phase 5. The files were left as they are; the other 156 come out the
  same.

### 2026-11-16: Phase 5 steps 6–8 (`make_shared`, release notes)

* **Step 6** (`ed73b786`): `modernize-make-shared` alone over the 435 files, `--export-fixes` per file, merged
  with `clang-apply-replacements` (headers edited once): 371 sites in 126 files, 213 in tests. The plan's
  "about 850" counted every `p(new X(...))`; the check only takes those whose pointer type is `X` itself.
  The check inserts `#include <memory>` with a blank line before or after; those blank lines were removed
  (and two it left inside an argument list). Then the full lint (`make lint`'s flags) found one more thing
  the conversion uncovered: `readability-redundant-smartptr-get` in `GdalDataset::is_closed`, fixed. After
  that clang-tidy is clean on all 435 files.
* **How to lint in the window:** `make lint` gets no files in a maintainer mode build (its `make -n -B`
  tries to remake `Makefile.in`), and running it overwrites `compile_commands.json`. What works: in
  `build-pixi`, `MAKEFLAGS="-o $S/Makefile.in -o Makefile -o config.status -o $S/configure -o $S/aclocal.m4
  -o config.h -o stamp-h1" python $S/script/make_compile_commands.py --clangd libgeocal.la geocal_test_all
  _swig_wrap.la` (`S` the source directory as the build sees it, `../../geocal-repo`), the `lint_files.txt`
  line of the `lint` rule, then `xargs -P 12 -n 1 sh $S/script/run_clang_tidy.sh --quiet
  --warnings-as-errors='*' --config-file=$S/.clang-tidy < lint_files.txt`. Don't lint from `build-werror`:
  under `-Werror` clang turns gcc's `-Wlogical-op` etc. and Boost.Test's `__COUNTER__` into errors.
* **Step 7** (observer lists as `std::vector`): skipped. Optional in the plan, and only tidiness.
* **Step 8:** `RELEASE_NOTES_2.0.md`: "`std::shared_ptr` instead of `boost::shared_ptr`" (the script, the
  includes, `to_ptr`/`const_pointer`, archives unchanged), and under build notes the `--without-swig` fix
  (the handoff noted it had no line). `CLAUDE.md`: `to_ptr`/`const_pointer`.

### 2026-11-16: Phase 5 rifle run (C++ only)

* Source at `a5d153b56` (Phase 5 end), ECOSTRESS `geocal_2.0` at `4ebd7c1`; both were already on rifle, so no pull.
  `LD_LIBRARY_PATH` unset (memory: rifle-ld-library-path).
* Both builds reconfigured with `--without-swig` ("Generate SWIG wrappers: no"); the source tree stayed clean
  (no wrapper regenerated).
* `build-pixi` (MSP, JPL data): `make geocal-check` 213/213 suites pass; `make golden-check` ok;
  `make ecostress-archive-check` 9 ok, 0 failed, 0 skipped; `make picmtch5` builds;
  `make lib/Msp/_msp_wrap_la-msp.lo` (msp.cc by hand) compiles.
* `build-mspi-shared` (MSP + MSPI-Shared): `make geocal-check` 213/213, `golden-check` ok,
  `ecostress-archive-check` 9 ok, 0 failed, 0 skipped. MSPI-Shared needed no change.
* No source changes were needed on rifle. Not run, by design: pytest, `make install`, ISIS (Phase 6).
* Left: the plan review after Phase 5 (§0.11) and §11's rows.

### 2026-11-16: Phase 5 end of phase checks (frenchpeas)

Run at `ccbfa174` (ECOSTRESS `4ebd7c1`); logs in `geocal-build/phase5_baseline/end*`.

* `check_all.sh --clean --cxx-only` over `build-pixi`, `build-gcc14`, `build-clang`, `build-werror`,
  `build-noser`: build, check, warnings (no new finding; 2 of the baseline's clang findings gone), golden and
  ECOSTRESS (9 ok, 0 failed, 0 skipped; `build-noser` has nothing to check) all ok; format and engine names ok.
  Lint failed with "no source files", as at the baseline: see the next item.
* **`make lint` in a maintainer mode build** found no file, because make runs the rules that remake the
  Makefile even under `-n`, and with `-B` that reran aclocal and automake, which failed. Fixed in
  `script/make_compile_commands.py` with `-o Makefile` (`a5d153b5`, §11 row). `make lint` in `build-pixi`:
  no findings in 435 files, source tree untouched. The workaround under step 6 above isn't needed any more.
* Sanitizer build (`build-asan`): `geocal-check`, `golden-check`, `ecostress-archive-check` pass.
  `make picmtch5` builds.
* **Coverage** (`--cpp-only`): the C++ tests pass, but gcovr stopped at the merge ("Got function ... on
  multiple lines"): with `--cpp-only` the SWIG wrapper objects (`bindings/`) and `bin/picmtch5` aren't
  rebuilt, so their `.gcno` files are from the headers before the conversion. `script/coverage.sh` now leaves
  `bin/` and `bindings/` out of the C++ test run's gcovr search with `--cpp-only` (the C++ tests run
  neither). Result: **90.4%** (32,367 of 35,807 lines), against the baseline's 89.0% (32,398 of 36,393). The
  covered lines are the same within 31 in every area (step 6 joined `new X(...)` calls onto fewer lines);
  the total dropped 586 lines of header code compiled only into the wrappers, which no C++ test runs. So
  not below the baseline; a later `--cpp-only` number is to be compared with this one, not with 89.0%. The
  "C++ + Python" column of that run is stale (the Python part is from the last full run) and means nothing.
* Not run, as planned for the window: `make installcheck`, pytest, the API snapshot.

### 2026-11-16: plan review after Phase 5 (plan §0.11)

* Read the plan against the tree at `ee8cc081`, the Phase 5 log entries and baseline
  (`geocal-build/phase5_baseline`), the skeleton at `e82e739` and ECOSTRESS `geocal_2.0` `4ebd7c1`. Nothing
  in the source changed; the plan did (§0.11 has the list).
* **Phase 6 was checked by trying things:**
  * The skeleton's `i_to_nanobind.py` over the 227 `.i` files of `lib/`, output to a scratch directory
    (`--namespace GeoCal`, every directory of `lib` as `--header-dir`): it stops with a traceback. Reading
    file by file, 5 fail (`orbit_array.i`, `hdf_orbit.i`: two-parameter class templates; `geocal_common.i`,
    `geocal_shared_ptr.i`: `%define`; `observer.i`: a forward declaration of a template). With those left
    out, missing template instances dropped and the lost director (`ImageGroundConnection`) taken off the
    director serialization list: 226 files, 9,360 lines, 310 `nb::class_` of 326 `%geocal_shared_ptr`, 604
    `HAND CONVERT` in 214 files, `look_vector` not written, 35 `boost::shared_ptr` in the output. The run
    takes under a second, so it is cheap to repeat as the converter is fixed.
  * Counts from the `.i` files (plan, Phase 6 "Measured"): 970 `%python_attribute*`, 244
    `%pickle_serialization*`, 9 directors, 53 `%template`, 49 enums, 35 `%rename`, 35 `%typemap` in 8 files,
    26 `%extend`, 27 `%pythoncode`, 196 `OUTPUT`, 32 null pointer defaults.
  * geocal's `swig_rules/lib` against the skeleton's `cxx_python_rules/lib`, with the names mapped and both
    run through clang-format: `serialize_function.cc` 817 differing lines, `.h` 113,
    `serialize_shared_ptr.h` 58, the weak pointer files 2 and 4. The skeleton has the renamed functions and
    the archive base directory; geocal has the temporary file and rename, the read errors with the file name
    and the gcc 16 `reset`, none of which is in the skeleton (its last code commit is 2026-11-09).
  * The baseline's `pytest.xml`: 2,165 passed, 354 skipped, 13 xfailed; 1,534 of the passes are in the
    `swig_*_test.py` files (1,268 in `swig_smoke_test.py`, 108 in `swig_containers_test.py`). Skips that
    only rifle can run: MSP 32, ISIS 21, MSPI-Shared 16, plus the JPL data ones.
  * `git diff swig-final..HEAD -- python` and `87e2ec2a..swig-final -- python lib bin swig_rules bindings`
    are both empty, so the package installed on rifle (Phase 4 end) is the SWIG reference there.
  * Envs: geocal's manifests have no `nanobind` or `mdspan`. The skeleton pins `mdspan
    ==0.6.1.dev20260223`, has nanobind 3.1.0 in its locks (python 3.13.15/16, Boost 1.84 and 1.90), and
    `gc_shared_ptr.h` asserts nanobind 3.1.
* Phase 6 in the plan now has "Measured", "The window", "Before starting" (8 items), 10 steps and "End of
  phase"; the earlier design text is kept under them. New work it names: rifle's per test SWIG baseline and
  a names-level API snapshot before any env change, a kept build of `swig-final`, converter fixes and
  geocal's rules library fixes in the skeleton first, `script/compare_pytest.py`, the MSP module as a second
  extension module, `rpc_example.pkl`, the python tests in the sanitizer build.
* Also fixed in the plan: step E5 (two ECOSTRESS files define `SWIG_MAPPER_NAMESPACE`), the triage rows of
  Phase 6, the python version of the envs, the callers of the renamed serialization functions. §11 has one
  row for framework and four for the skeleton; §12 has two reminders (rifle's env update, the skeleton's
  commits).

### 2026-11-16: Phase 6 "Before starting" item 1, frenchpeas

* `script/api_snapshot.py --names`: names only, one line each (class with bases; every member, own and
  inherited, as method, static method, class method, property ro/rw or attribute; module functions;
  constants with their type). Left out: class modules, signatures, docstrings, private names, the dunders
  `object` has unless overridden (`__eq__`, `__str__`, `__reduce__`, ...), python's class bookkeeping
  (`__firstlineno__`, `__static_attributes__`, ...), SWIG's own names and its flat `Class_method` copies.
* Written from the installed package (the `swig-final` install, `geocal_swig` imports):
  `geocal-build/phase5_baseline/api_names.txt`, 12,099 lines (504 classes, 7,455 methods, 3,296 properties,
  168 static and 49 class methods, 119 functions, 24 constants); the same on a second run. The per test
  pytest result for frenchpeas is the Phase 5 baseline's `pytest.xml`.

### 2026-11-16: Phase 6 "Before starting" item 1, rifle

Run at `b60e7df9` (python/ and the library unchanged since `swig-final`), against the installed SWIG package
(`import geocal_swig` works). Files in `geocal-build/phase5_baseline` on rifle, `LD_LIBRARY_PATH` unset:

* `build-pixi`: `rifle_pytest.xml` and `.log` (`pytest -n 10 -rA`): 2247 passed, 269 skipped, 16 xfailed, no
  failure. The 7 `manual` skips are not the ISIS tests (see below).
* `build-mspi-shared` (its `LD_PRELOAD`): `rifle_mspi_shared_pytest.xml` and `.log`: 2259 passed, 254 skipped,
  16 xfailed, 3 failed (`misc_test.py::test_run_tee_file_and_multiline`, `::test_run_tee_failure`,
  `job_database_check_and_run_test.py`). All three are the known `LD_PRELOAD` libtinfo message on stderr from
  `/bin/sh` children (CLAUDE.md, "Two test environments"), not regressions.
* `script/api_snapshot.py --names`: `api_names_rifle_pixi.txt` (12,099 lines, same on a second run),
  `api_names_rifle_mspi_shared.txt` (12,099 lines, identical to the first: the AirMSPI classes are in both) and
  `api_names_rifle_msp_swig.txt` (899 lines, the `msp_swig` module, which `geocal` does not import).
* **Not done:** the `--run-manual` run for the ISIS tests. The cubes (`ctx.cub`, `hirise.cub`, `hrsc.cub`,
  `lnac.cub`, ... in `/home/smyth/Local/geocal-repo/python`) and the `/raid28` Moon PDS images are not on rifle
  now.
* Item 2 done: git worktree of `swig-final` at `geocal-build/swig-final-src`, built in
  `geocal-build/build-swig-final` (`--without-documentation --with-msp`, not maintainer mode, prefix `inst/`),
  `make all` and `make install` clean. Use it with `PYTHONPATH=$PWD/inst/lib/python3.14/site-packages
  LD_PRELOAD=$PWD/inst/lib/libgeocal.so.0` inside `pixi run` in `build-pixi`, `LD_LIBRARY_PATH` unset. Checked:
  `--names` snapshots of `geocal` and `msp_swig` are identical to the installed package's, and
  `swig_smoke_test.py` gives 1304 passed, 196 skipped (run from the install dir, so it imports that package).

### 2026-11-16: Phase 6 "Before starting" 3, in the skeleton

Skeleton `modernize`, commits `cc41fb7`, `70d612f`, `a8b7ebe`, `11b4d01`, `0df7688` (not pushed). Each part
was checked with the skeleton's `check_all.sh` (build, check, golden, format, lint, samples, engine names).

* **geocal's fixes to the files Phase 6 copies** (`cc41fb7`): the archive write through a temporary file and
  a rename, read errors that name the file (its two tests fail on the old code, pass on the new), the gcc 16
  `our_shared_ptr::reset` (the director hook only reads `get()`), `*_SPLIT_INSTANTIATE`,
  `boost_to_std_ptr.py`, `make_compile_commands.py -o Makefile`. The skeleton's `serialize_function.cc` has
  its own design since 2026-11-09 (`OutputFile`/`InputFile`, the archive base directory), so this was a
  port, not a copy.
* **The converter** (`70d612f`, `11b4d01`): over geocal's 227 `.i` files, no error (5 failed before), 341
  `nb::class_`, 77 `HAND CONVERT` in 34 files (604 in 214 before): `%pythoncode` 35, `%extend` 29, the bytes
  and `std::ptrdiff_t` array typemaps 7, three `%template`s of library types (`blitz::Array`, `std::array`,
  `boost::math::quaternion` of `AutoDerivative`) and `abs<double>`, msp's `%exception`, the 2-D C array
  member `cf_to_rc`. What it learned, each with a test (`python/tests/unit/i_to_nanobind_test.py`, 18
  tests): templates with several and non-type parameters, explicit specializations (the `%define` of
  `ArrayAd`), `%define` expansion (except the macros it handles itself), `#if`/`#ifdef` as SWIG decides them
  for python, `%pythoncode %{ %}` (was taken for an include block), enums (`nb::enum_`, values also class
  attributes; anonymous ones int constants; bound before the constructor whose default uses one),
  `%rename` in all four forms, operators (`nb::is_operator()` for binary ones; in-place ones return the
  object), public data members (`def_rw`/`def_ro(_static)`, e.g. `ImageCoordinate.line`),
  `%feature("notabstract")`, `%copyctor`, `.none()` for a null pointer default, `boost::shared_ptr` in
  defaults, import cycles. Left out with a note: OUTPUT typemaps, out typemaps for `GenericObject`,
  `%feature("autodoc")`, `#define`s for SWIG. New in `cxx_python_rules_nb.h`:
  `CXX_PYTHON_RULES_NB_OVERRIDE_REFS` and `_PURE_REFS` (46 overrides in geocal take a reference to a bound
  class among other arguments; `NB_OVERRIDE` would pass a copy), tested with `DirectorExample::combine` and a
  new `DirectorPureExample`. Seen but not the converter's to decide: `ImageGroundConnectionFailed` comes out
  as a class with `Exception` as its nanobind base (geocal's exceptions are registered, not bound); the
  compile in Phase 6 step 3 will find such things.
* **The shim** (`a8b7ebe`): a SWIG pickle names `<package>_swig.<module>._new_from_serialization` (also
  `_dir`, `_new_from_init` with the class, `_new_vector`); jsonpickle imports that name itself, without an
  `Unpickler`, so a `find_class` override wouldn't reach the `.json` shelves. Instead a stub package
  (`python/skeleton_swig`) calls `install_swig_names` (`_nanobind_support.py`), a meta path finder that
  resolves `skeleton_swig.<anything>.<name>` onto `skeleton_cxx`. The SWIG-era files
  (`unit_test_data/golden/swig_era`: `.json`, `.db`, `.pkl`) were written in that form by a script, with
  the golden `.bin` archives (written by the SWIG-era code) as the data, not by a build of `277b657`: its
  `swig_pickle.i` and geocal's golden SWIG shelves show the form. They load through `read_shelve`, plain
  `pickle.load`, and in a fresh process. For geocal: a `geocal_swig` stub package, installed with
  `geocal`, also covers `rpc_example.pkl` ("Before starting" 7).
* **Samples** (`11b4d01`): `binding_patterns_sample.h` (`OperatorEnumSample`: named and anonymous enums,
  `push_back` as `append`, `==`, `<`, `+=`, unary `-`, `()`; `PairSample<A, B>` twice), with python tests.
  clang-tidy's `performance-enum-size` asked for `std::uint8_t` enums.
* **The skeleton in geocal's env**: a copy of `build-pixi`'s `pixi.toml` and lock plus `nanobind 3.1.*`
  and `mdspan ==0.6.1.dev20260223` (`cxx-python-skeleton-build/build-geocal-env`, `run.sh`). The lock
  only gained those two (and the pip packages `mkinit`, `ubelt`): item 4's env change touches nothing else.
  python 3.14.7, gcc 16.2, Boost 1.92, nanobind 3.1.0: 0 warnings, C++ tests, golden, and 278 python tests
  passed in the build tree and installed. It needed `AFIDSTOP` unset (geocal's env activates AFIDS, which
  the skeleton's `complain_if_afids` refuses; the env's `sort` is the system one) and `filelock` (the
  skeleton's test fixture).
* Also found: running `pixi run make` for the skeleton from this session's shell (geocal's env active)
  re-ran its maintainer mode configure with geocal's flags; fixed with `config.status --recheck` in a clean
  env and `make clean`. Use `env -i` for other repositories' builds.

## 2026-11-16: Phase 6 "Before starting" 4, the env (frenchpeas)

* `nanobind = "3.1.*"` and `mdspan = "==0.6.1.dev20260223"` in `env/linux`, `env/gcc14`, `env/newest` and
  `env/osx` (manifest only; its lock wasn't redone here). The `linux` and `gcc14` locks were redone with
  `pixi lock` in a scratch copy: each only adds `nanobind 3.1.0 pyh5ded981_0` and
  `mdspan 0.6.1.dev20260223 h171cf75_1`.
* `GEOCAL_PYTHON_MINIMUM` (`config/m4_local/geocal_checks.m4`, after `AFIDS_PYTHON`), from the skeleton's
  `SKELETON_PYTHON_MINIMUM`. Broken on purpose once: a fake python failing the version test stops configure
  with "python 3.13 or later is required". Release notes: "Python 3.13 required".
* frenchpeas' `build-pixi`: `make -C env update-env` (from a clean shell). The installed SWIG `geocal_swig`
  and the editable `geocal` are still importable: pixi only added the two packages, so gotcha 9 didn't
  happen. `make geocal-check`: 213 of 213 suites pass; configure reports python 3.14.7 is at least 3.13.
* rifle: `make update-env` after its pull, once the ISIS `--run-manual` run of item 1 is done.

## 2026-11-16: Phase 6 "Before starting" 5, 6 and 7

* **5**: `script/compare_pytest.py BASELINE.xml NEW.xml... [--expected FILE] [--strict] [-v]`. Outcomes per
  test id (`CLASSNAME::NAME`, a leading `tests.` dropped): passed, failed, error, skipped, xfailed, missing.
  A change the expected file (`PATTERN | OUTCOMES | REASON`) doesn't list is bad if the test now fails,
  errors or is missing, or a pass became a skip or xfail; changes to passed are listed, not bad. Prints
  "Baseline passes that pass now: N of 2165". Tried on the baseline against itself (2165 of 2165, exit 0)
  and against an edited copy with one change of each kind (each in the right list; exit 1; an expected
  entry used; a stale entry listed, an error with `--strict`; a malformed entry refused).
  `script/phase6_pytest_expected.txt` has the format and no entries yet.
* **6**: `claude_notes/phase6_intended_changes.md`: the skeleton's Python API changes (adapted: package
  `geocal_cxx`, and SWIG pickles still load through the stub package), the triage's Phase 6 rows with
  their baseline tests, and the tests that test SWIG itself (`swig_containers_test`'s iostream, `cdata` and
  vector tests; `has_constructor`, `wrapped_classes`).
* **7**: `rpc_example.pkl` stays: the stub `geocal_swig` package (item 3) loads it.

## 2026-11-16: Phase 6 steps 1 and 2 (frenchpeas)

* **Step 1** (`2fc39f29` the copy, untouched, from skeleton `fe36707`; `880af739`; `00b92b11`):
  `cxx_python_rules/` copied (not a subtree: the skeleton's is its renamed `swig_rules` subtree);
  `libgeocal` compiles `cxx_python_rules/lib`, `swig_rules/lib` removed; `CXX_PYTHON_RULES_*` macros;
  the renamed in-memory functions; a temporary `DirChange` in geocal's copy of the read functions (marked
  GEOCAL ONLY; about 20 classes open files named in archives, still to move to `resolve_archive_path`);
  `GenericObject : std::enable_shared_from_this<GenericObject>`; `printable.h`, `generic_object_map`,
  `blitz_array_serialize_support` from the current samples (`geocal_serialize_support.h` was already
  ahead). What the base class change brought out:
  * `-Wvirtual-move-assign` on `RsmAdjustableParameter`: `WithParameter`, a virtual base, is now copy-only
    like `GenericObject`.
  * The sample's compile-time check of Blitz element types caught `RsmMultiSection`'s own
    `blitz::Array<std::shared_ptr<RsmBase>, 2>`: it registers its type.
  * build-gcc14 (Boost 1.84): `std` is now an associated namespace of every `GenericObject` class, and
    `boost::math::quaternion<AutoDerivative<double>>`'s unqualified `swap` was ambiguous: `GeoCal::swap`
    for `AutoDerivative`.
  * clang-tidy `bugprone-copy-constructor-init` in nine copy constructors that didn't copy their bases.
  * The skeleton's copy had dropped "for reading" from the open error (fixed there too, `d02d4fc`), and
    its `serialize_shared_ptr.h` lacked geocal's lint changes (`bb389fe`).
  * ECOSTRESS `eb9f34b`: two dead `SWIG_MAPPER_NAMESPACE` defines.
  `check_all.sh --clean --cxx-only` over build-pixi, gcc14, clang, werror, noser (`phase6/step1_check_all*.log`):
  all ok after the fixes; golden byte for byte; ECOSTRESS 9 ok; format ok; lint no findings in 436 files.
* **Step 2** (`e98e5687` the converter's output for three files, untouched; `2c009b9d`): `ac_nanobind.m4`,
  `--without-python-bindings`, `nanobind.am` plus `lib/geocal_nb.am`, `make nb-pkg`, the module with
  `GenericObject`, the exceptions and the serialization functions. No warnings with geocal's flags, 7,246
  docstrings, lint clean (441 files, the binding files included). From the build tree: import, exceptions
  (`TypeError` for `GeoCal::TypeError`), golden archives read and written again (identical XML).
* Converter dry run over all 225 files (scratch): no error, 75 `HAND CONVERT` in 33 files (34 `%pythoncode`,
  29 `%extend`, 6 `%typemap`, 4 `%template`).

## 2026-11-16: Phase 6 step 3, the bindings generated and compiling (frenchpeas)

* The converter's output for the 222 `.i` files, untouched, beside each `.i` (`bc4730b4`), then wired into
  the `.am` files (each `NB_SRC` line beside its wrapper's line; GDAL and HDF5 ones conditional, and their
  init calls under `HAVE_GDAL`/`HAVE_HDF5`); `gdal_multi_file` and `rpc_image` dropped (C++ not built).
* **Converter fixes** found by compiling (skeleton `b2d76f2`, `a52a3d2`, `d604ad0`, each with a test that
  fails on the previous converter): overloads only the header has (also through base classes), parameter
  names on the next line, `UNUSED(name)`, python booleans as defaults, `const T&` setter types,
  `print_to_string` not in trampolines, typedefs only the `.i` has, zero-argument constructors first (also
  all-defaulted ones), scalar defaults that are enum names cast to the parameter type, init order by
  nanobind base. Compile errors went 58 → 23 → 18 files before hand work.
* **Rules library** (skeleton `f3012d9`, `ee014b7`, with samples and tests): arrays of objects numpy can't
  hold (`AutoDerivative`) as tuples out and sequences in (`std::array`, `blitz::Array` any rank);
  `std::complex` as a numpy number and scalar; `printable_via<Base>` for two `Printable` bases.
* **Hand work** (`ba6cd494`; summary in the commit): signatures the `.i` gave differently from the header,
  templates (`static_cast`, lambdas calling templates), both quaternion classes by hand (with
  `__truediv__`, triage #69), the C array matrix functions returning numpy (triage #73), nested types,
  `FrontierPixel` read only, `VicarArgument` from a list, trampolines with the protected constructors and
  pure virtuals the converter leaves out (`CalcRaster`, `CalcRasterMultiBand`, `ImageGroundConnection`
  with `initialize`; None not allowed for the Dem, triage #67), methods that would replace an inherited
  property dropped (`QuickBirdTimeTable`, `PlanetocentricConverter`; SWIG's python saw the property too).
* Import-time failures came one at a time (`std::bad_cast` for unconvertible defaults, found with
  `gdb catch throw`; zero-argument `__new__` order; base not yet bound; method over property).
* End state (`ada9ad9b`): 223 files, 0 warnings, `make lint` no findings in 660 files, format-check ok,
  geocal-check 213 of 213, `import geocal_cxx` (build tree) gives 419 names. 75 `HAND CONVERT` comments
  left for step 4. The automake regeneration under `make -j` sometimes fails with "Error 9" and no message;
  `make Makefile` first, then the parallel build, avoids it.

## 2026-11-17: Phase 6 step 4, python tests on the nanobind bindings (frenchpeas)

Comparison runs against the SWIG baseline (`script/compare_pytest.py`, logs in `geocal-build/phase6/`): run 8
1738 of the baseline's 2165 passes with 95 unexpected failures; run 10 1808 with 19; run 11 1825 and nothing
unexpected (1865 passed, 0 failed, 3 xfailed: triage #74; the other 340 baseline passes are expected changes,
each with a reason in `script/phase6_pytest_expected.txt`). Found on the way:

* **Base class offsets.** nanobind takes a bound base to be at offset 0 in the derived C++ object (no pointer
  adjustment). The converter had picked a base that isn't the first C++ base for six classes (`Orbit` and
  `Camera` with `Observable<...>`, `TimeTable` and `MspiGimbal` with `WithParameter`, `GeometricModel`,
  `GeometricTiePoints`), all at offset 8 behind `Printable<T>` (measured). A base method called on them, or one
  passed as a base reference, got the wrong address (the `MspiGimbal` smoke test crashed its worker). They
  have no nanobind base now and bind the base's methods themselves, as for a virtual base; a `shared_ptr` to
  the base converts through the registry (`dynamic_pointer_cast`).
* **Attributes set from python** (`igc.platform_id = ...`, the GLAS/GFM code): `nb::dynamic_attr()` on the
  109 classes without a nanobind base (derived classes inherit it).
* **Virtual bases**: python methods added to `ImageGroundConnection` (`view_angle`, `gsd_values`,
  `footprint_geometry`) go to the derived classes through `binding_extension.add_to_virtual_base` (the
  classes are marked `_virtual_bases` by `geocal_nb_extras.h`).
* **Trampoline names** (`_v_number_line`, `_v_parameter_name`, ...): nanobind's override lookup fails if the
  name isn't bound anywhere, so the 22 the trampolines use but nothing bound are bound now (`AirMspiIgc`,
  `WithParameter` subclasses in python).
* **`None` audit**: `.none()` on the setters of the optional members (image, masks, refraction, velocity
  aberration, the `Rsm` parts, tie point locations; 66 setters, through `nb::for_setter`) and on
  `TiePoint.image_coordinate`, `TiePointCollection.data_array`/`add_ibis_file`, the collections'
  `add_image`. The 31 null-defaulted `.i` parameters already had it.
* Smaller: `ThreadPool.thread_pool()` returned by reference (it was owned, then deleted, by python),
  `GdalMultiBand` pickling by hand (`pickle_init` takes attribute names only), the converter's global
  `%rename(copy_raster) copy` leaking onto `ArrayAd.copy`, `CombineOrbit` and `LnLookVector` bound without
  their base (`GeoCal::Orbit` qualified; missing), `GeotiffFile` key arguments as int, the
  `OgrWrapper` GDAL-object properties dropped, `OrbitArray_Eci_TimePgs` constructed in `__init__`
  (`DprepOrbit`), `Quaternion_AutoDerivative_double.to_matrix`.
* **Rules library** (geocal's copy; to go to the skeleton and upstream): `Range()` and `Range(int)`;
  `std::array` setters raise `ValueError` for the wrong length and integer ones reject floats;
  `_new_from_serialization` takes a `bytearray` (SWIG-era pickles).
* **Step 6's shim** done early: `python/geocal_swig` (`install_swig_names`), so SWIG-era pickles and shelves
  load; the 21 golden shelve, `rsm_polynomial` and `image_to_image` tests pass.
* Triage #59, #67, #69, #70, #71 done (xfails removed). Intended changes added: protected members not bound,
  `isinstance` with a virtual base, several outputs as a tuple, wrong-length `std::array` argument a
  `TypeError`, `OgrWrapper` GDAL objects (`claude_notes/phase6_intended_changes.md`).
* **Pickling through `multiprocessing`**: `tests/unit/multiprocess_cxx_test.py` (new) sends a `KeplerOrbit`, an
  `IpiImageGroundConnection` and a python subclass of `Orbit` (the golden director class) through a `Pool`,
  fork and spawn, and C++ objects back.
* **GIL**: the `ThreadPool` users (`Resampler`'s constructors and `resample_field`, `array_local_median`)
  read their `RasterImage` arguments in the calling thread, and the workers call no python (the only
  python-subclassable classes are the 9 trampolines; `CoordinateConverter` isn't one), so there was no
  deadlock to fix. They release the GIL anyway (`nb::call_guard<nb::gil_scoped_release>`): they run long.
* **Converter fixes to the skeleton** (cxx-python-skeleton `93ce91c`, not pushed; geocal `f2418cd9` copies its
  `i_to_nanobind.py`): the nanobind base is the header's first non-virtual base (`header_bases()`), base names
  unqualified, `dynamic_attr` on classes without a base, `%rename` scoped to its module, `pickle_init`
  expressions marked HAND CONVERT, static non-const reference returns `rv_policy::reference`, the unbound
  trampoline override names bound. 12 new converter tests there, each failing on the old converter. The
  rules-library changes above went with it (and `ArraySample.index_sum`); skeleton `make check` 307 passed,
  1 xfailed. geocal's `cxx_python_rules` differs from the skeleton's only in `serialize_function.cc`
  (geocal's `DirChange`).
* **Full `check_all.sh`** (`--clean`, build-pixi, gcc14, clang, werror, and noser `--cxx-only`): all passed
  except two. build-gcc14 `rsm_nitf` failed (`boost_nitf_rsm` couldn't import `geocal_cxx`): its env's
  `pixi.toml` was a copy from before nanobind was added to `env/gcc14`, so configure found no nanobind and the
  build had compiled no bindings at all, silently. `make -C env update-env ENV_NAME=gcc14`, reconfigure,
  install. (The other builds' `config.log` have `HAVE_NANOBIND`. Step 9 should make configure fail without nanobind, so this can't recur silently.) clang had one new warning in
  geocal's code, `-Wdeprecated-copy-with-dtor` on `ImageGroundConnectionFailed` (its `= default` destructor;
  removed), and its 2 baseline entries (in SWIG's `camera_wrap.cc`) are gone, so the clang and gcc14 baselines
  were rewritten from a clean run.
* **Python tests in build-gcc14** (python 3.13, the minimum): the same as build-pixi, 1868 passed, 0 failed,
  nothing unexpected, once the env's SWIG-era `geocal_swig/` package directory (with `_swig_wrap.so`,
  installed by the old SWIG rules, unknown to pip) was gone: it hid the `geocal_swig` shim, and the 20
  shelve and pickle tests failed loading it. `python-install` (`python/python.am`) now removes it, only when
  it has `_swig_wrap.so`, so rifle's builds and users' upgrades get the same. (build-gcc14's env has no
  automake: regenerate `Makefile.in` in build-pixi after a `.am` change.)

## 2026-11-17: Phase 6 step 4 on rifle, and step 5 (the MSP module)

Source at `ac841e93c` plus this commit; `LD_LIBRARY_PATH` unset. Logs and junit files in
`geocal-build/phase6/` (`rifle_*`), compared with rifle's own SWIG baseline in `phase5_baseline` through
`script/compare_pytest.py` and `script/phase6_pytest_expected.txt`.

* **`build-pixi`** (MSP, ISIS, JPL data; no MSPI-Shared): reconfigured (nanobind 3.1.0 found), `make all` with no
  warnings (8.5 minutes), `make install` (the first install of the new package on rifle). Full pytest
  (`-n 10`): **1951 passed, 0 failed, 198 skipped, 6 xfailed**; 1907 of the baseline's 2247 passes pass, the other
  340 are expected changes. Nothing unexpected after the fixes below; the 41 tests that now pass without being
  listed (closed xfails, tests new in this phase, a skip that runs) are in the expected file with reasons.
* **`build-mspi-shared`** (MSP + MSPI-Shared, `LD_PRELOAD` of its `libgeocal`): reconfigured, `make all` (the 75
  warnings are all MSPI-Shared's headers and the existing `air_mspi_l1b1.cc`; none in the new binding files),
  installed. **1963 passed, 3 failed, 183 skipped, 6 xfailed**; 1919 of the baseline's 2259 passes pass. The 3
  failures are the baseline's three (`misc_test.py` `run_tee*`, `job_database_check_and_run_test.py`): the
  `libtinfo` message on stderr from `/bin/sh` children under the `LD_PRELOAD`, not regressions.
* **ISIS `--run-manual --run-long`** (`build-pixi`, 7 files): **48 passed, 3 skipped, 0 failed**, the same as the
  SWIG baseline (the skips: HRSC `spiceinit`, LRO NAC CDR import, `tom_problem.cub`). It takes 24 minutes; the
  first attempt was cut off at 10 minutes (a background time limit, not a hang).
* **Found only on rifle** (both needed MSP or ISIS, so frenchpeas couldn't see them):
  * `WithParameter` had no `_v_parameter_mask` binding, so a python subclass of it
    (`IgcParameter` in `test_rsm_indirect_cov_msp`) failed with `trampoline_enter ... lookup failed`. The other
    trampolines with that override (`Orbit`, `OrbitCorrection`, `IgcCollection`) had it.
  * `ImageGroundConnection` had no `desc` binding, with the same failure for `IsisIgc` (`isis_igc_test.py`).
    The other `desc` overrides were checked: bound everywhere, or the two `CalcRaster` classes, which python
    subclasses define themselves.
* **Step 5, the MSP module `msp_cxx`** (replaces `msp_swig`): `lib/Msp/msp_nb.cc`, `lib/Msp/msp_cxx/__init__.py`,
  `lib/Msp/msp.am` (under `HAVE_MSP` and `BUILD_PYTHON_BINDINGS`), `python/geocal/igc_msp.py` imports it.
  MSP needs the old C++ ABI (`-D_GLIBCXX_USE_CXX11_ABI=0` in `MSP_CFLAGS`), so `msp.cc` can't go in `libgeocal`
  and the module uses nothing from geocal: its own copy of nanobind's core (`libnanobind_core_msp.la`), arrays to
  and from numpy by copy with plain nanobind (not the rules library's blitz caster, which needs geocal's
  headers). Not the skeleton's `_skeleton_downstream` pattern, because that one shares the main module's types
  and these can't be shared across the ABI. The guard variable check (`nm -C _msp_cxx.so | grep ' u guard'`):
  one, a libstdc++ `std::format` one, not in `_bindings.so`. The MSP-using tests: 72 passed, 7 skipped, 3 xfailed.
* `python-install` also removes an SWIG-era `msp_swig/` directory (with `_msp_wrap.so`), as it does for
  `geocal_swig/`. Not exercised yet: both rifle envs still have `msp_swig` from the SWIG install.
* **Still open for rifle in Phase 6:** the end of phase run (steps 7 to 10 still change code), a `.pyi` for
  `msp_cxx` (step 8), and frenchpeas's build with these changes (no MSP there; the new parts are behind
  `HAVE_MSP`, unchecked).

## 2026-11-17: rifle's work merged on frenchpeas; the SPICE long path and VICAR test fixes from 1.28

* `maintain_1.28`'s SPICE 255 character path workaround (`da05a698`, plus the `short_dir` hang fix `698425a0`) ported
  as `a76aa0c6`, and its VICAR test fix (`eb0497ac`, `OPENBLAS_NUM_THREADS=1` for `vicarb` under `LD_PRELOAD`) as
  `3371c3e5`. See `claude_notes/spice_dir_length.md`.
* Rifle's commit (`cac333bc`: step 4 there, the `desc`/`_v_parameter_mask` bindings, step 5 `msp_cxx`) merged.
  frenchpeas (no MSP, so the new `msp.am` parts are off): `make all` with no warnings, `make check` 214/214, pytest
  1871 passed, 0 failed; against the SWIG baseline only the 3 new `spice_long_path_test` tests were unlisted
  (added to `script/phase6_pytest_expected.txt`).
* **automake exits 9 in the build-pixi env.** Maintainer mode's `Makefile.in` rule failed (`Error 9`) after a `.am`
  change, though `Makefile.in` was written correctly; a second `make` goes on. Not geocal: even
  `automake-1.20 --version` exits 9. The env's perl 5.44.0 (conda-forge, threaded) exits with 9 (EBADF) at global
  destruction when `threads::shared` is loaded and STDOUT or STDERR was closed:
  `perl -Mthreads -Mthreads::shared -e 'END { close STDOUT } exit 0'` exits 9 (strace: the output is written,
  `close(1)` succeeds, then `exit_group(9)`; `$?` is still 0 in the last `END` block). automake uses threads and
  closes STDOUT in `Automake::General`'s `END`. The 1.28 env (perl 5.32.1) is fine. A `./bootstrap` (autoreconf)
  would stop on it too. **Fixed by pinning** `perl = "<5.44"` (conda-forge has only 5.44.0 and 5.32.x, so 5.32.1)
  in `env/linux/pixi.toml` and `env/newest/pixi.toml`, with a note there and the one-line check to run on a newer
  perl: drop the pins as soon as one passes it. build-pixi re-solved with `pixi install` (only perl changed in the
  lock) and the lock copied back with `make -C env update-lock`; the canary updated with `update-env`. Rifle needs
  `make -C env update-env` (and then `make install`, gotcha 9).

## 2026-11-17: Phase 6 step 6, `cxx_shelve` (the sqlite shelve removed)

* The shim, the golden director and `.json` shelves and `rpc_example.pkl` were already done and passing (step 4).
  What was left was the decision of 2026-11-13: rename the module to `cxx_shelve` and remove the sqlite part.
* `python/geocal/sqlite_shelf.py` → `cxx_shelve.py` (`git mv`): `read_shelve`, `write_shelve` and
  `shelve_time_after` for `.xml`, `.bin` (each with `.gz` allowed) and `.json`. `SQLiteShelf`, `to_db_type`,
  `from_db_type` and the `file.db:key` forms removed; such a name raises a `ValueError` that says to convert the
  file with geocal 1.28 (`write_shelve("x.xml", read_shelve("file.db:key"))`). Found on the way: `.xml.gz` and
  `.bin.gz` names (in the docstring) never worked, since `splitext` gave `.gz` and the name was taken for a
  sqlite shelve; they do now (the C++ side handled them all along).
* Removed: `python/bin/shelve_dir` and its test, the golden `cxx_*.db` shelves (the `.json` ones stay), the
  "older sqlite form is deprecated" notes in 9 programs' usage text and `generate_dem.rst`. `python-install`
  removes an installed `shelve_dir` (only one that mentions `SQLiteShelf`). `shelve_igccol_test.py` uses `.xml`
  files and reads the collection back instead of listing keys. `sqlite3` stays in configure (`JobDatabase`).
* `sba_test.py` reads `tp_data_tpcol.xml` instead of `tp_data.db:tpcol`. The data (`/data/smyth/MSPI-Ground/...`)
  isn't on frenchpeas. **On rifle, before pulling this** (where the data exists), convert it with the installed
  code, which still has `SQLiteShelf`:
  `python -c 'from geocal import *; d="<test_data>"; write_shelve(d + "/tp_data_tpcol.xml", read_shelve(d + "/tp_data.db:tpcol"))'`.
* pytest 1868 passed, 0 failed; against the SWIG baseline nothing unexpected after the step 6 entries in
  `script/phase6_pytest_expected.txt`. ruff clean. `make mypy` still fails (190 errors from the nanobind
  stubs' types; that is step 8).

## 2026-11-17: Phase 6 step 7, part 1 (the triage rows, `TypeError`)

* **Triage rows** (`bug_triage_2026-11.md`; status in `phase6_intended_changes.md` §2), tests in the new
  `python/tests/unit/binding_triage_test.py`:
  * #66 `from_matrix(to_matrix())`, #72 `Vector_Camera.append` and `CombinedImageMask.mask_list`: already fixed by
    the bindings; tested. The #72 xfail was in `tests/swig_smoke_table.py`, which pytest doesn't collect, so it
    never ran.
  * #73: the opaque returns are numpy arrays (or tuples of `AutoDerivative`) now; the `AutoDerivative` forms of
    `convert_position_and_velocity` still took output arguments, now they return them.
  * #74: the 3 xfails asked `GdalRasterImage`, which never had these; `GdalBase` (`gdal_data_base`) has
    `linear_unit_name`/`linear_unit_scale`. `raster_band` (a `GDALRasterBand`, no python type; it raised
    "Unable to convert function return value") is no longer bound.
  * #75 closed: the coefficient array is read only in C++ too; `fitted_coefficent` sets it. #77 closed: no
    `BlitzArray_*` classes.
  * #76: `CalcRaster::number_tile()` added (C++, bound), which `MagnifyReplicate`'s and `SmoothImage`'s pickles
    asked for; they pickle now.
* **Found on the way, a use after free**: `f.data_out` of an `Fftw2dForward` returned from a function read
  garbage. The caster's numpy view kept the blitz memory block alive, but FFTW's buffers (and
  `MemoryMapArray`'s map, `RsmLowOrderPolynomial`'s member storage, `MemoryRasterImage` over a caller's pointer)
  are `neverDeleteData`, freed by the object. The view's capsule (`NumpyViewOwner` in
  `cxx_python_rules/nanobind/blitz_array.h`) now also holds `self` (nanobind's `cleanup_list::self()`), as
  pybind11's `reference_internal` would; a plain `PyObject*`, since an `nb::object` member has hidden visibility
  (`-Wattributes`). §12 reminder: the skeleton's copy needs it.
* **`TypeError` item**: steps 1 and 2 were done (`GeoCal::TypeError`, the translator); steps 3 and 4 concerned the
  removed C++ `IgcMsp`. Step 5: the seven type checks on an argument (`Ecr(GroundCoordinate)`, `DemMatch`,
  `OrbitCorrection` twice, `OrbitOffsetCorrection`, `AttCsattb` twice) throw `TypeError`; the four RSM
  `LocalRcConverter` checks stay `Exception` (an unsupported configuration). C++ test in
  `planet_coordinate_test.cc`, python in `binding_triage_test.py`.
* `lib/Msp/msp_nb.cc` (rifle's) wasn't clang-formatted, so `make format-check` failed; formatted (whitespace
  only; rifle's next build compiles it).
* `make check` 214/214; pytest 1877 passed, 0 failed, 0 xfailed; nothing unexpected against the SWIG baseline
  after the step 7 entries; clang-tidy clean on the changed files; build with no warnings.

## 2026-11-17: Phase 6 step 7, the rest (stack trace, `airmspi_dem`)

* `python/tests/unit/exception_stacktrace_test.py`: a python `Orbit` subclass whose `orbit_data` (called from C++
  by `OrbitTimeShift`) triggers a C++ range error; `e.cpp_exception.stacktrace()` has `KeplerOrbit::orbit_data`
  (where it was made), the `PyOrbit` trampoline and `OrbitTimeShift::orbit_data` (the C++ caller), with python
  interpreter frames between. In a subprocess, as the skeleton's (the first trace loads every library's debug
  information). In the optimized build geocal's frames have names but no file and line.
* `airmspi_dem_test.py`: the #59 xfail removed (#59 is fixed). It only runs on rifle (the AirMSPI data, in
  build-mspi-shared with `--run-long`), where it has never got past its first step: part of rifle's end of phase run.

## 2026-11-17: Phase 6 step 8, part 1 (the stubs follow the C++ hierarchy)

* `make mypy`: 190 errors at the start of step 8. About 70 came from classes whose C++ base isn't their nanobind base:
  nanobind has single, non virtual inheritance at offset 0 only, so a virtual base (`ImageGroundConnection` of
  `IpiImageGroundConnection` and the rest, `IgcCollection`, `WithParameter`) or a second base (`Camera`'s and
  `Orbit`'s `Observable<>` and `WithParameter`) is not a python base (decided earlier: `isinstance` is `False`).
  Maintainer, 2026-11-17: the stubs list the C++ bases anyway, so mypy follows the C++ hierarchy.
* `cxx_python_rules_nb::cxx_bases(c, {...})` records them in the class's own `_cxx_bases`;
  `cxx_python_rules/nanobind/stub_cxx_bases.py`, run by `nanobind.am` after `nanobind.stubgen`, adds them to the
  class lines of `_bindings.pyi`. `geocal_nb_extras.h`'s `mark_virtual_base` (the IGC and IGC collection
  families) uses it, replacing `_virtual_bases`; `add_to_virtual_base` reads `_cxx_bases`. Added for `Camera`,
  `Orbit`, `TimeTable`, `ImageGroundConnection`, `IgcCollection`, `MspiGimbal`, `RsmAdjustableParameter`,
  `RsmBParameterDesc`, `RsmAdjustableParameterB`, `RsmIndirectCovarianceB`, `WithParameterNested`,
  `WithParameterShare`, `GeometricTiePoints` (found by comparing each `nb::class_` with the C++ declaration).
* Two classes were bound to a grandparent where their real (single, offset 0) base is bound:
  `VicarCartLabMultifileSetup` (now `VicarCartLabMultifile`) and `VicarLiteRasterImage` (now `RasterImageVariable`).
* mypy 190 → 159. `make check` 214/214, pytest 1878 passed, nothing unexpected against the baseline.

## 2026-11-17: Phase 6 step 8 done (typing: `make mypy` clean)

* `make mypy`: 190 errors → 0 (`Success: no issues found in 74 source files`). `type_test.py` still exactly its two
  errors; `help()` shows the doxygen text (e.g. `KeplerOrbit.orbit_data`).
* **The stub** (`geocal_cxx/_bindings.pyi`, `nanobind.stubgen`, now with `-P` for the `_v_` and other private names
  python calls) is finished by `cxx_python_rules/nanobind/stub_postprocess.py` (was `stub_cxx_bases.py`, part 1):
  1. the C++ bases nanobind lacks (`_cxx_bases`, part 1), and `GenericObject` for every class registered with
     `register_type` that has no base in the stub (`register_type` marks it `_cxx_generic_object`), so
     `serialize_write(name, map_info)` type checks;
  2. the members geocal's python adds to the bound classes, generated from their signatures by importing `geocal`
     (`NB_STUB_PYTHON_MODULES`, `NB_STUB_PYTHONPATH`, `NB_STUB_DEPENDS` in `lib/lib.am`; 43 classes), so no
     hand-kept list and no `# type: ignore[attr-defined]` at the uses; the assignments carry `method-assign`;
  3. a `Vector_X` parameter also takes `Sequence[X]` (a list converts at run time);
  4. properties that dispatch through `_v_NAME` (nb::handle, shown as `object`) get `_v_NAME`'s types, and a numpy
     array property's handle setter `ArrayLike` (113 getters, 170 setters).
* **Bugs found by the typing** (runtime):
  * `VicarFile.rsm_save_xml` and `igc_glas_gfm_save_xml` called `_v_rsm`/`_v_igc_glas_gfm`, which the binding didn't
    have (bound now; `vicar_interface_test::test_vicar_file_save_xml`, the first test of these).
  * `TiePointCollection` lacked its `TiePointVector` base in the stub (`cxx_bases`).
  * `ctx_camera()` without `nsamp` passed a float pixel count to C++ `int` parameters (nanobind rejects that).
  * `simultaneous_bundle_adjustment.py` would have raised `NameError` at its `typing.cast(CartesianFixed, ...)` had
    the import stayed under `TYPE_CHECKING` (ruff TC004).
* **Annotations corrected**, not silenced: `FeatureDetector.interest_point_grid` takes a `GroundMask` and returns
  `ImageCoordinate`s; `RayIntersect2.two_ray_intersect` returns `(CartesianFixed, distance)`; the
  `linear_gradient_bad_pixel_detection` edge handle is the enum; the NITF SENSRB setters take `QuaternionOrbitData`;
  `lm_optimize` works in numpy arrays (`np.asarray(x0)`, callbacks take `np.ndarray`). Subclass attributes used
  through a base typed value get a `typing.cast` to the class the code built (`OrbitListCache`,
  `ConstantSpacingTimeTable`, `OrbitDes`, `IgcRollingShutter`, ...); `None` cases get asserts where the code already
  guarantees them; `GdalMultiBand.gdal_raster_image(0)` instead of `raster_image(0)` where a GDAL image is needed.
* The 34 `# type: ignore[attr-defined]` left are attributes set at run time (`platform_id`, DES `id`, the TRE
  attributes), the documented case, and `misc.cib01_data`'s missing `VicarMultiFile` (noted there).
* `image_coordinate.pyi` and `SWIG_PYI` are used only by the SWIG rules: they go with them in step 9.
* `CLAUDE.md`'s typing notes rewritten for `geocal_cxx`.

## 2026-11-17: Phase 6 step 9, SWIG removed

* Deleted (`git rm`): the 244 `.i` files (227 in `lib/`, 17 in `swig_rules/include`), `bindings/` (677 files),
  `swig_rules/` (33), `config/m4/ax_pkg_swig.m4`, `ax_swig_enable_cxx.m4`, `ax_swig_python.m4`,
  `.clang-format-ignore` (it only excluded `bindings/`). 940 files.
* The `.am` files: 455 `SWIG_SRC`/`SWIG_SRC_HDF5`/`SWIG_SRC_GDAL`/`SWIG_PYI`/`geocalswiginc_HEADERS` lines (no longer
  included since step 2, so inert) and their comments; `SWIG_FLAG`; the `.i` vpath of `msp.am`. The lint rule's
  `_wrap.cc` filter. `geocal_source_directory.m4`: the six SWIG directory substitutions. `geocal.pc.in`: the
  `swig_cflags` variable.
* `configure.ac`: the `--without-swig` option, `AX_PKG_SWIG`/`AX_SWIG_*`, `HAVE_SWIG`, "Generate SWIG wrappers" and the
  doxygen-for-SWIG error are gone. **configure fails if nanobind isn't found**, unless `--without-python-bindings`
  (build-gcc14's env lacked nanobind in step 4 and built no bindings without saying so); without Boost
  serialization the bindings are left out with a warning (the noser build). Regenerated with `autoreconf`
  (`--force` replaced the auxiliary scripts with newer ones; restored from `HEAD`).
* `swig` out of `env/linux`, `env/gcc14`, `env/newest` `pixi.toml`. The locks don't change: `afids-development-tools`
  (the afids channel metapackage) depends on `swig`, so the envs keep it (§12 reminder).
* `script/coverage.sh`: the bindings report (`bindings.json`) reads `lib/**/*_nb.cc` and `geocal_nb_*`, which the
  library report now leaves out. `check_all.sh`, `ci_local.sh`, `make_compile_commands.py` comments. The
  `check_all` baselines had no SWIG entries left.
* `README.md`, `README.developer` (a "Python bindings" section replaces "SWIG"), `CLAUDE.md` (the Phase 5–6 window
  section removed; "Python bindings (nanobind)" replaces "SWIG Integration"; file naming `foo_bar_nb.cc`; python ≥
  3.13, nanobind; gotcha 7), `RELEASE_NOTES_2.0.md` ("Python bindings: nanobind instead of SWIG", the intended
  changes §1 and §3 for users; the `--without-swig` build note removed).
* Left: comments that describe what SWIG did (history), the `swig_*_test.py` names (the comparison with the SWIG
  baseline uses them), `python/geocal_swig` (the pickle shim) and `python-install`'s removal of a SWIG-era
  `geocal_swig/`, `lib/swig_quaternion_nb.cc` (the name of the `.i` it came from).


## 2026-11-17: the env manifests without `afids-development-tools` (session geocal-repo-a6)

`0070e53b`: env/linux, env/gcc14, env/newest and env/osx list the metapackage's dependencies instead of
`afids-development-tools`, without `swig` and `gsl` (`gsl` still comes through `afids-carto`); README.md points to
env/. Solved with `pixi lock` from the old locks: linux and gcc14 lost only `afids-development-tools` and `swig`
(4.4.1, 4.4.0), nothing else changed. The canary manifest solves (gcc 16.2, python 3.14.7, no swig; not built).
env/osx is not solved (no Mac; its compiler package names are a guess). The pins the metapackage carried (python
3.14.7, numpy 2.5.2, Boost 1.92) are now held only by the locks. Not yet installed: `make -C env update-env` and
`make install` come before the end of phase checks (frenchpeas), and after the pull on rifle. Plan §12 updated, with a
reminder to evaluate the metapackage in the other repositories.

## 2026-11-17: Phase 6 step 10, the clang-tidy checks held back for SWIG

`modernize-avoid-c-arrays`, `performance-unnecessary-value-param` and `modernize-pass-by-value` are on in
`.clang-tidy`; `make lint`: no findings in 660 files. Three commits:

* `f8e8d87a`: the value parameter checks (246 findings), clang-tidy's own fixes (exported per file and applied with
  `clang-apply-replacements`; duplicate `#include <utility>` and `std::move(std::move(x))` from headers fixed by
  several TUs cleaned up). By hand: the resampler template declarations, and two bindings that named the old
  signatures (`TimeWithDerivative.time_pgs`, `AirMspiOrbit.nav_data`). A second round of findings came from fixes
  that met (a parameter made `const&` in one TU, a `std::move` into it added in another); fixed in part 3.
* `28beb775`: `Matrix<T, D>` (`std::array` of `std::array`) in `geocal_matrix.h`. `ci_to_cf`, `ci_to_cf_with_vel`,
  `cf_to_ci_with_vel` and the `ToolkitCoordinateInterface` matrix functions return the matrix instead of filling a
  `double[N][N]`; `SpiceHelper::m` and `m2`, static buffers shared by every caller, are gone (the conversion functions
  return the matrix). The python bindings return the same numpy arrays. The `constexpr char[]` format strings are
  `std::string_view`.
* `4334adb3`: the other C arrays (318 at the start), `std::array` (`std::to_array` for the test tables), `.data()`
  for C library buffers. `as_c_array` (R x C and 1-D) is the one place the C array type is spelled, with a NOLINT:
  SPICE's matrix and `[][3]` arguments, and the archives of `LocalRcParameter::cf_to_rc` and
  `RsmLowOrderPolynomial`'s `pline`/`psamp` (a `std::array` archives with an extra `elems` level), so
  `golden-check` (`write_identical` too) passes unchanged. Found on the way: the VICAR label check read an
  uninitialized buffer on a file shorter than 8 bytes; `DummyToolkitCoordinateInterface` (no SPICE and no SDP)
  doesn't implement every pure virtual, so that configuration can't compile (SPICE is required, so it is dead code;
  for review pass 2).
* `Time` is in `performance-unnecessary-value-param.AllowedTypes`. The only
  findings it covers are two virtual `Orbit` functions (`OrbitQuaternionList::orbit_data_create`, its
  `sc_look_vector` override); fixing them means `const Time&` through the whole virtual `Orbit` hierarchy (about 30
  declarations, ECOSTRESS, the trampolines), and a derived class without `override` would silently stop
  overriding. `Time` is 16 bytes. Mike, 2026-11-18: keep it (copying `Time` is fine, little more than a double;
  not worth changing unless something drives it).
* The header filter names `cxx_python_rules/lib` and `cxx_python_rules/nanobind` as the skeleton's does (it named
  `swig_rules/lib` and excluded `bindings/`).

Checks: build with no warnings, 214/214 C++ tests (with the ECOSTRESS compile), `golden-check`, `format-check`,
`make lint`; python 1879 passed, nothing unexpected against the SWIG baseline; `make mypy` clean.
`RELEASE_NOTES_2.0.md` has the C++ matrix API change. Not checked here: the sources compiled only on rifle (MSP,
MSPI-Shared) were not linted; rifle's `make lint` may find C arrays there.

### 2026-11-18: Phase 6 end of phase checks, frenchpeas

At `41709f3e` and after (fixes below); logs in `geocal-build/phase6/end_*`.

* **Env:** `make update-env` (build-pixi) took 2 s: the env already had the lock without `swig` and
  `afids-development-tools` (and the Perl pin); `make install` 19 s. `env/gcc14` and the canary `env/newest`
  updated. build-gcc14, build-newest and build-clang reconfigured without `--without-swig`. build-gcc14's and
  build-newest's saved configure lines had build-pixi's `-isystem`/`-L` paths in their flags (leaked from the
  geocal env at an earlier reconfigure): they were reconfigured with only `--prefix=$CONDA_PREFIX
  --enable-maintainer-mode --enable-python-editable-mode`, inside a clean `pixi run`, so each env's activation sets
  the flags. build-clang uses build-pixi's env by design (`configure_clang.sh`).
* **`check_all.sh --clean`** over build-pixi, build-gcc14, build-clang, build-werror and build-noser
  (`--cxx-only`), 2 h 12 min with the canary: every build, check (214/214), warnings (0 new; gcc14's 2 baseline
  Boost.Geometry ones), golden, ECOSTRESS archives (9 ok, 0 failed, 0 skipped), format and lint ok. One failure:
  **engine names**: the three `make_nvp` lines step 10 wrote for the `as_c_array` members spelled out
  `boost::serialization`; now `GEOCAL_NVP2` (`41709f3e`; step 10 hadn't run `check_engine_names.py`).
* **Canary (build-newest):** build, golden, ECOSTRESS, lint ok. `rsm_nitf` failed: `make update-env
  ENV_NAME=newest` had dropped the editable `geocal` (gotcha 9); passes after `make install`. Its warnings step
  failed for want of a baseline file: 0 warnings, so `script/check_all_baseline/build-newest_warnings.txt` is empty
  (`41709f3e`).
* **`make installcheck`** (build-pixi): 1878 passed, 1 failed, 284 skipped; `compare_pytest.py` against
  `phase5_baseline/pytest.xml`: 518 expected changes, the failure the only unexpected one.
  `spice_long_path_test::test_spice_data_too_long` (from maintain_1.28, merged 2026-11-17) had only run from
  `python/` with the afids-data `geocal.ker`; installcheck sets `SPICEDATA` to `unit_test_data/spice`, whose
  `geocal.ker` has relative kernel names and no `PATH_VALUES`. The test now adds `PATH_VALUES`/`PATH_SYMBOLS` in
  that case (`5f0554c4`); passes with either. **maintain_1.28 has the same test** and its installcheck likely
  fails the same way (not touched). After the fix: 1879 passed. `make mypy` clean.
* **Coverage** (full run): the report failed at gcovr: `coverage.sh`'s cleanup of objects whose source is gone
  looked only in the source tree and deleted the generated `nb_docstrings.cc`'s `.gcno` (the first full run
  since SWIG's generated sources, which were in the source tree, went). Fixed (`2909b55c`), Python half rerun
  (`--python-only`, keeping the run's C++ result). **C++ tests alone 89.4%** (32,613 of 36,467), **with python
  91.0%** (33,192), against Phase 5's 90.4% (32,367 of 35,807, `--cpp-only`, the SWIG wrappers left out) and
  90.9%. What is counted: `lib/` and `cxx_python_rules/lib`, with the objects of the `*_nb.cc` binding files in
  the search, so header code compiled only into the bindings (660 more lines than Phase 5) counts against the
  C++-alone column; covered lines rose 246. (The Phase 5 full run's "C++ + Python" areas over 100% are gone.)
  Python run: the usual `rsm_tiepoint_test` timeout at `-O0`. Summary: `phase6/coverage_summary_end.md`.
* **Python tests in the sanitizer build** (build-asan, ASan + UBSan, `SANITIZER_PRELOAD`), the first time:
  **1879 passed, 284 skipped**, nothing unexpected against the baseline (6 min). `make install` there first failed
  at the doxygen docs: `install_doxygen_doc`'s `cp -ur` needs the prefix's `share/doc` to exist, so an install
  with documentation into a new prefix always failed (since the rule was written); it now makes the parent
  directory (`82949f14`). The libraries and bindings had been installed before that step, so the test run used
  the sanitizer build.
* **The clang 22 build** (build-clang): installcheck 1879 passed, 284 skipped, nothing unexpected.

Left for the end of phase: rifle (both builds, MSP, ISIS `--run-manual`, `airmspi_dem_test.py --run-long` in
build-mspi-shared, `make lint` over the MSP/MSPI-Shared sources), the tag, the plan review (§0.12), §11's rows,
review pass 2.

### 2026-11-18: review pass 2 fixed (R0–R8); rifle's Phase 6 run merged; backport batch 4

Review pass 2 was written by the Fable session (geocal-repo-a6, `code_review_pass2_2026-11-18.md`). The maintainer
accepted its 7 decisions. Fixed by this session in `ca88240b` to `2e708881`; the review's §8 has what the fixes
found.
* **Fixes:** §3.1 to §3.12 and §3.14, and decisions 1, 3, 5 and 6.
* **Found while fixing:**
  * six bugs in `python/bin` programs, found by extending `make mypy` to `bin/`;
  * `GdalBase` after `close()` and an empty `CalcRaster` read, found by R7's probe with an instance factory;
  * §3.9's crash was the empty collection, not `None`.
* **Left:** §3.13 (skeleton first, plan §11.2), §3.15 (rifle), §3.16 (pass 3).
* **R8** (at `1ce730c4`, logs `geocal-build/review2_fix/r8_*`, 3 h 13 min), all ok:
  * `check_all.sh --clean` over the six builds;
  * installcheck 1918 passed, 284 skipped in build-pixi, build-asan and build-clang;
  * `compare_pytest.py` against `phase6/end_pytest.xml`: nothing unexpected after the `GeoCalException` and
    new-test entries (`2e708881`);
  * `make mypy` clean.
* **rifle's run merged** (`7ca9870b`: `phase6_rifle_results.md`, `air_mspi_l1b1.cc` lint fixes):
  * No unexpected failures. ISIS `--run-manual` passed 48 and skipped 3. `airmspi_dem --run-long` passed, the
    first time it has run past its first step.
  * On rifle, use plain `pytest`, not `make installcheck`. installcheck's `MARS_KERNEL`/`ELEV_ROOT` skip 10
    tests there, and the maintainer chose not to hardcode `/opt/afids` in `python.am`.
* **Backport batch 4:** see "Backports to `maintain_1.28`".
* **Next:**
  1. The second rifle run (`phase6_rifle_handoff2.md`): the fixed tree, §3.15 in `msp_nb.cc`, and a warnings
     baseline for build-mspi-shared.
  2. The Fable re-review (plan §5 "Review passes", 2).
  3. The `nanobind-1` tag, §0.12.

### 2026-11-19: the re-review of review pass 2 fixed (B0–B6)

The re-review (`code_review_pass2_rereview_2026-11-18.md`, by the Fable session) was accepted with its 5
decisions (`0a539955`). Fixed by this session in `ba2cdff0` to `6d4c6d94`; the re-review's §8 has what the fixes
found, and backport batch 5 is under "Backports to `maintain_1.28`".
* **B6** (at `6d4c6d94`, logs `geocal-build/rereview_fix/b6_*`, 2 h 41 min):
  * `check_all.sh --clean` over the six builds: build, C++ tests, warnings (0 new), golden data and ECOSTRESS
    (9 ok) all ok. **Lint failed** in every build: the five helper functions B1–B5 added as `static`
    (`fftw_buffer`, `vicar_name_check`, `check_index`, `buffer_property`) wanted an anonymous namespace
    (`misc-use-anonymous-namespace`), and one redundant `typename`. Fixed after B6 (`d02f6583`); the four
    files then build, pass the C++ tests and are clean under clang-tidy.
  * installcheck **2017 passed, 284 skipped** in build-pixi, build-asan and build-clang (2009 before B5).
  * `compare_pytest.py` against `phase6/end_pytest.xml`: nothing unexpected after the entry for
    `review_pass2_rereview_test.py`'s 99 tests.
  * `make mypy` clean.
* **The second rifle run merged** (`phase6_rifle_results2.md`): no unexpected results in either build.
* **Phase 10's env change:** `hypothesis` and `pytest-randomly` in `env/linux/pixi.toml` (added with `pixi add`, so
  only they and `sortedcontainers` are new in the lock). After `make install`, installcheck in random order
  (`--randomly-seed=3039644871`): 2017 passed, 284 skipped, as in order.
* `msp_nb.cc`: `Msp` gets `dynamic_attr` and weak references (not built here: no MSP).
* **Next:**
  1. The third rifle run (`phase6_rifle_handoff3.md`).
  2. After rifle's results, the `nanobind-1` tag and §0.12. Meanwhile, session geocal-repo-a6 runs Phase 10's F0.

### 2026-11-19: Phase 10 F0 (the Fable session, `9ced4103`)

* `script/bug_hunt/`:
  * run scripts for 2.0, 1.28 and the sanitizer build;
  * the review probes, moved in from `geocal-build/rereview_fix/probes` (decision 3);
  * an instance factory giving the same objects under 2.0 and 1.28 (288 of 356 classes in 2.0, 281 in both);
  * `known_bugs.tsv`, 79 fixed bugs with their fix commits, for testing new methods;
  * `risk_map.py`.
* Six findings, none fixed (`bug_hunt_findings.md`). Two are crashes on valid python, both in 1.28 too:
  * `MaterialDetect`'s raster image methods return a `CalcRaster` that holds a C++ reference to the
    `MaterialDetect`, with nothing keeping it alive;
  * `RasterImageTileIterator` holds a reference to its image (heap use after free under the sanitizers).
* The re-review's probe had a real object for only 174 classes: 12 wrong constructor calls in the old factory, and
  30 golden archives unread because of the `@GEOCAL_TEST_DATA@` token, both silent. So the re-review §8's "clean"
  probe runs covered the methods of about half the classes. The sanitizer run with the new factory is F1's first
  item.
* `python/tests/swig_smoke_table.py` is now an input of `script/bug_hunt/factory.py`: change them together.

### 2026-11-19: the third rifle run merged

`phase6_rifle_results3.md` (at `2231fd4e`, `-p no:randomly`), nothing unexpected:
* build-pixi: `check_all.sh --clean` all ok, C++ 214/214, ECOSTRESS 9 ok; pytest 2100 passed, 198 skipped,
  3 xfailed; `compare_pytest` nothing unexpected; `make mypy` clean. `Msp` takes weak references and new attributes.
* build-mspi-shared: all ok (warnings 0 new); pytest 2112 passed, with only the 3 known preload failures.

Phase 6's checks are all done. Next: the `nanobind-1` tag and the plan review (§0.12); Phase 10 F1 (who runs it is
the maintainer's call).

### 2026-11-19: tag `nanobind-1`; the plan review after Phase 6 (§0.12)

* Tag `nanobind-1` on `f5aa9bdf` (annotated, local, not pushed).
* The plan review is §0.12. Stale status was updated in eight places, and Phase 7a's counts were measured again
  (7a.3 changes one ECOSTRESS class). It found that the order of Phases 8, 9 and 10's later steps contradicted
  itself, and that nothing said when the findings of Phase 10's cheap steps are fixed. Decisions A and B have
  defaults, written into the phases: 7a, 8, 9, then Phase 10's later steps; and a fix batch after the cheap
  steps, before 7a. §11.1 has a row on the bindings phase, §12 three reminders. `CLAUDE.md` notes
  `pytest-randomly`.
* The maintainer accepted the defaults of decisions A and B and that the Fable session runs F1 (2026-11-19).

### 2026-11-19: Phase 10 F1 (the Fable session, `7aa7f01f`, `6a04ee0d`)

* The existing tests under harder conditions. Ten findings (7 to 16, `bug_hunt_findings.md` §2, a program each
  in `script/bug_hunt/findings/`), none fixed. All are old (1.28 too) except 12, a regression in the rules
  library: a library error can't be pickled (`cpp_exception` on the `RuntimeError`), so a pool loses it.
  * Wrong results on valid input: `PosExportOrbit` (7), `CcorrMatcher`/`CcorrLsmMatcher` int overflow (8), the
    surface intersection of a miss (9), `MapInfo()` uninitialized (13), a VICAR label under a decimal comma
    locale (11).
  * Finding 11's other half is in the VICAR GDAL plugin, another repository (§12).
* For the fix plan: 13 tests assert English system error text and fail under a German locale; `undefined_names_test.py`
  fails from a read-only directory (ruff's cache).
* Not done: clang's implicit conversion sanitizer and a pattern-filled stack (new builds; proposed for F2), and the
  comparison across builds (moved to F5). valgrind's leak check over the C++ suites is still running against
  build-pixi: don't rebuild build-pixi until it ends.
* §11.2 has a row for finding 12, §12 one for the plugin.

### 2026-11-19: Phase 10 F2, F6, F10.1 (the Fable session, `6cf37cb8`, `7f181638`, `efa3f467`); the cheap steps done

* **F6:** `api_dump.py`/`api_compare.py`, 2.0 (356 classes, 7,790 members) against 1.28 and against the headers
  (doxygen XML); 711 candidate lines in 8 sections, all read. Findings 17 (a regression: `QuickBirdTimeTable.time(ic)`
  can't be called) and 18 (`write(line, sample, float)` not bound, old).
* **F10.1:** `expected_changes.py`; the 32 hunks since `swig-final` and the 82 number-changing hunks since
  `phaseT-tests` read: no expected value changed without a recorded reason. Every entry of
  `phase6_pytest_expected.txt` has one. Finding 19 (a leak when an archive's object fails to load) from the leak
  check.
* **F2:** 21 extra gcc flags over 458 files (style only, and deliberate float comparisons); `-fanalyzer` over 457,
  9 reports read, none real; clang-tidy over the 126 files changed since the review passes, nothing new; cppcheck of
  no use; pyright, vulture and ruff with all rules gave finding 20 (python arguments accepted and ignored). CodeQL
  not run (maintainer). The conversion sanitizer dropped: the library is clean with `-Wconversion` since Phase 1.
* **F1 completed:** memcheck 197 of 212 suites clean; the leak check 206 of 212.
* The cheap steps found 20 findings: 2 regressions (12, 17), the rest old. The static tools found nothing in C++;
  what they leave is for the steps that know the right answer (F4, F5).
* **The fix plan** (§0.12 decision B): `bug_hunt_fix_plan_1.md`, with 8 decisions for the maintainer, steps C0 to
  C9 and backport batch 6.


### 2026-11-19/20: Phase 10 fix plan 1 (findings 1 to 20); backport batch 6

`bug_hunt_fix_plan_1.md` (the maintainer accepted D1 to D8; §8 there has the commits). On `develop_2_0`:
* **C0**, the findings as strict xfail tests (`bug_hunt_fix1_test.py`, `dfa66d98`); **C1 to C6**, the fixes
  (`503b34b2`, `b213bb95`): all but 19 (D7). Each test's mark came off with its fix. Release notes have the list.
  Two patterns worth reusing:
  * an object that holds a reference to another keeps `owner = Ri.weak_from_this().lock()` (findings 1 and 2;
    `nb::keep_alive` with `nb::new_` also applies to `__init__`, so it can't do this);
  * `exception_pickle` in the rules library makes a bound exception picklable (finding 12).
* **D1 changed `Ipi`:** a look that misses the surface now raises in every frame, so `Ipi`'s `false_root`
  treats that as a false root (`ipi_more` failed until then).
* **C7 end checks** (`92536649`; 2 h 50 min): six builds clean except lint, and 3 failures from the smoke test's
  `MaterialDetect` IBIS file (band 0, which finding 15's check now rejects). Both fixed in `df60c1bb`.
* **C++ tests** for the fixed C++ code, at the finder's request, so the C++-only checks run it (`61672944`; new
  suite `ellipsoid_intersect_check`); the test pools are in `with` blocks.
* **Rifle:** the handoff `phase6_rifle_handoff4.md` (`25628f12`), with two rifle-only tests (`IgcMsp` with a DEM,
  the AirMSPI `subset`). Finding 20's ISIS part needs no change (fix plan §8).
* **The finder's reruns** (`2d6a4564`): one regression, `RsmGrid` with a negative size wrote outside its array
  (finding 14's NaN fill), fixed in `80768ea5`. Everything else confirms the fixes. `write(line, sample, float)`
  on an integer image truncates: documented, like the C++ `write`. New findings 21 to 23 (old) are for the next
  batch.
* **Backport batch 6** (C8): `maintain_1.28` `b3e5c188`, see "Backports to `maintain_1.28`".
* Lessons:
  * `make all` doesn't rebuild `geocal_test_all`: run `make geocal_test_all` or `make check`.
  * A Boost.Test suite can't have the name of a function the test file uses (the suite is a namespace).
  * In 1.28, `make check` tests the installed library: install first.

### 2026-11-20: the fourth rifle run merged

`phase6_rifle_results4.md` (rifle `f5b77f40`, at `c3f24d86`, `-p no:randomly`), merged into `develop_2_0`:
* build-pixi: `check_all.sh --clean` all ok except 7 new `-Wsign-conversion` warnings in
  `pos_export_orbit_test.cc` (`int` index into a `std::array`), fixed on rifle (`size_t`); ECOSTRESS 9 ok;
  pytest 2141 passed, 200 skipped, 3 xfailed, and 1 failed, the locale test (below); `make mypy` clean.
  `test_igc_msp_ground_coordinate_dem` ran and passed.
* build-mspi-shared: all ok (warnings 0 new); the AirMSPI `subset` case ran and passed; pytest 2153 passed with
  only the 3 known preload failures.
* `test_vicar_label_decimal_comma_locale` failed on rifle: glibc 2.28's `localedef` can't find the UTF-8
  charmap, exits 4 and leaves an unusable directory. The test now skips when `localedef` exits above 1. It runs
  (and passes) on frenchpeas, so the locale behaviour is tested there only; the C++ `locale_number_test` already
  tolerated this.
* Lesson: **frenchpeas's gcc gives the same 7 warnings**; the fix batch's checks looked at `make`'s exit status
  only, and `check_all.sh` (which counts warnings) wasn't run before the handoff. Run `check_all.sh --clean`
  before a rifle handoff.

### 2026-11-20: Phase 7a.1, GDAL call-site RAII

* **The wider search** found two things the plan's list of 11 sites didn't have: datasets from `GDALOpen`,
  `GDALOpenEx`, `Create` and `CreateCopy` were held in `shared_ptr`/`unique_ptr` with the default `delete`
  rather than `GDALClose` (7 sites in `geocal_gdal.{h,cc}`, the `save_to_file` binding, two tests), and
  `OgrWrapper` held its four coordinate transformations as raw pointers deleted by hand. No
  `OGRFeature`, `OSRRelease` or raw `OGRSpatialReference` ownership.
* **Changes:** `gdal_dataset_ptr` (`geocal_gdal.h`), a `shared_ptr` through `GDALDatasetUniquePtr`, so
  `GDALClose`; `GDALDatasetUniquePtr` for the local datasets; `unique_ptr`s for the `gdal_translate`/`gdalbuildvrt`
  options and datasets in `cart_lab_multifile.cc`; the transformations are `unique_ptr`s with
  `OGRCoordinateTransformation::DestroyCT`; the WKT/proj4 buffers are `unique_ptr<char>` with `VSIFree`
  (GDAL's `CPLCharUniquePtr` is only defined when compiling GDAL itself), and the export status is
  checked (a failure raises; it returned "" or read null); `SetProjection`/`SetGCPs` use the `std::string`
  `exportToWkt()` (in GDAL 3.11, the minimums build); the NITF corner GCPs are a `std::array` without
  `GDALInitGCPs`' strings. No `GDALClose`, `CPLFree` or `delete` of a GDAL object is left outside a deleter.
* **Test:** `cart_lab_multifile/create_subset` with an output `gdal_translate` can't write (the source open when
  it fails).
* **ECOSTRESS** `geocal_2.0` `35c1cf1`: `Ecostress::to_proj4` calls geocal's (its own copy, kept for older
  geocal versions, did the `CPLFree` itself).
* **Checks:** `check_all.sh` on build-pixi all ok (warnings 0, ECOSTRESS 9 ok, lint); the sanitizer build
  215/215 with no ASan, LSan or UBSan report.

### 2026-11-20: Phase 7a.2, FFTW → pocketfft

* **Vendored** `thirdparty/pocketfft/` (`pocketfft_hdronly.h` and `LICENSE.md` unchanged from the `cpp` branch,
  commit `4d865cba`, 2026-10-18; `README.md` says how to update). No conda-forge package (`pixi search`). Eigen's
  FFT module has a pocketfft backend but doesn't bundle pocketfft. Outside `lib/`, so `make format` and lint
  skip it, and included with `-isystem` (libgeocal only), so the warning flags don't apply. Only through
  `lib/GeoCalCore/Support/geocal_pocketfft.h` (not installed): `POCKETFFT_NO_MULTITHREADING` (geocal threads
  itself) and `POCKETFFT_CACHE_SIZE 16` (the plan cache is behind pocketfft's own mutex).
* **`Fft2dForward`/`Fft2dBackward`** (`geocal_fft.{h,cc}`, `_nb.cc`, `_test.cc`, `git mv` from `geocal_fftw*`):
  pocketfft `r2c`/`c2r` over both axes, unnormalized; the arrays are ordinary blitz arrays (the binding's
  `buffer_property` shape checks and the returned arrays keeping the object alive are unchanged); `run_fft` checks
  the shapes (a C++ caller that resized an array got a write past the end); `data_in` is no longer destroyed.
  New tests: odd sizes and 1 x 1, bad sizes, and 24 transforms in 4 threads against serial.
* **`PhaseCorrelationMatcher`**: the four `fftw_malloc` member buffers are gone (and with them the custom `load`
  and the destructor); `rfit` uses a `thread_local` scratch vector and `pocketfft::c2c`. The element by element
  loops now go along rows, and the four buffers in the scratch vector are 37 elements apart. Measured: with
  columns first and the buffers exactly 256 KB apart (search 128) the loops took twice as long as the three FFTs
  (cache set conflicts); the reuse of the scratch vector made no measurable difference, but avoids an allocation
  per call. New test `parallel_match`: 121 matches, one matcher per task, 16 tasks in 4 threads, identical to
  serial.
* **Found:** the matcher's 8 C++ test cases had `#ifndef HAVE_FFTW return;` guards, so once `HAVE_FFTW` was gone
  they passed without running. Removed; they pass with their FFTW-era tolerances (`correlation_last_match`
  0.4805 to 1e-2 %).
* **Results** (scratch script, 4 window sizes, 20 points each): positions identical to FFTW, correlation to
  1e-16, every success flag the same. **Speed**, µs per `match` (template/search), FFTW → pocketfft: 32/32 33 →
  30; 32/64 80 → 98; 64/128 389 → 443; 128/256 11500 → 2700 (FFTW's per call `FFTW_ESTIMATE` plan is slow
  there). Transforms alone (n x n complex, µs): pocketfft 6, 23, 118, 750 for n = 32, 64, 128, 256; FFTW
  execute only 2, 9, 72, 3250, plan plus execute 8, 15, 79, 3300.
* **Build:** `AC_FFTW` and its `LOC_MSG` out of `configure.ac` (`config/m4/ac_fftw.m4` left: shared m4);
  `geocal.pc.in`, `geocal.am`, `support.am`, `bin/bin.am` (`picmtch5` only included `fftw3.h`, never called it;
  it no longer needs `HAVE_FFTW`), the two config `.h.in`; `fftw` out of the four env manifests (`pixi lock`: the
  linux and gcc14 locks are unchanged, FFTW stays as a dependency of the `afids` package).
* **Python:** the five test files renamed; `phase6_pytest_expected.txt` entries for the renamed tests.
  `script/bug_hunt/known_bugs.tsv` left: its rows describe the bugs as they were.
* Downstream: ECOSTRESS `lib/` and framework don't use FFTW or the class names (frenchpeas); the other
  downstream repositories are checked on rifle.
* **Checks** (`geocal-build/phase7/check_7a2.sh`, after `config.status --recheck` in each build, since
  `configure.ac` changed and werror, noser and asan aren't maintainer mode): `check_all.sh --clean` over
  build-pixi, gcc14, clang, werror (215/215 each, golden ok, ECOSTRESS 9 ok, format, engine names, lint ok) and
  noser `--cxx-only` all ok, except one new clang warning: removing the matcher's deleted copy constructor let
  nanobind copy it, and clang's `-Wdeprecated-copy-with-dtor` flagged the declared (defaulted) destructor.
  Destructor removed (rule of zero; the matcher owns nothing now, so copying it is fine); clang rebuilt with 0
  warnings. The sanitizer build 215/215, no report (the parallel tests included). Python: 2058 passed, 287
  skipped; `make mypy` clean.
* **Python lifetime:** `review_pass2_test::test_returned_view_keeps_object_alive` failed: `Fft2dForward.data_out`
  no longer adds a reference to the object. As designed (`blitz_array.h`, "To python"): the arrays are blitz
  owned memory now, so the view keeps that memory, not the object; it stays writable and shared with the object,
  and valid after the object is gone. The test now checks that; `RsmLowOrderPolynomial` still covers the
  keep-the-object case.
* Lesson: `make -j all geocal_test_all` in one command links `libgeocal.la` twice at once (a truncated
  `libgeocal.a` member); run them as two commands.

### 2026-11-20: Phase 7a.3, `RasterImage::read_ptr` → `read_into`

* **Interface** (`raster_image.h`), the skeleton's `raster_sample` pattern: `RasterView` =
  `strided_mdspan<int, 2>`, `ConstRasterView`, `ConstRasterViewDouble`; pure virtual `read_into(Lstart, Sstart,
  const RasterView&)`; virtual `write_from` for int and double (default: pixel by pixel); `read_ptr` and
  both `write_ptr`s non-virtual wrappers that check the size before making the mdspan. Helpers:
  `raster_view_blitz` (blitz array on a view's memory, via `to_blitz` with no owner), `is_row_major_contiguous`,
  `read_contiguous`/`write_contiguous` (a temporary only for a non-contiguous view, for the C library
  backends).
* **Converted:** the 13 read overrides (MemoryRasterImage, MemoryRasterImageRef<T>, MemoryRasterImageFloat,
  ConstantRasterImage, RasterMultifile, RpcImage, SubRasterImage, CalcRaster, MapReprojectedImage,
  RasterSubSample, RasterImageTiledFile, VicarLiteRasterImage, and the test's TiledImage) and the 4 write
  overrides (RasterImageTiledFile, GdalRasterImage); the range checks are kept in each. ECOSTRESS `722edbd`
  (E6). `TiledFile` itself not changed (decided 2026-11-17). Callers of `read_ptr`/`write_ptr` (ccorr_matcher,
  memory_multi_band, raster_image_multi_band, copy) unchanged.
* **Callers gained:** `read` reads into `to_mdspan(res)`; `read_with_pad` straight into the inside part of its
  result; `write(blitz)` passes a strided view (only a negative stride, which mdspan can't have, is copied).
* **Old bug found:** a `RasterImageTiledFile` (so `GdalRasterImage`) region of 0 lines or samples threw
  ("Min_index or Max_index is out of range") although `check_read_size` documents 0 as an empty result;
  `read_into`, `read_double` and `write_from` now return early. Release note.
* **Tests:** `raster_image/read_into_strided` (7 kinds of image, every other column of a bigger buffer and a
  transposed view against `read`, untouched cells, empty region, `read_with_pad`, negative sizes, outside the
  image) and `write_from_strided` (memory and GDAL, every other element, reversed rows, doubles).
* **Timing** (scratch `readbench.cc`, a 2048 x 2048 image read in tiles, ms per pass, before → after):
  memory 2.1–3.3 → 1.1–2.0, constant 1.2–1.6 → 0.3–0.7, sub 1.4–2.2 → 0.7–2.0 (blitz block assignment instead of
  a loop per pixel); VICAR 2.8 → 2.5–2.8, GDAL 5.4–62 the same.
* `make check` 215/215, ECOSTRESS 9 ok, python 2058 passed, `make mypy` clean.

### 2026-11-20: Phase 7a.4, hardening flags measured

* **What is already on:** the env's release flags have `-D_FORTIFY_SOURCE=2` and `-fstack-protector-strong`.
  `_FORTIFY_SOURCE=3` was not built: the conda sysroot is glibc 2.28 (`sysroot_linux-64-2.28`), and level 3
  needs 2.34, so it is level 2 there (`-fhardened` also gives level 2: checked with `-dM`).
* **Four builds** (gcc 16.2, `-O2`, build-pixi's env, each installed into its own prefix,
  `../geocal-build/build-harden-*`; scripts in `../geocal-build/phase7/harden/`): `base` (the env's flags),
  `assert` (`-D_GLIBCXX_ASSERTIONS`), `hardened` (`-fhardened`, the env's `_FORTIFY_SOURCE` removed),
  `hardrest` (`-ftrivial-auto-var-init=zero -fstack-clash-protection -fcf-protection=full`: `-fhardened`'s
  options the env lacks, without the assertions). All built with no warnings.
* **Measured,** round robin, 10 rounds, idle machine: `geocal_test_all` serial wall time, the resampler timing
  test (`GEOCAL_RESAMPLER_TIMING=1 --run_test=resampler/timing`, 10 timings), and a 20 x 20 `tie_point_grid` on
  the Stereo test data (3 images, 378 points in every run; `tp_bench.py`). Every test run passed.
* **Medians, change from base:** `geocal_test_all` 40.64 s: assert +0.3%, hardened +1.6%, hardrest −0.1%
  (sd about 0.3 s, 0.8%). Tie points 1.977 s: −1.6%, +0.9%, +3.7% (sd 0.02–0.06 s). Resampler: all within
  −3.4% to +1.0%, no pattern. The full table is in §10 open item 19.
* **Reading:** the assertions cost nothing measurable; `-fhardened` about 1–1.5%. hardrest's tie point number,
  above hardened's (whose flags include hardrest's), is code layout noise of a few percent.
* Recommendation (§10 open item 19): `_GLIBCXX_ASSERTIONS` in release builds; not `-fhardened`. Decision open.
* **Decided (maintainer, same day):** `_GLIBCXX_ASSERTIONS` in release builds, not `-fhardened`. Done:
  `config/m4_local/geocal_checks.m4` sets `GEOCAL_ASSERT_CPPFLAGS=-D_GLIBCXX_ASSERTIONS` for every build (was
  `GEOCAL_DEBUG_CPPFLAGS`, debug only), `common.am` adds it to `AM_CPPFLAGS` (before `CPPFLAGS`, so
  `CPPFLAGS=-U_GLIBCXX_ASSERTIONS` turns it off). Release note under "Build notes". Two test comments that said
  "aborts in -O0 builds" updated.

### 2026-11-21: the rules library copied back from cxx-python-skeleton; findings 24 and 25

The skeleton session synced `cxx_python_rules/` from geocal `67c3acef9` and sent back its fixes (its
`claude_notes/geocal_rules_sync_2026-11-21.md`). Commits:
* `f05fe07ca`: the copy back. `director_load` exception safe (review pass 2 §3.13; the python object is a
  reference until the C++ object is built and its state restored), unclaimed `pending_director` entries dropped at
  the end of the outermost read (`DirectorReadScope`, added by hand to geocal's `serialize_function.cc`, which keeps
  its `DirChange`), `Range`/`rational_int` weak referenceable, `stub_postprocess.py` keeps type arguments,
  `check_binding_names.py`. Tests: three in `orbit_derived_test.py`, an every-class check in
  `review_pass2_rereview_test.py` (failed before on `Range` and `rational_int`).
* `b549df2e3`: finding 24, `Camera.number_band` on a python subclass (`TypeError: 'int' object is not callable`,
  from python and through `SubCamera`; a 2.0 regression). Now `_v_number_band`, as `ImageGroundConnection`. Test:
  `camera_director_test.py`.
* `8179815a6`: finding 25, archives and `Exception` text in the classic locale (a C++ program with a decimal comma
  global locale wrote `1,5`). Tests with `GlobalDecimalCommaLocale` (`unit_test_support.h`, a facet, no installed
  locale needed).

Checks on frenchpeas after each: C++ 215/215, python 2062 then 2064 passed, `make mypy` clean. Not run: `check_all`
over the other builds and asan; they come with the findings 21–23 batch, which also adds `check_binding_names.py` to
`check_all.sh` (it reports finding 21 until then).

Checked for the skeleton: no hand-written `nb::class_<X, Base>` in geocal has `Base` at a non-zero offset (the one
whose declaration lists another base first, `RsmAdjustableParameterB`, has `RsmAdjustableParameter` at offset 0,
read from the generated code, because `RsmBParameterDesc` is a virtual base).

### 2026-11-21: the Phase 7a rifle run merged; Range checks; a flaky spawn test

* **Rifle run** (`phase7a_rifle_results.md`, merged as `5fd3dd49c`): clean. No `_GLIBCXX_ASSERTIONS` abort in
  either build (C++, ECOSTRESS archives, python with MSP, AirMSPI and the JPL data); build-pixi 2141 passed,
  build-mspi-shared 2153 passed with the 3 known preload failures; no "Unexpected, bad" after one
  `phase6_pytest_expected.txt` entry for the renamed `Fftw2d*` smoke tests; `make mypy` clean. The downstream search
  (maia-misc-tools, oco3-level1, sbg-l1, emit, MSPI-Shared, MSPI-Ground, the ECOSTRESS repositories, MAIA,
  use-geocal-skeleton) found no use of `Fftw2d*`, `read_ptr` or `write_ptr`.
* **`0cf131f3e`**, from the skeleton's `180f2fd` (its bug_hunt kit): `Range` checks its arguments (`ValueError`
  for a stride of 0, the wrong direction, a stride that doesn't divide; `length()` of an open range), so Blitz's
  assertions can't abort or divide by zero; `doxy2nanobind.py` executable. `diff -r` of the rules libraries: only
  `DirChange`.
* **`6bb83a9ad`**: `multiprocess_cxx_test.py::test_multiprocessing_cxx[spawn]` failed once in a full run (a few mm
  off). Reproduced with `--randomly-seed=1002`, bisected over the xdist worker's order to
  `swig_smoke_test.py::test_construct[SpiceKernelList]`, whose factory loaded the test data's `geocal.ker` into the
  process. Now constructed without loading.
* For the findings 21–23 batch, from the skeleton: a test that provokes `std::bad_alloc` (finding 23) can't run
  under ASan or valgrind (both stop at the failed allocation); its `test_can_provoke_bad_alloc()` skips it there.
  Valgrind suppressions matching a test frame need `--num-callers=50` (geocal's `lib/test_all.sh` uses the default).

### 2026-11-21: Phase 10 fix batches 2, 2b, 2c (findings 21 to 30)

Findings 21 to 23 from the cheap steps; 26, 27 and 29 from geocal-repo-a6's reviews of the batches; 28 found while
writing the test for 21; 30 noticed here (missing docstrings), its cause found by a6. 24 and 25 were fixed earlier
(`b549df2e3`, `8179815a6`). Tests in `python/tests/unit/bug_hunt_fix2_test.py` and the C++ suites. Batches 2, 2b
and 2c each had a full `check_all` run (five builds, installcheck, asan) and a6's reruns of its finding programs;
the follow-up had a6's review and probes, and its own full run.

* **Batch 2, `9c3372dbb`**:
  * 21: `MaterialDetect.material_raster_image(Class_id)` was hidden by the property of that name. It is now
    `material_raster_image_for_class`.
  * `check_binding_names.py` is the `check_all.sh` step "binding-names". A python test covers the cross-class
    case: no attribute hides a base attribute of another kind.
  * 22: `VicarLiteFile` of a file that can't be opened names the file and the reason.
  * 23: `RsmGrid.read_tre_string` checks the number of x and y points.
  * `lib/test_all.sh` runs valgrind with `--num-callers=50`.
* **Batch 2b, `98c9012f4`**:
  * 26: `read_count` (`tre_support.h`) checks every count read from a TRE or DES that sizes an array or a loop:
    the RSM multi section, direct covariance A, adjustable parameter A and B, indirect covariance B and grid TREs,
    and the `PosCsephb`/`AttCsattb` DES.
  * 27: `VicarLiteFile` of a file that isn't VICAR gives "Trouble reading the VICAR label of file F: ...". A
    short first word was read past (`t.c_str() + 8`), which gave a different garbled message each run.
  * 28: `MaterialDetect` with an unknown class id throws (it returned zeros).
* **Batch 2c, `5b797856f`**:
  * 29: the RSMAPA/RSMDCA parameter indexes are checked (1..nparm, each used once).
  * 30: `NB_DOXYGEN_INPUT` (`lib/lib.am`) also takes the library's `.cc` files, so comments at definitions are
    docstrings again, as in 1.x. Doxygen takes 6 s instead of 4; 1916 more names are documented.
  * From a6's review of 2b: the RSMDCA covariance size must fit the TRE (`check_characters_left`); an RSMGGA TRE
    needs a z plane; `VicarLiteFile` handles a file cut off before its EOL label (64 bit size) and a non-numeric
    or negative label value, and bounds the first word it reads.
* **Follow-up, from a6's review of 2c**:
  * Five RSM files had a doc comment above an anonymous `namespace {`, which doxygen attached to the namespace.
    In four the namespace now comes first; in `rsm_adjustable_parameter.cc` the comment documented nothing
    defined there and was dropped.
  * A parameter index of `00` is an unused parameter again, as before 2c.
  * `VicarLiteFile` computes NLB × RECSIZE in 64 bits and checks it.

All of 21 to 23 and 26 to 29 are in 1.28 too (old code). **Backport batch 7** (`maintain_1.28` `e0d44d2c6`, by a6,
not pushed; the maintainer chose the scope): 23/26, 29 (`00` and blank unused), the RSMDCA covariance size, the
RSMGGA z plane, the VICAR EOL size in 64 bits, and 28. Left out, as messages only or new API: 21, 22, 27, the first
word bound, the label messages; 30 is 2.0 only. Plus a 1.28 only bug a6 found: its `tre_support.h` readers read
into a 1000 character stack buffer with no size check (the DES reserved field length, 9 digits from the file, went
straight to it); now checked, and the DES readers skip that field. 1.28 build and tests pass (pytest 213 passed,
27 new in `bug_hunt_backport_test.py`, which fail against the old 1.28 install, one with a segfault); the gcc 11.2 build passes too. Told the skeleton about the `check_binding_names` limits, finding 30 and the namespace comments.

## Phase 8 step 8.1: TSan build and the thread safety comments (2026-11-22)

`phase8_threading_plan.md` step 8.1.

* `--enable-sanitizers=thread` makes a working ThreadSanitizer build (its own directory, it can't be combined with
  ASan): configure preloads `libtsan` for the python tests, `SANITIZER_ENV` sets `TSAN_OPTIONS` (stop at the first
  report, `script/tsan.supp` for accepted third-party reports, empty so far).
* `script/tsan_check.sh [-j N] DIR[@MANIFEST] [SUITE ...]` builds `geocal_test_all` there and runs the suites that
  use threads; later steps add their threaded tests to its list. Frenchpeas build:
  `/data2/smythdata/geocal-build/build-tsan` (`-O1 -g --without-documentation`). The seven suites are clean.
* Proof that it reports: a scratch program sharing one `CameraRadialDistortion` between pool threads (a6's race)
  gave a TSan report at `camera_radial_distortion.cc:90/98` and exit status 66.
* "Thread safety:" comments: the `CameraRadialDistortion` one corrected (its limits are recomputed into the
  members on every call); 25 added (GDAL, VICAR, HDF, MSP, AirMSPI, the base classes, `Refraction` and others).
* `VicarTiledFile::last_max_index` (dead) deleted; the four `$(OPENMP_CFLAGS)` uses in `geocal.am` removed.
  `SensrbCamera`'s unused max radius members are left (a note there says the author kept them on purpose).
* Decided by the maintainer (defaults accepted): a second python thread waits for the pool (8.2); the first
  threaded algorithm is `IgcMapProjected` (8.6). The maintainer asked whether a python derived IGC is checked:
  yes, by the exact class marking over the object graph (8.6); its weak point is a composite whose member list
  misses a member, covered by a test per composite and review.
* Checks: `check_all` on the five builds, install, installcheck (2121 passed, 287 skipped), asan (215 pass), and
  `tsan_check.sh`, all clean.

## Phase 8 step 8.2: ThreadPool policy and the GIL rule (2026-11-22)

`phase8_threading_plan.md` step 8.2.

* `parallel_row_blocks` from inside a pool task runs serially in that task (`F(0, 0, N)`, as the one task case)
  instead of throwing.
* A second thread's `parallel_row_blocks` waits for its turn (`ThreadPool::wait_turn`, a mutex held for the whole
  call, declared before the `WaitGuard`) and then uses the whole pool; it threw "already being used by another
  thread". The maintainer's choice (wait, not run serially). Direct `add_task`/`wait_tasks_finish` misuse from a
  second thread or a task still throws. Serial calls take no turn. `number_thread_` is `std::atomic` (read without a
  lock).
* `linear_gradient_bad_pixel_detection` and `Resampler.determine_range` (found by a6; a scoped release, since the
  lambda builds a tuple) release the GIL. Every binding that reaches the pool now does, and the class comment states
  both GIL rules (tasks never call python; bindings that reach the pool release the GIL), each enough alone.
* Comments from a6's review: same thread direct `add_task` then `parallel_row_blocks` waits for and rethrows the
  earlier tasks; F may get fewer tasks than asked for; no waiting order; a `fork` during a pool call leaves the
  child's turn mutex locked.
* Tests: nested use, four threads sharing the pool (no overlap between calls), a direct owner making another
  thread's call throw and then work, same thread direct then helper; python `test_threads_share_pool`, which fails
  against the old pool. A first version checked Boost.Test macros in pool threads, which TSan caught (Boost.Test
  isn't thread safe): the tasks now record and the main thread checks.
* Checks: `check_all` on the five builds clean apart from three clang-tidy findings in the new test (fixed; then
  `make lint` and `format-check` clean), install, installcheck (2122 passed), asan (215), `tsan_check.sh` clean.

## Phase 8 step 8.3: process wide state (2026-11-22)

`phase8_threading_plan.md` step 8.3, in two commits.

* Part 1 (`893a74e90`): one time initialization by function local static initializers (`geotiff_file.cc`,
  the RSM adjustable parameter and covariance classes, `serialize_all_instances.cc`, `gdal_register`). The
  `OgrWrapper` planet tables have one leaf mutex (`naif_mutex`), held over all of `init` including
  `OGRCreateCoordinateTransformation` (GDAL fills lazy state in `OGRSpatialReference` even on reads); lookups use
  `find`. The test (`wrappers_in_threads`: readers wait for the adder, which keeps adding planets until they are
  done) fails under TSan on the old code.
* Part 2: `IterativeMorphologicalDilation` has a random generator per object (a process wide seed setting,
  `set_random_seed`, and `random_seed` per object; not serialized), replacing a shared static; its threaded test
  fails under TSan on the old library. Constant tables made `static const` (`TleOrbit` geophysical constants, with
  a `const_cast` at the f2c `ev2lin_` call; `ContextSqrtDecodeImage`; `VicarOgr` tag names, built in the
  constructor). `HdfFile` turns off HDF5 error printing once per thread (the thread safe HDF5 keeps it per thread,
  checked with a scratch program). `VicarFile` unit numbers are atomic. `ArgusOrbitData` locks its shared GDAL
  dataset (and is no longer copyable); `row_time_tolerance` is `constexpr`. `Resampler::max_step_ratio` is atomic.
  The process wide settings (toolkit interfaces, `delta_ut1`, the RPC default converter) say to set them before
  starting threads.
* Found for later steps and added to the plan: `ev2lin_` keeps SAVEd state, so it goes under the SPICE lock (8.4;
  a grep for `_c(` misses it); `DoughnutAverage::input_data` moves to 8.8; type registry and `os.chdir` rules (8.10).
* a6 reviewed both parts; all points handled (the per thread HDF5 setting, the `ev2lin_` prototype, the
  `OgrWrapper` comments, `ArgusOrbitData` copying).
* Checks: `check_all` on the five builds, install, installcheck (2122 passed, 287 skipped), asan (215), and
  `tsan_check.sh` with the nine suites (now including `ogr_coordinate` and `iterative_morphological_dilation`), all
  clean.

## Phase 8 step 8.4: the SPICE lock (2026-11-22)

`phase8_threading_plan.md` step 8.4.

* `SpiceHelper::spice_lock()`: one process wide recursive mutex (allocated once, never destroyed), taken by every
  function that calls SPICE (`spice_helper.cc`, `geocal_time.cc`, `spice_kepler_orbit.cc`, `TleOrbit`'s `ev2lin_`),
  including the error check and `SpiceException`. Lock order: SPICE lock before `PlanetConstant`'s map lock only.
  Nothing run under the lock may call python (GIL rule). `pthread_atfork` keeps a forked child usable: prepare locks,
  the parent unlocks, the child makes a new mutex (unlocking there fails, the owner is the parent's thread).
* Lazy state: `PlanetConstant::h` is a function local map with a `shared_mutex` (the SPICE read is done without the
  map lock, in the `SpicePlanetConstant` constructor, which now reads everything up front). `TleOrbit` and
  `SpiceKernelList` use an atomic flag checked again under the SPICE lock (`SpiceKernelList` copies by hand, so
  `SpicePlanetOrbit` takes it by `const&`).
* `add_kernel` no longer changes the working directory (it wasn't thread safe): a meta-kernel with relative names is
  copied with them made absolute (short links when too long, `+=` handled) to a temporary file, removed right after
  `furnsh_c` (SPICE reads text kernels whole). Behavior changes, in the release notes: `kernel_loaded` needs the
  absolute name; a nested meta-kernel needs absolute names and a meta-kernel that doesn't parse is an error (both
  throw). Bug fix found on the way: `geocal_to_et` returned before its error check, so a failure gave garbage;
  `time_acs` and `acs` gained checks.
* Tests: `spice_helper/threads` (8 threads, 17 planets read for the first time, time and frame conversions, SPICE
  errors) and `tle_orbit/threads` both fail under TSan on the old code; `relative_meta_kernel`,
  `nested_relative_meta_kernel`, `fork_child_uses_spice` (fork while another thread uses SPICE).
* Cost: `Time::et()` about 2.0 µs per call before and after (noise).
* a6's review: the atfork child handler hung the child (must fix; the fork test hangs with the old handler, passes
  with the new one); the temporary directory per process left in `/tmp` (now removed after loading); nested
  meta-kernel detection, parse failures, the 10 MB read limit, line splits after a blank, the `bodc2n` check, the
  GIL rule and the release note wording. All handled.
* Checks: `check_all` on the five builds, install, installcheck (2122 passed, 287 skipped), asan (215), and
  `tsan_check.sh` with eleven suites (now `spice_helper` and `tle_orbit`) clean, apart from clang-tidy findings in
  the new code (`SpiceKernelList` special members, `reserve`), fixed; then `make check`, `make lint` and
  `format-check` clean. No `geocal-spice` files left in `/tmp`.

## Phase 8 step 8.5a: `PerThread<T>` (2026-11-22)

`phase8_threading_plan.md` step 8.5a.

* `lib/GeoCalCore/Support/per_thread.h` (header only): one `T` per thread, made on the first `get()` by a function
  (default `T()`), called with no lock held. The fast path is a `thread_local` 8 entry list of (object id, value)
  per `T`, with no lock; ids come from a process wide counter and are never reused, and `clear()` gives the
  object a new id, so no cache can point at a deleted value. A miss looks in a map by `std::thread::id` under the
  object's mutex. Each entry holds a `weak_ptr` to a `thread_local` token, so values of exited threads (pool
  threads are new for each parallel call) are found and deleted on every insert. A copy is empty and keeps the
  function. Cost from a shared library: about 0.5 ns per `get()`.
* Tests: basic, copies, 20 objects in one thread, a new object at a reused address, a function using another
  `PerThread`, 8 threads with two objects, 50 threads one after another. A mutant giving every thread the same
  entry fails them. Added to `tsan_check.sh`.
* a6's review: no correctness bug. Trim on every insert, 8 cache entries, comment rules (get once per block; a
  pool worker's value lasts one call; values deleted by another thread; no recursive function; not during thread
  exit), plan notes for 8.8 (measure whether per call threads matter) and the 8.10 fork list. All applied.
* TSan in the full check found a race the targeted runs had missed: an exited thread's values were deleted after
  `weak_ptr::expired()`, a relaxed load, so the exited thread's last writes weren't ordered before the delete.
  Now a `thread_local` `ThreadAlive` sets an atomic flag false with a release store at thread exit, read with an
  acquire load. 40 TSan runs clean; with both made relaxed, 33 of 40 fail.
* Checks: `check_all` on the five builds, install, installcheck (2122 passed, 287 skipped), asan (216); after the
  fix `make check` (216), format-check, clang-tidy on the files, and `tsan_check.sh` with twelve suites clean.

## Phase 8 step 8.5, group 1: the caches that gave wrong answers (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 1 (a6 §2.1).

* `CameraRadialDistortion`: `fill_in_max` (recalculated on every call into mutable members) became
  `max_distortion()`, returning a struct used as locals. Same cost.
* `RefractionMsp`: the per call values are in a private `Path` struct passed to the helpers; the `r_*` helpers
  take the latitude (they read the member anyway). `f_r` is no longer public (unused outside, not bound).
* `DemMapInfo::intersect` no longer turns `outside_dem_is_error` off on the object: a file local `thread_local`
  pointer to the object whose intersect runs in this thread, and a protected `outside_is_error()` that derived
  classes ask (`DemTiledFile`'s no data check, `MemoryDem::jacobian`). Passing a flag down would have bypassed the
  virtual height chain (`MolaDemFile` overrides `height_reference_surface`).
* Tests: a threaded test per class (each fails under TSan on the old code: `fill_in_max`, `height_datum` against
  `intersect`, `lat_lon_height` into the members), added to `tsan_check.sh`; `gdal_dem/intersect_over_no_data`.
* a6's review: the `DemTiledFile` no data check read the public accessor, so an intersect crossing a no data
  hole would have thrown (must fix; the new test fails without the fix). Comments on the per thread limit and the
  `outside_is_error()` rule. `SensrbCamera`'s dead `fill_in_max` noted for cleanup before 8.6.
* Checks: `check_all` on the five builds, install, installcheck (2122 passed, 287 skipped), asan (216), and
  `tsan_check.sh` with fifteen suites clean.

## Phase 8 step 8.5, group 2: `MapInfo`, `OrbitCorrection`, `CombineOrbit` (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 2 (a6 §2.1). `TleOrbit`, also in the group, was done in 8.4.

* `MapInfo`: `resolution_x_`, `resolution_y_` are `std::atomic<double>` (relaxed; every thread computes the same
  value). Not computed in the constructor: `subset` and `scale` make many `MapInfo`s that never need them, and
  it would need the (not yet thread safe) OGR converter at construction.
* `OrbitCorrection`: the two flags became one atomic tri-state (`-1` not known yet). Thread safety comments on
  `OrbitOffsetCorrection` and `OrbitPiecewiseCorrection`.
* `CombineOrbit`: the last-orbit cache is gone; both `orbit_data` use one search (`find_orbit`). Bug fix: in an
  overlap the old search returned the *later* orbit, against the header and the ECOSTRESS overlap commit
  (`049cb5b`, "earliest min_time is preferred"), and the cache kept whichever was used last, so the answer
  depended on call order. The tests couldn't see it: the overlapping test orbits were identical KeplerOrbits.
  `orb_overlap2` now has a different semimajor axis; the boundary check at 200 expected `orb_overlap3` (the old
  "latest" behavior, contradicting the check at 175), now `orb_overlap2`, and a check at 250 gives
  `orb_overlap3`. The maintainer confirmed (2026-11-23) that the earliest `min_time` is the intended rule, although
  it changes ECOSTRESS positions inside overlaps.
* a6's review: `find_orbit` stopped at the first orbit ending at or before T, so a time in an orbit with a
  shorter one nested inside it, after the inner one ends, was "not found" (older than this change). Since
  `add_orbit` lets at most one orbit start inside another, the orbit containing T is one of the last two starting
  at or before T; both are checked, still O(log n). The sort breaks ties on `max_time` and is stable, so the choice
  between two orbits with the same `min_time` no longer depends on add order or a serialization round trip.
* Tests: a threaded test per class, added to `tsan_check.sh` (each fails under TSan on the old code; `map_info`
  needed a latch to start the threads together); the call order check in `overlapping_orbits`; `nested_orbits`
  and `same_min_time`, each in both add orders.
* Checks: `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122 passed,
  287 skipped), asan (216), and `tsan_check.sh` with eighteen suites clean.

## Phase 8 step 8.5, group 3: `Ipi` (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 3 (a6 §2.1).

* `Ipi::last_time` (the start of the local search, written by every successful `time`/`time_with_derivative`)
  became a `PerThread<IpiDetail::LastTime>`: the time and the `ThreadPool` task it was found in. A time from
  another task counts as none (start at `min_time_`). Single thread behavior is unchanged (the task number is 0
  outside a task); a copy of an `Ipi` starts without a previous time.
* a6's design point: a hint per thread alone makes parallel results depend on which worker ran which task before,
  so two identical parallel runs could differ (golden comparisons). Hence `ThreadPool::task_serial()`: a
  `thread_local` set from a process wide atomic counter for each task, 0 outside one.
* `LastTime` is outside `Ipi` (in `IpiDetail`): clang doesn't see a nested struct with default member
  initializers as default constructible until the enclosing class is complete, so `PerThread`'s default
  constructor was rejected (GCC accepted it).
* Tests: `ipi/threads` (a geometry with one solution in the whole range; two `parallel_row_blocks` runs on one
  shared `Ipi` exactly equal, and within the time tolerance of the serial answers; fails under TSan on the old
  code), `geocal_thread_pool/task_serial`. `ipi` added to `tsan_check.sh`.
* a6's review: with the task check removed (a plain per thread hint), `ipi/threads` still passed 2 runs in 10,
  so it catches that only by luck (the workers must pair the tasks differently in its two runs). Added
  `ipi/task_starts_fresh`: one worker runs two tasks in turn, the second for a point near the first one's; it
  must equal a new `Ipi`'s answer exactly. It checks first that the previous time does change the answer's bits
  for those points (for lines 1800 and 1810 it didn't; 200 and 203.3, found by trying, differ by 3e-5 lines). It
  fails every time with the task check removed. The tests that change the thread count put it back through a
  guard; `ThreadPool`'s comment says what `task_serial` is for.
* Checks: `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122 passed,
  287 skipped), asan (216), and `tsan_check.sh` with nineteen suites clean.

## Phase 8 step 8.5, group 4: `QuaternionOrbitData`, `OrbitQuaternionList`, `OrbitArray`, `OrbitQuaternionListOffset` (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 4 (a6 §2.1).

* `QuaternionOrbitData`: the CartesianInertial values (`ci_to_cf`, CI position and velocity) are still filled in on
  first use, now double-checked: `std::atomic<bool> have_ci_to_cf` (acquire load on the fast path, release store
  after the fill) and a `std::mutex`. Not `call_once`: `initialize` resets the state, and a `once_flag` can't be
  reset. The copy and perturbation constructors and `interpolate` read the source's flag with acquire before
  copying its values; `serialize` holds the mutex and goes through a local `bool`, so the archive is unchanged.
* `OrbitQuaternionList`: `check_lazy_evaluation` takes `lazy_mutex` to test an entry; a null one is made by
  `orbit_data_create` without the lock and the first stored wins (it is deterministic). The map type is unchanged,
  since the ECOSTRESS orbits use `check_lazy_evaluation(i); Q = i->second;`, which is race free: a set entry never
  changes from a const path. `serialize`, `quaternion_orbit_data()` and `OrbitListCache::notify_update` lock too.
  `OrbitArray` and `OrbitQuaternionListOffset` only put null entries in, and their `orbit_data_create` reads data
  that doesn't change: comments only.
* Tests: `orbit/quaternion_orbit_data_threads` (50 objects made from CF data, filled in while 4 threads use them,
  including a copy during the fill), `orbit_list_cache/threads` (an `OrbitListCache` and an
  `OrbitQuaternionListOffset` of it, threads starting at different times), all exactly equal to serial answers.
  `orbit` and `orbit_list_cache` added to `tsan_check.sh`. Both fail under TSan on the old code (the
  `fill_in_ci_to_cf` and `check_lazy_evaluation` races).
* a6's review (no must-fix):
  - Reproducibility, left to the maintainer: `interpolate` (and the perturbation constructors) use the inputs'
    CI values if they have them, otherwise the result calculates its own at the new time; the two differ slightly,
    and `interpolate` fills in t2 when t1 has them. For a list made from CF data where only some entries got CI
    values, a parallel result can depend on timing. Lists made from CI data (`OrbitArray`, `OrbitListCache` of a
    `KeplerOrbit`) always have them. Documented in both class comments; the alternative (choose by `from_cf_`)
    changes serial results; the maintainer decided (2026-11-23) to document it for now.
  - For the 8.8 profile: `check_lazy_evaluation` locks one mutex per orbit twice per `orbit_data`, shared by all
    workers (inside `Ipi`, every root search evaluation). If it shows, a `shared_mutex`, or a count of null entries
    so fully filled lists skip the lock.
  - Comment: an entry set in the constructor can be read without `check_lazy_evaluation` (`PosExportOrbit`,
    `ArgusOrbit`); loading from an archive needs exclusive use. Done.
  - Test added: `orbit/quaternion_orbit_data_interpolate_threads` (t1 has CI values, the t2s don't, so
    `interpolate` fills them in from several threads).
    It fails under TSan on the old code too (`fill_in_ci_to_cf` from `interpolate`).
* The first full check found `-Wsign-conversion` in the new tests (`int` vector indices; the default
  `build-pixi` build doesn't warn, so the targeted checks missed it: they now also build `build-werror`) and
  `boost::serialization::make_nvp` in `orbit.cc` (engine-names check; now `GEOCAL_NVP2`). Fixed, check rerun.
* Checks (rerun): `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122
  passed, 287 skipped), asan (216), and `tsan_check.sh` with twenty-one suites clean.

## Phase 8 step 8.5, group 5: `IpiImageGroundConnection` (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 5 (a6 §2.1).

* `sc_look_vector_cache` (the spacecraft look vectors `cf_look_vector_arr` reuses, framelet line x sample x
  subpixel line x subpixel sample, made again when the subpixel counts change) is now one cache shared by all
  threads and never changed once stored: `mutable std::shared_ptr<const ScLookVectorCache>` (the subpixel counts
  and the array, in `IpiImageGroundConnectionDetail`) and a mutex. A call copies the pointer under the lock; if it
  is null or for other counts it makes a new one without the lock and stores it. The pointer keeps the one a call
  uses alive, so a thread replacing it for other counts doesn't disturb another still reading the old one. The
  array is read only through the const object (a copy of the `blitz::Array` handle would change its reference
  count, which isn't atomic). `notify_update` resets the pointer under the mutex. The validity check is on the
  stored counts, not on the array's extents.
* First written with `PerThread` (the plan's choice). a6's review: the cache can be large (a 256 x 5400 framelet
  camera such as ECOSTRESS is about 33 MB per subpixel, hundreds of MB at the 4 x 4 subpixels `IgcRayCaster`
  uses) and would be held per worker; and `ThreadPool` workers are new threads for each parallel call, so every
  worker would make it again in every call, where the serial code made it once. The contents are the same for
  every thread, so sharing costs nothing. Changed before committing.
* Also from the review: `serialize` added the connection to the camera's observers on save as well as load (so
  saving wrote to the camera); now only on load. The other const functions only read `ipi_`, `res` and `max_h`
  and go through `Ipi` (thread safe since group 3), the orbit, camera, time table and DEM, so the class is thread
  safe when they are. `IgcRollingShutter::cf_look_vector_arr` has no such cache. Class comment and release note
  updated.
* Tests: `ipi_image_ground_connection/threads` (4 threads share one connection, each going through five
  `cf_look_vector_arr` cases with different subpixel counts in a different order, so the cache is replaced while
  other threads use the one before, plus `ground_coordinate`; exact match with a connection used by one thread),
  `cache_shared_between_threads` (a camera counting its `sc_look_vector` calls: a second thread with the same
  counts makes none, the property `PerThread` would lose) and `camera_change_clears_cache` (no test covered
  `notify_update` before). `ipi_image_ground_connection` added to `tsan_check.sh`. `threads` fails under TSan on
  the old code (`blitz::Array::resize` of the shared cache in `cf_look_vector_arr`).
* a6 reread the redesign: no findings. Its optional point (the old cache is freed inside the lock when replaced)
  left as is; it only costs when threads alternate subpixel counts.
* Checks: `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122 passed,
  287 skipped), asan (216), and `tsan_check.sh` with twenty-two suites clean.

## Phase 8 step 8.5, group 6: `GlasGfmCamera`, `MspiGimbal` and the AirMSPI classes (2026-11-23)

`phase8_threading_plan.md` step 8.5, group 6 (a6 §2.1 and §2.2).

* `GlasGfmCamera`: the field angle map helpers (`GlasFa`, `GfmFa`) cache values from the camera, marked stale by
  `notify_update`. The common base `GlasGfmCameraModelImp` now has `fill_cache()` with double-checked locking
  (`std::atomic<bool> cache_stale`, acquire/release, and a mutex) calling a virtual `do_fill_cache()`, the old
  bodies. Not filled eagerly in `notify_update`: a camera is often set field by field, and the set up throws
  for a half-set one. The blitz handle copy in the set up (`fa.reference(...)`) is safe: the env's blitz is
  built with `BZ_THREADSAFE` (a mutex per memory block).
* `MspiGimbal`: the constant part of the rotation is now calculated whenever the angles change (constructors,
  `read_config_file`, the parameter setter, archive load), so there's no mutable state. `read_config_file`
  didn't mark the cached rotation stale before, so a rotation already calculated was kept; it now also notifies.
* `AirMspiOrbit`: one mutex for the GDAL dataset (the tile reads and the two metadata accessors), the two tile
  slots and the per index orbit data cache. `orbit_data_index` makes the orbit data without the lock (`nav_data`
  takes it); the first one stored is kept. `raw_data` returns a slice of a tile, which keeps the tile's memory
  alive if another thread replaces the slot.
* `AirMspiIgcCollection`: the lazy `igc` fill under a mutex, the `AirMspiIgc` made without it (it reads files);
  first stored kept. The `AirMspiIgc` objects still read images through `TiledFile` (8.8).
* `AirMspiL1b1File`: `row_number_` read with `std::call_once` (never reset: the file name is fixed and a load
  fills a new object). Not eagerly on load: without MSPI-Shared a load would then throw instead of the first use.
  Its tile reads are `TiledFile`'s (8.8). Needs MSPI-Shared, so only the rifle run builds this path.
* All of this compiles on frenchpeas (only the L1b1 row numbers and the AirMSPI data tests need MSPI-Shared or
  rifle data), so the group was built and tested here; the rifle run after 8.5 checks the rest.
* Tests: `glas_gfm_camera/threads` (both models, right after a parameter change, 4 threads, exact match with a
  camera used by one thread), `mspi_gimbal/threads`, the `read_config_file` update and the rotation after load
  in `mspi_gimbal`, `air_mspi_orbit/threads` (4 threads, the points in a different order each, exact match with an
  orbit used by one thread). `glas_gfm_camera`, `mspi_gimbal` and `air_mspi_orbit` added to `tsan_check.sh`.
  All three new threads tests fail under TSan on the old code (`GlasFa::fill_cache`'s stale flag; the gimbal's
  lazy `m_with_der`; GDAL reads of the shared dataset in `AirMspiOrbit::raw_data`).
* a6's review: no findings. It confirmed every const use of `AirMspiOrbit`'s guarded members takes the lock, and
  that `call_once` is right for the row numbers (filling on load would throw in every build without MSPI-Shared).
  It noted the thread safe Blitz assumption (now one rule in `phase8_threading_plan.md`) and `AirMspiOrbit`'s per
  call lock for the 8.8 profiling list (added there).
* Checks: `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122 passed,
  287 skipped), asan (216), and `tsan_check.sh` with twenty-five suites clean.

## Phase 8 step 8.5, group 7: `OgrWrapper` (2026-11-24)

`phase8_threading_plan.md` step 8.5, group 7 (a6 §2.1).

* The four GDAL `OGRCoordinateTransformation`s were used from const functions through `const_cast`, shared by
  every thread using the wrapper (every `OgrCoordinate`, `OgrCoordinateConverter` and projected `MapInfo`).
  GDAL's transformations aren't thread safe. `init` now makes them once as a prototype; a
  `PerThread<Transforms>` clones them (`OGRCoordinateTransformation::Clone`, one clone at a time under the
  prototype's mutex) the first time a thread uses the wrapper. The accessors return the calling thread's copy,
  non-const, so the `const_cast`s are gone (`ogr_coordinate.cc`, `resampler.cc`; ECOSTRESS's
  `coordinate_convert.cc` still has one, which compiles unchanged). `clear_transform` is gone: the
  transformations are built into a local and only stored when all succeed.
* The wrapper keeps its own copy of the `OGRSpatialReference` (`AssignAndSetThreadSafe`, GDAL 3.10 and later;
  a plain copy before), so its const functions can be called from several threads, and two wrappers made from
  one spatial reference no longer share it. `ogr_ptr()` is no longer the pointer given to the constructor
  (nothing used that).
* Test: `ogr_coordinate/threads`, one wrapper used by 4 threads (Geodetic to UTM and back, the cartesian
  fixed transformation both ways, `utm_zone`, the bulk `lat_lon_coordinate_convert`, `wkt`), exact match with a
  wrapper used by one thread; and each thread's `inverse_transform()` is a different object. TSan can't see
  inside GDAL (not built for it), so on the old code only the last check fails: the answers matched in this
  test (GDAL's sharing didn't show up as wrong numbers here). `ogr_coordinate`, `resampler` and `map_info` pass
  under TSan.
* a6's review: no must-fix. It asked for proof that a thread's copy deleted by another thread after it exited is
  safe in GDAL/PROJ (the copy's PROJ objects were made with the exited thread's context; TSan and ASan don't see
  inside GDAL): new test `ogr_coordinate/thread_exit` (Earth UTM, with the geodetic and cartesian fixed
  transformations, and Mars sinusoidal; two threads one after the other, the second one's insert deleting the
  first one's copy; then the wrappers deleted from the main thread while it still holds its own copies) runs
  clean under valgrind (`make geocal-check run_test=ogr_coordinate/thread_exit valgrind=t`: 0 errors, nothing
  lost), and so does `ogr_coordinate/threads`. Also from the review: `init` now builds everything into locals
  and sets the members at the end, so a failed load leaves the object as it was (before, `ogr_` was already
  replaced); the `threads` test checks that a thread keeps the same copy while another thread adds its own and
  exits; the release note says that changing the given `OGRSpatialReference` afterwards no longer changes the
  wrapper. Its point that the class became copyable doesn't apply (the copy operations were and are deleted).
  The GDAL 3.10 requirement and the per call clone cost are in `phase8_threading_plan.md` (rules, 8.8).
* Checks: `check_all` on the five builds (the ECOSTRESS archives unchanged), install, installcheck (2122 passed,
  287 skipped), asan (216), and `tsan_check.sh` with twenty-five suites clean. The first full check failed
  `build-werror`: the local `threads` vector in the `threads` test shadowed the test case (`-Wshadow`); renamed.
  The targeted checks hadn't built `build-werror`, which they should.

## Phase 8 step 8.5, group 8: the two `image_coordinate_jac_parm_fd` (2026-11-24)

`phase8_threading_plan.md` step 8.5, group 8 (a6 §2.1).

* `ImageGroundConnection::image_coordinate_jac_parm_fd` and `IgcCollection::image_coordinate_jac_parm_fd`
  changed the parameters through `const_cast` and put them back. Of the plan's two choices, a copy of the
  parameters can't work generically (the image coordinate comes from the object's own state; a copy of the
  object needs 8.7's clone helper), and the exclusive rule was already in the class comments. So the functions
  are no longer `const`: a `const` function stays one 8.6 can mark as shareable, and the `const_cast`s are gone.
  The trampolines and the binding lambdas lose `const` too; python is unchanged. No C++ override outside
  geocal (ECOSTRESS only calls the collection one, on a non-const object).
* Nothing to test for threads: the change is the signature. The existing tests (C++ and python, including the
  python subclass overrides) cover the calls.
* a6's review: no findings (no overrides in geocal, ECOSTRESS or framework; all callers non-const; the binding
  lambdas and the derived classes' member pointers are right). The release note now says to mark an override
  `override`, so one left `const` fails to compile instead of no longer being called.
* Checks: build, check, lint and format; `build-werror` build and check (216); install and installcheck. Committed
  on these (agreed with a6); group 9's full check covers it.

## Phase 8 step 8.5, group 9: `IgcCollectionOrbitData`, `IgcCollectionRollingShutter` (2026-11-24)

`phase8_threading_plan.md` step 8.5, group 9, the last group.

* `image_ground_connection(i)` made the connection for image `i` on first use and kept it in a `mutable`
  vector without a lock (two threads could resize it, or each make its own). First fix: a mutex per collection
  around the fill. a6's review found that this isn't enough: making the connection registers it with the orbit
  (`add_observer`, an unlocked `push_back`), and collections sharing an orbit (`subset()` makes exactly that)
  each have their own mutex. So the plan's other choice, an eager fill: the connections are made in the
  constructor, `add_image`, the `orbit`/`camera` setters and on load (`fill_cache`); `image_ground_connection`
  only reads. No mutex, no `mutable`, and a const call changes nothing, the orbit included. Nothing depended
  on the laziness (the python extension only calls `image_ground_connection`).
* a6's second look: making a connection evaluates the orbit (`orbit_data` at the image time; the rolling
  shutter one at the time table's ends), so it throws for a time outside the orbit, and a lazy orbit (HDF,
  SPICE) reads its data. So: `add_image` and the `orbit`/`camera` setters make the new connections first
  (`make_cache` into a local, then swap), so a throw changes nothing. On load, the maintainer chose (2026-11-24,
  over failing the load or going back to lazy) to keep loading: `fill_cache_on_load` leaves a failed image's
  entry null with the error text, which `image_ground_connection` throws; setting a covering orbit repairs it.
  The load also checks the three lists' lengths (an archive from before the constructor check). A failed
  `IgcRollingShutter` leaves a dead weak pointer in the orbit's observer list (cleaned on its next notify).
* a6's third look: `subset()` is const but makes a collection on the same orbit, whose connections register
  with it, so it is documented (class comments, release note, the 8.6 note) as needing exclusive use like the
  constructors; a lock in `Observable` would be the only real fix. `make_igc` throws for a null orbit or camera
  (before, a crash on use; with the eager fill it would have been a crash at construction). After a load with a
  failed image, the camera setter also throws until the orbit is repaired: the comment says set the orbit
  first.
* `IgcCollectionOrbitData`'s constructor now also checks the time list's length (a6's point 3: `number_image()`
  is the time list's size, so a longer time list read the image and title lists out of bounds; the eager fill
  would have hit it at once). The rolling shutter one already checked all three.
* Tests: `errors` (add_image and the orbit setter throw and change nothing; an archive edited so the orbit
  ends at image 5's time loads, the images after it throw, the orbit setter repairs it; null orbit and camera
  throw), and `threads` (4 threads, two on the
  collection and two on a `subset()` of all its images, the same orbit, from different starting images, check
  the ground coordinate exactly against a serial fixture, and each gets its collection's connection for each
  image). Both suites added to `script/tsan_check.sh`
  (27 suites).
* TSan: against the old `.h` and `.cc` (the first version of the test, one collection), a data race in each
  suite at the `igc_cache` fill; against the mutex version with this test, a race in each suite at
  `add_observer` (`observer.h:166`, from the connection's constructor); the eager version is clean.
* Checks: build, the two suites, lint and format; `build-werror` build and check (216); TSan on both suites;
  then the full check (`check_p85g9.sh`, clean, also covering group 8): `check_all.sh --clean` over the five
  builds all ok, install and installcheck (2122 passed, 287 skipped), ASan (216 of 216), TSan (27 suites) ok.
* a6's three reviews: no objection to the final version; nothing further on 8.5.
* For 8.6 marking: look for other const functions that construct an observer of a shared object (a6).
* Checking from here on (maintainer, 2026-11-24): the full check after each group runs `check_all.sh` without
  `--clean` (incremental builds; the clean rebuilds were about 105 of its roughly 150 minutes). `--clean` only for
  changes to `.am`, `configure.ac`, m4 or the scripts, at the end of a phase step, and before a rifle run. This
  check (the end of 8.5) is clean. ASan and TSan stay separate builds: the compilers refuse both at once.

## The rifle run after Phase 8 step 8.5 (2026-11-24)

`phase8_rifle_results.md` (merged as `c419e594f`), at `0731fe297`, ECOSTRESS `722edbd`. Clean, no code changes:
* build-pixi: C++ 216/216, ECOSTRESS 9 ok, lint clean; pytest 2205 passed, 201 skipped; nothing "Unexpected,
  bad". The 3 "Unexpected, other" are new tests that skip on rifle (two `bug_hunt_fix1` DEM tests, the de_DE
  locale test). `make mypy` clean.
* build-mspi-shared: **the AirMSPI code of 8.5 group 6 compiled the first time with no change**; C++ ok; pytest
  2217 passed with the 3 known preload failures.
* No SPICE meta-kernel failed to load. No new errors from the MSP, SBA, JPL-data or IGC collection tests.
* The downstream search (maia-misc-tools, oco3-level1, use-geocal-skeleton) found nothing.
* Not done: the optional TSan build on rifle (so the MSP and AirMSPI paths haven't run under TSan; the AirMSPI
  classes stay unmarked in 8.6 until they do), and `maintain_1.28` batch 7.

## Phase 8 step 8.6, group 0: clean up before marking (2026-11-24)

`fb5491831`, started while the rifle run was pending. `SensrbCamera`'s dead lazy `max_*` cache removed;
`OrbitCorrection::orb_uncorr` private (release note). Also the 8.6 group plan in `phase8_threading_plan.md`, with
geocal-repo-a6's review (main point: listing members fails open, so group 1 checks the list against what
serialization saves). Checks: affected suites, lint, format, build-werror 216/216.


## Phase 8 step 8.6, group 1: the marking mechanism (2026-11-24)

`0f7d76010`. `ThreadSafety`, `GEOCAL_THREAD_SAFE(C)` (exact dynamic type), `thread_safety_members` and one walk
outside the classes (`thread_safety`, `thread_unsafe_reason` with the path), `parallel_row_blocks_if_safe` with
`ThreadPool::serial_run_count`, and `check_thread_safety_members` (the walk against what serialization saves,
recorded by `GEOCAL_GENERIC_BASE`). No class marked yet. Python: module functions, since a virtual base isn't a
python base. geocal-repo-a6 reviewed it; its point 1 (the helper dereferenced saved pointers after the save, a
possible use after free) is fixed by recording the type when the object is saved. Upstream: `stub_postprocess.py`
skips enum classes, the stub depends on the script (§12).
* The first full `--clean` check failed: 5 clang-tidy errors (most in `generic_object.h`, through every file
  including it), one clang-only `-Wpotentially-evaluated-expression`, and the new test not compiling without
  serialization. My targeted lint hadn't used check_all's `--warnings-as-errors='*'`. Fixed; lesson in §11.1.
* The second: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2126 passed, ASan and
  TSan (28 suites) clean.

## Phase 8 step 8.6, group 2: the orbit, Ipi and IGC classes (2026-11-25)

`d73617468`. Marked OrbitQuaternionList, OrbitArray, OrbitQuaternionListOffset, OrbitOffsetCorrection,
OrbitPiecewiseCorrection, CombineOrbit, TleOrbit, Ipi, IpiImageGroundConnection, CameraRadialDistortion,
GlasGfmCamera, RefractionMsp, MapInfo, the OGR classes, PiecewiseLinear and the value classes (Time,
TimeWithDerivative, AutoDerivative, the frame coordinates, Eci, Ecr). The unmarked bases OrbitCorrection and
ImageGroundConnection list their members; WithParameterNested/Share give a non-virtual helper, since an override
would be ambiguous with ImageGroundConnection's (no unique final overrider in the IGCs that derive from both).
New suite `thread_safety_marking` (in the TSan list).
* geocal-repo-a6's review: the member check exempted members by the test instance's safety, so a forgotten but
  safe member passed. Now exemption is by kind only (fixed value classes, per-call names matched whole), and the
  mechanism test proves a forgotten safe member is reported. Serialization saves everything twice (the
  mark_pointer pass), so the check deduplicates.
* Full `--clean` check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2128 passed,
  ASan 218 passed, TSan (29 suites) clean.

## Phase 8 step 8.6, group 3: the simple classes the proof uses (2026-11-25)

`ac523b6e1`. Marked the classes of `IgcMapProjectedSyntheticFixture`'s graph: `KeplerOrbit`, `QuaternionOrbitData`
(not listing its lazily filled `pos_ci`), `SimpleCamera`, `QuaternionCamera`, `SimpleDemT`, `SimpleDatum`,
`MemoryRasterImage`, `RasterImageMultiBandVariable`, the combined masks, the geodetic converters,
`ConstantSpacingTimeTable`, `VelocityAberrationExact`, `OrbitDataImageGroundConnection`,
`ImageGroundConnectionCopy`; `RasterImageVariable` lists its map, RPC and RSM. None had mutable or static state.
A hammer test uses them from 4 threads at once (TSan). The tests' unsafe examples are now subclasses of marked
classes. Test pitfall: `MemoryRasterImage(src)` with a `MemoryRasterImage` source is the copy constructor, which
drops the RPC/RSM the source's virtual functions return.
* Full incremental check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2128
  passed, ASan 218 passed, TSan (29 suites) clean.

## Phase 8 step 8.6, group 4: parallel `IgcMapProjected`, Blitz check (2026-11-25); step 8.6 done

`439ef4277`. `IgcMapProjected` lost its `mutable` scratch arrays (`ic_line`/`ic_sample` are locals of
`calc_grid`), and gained `read_double_parallel`, which splits rows over the thread pool through
`parallel_row_blocks_if_safe` (IGC and map info), running serially and counting it when either isn't THREAD_SAFE;
the binding releases the GIL. The answers are identical to the serial read for grid spacings 1, 3, 7 and any task
count. Found and fixed a pre-existing bug: the multiband grid fallback looped over the wrong extents.
`GenericObject::thread_safety()` returns NOT_THREAD_SAFE when Blitz++ lacks `BZ_THREADSAFE` (a6's group 3 review),
and the hammer test now also reads blocks of images (a6). `igc_map_projected_synthetic` is in the TSan list (30
suites). Python tests: the parallel read, and a python IGC subclass running serially with the same answer.
* The build was first run as `make -j all geocal_test_all` in one command: ranlib "file truncated" and a stale test
  binary crashing `igc_map_projected/full_res` (the 2026-11-20 race again; now a memory). Build the two targets one
  after the other.
* Full incremental check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2129 passed,
  ASan 218 passed, TSan (30 suites) clean.
* This finishes step 8.6 (groups 0 to 4). Next: 8.7.

## Phase 8 step 8.6: a6's group 4 review, the step-end clean check (2026-11-25)

`f85dd82ea`. a6 found no correctness problem in group 4. Done from its points: `read_double_parallel` splits in
whole rows of grid cells (40 line blocks at grid spacing 100 computed each cell's corners about four times), with a
test counting the IGC calls; `RestoreThreadPool` restores the count it found; the python test sets 4 threads; the
Blitz configure warning says the THREAD_SAFE tests fail without `BZ_THREADSAFE` (shared m4, §12).
* Full `--clean` check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2129 passed,
  ASan 218 passed, TSan (30 suites) clean. Step 8.6 is closed.
* Also `47d2990ff` (and `67f3277c4` on `maintain_1.28`): comments for GDAL 3.13's MiraMonRaster driver, which
  makes update opens of ENVI `*.img` files fail (found in emit; documented, not worked around).
* 8.7's design is decided (maintainer): a loaded object keeps both the file name as written and the resolved path;
  see the plan.

## Phase 8 step 8.7 groups 0 to 2: ArchivePath (2026-11-25)

`2258612be`. `ArchivePath` (Support) keeps a file name as written and as resolved: a relative name is joined to the
directory of the archive being read on this thread (or the current directory), not normalized. Saving writes
`archive_save_path` (cxx_python_rules, §12): the written name if it still names the file from the directory of the
archive being written, else a relative name (weakly_canonical, so symlinks are followed), or the absolute path for a
top-level string write. GDAL names: `DRIVER:"file"rest` resolves the file part; `<` (VRT XML) and other `:` names
aren't paths unless the file exists. Converted: GdalRasterImage, GdalDem, GeotiffFile, VicarFile, VicarLiteFile,
IbisFile (`resolved_file_name(s)` bound). The archive format is unchanged; a string copy now holds absolute names
(test expectations updated). a6's review of the first version (normalization, symlinks, the `:` rule, errors
naming both names, string writes keeping the write directory) is folded in.
* `make update-test-suites` keeps the order (`--no-time`); `update-test-suites-timed` re-sorts.
* Full `--clean` check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2129 passed,
  ASan 219 passed, TSan clean; format and lint (eight `contains`, one const& parameter) fixed afterwards and
  rechecked.
* `multiprocess_cxx_test[spawn]` failed once during development and then passed twice and in this check:
  intermittent, like the SPICE-state ordering failure seen before; watch for it.
* The DirChange in read_file is still there until group 5 (python side). Next: groups 3 and 4 (datums, CartLab text
  file classes, HDF, SPICE, CartLabMultifile, AirMSPI), prepared as a patch.

## Phase 8 step 8.7 groups 3 and 4, a6's groups 0 to 2 review (2026-11-25)

`0d0b19f4f`. The rest of the C++ classes that save a file name: DatumGeoid96, DidDatum, PosExportOrbit,
QuickBirdTimeTable, QuickBird ephemeris/attitude, ArgusOrbit(Data), HdfFile, HdfOrbit, SpiceKernelList
(`resolved_kernel_list`; `kernel_list` by value), SpiceOrbit, CartLabMultifile (`resolved_directory_base`), the
AirMSPI orbit, L1B1 file and IGC collection. `$` names (ISIS) are kept as they are. Build fallout: Landsat7Global
appended to `dirbase` (now rebuilt from the written name); string copies give absolute names (argus_orbit_test, the
ArgusOrbitData smoke entry). SrtmDem/CopernicusDem/TrexDem have unused `dbname, dirbase` members; their directory
is saved by CartLabMultifile. The AirMSPI classes compile here, but their MSPI-Shared parts only on rifle's
`build-mspi-shared`.
* a6 reviewed groups 0 to 2: nothing blocking. Done: `ArchivePath::not_path` (VicarFile instance names); the
  archive base directory is stored absolute, an empty one staying empty (a6's caution: `absolute("")` is the
  current directory), with a test that it is empty after a read. The VICAR RTL's `MAX_FILE_NAME_SIZE` of 250 is not
  a unit name limit (paths of 2042 characters work; the existing 2048 check stays). For group 5: unquoted relative
  subdataset names (`NETCDF:f.nc:var`) are the one case DirChange covered and ArchivePath doesn't (none in the
  golden or ECOSTRESS data); the release note says only the quoted form is resolved.
* Full incremental check: clean on pixi, gcc14, clang, werror and noser, ECOSTRESS 9 ok, installcheck 2129 passed,
  ASan 219 passed, TSan clean (after fixing a `nodiscard` warning in the new test). gcc14 reports 2 baseline
  warnings gone.
* Next: group 5 (python side, cxx_shelve without chdir, removing DirChange).

## Phase 8 step 8.7 group 5: python side, DirChange removed (2026-11-25); archive paths done

`a9d7d06e6`. `read_shelve` no longer changes directory: relative names resolve against the shelve's directory for
.xml, .bin and .json, and a .json `write_shelve` sets the write directory, so names are saved relative to it.
`DirChange` is removed from the rules library (upstream edit, §12). Python has `ArchivePath` (pickled as
`save_name()`) and the write directory functions, and GdalImageGroundConnection, VicarImageGroundConnection,
AirMspiIgc and the memmap wrapper use it. The ECOSTRESS side was `37c889e` (EcostressOrbitL0Fix, on `geocal_2.0`).
* Removing DirChange found files still opened by written name, which no list of saved names showed: VicarLiteFile's
  `MemoryMapArray` and XML sidecars, VicarFile's sidecars, ArgusOrbit's frame reads (now the resolved name). Lesson in
  §11.1.
* a6's item 4 (groups 0 to 2): unquoted relative subdataset names were the one case DirChange covered; the release
  notes say so.
* A python subclass of a C++ trampoline class (an Orbit subclass) keeps its python part in .xml/.bin;
  GdalImageGroundConnection (its own `__reduce__`) keeps only its C++ part there, as before. `archive_path_test.py`
  is built around that.
* Not compiled or run here: the MSPI-Shared parts of the AirMSPI classes from groups 3 and 4, and the
  `air_mspi_igc_collection/empty_base_directory` test. First thing on rifle's `build-mspi-shared`.
* Clean full check (`--clean`): pixi, clang, werror and noser clean, ECOSTRESS 9 ok, format and lint ok, installcheck
  2137 passed, ASan 219 passed, TSan clean. gcc14 failed only `rsm_nitf`: its env's `boost_nitf_rsm` imports the
  source tree python (editable install) with the bindings of an older install, without `ArchivePath`. After
  `make install` in build-gcc14 it passes. This happens whenever the python code uses a new binding: reinstall
  gcc14 after such a check.
* Next: `per_thread_copy` (clearing the write directory), then steps 8.8 to 8.10.

## Phase 8 step 8.7 groups 6-7: per_thread_copy and COPYABLE (2026-11-26); step 8.7 done

`57e1d651a` (with `981c5f03a`, the group 5 follow-up for a6's review: NOT_PATH `ArchivePath` pickling, a relocatable
memmap wrapper). `per_thread_copy(Obj, N)` writes Obj once in boost's binary format, with the write directory
cleared so names are absolute, and reads it back N times; sharing is kept within a copy, none between copies.
`parallel_row_blocks_copied` gives each task Obj (thread safe), its own copy (COPYABLE), or runs serially (counted).
`ThreadSafety::COPYABLE` (`GEOCAL_COPYABLE`) counts as not thread safe in a build without boost serialization, and
`thread_unsafe_reason` says which case it is. No class is marked COPYABLE yet; 8.9 marks the matchers.
* The 8.8 plan was revised after a6's review (update opens bypass the tile store, the GDAL per-dataset side-table lock
  with its run-time conditions, deadlock guards, read_ptr's FlushCache cost); groups 0 to 5 in the threading plan.
* Clean full check (`--clean`): pixi, gcc14, clang, werror and noser clean, format and lint ok, installcheck 2144
  passed, ASan 220 passed, TSan clean. `per_thread_copy` was then added to the TSan suite list and is clean.
* Next: step 8.8, group 0 (baseline timing).

## Phase 8.7 follow-up; step 8.8 group 0: baseline and the read_ptr flush (2026-11-26)

`e859f21b7`: a6's review of groups 6-7 (no bugs). `parallel_row_blocks_copied` makes min(tasks, threads) copies in a
free list (a task borrows one and gives it back, also on a throw), rejects `const T`, and the `GEOCAL_COPYABLE` docs
list what to check before marking a class. TSan clean on the threaded suites.
* 8.8 group 0: a timing program outside the repo (`../geocal-build/phase7/tile_bench/`), 12 cases, 10 rounds, medians
  repeat within 1.5 %. Numbers in the threading plan's 8.8 status.
* It confirmed the suspected `read_ptr` cost: `TiledFile::read_ptr` and `write_ptr` called the virtual `flush()`,
  which for `Gdal` is also `FlushCache`, so every area read dropped GDAL's block cache (a deflate block decompressed
  again per 16 x 16 read). `981c39200` writes back only geocal's tiles: 500 times faster there, 20 times on a strip
  file, other cases unchanged. New test mixing pixel and area writes and reads on a compressed multi block file.
  `make check` 220 passed.
* Next: 8.8 group 1 (the tile store on `TiledFile`).

## Phase 8 step 8.8 group 1: shared tile cache (2026-11-26)

`3118dad98`. `SharedTileCache` (store shared by threads, a loading entry per tile, a front per thread; the first
thread's front in the object, found by the thread pointer register) and `RunSerially`; `TiledFile` takes
`Shared_tiles`, `Gdal` sets it for read only bands. Nothing marked yet.
* `make check` 221 passed (one fix on the way: a non const `Gdal` read through the writable `operator()`, which first
  threw; now a read only reference), installcheck 2144 passed, TSan clean on the shared cache, tiled file, GDAL and
  threading suites (a GDAL internal NITF lock order report suppressed, with the reason).
* **Timing lesson:** comparing a build-pixi library with a separately built reference showed +11 % on cases the change
  doesn't touch. Build both the same way (own prefixes, `ab.sh` alternating); even then layout noise is about +-6 %.
  Lesson for §11.1.
* **Open for the maintainer:** per pixel reads cost 2 to 8 % more against the 5 % criterion. The threading plan's 8.8
  status has the steps and numbers; plan B (front per row) can come in 8.9.
* Next: a6's review; group 2 (GDAL per dataset lock, run time marks).

## Phase 8 step 8.8 group 1 follow-up and group 2 (2026-11-26)

* `d4d87ccfd`, a6's review of group 1: no compare and exchange per read from non owner threads, a pool task never
  owns, the store shrinks back after a threaded call, atomic `number_swap_`. Threaded timing: 4.5 to 6.8 ns per pixel
  from 1 to 8 threads (no contention). Single thread costs 2 to 10 % (layout noise about +-8 %); open for the
  maintainer.
* `a009758d3` and `c8aa77220`, group 2: `gdal_dataset_mutex` (recursive, per dataset, cached in `GdalBase`), taken at
  every GDAL call on a possibly shared dataset; marks at run time for `Gdal` (read only, open, driver not on the deny
  list: VRT, DERIVED, VICAR, HDF4/5, netCDF, KEA, BAG) and `VicarLiteFile` (read only; no mutex needed, every read is
  through the memory map); marked `GdalRasterImage`, `GdalDem`, `GdalDatum`, `DidDatum`, `Rpc`,
  `VicarLiteRasterImage`, `VicarLiteDem`, `MemoryDem`, `DemMapInfoOffset`. Flushing a read only GDAL dataset no longer
  drops GDAL's block cache. Suite `gdal_thread` (marks and hammers).
* Findings: a `GdalDem` height through a UTM map differs by about 1e-11 m between two objects for the same file,
  serially and before 8.8 (8.10 item); a GDAL internal NITF lock order report (suppressed with the reason).
* Checks: `make check` 222 passed, installcheck 2144 passed, TSan clean on the GDAL, VicarLite, tile and marking
  suites, lint clean.
* Next: a6's review of group 2; group 3 (`RasterMultifile`).

## Phase 8 step 8.8 group 3: RasterMultifile (2026-11-26)

`2045a5abe` and the follow-up `7a17f2343` (a6's review), after `9ace14bfc` (VicarOgr's conversions under one mutex,
a6's last group 2 point). `ThreadFronts<F>` taken out of `SharedTileCache`; `RasterMultifile` keeps open files in a
store shared by the threads (opened once, keyed by the file's cell from `file_cell`, which CartLab gives from
`LocationToFile` without opening) and each thread's last files and empty cells in a front. Every open, and the reads of
a file that isn't thread safe in a marked multifile, hold the process wide `serial_io_mutex()`. Marked: the CartLab data
classes by exact class (GDAL always, VICAR when memory mapped), the DEM wrappers, `LocationToFile`,
`ConstantRasterImage`.
* Found on the way: `ConstantRasterImage` unmarked made CartLab's fill tiles serial (+39 % where there was no file, by
  timing); `get_file`'s fill tile shadowing a real file it overlapped, depending on read order (threads disagreeing with
  a serial read on the synthetic SRTM tiles; the old code had it too), so the keyed path opens the cell's own file and
  tries each cell in turn; a6 found a `NoCoverage` regression and the coast (one pixel overlap) slow path.
* Timing (built alike against `921874044`): SRTM about the same serially (-1 %, no file -4 %); threaded 46 to 84 ns
  per height from 1 to 8 threads on 6 cores.
* Checks: `make check` 222 passed, installcheck 2144 passed, TSan clean on the multifile, SRTM, CartLab, Copernicus,
  TREx and tile suites, lint clean.
* Next: a6's re-review; group 4 (`CalcRaster`, an API change reaching ECOSTRESS).

## Phase 8 step 8.8 group 4: CalcRaster; the per pixel cost reduced (2026-11-26)

`140b76aa9` and the follow-up `4187dff04` (a6's review); ECOSTRESS `c2156b2` on `geocal_2.0`. `calc(Lstart, Sstart)`
filling the protected `data` became `calc(Lstart, Sstart, Res)` (an API change, release note with both signatures):
24 geocal subclasses converted by a script (body only), PanSharpen and IgcMapProjectedMultiBand's helpers by hand.
Python subclasses unchanged (the trampoline points `data` at the array during the python `calc`). A class marked
thread safe (decided at the first read) shares its tiles (`SharedTileCache`), each tile calculated once; others keep
their own, and stay unmarked afterwards (a6). Marked: `IgcMapProjected`, `RasterAveraged`,
`AveragedImageGroundConnection`, `ImageMaskAveraged`.
* The maintainer asked to cut 8.8's per pixel cost and accepted up to about 10 %: a last hit check and inline front
  entries in `SharedTileCache` (`c05d5347b`) took the pixel hit from +10 to +15 % to +0.3 to +2.7 % against the library
  before 8.8; a column order (miss heavy) read stays +11 %. Plan B (a per row front) is to be tried and evaluated in
  8.9 (maintainer).
* Findings: nanobind refuses a nested call of the same python override on one object (an error, which covers a6's
  reentrancy worry); `IgcMapProjected`'s per pixel read was never parallel (only `read_double_parallel`), so the
  tile load under `RunSerially` costs nothing; moving the serial read out of line cost +9.6 % until made inline again.
* Checks: `make check` 222 passed (ECOSTRESS compiled), installcheck 2144 passed, TSan clean, lint clean.
* Next: group 5 (profile items), then the 8.8 close (rifle list, §11.1, full clean check).

## Phase 8 step 8.8 group 5 and the step close (2026-11-26)

`d79f678ca`: timing a threaded `IgcMapProjected` (no profiler on frenchpeas; scaling with parts swapped for simple
stand ins, then each per pixel call alone) found two per pixel `shared_ptr` copies of shared objects
(`IgcMapProjected`'s IGC accessors, `QuaternionOrbitData::position_cf`), now taken once per call: `image_coordinate`
1.10x to 1.95x at 2 threads. The listed profile items are left for 8.9 with `perf`. `90a1624ee`: §11.1 lesson (threading
a per pixel path), the 8.8 rifle list and the fork list as built.
* Step 8.8 in commits: `981c39200` (read_ptr flush), group 1 `3118dad98` and `d4d87ccfd`, `c05d5347b` (last hit,
  inline front: the per pixel cost to about 0 on hits; up to 10 % accepted by the maintainer), group 2 `a009758d3`,
  `c8aa77220`, `9ace14bfc`, group 3 `2045a5abe`, `7a17f2343`, `44f787e36`, group 4 `140b76aa9`, `4187dff04` (ECOSTRESS
  `c2156b2`), group 5 `d79f678ca`.
* Full `--clean` check for the step end running (`check_p88.sh`); results next entry.
* Next: step 8.9 (algorithms; the maintainer asked to try a per row front and evaluate it).

## Phase 8 step 8.8 done (2026-11-26)

`ec4c4314c` (a6's group 5 review: image size taken once per call in `IgcMapProjected`, a split line replacement the
script had missed, an `Exception` on a null image or mask, the base `ImageGroundConnection::number_line` and
`number_sample` one copy each, a comment on `QuaternionOrbitData`'s `position_cf` use). Full `--clean` check at
`ec4c4314c` (`check_p88.sh`): the five builds (pixi, gcc14, clang, werror; noser C++ only) build and pass 222/222
suites, warnings 0 new, golden and ECOSTRESS archive ok, format, names and lint ok; installcheck 2145 passed, 287
skipped; ASan 222/222 with no sanitizer report; TSan ok on every threaded suite. Step 8.8 is done.
* `perf` for 8.9: not on frenchpeas; conda-forge's `linux-perf` runs through `pixi exec --spec linux-perf perf`
  (a temporary env, the geocal env untouched; user space only, `perf_event_paranoid` 2).
* Next: step 8.9, first the per row reader the maintainer asked to try, and a `perf` profile of the threaded
  `IgcMapProjected` (1.2-1.5x at 2 threads with GDAL files and the UTM map).

## Phase 8 step 8.9, first part (2026-11-26)

* `b6e1f34eb`, `cb4029d10` (a6: a planetary `surface_point` must call the virtual `height_reference_surface`): a
  `perf` profile (`pixi exec --spec linux-perf perf record --call-graph dwarf`; the library has no frame pointers) of
  the threaded `IgcMapProjected` found per pixel contention in UTM conversions. `OgrWrapper::coordinate` converts
  without making an `OgrCoordinate` (no `shared_ptr` copy per point); `DemMapInfo::surface_point` looks up a point
  already in the DEM's projection from its own coordinates (new virtual `CoordinateConverter::native_coordinate`).
  `IgcMapProjected` 1 thread 0.38 -> 0.26 s, 8 threads 0.10 -> 0.075 s. Left: GDAL's global lock in
  `OSRGetProjTLSContext`, one transform per pixel (would need PROJ called directly).
* The per row reader (plan B), tried and kept by the maintainer: `2a76bba91` (`RasterImage::reader`,
  `TiledFileBase::reader`, `SharedTileCache::Reader`, `bilinear_interpolate.h`; `IgcMapProjected`), `644496064`
  (`GeometricModelImage`, -35 % / -27 %), `d68b40462` (a6's documentation notes), `0014faa47` (`SubRasterImage`,
  shared tiles `CalcRaster`, readers `final`; a6: no findings). A GDAL image interpolation 40 -> 14 ns on the owner
  thread, 57-90 -> 14-28 ns on workers; `MemoryRasterImage` +0.5 ns; `IgcMapProjected` within noise (A/B of builds
  made alike, bench-ref4/new4).
* `3e5814c12`: handoff for a rifle run now rather than at 8.10 (maintainer), `phase8_rifle_handoff2.md`.
* Benchmarks in `phase7/tile_bench`: `reader_bench.cc`, `geomodel_bench.cc`, `igcmp_thread_bench.cc` (grid argument),
  `ab4.sh`.
* Next: ray casting. `ray_cast_ground_coordinate` (C++) is used only by tests; the real work is python's
  `ray_caster_project`, already split over a process pool. A caster carries its starting distance guess from line to
  line, so a split run matches a serial one only to the intersection resolution (as the process pool already does).

## Phase 8 step 8.9, ray casting (2026-11-26)

* `0dd5b3508`: `RayCasterResampler::ray_cast_step(Res, Number_task)` casts in parts in the `ThreadPool` (new virtuals
  `RayCaster::subset`, `position_step`, `subset_thread_safety`, which `IgcRayCaster` implements), with the GIL
  released; python `ray_caster_project(..., number_task=1)`. A part starts its distance guess fresh, so parts differ
  from a serial run by up to one map pixel near pixel edges (tests allow 1 % of entries). `ray_caster_project`
  0.24 s -> 0.15 s (2 threads) -> 0.10 s (4 and 8). `ray_caster_resampler` is in the TSan suites (now 34).
* `2e1f48a50` (a6's review): a subset copies the parent's settings through a private constructor (the public one
  recomputed the subpixel counts from the intersection resolution, which threw or ran out of memory for a coarse map
  with a fine intersection resolution); a map that isn't thread safe also sends the cast down the serial path.
* `560849c17` (a6, an older bug): the four `IgcRayCaster` setters sized the cache for one line, so with
  `Number_line_framelet` above 1 only the first line of each framelet was cast after a setter call. Release note
  under the bug fixes.
* Next in 8.9: loops over `IgcCollection`s, then tie point collection (its loop is python, `tie_point_collect.py`).

## Phase 8 step 8.9, SBA, tie points, rifle merge, EMIT VRT fix (2026-11-26)

* `e5b9a4fcf`, `1717c4fa1` (a6): the SBA's collinearity equations and jacobian in C++
  (`TiePointCollection::collinearity_residual`, `collinearity_residual_jacobian`), in the pool when the collection is
  thread safe; bit for bit the old python's. 27324 locations: 2.97 s -> 1.43 s serial -> 0.53 s at 8 threads.
  `IgcArray`, `IgcCollectionOrbitData`, `IgcCollectionRollingShutter` marked.
* `eb4c534c5`, `0c13265de` (a6: no defects): tie point matching in one C++ call (`image_to_image_match_all`), in the
  pool; the matchers' scratch made locals; matchers, the two `ImageToImageMatch`es, `RpcImageGroundConnection`,
  `MapInfoImageGroundConnection` marked. Tie points identical to point by point.
* `2166a8874`: rifle results after 8.8 merged (clean; AirMSPI empty base directory fix). `f6da172d7`: its TODO,
  `DatumGeoid96` through `VicarLiteRasterImage`, so the default `SrtmDem` is thread safe.
* `f86617b37`, `906b39a26`, `015118e05`: EMIT's `geocal-cartlab-subset-fix` merged (GDAL >= 3.10 reads VRT sources in
  threads; the VICAR plugin isn't thread safe; `create_subset_file` failed or silently gave wrong pixels). Fix: a
  `CPLConfigOptionSetter("VRT_NUM_THREADS", "1")`, test with 2000 x 2000 BASIC tiles. Also on `maintain_1.28`
  (`5e682b843`, `fc53baf0b`, `0f9ce977a`). ECOSTRESS (GDAL 3.11.5) affected too; it uses `VRT_NUM_THREADS=1` for now.
  vicar-gdalplugin fixed on its local branch `rtl-thread-safety` (`d271dac`, a process wide RTL mutex; not pushed or
  packaged). `38fdedfd7`: `claude_notes/gdal_3_10_to_3_13_review.md`, the GDAL 3.10 to 3.13 changelog review.
* Open, for the maintainer: VRT_NUM_THREADS=1 process wide in `GdalRegister::gdal_register()` (unless set).

## Phase 8 step 8.10, the close before the rifle run (2026-11-27)

* `236384d50`: `VicarFile`'s RTL calls hold `serial_io_mutex()`; TSan found the lock order inversion with
  `VicarOgr`'s conversion mutex, fixed by taking both together. `20f0c55ae`: the evaluation's 3.5 rewritten for
  nanobind. `30e0e629f`: thread safety comments match the marks (3 wrong, 54 missing); fork rules (evaluation 3.9).
  `340e80649`: release notes overview. `fed76e186`: plan 11.1 lessons.
* Environments: vicar-gdalplugin 1.14 (`3c1a941ba`, `f41333767`; gcc14 has a source build, osx stays on 1.13).
* Full check at `fed76e186` (`check_p810.sh`, clean): five builds ok, installcheck 2152 passed, ASan 222/222, TSan 42
  suites clean. Handoff: `phase8_rifle_handoff3.md`.
* Memory sweep done (frenchpeas facts trimmed to what CLAUDE.md lacks; env package update; no rm in bash -c).

## Phase 9, the wheel (2026-11-27)

Done while rifle runs the Phase 8 close; the status block under Phase 9 in the plan has the commits. In short: a
`--without-carto` build passes; `make wheel` gives one 74 MB manylinux_2_28 wheel (own repair script: hashed library
names, renamed gcc 16 `libstdc++`, `STB_GNU_UNIQUE` made global, GDAL/PROJ data and plugins); it passes the python
tests in a bare AlmaLinux 8 container with matplotlib and scipy imported first (1958 passed, 0 failed);
`check_all.sh --wheel`. Found on the way: `import geocal` needed `AFIDS_VDEV_DATA` and `SPICEDATA` (binding defaults
made at import); `tabulate` and `jsonpickle` undeclared; programs installed non executable by pip.

## Phase 8 done (2026-11-27)

The closing rifle run (`phase8_rifle_results3.md`, merged `2683637e1`) was clean: both builds 222/222, pytest nothing
unexpected, TSan 42/42, plugin 1.14 right under GDAL's threaded VRT reads (EMIT's data), a threaded `IgcMapProjected`
over the default `SrtmDem` exact (0.19 s serial, 0.03 s at 8 threads). Not done there: timing `tie_point_grid` and an
SBA step on a real collection.
