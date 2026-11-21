# Calls the methods of the bound std::vector types (nb::bind_vector: the
# python list interface) and the small helper classes. These are the same for
# every element type, so they are parametrized.
#
# Under SWIG this file also tested SWIG's own library classes (the
# vector_<number> and BlitzArray_<type>_<rank> classes, the iostream wrappers,
# the C++ style vector methods such as push_back and begin). Those are gone
# with nanobind (claude_notes/phase6_intended_changes.md, section 3); the test
# ids that are left are kept, so the comparison with the SWIG baseline matches
# test by test.
import pytest

import geocal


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
    """(id, class, values, key). SWIG had a Vector_Time in each of three
    wrapper modules; there is one now, tested under the three old ids."""
    cases = []
    cases.append(
        ("Vector_ImageCoordinate", geocal.Vector_ImageCoordinate, None, _ic_key)
    )
    cases.append(
        ("vector_auto_derivative", geocal.vector_auto_derivative, None, _ad_key)
    )
    for mod in ("look_vector", "piecewise_linear", "time_table"):
        cases.append((f"Vector_Time_{mod}", geocal.Vector_Time, None, _time_key))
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
    assert bool(v)
    assert ks(v) == ks(vals)
    assert k(v[1]) == k(vals[1])
    assert k(v[-1]) == k(vals[-1])
    assert ks(v[1:3]) == ks(vals[1:3])
    # modification
    v[1] = vals[2]
    assert k(v[1]) == k(vals[2])
    v.append(vals[0])
    assert len(v) == 5 and k(v[4]) == k(vals[0])
    v.append(vals[1])
    assert k(v.pop()) == k(vals[1])
    del v[0]
    assert ks(v) == ks([vals[2], vals[2], vals[3], vals[0]])
    del v[3]
    v[0:2] = cls([vals[3], vals[3]])
    assert ks(v) == ks([vals[3]] * 3)
    del v[0:2]
    assert ks(v) == ks([vals[3]])
    v.insert(0, vals[0])
    assert ks(v) == ks([vals[0], vals[3]])
    v.extend([vals[1], vals[2]])
    assert ks(v) == ks([vals[0], vals[3], vals[1], vals[2]])
    v3 = cls(vals)
    assert ks(iter(v3)) == ks(vals)
    v3.clear()
    assert not bool(v3)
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


def test_blitz_range():
    # blitz::Range, from cxx_python_rules (SWIG's had more of the C++
    # methods: isUnitStride, setRange, all).
    r = geocal.Range(2, 8, 2)
    assert (r.first(), r.last(), r.stride()) == (2, 8, 2)
    assert r.length() == 4
    assert geocal.Range(3).first() == 3


@pytest.mark.parametrize(
    "args",
    [(1, 5, 0), (1, 5, -1), (5, 1, 1), (0, 5, 2)],
    ids=["stride 0", "wrong way up", "wrong way down", "not dividing"],
)
def test_blitz_range_invalid(args):
    """Blitz's own checks of a Range are assertions: an abort in a BZ_DEBUG
    build, and a division by zero in length() for a stride of 0 (found by
    cxx-python-skeleton's bug_hunt probe)."""
    with pytest.raises(ValueError):
        geocal.Range(*args)


def test_blitz_range_open_length():
    with pytest.raises(ValueError, match="open"):
        geocal.Range().length()
    assert geocal.Range(5, 1, -2).length() == 3
