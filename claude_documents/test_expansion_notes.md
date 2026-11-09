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

## cpp-impl (merged 2026-11-09, a4b874ab)
Done: OrbitOffsetCorrection, OrbitPiecewiseCorrection, OrbitTimeShift, SpiceHelper, SpiceKeplerOrbit, PosCsephb/
AttCsattb/OrbitDes, OrbitQuaternionList (+cache/offset/ScCoorOffset), OrbitArray, QuaternionCamera (all 8
conventions), CameraRadialDistortion(+AndTransform), ScaleImage(+MultiBand, +IGC), ImageMaskImage, GroundMaskImage
(old test was all under #ifdef FALSE), RayCasterResampler, IgcMapProjected(+MultiBand), IgcMultiplePass, IgcArray,
MapInfoImageGroundConnection, PyramidImageMatcher. 808 C++ cases pass after merge (49 s).
Big finding: orbit_offset_correction_test, orbit_piecewise_correction_test, orbit_time_shift_test,
igc_rolling_shutter_test used #ifdef HAVE_HDF5 without geocal_config.h, so they never ran. Fixed (include added).
Audit of other files given to the round 2 interface agent.
Fixed: SpiceToolkitCoordinateInterface::to_inertial/to_fixed with velocity (stale m2; no callers in lib/python);
IgcMultiplePass::subset offset.
Found, not fixed (expected failures; Phase 0 step 9):
- orbit_des.cc PosCsephb::pos_vel(TimeWithDerivative): checks i >= rows() not rows()-1, reads one row past end at
  last point (test returns early with a comment).
- orbit_des.cc AttCsattb::att_q(TimeWithDerivative) LINEAR: computes sign-flipped a1 but interpolates unflipped
  att(i+1) (expected_failures(3)). Possibly NEAREST_NEIGHBOR uses floor not nearest (untested).
- orbit_quaternion_list.cc OrbitQuaternionList::position_cf passes q1->velocity_cf() for both ends; differs from
  orbit_data(T)->position_cf() by 273 m in test (expected_failures(1)).
- image_mask_image.cc area_any_masked: Line + Number_line >= number_line() treats area ending at edge as outside
  (expected_failures(2)).
- pyramid_image_matcher.cc: only_accept_finest_resolution with start_level>1 returns failure right after coarse
  success (expected_failures(1)); loop stops at lv==1 (factor 2) so full resolution never matched (untested).
Not done: igc_rolling_shutter beyond enabling old tests, glas_gfm_camera, galileo_camera,
camera_rational_polynomial, sensrb_camera, ipi_image_ground_connection, raster_averaged, magnify_bilinear,
smooth_image, dem_match, geometric_model_image, local_rectangular_coordinate, planet_coordinate, piecewise_linear,
resampler.

## cpp-generic (merged 2026-11-09, 7921dd50)
Table: `lib/GeoCalCore/Implementation/serialize_all_instances.{h,cc}` + `serialize_all_instances_{geometry,orbit,
image,dem,misc,basic,rsm}.cc`; test `serialize_all_test.cc` (suite serialize_all: table_sanity, print, round_trip;
~3.8 s). `add_object<Class>(table, name, factory[, compare[, available]])`; entries have write()/check(xml), so Phase 0
step 5 golden archives can reuse it. `known_round_trip_failure` entries must throw (test complains when fixed).
123 entries run on frenchpeas (~132 total). Covers most of the 110 "not run" classes; skipped at runtime for data:
SrtmDem, TrexDem, GdalTrexDem, CopernicusDem, MolaDemFile, DidDatum, Landsat7*, SpiceDem; AirMspi* entries under
#ifdef HAVE_MSPI_SHARED (not compiled on frenchpeas, untested!).
Not in table: TiledFile family (no concrete serializable subclass besides AirMspiL1b1File), VicarCartLabMultifile,
RasterMultifile (protected/abstract), abstract bases, most already-tested classes that need external files
(GDAL/VICAR images, SpiceOrbit, Quickbird/Spot/Argus, MSPI configs).
Found, not fixed:
- WorldView2CloudMask can't serialize: WorldView2CloudMaskHelper (defined only in the .cc) not registered.
- VicarCartLabMultifileSetup can't be read back: CartLabMultifile::load reads directory "fake_dir".
- MemoryDem and ImageMaskImage have no serialization registration.
- RsmDirectCovarianceA from string-only constructor segfaults on print (*cconv null); IgcRollingShutter with null
  image segfaults on print.
- operator<< for ArrayAd<double,4> prints "Error: operator<< for 5D Array is not supported!" to stderr.
- RpcImageGroundConnection in RsmFixture holds a 5762x27526 MemoryRasterImage (serializing takes minutes).
- Test order dependency: vicar_raster_image/vicar_label needs test_out/vicar_copy.img made by an earlier test;
  fails in a fresh build dir. Also several tests need test_out/ to exist and dummy.pdf in the run directory.

## py-bindings (merged 2026-11-09, b256bb4f)
T3(e) `python/tests/unit/programs_help_test.py`: every program in python/bin with --help (43 docopt programs pass,
findepend.py no-arg usage; gtproj2, pan_sharpen, rpcorrsmfwd, sample_vicar_python are VICAR/TAE tasks, compile only;
gen_geneplot_cmd.py reads all_bckgd_plots.txt on import, compile only). `tiepoint_to_error` is Python 2 code
(print statement, SyntaxError), xfail(strict): T2 decision (port or delete).
T3(d) `python/tests/{swig_smoke_infra.py,swig_smoke_table.py,unit/swig_smoke_test.py}`: 372 of 386 constructible
classes; 14 skipped with reasons (protected ctors: Camera, Orbit, OrbitCorrection, CalcRaster*, ImageGroundConnection,
IgcCollection; RasterImageTiledFile; AutoDerivativeRefDouble; VicarArgument (segfaults outside TAE); ios/iostream/...).
construct, str, pickle (193 classes), every property, 35 classes with method use. test_every_class_accounted_for fails
on a new class. Method coverage target (half of methods) far from met.
Full Python suite after merge: 1554 passed, 356 skipped, 1 xfailed, 2m09s at -n 10 (fixed __pycache__ listed as a
program).
Bugs found, not fixed (worked around in the table with bad_props/read_props=False):
1. Segfault: RasterImage.is_geodetic_360 with no MapInfo (MemoryRasterImage, calc rasters).
2. Segfault: `data` property on non-Memory rasters (ApplyMask, ScaleImage, SmoothImage, Magnify*, DemToRaster,
   DoughnutAverage, PanSharpen, QuickMosaic, IgcMapProjected, IgcSimulated, MaterialDetect, ...);
   RasterImageTileIterator.end segfaults.
3. Heap corruption: MemoryDem.elevation_data ("multi_array no destructor", "corrupted size vs. prev_size").
4. ArgusCamera, QuickBirdCamera, MspiCamera have empty parameter_mask_: fit_* properties segfault, *_subset raise.
5. number_file_read broken on Srtm90mData, UsgsDemData, VicarCartLabMultifileSetup (AttributeError
   _v_number_file_read); number_tile missing on MagnifyReplicate, SmoothImage.
6. Segfault printing default-constructed RsmAdjustableParameterA/B, RsmDirectCovarianceA, RsmIndirectCovarianceB,
   RsmBParameterDesc.
7. Vector_X of shared_ptr objects (Camera, GroundCoordinate, RasterImage, QuaternionOrbitData) made from Python can't
   append (xfail test_vector_shared_ptr_append).
8. Pickle: QuickBirdTimeTable, HdfOrbit_EciTodBurl_TimeAcs, MemoryMultiBand (and users): unregistered class;
   Array_double_N: NameError _new_from_set.
9. BlitzArray_*_5.._8 constructors accept only up to 4 extents.

## py-targeted (merged 2026-11-09, 6fd7e253)
Tests for tie_point_collect, glas_gfm (no MSP), tie_point_extension, dem_generate, local_target, shape_file (the old
tests were all skipped), job_database, job_handle (new), spot_reflectance (replaces skipped tests), air_mspi_igc
(synthetic HDF5 via h5py), image_ground_connection, world_view2_reflectance, warp_image, instrument_reflectance
(new), docopt_simple, misc, geocal_nitf_des. Full Python suite after merge: 1698 passed, 357 skipped, 6 xfailed,
2m25s; mypy clean.
Fixed: TiePointCollect igc1.coverage -> cover; DemGenerate.height_all(all_image) self -> send; OutLocalTarget.remove
.error file; SpotReflectance.dn2TOAReflectance (always raised; new override via radiance -- maintainer should check the
physics); warp_image Path -> str. Coordinator fixed ShapeFile.__del__ after failed __init__.
Found, not fixed:
- air_mspi_igc.py view_azimuth: bilinear weights swapped (pt[1] (line, sample+1) weighted by line fraction). xfail.
- AirMspiIgc pickle fails in __getstate__ on self.title (SWIG _v_title on Python-derived object). xfail.
- OrbitDataImageGroundConnection with NoVelocityAberration: image_coordinate(ground_coordinate(ic)) off by ~1.5
  samples (exact with default/exact aberration). C++. xfail in glas_gfm_test.py.
- shape_file.py: the remove-existing-.shp check compares splitext tuple to ".shp" (dead code; OGR overwrites).
- AFIDS gtproj2 (called by gtwarpxd) uses IbisColumn.data, which the 2.0 wrapper doesn't expose: the two real
  warp_image runs fail, xfail(strict=False). Needs AFIDS update or exposing data.
Not reached: sqlite_shelf, ray_caster_resampler_extension, ipython (0%), geocal_nitf_rsm, geocal_nitf_image,
linear_gradient_bad_pixel_detection, landsat_update, pds_label, parallel_process, raster_image_extension,
doc_inherit, priority_handle_set, mmap_file, tempdir, gaussian_stretch, tie_point_collect_picmtch,
glas_gfm_covariance. dem_generate_test.py ~50 s (shared fixture ~28 s per worker).
