#!/bin/bash
# Build the C++ tests in a ThreadSanitizer build directory (configured with
# --enable-sanitizers=thread) and run the test suites that use threads:
#
#   script/tsan_check.sh [-j N] DIR[@MANIFEST] [SUITE ...]
#
# With no SUITE, runs the list below. Add each new threaded ("hammer") test
# suite to it (Phase 8, claude_notes/phase8_threading_plan.md). TSan stops
# at the first report (halt_on_error) and the suite fails; accepted reports
# in third-party libraries go in script/tsan.supp. DIR@MANIFEST runs make
# and the tests through "pixi run --manifest-path MANIFEST", as in
# check_all.sh. Logs are DIR/tsan_<suite>.log. Exits non-zero if a suite
# fails.
set -u
SUITES="air_mspi_orbit camera_radial_distortion combine_orbit dem_map_info generic_object geocal_fft glas_gfm_camera geocal_thread_pool igc_collection_orbit_data igc_collection_rolling_shutter igc_map_projected_synthetic ipi ipi_image_ground_connection map_info misc_array_function mspi_gimbal ogr_coordinate orbit orbit_list_cache orbit_offset_correction iterative_morphological_dilation per_thread per_thread_copy shared_tile_cache gdal_thread phase_correlation_matcher refraction_msp resampler ray_caster_resampler rsm_id spice_helper thread_safety_marking tie_point datum_geoid96 vicar cart_lab_multifile raster_multifile igc_image_to_image_match lsm_matcher ccorr_matcher tle_orbit weak_ptr_serialize_support"
SRCDIR=$(cd "$(dirname "$0")/.." && pwd)
JOBS=$(nproc)
if [ "${1:-}" = "-j" ]; then
  JOBS=$2
  shift 2
fi
if [ $# -lt 1 ]; then
  echo "usage: $0 [-j N] DIR[@MANIFEST] [SUITE ...]" >&2
  exit 2
fi
DIR=${1%%@*}
RUN=()
if [ "$1" != "$DIR" ]; then
  RUN=(pixi run --manifest-path "${1#*@}")
fi
shift
if [ $# -gt 0 ]; then
  SUITES="$*"
fi
cd "$DIR" || exit 2
if ! grep -q -- "-fsanitize=thread" Makefile; then
  echo "$DIR isn't a ThreadSanitizer build (configure --enable-sanitizers=thread)" >&2
  exit 2
fi
if ! "${RUN[@]}" make -j "$JOBS" geocal_test_all > tsan_build.log 2>&1; then
  echo "build failed, see $DIR/tsan_build.log"
  exit 1
fi
export TSAN_OPTIONS="halt_on_error=1:second_deadlock_stack=1:suppressions=$SRCDIR/script/tsan.supp"
status=0
for s in $SUITES; do
  if "${RUN[@]}" ./geocal_test_all --run_test="$s" > "tsan_$s.log" 2>&1; then
    printf "%-35s ok\n" "$s"
  else
    printf "%-35s FAILED (see %s)\n" "$s" "$DIR/tsan_$s.log"
    status=1
  fi
done
exit $status
