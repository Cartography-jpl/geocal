# Phase 10 on rifle: brief for F12 and F14 T5

Written 2026-11-29 by the frenchpeas session that runs Phase 10 (geocal-repo-8a, Opus), at `6f4f58d46`. It is for
a Claude session on rifle. Phase 10 is the bug-finding phase of the modernization plan:
`claude_notes/bug_finding_plan.md`. Everything that frenchpeas can do is done: steps F0 to F11, F4b, F14 T0 to T3,
and the candidates. There are 161 findings in `claude_notes/bug_hunt_findings.md` §2. What is left needs rifle's
data, MSP, ISIS and MSPI-Shared. F13, the fix plan, is being written on frenchpeas at the same time. Rifle's
findings are added to it when they come back.

## 0. Before you start

* On rifle, the maintainer pulls `develop_2_0` from frenchpeas. Work moves only by a pull on rifle; see "rifle" in
  `CLAUDE.md`'s machine table. Check that `git log -1` is at or after the commit that added this file.
* Then rebuild `build-pixi`: `make -j 20 all`, `make -j 20 check`, `make install`, `make -j 20 installcheck`.
  Rebuild `build-mspi-shared` too. Both should pass before anything else. Note how ISIS and MSPI-Shared tests are run
  in `CLAUDE.md` ("Two test environments on rifle").
* Read the plan first: `bug_finding_plan.md` §3 (the rules), §4 F12 and F14, §8.2 (F12 as changed by the review).
  Then read §1 of `bug_hunt_findings.md` (how a finding is recorded) and the "What" column of §2, so you know
  what is already known. The tools are in `script/bug_hunt/`; its `README.md` says how to run them. `py.sh` and
  `py128.sh` run a program under 2.0 and 1.28. Check their paths on rifle, since they were written on frenchpeas.
* Rules: change nothing under `lib/`, `python/geocal`, `python/bin`, `cxx_python_rules/` or `unit_test_data`.
  Phase 10 finds; it doesn't fix. Every finding needs a small program that shows it with numbers against the
  contract, or "by reading" with the exact lines.

## 1. What to do, most important first

1. **MSP against geocal for RPC and RSM** (plan §8.2 item 1, F12 item 2). For real NITF files with RPCs and RSMs,
   and for RSMs geocal fits and writes, compare `image_coordinate` and `ground_coordinate` between MSP (`IgcMsp`)
   and geocal over a grid that includes the corners, the last line and sample, and the top and bottom of the
   height range. Include the F10.3 question: a multi-section RSM that geocal writes and MSP refuses. Also check
   the findings frenchpeas made without MSP:
   * 104: a single-section `RsmGrid` read from its TRE has a line range of 0 to 0. Does MSP read geocal's grid
     TRE right?
   * 105: grid TRE overflow with 5 or more fractional digits.
   * 107: the RSMIDA FULLR/FULLC and ground domain. Does MSP accept or use them?
   * 109: the ends of the height range.
   * 110: section fits.
   * 158: an RPC with a pole inside a small image.
   MSP is an independent implementation, so a difference is a finding in one of the two. Say which by the spec
   (STDI-0002) where you can.
