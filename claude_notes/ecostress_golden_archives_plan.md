# ECOSTRESS serialization examples for the golden archive tests

Written 2026-11-13 on frenchpeas, updated 2026-11-14. This covers what was left of Phase 0 step 5 of
`cpp_modernization_and_library_plan.md` ("the real downstream archives, mainly ECOSTRESS, embedded in HDF5
files", also §10 open item 1 and the "Before starting" note of Phase 4).

**Status (2026-11-14): done for Phase 4.** The corpus is in `unit_test_data/golden/ecostress/` and
`ecostress_archive_check` reads it in `make check`. §0 is what exists now; §1 to §7 are the investigation of
2026-11-13 it came from, kept for the reasoning (where they differ, §0 is right). What is still open is in
§0.5.

## 0. What is in the repository

### 0.1 Decisions (maintainer, 2026-11-14)

* Extract the archives and check in only those, not the QA files.
* The test lives in geocal, and is built from the ECOSTRESS sources.
* geocal must build without ECOSTRESS; the test is then skipped.

### 0.2 The three QA files

In `/data2/smythdata/geocal-build/` on frenchpeas (not in the repository).

| File | What | `/PythonObject` |
|---|---|---|
| `L1B_GEO_QA_03663_20190227T101223_01.h5` | ECOSTRESS end to end unit test, collection 3, PGE 8.03 | `Scene 1/scan_mirror`, `Scene 1/time_table`; the 12 `Pass N/*` datasets are empty |
| `L1B_GEO_QA_11779_20200803T133421_01.h5` | Collection 3 production sample (`ECOv003`, PGE 8.03, build 0802, written 2026-10-09) | `scan_mirror` and `time_table` for 26 scenes; `Pass N/*` empty as well |
| `L1B_GEO_QA_38184_20250401T001052_0713_01.h5` | Collection 2 production sample (`ECOv002`, PGE 7.00, build 0713, written 2025-04-01) | `igccol_initial` and `igccol_sba` (`EcostressIgcCollection`, 72 MB of XML each, 7.2 MB gzipped), `tpcol` and `tpcol_sba` (`GeoCal::TiePointCollection`, identical bytes) |

So collection 3 only ever has `EcostressScanMirror` and `EcostressTimeTable` archives (archive version 20),
and collection 2 has the whole image ground connection collection and the tie points (archive version 18).
The collection 2 `igccol` is the valuable one: one archive with `EcostressIgcCollection`,
`EcostressImageGroundConnection`, `EcostressScanMirror`, `EcostressTimeTable`, `EcostressCamera` (with
`QuaternionCamera` and `EcostressParaxialTransform`), `GeoCal::OrbitOffsetCorrection` over an
`EcostressOrbit` (`HdfOrbit`, `OrbitArray`), `SrtmDem`, `DatumGeoid96`, `ScaleImage`, `GdalRasterImage` and
the two combined masks, with the camera, orbit and DEM shared between the 10 scenes through `shared_ptr`
(the Phase 5 case).

### 0.3 The corpus

`unit_test_data/golden/ecostress/` (7.7 MB, almost all of it the collection 2 `igccol_sba`): five archives
from the QA files, three older ones from the ECOSTRESS repository, a `MANIFEST` and a `README.md` with where
each file came from. `script/extract_ecostress_archives.py` extracts archives from a QA file.

The collection 2 `igccol` names production files (the orbit, ten L1B radiance files, the SRTM directory, the
EGM96 datum) and reading it opens them. The test replaces the names by stand-ins before reading and by
tokens after writing (table in the README). With those the whole 72 MB archive reads in about 3 s.

### 0.4 The test

`lib/GeoCalCore/Implementation/ecostress_archive_check.cc`, a program of its own (`check_PROGRAMS`, one
`TESTS` entry; `make ecostress-archive-check` runs just it). For each `MANIFEST` entry: the archive loads, the
object has the expected class, and writing it back gives the expected bytes (the archive itself, or what
geocal 1.28 wrote, as a file or a hash). Expected values that are not "the archive itself" were made with
geocal 1.28 and ecostress-level1 `27fabc7`; `develop_2_0` at `10703ee0` wrote the same bytes for every file.

* `configure --with-ecostress-source[=DIR]` (`config/m4/ac_ecostress_source.m4`). The default looks for
  `../ecostress-level1` next to the geocal source, so frenchpeas and rifle need no option.
  `--without-ecostress-source` turns it off.
* With the source, `geocal.am` compiles eight unchanged ECOSTRESS sources into `ecostress_archive/*.o` (a
  pattern rule; the `geocal/` include directory ECOSTRESS expects is a directory of links to the source
  headers, so no install is involved) and links them into the program. No ECOSTRESS build, AFIDS, SWIG or
  python is needed.
* *Until 2026-11-14* a header, `ecostress_archive_shim.h`, was included ahead of each ECOSTRESS source so
  that the unchanged `master` compiled. *Since:* ECOSTRESS has a branch `geocal_2.0` (modernization plan,
  "The ECOSTRESS C++ library"), configure only accepts a source tree on that branch, the shim is gone, and
  all 21 library sources are compiled (13 of them only compiled, as a check). The branch's `git log` is
  the list of source changes ECOSTRESS needs.
* Without the source the program checks the one pure geocal archive (the tie points), reports the others as
  skipped and exits with 77, which `make check` counts as SKIP. The collection 2 `igccol` is also skipped
  without the VICAR RTL or the EGM96 file in `$AFIDS_VDEV_DATA`. `script/check_all.sh` puts the counts
  ("8 ok, 0 failed, 0 skipped") in its summary.
* It is a separate program rather than a suite of `geocal_test_all` so a skip is visible, and so the
  ECOSTRESS classes are not registered in the main test program.

Results on frenchpeas, 2026-11-14: 8 ok with the ECOSTRESS source; 1 ok and 7 skipped in a build configured `--without-ecostress-source`.

### 0.5 Still open

1. **Later phases break the ECOSTRESS sources** (checked against the eight sources, 2026-11-14; the
   modernization plan's Phases 3–5 have the steps):
   * Phase 3 (GSL): `ecostress_image_ground_connection.h` includes `geocal_gsl_root.h`, for `root` and
     `root_with_derivative`. Those functions stay; if the header is renamed, the test's include directory
     gets a forwarding header.
   * Phase 4 (`std::array`): `ecostress_orbit.cc` line 113, `boost::array<double, 3> pos_off`, is assigned
     a look vector. A shim can't fix it; `decltype(CartesianFixedLookVector::look_vector)` in ECOSTRESS
     `master` compiles against 1.28 and 2.0.
   * Phase 5 (`boost::shared_ptr` to `std::shared_ptr`): every source. Proposed: a branch of
     `ecostress-level1` with the eight sources converted by `boost_to_std_ptr.py`, which
     `--with-ecostress-source` points at, so the archives are checked through the pointer conversion, the
     phase where they matter most. The alternative is the test reduced to the one geocal archive until
     ECOSTRESS itself moves. Decided 2026-11-14: the branch, called `geocal_2.0` (modernization plan §10).
2. **Phase 6 (nanobind):** the python path, once ECOSTRESS's wrappers and python are ported:
   `L1bGeoQaFile` reading these QA files (ECOSTRESS has `tests/unit/l1b_geo_qa_file_test.py`). The thing to
   watch is `serialize_read_generic_string` returning the right python class for an object whose class is in
   a second extension module.
3. ~~**rifle:** run the test there once, see §0.6.~~ Done 2026-11-14: 8 ok, 0 failed, 0 skipped; `make check` 214/214.
4. **Not covered by any real archive:** `EcostressOrbitL0Fix`, `EcostressOrbitOffsetCorrection`,
   `EcostressImageGroundConnectionSubset`, `EcostressTimeTableSubset`, `GroundCoordinateArray`,
   `EcostressRadApply`, `EcostressRadAverage`, `Resampler`, `SimulatedRadiance`,
   `GeometricModelImageHandleFill`. ECOSTRESS serializes these only in its unit tests or between its own
   processes, not into products, so synthetic archives (§5 step 3 below) were not made. Add them if one of
   these turns out to be persisted.
5. ~~`geocal.pc` lacks `-pthread` (§4).~~ Fixed 2026-11-14: `geocal.pc.in` has `PTHREAD_CFLAGS` and
   `PTHREAD_LIBS`.
6. In ECOSTRESS: `L1bGeoQaFile.tpcol()` fails on a collection 3 file, since the pass datasets are empty (§2).

### 0.6 The rifle check

Part of the "Phase 2 on rifle" row of the modernization plan. Nothing here needs data that only rifle has;
the point is a second machine (other compiler, BLAS and HDF5 builds) for the `igccol` hash and for compiling
the ECOSTRESS sources.

1. **Changed 2026-11-14:** the test needs the ecostress-level1 source on its `geocal_2.0` branch, which
   exists only on frenchpeas until it is pushed. With `master` checked out configure says so and the test
   is SKIP. (Before: the source at `27fabc7` or later, `git -C <dir> log -1`.) configure looks
   for it at `../ecostress-level1` next to the geocal source (`/ssdata/smyth/ecostress-level1` on rifle);
   if the checkout is somewhere else, either link it there or reconfigure with
   `--with-ecostress-source=<dir>`. Then fill in the rifle cell of the table in `CLAUDE.md`. Only
   `lib/*.{h,cc}` and `unit_test_data/L1A_RAW_ATT_00049_20180709T214305_0400_01.h5` are used, and nothing
   in the checkout is built or changed.
2. In `/ldata/smyth/geocal-build/build-pixi`, inside the pixi env: `make -j 20 all` (maintainer mode reruns
   configure; the summary should show `ECOSTRESS archive test source: yes` with the directory), then
   `make ecostress-archive-check`.
3. Expected: `8 ok, 0 failed, 0 skipped`, and `make -j 20 check` showing `ecostress_archive_check` as PASS,
   not SKIP. `script/check_all.sh` has the same line in its summary.
4. If something else comes out:
   * An ECOSTRESS source doesn't compile: record the error. The fix goes on ECOSTRESS's `geocal_2.0`
     branch.
   * `skipped` for the `ecostress+data` entry: the message says which of the VICAR RTL or
     `$AFIDS_VDEV_DATA/EGM96_20_x100.HLF` is missing from the build.
   * `c2_38184_igccol_sba` fails with another hash: don't update the `MANIFEST`. The rewrite is kept in
     `test_runs/ecostress_archive_check/` when the check fails (the message has the path); diff it
     against the uncompressed archive. The differences there should be: the archive version in the first
     line, the three path tokens, the minimum and maximum time of the orbit, and the class version of
     `VicarCartLabMultifile` (README, "The expected values"). A further difference in the last digit of a double
     would make this entry machine dependent, like the `fresh_write_machine_dependent` golden archives,
     and the test then needs a way to say so; anything else is a bug.
5. While on rifle, worth adding to the corpus (README, "Adding a file"): the production
   `l1_osp_dir/camera.xml`, which every L1B_GEO run reads (§3). More QA files aren't needed; the collection
   2 and 3 samples cover what the products hold.
6. Record the result in the progress log and strike item 3 of §0.5.

## 1. Summary

* The archives are gzip compressed Boost XML archives, stored as opaque HDF5 datasets under `/PythonObject` of
  the `L1B_GEO_QA` file. Extracting them needs only `h5py` and `gzip` (script in §7).
* The example file holds two usable archives, an `Ecostress::EcostressScanMirror` and an
  `Ecostress::EcostressTimeTable`. Its 12 per pass datasets (`igccol_initial`, `tpcol`, ...) are **empty** (§2).
* The top level class of each archive is an ECOSTRESS class, so geocal alone can't read them. The ECOSTRESS
  C++ sources that define those classes have to be compiled and linked in. That is cheap: 20 of the 21
  ECOSTRESS library sources compile against today's `develop_2_0` with a three line shim (§4).
* Proof of concept result: with the real ECOSTRESS classes, both geocal 1.28 and the current `develop_2_0`
  install read both archives and write them back **byte for byte identical**. Three older archives from the
  ECOSTRESS repository (2016–2018, Boost archive version 13) also load in both, and the rewrite from 2.0 is
  byte identical to the rewrite from 1.28.
* Recommended: check the extracted archives into `unit_test_data/golden/ecostress/`, and add an optional
  test program that geocal builds from the ECOSTRESS sources when configured `--with-ecostress-source=DIR`
  (§5). Three decisions are needed first (§6).

## 2. What is in the QA file

File: `/data2/smythdata/geocal-build/L1B_GEO_QA_03663_20190227T101223_01.h5` (951 kB). Written 2026-10-28
on rifle by the ECOSTRESS end to end test, PGE version 8.03, build 0802, collection `ECOv003`.

Writer and reader are in `ecostress-level1/python/ecostress/l1b_geo_qa_file.py`:

* Write: `np.void(gzip.compress(geocal.serialize_write_string(obj).encode("utf8")))`, stored as a scalar
  dataset (HDF5 opaque type; h5py shows dtype `|V<nbytes>`). `write_igc_xml` does this per scene,
  `write_xml` per pass (there it reads XML files that `run_sba` wrote).
* Read (`_read_obj`): `geocal.serialize_read_generic_string(gzip.decompress(bytes(t)).decode("utf8"))`.

| Dataset under `/PythonObject` | Contents in the example file |
|---|---|
| `Scene 1/scan_mirror` | `Ecostress::EcostressScanMirror`, class version 1. 751,471 bytes of gzip, 5,823,076 bytes of XML (a 44 × 5400 `blitz::Array<int, 2>` of encoder values) |
| `Scene 1/time_table` | `Ecostress::EcostressTimeTable`, class version 2. 933 bytes of gzip, 4,579 bytes of XML |
| `Scene 1/Line Order Reversed` | The string `True`, not an archive |
| `Pass {1,2,3}/{igccol_initial,tpcol,igccol_sba,tpcol_sba}` | gzip of an empty string (20 bytes) |
| `Pass {1,2,3}/*_desc` | A python traceback from `shelve_show`: "input stream error-No such file or directory" |

The pass datasets are empty because this run used the strategy in the OSP directory
(`l1b_geo_strategy_config`), which never calls `L1bGeoProcess.run_sba`, so the
`igccol_initial_pass_N.xml` files that `write_xml` reads were never written. `write_xml` treats a missing
file as empty. So files from the current ECOSTRESS processing carry only the scan mirror and time table of
each scene. (`L1bGeoQaFile.tpcol()` on such a file would fail; that may be worth a look in ECOSTRESS.)

Older files ("collection 2", what `_older_format` detects) have `PythonObject/igccol_initial`, `tpcol`,
`igccol_sba` and `tpcol_sba` at the top, with no `Pass N` group. The ECOSTRESS tests read `tpcol` from
`/arcdata/smyth/L1B_GEO_QA/2025/04/01/L1B_GEO_QA_38184_20250401T001052_0713_01.h5` on rifle. Those are the
richer archives (§6, decision 3).

Both archives have Boost archive version 20 and contain no file paths.

### geocal types the two archives exercise

* The top level `boost::shared_ptr<GenericObject>` and a derived class registered by another library.
* `GeoCal::TimeTable` and `GeoCal::WithParameter` base classes.
* `std::vector<GeoCal::Time>` (`Time` is a tracked object: each has an `object_id`).
* `blitz::Array<int, 2>`, `blitz::Array<bool, 1>`.
* `AutoDerivative<double>` and `boost::math::quaternion<AutoDerivative<double>>`.

Not covered by this file: `boost::array` (`EcostressOrbit::pos_off`, the Phase 4 change),
`boost::optional`, nested `shared_ptr` members (Phase 5), cameras, orbits, `IgcCollection`,
`TiePointCollection`. §5 step 3 fills those gaps.

## 3. Other real ECOSTRESS archives already available

In the `ecostress-level1` repository, all Boost archive version 13:

| File | Class | Written |
|---|---|---|
| `unit_test_data/camera.xml` | `EcostressCamera` version 1 (current is 2), with `QuaternionCamera` base and `EcostressParaxialTransform` | 2018-07 |
| `unit_test_data/cam_paraxial.xml` | `EcostressParaxialTransform` | 2018-03 |
| `notebooks/camera.xml` | `EcostressCamera` version 0 | 2016-12 |
| `notebooks/igc.xml` | `EcostressImageGroundConnection` version 0, with `SrtmDem`, `HdfOrbit_Eci_TimeJ2000`, masks | 2017-05 |

`igc.xml` names files that don't exist here (`/opt/afids/data/vdev/EGM96_20_x100.HLF`, an orbit file under
`/data/smyth/ecostress-test-data`), so it can't be loaded; I didn't try it. The production
`l1_osp_dir/camera.xml` (read by every L1B_GEO run) isn't in the repository and is worth adding from rifle.

## 4. Proof of concept

A 30 line program reads each file with `serialize_read_generic_string`, writes it with
`serialize_write_string` and compares the bytes. It was linked with four unmodified ECOSTRESS sources
(`ecostress_time_table.cc`, `ecostress_scan_mirror.cc`, `ecostress_camera.cc`,
`ecostress_paraxial_transform.cc`) against each installed geocal.

| Archive | geocal 1.28 (`geocal-build-1.28`) | `develop_2_0` (install of 2026-11-13 19:49) |
|---|---|---|
| `scan_mirror` (from the HDF5 file) | reads, rewrite identical | reads, rewrite identical |
| `time_table` (from the HDF5 file) | reads, rewrite identical | reads, rewrite identical |
| `unit_test_data/camera.xml` | reads; rewrite differs as expected | reads; rewrite identical to the 1.28 rewrite |
| `notebooks/camera.xml` | reads; rewrite differs as expected | reads; rewrite identical to the 1.28 rewrite |
| `unit_test_data/cam_paraxial.xml` | reads; rewrite differs as expected | reads; rewrite identical to the 1.28 rewrite |

"Differs as expected": the archive version in the header goes from 13 to 20, and the camera is written as
class version 2 with the added `line_order_reversed`.

What the 2.0 build needed:

* `range_check` is a function in namespace `GeoCal` in 2.0 (it was a macro), and ECOSTRESS calls it
  unqualified inside namespace `Ecostress`. The shim was
  `namespace Ecostress { using GeoCal::range_check; using GeoCal::range_check_inclusive; using GeoCal::range_min_check; }`.
* `-pthread`. The 2.0 `geocal.pc` no longer has it in `BLITZ_CFLAGS` (1.28 had it, apparently by accident),
  and Blitz refuses to compile without it. ECOSTRESS's own configure adds it (`AX_PTHREAD`), but other
  `pkg-config` users of geocal 2.0 will hit this. Worth fixing in `geocal.pc` separately.

With that shim, 20 of the 21 non test sources in `ecostress-level1/lib` compile against 2.0. The one failure
is `ecostress_band_to_band.cc:58`, which returns a `GeometricTiePoints` by value; it is no longer copyable.
Only the C++ library was tried: not the SWIG wrappers, not the python.

The ECOSTRESS copy on frenchpeas is now current (`master` at `27fabc7`, 2026-10-29, version 8.03). The
"very old copy; don't use it" lines in `CLAUDE.md` and in Phase 4 of the modernization plan are out of date.

## 5. Plan

### Step 1: the corpus

`unit_test_data/golden/ecostress/`:

* `qa_03663_scan_mirror.xml.gz`, `qa_03663_time_table.xml.gz`: the HDF5 dataset bytes, unchanged (they are
  already gzip files). About 750 kB together.
* `osp_camera_v1.xml`, `cam_paraxial_v0.xml`, `notebook_camera_v0.xml`, from §3, each with a `.rewrite`
  file: what geocal 1.28 writes after reading it.
* `README.md`: for each file, the source file and dataset, the ECOSTRESS version and build id, the date
  written, the Boost archive version and the class at the top.
* `script/extract_ecostress_archives.py` (§7) to add files from further QA files.

### Step 2: the test

`configure --with-ecostress-source=DIR` (off by default). When given, geocal builds a small test program,
`ecostress_archive_check`, from `lib/GeoCalCore/Implementation/ecostress_archive_check.cc` and the ECOSTRESS
sources that define serialized classes, compiled straight from `DIR/lib`, and runs it as one more `TESTS`
entry. No ECOSTRESS install, AFIDS, SWIG or python is involved, so it stays quick and runs with every
`make check`.

For each corpus file it checks that

1. the archive loads,
2. the object has the class the README table names,
3. writing it back gives the same bytes, or for the older archives the bytes of the `.rewrite` file.

Without the option the program isn't built, and `script/check_all.sh` says the ECOSTRESS archives were not
checked, so a skipped run can't be mistaken for a pass. Add the option to `build_pixi.sh` on frenchpeas and
rifle.

ECOSTRESS gets a branch (say `geocal_2_0`) that the option points at. Its first commit is the two fixes of
§4. Each later geocal change that breaks the ECOSTRESS sources (certainly Phase 5, `boost::shared_ptr` to
`std::shared_ptr`) shows up as a compile failure of this test and becomes one more commit on that branch,
which is also the record of what ECOSTRESS has to change for 2.0.

### Step 3: fill the coverage gaps with archives written by the old stack

Build the same program against geocal 1.28 and ECOSTRESS `master` (as in §4) and use it once, as a writer,
for the classes no collected file covers. The ECOSTRESS unit test fixtures (`ecostress_igc_fixture.h`)
already build these objects:

* `EcostressOrbit` and `EcostressOrbitL0Fix` (`boost::array<double, 3> pos_off`: the Phase 4 case),
* `EcostressImageGroundConnection`, `EcostressIgcCollection`, `EcostressImageGroundConnectionSubset`,
  `EcostressTimeTableSubset`, `GroundCoordinateArray` (nested `shared_ptr`: the Phase 5 case),
* `EcostressOrbitOffsetCorrection`, and an `OrbitOffsetCorrection` over an `EcostressOrbit`.

These name data files (the `L1A_RAW_ATT` file in `ecostress-level1/unit_test_data`, the DEM), so store the
paths with a token as `golden_archive_test.cc` does with `@GEOCAL_TEST_DATA@/`, here `@ECOSTRESS_SOURCE@/`.
These are synthetic, not production archives; the README says which is which.

### Step 4: when it runs

* Now: steps 1 and 2 give the baseline before Phase 4 starts. The proof of concept says it passes today.
* Phase 4 (`optional`, `array`) and Phase 5 (`shared_ptr`): the test runs with every `make check`.
* Phase 6 (nanobind), once ECOSTRESS's python and wrappers are ported: the python path. ECOSTRESS already
  has `tests/unit/l1b_geo_qa_file_test.py::test_read_l1b_geo_qa_file`; point it at a copy of the example
  file. The thing to watch is `geocal.serialize_read_generic_string` returning the right python class for
  an object whose class lives in a second extension module (`ecostress_swig` today).

### Step 5: bookkeeping

* Mark Phase 0 step 5 and §10 open item 1 of the modernization plan, and add a line to
  `modernization_progress_log.md`.
* Fix the out of date "very old copy" notes (§4).
* Not user visible, so nothing for `RELEASE_NOTES_2.0.md`, except the `geocal.pc` `-pthread` fix if made.

## 6. Decisions needed

1. **Where the test lives.** Recommended: in geocal, optional, built from the ECOSTRESS sources (step 2).
   Alternatives: (a) only in ECOSTRESS, which needs a full ECOSTRESS build against 2.0 and so checks nothing
   until ECOSTRESS is ported, and never per commit; (b) stand-in copies of the ECOSTRESS classes inside
   geocal's tests, which always run but can drift from the real classes and are a second copy to maintain.
2. **What goes into the repository.** Recommended: only the extracted archives. The geocal remote is public
   GitHub; the archives contain no paths, while the full `.h5` has logs with rifle paths. The scan mirror
   costs 750 kB; a cropped one can't be made without rewriting the archive.
3. **More files from rifle.** One collection 2 `L1B_GEO_QA` file (for example the 2025-04-01 one in §2)
   would add a production `TiePointCollection`, which is pure geocal and needs no ECOSTRESS code to read,
   and production `igccol` archives. Those name orbit and radiance files, so they can probably be loaded
   only on rifle. Also the production `l1_osp_dir/camera.xml`. Phase 4 asked for "a few files of each
   product type and age"; this list is my reading of what is useful, to be confirmed.

## 7. Extraction script

```python
import gzip, sys
import h5py

def archives(fname):
    """Yield (dataset name, gzip bytes) for each non empty archive in a L1B_GEO_QA file."""
    found = []
    def visit(name, obj):
        if isinstance(obj, h5py.Dataset) and obj.dtype.kind == "V":
            found.append((name, bytes(obj[()])))
    with h5py.File(fname, "r") as f:
        f["PythonObject"].visititems(visit)
    for name, data in found:
        if gzip.decompress(data):          # the per pass datasets can be empty
            yield name, data

for name, data in archives(sys.argv[1]):
    out = name.replace("/", "__").replace(" ", "_") + ".xml.gz"
    open(out, "wb").write(data)
    print(out, len(data), gzip.decompress(data)[:400].split(b"\n")[4].strip())
```

The round trip program of §4, for reference (the includes follow what the ECOSTRESS sources do):

```cpp
#include "ecostress_time_table.h"
#include "ecostress_serialize_support.h"
#include "geocal/serialize_function.h"
...
boost::shared_ptr<GeoCal::GenericObject> obj = GeoCal::serialize_read_generic_string(orig);
std::string out = GeoCal::serialize_write_string(obj);   // compare with orig
```

Compile with `pkg-config --cflags geocal`, `-I ecostress-level1/lib`, and for 2.0 `-std=gnu++23 -pthread`
and the shim of §4; link with `pkg-config --libs geocal` (turn its `-R` into `-Wl,-rpath,`) and
`-Wl,--allow-shlib-undefined`.
