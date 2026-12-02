# Rifle brief, third December session (fix plan 2: P15's leftovers and P16)

Written 2026-12-02 on frenchpeas by the plan's session. The maintainer asked for **one** rifle session covering
everything left (P15 after rifle, P16's end checks on rifle, P16 batch A and B's real data checks). Record this
session in a new file, `rifle_session_dec2026_3.md`, with the layout of `rifle_session_dec2026_2.md`: "WHERE TO
RESUME" at the top, updated after every step. Logs go in `<build>/p18r_*.log` (scripts and outputs of a step in
`<build>/p18r_<step>/`). Read `CLAUDE.md` (rifle paths in its table) and `rifle_session_dec2026_2.md` before starting.

## What to pull

On rifle, in `/ssdata/smyth/geocal-repo`, `git pull` `develop_2_0` from frenchpeas (the firewall only lets rifle
pull). It must be at the commit that adds this brief or later. Then `git checkout -b rifle_dec3` for this session's
commits; frenchpeas fetches and merges it afterwards (`rifle_dec2` is merged, `40278d732`).

Since the second session (`d3080e15a`), this has landed (see the §18 entries of `bug_hunt_fix_plan_2.md`):

* **P15 after rifle** (`91e484763` to `5cf980a63`): 186 (`msp_model_list` null check), 207 (doc), 208 (comment), 209
  (plane order: needs a pynitf release, so `test_rsm_grid_plane_tre_order` is a strict xfail), 210 (an RSM connection's
  size from the RSM), 211 (`IgcMsp`'s size from the NITF image subheader). **186 and 211 have never been compiled**
  (no MSP on frenchpeas).
* **P16 batch A** (`b34f41c5a` to `345174127`): `footprint_geometry` on time table connections (E1); 179,
  `MapReprojectedImage`'s averaging from the map scale (E3, `de25fef00`); the `DatumGeoid96` south pole (E4);
  `MemoryMultiBand` int or double (S1); `RsmGrid::clone` (S19); VICAR/IBIS unit leaks (S30/S31); and others.
* **P16 batch B** (`451c3d36c` to `37749d3a0`): `ImageGroundConnection` class version 2 (`dynamic_range`,
  `glas_gfm_covariance`; golden archives remade, the AirMspiIgc one too); HRSC nadir handler (S49), LRO WAC sample
  subsets (S50), HiRISE summing and TDI from the label (S51), AirMSPI Q/U rows (S52), and others (`f236cf352`,
  `6237081cd`).
* **The env lock has not changed** since the second session: no env update. (Check `pixi list vicar-gdalplugin` still
  says `hb0f4dca_3`.)

## Steps, in order

### 1. build-pixi: the end checks (P16's rifle run)

```bash
cd /ssdata/smyth/geocal-repo
script/check_all.sh -j 20 --clean /ldata/smyth/geocal-build/build-pixi    # inside pixi shell
cd /ldata/smyth/geocal-build/build-pixi && make install && make -j 20 installcheck
cd /ssdata/smyth/geocal-repo/python && make mypy
```

Expected: `check_all.sh` all ok (warnings: none new; golden with the remade archives; the ECOSTRESS archive check 9
ok; lint). `installcheck` no failures. frenchpeas has 2564 passed, 283 skipped, 4 xfailed; rifle skips fewer. The
xfails expected: the two 84 GTiff tests, `test_rsm_grid_plane_tre_order` (209, waiting for pynitf 1.17) and
`test_rsm_sample_file_e` (pynitf). Any failure is a finding. Note that `igc_msp_test.py` and the MSP parts of
`bug_hunt_p15b`/`p07` now run.

### 2. MSP (186, 211, the NGA samples)

* `cd python; ./test.sh -p no:randomly tests/unit/igc_msp_test.py`: 6 tests run and pass.
* `script/bug_hunt/py.sh python script/bug_hunt/findings_rifle/0219_msp_model_list_unknown.py NoSuchPlugin` prints
  `RAISED` with a message naming the plugin (it segfaulted before).
* `p17r_msp/sz.py` from the second session (in build-pixi's `p17r_msp/`): `IgcMsp` on the Dallas RPC
  (`/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf`) gives **3744 x 5616** (was
  4390 x 6030). If the scratch script is gone: `IgcMsp(fname)` and print `number_line`,
  `number_sample`.
* `./test.sh -p no:randomly tests/unit/geocal_nitf_rsm_test.py tests/unit/bug_hunt_p07_test.py` with the NGA samples
  on `/bigdata` (frenchpeas runs them from its own copy: 69 passed, 11 skipped for MSP; here the MSP ones run too).
* `rsm_samples_compare.py` once more, to see that batch A's `RsmGrid::clone` (S19, now a deep copy) changed nothing.

### 3. ISIS (build-pixi; the cubes in `/bigdata/smyth/IsisTestCubes/`)

* **HRSC (S49, new):** make a cube with `pds_to_isis("/bigdata/tllogan30/isis/hrsc_testcase/pds_data/h5235_0000_nd2.img",
  "hrsc.cub")` in a scratch directory, then compare with ISIS with the `check_igc` helper of
  `python/tests/unit/isis_to_igc_test.py` (`check_igc("hrsc.cub", check_time=True, check_isis=True)`; copy the helper
  into a scratch script, don't edit the test). The time check is to 1e-6 s: it settles the half line convention batch
  B used (line centre = EphemerisTime + (L - LineStart + 0.5) x ExposureTime, L 1-based, from memory of ISIS's
  `VariableLineScanCameraDetectorMap`). Report the time and ground differences. If it agrees, say so: frenchpeas will
  turn `test_hrsc_to_igc`'s placeholder into a real manual test.
* **HiRISE summing and TDI (S51, new):** find a HiRISE cube with `Summing` > 1 or `Tdi` not 128 (look at the labels of
  the cubes on `/bigdata`; ISIS's test data may have one). `check_igc(cube, check_isis=True)`. Before the fix the
  handler assumed TDI 128, so a cube with TDI 64 was off by 32 lines: say how far it is now. If no such cube exists,
  say so.
* **LRO WAC sample subset (S50, new):** on the WAC cube, `isis_to_igc(f, band=3, subset=[l0, s0, nl, ns])` against the
  full image at (l0 + i, s0 + j), as `findings_rifle/0214_071_subset.py` does for the other instruments (extend it or
  copy it). Time about 0, ground well under a metre.
* `cd python; pytest --run-manual -p no:randomly tests/unit/isis_to_igc_test.py tests/unit/isis_support_test.py
  tests/unit/mars_igc_test.py tests/unit/bug_hunt_p15_test.py tests/unit/bug_hunt_p16b_test.py`

### 4. build-mspi-shared

```bash
cd /ssdata/smyth/geocal-repo
script/check_all.sh -j 20 --clean /ldata/smyth/geocal-build/build-mspi-shared
cd /ldata/smyth/geocal-build/build-mspi-shared && make install    # python tests with the preload (CLAUDE.md)
```

* `check_all.sh` all ok: golden passes with the AirMspiIgc archive remade on frenchpeas for `ImageGroundConnection`
  version 2 (`37749d3a0`).
* The MSPI python tests and `bug_hunt_p16b_test.py` with the preload.
* **Q and U rows (S52, new):** on a real AirMSPI L1B1 file with polarized bands: `AirMspiL1b1File(f, "660-Q")`
  (or whichever polarized swath the file has), `field_to_use()` is `"Q"`, and `AirMspiL1b1(f, ...)` reads Q values
  that match h5py's read of the same field; likewise U. Then `AirMspiIgc.band` set to a Q row's band reads that row.
* `0212_139_band.py` and `0213_airmspi_band_range.py` again (nothing should change from the second session).

### 5. Real scenes

* **E3 (finding 179) on ECOSTRESS's land/water mask:** batch A changed `MapReprojectedImage`'s averaging for a map
  rotated against its input, and ECOSTRESS's `l1b_proj.py:186`, `:199` reprojects to `res.map_info`, which is
  rotated. Rerun the second session's `p17r_scene/p2_lwm.py` (orbit 06415 grid, `SrtmLwmData` subset as
  `l1b_proj.py` does). The second session counted 4,370,144 land pixels in 2.0 and 4,249,394 in 1.28. Report the new
  count, how many pixels differ from the second session's 2.0 result, and where (coast lines only is expected; the
  averaging is now about 1 x 1 instead of 1 x n). This is a number change for the maintainer to judge for ECOSTRESS
  (and for 1.28 under D13): describe it plainly, with an image or a histogram of where the changes are if easy.
* **S1 (`MemoryMultiBand`):** if MAIA or OCO-3 runs, check a real multiband in-memory copy; otherwise skip.

### 6. If time is left

* `script/bug_hunt/without_builds.sh` (batch B's S57 unsets `GDAL_PAM_ENABLED`; `nitf_driver_round_trip` should now
  pass in every build). About 15 minutes a build.
* The AirMSPI classes under the thread sanitizer (open since Phase 10).

## Rules

* Write every result into `rifle_session_dec2026_3.md` as you go, and commit on the `rifle_dec3` branch (explicit
  paths, never push). Frenchpeas pulls it back.
* Decided (don't reopen): everything in `bug_hunt_p16_decisions.md`; 206/208; D5's 1 px default; 137; 139's gimbal
  side effect; no reports outside JPL; the 1.28/2.0 `tp_collect` and `dem_generate` differences accepted.
* For a new finding, add a row to `bug_hunt_findings_rifle.md` with a reproducer under
  `script/bug_hunt/findings_rifle/`, as before.
* Fix nothing on rifle unless the maintainer agrees; the fixes are made on frenchpeas.
