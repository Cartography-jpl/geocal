# Phase T working notes (subagent results, for T7 and §8 of test_expansion_plan.md)

## cpp-interface (merged 2026-11-08, 56536618)
Done: T4.2 (raster_image, with_parameter, image_ground_connection base + Offset/Copy, tie_point, rpc_image,
raster_image_multi_band, igc_collection, ipi, orbit, time_table, look_vector, camera), T3(c) helper
`lib/GeoCalCore/Support/derivative_test_support.h` (check_derivative, check_derivative_array) + auto_derivative,
array_ad. 706 C++ cases pass.
Fixed (own commits): RasterImage::write non-contiguous array; compare_igc NaN; Ipi extended line off by one
(behavior change, in RELEASE_NOTES_2.0.md); QuaternionOrbitData offset ctor null deref (CF start).
Found, not fixed (for Phase 0 step 9):
- Ipi::time_with_derivative: Gp_with_der overload ignores position derivatives; dline/dt by forward FD (eps 1e-3 s),
  camera-parameter gradients only ~0.15% (line) / 3% (sample) accurate.
- Ipi::time_with_derivative skips the max_frame_extend filter time() applies.
- sc_look_vector(Gc, Ref): non-derivative returns vector from refraction_reverse, derivative version to the
  uncorrected point; lengths differ (directions agree).
- "with derivative" look vectors print full multi-line AutoDerivative (cosmetic).
- MemoryRasterImage(nl, ns) is uninitialized (tests must fill it).
Not done (left for later round): T4.1 swig_rules/lib, generic_object_map, tiled_file, Support files under 80%
(geocal_gsl_root etc.), remaining Interface gaps: geocal_rpc.cc, lsm_matcher.cc, dem_map_info.cc, map_info.cc,
forstner_feature_detector.cc, sub_raster_image.cc, raster_multifile, memory_raster_image_float, feature_detector,
camera.cc, geodetic, coordinate_converter. RpcImage::fit skipped (deprecated, writes files to cwd).
