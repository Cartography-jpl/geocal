# Calls the methods of the wrapped std::vector and blitz::Array types, and the
# small helper classes in the array/std wrappers. These are the same for every
# element type, so they are parametrized.
import pytest
from geocal_swig import (
    auto_derivative,
    look_vector,
    piecewise_linear,
    swig_array,
    swig_std,
    time_table,
)

import geocal

VECTORS = [
    ("vector_double", [1.5, -2.0, 3.25, 7.0]),
    ("vector_float", [1.5, -2.0, 3.25, 7.0]),
    ("vector_int", [5, -2, 3, 7]),
    ("vector_short_int", [5, -2, 3, 7]),
    ("vector_unsigned_char", [5, 2, 3, 7]),
    ("vector_string", ["a", "bb", "ccc", "d"]),
]


def _time_vals():
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    return [t, t + 1.0, t + 2.0, t + 3.0]


def _ic_vals():
    return [geocal.ImageCoordinate(i, 2 * i + 1) for i in range(4)]


def _ad_vals():
    return [geocal.AutoDerivativeDouble(float(i), i % 2, 2) for i in range(4)]


def _time_key(t):
    return t.j2000


def _ic_key(ic):
    return (ic.line, ic.sample)


def _ad_key(a):
    return (a.value, tuple(a.gradient))


def _vector_cases():
    """(id, class, values, key). The value type vectors that are defined in
    more than one wrapper module (Vector_Time) are tested in each of them"""
    cases = []
    for name, vals in VECTORS:
        cases.append((name, getattr(geocal, name), vals, lambda x: x))
    cases.append(
        ("Vector_ImageCoordinate", geocal.Vector_ImageCoordinate, None, _ic_key)
    )
    cases.append(
        (
            "vector_auto_derivative",
            auto_derivative.vector_auto_derivative,
            None,
            _ad_key,
        )
    )
    for mod in (look_vector, piecewise_linear, time_table):
        cases.append(
            (
                f"Vector_Time_{mod.__name__.split('.')[-1]}",
                mod.Vector_Time,
                None,
                _time_key,
            )
        )
    return cases


def _make_vals(cid):
    if cid.startswith("Vector_Time"):
        return _time_vals()
    if cid == "Vector_ImageCoordinate":
        return _ic_vals()
    return _ad_vals()


CASES = _vector_cases()


@pytest.mark.parametrize("cid,cls,vals,key", CASES, ids=[c[0] for c in CASES])
def test_std_vector(cid, cls, vals, key):
    if vals is None:
        vals = _make_vals(cid)
    k = key

    def ks(v):
        return [k(x) for x in v]

    v = cls(vals)
    assert len(v) == 4
    assert v.size() == 4
    assert bool(v)
    assert not v.empty()
    assert ks(v) == ks(vals)
    assert k(v[1]) == k(vals[1])
    assert k(v[-1]) == k(vals[-1])
    assert ks(v[1:3]) == ks(vals[1:3])
    assert k(v.front()) == k(vals[0])
    assert k(v.back()) == k(vals[-1])
    # modification
    v[1] = vals[2]
    assert k(v[1]) == k(vals[2])
    v.append(vals[0])
    assert v.size() == 5 and k(v[4]) == k(vals[0])
    v.push_back(vals[1])
    assert v.size() == 6
    assert k(v.pop()) == k(vals[1])
    v.pop_back()
    assert v.size() == 4
    del v[0]
    assert ks(v) == ks([vals[2], vals[2], vals[3]])
    v[0:2] = [vals[3], vals[3]]
    assert ks(v) == ks([vals[3]] * 3)
    del v[0:2]
    assert ks(v) == ks([vals[3]])
    v.insert(v.begin(), vals[0])
    assert ks(v) == ks([vals[0], vals[3]])
    v.erase(v.begin())
    assert ks(v) == ks([vals[3]])
    v.resize(3, vals[1])
    assert ks(v) == ks([vals[3], vals[1], vals[1]])
    v.assign(2, vals[2])
    assert ks(v) == ks([vals[2], vals[2]])
    v.reserve(100)
    assert v.capacity() >= 100
    v2 = cls([vals[0]])
    v.swap(v2)
    assert ks(v) == ks([vals[0]]) and ks(v2) == ks([vals[2], vals[2]])
    # iterators
    v3 = cls(vals)
    assert v3.end() != v3.begin()
    assert v3.rbegin() != v3.rend()
    assert v3.get_allocator() is not None
    assert ks(iter(v3)) == ks(vals)
    v3.clear()
    assert v3.empty() and not bool(v3)
    assert len(v3) == 0


@pytest.mark.parametrize("cid,cls,vals,key", CASES, ids=[c[0] for c in CASES])
def test_std_vector_errors(cid, cls, vals, key):
    if vals is None:
        vals = _make_vals(cid)
    v = cls(vals)
    with pytest.raises(IndexError):
        v[10]
    with pytest.raises(IndexError):
        v[10] = vals[0]
    with pytest.raises(IndexError):
        del v[10]


TYPES = ["bool", "char", "double", "float", "int", "short", "uchar", "uint", "ushort"]


@pytest.mark.parametrize("t", TYPES)
@pytest.mark.parametrize("rank", range(1, 9))
def test_blitz_array_shape(t, rank):
    cls = getattr(geocal, f"BlitzArray_{t}_{rank}")
    ext = [2, 3, 4, 5][: min(rank, 4)]
    a = cls(*ext)
    # size() is the total number of elements
    if rank <= 4:
        n = 1
        for e in ext:
            n *= e
        assert a.size() == n
        shapes = [a.shape0, a.shape1, a.shape2, a.shape3]
        for i in range(rank):
            assert shapes[i]() == ext[i]
    else:
        assert a.size() > 0
        assert a.shape0() == 2
    assert a.data() is not None
    assert a.datav() is not None


