#!/bin/bash
# Local CI: test a commit (or the staged changes) from a clean checkout, in
# several configurations, and print a pass/fail table. Run by hand when a run
# is wanted (claude_notes/cpp_modernization_and_library_plan.md, Phase 0 step 4, and
# the skeleton's claude_notes/local_ci.md have the reasons).
#
#   script/ci_local.sh [options] [config ...]
#
# Options:
#   --ref REF       the commit to test (default HEAD)
#   --staged        test the staged changes (git write-tree on top of HEAD)
#                   instead of a commit; untracked and unstaged changes are
#                   not included, which is the point: this is what would be
#                   committed
#   -j N            run N configurations at once (default 4)
#   --fresh-env     remove the cached pixi environments first
#   --no-update     don't run "pixi update" for environments without a lock
#   --status        post the result to GitHub as a commit status (context
#                   rifle-local); only works for commits that were pushed
#   --keep N        keep the N newest run directories (default 5)
#   --list          list the configurations and exit
#
# With no config names, every configuration except "distcheck" runs. A run:
#   1. git archive of the commit into $CI_HOME/runs/<date>-<sha>/src, with a
#      new git repository around it (so "git ls-files" works). Only tracked
#      files are there: a file missing from git or from a .am file is found.
#   2. one pixi environment per env/<name> (cached in $CI_HOME/envs and reused
#      while its pixi.toml and pixi.lock are unchanged).
#   3. each configuration in its own build directory, logs in <config>.log.
#   4. a table; exit status 0 only if every blocking configuration passed.
#      Configurations marked "canary" are reported but don't change the exit
#      status (a failure there is a finding: compiler or library news).
#
# The repository-specific parts (names, environments, commands) are in the
# "Configuration" section below; the rest is the same as cxx-python-skeleton's
# script/ci_local.sh, except that the env manifests get the local afids conda
# channel filled in (as env/Makefile does).
#
# Environment variables:
#   CI_HOME               where runs and environments go
#   AFIDS_CONDA_CHANNEL   the local afids conda channel (default
#                         ../afids-conda-package/afids-conda-channel next to
#                         this repository, as env/Makefile)
#   CI_CONFIGURE_FLAGS    extra configure arguments for every build (e.g.
#                         --with-msp=... on rifle)
#   CI_PYTEST_EXTRAFLAGS  extra pytest arguments for installcheck. On
#                         frenchpeas the default skips the 12 picmtch5
#                         tests that fail there under installcheck (CLAUDE.md,
#                         frenchpeas).
# Data directories (/raid, MSP, ISIS, SPICEDATA) come in through the
# environment, as for a normal build.
set -u

#=======================================================================
# Configuration. Paths are rifle's; check them if they need to change.
#=======================================================================

REPO_NAME=geocal
GITHUB_REPO=Cartography/geocal
GITHUB_HOST=github.jpl.nasa.gov
# Run directories and cached environments. On /home, not /ldata (nearly full).
CI_HOME=${CI_HOME:-$HOME/ci-runs/$REPO_NAME}
# The repository to test: the one this script is in.
REPO=$(cd "$(dirname "$0")/.." && pwd)
AFIDS_CONDA_CHANNEL=${AFIDS_CONDA_CHANNEL:-$(cd "$REPO/.." && pwd)/afids-conda-package/afids-conda-channel}
CI_CONFIGURE_FLAGS=${CI_CONFIGURE_FLAGS:-}
if [ -z "${CI_PYTEST_EXTRAFLAGS+set}" ]; then
  CI_PYTEST_EXTRAFLAGS=
  [ "$(hostname)" = frenchpeas ] && CI_PYTEST_EXTRAFLAGS="--ignore-glob=*/bintest/picmtch5_test.py"
fi
export CI_CONFIGURE_FLAGS CI_PYTEST_EXTRAFLAGS

