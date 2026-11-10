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

## cpp-interface round 2 (merged 2026-11-09, f99c18c2)
HAVE_ include audit (dcc508a0): added geocal_config.h to library files lib/Mspi/srtm_90m_dem.cc, usgs_dem.cc (their
HAVE_VICAR_RTL geoid datum code was compiled out!) and tests gdal_raster_image_test (nitf_corner), igc_map_projected_test,
igc_simulated_test, feature_detector_test (HAVE_GDAL tests), air_mspi_*_test (HAVE_MSPI_SHARED, still off here).
T4.1: tiled_file, geocal_gsl_root, generic_object_map (new), statistic, covariance, geocal_time, observer,
geocal_gsl_matrix, geocal_exception; Interface: sub_raster_image, memory_raster_image_float (new),
raster_multifile (new). 861 C++ cases after merge.
Fixed: UnixToolkitTimeInterface parse_time tm_mon/tm_year convention (dates days off) and to_string rounding;
Exception copy constructor put pointer.
Found, not fixed: unix toolkit leapsecond table built from 365-day years (drifts; e.g. 2016-12-31 leapsecond lands
~2016-12-26), expected_failures in geocal_time/unix_leapsecond_table.
Not done: hdf_file, blitz_array_serialize_support, tre_support, memory_map_array, geocal_quaternion.h, dir_change,
boost_pcall; serialization of TiledFileBase/TiledFile_int_2/functor classes; Interface geocal_rpc, lsm_matcher,
dem_map_info, map_info, forstner_feature_detector, feature_detector.cc, camera, geodetic, coordinate_converter.
Environment: worktree builds need dummy.pdf in the run dir (else the VICAR fixture aborts the whole run with
TAE-BADFILE) and test_out/vicar_copy.img (vicar_raster_image/vicar_label). CartLab agent is fixing vicar_label.

## cpp-rsm (merged 2026-11-09, 55a43bea)
Tests: rsm, rsm_rational_polynomial (was not in implementation.am, never built!), rsm_grid, rsm_low_order_polynomial,
rsm_multi_section, rsm_rp_plus_grid, rsm_id, rsm_direct_covariance_a, rsm_indirect_covariance_b,
rsm_adjustable_parameter_a/b, rsm_polynomial, rsm_image_ground_connection, rsm_nitf (now really runs),
glas_gfm_camera, quadratic_geometric_model, geometric_model_image. No library changes.
Found, not fixed:
- RsmGrid::max_x/y/z (rsm_grid.h ~186-190) return start + delta*number, last node is number-1 (expected failure
  max_is_last_node); RsmGrid::fit (~385) same off-by-one, after set_z_range the grid doesn't span the range
  (set_z_range_fit).
- RsmMultiSection::fit_start(Data) (~162) doesn't set the low-order polynomial's line/sample range; fit_section gets an
  empty range and GSL aborts the process with too few points (fit_by_section_from_data disabled).
- QuadraticGeometricModel after serialization no longer refits on tie point notify (serialize_observer, expected).
- QuadraticGeometricModel with empty tie points aborts in the GSL fit.
- Default RsmIndirectCovarianceB print dereferences null converter.
- RsmGrid::tre_string/read_tre_string (~763, 861) scale sample values with the row fractional digit count.
- activate_ground_correction skips parameter 27 in RsmDirectCovarianceA and RsmAdjustableParameterA while the
  equations use p(27) (characterization test).
- RsmBParameterDesc TRE read/write "TODO fill this in" for G type.
- lib/Msp/igc_msp.{h,cc,_test.cc} not built at all (added to triage).
Not done: geocal_rpc fitting, phase_correlation_matcher/FFTW, location_to_file/libsdbx, all GDAL files,
glas_gfm_read_nitf/write_nitf.

