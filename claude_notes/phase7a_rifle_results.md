# Phase 7a: the rifle run (results)

Run 2026-11-21 on rifle, from `phase7a_rifle_handoff.md`, on `develop_2_0` at `67c3acef9` (the tree already had the
handoff, so no pull; ECOSTRESS `geocal_2.0` already had `722edbd`). Logs: `/ldata/smyth/geocal-build/phase7/`
(`rifle5_*` and `rifle7a_*`). `LD_LIBRARY_PATH` unset, pytest with `-p no:randomly`, run serially.

## Commits

None: the project rule is that Mike commits. Staged: `script/phase6_pytest_expected.txt` (below) and this file.

## Fix made on rifle

`script/phase6_pytest_expected.txt`: a `test_*[Fftw2d*] | missing` entry (before the `BlitzArray_*` one, since the
first match wins). The 6 (build-pixi) / 8 (mspi-shared) renamed `Fftw2d*` smoke tests were "Unexpected, bad"
(passed -> missing) without it; the `Fft2d*` ones pass. No library change was needed.

## `_GLIBCXX_ASSERTIONS` aborts

None, in either build, in the C++ tests, the ECOSTRESS archives or the python tests (MSP, AirMSPI, JPL data).

## build-pixi

| Check | Result |
|---|---|
| `check_all.sh --clean build-pixi` | build, check, golden, format, engine names, lint ok; warnings 0 findings, 0 new |
| C++ tests | 215/215 |
| ECOSTRESS archives | 9 ok, 0 failed, 0 skipped |
| `make install` | ok |
| python, plain pytest | 2141 passed, 0 failed, 201 skipped, 3 xfailed |
| `compare_pytest` vs `rifle_pytest.xml` | "Unexpected, bad": none (after the entry above); "Unexpected, other" (3): the 2 deliberate observer-below-surface skips and the locale skip (rifle's `localedef` can't make a de_DE locale, as in run 4) |
| `make mypy` | clean: 74 files and 46 `bin/` programs |

## build-mspi-shared

`config.status --recheck && config.status` first (not a maintainer mode build); the Makefile then had
`GEOCAL_ASSERT_CPPFLAGS = -D_GLIBCXX_ASSERTIONS`.

| Check | Result |
|---|---|
| `check_all.sh --clean build-mspi-shared` | all ok; warnings 33 findings, 0 new, 0 gone; 215/215; ECOSTRESS 9 ok |
| python with `LD_PRELOAD` | 2153 passed, 3 failed, 186 skipped, 3 xfailed |
| `compare_pytest` vs `rifle_mspi_shared_pytest.xml` | "Unexpected, bad": none; "Unexpected, other": the same 3 skips |

The 3 failures are the known preload ones: `misc_test.py` `test_run_tee_file_and_multiline` and `test_run_tee_failure`,
and `job_database_check_and_run_test.py`. The AirMSPI classes compiled unchanged, as 7a.3 predicted.

## Downstream repositories (§6)

Searched `Fftw2d|geocal_fftw.h|read_ptr|write_ptr` (`.h .cc .py .i`) in `~/Local`: maia-misc-tools, oco3-level1,
framework, sbg-l1, emit, MSPI-Shared, MSPI-Ground, ecostress-level1, ecostress-level34-{base,application,alexi},
use-geocal-skeleton, MAIA. **No use in any source.** The only hits: geocal 1.x installs inside other projects'
`.pixi` environments (maia-misc-tools, MAIA/Level1; their own old geocal, not these repositories' code), a comment in
`ecostress-level1/lib/ecostress_memory_raster_image_float.h:46`, and `fmt`'s own `write_ptr` in an env. Only the
search was done: those repositories were not built against this geocal.

## Notes

* ISIS manual tests not run, as the handoff said.
* The first pytest start used `-n 10` by mistake and was stopped (by PID) before it ran a test; it was restarted
  serially. A second start failed because it `cd`'d to a `python/` that doesn't exist in the build directory; pytest
  was run from the source `python/`.
