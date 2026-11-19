# Phase 10: findings

The list of what the bug-finding phase finds (`bug_finding_plan.md`; Phase 10 of the modernization plan). **Nothing
here is fixed by this phase.** The tools are in `script/bug_hunt/` (its README says how to run them); results and
scratch files are in `geocal-build/bug_hunt/`.

Contents: 1 how a finding is recorded; 2 the findings; 3 the record of each step; 4 notes for later steps.

## 1. How a finding is recorded

One row per finding in §2, and a small program in `script/bug_hunt/findings/` named by the finding's number. Most are
in the form `cmp.py` reads, so `py.sh python cmp.py findings/NNNN_x.txt` runs it under geocal 2.0 and 1.28.

| Column | Values |
|---|---|
| Effect | **W** wrong result, no error; **C** crash, abort, hang or out of bounds read; **E** wrong or missing error; **L** leak, or data lost on a failure; **A** API missing or changed |
| Input | **V** valid; **I** invalid (a bad argument, a default constructed object); **ENV** depends on locale, paths, disk or environment |
| Reach | **py** from python; **C++** only from C++; **build** only in a rare build or environment |
| Age | **old** (1.28 does the same) or **new** (a regression) |
| How | **confirmed** by its program, or **by inspection** |
| Step | the step of the plan that found it |

Priority follows from the columns: W and V first, C with V next, then the rest; C with I that is old is recorded
and not chased (decision 5).

## 2. Findings

| # | What | Effect | Input | Reach | Age | How | Step |
|---|---|---|---|---|---|---|---|
| 1 | **An image that `MaterialDetect` returns is unusable once the `MaterialDetect` is gone.** `closest_material_raster_image`, `material_raster_image` and `material_raster_image(Class_id)` return a `CalcRaster` that holds a C++ reference to the `MaterialDetect` (`material_detect.cc:26`, `:41`) and nothing keeps it alive. `img = MaterialDetect(...).closest_material_raster_image; img.read(1, 1)` crashes (or reads freed memory). With the `MaterialDetect` still held it works | C | V | py | old | confirmed (`0001`) | F0 |
| 2 | **A `RasterImageTileIterator` is unusable once nothing else holds its image.** It keeps a C++ reference to the image (`raster_image.h:531`) and the binding's constructor keeps nothing alive (`raster_image_nb.cc:19`). `it = RasterImageTileIterator(MemoryRasterImage(20, 30)); it.next()` reads freed memory: the sanitizer build reports a heap use after free in `RasterImageTileIterator::end()`; an ordinary build usually gives the right answer, and crashed once in the probe | C | V | py | old (the reference is in the C++ class; 1.28 has no sanitizer build to show it) | confirmed, sanitizer (`0002`) | F0 |
| 3 | `GeotiffFile.has_key` with a key number that isn't a GeoTIFF key (`-1`, `1000000`) crashes; the probe saw the same for `set_key` | C | I | py | old | confirmed (`0003_0006`) | F0 |
| 4 | `VicarFile.label_set` and `label_delete` with a property name of 3000 characters abort. The re-review's `vicar_name_check` covers file and parameter names, not a label's property | C | I | py | old | confirmed (`0003_0006`) | F0 |
| 5 | `VicarLiteFile::read_int` and `read_double` of one pixel don't check band, line or sample (`vicar_lite_file.h:518`, `:562`); reached through `VicarLiteDem.elevation`. `elevation(-1, 1)` returns 21324.0 and `elevation(1000000, 1)` returns 0.0, with no error | W | I | py | old | confirmed (`0003_0006`) | F0 |
| 6 | `MemoryRasterImage(image, 0, 1)` (0 lines per tile in the copy) never returns | C | I | py | old | confirmed (`0003_0006`) | F0 |

Findings 1 and 2 are the same kind: a C++ object that holds a plain reference to another, handed to python
with nothing keeping the other alive. Both are valid python. Findings 3 to 6 are in classes the earlier probe
had no object for (§3).

## 3. The record of each step

### F0: setup (2026-11-19, the Fable session geocal-repo-a6, at `2231fd4e`)

**What was made**

| Item | Where | Result |
|---|---|---|
| The findings list | this file, `script/bug_hunt/findings/` | — |
| The table of bugs already fixed | `script/bug_hunt/known_bugs.tsv` | 79 rows from the triage, review passes 1 and 2 and the re-review, each with its fix commit (all 79 commits checked to exist) and the steps that ought to find it |
| The risk map | `script/bug_hunt/risk_map.py`, top 60 in `bug_hunt_risk_map.md` | 366 files ranked |
| The tools in the repository (decision 3) | `script/bug_hunt/` | The run scripts for 2.0, 1.28 and the sanitizer build with no fixed paths; the typed probe, `misc_one.py` and `cmp.py` moved from `geocal-build/` and changed to use the new factory; each tried |
| The instance factory | `factory.py`, `factory_index.py` | See below |

**The table of fixed bugs says where the bugs have been.** By effect and input:

| | Valid input | Invalid input | Environment |
|---|---|---|---|
| Wrong result, no error | **40** | 2 | 2 |
| Crash | 10 | 12 | — |
| Wrong or missing error | 3 | 3 | 1 |
| Leak or lost data | 2 | — | 2 |
| API | 2 | — | — |