2. **`conform_drv.py` and `oracle_drv.py` over real objects** (§8.2 item 2): real orbits, cameras and RSMs; the
   AirMSPI classes, which this phase has never run, nor under the thread sanitizer; the ten classes that need JPL
   data (see the F4 and F5 step records); the classes with no factory object. Then check by running the
   findings that frenchpeas could only read:
   * 139 (`AirMspiIgc`: `l1b1_file_name`, `band`, `set_gimbal`);
   * 137 and 138 (`GroundMspiOrbit` angles, `MspiCamera` with an extra config) on real MSPI configurations;
   * 136 (are AFIDS's Copernicus tiles Float32? If so, the multifile DEMs truncate real heights).
3. **ISIS and VICAR data** (§8.2 item 3):
   * finding 71;
   * finding 157 (the CTX sample subset; `read_kernel_from_isis`; `find_isis_kernel_file` with a failed
     download);
   * candidates K15 (`TiePointCollectPicmtch`: image 2's map) and K17 (`LroPdsToIsis` and `spiceinit web=true`,
     the dangling relative symlinks);
   * the open F8.3 questions in the F8 step record.
4. **F4b's chain on a real scene** with ground truth (§8.2 item 4). This is `script/bug_hunt/sba_truth.py`'s
   method on real images: collect tie points, disturb the parameters by a known amount, and check that the
   adjustment returns to the truth. Run it once with refraction on: finding 143 says the residual leaves it out.
5. **The real pipelines, 1.28 against 2.0, as a smoke test** (F12 item 1): `sba`, `igc_project`,
   `dem_generate`, RSM generation, tie point collection, and the AirMSPI and ISIS paths, with the outputs
   compared numerically. 11,000 comparisons on frenchpeas found no numeric difference, so expect none, and
   explain any you find.
6. **F14 T5** (`third_party_testing_plan.md` §5): the tier C windows and the ECOSTRESS and EMIT command lines on
   real inputs, in the previous env and the current one (`script/bug_hunt/env_compare.sh`). This also settles the
   test data variable name and paths the plan leaves to T5.

Time: the plan says about a week plus two days. Items 1 and 2 matter most. If time is short, stop after them
and say what was not done.

## 2. Recording, so that the two machines don't collide

frenchpeas edits `bug_hunt_findings.md` and the F13 plan in the meantime. So on rifle:

* Record findings in a new file, **`claude_notes/bug_hunt_findings_rifle.md`**, with the same columns as §2 of
  `bug_hunt_findings.md`. Number them from **201** so that frenchpeas can still add numbers below that. Put a step
  record per item of §1 in the same file, in the form of the records in §3 of `bug_hunt_findings.md`: what ran,
  what was found, what was not done, and the time.
* Put the programs in `script/bug_hunt/findings_rifle/` (`0201_name.py`, ...), and new tools in
  `script/bug_hunt/`.
* For a finding frenchpeas made that rifle's run settles, such as one marked "by reading", add a line to a
  table "Earlier findings settled on rifle" in the same file. Don't edit `bug_hunt_findings.md`.
* Commit as you go, with explicit paths only, and don't push. These Phase 10 commits are allowed by the
  modernization exception. The maintainer brings rifle's commits back to frenchpeas, as with the earlier
  "Merge rifle" commits. frenchpeas then merges the file into the main table and the fix plan.

## 3. What to send back

When done, or when stopping, write the summary at the top of `bug_hunt_findings_rifle.md`:
* the numbers;
* the findings that matter most;
* which items of §1 ran and which did not;
* anything that changes frenchpeas's findings, such as a finding that doesn't hold on real data, or a
  "by reading" one that turned out wrong.

## 4. Added after the brief went out (2026-11-29, from findings 162 to 186 and the final review)

rifle started before these. If the session there sees this file again (after a new pull), add them to §1:

* Item 1: GLAS/GFM against MSP as well as RPC and RSM.
* Item 2: planet objects (Mars, the Moon) through `conform_drv.py` (no planet class is in the factory); finding
  186's `Srtm90mDem` question (`AirMspiIgc` against `AirMspiIgcCollection` over ocean).
* Item 3: K53 (LRO NAC `tspace` and `SpatialSumming`, against ISIS `campt` on a summed cube); K54 (`IgcMsp` and
  CSM's first pixel centre, for plugins other than RPC); 173 (the ray caster's look vectors against
  `ground_coordinate`, with `match_isis`); 177 (`GdalDem` heights in a foot projection, if rifle has such a DEM).
* Item 4: against real control points where there are any, not only disturb and recover.
* New: the MAIA and OCO-3 tests and mypy against 2.0 (F8.7, plan §8.4 b); which of geocal's tests that skip on
  frenchpeas really run on rifle (F10.3).