## cpp-impl round 2 (merged 2026-11-09)
Tests: igc_rolling_shutter (17-parameter jacobian), igc_collection_rolling_shutter/orbit_data, galileo_camera,
camera_rational_polynomial, sensrb_camera, ipi_image_ground_connection, orbit_data_image_ground_connection,
igc_ray_caster, igc_simulated, igc_image_to_image_match, surface_image_to_image_match, dem_match, raster_averaged,
raster_subsample, quick_mosaic, map_reprojected_image, context_sqrt_decode_image, magnify_*, smooth_image,
apply_mask (new), dem_to_raster (new), piecewise_linear, eci_tod, eci_tod_burl, local_rectangular_coordinate,
planet_coordinate, misc_array_function.
Fixed: GalileoCamera dcs_to_focal_plane derivative (dr/dR); IgcRayCaster path distance; AveragedImageGroundConnection
jacobians (res(0) /= n on 2D array); RasterAveraged/RasterSubSample factor 0 SIGFPE; DemToRaster ignored Lstart/Sstart.
Found, not fixed (expected failures):
- RasterAveraged/RasterSubSample RPC: only line/sample scale divided, not offsets; averaged RPC off ~1700 lines,
  3200 samples (rpc_averaged_coordinate).
- MagnifyBilinear (i/n) vs MagnifyBilinearImageGroundConnection ((i+0.5)/n-0.5) disagree by 0.25 px at n=2.
- IpiImageGroundConnection::image_coordinate_jac_parm: sample derivative for camera rotations about line-direction axes
  ~10% off (time shift effect missing?) (jacobian_sample_time_coupling).
- array_local_median ARRAY_LOCAL_MEDIAN_REPEAT: left corner pixels unrepeated (local_median_repeat_corners).
- ray_cast_ground_coordinate (misc_array_function.cc) passes resolution 1e6 which is also the DEM intersection
  accuracy: ground points off by km (ray_cast_ground_coordinate_accuracy).
Not marked: IgcRollingShutter::print null image segfault; PiecewiseLinear::value_with_derivative null access mixing
no-gradient parameters with gradient time; IgcCollectionRollingShutter round trip 0.08 sample (orbit interpolation
used in ground_coordinate but not image_coordinate).
Not done: resampler, iterative_morphological_dilation, pan_sharpen, memory_dem, aircraft_orbit_data, ypr_orbit_data,
tle_orbit, spice_orbit, spice_planet_orbit, refraction_*, velocity_aberration_exact, igc_simulated_ray_caster.

## cpp-generic round 2: CartLab and Mspi (merged 2026-11-09)
Tests: vicar_lite_file (synthetic files, all types, both byte orders, BSQ/BIL/BIP, labels, map info, RPC, RSM/GLAS
XML, compressed), vicar_file (labels, update, map info/RPC round trips), vicar_raster_image (all types, mmap,
multi-band), cart_lab_multifile (new: synthetic tiles in test_out), vicar_dem, datum_geoid96 (synthetic globe),
Mspi (gimbal, ground orbit/igc, paraxial transform, camera, config file, usgs_dem, srtm_90m_dem, ifstream_cs,
air_mspi_file, AirMspiNavData), QuickBird, Spot, Argus, PosExportOrbit; serialization table entries for these.
Fixed the vicar_raster_image/vicar_label order dependency (makes its own vicar_copy.img).
Fixed: VicarLiteFile::read_int byte-swapped FULL; VicarFile::label_set(double, property) REAL -> DOUB;
PosExportOrbit::init infinite loop on unopenable file.
Found, not fixed:
- VicarFile::set_rsm and set_igc_glas_gfm with XML both write <stem>.xml (second clobbers first; reading GLAS then
  loads an Rsm and segfaults).
- QuickBirdTimeTable no serialization registration (known failure in table).
- VicarLiteFile can't read/write byte-swapped REAL/DOUB (throws; documented by a test).
- VicarFile read-back has no double label type (doubles come back as REAL); a VicarFile opened for WRITE doesn't update
  its label list until reopened.
