# The rifle run for the Phase 8 close (step 8.10)

Written 2026-11-26 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The last rifle run (`phase8_rifle_results2.md`, at `3e5814c12`, merged as `2166a8874`) was clean apart from the AirMSPI
empty base directory fix. This is the run the plan puts at the Phase 8 close.

The paths and rules are the same as in `phase6_rifle_handoff.md` and `phase8_rifle_handoff2.md`. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* never run `make install` in parallel;
* pass `-p no:randomly` to pytest.

## What changed since `3e5814c12`

| Work | Commits | What changed |
|---|---|---|
| 8.9 readers, ray casting | `0014faa47` to `cda724378` | readers for `SubRasterImage` and shared tile `CalcRaster`; `RayCasterResampler.ray_cast_step(Res, Number_task)` and `ray_caster_project(number_task=)` in the pool; `IgcRayCaster` setters keep the framelet size (a bug fix) |
| 8.9 SBA | `e5b9a4fcf`, `1717c4fa1` | the SBA's collinearity equations and jacobian in C++ (`TiePointCollection.collinearity_residual(_jacobian)`), `SimultaneousBundleAdjustment(number_task=)`; bit for bit the old python's. `IgcArray`, `IgcCollectionOrbitData`, `IgcCollectionRollingShutter` marked |
| 8.9 tie points | `eb4c534c5`, `0c13265de` | `image_to_image_match_all`, `TiePointCollect.tie_point_grid(number_task=)`; the matchers' scratch arrays are per call; matchers, `IgcImageToImageMatch`, `SurfaceImageToImageMatch`, `RpcImageGroundConnection`, `MapInfoImageGroundConnection` marked |
| rifle TODO | `f6da172d7` | `DatumGeoid96` reads the EGM96 file through `VicarLiteRasterImage`, so the default `SrtmDem` is thread safe |
| EMIT/ECOSTRESS VRT fix | `f86617b37`, `906b39a26`, notes | `CartLabMultifile::create_subset_file` reads its VRT in one thread (GDAL >= 3.10 threads VRT reads; the old VICAR plugin isn't thread safe). Also on `maintain_1.28` |
| env | `3c1a941ba`, `f41333767` | `env/linux` requires vicar-gdalplugin >= 1.14 (thread safe); the lock moves 1.13 -> 1.14 and expat 2.9.0 -> 2.11.0 |
| 8.10 | `236384d50` to `fed76e186` | `VicarFile`'s RTL calls hold `serial_io_mutex()` (and `VicarOgr` takes it first); thread safety comments; docs (`python/doc/threads.rst`); release notes |

The user visible changes: `git diff 3e5814c12..HEAD -- RELEASE_NOTES_2.0.md`.

On frenchpeas the full check was clean (results at the end of this file).

## Since this file was first written: pull to the newest develop_2_0

Pull geocal `develop_2_0` to its newest commit (at least `14ca78626`), not just to the commit that added this file.
After it came Phase 9 (the wheel) and notes:
* `ee22d05c0`: `import geocal` no longer needs `AFIDS_VDEV_DATA` or `SPICEDATA` (the `SrtmDem`, `CopernicusDem`,
  `TrexDem`, `GdalTrexDem` bindings default `D` to None, which makes a `DatumGeoid96` per object; two `glas_gfm`
  functions' time defaults).
* `08ad59d83`, `04ae216bc`: `pyproject.toml` declares `tabulate` and `jsonpickle`, `scikit-umfpack` is optional;
  tests skip without `osgeo`, `pynitf` or `seaborn` (the conda env has all three, so nothing new should skip on
  rifle: compare with `rifle9_pytest.xml`); `AirMspiIgc` imports `osgeo` only for the HDF-EOS 5 grid fix (the
  AirMSPI tests on real data must give the same answers).
* `8634a11f2`, `00d886053`, `a1f229afd` and the rest of Phase 9: a `--without-carto` build, `make wheel`, test
  fixes found by it (two tests included carto's `rpc.h`). `env/linux` adds `auditwheel` and `patchelf`; the
  `make update-env` of §1 installs them with plugin 1.14.
* Notes: the VRT/VICAR note's ECOSTRESS section, `third_party_testing_plan.md` (Phase 10 step F14).

On frenchpeas at that commit: `make check` 222 of 222, pytest 2153 passed and 287 skipped, `check_all.sh --wheel`
over build-nocarto all ok (the wheel 1958 passed in a bare AlmaLinux 8 container). The full clean check below was
at `bf8915e11`'s parent; Phase 9 changed tests, python and scripts, not the library's threaded code.
Optional, if rifle has podman or docker: `script/wheel_container_test.sh` on a wheel made in a `--without-carto`
build (not needed for this run).

## 1. Pull and update the environment

* geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file.
* ECOSTRESS `geocal_2.0`: unchanged since `c2156b2`.
* **The environment changed** (vicar-gdalplugin 1.14). Pull `afids-conda-package` so its channel has
  `vicar-gdalplugin-1.14-hac6b8dd_0.conda` (commit `84626d7`), then in `env/`: `make update-env`, and the same for any
  other environment built from `env/linux` (`build-mspi-shared` if it has its own). Check with
  `nm -DC $CONDA_PREFIX/lib/gdalplugins/gdal_vicar.so | grep rtl_mutex` (one line). Then `make install` (the env
  update drops the editable geocal; CLAUDE.md gotcha 9).
* The gcc14 environment isn't in this run. If rifle has one: its lock still has 1.13 (1.14 is built for Boost 1.92
  only); see `env/README.md` for the source build used on frenchpeas.

## 2. What is new for rifle to check

* **The VICAR plugin with GDAL's VRT threads, on real data.** EMIT's reproduction (from
  `vrt_multithread_vicar_plugin_issue.md`), now with default threading, which must be right every time:
  ```
  D=/arcdata/backup/raid22/band4_VICAR
  gdalbuildvrt -q a.vrt $D/s40e145_band4 $D/s45e145_band4
  gdalbuildvrt -q -te 148.315171504 -40.5990765172 149.974802111 -39.3980211082 \
     -tr 0.000527704485488 0.000527704485488 -r average b.vrt a.vrt
  for i in 1 2 3 4 5 6; do gdal_translate -q -ot Int16 b.vrt out$i; gdalinfo -checksum out$i | grep Checksum; done
  ```
  Expect checksum 48310 six times (the single threaded value from the EMIT and ECOSTRESS sessions). Also the geocal
  path, which reads in one thread itself: `Landsat7Global("/arcdata/backup/raid22", 3).create_subset_file(...)` as in
  that note.
* **A threaded `IgcMapProjected` over the default `SrtmDem`** (now thread safe through `DatumGeoid96`), on a real
  image with relief if one can be found: `thread_safety(igc)` must be `THREAD_SAFE`; `read_double_parallel` must equal
  `read_double` exactly; record the times at 1, 2, 4, 8 threads. Last run couldn't find an orbit over SRTM land; an
  `RpcImageGroundConnection` over real data (the RPC connection is marked now), e.g. `VicarImageGroundConnection` on
  `Stereo/10MAY21-1.img` with `SrtmDem()` and `ELEV_ROOT` set, would do.
* **SBA and tie points on JPL data.** The JPL-data python tests that run `SimultaneousBundleAdjustment` and
  `TiePointCollect` must give the same answers as last run (they do on frenchpeas's unit data, bit for bit). If time
  allows, time one `tie_point_grid` and one SBA step with `number_task=1` and `-1` on a real collection, and check
  the tie points and equations are identical.
* **AirMSPI**: `AirMspiIgcCollection` and `AirMspiL1b1File` didn't change in this range; the AirMSPI tests must give
  the same answers.

## 3. build-pixi (MSP, ISIS, JPL data)

1. `script/check_all.sh --clean build-pixi`, after `make install` (so `rsm_nitf` finds the installed program).
   Expect 222 of 222 C++ suites, ECOSTRESS 9 ok, warnings 0 new, lint clean.
2. `make install`, then `pytest -p no:randomly` from `python/`, writing `rifle10_pytest.xml`; compare with
   `phase5_baseline/rifle_pytest.xml` (`script/phase6_pytest_expected.txt`) and `rifle9_pytest.xml`.
3. `make mypy`.
4. TSan: `script/tsan_check.sh -j 20 /ldata/smyth/geocal-build/build-tsan@/ldata/smyth/geocal-build/build-pixi/pixi.toml`
   (the list grew to 42 suites, with the VICAR and multifile ones; give it more than 10 minutes, or run in halves).
   Reconfigure `build-tsan` if it isn't maintainer mode (`.am` and test files changed).
5. The checks of §2.

## 4. build-mspi-shared (AirMSPI)

As last time: `config.status --recheck && config.status`, `check_all.sh --clean build-mspi-shared`, `make install`,
python tests with the preload (`rifle10_mspi_shared_pytest.xml`; the 3 known preload failures are expected).

## 5. What to send back

`claude_notes/phase8_rifle_results3.md` on a `rifle` branch (or staged), with the commits, each check's numbers and
the `compare_pytest` "Unexpected" sections, the TSan results, the §2 checks (checksums, the `IgcMapProjected`
comparison and times, SBA/tie point comparisons), and anything skipped or worked around.

## frenchpeas results at this commit

At `fed76e186` (the commit before this file; only notes changed after it), `check_p810.sh`:
* `check_all.sh --clean` over build-pixi, build-gcc14 (with the source built 1.14 plugin), build-clang, build-werror:
  build, 222 of 222 C++ suites, warnings 0 new, golden ok, ECOSTRESS 9 ok in each; format, engine and binding names,
  lint ok. build-noser (`--cxx-only`): ok.
* install, installcheck: 2152 passed, 287 skipped.
* ASan+UBSan: 222 of 222, no report.
* TSan, the whole suite list (42 suites): all ok, no report.
