# Phase T step T2: triage of untested code (proposals, awaiting the maintainer)

**Date:** 2026-11-08. **Status:** maintainer decisions 2026-11-09 (§5); questions 5 and the `igc_msp` C++ delete
are still open.

Part of `test_expansion_plan.md` (§5 T2, decisions go to its §8). For each C++ file under 30% coverage (C++ tests
alone, frenchpeas, `script/coverage.sh` 2026-11-08), each unconditional Python skip and each program no test runs,
the choice is **test it, delete it, or accept it as untested** (with the reason). `develop_2_0` allows removing API,
and deleting dead code is cheaper than testing it. Only downstream projects (ECOSTRESS, OCO-3, MSPI, AFIDS users)
show what is live; "Python use" below only counts this repository.

## 1. C++ files under 30%

### 1.1 Proposed: test (core code, clearly live)

Being tested now in T3/T4: the Interface base classes (`image_ground_connection.cc`, `tie_point.cc`,
`raster_image_multi_band.cc`, `sub_raster_image.cc`, `memory_raster_image_float`, `igc_collection`,
`image_matcher.cc`, `image_to_image_match.cc`, `feature_detector.cc`, `velocity_aberration.h`, `rpc_image.h`), the
Support base classes (`functor.cc`, `generic_object*.cc`, `*functor_with_derivative.cc`, `tiled_file.cc`), orbit
corrections (`orbit_correction.cc`, `orbit_offset_correction.cc`, `orbit_piecewise_correction.cc`,
`orbit_time_shift.cc`, `spice_kepler_orbit.cc`), `igc_rolling_shutter.cc`, `map_info_image_ground_connection.h`,
cameras (`camera_radial_distortion_and_transform`, `glas_gfm_camera.h`), the raster helpers (`scale_image`,
`image_mask_image`, `ground_mask_image`, `apply_mask.h`, `raster_averaged.h`, `magnify_*`, `smooth_image.h`,
`dem_to_raster`, `raster_image_tiled_file.cc`, `ray_caster_resampler`, `pyramid_image_matcher`, `gdal_multi_band`,
`geometric_model_image`, `quadratic_geometric_model.h`), `eci_tod.cc`, the RSM files (`rsm.h`,
`rsm_direct_covariance_a.cc`, `rsm_multi_section.h`, `rsm_rp_plus_grid`, `rsm_nitf.cc`), `nitf_support.h`,
`surface_image_to_image_match.h`.

### 1.2 Proposed: accept as untested on frenchpeas, measured on rifle (need data we can't ship)

