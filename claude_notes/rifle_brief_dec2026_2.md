# Rifle brief, second December session (fix plan 2 §16)

Written 2026-12-01 on frenchpeas by the plan's session. The first December session is
`rifle_session_dec2026.md` (at `cf253627c`). Record this session in a new file,
`rifle_session_dec2026_2.md`, with the same layout: "WHERE TO RESUME" at the top, updated after every step. Logs go in
`<build>/p17r_*.log`. Read `CLAUDE.md` (rifle paths in its table) and the first session's file before starting.

## What to pull

On rifle, in `/ssdata/smyth/geocal-repo`, `git pull` `develop_2_0` from frenchpeas (as before; the firewall only
lets rifle pull). It must be at `bbd8ee480` or later. Then make a branch for this session's commits,
`git checkout -b rifle_dec2`; frenchpeas fetches and merges it afterwards (the first session's `rifle` branch is
already merged). Since `cf253627c` (the first December session), this has landed:

* 206/208, RSMGGA interpolation orders 1 to 3 (`24cf26889`). The edge window shifts inside the grid
  (`30c676a12`), and each plane's extent counts as an edge (`08e9aced2`).
* D5: ridge regularised rational fits and `Max_error` (`e85d1438b`, `696dd5e35`), with a 1 px default (`50c166213`).
* 124: the Mspi connections' `notify_change` (`950941ac6`).
* P12: DES, RSM TRE, VICAR and XML archive checks. P13 and P14: input checks and `ThreadErrors`.
* P15 before rifle (`553a46a25` to `e418137ee`): 71 and 157 (ISIS subsets, the kernel list, curl), plus 137, 138 and
  139 (MSPI). K15 and K17 (`2952647fc`): picmtch surface images, the spiceinit web error, link targets.
* P16 part: `ThreadErrors` in every C++ test thread (`8da7b6c67`, `7f893bbe5`).
* Env: `expat` added to the lock (`bb4700aab`).

**Env first.** The committed lock (`env/linux/pixi.lock`) has `vicar-gdalplugin 1.14 hb0f4dca_3` and `expat 2.11.0`.
Rifle's build-pixi got both by hand in the first session, so it probably matches already. Check:

```bash
cd /ldata/smyth/geocal-build/build-pixi && pixi list vicar-gdalplugin && pixi list expat
diff <(grep -v channel pixi.toml) <(grep -v channel /ssdata/smyth/geocal-repo/env/linux/pixi.toml)
```

If the plugin is `hb0f4dca_3`, expat is 2.11.0 and the diff shows only the `configure =` line and comments, change
nothing. Otherwise update it from the lock. env/Makefile's default paths are frenchpeas's, so give rifle's:
`make -C /ssdata/smyth/geocal-repo/env update-env ENV_DIR=/ldata/smyth/geocal-build/build-pixi
CONDA_PACKAGE_DIR=/home/smyth/Local/afids-conda-package/afids-conda-channel`, then `make install` (gotcha 9). Do the
same check for build-mspi-shared's env if it has its own.

## Steps, in order

### 1. build-pixi

```bash
cd /ldata/smyth/geocal-build/build-pixi        # inside pixi shell
make -j 20 all          # then, as a separate call:
make -j 20 geocal_test_all
make -j 20 check
make install
make -j 20 installcheck
```

Expected: `check` passes everything (`copernicus_dem` with 2.5585). `installcheck` has no failures, `test_f84` included
(it failed in the first session only because of the old plugin). frenchpeas has 2525 passed, 288 skipped, 2 xfailed
(rifle skips fewer, so more pass). Any failure is a finding.

### 2. MSP rechecks (logs in `build-pixi/p17r_msp/`)

Run them with `script/bug_hunt/py.sh python`, as in the first session (its step 4 has the commands and the old
numbers to compare with). The Dallas RPC is
`/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf`.

* `rsm_fit_msp_compare.py` on the Dallas RPC. The `grid` case should go from 0.158 m to about 4 mm forward against
  MSP. Degree 3 `rp3`/`ms_rp3`, which were refused for a pole at `cf253627c`, should now fit; compare them with MSP.
* `findings_rifle/0206_intord.py`: geocal now honours INTORD. Orders 2 and 3 should agree with MSP.
* `rsm_samples_compare.py`, all NGA cases, especially case 4 (ragged planes, x offsets 0 to -11). Check the
  points at the grid edges, at plane edges and outside the domain. geocal now shifts the window inside the grid
  and inside each plane: does MSP do the same?
* **Which window MSP uses for an order 2 RSMGGA grid:** geocal uses nodes i-1, i, i+1; the alternative is the 3
  nodes centred on the nearest node. Write an order 2 grid with geocal and compare points between nodes.
* `rpc_msp_compare.py` with the new grid and the pole check.
* **D5 on real data:** do real RPCs and RSMs (MSP's own fits, NGA's samples) pass D5's checks and the 1 px default?
  A refusal on a real case is a finding.
* **MSP reading geocal-written RSMs:** FULLR, the real ground domain, RSMGGA with offsets and trimmed planes, and
  degree 1 fits. Also MSP on `i_6130e` read through geocal.