# Configurations in the order they are listed and started.
# Not here on purpose: the sanitizer (--enable-sanitizers) and clang builds
# are run by hand at the end of each phase and before a review pass.
ALL_CONFIGS="default style generated minimums newest no-serialization"
OPTIONAL_CONFIGS="distcheck"
CANARY_CONFIGS="newest"

# config -> pixi environment (a directory under env/)
config_env() {
  case $1 in
    minimums) echo gcc14 ;;
    newest) echo newest ;;
    *) echo linux ;;
  esac
}

# config -> one line of description, for --list
config_doc() {
  case $1 in
    default) echo "configure, make, check, golden-check, install, installcheck" ;;
    style) echo "format-check, serialization engine names, lint (new findings only), ruff format and check" ;;
    generated) echo "./bootstrap changes nothing (configure and Makefile.in are current)" ;;
    minimums) echo "gcc 14, Boost 1.84, python 3.13: build, check, golden-check" ;;
    newest) echo "canary: gcc 16, the newest packages the afids ones allow: build, check, golden-check" ;;
    no-serialization) echo "--without-boost-serialization: build and run the C++ tests (geocal-check)" ;;
    distcheck) echo "make distcheck (slow)" ;;
  esac
}

# config -> the commands, run with "bash -ec" inside the pixi environment in
# the configuration's build directory. $SRC is the source, $JOBS the make -j.
# golden-check runs once the build has it (Phase 0 step 5).
config_steps() {
  local golden='if make -n golden-check > /dev/null 2>&1; then make golden-check; fi'
  case $1 in
    default)
      cat <<END
\$SRC/configure --prefix=\$PWD/inst \$CI_CONFIGURE_FLAGS
make -j\$JOBS
make -j\$JOBS check
$golden
make install
make installcheck PYTEST_EXTRAFLAGS="\$CI_PYTEST_EXTRAFLAGS"
END
      ;;
    style)
      # make lint fails on any finding, and geocal has about 2,000 until
      # Phase 1; compare with the baseline instead (script/check_all.sh).
      cat <<'END'
$SRC/configure --prefix=$PWD/inst $CI_CONFIGURE_FLAGS
make -j$JOBS
make format-check
python $SRC/script/check_engine_names.py --root $SRC
make -k -j$JOBS lint > lint.log 2>&1 || true
python $SRC/script/compare_findings.py compare $SRC/script/check_all_baseline/lint.txt lint.log
ruff format --check $SRC/python
ruff check $SRC/python
END
      ;;
    generated)
      # Not a build: regenerate in a copy of the source and compare.
      cat <<'END'
cp -a $SRC regen
cd regen
./bootstrap > ../bootstrap.log 2>&1
git status --porcelain > ../regen_changes.txt
cat ../regen_changes.txt
test ! -s ../regen_changes.txt
END
      ;;
    minimums | newest)
      cat <<END
\$SRC/configure --prefix=\$PWD/inst \$CI_CONFIGURE_FLAGS
make -j\$JOBS
make -j\$JOBS check
$golden
END
      ;;
    no-serialization)
      # The C++ library and its tests only: plain make would compile the
      # committed SWIG wrappers too, which need serialization (Phase 0 step 6).
      cat <<'END'
$SRC/configure --prefix=$PWD/inst --without-boost-serialization --without-documentation $CI_CONFIGURE_FLAGS
make -j$JOBS geocal-check
END
      ;;
    distcheck)
      cat <<END
\$SRC/configure --prefix=\$PWD/inst \$CI_CONFIGURE_FLAGS
make -j\$JOBS distcheck
END
      ;;
  esac
}

#=======================================================================
# The rest is the same as the skeleton's (apart from the afids channel).
#=======================================================================

ref=HEAD
staged=
parallel=4
fresh_env=
do_update=1
post_status=
keep=5
configs=()

usage() { sed -n '2,/^set -u/p' "$0" | sed '$d' | sed 's/^# \{0,1\}//'; }

