# Sourced by the scripts here. Where things are, each from the environment
# or a default beside the source tree (the frenchpeas and rifle layout).
BH_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BH_REPO=$(cd "$BH_DIR/../.." && pwd)
# The directory that holds build-pixi, build-asan and so on.
: "${GEOCAL_BUILD_ROOT:=$(cd "$BH_REPO/.." && pwd)/geocal-build}"
# Scratch files and results go here, never into the source tree.
: "${BH_WORK:=$GEOCAL_BUILD_ROOT/bug_hunt}"
# geocal 1.28 (SWIG): its pixi env, its install and its python source.
: "${GEOCAL_128_ENV:=$(cd "$BH_REPO/.." && pwd)/geocal-build-1.28/build-pixi}"
: "${GEOCAL_128_INSTALL:=$(cd "$BH_REPO/.." && pwd)/geocal-build-1.28/build-spice-debug/install}"
: "${GEOCAL_128_SRC:=$(cd "$BH_REPO/.." && pwd)/geocal-1.28}"
export BH_DIR BH_REPO BH_WORK GEOCAL_BUILD_ROOT
mkdir -p "$BH_WORK/work"
# A clean environment, so this shell's pixi env doesn't leak into another one.
BH_CLEAN="env -i HOME=$HOME USER=$USER TERM=dumb PATH=$HOME/.pixi/bin:/usr/bin:/bin BH_DIR=$BH_DIR BH_REPO=$BH_REPO BH_WORK=$BH_WORK GEOCAL_BUILD_ROOT=$GEOCAL_BUILD_ROOT"
# The caller's other BH_ settings (BH_JOBS, BH_ORACLE, BH_TIMEOUT...) go
# through, so "BH_X=1 py128.sh ..." works. Not a value with a blank in it:
# give that inside the clean environment ("py.sh env BH_X='a b' ...").
for v in $(compgen -v BH_); do
    case "$v" in BH_DIR | BH_REPO | BH_WORK | BH_CLEAN | BH_PAM | BH_CD) continue ;; esac
    case "${!v}" in *[[:space:]]* | "") continue ;; esac
    BH_CLEAN="$BH_CLEAN $v=${!v}"
done
