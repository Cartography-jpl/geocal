import os

import pytest
from conftest import long_test

from geocal import ImageCoordinate, Planetocentric, isis_to_igc, pds_to_isis


# Needs ISIS and Mars data. The original had a hard coded path to a ctx.cub
# file used while developing, so this needs to be cleaned up before it can run.
@pytest.mark.skipif(
    not os.path.exists("/home/smyth/Local/geocal-repo/python/ctx.cub"),
    reason="needs the hard coded development ISIS cube /home/smyth/Local/geocal-repo/python/ctx.cub",
)
@long_test
def test_ctx_isis_igc(mars_test_data, isolated_dir):
    if True:
        # While developing, skip import by using hard coded path
        fname = "/home/smyth/Local/geocal-repo/python/ctx.cub"
    else:
        pds_to_isis(str(mars_test_data / "P16_007388_2049_XI_24N020W.IMG"), "ctx.cub")
        fname = "ctx.cub"
    igc = isis_to_igc(fname, spice_igc=True)
    ic = ImageCoordinate(300, 10)
    gc = igc.ground_coordinate(ic)
    print(Planetocentric(gc))
    icres = igc.image_coordinate(gc)
    print(icres)
    assert abs(icres.line - ic.line) < 0.1
    assert abs(icres.sample - ic.sample) < 0.1
