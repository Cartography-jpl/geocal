# Modernizing ECOSTRESS with geocal: assessment (2026-11-14)

Asked by the maintainer: could `ecostress-level1` get the same modernization as geocal, as part of the geocal
plan if it is small, or as its own exercise if it is larger? Measured at `27fabc7` (`master`).

## Size

| | ECOSTRESS | geocal |
|---|---|---|
| C++ library, tests not counted | 6,191 lines, 48 files, 23 classes | about 92,000 lines, 395 files |
| C++ tests | 929 lines, 13 files | about 46,000 lines |
| SWIG `.i` files | 24, 905 lines; no directors, no `%extend`, `%pythoncode` or `%typemap` | 230, with all of those |
| Python | 13,493 lines in 86 files, 36 test files; 41 files import geocal | — |
| Programs | the PGEs (`l1a_raw`, `l1a_cal`, `l1b_rad`, `l1b_geo`, `l1c`, `l2t`) and their tools | — |

What the C++ uses that geocal's phases change: `boost::shared_ptr` 241, `make_shared` 66,
`dynamic_pointer_cast` 44, the serialization macros in 17 classes, `boost::filesystem` 4, `lexical_cast` 3,
`boost::array` 2, `noncopyable` 1, one `geocal_gsl_root.h` include. 20 of its 21 library sources already
compile against geocal 2.0 with a three line shim.

## Assessment: two parts of very different size

**The C++ library is small, and belongs in the geocal plan.** It is about 6% of geocal, with the simplest
kind of class, and every step is one geocal has already done with a script: the Boost to `std` swaps, the
serialization macro layer, the warning flags and clang-tidy, clang-format, then `std::array` and
`boost_to_std_ptr.py`. geocal needs most of it anyway, on the `geocal_2.0` branch, to keep
`ecostress_archive_check` compiling through Phases 3 to 5, and in return ECOSTRESS is the downstream compile
check for each geocal API change. Estimated at one to two sessions in total, spread over the phases.
The limit: ECOSTRESS's own C++ tests can only run where its build works against geocal 2.0, which needs its
`configure` to accept the 2.0 headers; until then the check is that the sources compile and the archives
read.

**The bindings, the python and the PGEs are a separate exercise, after geocal's Phase 6.** Not because they
are large, but because of what they depend on and what they are:

* They can't start before geocal has nanobind bindings: ECOSTRESS's extension module shares geocal's types.
  It would be the first second extension module, which geocal's plan lists as something its own tests can't
  exercise (the shared type registry, the pinned nanobind version, objects of an ECOSTRESS class read back
  through geocal's `serialize_read_generic`).
* The bindings themselves are a small job: 24 plain `.i` files for the skeleton's converter, about a day.
* The python is the larger part: 13,500 lines against geocal's python API, which changes in 2.0 (keyword
  names, `Array_double_N`, pickles and shelves, `multiprocessing` in 19 files). Mostly mechanical, but it is
  where the surprises will be.
* ECOSTRESS is in production with two collections. The result has to be validated end to end on rifle
  against existing products, `master` has to keep serving geocal 1.28 meanwhile (a maintenance arrangement
  like `maintain_1.28`), and a delivery needs the geocal 2.0 conda package. Those are decisions about the
  mission, not code changes.

Estimated at about a week of sessions plus the validation runs on rifle, with its own short plan. It is the
natural pilot for the downstream work the geocal plan leaves out of scope ("After this plan").

## Recommendation

1. Add the ECOSTRESS C++ library to the geocal plan, on the `geocal_2.0` branch: at each remaining geocal
   phase, the same step is applied to ECOSTRESS's `lib/` right after, and the Phase 1 and 2 kind of cleanup
   is done once, before Phase 3. All 21 sources are compiled by the geocal test build, not only the 8 the
   archives need.
2. Plan the bindings, python and PGE work separately, to start when geocal's Phase 6 is done, as the first
   downstream migration.

Not looked at for this assessment: the python code in detail, the PGE delivery process, the end to end test
data, and whether ECOSTRESS's build has a C++ only test target.
