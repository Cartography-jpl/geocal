# The findings of Phase 10 fixed in fix batch 2 (claude_notes/bug_hunt_findings.md,
# findings 21 to 23, and 26 to 28 in batch 2b; 24 and 25 have their tests in
# camera_director_test.py and the C++ geocal_time/geocal_exception tests). The
# finder's programs are in script/bug_hunt/findings/.
import io
import os
import re

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal
from geocal import (
    AttCsattb,
    IbisFile,
    KeplerOrbit,
    MaterialDetect,
    MemoryRasterImage,
    PosCsephb,
    RasterImageMultiBandVariable,
    RsmGrid,
    RsmMultiSection,
    Time,
    VicarLiteFile,
)

# --- 21: MaterialDetect.material_raster_image(Class_id) couldn't be called ---


def make_material_detect():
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
    return MaterialDetect(
        mk(),
        mk(),
        RasterImageMultiBandVariable([mk(), mk()]),
        np.array([1.0, 1.0]),
        np.array([1.0, 1.0]),
        np.array([2, 1], dtype=np.int32),
        "md.ibis",
        1.0,
    )


@require_vicar
def test_material_raster_image_for_class(isolated_dir):
    md = make_material_detect()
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
    # The name as given, then the path it resolved to (ArchivePath).
    assert "Trouble opening file no_such_file.img (resolved to " in msg
    assert "/no_such_file.img) for reading" in msg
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


# --- 26: negative counts in the other RSM TREs (and the orbit DES) ---


def assert_negative_count_error(read, s, at, width, name):
    bad = "-" + "0" * (width - 2) + "1"
    assert int(s[at : at + width]) >= 0
    with pytest.raises(RuntimeError) as e:
        read(s[:at] + bad + s[at + width :])
    assert f"Negative {name} in TRE: -1" in str(e.value)
    assert hasattr(e.value, "cpp_exception")


@pytest.mark.parametrize(
    "bad,name",
    [
        ("-01001-01", "number of rows of sections"),
        ("-01-01001", "number of rows of sections"),
        ("003-01-03", "number of columns of sections"),
    ],
)
def test_rsm_multi_section_tre_negative_count(rsm_ms_polynomial, bad, name):
    o = rsm_ms_polynomial
    s = o.tre_string()
    nr, nc = o.number_row_section, o.number_col_section
    field = f"{nr:03d}{nc:03d}{nr * nc:03d}"
    at = s.find(field)
    assert at > 0 and s.find(field, at + 1) < 0
    with pytest.raises(RuntimeError) as e:
        RsmMultiSection.read_tre_string(s[:at] + bad + s[at + 9 :])
    assert f"Negative {name} in TRE" in str(e.value)


@pytest.fixture
def rsm_id(rsm_rational_polynomial):
    return geocal.RsmId(rsm_rational_polynomial, geocal.GeodeticRadianConverter())


@pytest.mark.parametrize(
    "cls,at,width,name",
    [
        ("RsmDirectCovarianceA", 160, 2, "number of parameters"),
        ("RsmDirectCovarianceA", 162, 3, "number of images"),
        ("RsmDirectCovarianceA", 165, 5, "total number of parameters"),
        ("RsmAdjustableParameterA", 160, 2, "number of parameters"),
    ],
)
def test_rsm_a_tre_negative_count(igc_rpc, rsm_id, cls, at, width, name):
    c = getattr(geocal, cls)(igc_rpc, rsm_id, "triang-id")
    c.activate_image_correction()
    assert_negative_count_error(
        getattr(geocal, cls).read_tre_string, c.tre_string(), at, width, name
    )


@pytest.mark.parametrize("cls,rec", [(PosCsephb, 36), (AttCsattb, 72)])
def test_orbit_des_negative_count(cls, rec):
    tdata = Time.parse_time("2003-01-01T11:11:00Z")
    q = cls.EPHEMERIS_QUALITY_GOOD if cls is PosCsephb else cls.ATTITUDE_QUALITY_GOOD
    o = cls(
        KeplerOrbit(),
        tdata - 10.0,
        tdata + 10.0,
        0.5,
        cls.LINEAR,
        cls.NO_LAGRANGE,
        q,
        cls.ACTUAL,
        cls.CARTESIAN_FIXED,
    )
    f = io.BytesIO()
    o.des_write(f)
    s = f.getvalue().decode()
    # The number of records (5 characters), the records, then the 9
    # character length of the reserved field.
    (at,) = [
        len(s) - 9 - n * rec - 5
        for n in range(1, 1000)
        if s[len(s) - 9 - n * rec - 5 :].startswith(f"{n:05d}")
    ]

    def read(t):
        return cls.des_read(io.BytesIO(t.encode()))

    assert_negative_count_error(read, s, at, 5, "number of records")


# --- 27: VicarLiteFile of a file that isn't VICAR ---