while [ $# -gt 0 ]; do
  case $1 in
    --ref) ref=$2; shift 2 ;;
    --staged) staged=1; shift ;;
    -j) parallel=$2; shift 2 ;;
    --fresh-env) fresh_env=1; shift ;;
    --no-update) do_update=; shift ;;
    --status) post_status=1; shift ;;
    --keep) keep=$2; shift 2 ;;
    --list)
      for c in $ALL_CONFIGS $OPTIONAL_CONFIGS; do
        printf '%-18s env/%-8s %s\n' "$c" "$(config_env "$c")" "$(config_doc "$c")"
      done
      exit 0 ;;
    -h | --help) usage; exit 0 ;;
    -*) echo "ci_local.sh: unknown option $1" >&2; usage >&2; exit 2 ;;
    *) configs+=("$1"); shift ;;
  esac
done
[ ${#configs[@]} -eq 0 ] && read -r -a configs <<< "$ALL_CONFIGS"
for c in "${configs[@]}"; do
  case " $ALL_CONFIGS $OPTIONAL_CONFIGS " in
    *" $c "*) ;;
    *) echo "ci_local.sh: unknown configuration $c (see --list)" >&2; exit 2 ;;
  esac
done

is_canary() { case " $CANARY_CONFIGS " in *" $1 "*) return 0 ;; esac; return 1; }

# --- the commit to test ------------------------------------------------
cd "$REPO" || exit 2
if [ -n "$staged" ]; then
  tree=$(git write-tree) || exit 2
  sha=$(git commit-tree "$tree" -p HEAD -m "ci_local: staged changes") || exit 2
  label="staged-$(git rev-parse --short HEAD)"
else
  sha=$(git rev-parse --verify "$ref^{commit}") || exit 2
  label=$(git rev-parse --short "$sha")
fi
stamp=$(date +%Y%m%d-%H%M%S)
run=$CI_HOME/runs/$stamp-$label
mkdir -p "$run" "$CI_HOME/envs" || exit 2
echo "ci_local: testing ${staged:+the staged changes on }$label in $run"

# --- 1. clean source ---------------------------------------------------
mkdir "$run/src"
git archive "$sha" | tar -x -C "$run/src" || exit 2
(
  cd "$run/src" && git init -q && git add -A &&
    git -c user.name=ci -c user.email=ci@localhost commit -q -m "ci snapshot of $sha"
) || exit 2

# Timestamps: git archive gives every file the commit time, so make can't tell
# which generated file is newer than its inputs and may run autoreconf. Make
# the generated files newer than everything else, in dependency order.
t0=$(date +%s)
find "$run/src" -path "$run/src/.git" -prune -o -exec touch -h -d "@$((t0 - 100))" {} +
touch -d "@$((t0 - 80))" "$run/src/aclocal.m4" 2> /dev/null
touch -d "@$((t0 - 70))" "$run/src/configure" 2> /dev/null
find "$run/src" -path "$run/src/.git" -prune -o \( -name Makefile.in -o -name '*.h.in' \) \
  -exec touch -d "@$((t0 - 60))" {} +

# --- 2. environments ---------------------------------------------------
# One directory per env/<name>: the manifest and lock of this commit, and
# the .pixi environment. Reinstalled when either file changed.
prepare_env() {
  local name=$1 dir=$CI_HOME/envs/$1 src=$run/src/env/$1
  [ -n "$fresh_env" ] && rm -rf "$dir"
  mkdir -p "$dir"
  local want have
  want=$(cat "$src/pixi.toml" "$src/pixi.lock" 2> /dev/null | sha256sum | cut -d' ' -f1)
  have=$(cat "$dir/.hash" 2> /dev/null)
  if [ "$want" != "$have" ]; then
    rm -rf "$dir/.pixi" "$dir/pixi.lock"
    sed "s|fake-afids-conda-channel|$AFIDS_CONDA_CHANNEL|g" "$src/pixi.toml" > "$dir/pixi.toml"
    [ -f "$src/pixi.lock" ] &&
      sed "s|fake-afids-conda-channel|$AFIDS_CONDA_CHANNEL|g" "$src/pixi.lock" > "$dir/pixi.lock"
    echo "$want" > "$dir/.hash"
  fi
  if [ ! -f "$dir/pixi.lock" ] && [ -n "$do_update" ]; then
    # No lock file: the canary, which is meant to move.
    pixi update --manifest-path "$dir/pixi.toml" > "$run/env-$name.log" 2>&1 || return 1
  fi
  pixi install --manifest-path "$dir/pixi.toml" >> "$run/env-$name.log" 2>&1
}