- SpotOrbit doesn't check attitude times are sorted.
- GroundMspiIgc::image_coordinate inverts the look vector only to ~2 samples.
- ArgusOrbit, QuickBirdTimeTable throw std::ios_failure, not GeoCal Exception, on a missing file.
- Writing compressed VICAR (BASIC) through VicarRasterImage fails with RTL status -82 here.
Not done: ibis_file (vicar_file lines 449-503), doughnut_average, material_detect, vicar_ogr, vicar_argument (TAE),
MspiCamera camera_mode 1, AirMspiOrbit beyond nav data, DatumGeoid96 against real EGM96.

## Checkpoint coverage (frenchpeas, 2026-11-09, develop_2_0 after the CartLab merge)
C++ tests alone 84.1% (29,606 of 35,215 lines; target 1 met), with Python 86.3% (target 2 met). By area (C++ alone /
both): Support 89.5/90.4, Interface 88.0/89.2, Implementation 86.2/88.4, CartLab 77.2/78.7, Mspi 63.5/65.7 (AirMSPI
needs MSPI-Shared), swig_rules/lib 36.1/77.6 (Python-only headers). Serialization run by C++ tests: 242 of 284 (the
rest are abstract bases or data-dependent: AirMspi, Landsat7, SRTM/TREX/Copernicus/Mola/Spice DEMs, DidDatum,
TiledFile family). Python package 77.4% (target 80%). Bindings: 1,298 of 3,573 wrapped methods (36.3%), 358 of 392
constructible classes constructed, 38 of 209 modules with none of their own methods called. C++ suite 1115 cases,
1m28s; Python 1698 passed, 2m00s.
Files over 50 lines below 50%: gdal_raster_image.{h,cc}, gdal_multi_band.cc, rpc_image.cc, hdf_file.{h,cc} (round 3
in progress), air_mspi_*, landsat7_global, trex_dem (T2/data), python_lib_init.h (Python only).

## cpp-rsm round 2: GDAL, FFTW, libsdbx, RPC (merged 2026-11-09)
Tests: phase_correlation_matcher (shift recovery on bilinear-shifted xxim1; pure synthetic noise peaks at the window
corner, so the matcher is texture-sensitive: pocketfft replacement needs realistic data), geocal_fftw, location_to_file
(30x30 grid vs brute force), geocal_rpc (fit recovers known RPC, blunders, fit_coarse, jacobians both types, A/B
equivalence, Mars), gdal_raster_image (7 types, multi-band, map info, RPC in GTiff/NITF, overviews, save*),
geocal_gdal, gdal_multi_band (new), gdal_dem, gdal_datum, ogr_coordinate (known UTM/web mercator values), geotiff_file,
nitf_support (new).
Fixed: Rpc::fit blunder braces; Rpc::polynomial_jac RPC_A terms 7-10 order; GdalRasterImage initialize tile line size;
geocal_gdal c_str() into growing vector<string> (TILED=YES lost; reserve); gdal_openex empty option list; gdal_rpc read
ERR_BAND/ERR_BIAS; GeotiffFile::init throw; -> throw e; quaternion_to_nitf 2D overload rows/cols; GdalMultiBand::print.
Found, not fixed (expected failures):
- gdal_rpc writes RPC offsets/scales with %.4f (0.0123456 -> 0.0123) (geocal_gdal/rpc_small_scale_precision).
- TiledFile::read_ptr block reads ignore written-but-unflushed tiles; single-pixel reads see them
  (gdal_raster_image/block_read_after_unflushed_write).
Not tested: GdalMultiBand::close doesn't release gd; writing to read-only GdalRasterImage throws from the destructor's
flush (abort); Planetocentric map info not written by gdal_map_info (by design per comment); Geodetic360 map info reads
back as Geodetic (190E -> -170); Fftw2dForward.data_out blitz view uses row stride Ncol but FFTW packs Ncol/2+1 (only
first row correct; existing spot check reads misaligned memory); OgrCoordinate(ogr, GroundCoordinate) overwrites its
cf-transform result (harmless).