Half of all the bugs fixed so far are wrong results on valid input. 33 of those 40 came from Phase T, where tests
were written by hand for code that had none; the reviews and the probes found 7. That supports the plan's main
bet (F4 and F5: checks that know the right answer), and it corrects one thing the plan says: its §2.2 reads as if
few such bugs had been found. Many were, but only by writing tests one class at a time.

**The factory.** An object comes from a golden archive, from the python tests' table of constructor calls
(`swig_smoke_table.py`, which has one for every constructible class; under 1.28 the table as it was at
`swig-final`), from extra entries for classes with modes, or from a property of one of those.

| | geocal 2.0 | geocal 1.28 |
|---|---|---|
| Bound classes | 356 | 439 (78 are SWIG's `BlitzArray_*` and `vector_*` helper classes) |
| With a real object | **288** | 363 |
| With none | 68 | 72 |
| With an object in both versions | 281 | |

The 68 without an object in 2.0: 52 abstract bases and other types python can't construct, 6 `IbisColumn_*`
(only reachable through an `IbisFile` method), and 10 that need data frenchpeas doesn't have (MSPI-Shared, the
Copernicus, TREx and DID data). rifle will have those 10.

**The earlier probe had a real object for 174 classes, not for all it could have.** The typed probe of the
re-review (and of its B5 rerun) used a factory of 40 hand-written constructor calls. Twelve of them were wrong
(they opened a NITF file as a VICAR file, or left out an argument) and the error was swallowed, and the golden
archives that name a data file by the token `@GEOCAL_TEST_DATA@` (30 of them) could not be read at all. So for
about 110 classes the probe called only constructors and static functions. This is the plan's §0.3 item 4 again:
a check that didn't check, and nothing reported it. The new factory prints the classes it has no object for.

**The probe rerun with the new factory** (ordinary build, all 357 classes, 21,031 calls, `geocal-build/bug_hunt/typed_plain.txt`):
clean except findings 1 to 6, the `SLOW` rows the re-review already lists, `VicarArgument`'s exit (left by
decision), and `Fftw2d*` with a size of 1,000,000 (slow, not a defect). Most of the 284 failing calls of the first
run were finding 1: the probe passed the orphaned image to other classes (`Resampler`, `IgcSimulated`,
`GdalRasterImage.save`, ...), which crashed reading it. The factory now keeps the parent of such an object alive
unless asked not to. The sanitizer build has not been rerun with the new factory yet: that is the first thing
for F1.

**Seen on the way, not findings in 2.0**
* 1.28 crashes reading a property of a real object for 20 of the factory's objects (`Rsm`, the `HdfOrbit` and
  `OrbitArray` classes, `FrameCoordinateWithDerivative`, `GdalBase`, `Resampler`, ...). 2.0 reads every property
  of every object without a crash. F5's comparison needs a skip list for 1.28.
* 1.28 can't read 7 of the golden archives ("unregistered class": triage row 56, fixed in 2.0).
* 1.28's `Vector_X` classes can't be made from a list (triage row 72); the factory works around it there.
* A probe wrote `mul.tif.aux.xml` into `unit_test_data` (GDAL statistics for a file opened there). Removed;
  the run scripts now set `GDAL_PAM_ENABLED=NO`. `git status` after each run stays the rule.

**Rule 5 (test a method on known bugs)** was not exercised in F0: it needs a build of a tree with a fix undone,
and F0 built nothing. The README says how; the first step that adds a method does it.

Time: about half a day of session time, 25 minutes of machine time.

## 4. Notes for later steps

* **A new check for F5, from finding 1: an object against its parent's lifetime.** For every object the factory
  gets from a property or method of another, drop the parent, collect garbage, and use the object
  (`factory.instances(name, drop_root=True)`). 105 classes have an object reached that way today. The same
  for an object built from another (finding 2): construct it from a temporary. Run it in the sanitizer
  build, where a use after free is reported at once.
* **A sweep for F3, from findings 1 and 2: every class with a reference member.** 25 members in `lib/` are C++
  references (`grep -rnE '^\s+(const\s+)?[A-Za-z_:<>, ]+&\s+[a-z_0-9]+;' lib`). Most are local helper objects
  that don't outlive a call. To check: `IbisColumn` (`ibis_file.h:55`, a reference to its `IbisFile`),
  `AutoDerivativeRef` (`auto_derivative.h:162`), `ThreadPool`'s helper (`geocal_thread_pool.h:131`). Then the
  same question for raw pointer members.
* **F1 starts with the typed probe in the sanitizer build with the new factory** (about an hour with 8
  processes), since about 110 classes get their methods probed there for the first time.
* **The table gives one object per class.** F4 needs the modes: `BUILD` in `factory.py` has the first few
  (coordinates at the pole and the date line, a leap second, images of other shapes); extend it per interface.
* **Objects must be the same in both versions for F5.** The index of each version lists where a class's objects
  come from; use the entries both have (the archive ones, and the table entries that didn't change since
  `swig-final`).
