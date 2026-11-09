# Calls the methods of the wrapped std::vector and blitz::Array types, and the
# small helper classes in the array/std wrappers. These are the same for every
# element type, so they are parametrized.
import pytest

import geocal
from geocal_swig import swig_array

VECTORS = [
    ("vector_double", [1.5, -2.0, 3.25, 7.0]),
    ("vector_float", [1.5, -2.0, 3.25, 7.0]),
    ("vector_int", [5, -2, 3, 7]),
    ("vector_short_int", [5, -2, 3, 7]),
    ("vector_unsigned_char", [5, 2, 3, 7]),
    ("vector_string", ["a", "bb", "ccc", "d"]),
]


@pytest.mark.parametrize("name,vals", VECTORS, ids=[v[0] for v in VECTORS])
def test_std_vector(name, vals):
    cls = getattr(geocal, name)
    v = cls(vals)
    assert len(v) == 4
    assert v.size() == 4
    assert bool(v)
    assert not v.empty()
    assert list(v) == vals
    assert v[1] == vals[1]
    assert v[-1] == vals[-1]
    assert list(v[1:3]) == vals[1:3]
    assert v.front() == vals[0]
    assert v.back() == vals[-1]
    # modification
    v[1] = vals[2]
    assert v[1] == vals[2]
    v.append(vals[0])
    assert v.size() == 5 and v[4] == vals[0]
    v.push_back(vals[1])
    assert v.size() == 6
    assert v.pop() == vals[1]
    v.pop_back()
    assert v.size() == 4
    del v[0]
    assert list(v) == [vals[2], vals[2], vals[3]]
    v[0:2] = [vals[3], vals[3]]
    assert list(v) == [vals[3], vals[3], vals[3]]
    del v[0:2]
    assert list(v) == [vals[3]]
    v.insert(v.begin(), vals[0])
    assert list(v) == [vals[0], vals[3]]
    v.erase(v.begin())
    assert list(v) == [vals[3]]
    v.resize(3, vals[1])
    assert list(v) == [vals[3], vals[1], vals[1]]
    v.assign(2, vals[2])
    assert list(v) == [vals[2], vals[2]]
    v.reserve(100)
    assert v.capacity() >= 100
    v2 = cls([vals[0]])
    v.swap(v2)
    assert list(v) == [vals[0]] and list(v2) == [vals[2], vals[2]]
    # iterators
    v3 = cls(vals)
    assert v3.end() != v3.begin()
    assert v3.rbegin() != v3.rend()
    assert v3.get_allocator() is not None
    v3.clear()
    assert v3.empty() and not bool(v3)
    assert len(v3) == 0


@pytest.mark.parametrize("name,vals", VECTORS, ids=[v[0] for v in VECTORS])
def test_std_vector_errors(name, vals):
    v = getattr(geocal, name)(vals)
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
