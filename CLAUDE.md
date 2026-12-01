# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Git Workflow

**IMPORTANT: Claude should NEVER commit or push git changes directly.**

When making changes to the repository, Claude should:
1. Make the requested code changes
2. Stage files with `git add` 
3. **Stop before committing** - The user will manually review and commit

The user retains full control over commit messages and timing.

## Documentation Practices

### Planning and Analysis Documents

Store planning documents, analysis notes, and technical discussions in the `claude_notes/` directory. This keeps detailed design work separate from code and provides a reference for future sessions.

Examples:
- `claude_notes/parallel_test_execution_plan.md` - Detailed analysis of approaches to parallelize unit test execution
- Future planning documents, architecture analysis, investigation notes

When completing substantial planning or analysis work, save it to a markdown file in `claude_notes/` for future reference.

## Project Overview

GeoCal is a C++ library with Python wrappers for map projection, geometric calibration, and simultaneous bundle adjustment (NPO 20999). The core is a C++ library with Python bindings written with nanobind. Most user-facing programs are written in Python.

## Build System

GeoCal uses GNU autotools (configure/make). The standard build workflow is:

```bash
# Configure (run from a separate build directory)
../geocal-repo/configure --prefix=/path/to/install

# Build and test
make -j 20 all                # Compile everything
make -j 20 check              # Run C++ unit tests
make install                  # Install (cannot be parallelized)
make -j 20 installcheck       # Run Python tests (requires install)
```

**Important**: Python tests can only run after `make install` because they require the installed Python module.

### Development Build Options

- `--enable-maintainer-mode`: Auto-regenerate configure/Makefile.in when .am files change
- `--enable-debug`: Build with debugging symbols and extra checks (disables optimization)
- `--without-documentation`: Skip doxygen generation during development builds
- `--enable-python-editable-mode`: `make install` installs the python code in `python/` as an editable pip install (`pip install -e`) instead of copying it. Can also be selected for a single run with `make install PYTHON_EDITABLE_MODE=t` (use `PYTHON_EDITABLE_MODE=` to force a normal install when configure enabled it). The python bindings (`geocal_cxx/_bindings.so`) are always a full install. The source tree must stay in place. See `claude_notes/python_editable_install_plan.md`.

### Test coverage

`make coverage` (inside the pixi env) runs `script/coverage.sh`, which builds a separate `-O0 --coverage` build in
`../build-coverage` (about 11 GB), runs the C++ and Python tests, and writes `coverage/summary.md`,
`coverage/html/index.html` and `coverage/uncovered/` (per file line ranges no test runs) there. The C++ tests take
about 20 minutes at `-O0`. See `claude_notes/test_expansion_plan.md` (Phase T).

### Running Single Tests

**C++ tests** (Boost Test framework):
```bash
make -j 20 check                                   # Each suite is its own TESTS entry, run in parallel
make check TESTS=cxx_test/image_coordinate.cxxtest # Run one suite through the harness
make recheck                                       # Rerun only the suites that failed
./geocal_test_all --run_test=image_coordinate              # Run a suite directly
./geocal_test_all --run_test=image_coordinate/basic_test   # Run single test
gdb ./geocal_test_all                                      # Debug (it's linked -no-install, not a libtool wrapper)
```