declare -A env_failed env_done
for c in "${configs[@]}"; do
  e=$(config_env "$c")
  if [ -z "${env_done[$e]:-}" ]; then
    env_done[$e]=1
    echo "ci_local: environment $e"
    prepare_env "$e" || env_failed[$e]=1
  fi
done

# --- 3. run the configurations -----------------------------------------
cpus=$(nproc)
jobs=$((cpus / parallel))
[ $jobs -lt 2 ] && jobs=2

run_config() {
  local c=$1 e dir start rc
  e=$(config_env "$c")
  dir=$run/$c
  mkdir -p "$dir"
  start=$(date +%s)
  if [ -n "${env_failed[$e]:-}" ]; then
    echo "environment $e failed, see $run/env-$e.log" > "$run/$c.log"
    rc=1
  else
    # Each configuration has its own copy of the source (they would
    # otherwise share generated files and python caches), and builds in
    # $dir/build.
    cp -a "$run/src" "$dir/src" && mkdir -p "$dir/build"
    config_steps "$c" > "$dir/steps.sh"
    (cd "$dir/build" && SRC=$dir/src JOBS=$jobs pixi run --manifest-path "$CI_HOME/envs/$e/pixi.toml" \
      bash -ec "$(cat ../steps.sh)") > "$run/$c.log" 2>&1
    rc=$?
  fi
  echo "$rc $(($(date +%s) - start))" > "$run/$c.result"
}

running=0
for c in "${configs[@]}"; do
  while [ $running -ge "$parallel" ]; do
    wait -n
    running=$((running - 1))
  done
  echo "ci_local: start $c"
  run_config "$c" &
  running=$((running + 1))
done
wait

# --- 4. the table ------------------------------------------------------
status=0
table=$(printf '%-20s %-10s %-8s %s\n' configuration result time log)
for c in "${configs[@]}"; do
  read -r rc secs < "$run/$c.result"
  if [ "$rc" = 0 ]; then
    res=ok
  elif is_canary "$c"; then
    res="FAILED (canary)"
  else
    res=FAILED
    status=1
  fi
  log=
  [ "$rc" != 0 ] && log="$run/$c.log"
  table+=$'\n'$(printf '%-20s %-10s %-8s %s' "$c" "$res" "${secs}s" "$log")
done
{
  echo
  echo "ci_local: $label${staged:+ (staged)}  $(date)"
  echo "$table"
} | tee "$run/summary.txt"
[ $status = 0 ] && echo "ci_local: all blocking configurations passed" || echo "ci_local: FAILED"

# --- 5. optional commit status, and cleanup of old runs ----------------
if [ -n "$post_status" ] && [ -z "$staged" ]; then
  state=success
  [ $status != 0 ] && state=failure
  GH_HOST=$GITHUB_HOST gh api "repos/$GITHUB_REPO/statuses/$sha" -f state=$state \
    -f context=rifle-local -f "description=ci_local.sh: ${configs[*]}" > /dev/null ||
    echo "ci_local: couldn't post the commit status (is $label pushed?)" >&2
fi
# shellcheck disable=SC2012
ls -1dt "$CI_HOME"/runs/* 2> /dev/null | tail -n +$((keep + 1)) | xargs -r rm -rf
exit $status
