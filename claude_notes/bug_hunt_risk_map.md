# Phase 10: the risk map (F0)

Made 2026-11-19 by `script/bug_hunt/risk_map.py` at `2231fd4e`, from the coverage run of 2026-11-18
(`build-coverage`, the end of Phase 6; the re-review's fixes and tests came after it, so the uncovered counts of
the files they touched are a little high). It orders the reading steps of `bug_finding_plan.md` (F3, F10, F11)
and nothing else.

* **File**: a header, its `.cc` and its binding file `_nb.cc` together.
* **Lines**, **Uncovered**: executable lines (python: statements), and those no test runs, C++ and python tests
  together. For a C++ class this includes binding lines, so a method bound and never called from python counts.
* **Churn**: lines added or removed since `swig-final`, leaving out commits that touched more than 150 files
  (the mechanical conversions).
* **Found**: how often the triage and the three review documents name the file or its class (a rough count).
* **Downstream**: the ECOSTRESS C++ library includes the header.
* **Score** = uncovered + churn / 4 + 15 × found (found capped at 6), times 1.5 if downstream. The weights are a
  judgment.

The first 60 of 366 files with a score above zero; run the script for the full list.

| # | File | Lines | Uncovered | Churn | Found | Downstream | Score |
|---|---|---|---|---|---|---|---|
| 1 | `lib/GeoCalCore/Interface/image_ground_connection` | 1210 | 259 | 423 | 10 |  | 455 |
| 2 | `python/geocal/isis_to_igc.py` | 413 | 369 | 74 | 1 |  | 402 |
| 3 | `lib/GeoCalCore/Interface/orbit` | 1381 | 189 | 397 | 7 |  | 378 |
| 4 | `lib/Mspi/air_mspi_igc_collection` | 443 | 324 | 173 | 0 |  | 367 |
| 5 | `lib/GeoCalCore/Implementation/gdal_raster_image` | 780 | 125 | 175 | 5 | yes | 366 |
| 6 | `lib/GeoCalCore/Implementation/spice_helper` | 718 | 119 | 664 | 4 |  | 345 |
| 7 | `lib/CartLab/vicar_file` | 920 | 133 | 410 | 13 |  | 326 |
| 8 | `cxx_python_rules/nanobind/cxx_python_rules` | 0 | 0 | 671 | 7 |  | 258 |
| 9 | `lib/GeoCalCore/Interface/igc_collection` | 280 | 149 | 60 | 7 |  | 254 |
| 10 | `lib/GeoCalCore/Support/array_ad` | 556 | 28 | 453 | 6 |  | 231 |
| 11 | `lib/GeoCalCore/Implementation/raster_averaged` | 495 | 64 | 110 | 4 | yes | 227 |
| 12 | `lib/Mspi/air_mspi_igc` | 312 | 165 | 126 | 2 |  | 226 |
| 13 | `cxx_python_rules/nanobind/blitz_array` | 0 | 0 | 531 | 6 |  | 223 |
| 14 | `lib/GeoCalCore/Implementation/orbit_correction` | 325 | 128 | 50 | 5 |  | 216 |
| 15 | `cxx_python_rules/lib/serialize_function` | 215 | 18 | 713 | 1 |  | 211 |
| 16 | `lib/GeoCalCore/Interface/camera` | 418 | 99 | 53 | 8 |  | 202 |
| 17 | `lib/GeoCalCore/Interface/ground_coordinate` | 365 | 18 | 304 | 6 |  | 184 |
| 18 | `lib/GeoCalCore/Implementation/rsm_grid` | 786 | 80 | 48 | 11 |  | 182 |
| 19 | `python/geocal/mars_igc.py` | 188 | 156 | 42 | 1 |  | 182 |
| 20 | `lib/CartLab/vicar_argument` | 176 | 47 | 124 | 6 |  | 168 |
| 21 | `lib/GeoCalCore/Implementation/rpc_image_ground_connection` | 352 | 72 | 301 | 1 |  | 162 |
| 22 | `lib/GeoCalCore/Interface/memory_raster_image` | 111 | 18 | 0 | 7 | yes | 162 |
| 23 | `lib/GeoCalCore/Interface/tie_point` | 319 | 33 | 151 | 15 |  | 161 |
| 24 | `lib/CartLab/ibis_file` | 516 | 47 | 233 | 3 |  | 150 |
| 25 | `python/geocal/binding_extension.py` | 159 | 62 | 344 | 0 |  | 148 |
| 26 | `lib/GeoCalCore/Support/auto_derivative` | 577 | 43 | 161 | 4 |  | 143 |
| 27 | `lib/Mspi/air_mspi_l1b1` | 129 | 71 | 48 | 4 |  | 143 |
| 28 | `lib/GeoCalCore/Support/hdf_file` | 400 | 24 | 105 | 3 | yes | 143 |
| 29 | `lib/GeoCalCore/Interface/map_info` | 396 | 41 | 47 | 22 |  | 143 |
| 30 | `lib/GeoCalCore/Implementation/calc_raster_multi_band` | 136 | 34 | 59 | 9 |  | 139 |
| 31 | `lib/GeoCalCore/Interface/raster_image` | 508 | 26 | 88 | 10 |  | 138 |
| 32 | `lib/GeoCalCore/Implementation/ipi_image_ground_connection` | 420 | 39 | 88 | 5 |  | 136 |
| 33 | `lib/GeoCalCore/Implementation/rsm_image_ground_connection` | 322 | 70 | 135 | 2 |  | 134 |
| 34 | `lib/CartLab/argus_orbit` | 216 | 57 | 58 | 4 |  | 132 |
| 35 | `lib/GeoCalCore/Implementation/resampler` | 784 | 38 | 65 | 5 |  | 129 |
| 36 | `lib/Mspi/ground_mspi_igc` | 246 | 57 | 107 | 3 |  | 129 |
| 37 | `lib/GeoCalCore/Implementation/igc_rolling_shutter` | 586 | 70 | 111 | 2 |  | 128 |
| 38 | `lib/GeoCalCore/Implementation/orbit_des` | 867 | 47 | 190 | 2 |  | 124 |
| 39 | `lib/GeoCalCore/Interface/with_parameter` | 467 | 93 | 54 | 1 |  | 122 |
| 40 | `lib/GeoCalCore/Implementation/ogr_coordinate` | 503 | 58 | 74 | 3 |  | 122 |
| 41 | `lib/GeoCalCore/Implementation/geocal_gdal` | 668 | 59 | 117 | 2 |  | 118 |
| 42 | `python/geocal/image_ground_connection.py` | 117 | 2 | 101 | 10 |  | 117 |
| 43 | `lib/GeoCalCore/Implementation/calc_raster` | 131 | 26 | 62 | 5 |  | 116 |
| 44 | `lib/GeoCalCore/Implementation/orbit_quaternion_list` | 200 | 10 | 53 | 6 |  | 113 |
| 45 | `python/geocal/isis_support.py` | 147 | 97 | 59 | 0 |  | 112 |
| 46 | `python/geocal/igc_msp.py` | 188 | 110 | 6 | 0 |  | 112 |
| 47 | `lib/GeoCalCore/Interface/memory_raster_image_float` | 113 | 13 | 32 | 10 |  | 111 |
| 48 | `lib/GeoCalCore/Implementation/orbit_data_image_ground_connection` | 336 | 55 | 101 | 2 |  | 110 |
| 49 | `lib/CartLab/vicar_raster_image` | 228 | 31 | 60 | 4 |  | 106 |
| 50 | `lib/GeoCalCore/Implementation/rsm` | 752 | 89 | 63 | 0 |  | 105 |
| 51 | `lib/GeoCalCore/Implementation/scale_image` | 263 | 47 | 108 | 2 |  | 104 |
| 52 | `lib/GeoCalCore/Implementation/igc_ray_caster` | 208 | 7 | 23 | 6 |  | 103 |
| 53 | `lib/CartLab/vicar_lite_file` | 998 | 33 | 97 | 3 |  | 102 |
| 54 | `python/geocal/cxx_shelve.py` | 60 | 2 | 159 | 4 |  | 102 |
| 55 | `python/geocal/__init__.py` | 12 | 0 | 44 | 7 |  | 101 |
| 56 | `lib/GeoCalCore/Interface/image_coordinate` | 104 | 2 | 33 | 16 |  | 100 |
| 57 | `lib/GeoCalCore/Interface/raster_image_multi_band` | 114 | 6 | 14 | 11 |  | 100 |
| 58 | `lib/GeoCalCore/Implementation/quaternion_camera` | 587 | 51 | 10 | 3 |  | 98 |
| 59 | `lib/GeoCalCore/Implementation/magnify_bilinear` | 191 | 19 | 8 | 5 |  | 96 |
| 60 | `lib/CartLab/trex_dem` | 199 | 94 | 6 | 0 |  | 96 |
