# Code review, pass 1 (2026-11-14)

Review pass 1 of `cpp_modernization_and_library_plan.md` (§5 "Review passes"): the C++ library after Phase 2,
with SWIG still in use. Tree at `4d81796f`, frenchpeas, `build-pixi` (gcc 15.2, Boost 1.84).

**Status (2026-11-14): steps P1–P6 of §7.3 are done and committed** (the maintainer accepted every
recommendation of §7.1). **Left:** P7's end checks (`check_all.sh` over the five builds, the sanitizer and
clang builds, `make installcheck`), which wait for the env update to the new afids packages, backport batch
2, and a second wide clang-tidy run (see the correction in §2). What differed from this plan is in §8.

## 1. Summary

The library is in good shape for its age: 0 compiler warnings with the full flag set, `make lint` clean, a wide
clang-tidy run with the static analyzer found no memory or logic error in geocal's own code, and every installed
header compiles on its own. Phase T, the triage and Phases 1 and 2 already took out what tools and ordinary tests
find.

What this pass found is, as in the skeleton's later passes, **at the boundaries**: input the tests never give.

* **Three confirmed bugs that give wrong data or crash python** (§3.1–3.3): numbers are read and written with
  the C locale functions, so under a locale with a decimal comma RPCs and map projections are silently wrong;
  copying a `TiePoint` that has no ground location crashes; reading a raster with a negative size crashes.
* **Twelve smaller defects** (§3.4–3.15), four of them in code Phase 2 wrote.
* **Old idioms** (§4): few are left that are not already owned by Phases 4–6. A handful of mechanical
  clang-tidy checks are worth adopting.

## 2. What was done, and what was not

Said plainly, because a review of 92,000 lines (395 files, tests not counted) in one pass is not a reading of
every line.

**Done:**

* **A wide clang-tidy run, report only**, over all 436 library and test files: the static analyzer
  (`clang-analyzer-*`), `cert-*`, `concurrency-*`, `misc-*`, `portability-*`, the rest of `modernize-*` and a
  set of `readability-*` and `cppcoreguidelines-*` checks that `.clang-tidy` doesn't have (§5). 863 findings in
  geocal's code, each bug-oriented one looked at.
* **Read in full:** `swig_rules/lib` (the serialization functions and pointer support), and the code Phase 2
  wrote (`location_to_file.cc`, `string_to_number.h`, `tre_support.h`, `geocal_time.cc`,
  `geocal_thread_pool.*`, `boost_pcall.h`), `map_info.cc`, `tie_point.cc`, parts of `ogr_coordinate.cc`,
  `camera_radial_distortion.cc`, `raster_image.cc`.
* **Pattern searches over all of `lib/`**, with every hit read: C string functions and fixed buffers, raw
  `new`/`delete`/`malloc`, raw array pointers handed to C libraries (contiguity), image sizes multiplied in
  `int`, `getenv`, `system` and subprocesses, time zone functions, temporary files, random numbers, locale
  dependent conversions.
* **Probes from python**, each in its own process so a crash or hang shows: 65 calls with degenerate input
  (negative and zero sizes, NaN, empty lists, out of range indexes) on the common classes; archive reads of
  missing, truncated, empty and wrong format files; the file round trips under a `de_DE` locale.
* **Correction (found while fixing):** the wide run's header filter was written with the absolute source
  path, and the compile database names the headers through `../../geocal-repo/./lib/...`, so **findings in
  headers were not reported** (a few analyzer reports aside). The counts in §5 are for `.cc` files. `make
  lint` with the adopted checks then found the header ones (about 60 distinct, in 19 headers), which are
  fixed. The bug oriented checks (the analyzer, `cert-*`, `misc-*`) still have to be rerun over the headers
  with the right filter (`.*/(lib|swig_rules/lib)/.*`); a good share of geocal's code is in headers.
* **Every installed header compiled alone** (255 headers, strict C++23, the `pkg-config` flags).

**Not done:**

* Most of `Implementation/` (45,000 lines), `CartLab/`, `Mspi/` and `Msp/` were covered only by the tools and
  searches above, not read. The numerical code (RSM, RPC fits, the matchers, the orbit and camera models) was
  not checked for correctness of the mathematics.
