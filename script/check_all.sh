#!/bin/bash
# Run the whole check list over one or more configured build directories:
#
#   script/check_all.sh [-j N] [--clean] [--cxx-only] [--update-baseline] [--wheel] DIR[@MANIFEST] ...
# (-j defaults to the number of processors, nproc.)
#
# For each DIR: build ("make all"), "make check" ("make geocal-check" with
# --cxx-only, which builds and runs only the C++ library and its tests, for
# the --without-boost-serialization build), and "make golden-check" and
# "make ecostress-archive-check" once the build has those targets. Then, once, in the first DIR: "make
# format-check", the engine and binding name checks, the binding sweeps and "make lint" (make lint reads the compile commands of a
# gcc build, so put a gcc build first). Prints a summary table and exits
# non-zero if anything failed. Logs are in each DIR, check_all_<step>.log.
#
# Lint and warnings in geocal's own code (lib/, cxx_python_rules/lib/) are zero
# tolerance (geocal is clean for every warning flag and lint check since
# Phase 2 of claude_notes/cpp_modernization_and_library_plan.md). Warnings
# in code geocal doesn't write (Boost.Geometry under gcc 14; the nanobind
# bindings are in lib/, so zero tolerance) are compared with a baseline in
# script/check_all_baseline/<DIR basename>_warnings.txt (see
# script/compare_findings.py), and only new ones fail. --update-baseline
# writes the baselines from this run instead. The warning check only sees
# what is compiled in this run: use --clean ("make clean" first) for a full
# check, and always when updating the baseline.
#
# DIR@MANIFEST runs make in DIR through "pixi run --manifest-path MANIFEST"
# (for build directories that each have their own pixi environment, e.g.
# ../geocal-build/build-gcc14@../geocal-build/build-gcc14); a plain DIR
# runs make in the current environment.
#
# --wheel (optional, needs podman or docker and network): in each DIR, also
# "make wheel" and script/wheel_container_test.sh on the result (Phase 9; use
# it with the --without-carto build, build-nocarto).
#
# build-gcc14 is the minimums build (gcc 14, Boost 1.84, python 3.13) and
# build-newest the canary (env/newest, unlocked): a failure in the canary is
# a finding to look at and record, not a broken tree. Update its environment
# (make -C env update-env ENV_NAME=newest) before each run.
set -u
jobs=$(nproc 2>/dev/null || echo 12)
clean=no
cxx_only=no
update=no
wheel=no
while [ $# -gt 0 ]; do
  case "$1" in
    -j) jobs=$2; shift 2 ;;
    --clean) clean=yes; shift ;;
    --cxx-only) cxx_only=yes; shift ;;
    --update-baseline) update=yes; shift ;;
    --wheel) wheel=yes; shift ;;
    -*) echo "unknown option $1" >&2; exit 2 ;;
    *) break ;;
  esac
