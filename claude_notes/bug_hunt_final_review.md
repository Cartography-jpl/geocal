# Phase 10: the final review (plan §8.6 item 2)

Written 2026-11-29 by the session geocal-repo-cd (Fable), which took no part in the bug hunt, at `1aef4f99b`.
Read: `bug_finding_plan.md`, `bug_hunt_findings.md` (all of it), `bug_hunt_fix_plan_2.md`, `phase10_rifle_brief.md`,
the risk map. Nothing was run but a few greps; where I checked a claim it says so. Nothing here changes code.

**In one paragraph.** The phase did what it set out to do for the question "did the modernization break
numbers": no. For the question "what is wrong in 2.0" it stopped while every method that reads code was still
finding at its highest rate, so the list is a sample, not a census. Fix plan 2 is sound in order and in most
decisions; I would answer D7a and D13 differently, add a downstream gate, and not quote the number 400.

## (a) What no step looked at, most important first

1. **Wrong in both directions.** Every check that "knows the answer" made its own truth: round trips, finite
   differences, simulated scenes, an object against its copy. A convention that is wrong the same way forward and
   back (an aberration sign, the refraction size, a frame rotation, a datum) passes all of them. The only outside
   references used are PROJ through `osgeo` and, on rifle, MSP. SPICE as a second source for frames and time was
   planned (F4) and not done. Rifle item 4 is "disturb and recover" again, not surveyed control.
2. **Second cases, on purpose.** The readers' findings sit in the second band, a nonzero start, a rotated map,
   the southern hemisphere, the last cell. F4 ran one or two objects per class at fixed points; the factory's
   modes are "the first few"; no random input, though `hypothesis` was approved for it. The collections with
   images in them (`IgcCollectionRollingShutter`, `IgcCollectionOrbitData`, `IgcMultiplePass`) were never
   checked, and that is the parameter bookkeeping the plan itself called a classic place for an off by one.
3. **Other planets.** `conform_one.py`, `factory.py` and `oracle_args.py` name no planet class (grep: 0).
   Findings 97, 103 and 121 are all planet cases and all came from readers. No Mars kernels on frenchpeas, and
   the rifle brief doesn't ask for planet objects.
4. **Aliasing and array layout as behaviour.** 112 (55 properties, new in 2.0) got through F0 to F10 because
   every oracle compares a value the moment it is read. The fix plan's script sees only getters declared in the
   class's own header. An oracle "keep every returned value, change the object, compare the kept value", over
   the factory in both versions, closes the kind. The same for 115: 10 functions tried of about 280 with arrays.
5. **Serial against parallel.** 178 was seen by a reader. No oracle runs a call with and without a pool or
   threads and compares. No thread sanitizer ran in this phase.
6. **The programs.** 10 of 48 were run with outputs compared (F8.1), none of the numeric ones (`sba`,
   `tp_collect`, `igc_project`, `dem_generate`, the `rsm_*`). `/data2/smythdata/NitfSamples` (F12 item 3, on
   frenchpeas) appears in no record.
7. Smaller: the old class version branches of `serialize` (34 version tests in `lib/`; I didn't check which the
   golden archives reach); macOS, which `env/osx` supports; run time and memory against 1.28.

## (b) The "not done" lines that matter

1. **F11 was a fraction of what the plan describes.** One reader per set, 12 to 20 minutes for 8,000 to 14,500
   lines; the second reader wasn't done; the 223 binding files were swept, not read, and that is where every
   regression was. Items 2 to 4 of F11 (all overrides of a virtual side by side, comments against code, the
   TODOs, open triage rows and GitHub issues) have no record and no decision to drop them.
2. **Rule 5 was never done by undoing a fix** (F0, F1, F4, F5, F7 and F11 each say so). For F4, one of the four
   known bugs tagged for it was within its reach. So no method has a measured miss rate, and F0 showed what an
   unmeasured probe hides (110 classes with no object, unnoticed for two reviews).
3. **§8.1 item 5**, the list of classes where every call returned a failure, NaN or nothing: not done. With
   1,306 of 4,115 overloads never returning, which classes had no check at all is still not known.
4. **Mutation: 12 of 20 files, 84 changes.** The 25 survivors led to 72, 95, 96, 101 and 158. That is the best
   yield of any machine method, it aims the reading, and it stopped at a sample.
5. **F4b not done:** `DemGenerate`, `SurfaceImageToImageMatch`, `PyramidImageMatcher`, the pool path, and
   rolling shutter, RPC and RSM connections through the resamplers.
6. **F14 T3:** the `gdalwarp` bilinear and cubic difference (27 percent of pixels) is "cause not established".
   CLAUDE.md gotcha 11 says every difference is explained before an env is adopted. The 3.9 env wasn't compared.