* The C++ inside the `.i` files (`%extend`, typemaps) is not linted and was not read; it goes with Phase 6.
* Nothing was run on rifle: MSP and the JPL data paths are not covered.
* A script comparing each class's members with its `serialize` body was tried and dropped: too many false
  positives to read (Phase T's round trip tests cover the same ground).

## 3. Bugs and defects

"Confirmed" means reproduced; "by inspection" means read in the code and not run.

### 3.1 Numbers are read and written with the process locale (confirmed; wrong data, no error)

`parse_double` (`string_to_number.h`, 55 calls) uses `strtod`; `to_s2` in `geocal_gdal.cc` and `vicar_file.cc`
and the GeoTIFF label code in `vicar_ogr.cc` use `snprintf("%.16e")`/`"%.12g"`; `pos_export_orbit.cc` uses
`strtod`. All of these follow `LC_NUMERIC`. Python leaves the C locale alone unless a script calls
`locale.setlocale(locale.LC_ALL, "")`, which is common, and GUI toolkits do it on import.

Run with a `de_DE.UTF-8` locale (decimal comma), the same script as under `C`:

| | `C` | `de_DE` |
|---|---|---|
| RPC written to and read from a GeoTIFF (`line_offset`, `latitude_scale`, a coefficient) | 2880.5, 0.125, 1.0625 | 2880.0, 0.0, 0.0 |
| RPC through a VICAR file | 2880.5, 0.125, 1.0625 | 2880.0, 0.0, 1.0625 |
| `MapInfo` through a VICAR file | the transform | "Do not have MapInfo for this RasterImage" |
| RPC of a file written under `C`, read with `VicarLiteRasterImage` | 2880.5 | 2880.0 |

Not affected (checked): time parsing and printing, the XML archives, `operator<<` (C++ streams use the C++
global locale, which nothing changes), `std::format`, `string_to<T>` (`std::from_chars`).

**Fix:** `parse_double` on `std::from_chars` (keeping what it accepts today: leading white space, a number
followed by other text); the three `snprintf` sites on `std::format` (`{:.16e}`, `{:.12g}` give the same
characters in the C locale); `pos_export_orbit.cc` on `from_chars`. A test that sets the locale needs one
that is installed: the test builds its own with `localedef` when the system has the source, and skips
otherwise. The bug is in 1.28 too: backport.

### 3.2 Copying a `TiePoint` without a ground location crashes (confirmed)

`TiePoint(const TiePoint&)` and `operator=` call `Tp.ground_location_->convert_to_cf()`. A tie point made with
`TiePoint(n)` has no ground location until one is set, so
`geocal.TiePoint(geocal.TiePoint(3))` is a segmentation fault (exit 139). Printing, pickling and `copy.copy`
of the same object work.

`operator=` has a second bug (by inspection; python can't reach it): it resizes `ic_` and then assigns only
the image coordinates the source has, so an image the source doesn't have keeps the target's old coordinate.

**Fix:** copy a null ground location as null; `operator=` by copy and swap. Backport.

### 3.3 Reading a raster with a negative size crashes (confirmed)

`MemoryRasterImage(10, 10).read(1, 1, -2, -2)` is a segmentation fault. `RasterImage::read`,
`read_double` and the `read_ptr` overrides check that the start plus the size is inside the image, not that
the size is at least 0, and then build a `blitz::Array` with negative extents. Related, not crashes:
`MemoryRasterImage(-5, 10)` reports `std::bad_alloc`, `TiePoint(-2)` "cannot create std::vector larger than
max_size()", `ArrayAd_double_1(-1, -1)` is accepted.

**Fix:** `range_min_check(Number_line, 0)` (and sample) at the non-virtual entry points of `RasterImage` and
`RasterImageMultiBand` (read, read_double, the pad versions, write), and in the constructors that take sizes
from python. Backport the read check.

### 3.4 Archive read errors don't name the file (confirmed)

`serialize_read_generic("/nonexistent/a.xml")` reports "input stream error-No such file or directory", a
truncated or empty file "input stream error-Success", an XML file read as binary `std::bad_alloc`. The
`if(!is) throw "Trouble opening file " + Fname` in `serialize_function.cc` can never fire: `is` is the
filtering stream, whose state doesn't know whether the `ifstream` under it opened. The write side names the
file and the reason since Phase 0 step 9; the read side should too.

**Fix:** check `f.is_open()` in `IstreamCompress`; catch the archive's exception and rethrow with the file
name. In `swig_rules/lib`, so it is a hand port; the skeleton has the same code (§11.2 row).

### 3.5 `boost_pcall` splits its command at white space (by inspection)

`rsm_nitf.cc` builds `"boost_nitf_rsm to_nitf " + Fname` and `boost_pcall_run` splits that string at spaces,
so a NITF file name with a space is passed as two arguments. **Fix:** pass the arguments as a vector.

### 3.6 `CartLabMultifile::create_subset_file` runs `gdalbuildvrt` through the shell (by inspection)

Three `system()` calls with file names pasted into the command, unquoted: a directory with a space fails, and
shell characters in a name are executed. **Fix:** run the programs without a shell (the `boost_pcall`
machinery after §3.5), or GDAL's own `GDALBuildVRT` and `GDALTranslate` functions, which also removes the
dependency on the programs being on the `PATH`.

### 3.7 `check_end_of_stream` prints uninitialized memory (by inspection)

`tre_support.h`: reads up to 100 characters into a buffer, sets `buf[100] = 0` and prints the buffer. With
fewer than 100 characters read, the rest of the message is whatever was on the stack. **Fix:** terminate at
`gcount()`.

### 3.8 Copying a moved-from `LocationToFile` dereferences null (by inspection; Phase 2 code)

The move operations leave `impl` null and the class says a moved-from object is usable; `add` and `query`
handle that, the copy constructor and copy assignment don't (`*V.impl`). **Fix:** copy a null `impl` as null.

### 3.9 The Unix time toolkit prints a time one second early (by inspection; builds without SPICE only)

`UnixToolkitTimeInterface::to_string` formats the fraction with 6 digits and takes the digits after the
point. A fraction of 0.9999996 formats as "1.000000", so the result is ":30.000000" where it should be
":31.000000". The SPICE path is right (checked). The same toolkit accepts "T25:61:61". **Fix:** round to
microseconds first, then split; check the time of day. Verified the way Phase 2 did, by compiling the file
without `HAVE_SPICE`.

### 3.10 `CameraRadialDistortion`'s cache flag is never set (by inspection)

`fill_in_max()` returns early if `max_r2_filled_in`, but nothing sets it, so the four focal plane
conversions run on every `dcs_to_focal_plane` call. Results are right. Setting the flag would be wrong
without invalidating it when a camera parameter changes. **Fix:** remove the flag and say so, or cache
properly with the invalidation; measure first whether it matters.

### 3.11 `OgrWrapper::init` can delete its transformations twice (by inspection)

On a failure it deletes the four raw `OGRCoordinateTransformation*` and throws without clearing them. From a
constructor that is harmless; from `load()` on an existing object the destructor deletes them again. **Fix:**
`std::unique_ptr` with `OGRCoordinateTransformation::DestroyCT`, which removes the 20 `delete` lines.

### 3.12 `MapInfo::scale(0, 0)` returns a map with -2147483648 pixels (confirmed)

Division by zero, then a cast. **Fix:** `range_min_check` on the arguments (greater than 0).

### 3.13 An archive write that fails leaves a truncated file where the old one was (by inspection)

`serialize_write` opens the destination and writes into it. A full disk or a crash part way leaves a
truncated archive, and the previous good file is gone. Not a defect in the Phase 0 fix (the error is
reported); a design choice to revisit: §7.1, decision 1.

### 3.14 Small things in `string_to_number.h`

`parse_double` doesn't report overflow (`parse_long_long` does). It goes with the §3.1 rewrite.

### 3.15 Checked and found right

Listed so the next pass doesn't repeat them: raw array pointers to C libraries (each use copies a
non-contiguous or Fortran ordered array first, or uses an array the class owns); image sizes multiplied in
`int` (none left after `-Wconversion`); `getenv` results (all checked for null; the analyzer's two reports in
`spice_helper.cc` are false, the check is a separate call); fixed character buffers (all written with a
bounded function); the thread pool's exception and nesting handling; `MapInfo` intersection and union for
maps that don't overlap; the analyzer's uninitialized field in `TleOrbit` (false, `Time` has a default).

## 4. Old idioms

What is left that no later phase already owns:

| Idiom | Count | Proposal |
|---|---|---|
| Boost string algorithms (`trim`, `replace_all`, `to_lower`, `split`) | 19 files include `boost/algorithm/string.hpp` | Leave. `std` has no `trim` or `replace_all`; a local helper would only move the code |
| `boost::random::mt19937` in `IterativeMorphologicalDilation` (a `typedef` chosen by `#if`) | 1 | Leave: another generator changes the fill order and the results |
| `if(false)` debug blocks printing to `std::cerr` | 18 | Remove (dead code) |
| `std::cerr`/`std::cout` in library code | 105 lines | Look at each when touched; most are `Verbose` options and error reports from destructors |
| `using namespace` inside functions in headers (`blitz`, `H5`) | 11 | Leave: function scope, not file scope |
| Stale comment in `geocal_thread_pool.h` ("C++ 17 ... gcc 9") | 1 | Reword |
| `Time::sclk`, `VicarFile::zvwritw` and 4 others not `const` | 6 | `const` (`readability-make-member-function-const`); `sclk` is in the SWIG API, harmless |
| Member functions with the same body twice (`MapInfo::intersection`/`map_union`, the two `subset`s, `RasterImage::write` int/double) | a few | Leave unless touched |

Owned by a later phase, not for this pass: `boost::shared_ptr` and `make_shared` (3,965 and 716, Phase 5),
`boost::array` and `optional` (795 and 61, Phase 4), unscoped `enum` (59, in the SWIG API, Phase 6), output
parameters (`double&` pairs in 26 declarations, API), `const_cast` (175, reviewed in Phase 1), C arrays (Phase 6),
GSL's `malloc`/`free` wrappers (Phase 3).

## 5. The wide clang-tidy run

Checks, on top of what `.clang-tidy` has:

```
clang-analyzer-* (not optin.performance.Padding), cert-* (not err58, dcl21), concurrency-*,
misc-* (not include-cleaner, non-private-member-variables-in-classes, no-recursion, const-correctness,
use-internal-linkage), portability-*, hicpp-exception-baseclass, hicpp-multiway-paths-covered,
hicpp-signed-bitwise, cppcoreguidelines-{virtual-class-destructor, slicing, missing-std-forward,
rvalue-reference-param-not-moved, no-malloc, owning-memory, interfaces-global-init},
readability-{suspicious-call-argument, misleading-indentation, inconsistent-declaration-parameter-name,
container-size-empty, delete-null-pointer, redundant-*, make-member-function-const, non-const-parameter,
static-accessed-through-instance, string-compare, misplaced-array-index, uniqueptr-delete-release,
reference-to-constructed-temporary},
modernize-* (not use-trailing-return-type, use-std-print, avoid-c-arrays, pass-by-value, use-nodiscard,
use-auto, return-braced-init-list)
```

The script is `/data2/smythdata/geocal-build/review1/wide.sh`, the output `review1/own.txt` (not in the
repository). 863 findings in geocal's files, none in a compile error:

| Check | All | Not in tests | Note |
|---|---|---|---|
| `cppcoreguidelines-owning-memory` | 208 | 110 | `shared_ptr(new X)` and C library handles; goes with Phase 5's `make_shared` |
| `modernize-use-emplace` | 186 | 130 | 74 in two RSM files; mechanical. **Adopt** |
| `misc-throw-by-value-catch-by-reference` (and its `cert` aliases) | 117 | 116 | `Exception e; e << ...; throw e;` copies. The idiom; leave |
| `readability-container-size-empty` | 56 | 50 | `size() == 0` and `== ""` → `empty()`. **Adopt** |
| `concurrency-mt-unsafe` | 45 | 18 | `getenv`, `system`, `mkstemp`; for Phase 8 |
| `modernize-use-integer-sign-comparison` | 23 | 22 | `std::cmp_less`; leave, `-Wsign-conversion` already covers the risk |
| `readability-static-accessed-through-instance` | 19 | 19 | Leave |
| `readability-redundant-string-init`, `-string-cstr`, `-smartptr-get`, `-control-flow`, `-member-init`, `-casting` | 54 | 47 | Mechanical. **Adopt** `readability-redundant-*` |
| `modernize-min-max-use-initializer-list` | 16 | 15 | `MapInfo`'s nested `min(min(min(` chains. **Adopt** |
| `clang-analyzer-optin.cplusplus.VirtualCall` | 15 | 13 | Virtual calls in constructors that mean the class's own function; qualify the call or leave |
| `misc-multiple-inheritance` | 11 | 4 | By design |
| `cert-err33-c` | 10 | 8 | The `snprintf` return values of §3.1; go with that fix |
| `cppcoreguidelines-no-malloc` | 10 | 10 | `geocal_gsl_matrix.cc`; goes with Phase 3 |
| `hicpp-signed-bitwise` | 10 | 6 | Flags of C libraries; leave |
| `readability-make-member-function-const` | 9 | 6 | §4 |
| `misc-override-with-different-visibility` | 9 | 1 | Tests making a protected function public on purpose |
| `readability-inconsistent-declaration-parameter-name` | 7 | 7 | Fix by hand (the docstrings use the names) |
| `portability-template-virtual-member-function` | 7 | 7 | Leave |
| `modernize-use-scoped-lock` | 6 | 6 | `ThreadPool`; adopt with the others |
| `cert-env33-c` | 4 | 3 | §3.6 |
| `cert-oop54-cpp` | 2 | 1 | §3.2 |
| `clang-analyzer-*` others | 10 | 3 | All false or in tests (deliberate out of range enum casts, a slicing test) |
| the rest (10 checks) | 27 | — | One or two each; nothing |

## 6. Things that are old on purpose and stay

As §0.6 and §10 of the plan decided: Boost.Serialization, Blitz, autotools, the `Exception e; e << ...`
idiom, the SWIG wrappers until Phase 6, `chdir` during archive loads until Phase 6. This pass found no reason
to reopen any of them.

Four installed headers don't compile alone (`python_lib_init.h`, `python_ref_ptr_cleanup.h`,
`swig_to_python.h`, `swig_type_mapper.h`): they are the binding side of the rules library and need
`Python.h`. Expected; they go in Phase 6.