## py-targeted round 3 (merged 2026-11-09, d74055d7)
Tests: sqlite_shelf, doc_inherit (new), tempdir (new), priority_handle_set, parallel_process (new), pds_label (faked
subprocess for .bsp/.bc), ray_caster_resampler_extension (new), ipython (stubbed ipywidgets), landsat_update (faked
glob), linear_gradient_bad_pixel_detection, geocal_nitf_image, geocal_nitf_rsm (all RSM types round trip),
glas_gfm_covariance. Agent's estimate: package ~82%. Python suite 1757 passed, 2m04s; mypy clean.
Fixed: NitfImageGdal.write_to_file used unset data_size.
Coordinator: the smoke table's RpcImageGroundConnection used the large igc_rpc fixture (18.6 s pickle); now 100x100.

## cpp-interface round 3 (merged 2026-11-09)
Tests: hdf_file (HDF5 C++ API written file, all read paths, failures), RpcImage::fit (in test_out via DirChange,
recovers offset RPC 3.68 m -> 0.0003 m), ground_coordinate, coordinate_converter, map_info, dem_map_info,
feature_detector, lsm_matcher, geocal_quaternion, memory_map_array, boost_pcall, dir_change (new), tre_support (new),
igc_simulated_ray_caster, ypr/aircraft orbit data, iterative_morphological_dilation, pan_sharpen, resampler,
memory_dem, velocity_aberration_exact, tle_orbit, spice_orbit, ibis_file, vicar_file compression, doughnut_average,
material_detect, vicar_ogr.
Fixed: RpcImage fit_coarse/fit_fine fitted a temporary copy (rpc() returns by value); RpcImage::match didn't clear
im_success_diagnostic; MaterialDetect closest_material_dif/material_dif looped over member data; the distance wrapper
classes picked the CalcRaster copy constructor.
Found, not fixed (expected failures):
- YprOrbitData(QuaternionOrbitData, Euler_order) always decomposes ZYX and only relabels (round_trip_other_orders).
- DoughnutAverage::calc with Allow_gore=false checks the whole tile incl. zero padding (no_gore_is_window_based).
Other: LsmMatcher(-21, 21) bad_alloc before range checks; hdf_file read_attribute needs rank-1 attributes (scalar
numeric throws; vector<string> on non-string reads garbage and segfaults); boost_pcall garbage -> bad_alloc;
has_attribute("noslash") throws; YprOrbitData ignores invalid euler characters.
Skipped: spice_planet_orbit (Mars kernels), refraction_* (MSP/SDP), blitz_array_serialize_support/array_ad/tiled_file
(serialization lines only), VicarFile(int Instance,...) compressed ctors (would overwrite OUT used by other tests).

## py-bindings round 2 (merged 2026-11-09, 26effb43)
~1,100 more wrapped methods called (agent's count by a call-tracking pytest plugin: ~2,406 of 3,449, ~70%; ~650 are
generic BlitzArray/Vector_* wrappers). Modules with none of their own methods called: 38 -> 16 (functors and GSL
wrappers not callable from Python; spot_orbit unconstructible; srtm/trex/copernicus/landsat7/did_datum need data;
air_mspi_* need MSPI-Shared). New files python/tests/unit/swig_*_test.py. Python suite 2014 passed, 3m52s.
Bugs found, not fixed (xfail(strict) where an exception, avoided where a crash):
1. QuickBirdOrbit, SpotOrbit "abstract" in the wrapper, can't be constructed.
2. AutoDerivativeDouble, Quaternion_double, Quaternion_AutoDerivative_double define only Python 2 __div__ (a / b is a
   TypeError); AutoDerivativeDouble has no unary minus.
