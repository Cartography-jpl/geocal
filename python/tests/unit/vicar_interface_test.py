from fixtures.require_check import require_vicar, require_vicarb

from geocal import (
    ImageCoordinate,
    SimpleDem,
    VicarRasterImage,
    distance,
    vicar_to_numpy,
)


@require_vicarb
@require_vicar
def test_vicar_to_numpy(isolated_dir):
    """Test vicar_to_numpy."""
    out = vicar_to_numpy("gen out NL=15 NS=15 IVAL=90")
    assert out[1, 2] == 93


@require_vicar
def test_vicar_file_save_xml(isolated_dir, rsm, igc_gfm):
    """VicarFile.rsm_save_xml and igc_glas_gfm_save_xml (python methods,
    binding_extension.py) write the object as XML beside the file. They
    called _v_rsm and _v_igc_glas_gfm, which the nanobind bindings didn't
    have until step 8 of Phase 6."""
    out = VicarRasterImage("t.img", "BYTE", 4, 4)
    out.vicar_file.rsm_save_xml(rsm)
    out.vicar_file.igc_glas_gfm_save_xml(igc_gfm)
    out.close()
    r = VicarRasterImage("t.img")
    assert r.has_igc_glas_gfm
    ic = ImageCoordinate(1024, 1024)
    gc2 = igc_gfm.ground_coordinate(ic)
    ic2 = r.igc_glas_gfm.image_coordinate(gc2)
    assert abs(ic2.line - ic.line) < 1e-2
    ic = ImageCoordinate(10, 20)
    gc = rsm.ground_coordinate(ic, SimpleDem())
    assert distance(r.vicar_file.rsm.ground_coordinate(ic, SimpleDem()), gc) < 1e-3