## 7. Fix plan (proposed)

### 7.1 Decisions for the maintainer

**Decided 2026-11-14: all five as recommended.**

1. **Archive writes through a temporary file and a rename** (§3.13), so a failed write leaves the old file.
   The cost: the directory must be writable (not only the file), a symbolic link at the destination is
   replaced by a file, and the temporary file needs cleaning up after a crash. *Recommendation: yes for
   `serialize_write` and `serialize_write_binary`*, since these files are production state; say no if
   archives are written to places where only the file is writable.
2. **Negative and zero sizes** (§3.3, §3.12): throw an `Exception` naming the argument. *Recommendation: yes.*
   Zero stays legal where it is today (a 0 x 0 read returns an empty array).
3. **The mechanical clang-tidy checks of §5** (`modernize-use-emplace`, `readability-container-size-empty`,
   `readability-redundant-*`, `modernize-min-max-use-initializer-list`, `modernize-use-scoped-lock`,
   `readability-make-member-function-const`): adopt into `.clang-tidy`, as Phase 1 did, about 290 fixes by
   `--fix`, each check its own commit. *Recommendation: yes*; the skeleton gets a §11.2 row so the two files
   stay the same.
4. **`create_subset_file`** (§3.6): GDAL's library functions instead of running `gdalbuildvrt` and
   `gdal_translate`. *Recommendation: yes*, if the output is the same file byte for byte or the tests show
   the same pixels; otherwise only quote the names.