* **The RPC and IGEOLO pixel convention vote** (`rpc_and_nitf_corner_pixel_convention.md`). Where does MSP put RPC
  line/sample (0, 0): at the pixel centre (as geocal and GDAL do) or at the corner (as afids `rpcfwd` does)? Which
  point of the corner pixels does it take IGEOLO to be? Mind CSM's own image coordinate convention and what `IgcMsp`
  converts.
* 186: `msp_model_list` with a plugin name `findPlugin` doesn't know should raise cleanly.

### 3. ISIS (build-pixi)

* `py.sh python script/bug_hunt/findings_rifle/0214_071_subset.py <cube>` on the HiRISE, LRO NAC and CTX cubes in
  `/bigdata/smyth/IsisTestCubes/` (the ones the first session's step 5 used). Expected:
  - the time difference is about 0;
  - the ground difference is well under a metre, for both the line and the line+sample subsets;
  - the HiRISE line+sample subset no longer raises.
* 157: `0215_157_kernels.py` reads only the label, so it still prints "(dropped)". Instead run
  `python -c "import glob; from geocal.isis_support import read_kernel_from_isis; [print(f, any('pck00009' in k for k in read_kernel_from_isis(f).kernel_list)) for f in glob.glob('/bigdata/smyth/IsisTestCubes/*.cub')]"`.
  Every line should say True. Also check that `isis_to_igc` ground points (full image, no subset) don't move now
  that `pck00009.tpc` loads (`mars_iau2000` should still override it).
* `cd python; pytest --run-manual tests/unit/isis_to_igc_test.py tests/unit/isis_support_test.py tests/unit/mars_igc_test.py tests/unit/bug_hunt_p15_test.py`

### 4. build-mspi-shared

```bash
cd /ssdata/smyth/geocal-repo
script/check_all.sh -j 20 --clean /ldata/smyth/geocal-build/build-mspi-shared   # golden must pass (AirMspi archives remade on frenchpeas)
cd /ldata/smyth/geocal-build/build-mspi-shared && make install                  # then the python tests with the preload (CLAUDE.md)
```

* 124: the Mspi connections' `notify_change` bindings compile, and `AirMspiIgc` notifies through its Ipi.
* `golden-check` passes. It covers the hand-edited `AirMspiIgc.xml` (54's ids) and the AirMspi archives remade with
  version 1.
* `AirMspiIgc` and `AirMspiIgcCollection` load with real AirMSPI camera models (85's required gimbal keys).
* `AirMspiOrbit` (132) against real AirMSPI data.
* 139: run `0212_139_airmspi.py`, `0212_139_band.py` and `0213_airmspi_band_range.py`. Expected:
  - `l1b1_file_name` is the real path.
  - A band change changes `number_line`, the time table and the Ipi's time range wherever rows differ. The test file
    on frenchpeas can't show this: all its rows have the same times.
  - Out-of-range bands raise.
  - A row that isn't in the file raises "Row number not assigned" (the first session's "band 7").
* 138: on a real master config with `extra_initial_camera_model`, compare `MspiCamera(file, extra)` with a one-file
  camera that has the merged values. They should agree.
* 137: the `ground_mspi_orbit` unit test passes. It now checks signed values, which pins the azimuth convention.
* 154: the new virtual `parameter_mask` setter. The MSPI headers override it, and it should compile.
* The `ThreadErrors` edits in `air_mspi_orbit_test.cc` and `mspi_gimbal_test.cc` compile and pass (they did on
  frenchpeas's own build-mspi-shared, `claude_notes/mspi_shared_frenchpeas_build.md`).

### 5. Real-scene checks (where the data is on rifle)

* **P2:** ECOSTRESS `l1b_proj.py`'s land/water mask on real granules, 2.0 before and after P2:
  `MapReprojectedImage(lwm_norot).read_all_double() > 0.5`.
* **P4:** ECOSTRESS L1B products (the edge pixels of `GeometricModelImage` and `MapReprojectedImage`, and the
  `CcorrMatcher` tie points), plus EMIT's obs and camera model matching.
* **P5:** `SpiceDem::surface_point` on the Ceres data (47/59), and EMIT's `SubCamera` camera fit (`l1b_correct.py:72-86`).
* **P6:** EMIT's `EmitIgcCollection.camera` setter with loc/GLT on a real scene.
* **P10:** MAIA and OCO-3 against a one-record `PosCsephb` (it now raises) and `MemoryMultiBand` bands (they now
  share the parent's memory). Skip these where MAIA or OCO-3 can't run yet, as in the first session.

### 6. If time is left

These are open items from the first session:

* item 3: `env_compare.sh` on a copy of `build-newest`;
* item 4: 1.28 against 2.0 pipelines;
* item 5: the AirMSPI classes under the thread sanitizer.

## Rules

* Write every result into `rifle_session_dec2026_2.md` as you go, and commit on the `rifle_dec2` branch (explicit
  paths, never push). Frenchpeas pulls it back.
* Decided since the first session (don't reopen): 206/208 (orders 1 to 3, shift at edges, plane extent is an edge),
  D5's 1 px default, 137 (the code is right), and 139's side effect (an `AirMspiIgc` given a gimbal sets the orbit's
  gimbal) is kept.
* For a new finding, add a row to `bug_hunt_findings_rifle.md` with a reproducer under
  `script/bug_hunt/findings_rifle/`, as before.
* Fix nothing on rifle unless it is a test expectation the maintainer agrees to; the fixes are made on frenchpeas.