@pytest.mark.parametrize(
    "content,why",
    [
        ("", "the file ends in the label"),
        ("LBLSIZE=1000  FORMAT='BYTE'", "doesn't fit the file"),
        ("LBLSIZE=0   " + " " * 200, "LBLSIZE=0 doesn't fit the file"),
        ("LBLSIZE=-5  " + " " * 200, "LBLSIZE=-5 doesn't fit the file"),
        ("LBLSIZE=abc " + " " * 200, "it has LBLSIZE=abc"),
        ("hello world\n" * 100, "it doesn't start with LBLSIZE="),
        (None, "it is a directory"),
    ],
    ids=["empty", "cut off", "lblsize 0", "lblsize -5", "not a number", "text", "dir"],
)
def test_vicar_lite_file_not_vicar(isolated_dir, content, why):
    if content is None:
        os.mkdir("f27.img")
    else:
        with open("f27.img", "w") as f:
            f.write(content)
    with pytest.raises(RuntimeError) as e:
        VicarLiteFile("f27.img")
    msg = str(e.value)
    assert "f27.img" in msg
    assert why in msg
    assert "basic_" not in msg
    assert hasattr(e.value, "cpp_exception")


# --- 28: MaterialDetect with an unknown class id ---


@require_vicar
def test_material_detect_unknown_class(isolated_dir):
    md = make_material_detect()
    with pytest.raises(RuntimeError, match="Unknown class id 77. The classes are"):
        md.material_dif(0, 0, 20, 30, 77)
    with pytest.raises(RuntimeError, match="Unknown class id 77"):
        md.material_raster_image_for_class(77)
    # The known ones still work
    assert md.material_dif(0, 0, 20, 30, 5).shape == (20, 30)


# --- 29: RSM parameter indexes not checked (fix batch 2c), and the
# --- smaller points from the review of batch 2b ---


def rsm_a_tre(cls, igc_rpc, rsm_id):
    """The TRE of cls with the image correction (20 parameters) on, and
    where its 36 parameter index fields start (after the counts, the image
    list of RSMDCA, and 12 numbers of 21 characters)."""
    c = getattr(geocal, cls)(igc_rpc, rsm_id, "triang-id")
    c.activate_image_correction()
    s = c.tre_string()
    if cls == "RsmAdjustableParameterA":
        at = 162
    else:
        at = 170 + 82 * int(s[162:165])
    at += 12 * 21
    assert [s[at + 2 * i : at + 2 * i + 2] for i in range(3)] == ["01", "02", "03"]
    return s, at


@pytest.mark.parametrize("cls", ["RsmAdjustableParameterA", "RsmDirectCovarianceA"])
@pytest.mark.parametrize(
    "field,value,msg",
    [
        (
            0,
            "99",
            "Parameter index 99 in TRE is not in 1 to the number of parameters, 20",
        ),
        (0, "-1", "Parameter index -1 in TRE is not in 1"),
        (0, "00", "TRE has 19 parameter indexes for 20 parameters"),
        (1, "01", "Parameter index 1 is used twice in TRE"),
        (1, "  ", "TRE has 19 parameter indexes for 20 parameters"),
        (25, "05", "Parameter index 5 is used twice in TRE"),
    ],
)
def test_rsm_a_tre_parameter_index(igc_rpc, rsm_id, cls, field, value, msg):
    s, at = rsm_a_tre(cls, igc_rpc, rsm_id)
    p = at + 2 * field
    read = getattr(geocal, cls).read_tre_string
    with pytest.raises(RuntimeError, match=msg):
        read(s[:p] + value + s[p + 2 :])
    assert read(s).tre_string() == s


def test_rsm_direct_covariance_a_tre_large_size(igc_rpc, rsm_id):
    s, _ = rsm_a_tre("RsmDirectCovarianceA", igc_rpc, rsm_id)
    with pytest.raises(RuntimeError, match="TRE is too short for its covariance"):
        geocal.RsmDirectCovarianceA.read_tre_string(s[:165] + "99999" + s[170:])


def test_rsm_grid_tre_no_z_planes(rsm_grid):
    s = rsm_grid.tre_string()
    assert int(s[169:172]) > 0
    with pytest.raises(RuntimeError, match="RSM grid TRE has no z planes"):
        RsmGrid.read_tre_string(s[:169] + "000" + s[172:])


def vicar_label(lblsize, **kw):
    lab = f"LBLSIZE={lblsize}"
    for k, v in kw.items():
        lab += f"  {k}={v}"
    return lab.ljust(lblsize)


@pytest.mark.parametrize("extra", ["", "LBLSIZE=40", "x" * 10])
def test_vicar_lite_file_cut_off_before_eol_label(isolated_dir, extra):
    lab = vicar_label(
        200,
        FORMAT="'BYTE'",
        TYPE="'IMAGE'",
        ORG="'BSQ'",
        NL=2,
        NS=3,
        NB=1,
        NLB=0,
        NBB=0,
        RECSIZE=3,
        EOL=1,
    )
    with open("eol.img", "wb") as f:
        f.write(lab.encode() + bytes(6) + extra.encode())
    with pytest.raises(RuntimeError) as e:
        VicarLiteFile("eol.img")
    msg = str(e.value)
    assert "Trouble reading the VICAR label of file eol.img" in msg
    assert "basic_" not in msg