5. **`CameraRadialDistortion`** (§3.10): remove the dead flag (recommended, no behavior change), or build a
   real cache.

### 7.2 Intended behavior changes

Each gets a line in `RELEASE_NOTES_2.0.md`:

* Numbers in VICAR labels and GDAL metadata no longer depend on the locale (§3.1).
* `TiePoint` copies keep a missing ground location and missing image coordinates (§3.2).
* A negative size, or a scale of 0, throws (§3.3, §3.12).
* Archive read errors name the file (§3.4); with decision 1, a failed write leaves the old file.
* File names with spaces work in the NITF functions and in `create_subset_file` (§3.5, §3.6).
* The Unix time toolkit rounds correctly and rejects a bad time of day (§3.9).

### 7.3 Steps

| Step | What | Check |
|---|---|---|
| P0 | Baseline: `check_all.sh`, python test counts, API snapshot, `make golden-check`, `ecostress_archive_check`. Reproductions as tests that fail today: the locale script (C++ test with a built locale, skipped without `localedef`), the `TiePoint` copy, the negative read, the read error text, a file name with a space | Each fails before its fix |
| P1 | §3.1 locale | The four rows of §3.1 give the `C` column under `de_DE`; `grep -rn "strtod\|snprintf" lib` shows no number conversion left |
| P2 | §3.2 `TiePoint`, §3.3 and §3.12 sizes, §3.8 `LocationToFile` | The probe script of this review: no CRASH line |
| P3 | §3.4 read errors, and decision 1 | The messages name the file; a write to `/dev/full` over an existing file leaves it |
| P4 | §3.5, §3.6 file names | Tests with a space in the directory name |
| P5 | §3.7, §3.9, §3.10, §3.11 | Unit tests; the non-SPICE compile for §3.9 |
| P6 | Decision 3's checks, one commit each; §4's dead `if(false)` blocks and stale comment | `make lint` clean with the new checks; `grep -rn "if(false)" lib` empty |
| P7 | End: `check_all.sh` over the five builds, sanitizer and clang builds, `make installcheck`, API snapshot diff equal to §7.2, release notes, backport lines in the log, §11 rows | — |

