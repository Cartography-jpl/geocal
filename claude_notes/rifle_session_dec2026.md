# Rifle session, December 2026 (fix plan 2 §16)

Started 2026-11-30 at `cf253627c`, Sonnet. Plan: `bug_hunt_fix_plan_2.md` §16 and `phase10_rifle_brief.md`.
Logs in `/ldata/smyth/geocal-build/build-pixi/*_p16.log`. Update after each step.

## Steps
1. [x] build-pixi: make all (`make_all_p16.log`, exit 0)
2. [ ] make check, make install, make installcheck
3. [ ] build-mspi-shared rebuild + tests
4. [ ] MSP rechecks (rsm_samples_compare, rsm_fit_msp_compare, rpc_msp_compare)
5. [ ] 71/157 real cubes (0214, 0215); 139 MSPI; MAIA, OCO-3
6. [ ] brief items 4-6, TSAN AirMSPI

## Results
Step 1 ok. Step 2: make check started (`make_check_p16.log`).
