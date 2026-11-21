# The findings of Phase 10 fixed in fix batch 2 (claude_notes/bug_hunt_findings.md,
# findings 21 to 23; 24 and 25 have their tests in camera_director_test.py and the
# C++ geocal_time/geocal_exception tests). The finder's programs are in
# script/bug_hunt/findings/.
import numpy as np
import pytest
from fixtures.require_check import require_vicar

from geocal import (
    IbisFile,
    MaterialDetect,
    MemoryRasterImage,
    RasterImageMultiBandVariable,
    RsmGrid,
    VicarLiteFile,
)

# --- 21: MaterialDetect.material_raster_image(Class_id) couldn't be called ---


@require_vicar
def test_material_raster_image_for_class(isolated_dir):
    def mk():
        m = MemoryRasterImage(20, 30)
        m.write(0, 0, np.arange(600, dtype=np.int32).reshape(20, 30))
        return m

    # Two classes, ids 6 and 5 (the file's order isn't the class id order),
    # with different means so their distance images differ. Columns: the two
    # bands of the ratio (1 based), class id, mean, sigma.
    ib = IbisFile("md.ibis", 4, ["FULL", "FULL"] + ["DOUB"] * 8)
    for i, (cid, mean) in enumerate([(6, 10.0), (6, 10.0), (5, 50.0), (5, 50.0)]):
        ib[i, 0] = 1
        ib[i, 1] = 2
        ib[i, 2] = cid
        ib[i, 3] = mean
        ib[i, 4] = 1.0
    ib.close()
    md = MaterialDetect(
        mk(),
        mk(),
        RasterImageMultiBandVariable([mk(), mk()]),
        np.array([1.0, 1.0]),
        np.array([1.0, 1.0]),
        np.array([2, 1], dtype=np.int32),
        "md.ibis",
        1.0,
    )
    # The property, all the classes as bands ordered by class id, stays
    mrimg = md.material_raster_image
    assert mrimg.number_band == 2
    for band, cid in [(0, 5), (1, 6)]:
        want = mrimg.raster_image(band).read(0, 0, 20, 30)
        r = md.material_raster_image_for_class(cid)
        assert (r.number_line, r.number_sample) == (20, 30)
        assert (r.read(0, 0, 20, 30) == want).all()
    assert not (
        md.material_raster_image_for_class(5).read(0, 0, 20, 30)
        == md.material_raster_image_for_class(6).read(0, 0, 20, 30)
    ).all()


def test_no_attribute_hides_a_base_attribute_of_another_kind():
    """The across-class form of finding 21: a property in a derived class
    hiding a base's method, or the reverse (also what a python
    *_extension.py assignment could do). check_binding_names.py, a regex over
    one class's binding source, can't see it (from the finder's review)."""
    import inspect

    import geocal_cxx._bindings as b

    def kind(v):
        if isinstance(v, property) or type(v).__name__ == "nb_static_property":
            return "property"
        return "method" if callable(v) else "data"

    hidden = []
    for cname, cls in vars(b).items():
        if not inspect.isclass(cls):
            continue
        for name, v in vars(cls).items():
            if name.startswith("__"):
                continue
            for base in cls.__mro__[1:]:
                if name in vars(base):
                    if kind(vars(base)[name]) != kind(v):
                        hidden.append(f"{cname}.{name} hides {base.__name__}.{name}")
                    break
    assert hidden == []


# --- 22: VicarLiteFile of a missing file didn't name it ---


def test_vicar_lite_file_missing_file(isolated_dir):
    with pytest.raises(RuntimeError) as e:
        VicarLiteFile("no_such_file.img")
    msg = str(e.value)
    assert "Trouble opening file no_such_file.img for reading" in msg
    assert "basic_ios" not in msg
    # A library exception (finding 12's cpp_exception)
    assert hasattr(e.value, "cpp_exception")


# --- 23: a negative number of x or y points in an RSM grid TRE ---


@pytest.mark.parametrize("bad", ["-01", "-99"])
@pytest.mark.parametrize("which", ["x", "y"])
def test_rsm_grid_tre_negative_size(rsm_grid, bad, which):
    s = rsm_grid.tre_string()
    # The base's 120 characters, then 49 to the number of z planes (3
    # characters), 6 numbers of 21, 2 of 9, 2 of 2, 2 of 1, and 8 per z
    # plane after the first: then the number of x and y points (3 each).
    nz = int(s[169:172])
    at = 322 + 8 * (nz - 1) + (0 if which == "x" else 3)
    assert int(s[at : at + 3]) > 0
    with pytest.raises(RuntimeError) as e:
        RsmGrid.read_tre_string(s[:at] + bad + s[at + 3 :])
    assert "bad_alloc" not in str(e.value)
    # The undamaged string still reads
    assert RsmGrid.read_tre_string(s).number_z == nz