def test_vicar_lite_file_eol_label_past_the_end(isolated_dir):
    # A data size that puts the EOL label past the end of the file (and,
    # with the int arithmetic, overflowed).
    lab = vicar_label(
        200,
        FORMAT="'DOUB'",
        TYPE="'IMAGE'",
        ORG="'BSQ'",
        NL=100000,
        NS=100000,
        NB=1,
        NLB=0,
        NBB=0,
        RECSIZE=800000,
        EOL=1,
    )
    with open("eol.img", "wb") as f:
        f.write(lab.encode() + bytes(16))
    with pytest.raises(RuntimeError, match="the file ends before its EOL label"):
        VicarLiteFile("eol.img")


def test_vicar_lite_file_no_white_space(isolated_dir):
    with open("big.img", "wb") as f:
        f.write(b"x" * 1_000_000)
    with pytest.raises(RuntimeError, match="it doesn't start with LBLSIZE="):
        VicarLiteFile("big.img")


@pytest.mark.parametrize(
    "labels,msg",
    [
        # The name as given, then the path it resolved to (ArchivePath).
        ({"NL": "abc"}, r"Label NL in file lab.img \(resolved to "),
        ({"NL": -2, "NS": -3}, "NL, NS, NB, NLB and NBB can't be negative"),
        ({"NLB": 1, "RECSIZE": -3}, "bad NLB=1 or RECSIZE=-3"),
    ],
)
def test_vicar_lite_file_bad_label_value(isolated_dir, labels, msg):
    kw = {
        "FORMAT": "'BYTE'",
        "TYPE": "'IMAGE'",
        "ORG": "'BSQ'",
        "NL": 2,
        "NS": 3,
        "NB": 1,
        "NLB": 0,
        "NBB": 0,
        "RECSIZE": 3,
    }
    kw.update(labels)
    with open("lab.img", "wb") as f:
        f.write(vicar_label(200, **kw).encode() + bytes(6))
    with pytest.raises(RuntimeError, match=msg):
        VicarLiteFile("lab.img")


# --- 30: the doxygen comments at definitions in .cc files are docstrings ---


@pytest.mark.parametrize(
    "f,text",
    [
        (
            MaterialDetect.material_dif,
            "distance for every point from the given material",
        ),
        (MaterialDetect.material_raster_image_for_class, "distance to the given"),
        (RsmGrid.read_tre_string, "TRE"),
        # A comment before an anonymous namespace was attached to it
        (geocal.RsmAdjustableParameterA.tre_string, "Write to TRE string"),
        (geocal.RsmDirectCovarianceA.tre_string, "Write to TRE string"),
        (geocal.RsmIndirectCovarianceB.tre_string, "Write to TRE string"),
    ],
)
def test_docstring_from_cc(f, text):
    doc = f.__doc__
    # Not just the signature
    assert len(doc.splitlines()) > 1
    assert text in " ".join(doc.split())


def _commented_cc_definitions(fname, cls):
    """The methods of cls defined in fname with a doxygen comment block
    (//--- /// ... //---) right before the definition."""
    lines = fname.read_text().splitlines()
    res = set()
    for i, ln in enumerate(lines):
        m = re.match(rf"^[\w:<>,&\* ]*\b{cls}::(\w+)\(", ln)
        if not m or m.group(1) == cls:
            continue
        j = i - 1
        while j >= 0 and lines[j].strip() == "":
            j -= 1
        if j >= 1 and lines[j].startswith("//---") and lines[j - 1].startswith("///"):
            res.add(m.group(1))
    return res


@pytest.mark.parametrize(
    "cls,cc",
    [
        ("RsmGrid", "GeoCalCore/Implementation/rsm_grid.cc"),
        (
            "RsmRationalPolynomial",
            "GeoCalCore/Implementation/rsm_rational_polynomial.cc",
        ),
        (
            "RsmAdjustableParameterA",
            "GeoCalCore/Implementation/rsm_adjustable_parameter_a.cc",
        ),
        ("MaterialDetect", "CartLab/material_detect.cc"),
    ],
)
def test_docstring_from_cc_every_method(unit_test_data, cls, cc):
    """P16 E2: every bound method of cls with a comment at its definition in
    the .cc has that comment as its docstring. (Code put between a comment
    and its definition took RsmGrid.tre_string's docstring.)"""
    fname = unit_test_data.parent / "lib" / cc
    names = _commented_cc_definitions(fname, cls)
    assert names
    pycls = getattr(geocal, cls)
    checked = 0
    for name in sorted(names):
        f = getattr(pycls, name, None)
        if f is None:
            continue
        doc = f.__doc__ or ""
        assert len(doc.splitlines()) > 1, f"{cls}.{name} has no docstring"
        checked += 1
    assert checked > 0
