# Rifle session, second December session (fix plan 2 §16)

Started 2026-12-01 at `d3080e15a` (branch `rifle_dec2`), Opus with Sonnet subagents. Brief:
`rifle_brief_dec2026_2.md`. Logs in `<build>/p17r_*.log`. Update after each step.

## WHERE TO RESUME
Env updated from the lock (below). Step 1 done, all green. Steps 2 (MSP, `build-pixi/p17r_msp/`), 3 (ISIS,
`build-pixi/p17r_isis/`) and 4 (build-mspi-shared, reconfigured for cspice, `build-mspi-shared/p17r_*`) running in parallel
(Sonnet subagents; new reproducers numbered 0216-0229 MSP, 0230-0239 ISIS, 0240-0249 MSPI). Step 5 also running (`build-pixi/p17r_scene/`, 0250-0259).

## Steps
0. [x] Env: build-pixi updated from the committed lock
1. [x] build-pixi: configure, all, check 225/225, install ok, installcheck 0 failures
2. [ ] MSP rechecks
3. [ ] ISIS
4. [ ] build-mspi-shared
5. [ ] Real-scene checks
6. [ ] If time is left

## Env (step 0)
The pull was already done (HEAD `d3080e15a`, after `bbd8ee480`). The plugin (`hb0f4dca_3`) and expat (2.11.0) matched,
but **the env did not match the lock otherwise**: `pixi.toml` had the channel's `spice` where the lock has conda-forge
`cspice` (`aa00b359c`), and the afids packages were older builds (afids `hac6b8dd_2` against `hb0f4dca_6`, vicar `_2`
against `_4`, libblitz `_1002` against `_1003`, pynitf `_2` against `_3`, ...; gettext, openblas, libtirpc and xorg-libxpm
dropped). Updated with `make -C env update-env` (`env/Makefile.local` on rifle gives the rifle paths, MSP and ISIS;
log `build-pixi/p17r_update_env.log`, exit 0). Backups: `build-pixi/pixi.{toml,lock}.before_p17r`. Now `pixi.toml` differs
from the committed one only in the `configure =` line. SPICE is now the shared `libcspice` (headers in `include/cspice`),
so build-pixi is reconfigured (same arguments) before the build. build-mspi-shared uses build-pixi's env (no own
`pixi.toml`), so it gets the same env and needs the same reconfigure.
The env update procedure (gotcha 11) for this lock was done on frenchpeas at `aa00b359c`
(`env_update_2026_11_28_cspice.md`); rifle's step 1 tests are the check here.

## Step 1: build-pixi (`run_p17r.sh`, logs `p17r_configure.log` ... `p17r_installcheck.log`)
Reconfigured (same arguments; SPICE now `-lcspice` from the env), `make all`, `geocal_test_all`, `make check`: **225 of
225 pass** (`copernicus_dem` included). `make install` ok. `make installcheck`: **2599 passed, 211 skipped, 5 xfailed,
0 failed** (`test_f84` included). frenchpeas: 2525 passed, 288 skipped, 2 xfailed.