| File | Why |
|---|---|
| `lib/Mspi/air_mspi_igc{,_collection}.cc`, `air_mspi_l1b1.cc`, `air_mspi_time_table.cc` | Need AirMSPI L1B1 files. If rifle has none either: **maintainer, is AirMSPI still live?** |
| `lib/CartLab/landsat7_global.cc`, `landsat7_panchromatic.cc` | Need the Landsat 7 global mosaic. **Maintainer: still used?** (no Python use) |
| `lib/CartLab/srtm_dem`, `copernicus_dem`, `trex_dem.h` | Need the DEM directories (`/raid`). A tiny synthetic tile directory in `unit_test_data` would let them run anywhere; worth it for SRTM (used by Python and production) |
| `lib/GeoCalCore/Implementation/mola_dem_file.cc`, `spice_dem` | Mars data |
| `lib/GeoCalCore/Implementation/did_datum` | Needs the DID datum file |
| `lib/GeoCalCore/Implementation/sdp_helper` | Needs the EOS SDP toolkit (only built when it's available) |
| `swig_rules/lib/python_lib_init.h`, `swig_to_python.h`, `swig_type_mapper*.h`, `python_ref_ptr_cleanup.h` | Only run from Python (covered by the Python tests: 64.6% of `swig_rules/lib` with them); replaced by nanobind in Phase 6 |

### 1.3 Proposed: maintainer decides, delete or keep (no use found in this repository)

| File | Python use | Notes |
|---|---|---|
| `lib/CartLab/paint_class.cc` | none | 23 lines; looks like a one-off classification utility |
| `lib/CartLab/worldview2_cloudmask.cc` | none | 34 lines |
| `lib/GeoCalCore/Implementation/image_point_display.{h,cc}` | none | writes a VICAR display file; one C++ test |
| `lib/GeoCalCore/Interface/forstner_feature_detector.cc` | 2 modules, 3 tests | 116 lines at 0% from C++; probably keep and test |
| `lib/Msp/igc_msp.{h,cc}`, `igc_msp_test.cc` | not built at all (not in `msp.am`) | the test says "Old code, we will remove"; the Python `igc_msp.py` replaced it. **Proposed: delete** |
| `python/bin/tiepoint_to_error` | installed by `bin.am` | Python 2 code (`print "..."`), a SyntaxError; its `--help` test is an xfail. Port or delete |
| `lib/GeoCalCore/Implementation/eci_tod_burl.cc` | used in 2 Python tests | an alternative ECI TOD implementation; keep if it's the reference for `EciTod` |

## 2. Unconditional Python skips (target 8: none left)

Grouped; each needs fix, delete, or a conditional skip with a reason.

| Group | Tests | Proposal |
|---|---|---|
| Interactive display (`plt.show`) | `raster_image_extension_test.py::test_display{,2}`, `tie_point_collect_test.py::test_show_image`, `dem_generate_test.py::test_plot`, `linear_gradient_bad_pixel_detection_test.py` | A `manual` marker run only with `--run-manual` (like `--run-long`), so they aren't counted as skips |
| Needs data at a fixed local path (`/data/smyth`, `/raid28`, `ctx.cub`) | `pds_label_test.py::test_pds_label_isis`, `sba_test.py::test_mspi_*` (3), `geocal_nitf_rsm_test.py::test_bowtie_multi_poly`, `tie_point_collect_picmtch_test.py::test_mars_search`, `job_database_test.py::test_abcd*` (2) | `skipif(not os.path.exists(path))`, so they run where the data is |
| One-time development scripts | `mars_glas_test.py` (3), `glas_gfm_test.py::test_create_steep_igc`, `test_create_dataset_refraction` | Move to a `scripts/` or `examples/` directory, or delete |
| "Doesn't currently work" | `spot_reflectance_test.py` (2), `shape_file_test.py` (3), `misc_test.py::test_cib01_data`, `tie_point_collect_test.py::test_fm`, `problem_rsm_test.py` (2), `world_view2_reflectance_test.py::test_nitf`, `ray_caster_resampler_test.py` | **Maintainer: fix or delete** (is `SpotReflectance` still used? `ShapeFile` writing?) |
| No reason given | `tie_point_feature_matching_test.py` (6: SIFT, SURF, KAZE, AKAZE, BRISK, ORB), `igc_collection_extension_test.py` (2), `geocal_nitf_rsm_test.py` MSP ones (4) and `test_rsm_sample_file_e`, `geocal_nitf_snip_test.py`, `isis_support_test.py`, `multiprocess_test.py`, `simultaneous_bundle_adjustment_test.py`, `spice_igc_test.py`, `spice_camera_test.py`, `tie_point_extension_test.py` | Try each: if it passes, unskip; if it needs MSP/ISIS, `require_msp`/`require_isis`; otherwise ask |

## 3. Programs no test runs

T3(e) gives every program a `--help` test. For T6 (one real run on small data per production program) the
maintainer needs to name the **production programs**. Proposal, from what they do and what the other tests use:
`igc_project`, `igc_to_rpc`, `rsm_project`, `rsm_tiepoint`, `rsm_improve`, `tp_show`, `tpcol_to_table`,
`tiepoint_to_error`, `shelve_show`, `gdal_to_erdas`, `nitfinfo`, `height_to_color`, `surface_image_project`.
Probably development or one-off: `abachd`, `findepend.py`, `gen_geneplot_cmd.py`, `sample_vicar_python`,
`doughnut_diff`, `srtm_90m_create_ocean_tile`, `usgs_create_ocean_tile`, `pomm_generate_model`, `mars_*`,
`airmspi_dem`, `shelve_airmspi_igc`, `msp_check`.

## 4. Questions for the maintainer

1. AirMSPI (`lib/Mspi/air_mspi_*`) and Landsat 7 (`lib/CartLab/landsat7_*`): still live, or delete?
2. `PaintClass`, `WorldView2CloudMask`, `ImagePointDisplay`, `SpotReflectance`, `ShapeFile.write`: delete?
3. Is a small synthetic SRTM tile directory in `unit_test_data` (well under 1 MB) acceptable?
4. Which programs are production (§3)?
5. The one-time development tests (§2): move to `examples/` or delete?

## 5. Maintainer decisions (2026-11-09)

1. AirMSPI and Landsat 7 are **still live**: keep. Test where possible (Landsat 7 with synthetic data if it can be
   made small; AirMSPI needs MSPI-Shared, so measured on rifle).
2. `PaintClass`: **removed** (f6c06e16). `WorldView2CloudMask`, `ImagePointDisplay`, `SpotReflectance` and
   `ShapeFile`: **keep** (so test them).
3. A small synthetic SRTM tile directory in `unit_test_data`: **yes**.
4. Production programs: all of §3's programs, both lists, except `findepend.py` and `gen_geneplot_cmd.py`, which
   were **removed** (f6c06e16). Several are rarely used but kept. So `tiepoint_to_error` gets ported to Python 3, and
   each gets a real run in T6.
5. Still open: the one-time development tests (§2), and deleting the unbuilt `lib/Msp/igc_msp` C++.