Then backport batch 2: the four fixes of Phase 2 already pending, and §3.1–3.5, §3.7, §3.11 where 1.28 has
the code.

The fix plan itself has not had the independent review the plan asks for (§0.3 item 7).

## 8. What the fixes found (2026-11-14)

* **§3.9 is confirmed, not only by inspection:** the new test ran against the unfixed code and printed
  `04:13:30.000000Z` for `04:13:30.9999996`.
* **A sixth number bug:** `MODELTRANSFORMATIONTAG` (VICAR label of a rotated map projection) wrote four of
  its 16 numbers with `%12g` where `%.12g` was meant, so with 6 significant digits. Fixed with §3.1.
* **§3.11:** `clear_transform()` (delete and null the four pointers) instead of `std::unique_ptr`: the same
  effect with a smaller change, and `init` on an object that already has transformations no longer leaks.
* **§3.6:** the file `create_subset_file` writes is the same byte for byte as with the programs.
* **Decision 3, five checks adopted, not six.** `readability-make-member-function-const` wanted `const` on
  `VicarFile::zvwritw` (writes the file) and on the setter `RsmId::naif_code(int)` (changes the converter a
  member points to). Its right findings are applied by hand and the check stays off. Of
  `readability-redundant-*`, `access-specifiers` (the headers repeat `public:` to group members) and
  `member-init` (it removes the base initializer `-Wextra` asks for) are off.
