# Tools for Phase 10: finding the remaining bugs

The plan is `claude_notes/bug_finding_plan.md`; findings go in
`claude_notes/bug_hunt_findings.md`. Nothing here is installed or run by
`make check` or `make installcheck`. The tools read the library, they never
change it.

Results and scratch files go to `$BH_WORK` (default
`../geocal-build/bug_hunt`), never into the source tree. After a run,
`git status` must show `unit_test_data` unchanged.

## Running things

| Script | Runs the command with |
|---|---|
| `py.sh CMD...` | geocal 2.0 as installed in `build-pixi` |
| `asan.sh CMD...` | the sanitizer build (`build-asan/inst`, ASan and UBSan); a report aborts the process |
| `py128.sh ARGS...` | python with geocal 1.28 (SWIG); the arguments go to python |

All three start from a clean environment (CLAUDE.md, "other pixi envs"), and
run in `$BH_WORK/work` unless `BH_CD` names another directory. They set
`GDAL_PAM_ENABLED=NO` so a probe leaves no `.aux.xml` beside a test file;
`BH_PAM=YES` turns that off (a NITF file keeps its RPC there). `env.sh` has
the paths; each can be set in the environment (`GEOCAL_BUILD_ROOT`,
`GEOCAL_128_ENV`, `GEOCAL_128_INSTALL`, `GEOCAL_128_SRC`). Give a script by
its full path: the current directory is the scratch directory.

    ./py.sh python $PWD/factory_index.py
    ./py128.sh $PWD/factory_index.py

## What is here