- The harness writes a log per suite, `cxx_test/<suite>.log`, plus `test-suite.log`.
- Each test case runs in its own directory, `test_runs/<suite>/<case>/` in the build directory, which `GlobalFixture`
  empties first and keeps afterwards (look there for a failed test's files). Tests write to relative `test_out/...`
  paths there, and must not read files another test case wrote: write them in the test case itself.
- The suite list is generated and committed, `lib/test_suites.am`. After adding a test suite, run
  `make update-test-suites` (about a minute; `make check` fails until you do). It builds `geocal_test_all` first,
  without `-j`, so after a source change build first (`make -j 12 all`, then `make -j 12 geocal_test_all`, two calls)
  or it compiles the library one file at a time, hours for a header change. It adds new suites and keeps
  the order of the others; `make update-test-suites-timed` reorders the list longest first (a commit of its own).
- `ecostress_archive_check` is a separate test program, also run by `make check` (and alone by
  `make ecostress-archive-check`). It reads real ECOSTRESS archives (`unit_test_data/golden/ecostress`, see the
  README there) and compiles the ECOSTRESS C++ library from `../ecostress-level1` if configure finds it
  (`--with-ecostress-source`) **and it is on its `geocal_2.0` branch** (the `master` branch is for geocal 1.x).
  Without that source it is reported as SKIP, which is expected. All 21 ECOSTRESS library sources are compiled,
  so a geocal API change that breaks one fails the build: fix it in ECOSTRESS, on that branch, in the same
  session (commit there, don't push; see "The ECOSTRESS C++ library" in the modernization plan).
- `make geocal-check` builds and runs only the C++ tests, the same way; with `run_test=...` (or `valgrind`, `gdb`,
  `log_test`) set it runs the whole program through `lib/test_all.sh` instead.

**Python tests** (pytest):
```bash
cd python
pytest -n 10 tests                          # Run all tests (parallel)
./test.sh tests/unit/tie_point_collect_test.py  # Run single test
```

The `test.sh` script puts `python/` in PYTHONPATH and adds useful pytest options.
Always pass it a test path; with no path it collects from the whole `python/` directory.
Test fixtures and `require_*` skip markers live in `tests/fixtures/` (e.g., `require_check.py`).
Don't pass `-p no:warnings` to pytest; that changes how pynitf handles its TRE warnings and makes a few NITF tests fail.
`pytest-randomly` is in the env, so tests run in a random order: pass `-p no:randomly` for the file order (as
the rifle runs and comparisons do), or rerun a failing order with the seed pytest prints
(`-p randomly --randomly-seed=N`).

## Code Architecture

### Library Structure

```
lib/
├── GeoCalCore/          # Core library classes
│   ├── Support/         # Low-level utilities (Time, coordinates)
│   ├── Interface/       # Abstract base classes (Camera, RasterImage)
│   └── Implementation/  # Concrete implementations (GdalRasterImage)
├── CartLab/             # Legacy cartography lab classes (mostly for backwards testing)
├── Msp/                 # The MSP python module (msp_cxx), rifle only
├── Mspi/                # MSPI-specific classes
└── Oco3/                # OCO-3 specific classes

python/
├── bin/                 # Python executables
├── geocal/              # Python-only code (not wrapped from C++)
└── tests/               # Python tests (unit/, bintest/, fixtures/)
```

The division between Support/Interface/Implementation is somewhat loose - it's mainly for organizing source files to avoid hundred-file directories.

### Python bindings (nanobind)

- C++ classes are exposed to Python through nanobind, in the extension module `geocal_cxx._bindings`
  (`from geocal import ...` re-exports it). Each header with python bindings has a binding file next to it
  (`camera.h` → `camera_nb.cc`), listed in `NB_SRC` in the directory's `.am` file; its `init_camera(m)` is
  declared and called in `lib/geocal_nb_init.cc` (a class after its nanobind base).
- The rules library, `cxx_python_rules/` (from cxx-python-skeleton): the type casters (blitz arrays ↔ numpy,
  `std::array`, `shared_ptr`), `cxx_python_rules_nb.h` helpers (`printable`, `pickle_serialization`,
  `register_type`, `cxx_bases`), trampolines for python subclasses (`NB_TRAMPOLINE`), and the stub generation.
  Docstrings come from the doxygen comments.
- nanobind has single, non virtual inheritance only: a virtual or second C++ base isn't a python base
  (`isinstance` is `False`). Record it with `cxx_python_rules_nb::cxx_bases` so the stub lists it.
- Almost all classes derive from `GenericObject` and `Printable<T>` to enable:
  - Automatic casting to correct types in Python (`register_type`)
  - Printing via `__str__` (maps to C++ `operator<<`)
  - Serialization support (pickling through Boost serialization)
- Old pickles and `.json` shelves naming `geocal_swig` (geocal 1.x) still load through the small
  `python/geocal_swig` package.

### Key Dependencies

**Required:**
- Boost ≥ 1.84
- Blitz++ ≥ 0.9
- Eigen ≥ 3.4 (header only, with its `unsupported/Eigen/NonLinearOptimization`; replaced GSL in 2.0)
- pocketfft (header only, vendored in `thirdparty/pocketfft`; replaced FFTW in 2.0, Phase 7a.2)
- CSPICE (shared library version)
- GDAL
- Python ≥ 3.13
- nanobind 3.1 (unless configured `--without-python-bindings`)

**Optional but commonly used:**
- VICAR RTL & GDAL Plugin
- HDF5, HDFEOS5
- Doxygen (documentation)

## File Naming Conventions

- C++ implementation: `foo_bar.cc` / `foo_bar.h`
- C++ tests: `foo_bar_test.cc`
- Python bindings: `foo_bar_nb.cc`
- Python tests: `foo_bar_test.py`
- Autotools fragments: `foo_bar.am`

## Code Style and Tools

### Python

- Use **ruff** for formatting and linting:
  ```bash
  ruff format .      # Format code
  ruff check .       # Run linter
  ```
- Ruff warnings can be silenced in `pyproject.toml` to reduce noise
- **Type hints** are used as documentation, not strict contracts:
  - Add hints where they clarify intent
  - Don't aim for full mypy compliance
  - Duck typing is acceptable even if hints suggest otherwise
- **mypy**: run `make mypy` from `python/` (`PYTHONPATH=$(PWD) mypy --disallow-untyped-defs geocal`, then the python programs in `bin/` with `--scripts-are-modules`, untyped functions allowed there; settings in `python/pyproject.toml`). It passes cleanly, including `--disallow-untyped-defs` (mypy 2.4.1, python 3.14; clean again with the nanobind stubs 2026-11-17); keep it that way, so new functions need type hints. It needs the installed `geocal_cxx` stub, so run it after `make install`. Type hints are documentation: for pynitf/osgeo objects (no stubs, so `Any` to mypy) still use the real class name, and use `typing.TYPE_CHECKING` imports for names only needed in annotations (with `from __future__ import annotations`).
  - **`geocal_cxx` typing**: `make` generates `geocal_cxx/_bindings.pyi` with `nanobind.stubgen` (rule in `cxx_python_rules/nanobind/nanobind.am`), with real signatures from the bindings, and `cxx_python_rules/nanobind/stub_postprocess.py` finishes it: the C++ bases nanobind can't have (a virtual or second base, recorded with `cxx_python_rules_nb::cxx_bases`; `GenericObject` for every registered class), so mypy follows the C++ hierarchy although `isinstance` with those bases is `False`; the methods geocal's python adds to the bound classes (it imports `geocal` to find them, `NB_STUB_PYTHON_MODULES` in `lib/lib.am`); a `Vector_X` parameter also taking a sequence of `X`; and the types of the properties that dispatch through `_v_NAME` methods. The stub is remade when `python/geocal/*.py` changes. A value typed as a base class whose subclass attribute you use (e.g. `igc.ipi.orbit.orbit_underlying`) needs a `typing.cast` to the class it really is (import the name at runtime, `cast` evaluates it).
  - **`geocal` typing**: `python/geocal/__init__.pyi` lists every module, because `__init__.py` imports them with `exec`. When adding a module to `geocal/`, add it there too (`tests/unit/init_stub_test.py` checks this).
  - **Python methods added to the bound classes** (the `*_extension.py` pattern, e.g. `RasterImage.read_all = _read_all`) are in the stub, so uses need nothing; the assignment itself needs `# type: ignore[method-assign]` (and `assignment` if the signature differs from the stub's). Attributes set on objects at run time (`igc.platform_id`, a DES `id`) still need `# type: ignore[attr-defined]` where they are used.
  - `tests/unit/type_test.py` deliberately has two type errors; `mypy tests/unit/type_test.py` should report exactly those.

### C++

- Formatted with clang-format: `.clang-format` at the top of the source tree (the same file as
  cxx-python-skeleton's, formerly swig-rules-skeleton; clang-format 22, pinned in the pixi env). `make format` formats `lib/`,
  `make format-check` checks it, `make lint` runs clang-tidy with the checks in `.clang-tidy`.
  Format what you change.
- Boost Test framework for unit tests
- Use `operator<<` for printing (automatically wrapped to Python `__str__`)
- Use `std::shared_ptr` (`boost::shared_ptr` until Phase 5 of the modernization plan; `script/boost_to_std_ptr.py` converts code that still uses it)
- For a `shared_ptr` that doesn't own the object (a stack or member object), use `to_ptr` or `const_pointer`
  (`null_deleter.h`), not `std::shared_ptr<T>(p, null_deleter())`, which takes over `shared_from_this()` of a class
  with `std::enable_shared_from_this`. `const_pointer` drops `const`: don't write through it.

## Documentation

- **C++ API docs**: Generated by Doxygen during `make install`, output in `<prefix>/share/doc/geocal`
- **Python docs**: Available via `help(class)` in Python (generated from Doxygen)
- **High-level docs**: [GeoCal Documentation](https://github.jpl.nasa.gov/Cartography/GeoCalDocumentation)
- **GitHub Pages**: https://github.jpl.nasa.gov/pages/Cartography/geocal

Update GitHub Pages with:
```bash
make github-pages
```

## Extending GeoCal

To create a new project that extends GeoCal (e.g., adding instrument-specific camera models):
- Use the skeleton: [use-geocal-skeleton](https://github.jpl.nasa.gov/Cartography/use-geocal-skeleton)
- See examples: [ECOSTRESS](https://github.jpl.nasa.gov/ecostress/ecostress-level1), [OCO-3](https://github.jpl.nasa.gov/OCO/oco3-level1)

## Common Gotchas

1. **Install is not parallel**: `make install` must run single-threaded
2. **Python tests need install**: Don't run `pytest` before `make install`
3. **`rsm_nitf_test` needs install too**: This is a C++ unit test, but it calls the installed `boost_nitf_rsm` python script through `boost_pcall` (see `lib/GeoCalCore/Support/boost_pcall.h`). The test silently returns (and passes) if `boost_nitf_rsm` isn't on the PATH, so it only really runs when the build's `bin` directory is installed and on the PATH. To exercise it (and `boost_pcall` generally), run `make install` before running `geocal_test_all`. This is nonstandard for C++ tests, but required for this one.
4. **SPICE data**: Set `SPICEDATA` environment variable for SPICE operations (not needed for unit tests)
5. **Libtool and debugging**: Use `./libtool --mode=execute gdb` to debug executables
6. **Autotools regeneration**: Run `./bootstrap` if you modify `configure.ac` or `.am` files
7. **nanobind is needed for builds**: configure fails without it, unless `--without-python-bindings` (C++ only)
8. **cv2 and `LD_LIBRARY_PATH`**: Importing OpenCV (`cv2`) prepends the conda lib directory to `LD_LIBRARY_PATH`. On systems whose `/bin/sh` links against a newer libreadline than conda's, every `subprocess(..., shell=True)` then fails (`undefined symbol: rl_full_quoting_desired`), which silently makes `cmd_exists()` false and skips the vicarb/rsync tests. `python/geocal/tie_point_collect.py` restores `LD_LIBRARY_PATH` after its `import cv2`; any new `import cv2` should do the same.

9. **Changing the pixi env drops the editable `geocal` install**: `make update-env`, `pixi add` and the like
   reinstall the env and remove pip installed packages, so `import geocal` (and `rsm_nitf_test`, which runs
   `boost_nitf_rsm`) fail until you run `make install` again. (Until 2026-11-09, `make install` in a build with
   another prefix, such as the coverage build, did the same: `pip --force-reinstall` uninstalled the env's
   `geocal` first. `python.am` now uses `--ignore-installed` for other prefixes.)

10. **"Trouble opening file" on a `*.img` opened for update**: GDAL 3.13's MiraMonRaster driver claims `.img`
    names before ENVI does and refuses update access, and GDAL doesn't then try ENVI. It is a GDAL problem, not
    geocal's; read-only opens are fine. Don't fix it in geocal: name the driver
    (`GdalRasterImage(fname, band, "ENVI", "", "", number_tile, True)`), or set `GDAL_SKIP=MiraMonRaster`. See
    `claude_notes/gdal_miramon_img_update.md` (found in emit, 2026-11-25).

11. **An env update can change results without any geocal change**: a new library version can change a default
    (GDAL 3.10 reads VRT sources in threads, which the VICAR plugin can't take; found by accident in emit,
    `claude_notes/vrt_multithread_vicar_plugin_issue.md`). So at every env update (`make update-env`, a new lock
    file, a new afids or GDAL package) follow the procedure in `claude_notes/third_party_testing_plan.md`
    (sections 4 and 7): keep the previous env, read the release notes of the packages whose version changed, run
    the same operations in both envs at the same geocal commit, and explain every difference before the new env
    is adopted. (The scripts for this are Phase 10 step F14, not written yet as of 2026-11-27; until they are,
    do the release notes review and compare the outputs by hand.) framework, EMIT and ECOSTRESS follow the same
    procedure.

12. **A failed GeoTIFF write is silent**: with GDAL 3.13.3 and libtiff 4.7.2, a full disk or file size limit while
    writing a GeoTIFF prints `_tiffWriteProc: ...` on stderr, and GDAL (and so geocal) reports success; the file
    is cut off. GDAL never sees the error. Not fixed in geocal, by decision. See
    `claude_notes/gdal_gtiff_write_error_silent.md` (bug hunt finding 84).

## Machine-Specific Notes

Check `hostname` to see which machine you are on. Most work happens on JPL machines; the notes above assume those.

Paths differ between `rifle` (JPL) and `frenchpeas` (home). Check `hostname`, or just check which path exists, since
only one is valid on each machine. Paths in `claude_notes/` were mostly written on rifle; on frenchpeas, use the
matching path from this table. The skeleton repository was renamed on 2026-11-06 (`swig-rules-skeleton` →
`cxx-python-skeleton`, `swig_rules/` → `cxx_python_rules/`); older notes, here and in its `claude_notes/`, use the old names.

| | rifle | frenchpeas |
|---|---|---|
| geocal source | `/ssdata/smyth/geocal-repo` (also `/home/smyth/Local/geocal-repo`) | `/data2/smythdata/geocal-repo` |
| geocal build + pixi env | `/ldata/smyth/geocal-build/build-pixi` | `/data2/smythdata/geocal-build/build-pixi` |
| cxx-python-skeleton (modernization rehearsal; was swig-rules-skeleton) | `/home/smyth/Local/cxx-python-skeleton` | `/data2/smythdata/cxx-python-skeleton` |
| cxx-python-skeleton scratch build | `/home/smyth/Local/cxx-python-skeleton-build/build-pixi` | `/data2/smythdata/cxx-python-skeleton-build/build` |
| framework | `/home/smyth/Local/framework` | `/data2/smythdata/framework` |
| maia-misc-tools | `/home/smyth/Local/maia-misc-tools` | not on frenchpeas |
| MSPI-Shared build (the AirMSPI classes in `lib/Mspi`, `--with-mspi-shared`) | `/ldata/smyth/geocal-build/build-mspi-shared` (`--with-msp --with-mspi-shared=/home/smyth/Local/MSPI-Shared/install`, added 2026-11-14; installed in its own `inst/`, so run Python tests there with `PYTHONPATH=$PWD/inst/lib/python3.14/site-packages LD_PRELOAD=$PWD/inst/lib/libgeocal.so.0`; ISIS does not work in this one, see below) | `/data2/smythdata/geocal-build/build-mspi-shared`, against an MSPI-Shared install in a scratch directory (since 2026-12-01; how to rebuild it: `claude_notes/mspi_shared_frenchpeas_build.md`) |
| ecostress-level1 (for `ecostress_archive_check`; configure finds it at `../ecostress-level1`) | `/ldata/smyth/ecostress-level1`, linked as `/ssdata/smyth/ecostress-level1` (the test needs the `geocal_2.0` branch, pulled from frenchpeas on 2026-11-15) | `/data2/smythdata/ecostress-level1`, on branch `geocal_2.0` (made 2026-11-14 from `master` `27fabc7`; rifle pulls it from here) |

### Two test environments on rifle (ISIS and MSPI-Shared)

ISIS (`/opt/isis`, its own older frozen conda environment) and MSPI-Shared are not tested in the same environment, and
don't need to be:

- **`build-pixi`**: MSP, ISIS and the JPL data, no MSPI-Shared, no `LD_PRELOAD`. This is where the ISIS tests (marked
  `manual`: they need large cubes, so they only run with `--run-manual`), `pomm_generate_model` and the rest of the
  subprocess tests run.
- **`build-mspi-shared`**: the AirMSPI classes. It is installed into its own prefix, so the Python tests need
  `LD_PRELOAD` of its `libgeocal` (otherwise the env's installed one, built without MSPI-Shared, is loaded). The
  preload is inherited by child processes, so the ones that start ISIS tools or `/bin/sh` fail there (a `libtinfo`
  message on stderr, `mroctx2isis` exit 1). That is how the test is run, not a bug. Run those tests in `build-pixi`.

Both environments need `liblzma-devel` (in `env/linux/pixi.toml`) to link against GDAL.

### frenchpeas (Mike's home machine)

- Gentoo Linux, AMD Ryzen 5 3600X: 12 threads, so use `-j 12` rather than `-j 20`.
- Source: `/data2/smythdata/geocal-repo` (`/home/smyth/geocal-repo` is a symlink to it).
- Build directory and pixi env: `/data2/smythdata/geocal-build/build-pixi`, created with `env/Makefile` (default `ENV_DIR`). The install prefix is the pixi env itself (`$CONDA_PREFIX`), configured with `--enable-maintainer-mode --enable-python-editable-mode` (see `../build_pixi.sh` in the build directory). Work inside `pixi shell` from that directory.
- C++ tests: `make -j 12 check` in the build directory (about 20 s; `./geocal_test_all` alone, serially, about 55 s). Python tests: `cd python; pytest -n 10 tests`.
- All dependencies come from the pixi env, including AFIDS/`vicarb`, the GDAL VICAR plugin and `SPICEDATA`.
- Not installed (expected skips): MSP, ISIS, MSPI-Shared in `build-pixi` (so the AirMSPI classes and their tests;
  a separate `build-mspi-shared` has them, see the table), Mars SPICE kernels, `/raid` and other JPL test data.
- Work reaches rifle by a `git pull` run on rifle from frenchpeas, not a push from frenchpeas: JPL's firewall
  allows ssh out, not in.
- The git remote is `github.com:Cartography-jpl/geocal` (public GitHub), not github.jpl.nasa.gov. `gh` is installed at the system level (`/usr/bin/gh`), not in the pixi env.
- Every run prints `WARNING: RDRND generated: 0xffffffff ...`. This is harmless: the Ryzen 3000 RDRAND instruction is broken, and the software falls back to another random source.
- The system `/bin/sh` links against Gentoo's newer libreadline, which is how gotcha 8 was found.
- `make installcheck` used to fail the 12 `tests/bintest/picmtch5_test.py` tests here (the build-dir libtool
  wrapper `picmtch5` run by `/bin/sh` with the conda lib on `LD_LIBRARY_PATH`, as in gotcha 8; accepted as
  frenchpeas-only on 2026-10-25). Since the env update of 2026-11-14 (python 3.14, the afids `_2` packages)
  they pass. If they come back, it is that issue, not a regression.

## Development Workflow

1. Make changes to the C++ or the binding files (`*_nb.cc`)
2. If adding new classes:
   - Create `.h`, `.cc`, `_nb.cc` and `_test.cc` files
   - Add to appropriate `.am` file
   - Ensure class derives from GenericObject
3. Build: `make -j 20 all && make -j 20 check`
4. Install: `make install`
5. Test Python: `make -j 20 installcheck`

For rapid iteration, configure with `--enable-debug --without-documentation` to skip optimization and doc generation.

## Unit Testing Details

### Boost Test Framework

GeoCal uses Boost.Test (version 1.84.0) for C++ unit tests. Tests are organized into suites using fixtures:

```cpp
#include "unit_test_support.h"
#include "my_class.h"

using namespace GeoCal;
using namespace blitz;

class MyClassFixture : public GlobalFixture {
public:
  MyClassFixture() {
    // Setup test data
    test_orbit.reset(new KeplerOrbit(t0, t1));
  }
  
  Time t0, t1;
  std::shared_ptr<KeplerOrbit> test_orbit;
};

BOOST_FIXTURE_TEST_SUITE(my_class, MyClassFixture)

BOOST_AUTO_TEST_CASE(basic_functionality)
{
  auto obj = std::make_shared<MyClass>(test_orbit);
  BOOST_CHECK(obj);
  BOOST_CHECK_CLOSE(obj->value(), 42.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(edge_cases)
{
  // Test edge cases
  try {
    MyClass obj(nullptr);
    BOOST_FAIL("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_SUITE_END()
```

### Test Patterns

1. **Fixtures** - Inherit from `GlobalFixture` to set up test data
2. **KeplerOrbit** - Simple analytical orbit commonly used for testing
3. **BOOST_CHECK macros**:
   - `BOOST_CHECK(condition)` - Assert true
   - `BOOST_CHECK_CLOSE(a, b, tolerance_pct)` - Check floating point equality
   - `BOOST_CHECK_MATRIX_CLOSE_TOL(m1, m2, tol)` - Check matrix equality
   - `BOOST_FAIL(msg)` - Explicit failure
4. **Exception testing** - Use try/catch blocks to verify exceptions are thrown
5. **Serialization testing** - Test Boost serialization with `serialize_write_string()` and `serialize_read_string()`

### Current Test Organization

All tests are built into a single executable (`geocal_test_all`). `make check` runs each top-level suite in its own
process through automake's parallel harness (`lib/run_test_suite.sh`, one BLAS/OpenMP thread each); see "Running
Single Tests" above and Phase 0 step 7 of `claude_notes/cpp_modernization_and_library_plan.md`.

### Debugging Common Test Issues

1. **Interval semantics**: Remember that time intervals [a, b) exclude the endpoint b
2. **Floating point comparisons**: Use `BOOST_CHECK_CLOSE` with appropriate tolerance
3. **Exception testing**: Verify the test actually creates the condition that should throw

## Recent Changes and Migrations

### GeoCal 2.0 (`develop_2_0` branch)

The `develop_2_0` branch deliberately allows API breaking changes, so prefer the more correct design over backwards compatibility (e.g., raising `TypeError` rather than `RuntimeError` for type check failures). Record every user visible change, breaking changes especially, in `RELEASE_NOTES_2.0.md` at the top of the repository.

### CombineOrbit Migration (2026-06-20)

The `CombineOrbit` class was moved from the `ecostress-level1` repository to `geocal-repo`:

**Changes made:**
- Moved `combine_orbit.{h,cc,i}` from ecostress-level1/lib to geocal-repo/lib/GeoCalCore/Implementation/
- Changed namespace from `Ecostress::` to `GeoCal::`
- Updated serialization macros: `ECOSTRESS_IMPLEMENT` → `GEOCAL_IMPLEMENT`
- Updated SWIG directives: `%ecostress_shared_ptr` → `%geocal_shared_ptr`
- Updated includes: `ecostress_serialize_support.h` → `geocal_serialize_support.h`
- Added comprehensive unit test: `combine_orbit_test.cc` with 9 test cases
- Updated build files: `implementation.am` to include new sources and tests

**Python code changes:**
- Code using CombineOrbit should import from `geocal` instead of `ecostress`:
  ```python
  from geocal import CombineOrbit
  ```

**Serialization compatibility:**
- Old serialized `Ecostress::CombineOrbit` objects are NOT compatible with new `GeoCal::CombineOrbit`
- This is acceptable for development work where re-serialization is feasible
