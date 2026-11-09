# Table driven smoke tests of the wrapped C++ classes. Every class the C++
# wrappers define a constructor for is either in TABLE (swig_smoke_table.py),
# which says how to get an instance of it, or in SKIPPED with a reason. For
# each class in the table we check that an instance can be made, printed,
# pickled (if the class supports it) and that all the properties can be read,
# and we call a few methods.
#
# This is deliberately only about behavior seen from Python (no proxy types or
# SWIG internals), so it can serve as the acceptance test when the wrapper
# generator is replaced.
import pickle

import pytest
import swig_smoke_table  # noqa: F401  (fills in TABLE and SKIPPED)
from swig_smoke_infra import (
    BROKEN_PROPS,
    OPTIONAL_ERRORS,
    SKIPPED,
    TABLE,
    Ctx,
    constructible_classes,
    default_same,
    property_names,
    wrapped_classes,
)

import geocal


def params():
    return [pytest.param(n, marks=e.marks, id=n) for n, e in sorted(TABLE.items())]


def test_every_class_accounted_for():
    cons = set(constructible_classes())
    known = set(TABLE) | set(SKIPPED)
    missing = sorted(cons - known)
    assert not missing, (
        f"Classes with a constructor that are in neither TABLE nor SKIPPED "
        f"(add them to swig_smoke_table.py): {missing}"
    )
    stale = sorted(known - set(wrapped_classes()))
    assert not stale, f"Entries for classes that no longer exist: {stale}"
    both = sorted(set(TABLE) & set(SKIPPED))
    assert not both, f"In both TABLE and SKIPPED: {both}"
    assert all(SKIPPED.values()), "Every skipped class needs a reason"


@pytest.fixture
def ctx(request, tmp_path, unit_test_data):
    return Ctx(request, tmp_path, unit_test_data)


@pytest.mark.parametrize("name", params())
def test_construct(name, ctx):
    obj = TABLE[name].make(ctx)
    assert obj is not None
    assert isinstance(obj, getattr(geocal, name))


@pytest.mark.parametrize("name", params())
def test_str(name, ctx):
    obj = TABLE[name].make(ctx)
    assert len(str(obj)) > 0


@pytest.mark.parametrize("name", params())
def test_pickle(name, ctx):
    e = TABLE[name]
    if not e.pickle:
        pytest.skip("class doesn't support pickling")
    if not geocal.have_serialize_supported():
        pytest.skip("need a build with boost serialization")
    obj = e.make(ctx)
    obj2 = pickle.loads(pickle.dumps(obj))
    assert (e.same or default_same)(obj, obj2)


@pytest.mark.parametrize("name", params())
def test_properties(name, ctx):
    e = TABLE[name]
    obj = e.make(ctx)
    if not e.read_props:
        return
    for p in property_names(type(obj)):
        if p in e.bad_props or p in BROKEN_PROPS:
            continue
        # is_geodetic_360 crashes (segmentation fault) for a raster that has
        # no MapInfo. Bug reported.
        if p == "is_geodetic_360" and not getattr(obj, "has_map_info", True):
            continue
        try:
            getattr(obj, p)
        except Exception as exc:
            if str(exc).startswith(OPTIONAL_ERRORS):
                continue
            raise AssertionError(f"{name}.{p} raised {exc!r}") from exc


@pytest.mark.parametrize("name", [p for p in params() if TABLE[p.values[0]].use])
def test_use(name, ctx):
    e = TABLE[name]
    obj = e.make(ctx)
    e.use(obj, ctx)