| File | What |
|---|---|
| `factory.py` | Real objects of the bound classes, the same code under 2.0 and 1.28: `instances(name)` and `instance(name)`. From the golden archives, the python tests' table of constructor calls (`python/tests/swig_smoke_table.py`; under 1.28 the table of the tag `swig-final`), `BUILD` in the file (more objects where a class has modes), and the properties of all of those |
| `factory_index.py` | Finds which class can be had from which object, once per version, and reports the classes with no object. **Run it again after changing `factory.py`, the table or the golden archives** |
| `typed_drv.py`, `typed_one.py` | The degenerate argument probe: every constructor, method and setter called with arguments of the types its signature names, one argument at a time made degenerate. Finds crashes on invalid input. With `BH_DROP_ROOT=1` (`asan.sh env BH_DROP_ROOT=1 python typed_drv.py --asan`) every object taken from another object is used after that other is gone: a crash the plain run doesn't have is an object pointing into a parent nothing keeps alive. `--asan` for the sanitizer build |
| `oracle_drv.py`, `oracle_one.py`, `oracle_report.py` | The oracles of step F5, no arguments needed: every property and no-argument method of every factory object is read, and has to be the same read twice, from a pickled copy, from another process, and (for each settable property) from an object set after its first read, the pickled copy of that, and a fresh object set before any read. `oracle_report.py DIR` lists the differences of one run; `oracle_report.py DIR20 DIR128` compares the observations of two versions. One process per class; a call that crashes or runs over `BH_TIMEOUT` goes on a skip list and the class runs again, at most `BH_RETRY` times and `BH_BUDGET` seconds, after which it is reported UNFINISHED. `BH_JOBS` processes. **Run it under `timeout`**, so the run ends by a known time. `asan.sh python oracle_drv.py` for the sanitizer build, `BH_DROP_ROOT=1` as for the typed probe |
| `oracle_args.py`, `oracle_args_report.py` (`BH_ORACLE=args` to `oracle_drv.py`) | The same for methods with arguments. Under 2.0 a plan is made per object: for each overload, argument values by type from named recipes (values made from the object itself, such as its own ground point, or a pool object of the class), keeping the calls that return and don't change the object. The plan is replayed twice, on a pickled copy and in reverse order, and each value is compared with the value of its `_with_derivative` form. The 1.28 and sanitizer runs replay the 2.0 plans; `oracle_args_report.py DIR20 DIR128` compares the results |
| `oracle_one_diff.py`, `typed_one_bases.py` | Helpers: the comparison with a tolerance, and the subclasses of a class by its C++ bases |
| `conform_drv.py`, `conform_one.py`, `conform_report.py`, `conform_accepted.tsv` | The conformance checks of step F4: one check function per interface (`Camera`, `Orbit`, `TimeTable`, `ImageGroundConnection`, `IgcCollection`, `WithParameter`, `RasterImage`, `Dem`, `Datum`, `CoordinateConverter`, `MapInfo`, and once each for `Time`, `AutoDerivativeDouble` and the Earth coordinate classes), run on every factory object whose class has the interface, with input made from the object. `conform_drv.py` runs one process per class (`BH_JOBS`, `BH_TIMEOUT`; `BH_CHECK` for one interface) into `$BH_WORK/conform`; `conform_report.py DIR` prints the failed checks (`--raised` the calls that raised, `--all` everything) and counts per check. A failure that was read and is the test object's, not the library's, goes in `conform_accepted.tsv` with its reason and is then counted, not printed. To add a check: a function `(object, result, label)` and a line in `CHECKS`; to add an object the factory lacks: `EXTRA` |
| `conform_files.py` | The F4 checks that write files (in the scratch directory): every element type and driver written and read back, multiband files, and one file read with other tile sizes |
| `misc_one.py` | Per class: hash, attributes, weak references, copy, `==`, subclassing. Run under both versions and compare |
| `cmp.py` | Small programs run under 2.0 and 1.28, the results side by side. A program still running after `BH_TIMEOUT` seconds (300) is killed with its whole process group and shown as TIMEOUT |
| `cxx_suites.sh MODE` | The C++ test suites of a build, each in its own process and scratch directory: `valgrind`, `vgleak`, `fptrap` (floating point traps, with `fptrap.c`), `random`, `plain` |
| `pytests.sh NAME` | The python tests as `make installcheck` runs them, in a changed environment (`BH_LOCALE`, `BH_ENV`, `BH_UNSET`, `BH_TMP`, `BH_RUNDIR`), with its own temporary directory |
| `api_dump.py`, `api_compare.py` | What the bindings expose in each version (names, argument names, defaults), compared with each other and with the headers through doxygen's XML: unbound overloads, changed defaults and signatures |
| `expected_changes.py [BASE]` | The test hunks since a commit where an expected number or text, a check or an xfail changed (not a changed test input), for reading |
| `extra_warnings.py [FLAG ...]` | Compiles every library file again with warning flags the build doesn't use (or `-fanalyzer`), object to `/dev/null`, and lists the distinct warnings. `BH_ONLY` (a regular expression) picks files, `BH_RAW` (a directory) keeps each file's whole output; pass both inside the clean environment: `py.sh env BH_ONLY=... python extra_warnings.py` |
| `serialize_members.py` | Step F3: the data members of every serializable class against the names in its `serialize` body; lists the members not saved, for reading |
| `bin_help.py`, `bin_usage.py`, `bin_compare.py` | Step F8: `--help` of every program of `python/bin`; the options in each usage text against the options the code reads; and small runs of the programs (`py.sh python bin_compare.py OUT.json`), the files they make read back and summarized, then `bin_compare.py --compare A.json B.json` for two versions or two environments |
| `tests_check.py` | Step F10: reads the test sources and lists the tests with no check, the C++ early returns, the skips and xfails, and the loose tolerances |
| `mutate.py SRC BUILD OUT.tsv N FILE...` | Step F10: mutation testing of C++ files, in a scratch worktree with a build of its own (never the main tree or a shared build): N one line changes per file, each built and run through `make check`; KILLED, SURVIVED or NOBUILD per change. About two and a half minutes a change. **Run it under `timeout`, in the background** |
| `pymutate.py COPY COV.json OUT.tsv N FILE...` | The same for `python/geocal`, on a copy put first on `PYTHONPATH`, only on lines the coverage report says a test runs; the whole python test suite per change (up to six minutes for a survivor) |
| `env_compare.sh OLD NEW [OUT]`, `spice_numbers.py`, `env_char.py` | For an env update (`claude_notes/third_party_testing_plan.md`, section 4): the same operations in two build directories that each have their own pixi env and geocal installed at the same commit (`env_compare.sh build-pixi build-envnew`): numbers through CSPICE, the program runs of `bin_compare.py`, the file checks of `conform_files.py`; prints SAME or the differences. About four minutes. It is the start of step F14's characterization suite, not the whole of it (no large files, no PROJ grid of points, no HDF) |
| `damage.py [reader ...]` | Step F7: damaged copies of the test files and of strings made from real objects (archives in XML and binary, time strings, the RSM TREs, the `PosCsephb` and `AttCsattb` DES, VICAR, IBIS, GDAL, HDF, the MSPI configuration, QuickBird, DPREP and the metadata readers in python) given to the reader, each in a forked child with a time limit: cut short, numbers replaced by extremes, counts changed, bits flipped. `asan.sh python damage.py`; `damage.py --report DIR [--ok] [--exc]` counts the outcomes and lists the crashes and hangs by place; `py.sh python damage.py --case READER SOURCE CASE` writes one damaged file and reads it, for a finding's program. To add a reader: a line in `READERS` |
| `fuzz_build.sh`, `fuzz_target.cc`, `fuzz_seeds.py`, `fuzz_run.sh SECONDS TARGET...` | Step F7.2: libFuzzer. `fuzz_build.sh` builds the library with coverage, address and undefined behaviour checks in `$BH_WORK/fuzz/build` (clang, no bindings) and links the harness statically (otherwise the env's own `libgeocal` is loaded and the fuzzer sees nothing); `fuzz_seeds.py` writes the starting inputs from `damage.py`'s sources; `fuzz_run.sh` runs targets `BH_JOBS` at a time, failing inputs in `$BH_WORK/fuzz/out/TARGET/`. Targets (`FUZZ_TARGET`): time strings, the eight RSM TREs, the two DES, XML and binary archives. One input again: `py.sh env FUZZ_TARGET=x $BH_WORK/fuzz/build/fuzz_target FILE` |
| `large_file.py` | Steps F7.3 and F14 T4: 70,000 x 70,000 sparse BigTIFF and VICAR files with marks on both sides of pixel index 2^30, 2^31 and 2^32, read and written by every route (105 MB of real disk) |
| `fault.py [suite ...]` | Step F9.1: `strace` makes one system call on one file fail under the C++ test suites (full disk, I/O error, no permission, too many files), one run per file, call and error; `--report DIR` groups the results |
| `full_disk.py`, `runout.py`, `env_probe.py` | Step F9: the writers under a file size limit (a full disk without `strace`); descriptors and memory over 20,000 opens, and objects held until opening fails; each environment variable the library reads set wrongly six ways |
| `without_builds.sh [NAME ...]` | Step F9.3: the configure options no build directory uses (`nospice novicar nohdf5 nohdfeos noplugin nobindings`) and a `make dist` tarball, each built and tested in `$BH_WORK/without/NAME`. Run through `py.sh`, which sets `GDAL_PAM_ENABLED=NO`; the script unsets it, since `gdal_raster_image/nitf_driver_round_trip` needs the `.aux.xml` (finding 89, P16 S57) |
| `tier_a.py` | Step F14 T1 and T2: generated files with exact truth (11 ways of writing by pixel type, mosaics with a tile missing), read by 7 routes several times with every pixel compared, and the number of threads before and after each read |
| `match_truth.py`, `feature_truth.py`, `resample_truth.py`, `sba_truth.py` | Step F4b: the matchers, the feature detector, the projection and resampling classes, and tie point collection with the bundle adjustment, each on images made from a function known everywhere, so the right answer needs no reference data. `match_truth.py` also runs under `py128.sh`. `BH_SMOOTH=1` (a scene with little texture) and `BH_RELIEF=1` (hills and a side look) change the world |
| `trampoline_probe.py` | Plan §8.4: for each class python can subclass, a subclass that passes every function the trampoline dispatches on to a real C++ object, used by C++ code and compared with the real object; lists the override names C++ reached and those nothing called |
| `known_bugs.tsv` | The bugs already found and fixed, each with its fix commit and the steps that ought to find it: for testing a new method before trusting it (plan §3 rule 5) |
| `risk_map.py` | Ranks the source files by uncovered lines, change since `swig-final` and earlier findings |
| `findings/` | One small program per finding, named by the finding's number |
| `candidates/` | One small program per candidate of the findings file's §2.1 (something seen by reading), named by the candidate's number: it prints what the code returns and what is right. A confirmed one is referred to from its finding |

## Testing a method on a known bug

    git worktree add ../geocal-build/bug_hunt/wt HEAD
    cd ../geocal-build/bug_hunt/wt && git revert -n <commit from known_bugs.tsv>

Then build that tree in its own build directory (not one of the shared
`build-*` directories) and run the method against it. Where a commit fixes
several things, take back only the hunk for the bug. Remove the worktree
afterwards (`git worktree remove`).