done
if [ $# -eq 0 ]; then
  sed -n '2,32p' "$0" | sed 's/^# \{0,1\}//'
  exit 2
fi

srcdir=$(cd "$(dirname "$0")/.." && pwd)
basedir=$srcdir/script/check_all_baseline
compare="python3 $srcdir/script/compare_findings.py"
mkdir -p "$basedir"
status=0
summary=()

# run_make DIR MANIFEST LOG make-args...
run_make() {
  local dir=$1 manifest=$2 log=$3
  shift 3
  if [ -n "$manifest" ]; then
    (cd "$dir" && pixi run --manifest-path "$manifest" make "$@") > "$log" 2>&1
  else
    (cd "$dir" && make "$@") > "$log" 2>&1
  fi
}

add_summary() {
  summary+=("$(printf '%-28s %-14s %s' "$1" "$2" "$3")")
}

# check_findings NAME STEP BASELINE LOG...: compare with (or write) a baseline.
check_findings() {
  local name=$1 step=$2 base=$3
  shift 3
  local out
  if [ "$update" = yes ]; then
    $compare extract "$@" > "$base"
    add_summary "$name" "$step" "baseline written ($(awk -F'\t' '{s+=$1} END {print s+0}' "$base") findings)"
  elif [ ! -f "$base" ]; then
    add_summary "$name" "$step" "FAILED: no baseline $base (use --update-baseline)"
    status=1
  elif out=$($compare compare "$base" "$@"); then
    add_summary "$name" "$step" "ok ($(echo "$out" | tail -1))"
  else
    echo "$out" > "${1%/*}/check_all_${step}_new.txt"
    add_summary "$name" "$step" "FAILED: $(echo "$out" | tail -1) (see ${1%/*}/check_all_${step}_new.txt)"
    status=1
  fi
}

first=
for arg in "$@"; do
  dir=${arg%%@*}
  manifest=
  [ "$dir" != "$arg" ] && manifest=$(realpath "${arg#*@}")
  dir=$(realpath "$dir")
  name=$(basename "$dir")
  [ -z "$first" ] && first="$dir@$manifest"
  if [ "$clean" = yes ]; then
    run_make "$dir" "$manifest" "$dir/check_all_clean.log" clean
  fi
  if [ "$cxx_only" = yes ]; then
    build_target="libgeocal.la"
    check_target="geocal-check"
  else
    build_target="all"
    check_target="check"
  fi
  logs=()
  for step in build check; do
    log=$dir/check_all_$step.log
    if [ $step = build ]; then
      run_make "$dir" "$manifest" "$log" -j "$jobs" $build_target
    else
      run_make "$dir" "$manifest" "$log" -j "$jobs" $check_target
    fi
    if [ $? -ne 0 ]; then
      add_summary "$name" "$step" "FAILED (see $log)"
      status=1
    else
      add_summary "$name" "$step" "ok"
    fi
    logs+=("$log")
  done
  check_findings "$name" warnings "$basedir/${name}_warnings.txt" "${logs[@]}"
  if (cd "$dir" && make -n golden-check > /dev/null 2>&1); then
    log=$dir/check_all_golden.log
    if run_make "$dir" "$manifest" "$log" golden-check; then
      add_summary "$name" golden "ok"
    else
      add_summary "$name" golden "FAILED (see $log)"
      status=1
    fi
  fi
  # The real ECOSTRESS archives. The summary has the counts, since a
  # build without the ECOSTRESS source skips most of them.
  if (cd "$dir" && make -n ecostress-archive-check > /dev/null 2>&1); then
    log=$dir/check_all_ecostress_archive.log
    if run_make "$dir" "$manifest" "$log" ecostress-archive-check; then
      # The counts, or the program's last line if it had none to give
      # (a build without serialization).
      counts=$(grep ' ok, .* skipped$' "$log" | tail -1)
      add_summary "$name" ecostress-archive "${counts:-$(tail -1 "$log")}"
    else
      add_summary "$name" ecostress-archive "FAILED (see $log)"
      status=1
    fi
  fi
  # The wheel, and its test in a bare container (run in the build's
  # environment, so SPICEDATA and AFIDS_VDEV_DATA are passed on).
  if [ "$wheel" = yes ]; then
    log=$dir/check_all_wheel.log
    if run_make "$dir" "$manifest" "$log" wheel; then
      whl=$(ls "$dir"/wheel/*.whl | head -1)
      # An abi3 wheel is tested with the oldest python it supports (its tag)
      # and with the build's own python.
      pytags=("")
      if [[ $whl == *-abi3-* ]]; then
        if [ -n "$manifest" ]; then
          own=$(cd "$dir" && pixi run --manifest-path "$manifest" python -c 'import sys; print(f"cp{sys.version_info.major}{sys.version_info.minor}")' 2> /dev/null | tail -1)
        else
          own=$(python3 -c 'import sys; print(f"cp{sys.version_info.major}{sys.version_info.minor}")')
        fi
        pytags+=("$own")
      fi
      ok=yes
      res=""
      for pytag in "${pytags[@]}"; do
        if [ -n "$manifest" ]; then
          (cd "$dir" && WHEEL_TEST_PYTHON=$pytag pixi run --manifest-path "$manifest" "$srcdir/script/wheel_container_test.sh" "$whl") >> "$log" 2>&1 || ok=no
        else
          WHEEL_TEST_PYTHON=$pytag "$srcdir/script/wheel_container_test.sh" "$whl" >> "$log" 2>&1 || ok=no
        fi
        res="$res${pytag:-wheel tag}: $(grep -E ' passed' "$log" | tail -1 | sed 's/=//g; s/^ *//; s/,.*//'); "
      done
      if [ "$ok" = yes ]; then
        add_summary "$name" wheel "ok ($res)"
      else
        add_summary "$name" wheel "FAILED (see $log)"
        status=1
      fi
    else
      add_summary "$name" wheel "FAILED: make wheel (see $log)"
      status=1
    fi
  fi
done

dir=${first%%@*}
manifest=${first#*@}
name=$(basename "$dir")
log=$dir/check_all_format.log
if run_make "$dir" "$manifest" "$log" format-check; then
  add_summary "$name" format "ok"
else
  add_summary "$name" format "FAILED (see $log)"
  status=1
fi
# Class code reaches Boost.Serialization only through the GEOCAL_ macros
# (plan Phase 1 item 11); script/check_engine_names.py has the allow-list.
log=$dir/check_all_engine_names.log
if python3 "$srcdir/script/check_engine_names.py" --root "$srcdir" > "$log" 2>&1; then
  add_summary "$name" engine-names "ok"
else
  add_summary "$name" engine-names "FAILED (see $log)"
  status=1
fi
# No name bound twice in one class of the bindings: nanobind lets a later
# binding replace an earlier one without an error (Phase 10 findings 21 and
# 24, a method replaced by a property).
log=$dir/check_all_binding_names.log
if python3 "$srcdir/cxx_python_rules/nanobind/check_binding_names.py" \
     $(find "$srcdir/lib" "$srcdir/cxx_python_rules/nanobind" \
         \( -name '*_nb.cc' -o -name '*_nb.h' -o -name 'cxx_python_rules_nb.cc' \) \
         | sort) > "$log" 2>&1; then
  add_summary "$name" binding-names "ok"
else
  add_summary "$name" binding-names "FAILED (see $log)"
  status=1
fi
# The binding sweeps (fix plan 2 §9): const& getters of a bound class that
# python would get as a view, and functions with output arguments python
# can't see (Phase 10 findings 112 to 114). Accepted lines are in
# script/check_binding_sweeps_accepted.txt.
log=$dir/check_all_binding_sweeps.log
if python3 "$srcdir/script/check_binding_sweeps.py" --root "$srcdir" > "$log" 2>&1; then
  add_summary "$name" binding-sweeps "ok ($(tail -1 "$log"))"
else
  add_summary "$name" binding-sweeps "FAILED (see $log)"
  status=1
fi
# make lint fails on any finding. A lint run that finds nothing to check is
# a failure too.
log=$dir/check_all_lint.log
if run_make "$dir" "$manifest" "$log" -k lint &&
   ! grep -q "no source files found" "$log"; then
  add_summary "$name" lint "ok"
else
  add_summary "$name" lint "FAILED (see $log)"
  status=1
fi

echo
printf '%-28s %-14s %s\n' "build directory" "step" "result"
printf '%s\n' "${summary[@]}"
exit $status
