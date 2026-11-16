import pytest
from fixtures.require_check import require_isis

from geocal import IsisIgc

# The tests marked manual need large ISIS cubes or PDS images that are only on
# a few machines (hard coded paths, /raid*, /bigdata). They are kept for when we
# pick up ISIS again, but don't run regularly. Use --run-manual to run them.


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_ctx_isis_igc(isis_cube):
    fname = isis_cube("ctx.cub")
    igc = IsisIgc(fname)
    print(igc)


@pytest.mark.manual
@pytest.mark.long_test
@require_isis
def test_hirise_isis_igc(isis_cube):
    fname = isis_cube("hirise.cub")
    igc = IsisIgc(fname)
    print(igc)