3. TimeWithDerivative has no rich comparison (only __cmp__) and no + float.
4. BoostArrayAutoDerivativeDouble_3[i] segfaults out of range; Array_double_N[i] reads out of bounds unchecked;
   protected ImageGroundConnection.initialize segfaults with bad arguments.
5. Exception("hi").what() returns "hiah" (dangling pointer for short strings).
6. ImageMatcher.match returns uninitialized location when the match fails.
7. QuaternionCamera.principal_point_with_derivative(band) returns uninitialized FrameCoordinate.
8. GdalBase linear_unit_scale, linear_unit_name, raster_band raise AttributeError (missing _v_ methods).
9. RsmPolynomial.set_rpc_coeff SystemError; coefficient array read-only from Python.
10. Rsm.polish_intersection boost bracket error when the start is already the exact solution.
11. Opaque SWIG return values Python can't use: Quaternion_*.to_matrix (dangling zero-size array), print_to_string,
    QuickBirdEphemeris.ephemeris, QuickBirdAttitude.attitude, Fftw output arrays, MspiConfigFile.value_vector_bool,
    TiledFileBase_2 size/tile_size/get/read/write (boost::array), ci_to_cf(T, matrix), cf_to_ci_with_vel,
    convert_position_and_velocity.
12. Quaternion_double.from_matrix(to_matrix()) aborts the process (uncaught C++ exception).
13. Vector_X of shared_ptr types (Vector_GroundMask, Vector_ImageMask, ...) can't be built from Python, so
    Combined*Mask.mask_list_set unreachable.
14. Geodetic360.longitude returns -160 for 200 degrees (only the printed form shows 200).

## Final coverage (T7, frenchpeas, 2026-11-09, 746c4d66)
C++ tests alone 88.2% (31,265 of 35,442), with Python 90.1%. Support 93.8/94.9, Interface 93.1/94.7, Implementation
90.3/91.7, CartLab 81.4/82.3, Mspi 63.5/66.6, swig_rules/lib 38.5/82.8. Serialization 242 of 284. Python package
82.1%. Bindings 2,470 of 3,573 methods (69.1%), 361 of 392 classes constructed. C++ 1,239 cases (31 expected
failures), about 1m31s; Python 2,014 passed, 357 skipped, 19 xfailed, 3m52s. Recorded in the plan's §3.10 and §4.1.

## py-skips (target 8, merged 2026-11-09, dca55d06)
`manual` marker and `--run-manual` (conftest.py, pytest.ini) for plt.show tests and hand-run regenerators; data-path
skips now skipif(path exists) (pds_label isis, sba mspi/jac, job_database abcd, picmtch mars, spice_igc ctx); stale
skips removed (multiprocess, simultaneous_bundle_adjustment, igc_collection_extension test_time, shape_file x3);
tie_point_feature_matching skipif cv2.xfeatures2d/pptx/data; strict xfails for test_igc_array_with_igc_collection
(IgcArray no longer takes an IgcCollection) and test_modify_rsm_tre (TREs regenerated on write); non-strict xfails,
unverified (need MSP or data): geocal_nitf_rsm *_with_msp (3), test_rsm_sample_file_e, geocal_nitf_snip
test_snip_create; test_bowtie_multi_poly now @long_test (MSP, unverified). 12 unconditional skips left (maintainer):
glas_gfm create_steep_igc/create_dataset_refraction (pass, but overwrite unit_test_data files the C++ tests use),
mars_glas (3, Mars kernels), problem_rsm (2, MSP), ray_caster_resampler (/bigdata path), misc test_cib01_data
(CIB1_ROOT), world_view2_reflectance test_nitf, tie_point_collect test_fm (/data/geocal_test_data, 2 min).
Coordinator: fixed flaky swig_misc_methods2_test::test_ground_mask_image (uninitialized MemoryRasterImage).
Python suite 2,020 passed, 349 skipped, 21 xfailed, 2m48s.