@pytest.mark.parametrize(
    "t,vals",
    [
        ("double", (1.5, 2.5, 3.5, 4.5)),
        ("float", (1.5, 2.5, 3.5, 4.5)),
        ("int", (-1, 2, -3, 4)),
        ("short", (-1, 2, -3, 4)),
        ("uint", (1, 2, 3, 4)),
        ("ushort", (1, 2, 3, 4)),
        ("uchar", (1, 2, 3, 4)),
    ],
)
def test_blitz_array_read_write(t, vals):
    a1 = getattr(geocal, f"BlitzArray_{t}_1")(4)
    for i, v in enumerate(vals):
        a1.write(i, v)
    assert [a1.read(i) for i in range(4)] == list(vals)
    a2 = getattr(geocal, f"BlitzArray_{t}_2")(2, 2)
    a3 = getattr(geocal, f"BlitzArray_{t}_3")(2, 2, 1)
    a4 = getattr(geocal, f"BlitzArray_{t}_4")(2, 1, 1, 2)
    k = 0
    for i in range(2):
        for j in range(2):
            a2.write(i, j, vals[k])
            a3.write(i, j, 0, vals[k])
            k += 1
    k = 0
    for i in range(2):
        for j in range(2):
            assert a2.read(i, j) == vals[k]
            assert a3.read(i, j, 0) == vals[k]
            k += 1
    for i in range(2):
        for j in range(2):
            a4.write(i, 0, 0, j, vals[2 * i + j])
            assert a4.read(i, 0, 0, j) == vals[2 * i + j]


def test_blitz_array_char_bool():
    a = geocal.BlitzArray_char_1(3)
    for i, c in enumerate("xyz"):
        a.write(i, c)
    assert "".join(a.read(i) for i in range(3)) == "xyz"
    b = geocal.BlitzArray_bool_2(2, 2)
    b.write(0, 1, True)
    b.write(1, 0, False)
    assert b.read(0, 1) is True
    assert b.read(1, 0) is False


def test_blitz_array_memory_copy():
    # datav gives the address of the data, cdata reads the raw bytes there (as
    # a str) and memmove copies between two addresses
    a = geocal.BlitzArray_uchar_1(4)
    b = geocal.BlitzArray_uchar_1(4)
    for i in range(4):
        a.write(i, 65 + i)
        b.write(i, 0)
    assert swig_array.cdata(a.datav(), 4) == "ABCD"
    swig_array.memmove(b.datav(), "ABCD")
    assert [b.read(i) for i in range(4)] == [65, 66, 67, 68]


def test_blitz_range():
    r = swig_array.Range(2, 8, 2)
    assert (r.first(), r.last(), r.stride()) == (2, 8, 2)
    assert r.length() == 4
    assert not r.isUnitStride()
    assert not r.isAscendingContiguous()
    r.setRange(1, 5)
    assert (r.first(), r.last(), r.length()) == (1, 5, 5)
    assert r.isUnitStride() and r.isAscendingContiguous()
    assert swig_array.Range.all().isUnitStride()
    assert swig_array.Range(3).first() == 3


# ---------------------------------------------------------------------
# iostream wrappers. cout/cerr are the real C++ streams, so the output goes
# to the process stdout/stderr and is captured at the file descriptor level.
# ---------------------------------------------------------------------
def test_ostream_output(capfd):
    c = swig_std.cout
    c.put("A")
    c.write("hello", 5)
    c.flush()
    out, _ = capfd.readouterr()
    # (SWIG may print leak warnings to the same stream)
    assert out.endswith("Ahello")
    # manipulators
    c.write("x", 1)
    c.__lshift__(swig_std.endl)
    out, _ = capfd.readouterr()
    assert out.endswith("x\n")
    c.write("y", 1)
    c.__lshift__(swig_std.flush)
    out, _ = capfd.readouterr()
    assert out.endswith("y")


def test_ostream_cerr_output(capfd):
    swig_std.cerr.write("err", 3)
    swig_std.cerr.flush()
    _, err = capfd.readouterr()
    assert err.endswith("err")


def test_ios_state_and_format():
    c = swig_std.cout
    assert c.good() and not c.eof() and not c.fail() and not c.bad()
    assert c.rdstate() == 0
    c.setstate(swig_std.ios_base.failbit)
    assert c.fail() and not c.good()
    assert c.rdstate() == swig_std.ios_base.failbit
    c.clear()
    assert c.good()
    assert c.exceptions() == 0
    # formatting state: precision and width return the old value
    old = c.precision(5)
    assert c.precision() == 5
    c.precision(old)
    oldw = c.width(7)
    assert c.width() == 7
    c.width(oldw)
    fl = c.flags()
    c.setf(swig_std.ios_base.showpos)
    assert c.flags() & swig_std.ios_base.showpos
    c.unsetf(swig_std.ios_base.showpos)
    assert c.flags() == fl
    oldf = c.fill()
    c.fill("*")
    assert c.fill() == "*"
    c.fill(oldf)
    assert c.narrow("a", "x") == "a"
    assert c.widen("a") == "a"
    c.tie()
    assert c.rdbuf() is not None
    assert c.tellp() is not None
    assert c.getloc() is not None


def test_istream_state():
    i = swig_std.cin
    assert i.gcount() == 0
    assert i.tellg() is not None
    assert i.good()
