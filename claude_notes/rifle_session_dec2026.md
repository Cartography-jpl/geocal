# Rifle session, December 2026 (fix plan 2 §16)

Started 2026-11-30 at `cf253627c`, Sonnet. Plan: `bug_hunt_fix_plan_2.md` §16 and `phase10_rifle_brief.md`.
Logs in `/ldata/smyth/geocal-build/build-pixi/*_p16.log`. Update after each step.

## Steps
1. [x] build-pixi: make all (`make_all_p16.log`, exit 0)
2. [~] make check (223/224), make install ok, installcheck running (`installcheck_p16.log`)
3. [ ] build-mspi-shared rebuild + tests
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
