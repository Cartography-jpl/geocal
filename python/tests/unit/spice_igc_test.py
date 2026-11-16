from conftest import long_test, manual

from geocal import ImageCoordinate, Planetocentric, isis_to_igc


# Needs ISIS and Mars data, see the isis_cube fixture.
@manual
@long_test
def test_ctx_isis_igc(isis_cube):
    fname = isis_cube("ctx.cub")
    igc = isis_to_igc(fname, spice_igc=True)
    ic = ImageCoordinate(300, 10)
    gc = igc.ground_coordinate(ic)
    print(Planetocentric(gc))
    icres = igc.image_coordinate(gc)
    print(icres)
    assert abs(icres.line - ic.line) < 0.1
    assert abs(icres.sample - ic.sample) < 0.1
