# Rifle session, December 2026 (fix plan 2 §16)

Started 2026-11-30 at `cf253627c`, Sonnet. Plan: `bug_hunt_fix_plan_2.md` §16 and `phase10_rifle_brief.md`.
Logs in `/ldata/smyth/geocal-build/build-pixi/*_p16.log`. Update after each step.

## Steps
1. [x] build-pixi: make all (`make_all_p16.log`, exit 0)
2. [x] make check 223/224 (copernicus expectation fixed, recheck pending), install ok, installcheck 2512 pass, 1 fail (item B)
3. [x] build-mspi-shared: all, check 224/224, install ok, pytest 2533 pass / 4 fail (explained)
4. [ ] MSP rechecks (rsm_samples_compare, rsm_fit_msp_compare, rpc_msp_compare)
5. [ ] 71/157 real cubes (0214, 0215); 139 MSPI; MAIA, OCO-3
6. [ ] brief items 4-6, TSAN AirMSPI

## Results
Step 1 ok. Step 2: `make check` 223 of 224 pass (`make_check_p16.log`); `make install` ok.
**Open item A:** `copernicus_dem/near_dateline` (`lib/CartLab/copernicus_dem_test.cc:34`) fails, also after install:
`height_reference_surface(Geodetic(70, 179.99))` is 2.5585, test expects 2.56005 (0.06%; tolerance 1e-4 %). Needs the
Copernicus tiles (`AFIDS_COPERNICUS_DEM`), so frenchpeas never ran it.
**Decided (maintainer): update the expected value to 2.5585** (done in `copernicus_dem_test.cc`; rebuild and recheck after installcheck). Probably the Phase 11 P4 (D2, `32551acea`) pixel
convention / edge interpolation change; not yet confirmed. Decide: update the expectation or fix. Not changed.

Step 2 installcheck (`installcheck_p16.log`): 2512 passed, 210 skipped, 39 xfailed, **1 failed**.
**Open item B:** `bug_hunt_p02_test.py::test_f84_gdal_vicar_write_error` (passes on frenchpeas). With a 4096 byte file
size limit, `GdalRasterImage("fd_g.img","VICAR",...)` write + close raises the RuntimeError ("Writing failed for GDAL
file fd_g.img: Call to zvwritw failed", so geocal's side is right), and then the process aborts (exit 134):
`terminate called after throwing an instance of 'VicarGdal::VicarException'`, with a garbage `what()` (dangling
string), so the test's `subprocess.run(text=True)` dies with `UnicodeDecodeError`. An uncaught exception from the VICAR
GDAL plugin (destructor or exit time) on rifle's env; not investigated further. Repro: `/tmp/f84/t.py`. To do: find
whether it is at `close()`/`del` or at exit, and whether frenchpeas's plugin build differs. Not fixed.

Item B, plugin check (2026-11-30): build-pixi has `vicar-gdalplugin 1.14 hac6b8dd_0` and `vicar 1.14 hb0f4dca_2`; the
local channel (`/home/smyth/Local/afids-conda-package/afids-conda-channel`) has newer builds (`vicar-gdalplugin`
`_1`, `_2`, `_3` incl. `h7796b38_3`; `vicar` `_3`, `_4`). The plugin loads from the env's `gdalplugins`, links the env's
GDAL 3.13.3. Possibly stale; to try later: the newer plugin (an env update: gotchas 9 and 11 apply, so on a copy or
with the procedure). Not changed.

Step 3 (`build-mspi-shared`, logs `p16_*.log`, scripts `run_p16.sh`, `run_p16_py.sh`): make all, check (224 of 224),
install ok. pytest with the preload: 2533 passed, 186 skipped, 39 xfailed, 4 failed: `test_f84_gdal_vicar_write_error`
(item B again) and `misc_test::test_run_tee_file_and_multiline`, `test_run_tee_failure`,
`job_database_check_and_run_test` (the `libtinfo` message from child `/bin/sh` under `LD_PRELOAD`: expected here, they
run in build-pixi, where they passed). The AirMSPI classes' tests ran and passed.

## Step 4: MSP rechecks (logs in `/ldata/smyth/geocal-build/build-pixi/p16_msp/`)
`rsm_samples_compare.py`, all cases (`samples.log`), geocal at `cf253627c`:
* Cases 1 to 3, 5 to 7 read; geocal against MSP: forward max 0.0017 to 0.0055 m (was 2.9 cm before the 201 fix),
  inverse max 7e-7 pixel (case 5: 6.7e-4 pixel). Both differ from the spreadsheets as before (known errors).
* **Open item C: case 4 (`i_6130d`, the multi-section grid, nonzero offsets) fails to read:** `RuntimeError: Can't read
  the RSM of this image segment: its RSMGGA TRE can't be read. RsmGrid says: 'utf-8' codec can't decode byte 0x80 in
  position 15855`. So the 202 fix gives a clear message but the file still doesn't read; the TRE has a binary byte where
  the reader expects text (INTORD / cubic RSMGGA fields?). Case 4 is the one the fix plan says checks the cubic against
  MSP. To investigate.
* Message "fullr number is out of range" at the end of the log: not yet traced (MSP, case 4 or 7?).
