#!/bin/bash
# Test the geocal wheel in a bare container (Phase 9 step 7 of
# claude_notes/cpp_modernization_and_library_plan.md):
#
#   script/wheel_container_test.sh WHEEL [IMAGE]
#
# Installs WHEEL with pip (so its dependencies come from PyPI) in a fresh
# venv in IMAGE (default quay.io/pypa/manylinux_2_28_x86_64: AlmaLinux 8,
# glibc 2.28, the oldest system the wheel is for; no conda, no compiler),
# imports matplotlib, scipy, h5py and numpy before geocal (their C++
# extensions load the system libstdc++) and round trips an archive, then runs
# geocal's python tests from this source tree (mounted read only). Tests that need what the wheel
# doesn't have (osgeo, pynitf, MSP, ISIS, AFIDS programs, JPL data) skip.
#
# SPICEDATA and AFIDS_VDEV_DATA, if set, are mounted at the same paths
# (the conda package's geocal.ker names its kernels by absolute path), as a
# user of the wheel would set them. WHEEL_TEST_PYTHON=cp314 tests a
# cp313-abi3 wheel with python 3.14 instead of 3.13. Uses podman, or docker
# if there is no podman. Exits non-zero if the install, the import or any test
# fails.
set -euo pipefail
if [ $# -lt 1 ]; then
  echo "usage: $0 WHEEL [IMAGE]" >&2
  exit 2
fi
WHEEL=$(realpath "$1")
IMAGE=${2:-quay.io/pypa/manylinux_2_28_x86_64}
SRCDIR=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(command -v podman || command -v docker || true)
if [ -z "$RUN" ]; then
  echo "Need podman or docker" >&2
  exit 2
fi
# The python to test with: the wheel's (cp314, or cp313 for a cp313-abi3
# wheel), or WHEEL_TEST_PYTHON (e.g. cp314, to test an abi3 wheel with a newer
# python than the oldest it supports).
PYTAG=${WHEEL_TEST_PYTHON:-$(basename "$WHEEL" | cut -d- -f3)}
MOUNTS=(-v "$WHEEL:/wheel/$(basename "$WHEEL"):ro" -v "$SRCDIR:/src:ro")
ENVS=()
for v in SPICEDATA AFIDS_VDEV_DATA; do
  if [ -n "${!v:-}" ] && [ -d "${!v}" ]; then
    MOUNTS+=(-v "${!v}:${!v}:ro")
    ENVS+=(-e "$v=${!v}")
  fi
done
"$RUN" run --rm "${MOUNTS[@]}" "${ENVS[@]}" "$IMAGE" bash -euc "
PY=\$(ls -d /opt/python/$PYTAG-$PYTAG/bin/python 2> /dev/null || command -v python3)
\$PY -m venv /tmp/v
. /tmp/v/bin/activate
pip install -q --disable-pip-version-check /wheel/*.whl pytest pytest-xdist hypothesis
# Other packages' C++ extensions first (they load the system libstdc++):
# geocal's renamed one must not share anything with it.
python -c 'import matplotlib, scipy.special, h5py, numpy, geocal, geocal_cxx, os; print(\"geocal_cxx from\", geocal_cxx.__file__); print(\"GDAL_DATA\", os.environ[\"GDAL_DATA\"]); s = geocal_cxx.serialize_write_string(geocal.TiePoint(2)); geocal_cxx.serialize_read_generic_string(s); print(\"archive round trip ok\")'
mkdir -p /tmp/work && cd /tmp/work
pytest -p no:cacheprovider -p no:randomly --basetemp=/tmp/pt -q -n 8 --tb=line -r fE /src/python/tests
"