* **Two of clang-tidy's fixes were wrong and were taken back:** `HdfFile` builds `std::string(s.c_str())`
  to cut a NUL padded string at the first NUL (`readability-redundant-string-cstr` removed the `c_str()`;
  the `hdf_file` test caught it), and the copy constructor above.
* **Applying the fixes one check at a time garbled two files** (the offsets of the later checks were for
  the files before the earlier fixes). Redone as one `clang-apply-replacements` run; the six commits became
  one.
* **`if(false)` blocks:** 16 in library code are removed. The other 200 or so are in tests, where they are
  the usual switch for printing a value while debugging; left.
* **`PosExportOrbit`** now throws for a short or non-numeric line (it went with the `strtod` replacement).
* Not rerun against unfixed code: the C++ tests for the `TiePoint` copy and the negative read size (both
  were reproduced from python before the fix).

Results after P1–P6, frenchpeas, `build-pixi`: `make check` 215/215, 0 compiler warnings in a full rebuild,
`make lint` and `make format-check` clean, python 2178 passed, 358 skipped, 14 xfailed (the baseline), and
the probe scripts of §2 show no crash and the same numbers under `de_DE` as under `C`.

## 9. The pass is done (2026-11-14)

* **P7, the end checks**, on the env of the new afids packages (python 3.14, Boost 1.92, gcc 16): `check_all.sh`
  over build-pixi, build-gcc14, build-clang, build-werror and build-noser passes (builds, tests, zero warnings,
  golden, ECOSTRESS archives 9/9, format, engine names, lint); `make installcheck` passes with no failure; the
  sanitizer build passes (one check that ASan can't run, skipped under it). What these found (a configure bug
  with gcc 16, two gcc 16 false `-Warray-bounds`, an ECOSTRESS link that only gcc's `--gc-sections` hid) is in
  the log.
* **The header rerun of §5's wide run** (filter `.*/(lib|swig_rules/lib)/.*`): 519 findings in headers, no bug;
  the parameter names were made consistent by hand (three python keyword names changed, release note), except
  the `VicarFile`/`VicarLiteFile` `label<>` specializations.
* **Backport batch 2**: everything on the list, §3.13 included (the maintainer said yes for 1.28), 10 commits on
  `maintain_1.28`, gcc 15.2 and gcc 11.2.
