#!/bin/bash
# Step F7.2: run fuzz_target on some targets, each for a fixed time.
#
#   timeout T ./py.sh bash $PWD/fuzz_run.sh SECONDS TARGET...
#
# SECONDS is the time per target. The targets run BH_JOBS (3) at a time,
# each with two fuzzing processes (libFuzzer's fork mode, which goes on
# after a crash, a hang or running out of memory and keeps the input).
# Starting inputs: $BH_WORK/fuzz/corpus/TARGET (fuzz_seeds.py); what the
# fuzzer adds goes there too. The inputs that failed are kept in
# $BH_WORK/fuzz/out/TARGET/ (crash-*, timeout-*, oom-*, leak-*), the log is
# $BH_WORK/fuzz/out/TARGET.log. To see one again:
#
#   FUZZ_TARGET=tre_id ./py.sh $BH_WORK/fuzz/build/fuzz_target FILE
secs=$1
shift
f=$BH_WORK/fuzz
one() {
    t=$1
    mkdir -p "$f/out/$t" "$f/corpus/$t" "$f/run/$t"
    cd "$f/run/$t" || exit 1
    max=4096
    case $t in xml | bin) max=40000 ;; tre_grid) max=100000 ;; tre_rp | tre_ms | des_*) max=20000 ;; esac
    FUZZ_TARGET=$t UBSAN_OPTIONS=print_stacktrace=1 \
        "$f/build/fuzz_target" -fork=2 -ignore_crashes=1 -ignore_timeouts=1 -ignore_ooms=1 \
        -max_total_time="$secs" -timeout=20 -rss_limit_mb=3000 -max_len=$max \
        -artifact_prefix="$f/out/$t/" "$f/corpus/$t" > "$f/out/$t.log" 2>&1
    echo "$t: exit $?, $(find "$f/out/$t" -type f | wc -l) failing inputs"
}
export -f one
export f secs
printf '%s\n' "$@" | xargs -P "${BH_JOBS:-3}" -I{} bash -c 'one {}'