7. **"1.28 not run" on about 16 findings** (98, 101, 108, 110, 127, 129, 130, 135, 137, 138, 143, 144, 145, 155,
   178, 180), which the fix plan counts as old. For 143 I looked: the C++ residual is the same at `swig-final`,
   so old is likely. Run each under `py128.sh` in P0; D13 and "every wrong number is old" rest on it.
8. **11c** (7.7 lines off under a decimal comma, not located) and **K27** (an HDF5 open that failed once under
   load, where the inventory says HDF5's thread safety is assumed) are carried with no step.

## (c) Fix plan 2

The step order (P0, the regressions, then wrong results) is right. What I would change:

* **Order.** Pull 84 (a full disk gives status 0 and a cut file) and 143 with 173 (the bundle adjustment's
  bias) up beside P2. Put P4 (D2) after them, as its own batch: it moves the border of every projected product.
* **A downstream gate, which the plan lacks.** §5 lists about 60 intended changes in numbers. ECOSTRESS, EMIT
  and MAIA need that list, and a before and after run of their own outputs per batch on rifle. P16 has one
  rifle run at the end.
* **D1.** Agreed in aim. But 157 fixes in old code with thin tests is a risk of its own (batch 1's fix of 14
  added a heap overflow). Rerun `conform_drv.py`, the oracles and F4b after each batch, not only in P16.
* **D2b.** Agreed. GDAL's NITF driver takes IGEOLO as pixel centres, which is also my memory of MIL-STD-2500C;
  I did not check the text.
* **D3.** Copies for value types: yes. Read only array views: first list the array properties people write
  through on purpose (`MemoryRasterImageFloat.data`); a blanket change is a second API break.
* **D7a: differently.** The planet classes return planetocentric latitude by a documented convention
  (`ground_coordinate.h:61`), and `Geocentric` is the Earth's form of that. Making `.latitude` geodetic means
  `Geocentric(lat, lon, h).latitude != lat`, silently. Nothing in `python/geocal` or `python/bin` builds a
  `Geocentric` (grep: 0). Fix the callers (59), say in the interface comment what `Geocentric` returns, and
  leave the class.
* **D13: differently.** No silent number changes into `maintain_1.28` (44, D6's copies, and P4's edges, which
  §8 lists for 1.28) unless a user of 1.28 asks. Crashes and loud errors, yes.
* **Classification.** 47 is a contract mismatch, not W (see D7a). 136 is W only if the Copernicus tiles are
  Float32 (rifle). 100, 122, 137, 154 and 177 say themselves that the contract is unclear: the maintainer should
  rule on those before P0 turns them into `xfail` tests. 50 has no caller: lowest of P5.
* **§9.** Add the aliasing oracle of (a)4 and a mutation run over the rest of the risk map.

## (d) The estimate

The direction is fair, the number is not. Chapman's formula with an overlap of 2, between methods that sample
different populations, is not an estimate; I would drop "about 400" and "150 to 1,000". What the records do
support: the yield per reader hour did not fall, even in the top files of the risk map, with readers who spent
about a minute per 700 lines, and 30 of 56 passing remarks were real. So there are more than have been found,
with no upper bound. Two things the section should say and doesn't:

* **Severity.** Of 186 findings perhaps ten change a real product (8, 36, 57, 84, 112, 115, 118, 143, maybe
  136 and 179). Three of them came in the last two days, so the large ones are not exhausted either.
* **"New in 2.0 is nearly done" is weaker than written.** A whole kind (112 to 114) was found at the very end
  by a new pattern, and the binding files have not been read.

The per hour table mixes session time with the wall time of four parallel sub-agents; not comparable.

## (e) Anything else

* **The rifle brief was written before findings 162 to 186.** Add: K53, K54, 173 (21 m with
  `NoVelocityAberration`, which `match_isis` sets), 177, 186's `Srtm90mDem`. And what it misses: GLAS/GFM
  against MSP (`glas_gfm_test.py` already uses `IgcMsp`), planet objects through `conform_drv.py`, mypy and the
  tests of MAIA and OCO-3 against 2.0 (F8.7, §8.4b), which of the skipped tests really run on rifle (F10.3), and
  item 4 against real control points.
* **Checks that didn't check** are recorded about a dozen times, each caught by luck or care. The ones not
  caught are not in the record. That is the case for (b)2.
* **My recommendation.** Start the fixes now: P0, P1, P2, 84, 143. Beside them run the cheap machine items,
  which need no decision: the 1.28 runs, the mutation run, the aliasing oracle, the modes for F4, §8.1 item 5.
  A second reading round, two readers per file, after the first fix batches, when the tests are stronger.