## T2 decisions follow-up (2026-11-09): progs-a, progs-b, cpp-data (merged)
Removed PaintClass, findepend.py, gen_geneplot_cmd.py (f6c06e16). `make install` doesn't remove a deleted SWIG
module's installed `geocal_swig/<module>.py`, which then breaks `import geocal`; deleted by hand in the env.
progs-a (T6): real-run tests in tests/bintest for igc_project, igc_raycast_project, igc_to_rpc, rsm_project,
rsm_tiepoint, rsm_improve, tp_show, tpcol_to_table, tiepoint_to_error (ported to Python 3), shelve_show,
shelve_job_run, job_database_check_and_run, surface_image_project, pan_to_ms_igc, height_to_color, gdal_to_erdas,
nitfinfo, convert_reflectance; helper tests/fixtures/run_bin_program.py (runs programs from the source tree, puts
wrappers for every program first on PATH). Fixed surface_image_project (--cover-image with --scale), pan_to_ms_igc
(final index), height_to_color (np.int), convert_reflectance (RuntimeException).
progs-b (T6): tests for ocean tile programs, doughnut_diff, create_kernel_json, boost_spice_kernel_list, gtproj2,
rpcorrsmfwd, mars_import_vicar, mars_nest (long), dem_generate, msp_check; output checks added to shelve_dem,
shelve_image, write_image; undefined_names_test.py (ruff F821 on programs). Fixed gtproj2 (IbisColumn.data, z index
0), rpcorrsmfwd (RSM), abachd and airmspi_dem imports. Conditional, unverified here (rifle): mars_generate_rsm,
pomm_generate_model, airmspi_dem, msp_check MSP cases. shelve_airmspi_igc xfail (AirMspiIgc pickle). abachd has no
run test (needs WorldView NITF with IMD, SRTM, AFIDS accck). Not fixed: tests/unit/isis_to_igc_test.py:159 Path +
str (unreachable behind `if True:`).
After the gtproj2 fix, warp_image_test::test_warp_image_polyfit passes; test_warp_image (grid warp, nah/nav) runs
but its output doesn't match the input (correlation ~0, no shift) -- new bug, strict xfail.
cpp-data: synthetic SRTM (unit_test_data/srtm_synthetic, 284 KB) and Landsat 7 (landsat7_synthetic, 272 KB) tile
sets with generators (partial tiles: the multifile classes only use the name and the ULC); tests for SrtmDem,
SrtmDemData, SrtmLwmData, Landsat7Global, Landsat7Panchromatic, Srtm90mDem vs GdalDem, WorldView2CloudMask,
ImagePointDisplay; their serialization table entries now run. Fixed WorldView2CloudMask serialization (helper and
MagnifyReplicate registered), ImagePointDisplay sample 0. Not fixed: ImagePointDisplay::initialize never called
(color table never set; expected failure color_table); SrtmDem load needs ELEV_ROOT (default constructor reads it);
WorldView2CloudMask::calc Lstart >= number_line()-1 possibly off by one (untested).
Suites: C++ 32 expected failures, all pass; Python 2130 passed, 358 skipped, 21 xfailed, 5m09s at -n 10 (loaded).

## .db shelve removal (2026-11-09, merged)
Tests converted to .xml/.bin (no-db). Then geocal's own code (no-db2): parallel_process_image/shelve_job_run/
write_image use a job directory of job_N.pkl pickles (SHELVE_JOB_DIR; old SHELVE_DATABASE_FILE accepted; write_image
torque array off by one fixed, `-t 0-(N-1)`); surface_image_project writes a GenericObjectMap read by tp_show (lists
still accepted); airmspi_dem, abachd, pair_ortho*.pdf use .xml/.bin (coordinator removed the procs' `rm -rf &dbdir`).
Python suite with -W error::FutureWarning: 2136 passed, 358 skipped, 21 xfailed. Not fixed: abachd import_image_ms
uses `i` after its loop.
