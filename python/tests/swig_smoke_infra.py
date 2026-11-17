# Infrastructure for the table driven tests of the wrapped classes
# (swig_smoke_test.py). The table itself is in swig_smoke_table.py.
#
# Everything here uses only behavior visible to a user of the geocal Python
# package (construct, str, pickle, read properties, call methods), so the
# same table can be used unchanged when the wrapper generator changes.
import inspect
from collections.abc import Callable
from dataclasses import dataclass
from typing import Any

import geocal


class Ctx:
    """What a factory gets: access to pytest fixtures, a scratch directory
    and the unit test data directory"""

    def __init__(self, request, tmp_path, unit_test_data):
        self.request = request
        self.tmp_path = tmp_path
        self.data = unit_test_data

    def fx(self, name: str) -> Any:
        return self.request.getfixturevalue(name)


@dataclass
class Entry:
    """One wrapped class.

    make: function taking a Ctx and returning an instance (by calling the
        constructor, or from a factory or another object).
    pickle: True if pickle.dumps/loads should round trip the object. False
        for the classes that don't support pickling (all of the ones that
        don't derive from boost serializable GeoCal objects).
    same: compares the object and the round tripped copy. Default compares
        str(), unless that is a default object representation with an
        address, in which case only the type is compared.
    marks: pytest marks (e.g. the require_* skip markers)
    bad_props: names of properties not read (they raise or crash for this
        object, see the comments where the entry is defined)
    read_props: False to read no properties at all
    use: function (obj, ctx) that calls a few methods, checking results
    """

    make: Callable[[Ctx], Any]
    pickle: bool = True
    same: Callable[[Any, Any], bool] | None = None
    marks: tuple = ()
    bad_props: tuple = ()
    read_props: bool = True
    use: Callable[[Any, Ctx], None] | None = None
    reason: str = ""


TABLE: dict[str, Entry] = {}
# Constructible classes that are deliberately not in TABLE, with the reason.
SKIPPED: dict[str, str] = {}


def reg(name: str, **kwargs: Any) -> Callable:
    """Decorator registering a factory function in TABLE"""

    def f(func: Callable) -> Callable:
        assert name not in TABLE, name
        TABLE[name] = Entry(func, **kwargs)
        return func

    return f


def reg_simple(name: str, *args: Any, **kwargs: Any) -> None:
    """Register a class constructed as geocal.name(*args)"""
    assert name not in TABLE, name
    TABLE[name] = Entry(lambda c: getattr(geocal, name)(*args), **kwargs)


def wrapped_classes() -> dict[str, type]:
    """All the classes from the C++ wrappers that are visible from geocal
    (that is, defined in geocal_cxx rather than in Python code in geocal),
    separated into the ones we can construct and the abstract ones."""
    res = {}
    for nm in dir(geocal):
        o = getattr(geocal, nm)
        if inspect.isclass(o) and o.__module__.startswith("geocal_cxx"):
            res[nm] = o
    return res


def has_constructor(cls: type) -> bool:
    # A bound constructor is a nanobind function as the class's own
    # __init__ or __new__ (every nanobind class has slot wrappers there, and
    # one without a constructor raises "no constructor defined"; SWIG gave
    # such a class an __init__ raising "No constructor defined").
    return any(
        type(vars(cls).get(k)).__name__ in ("nb_func", "nb_method")
        for k in ("__init__", "__new__")
    )


def constructible_classes() -> list[str]:
    return sorted(n for n, c in wrapped_classes().items() if has_constructor(c))


def default_same(a: Any, b: Any) -> bool:
    if type(a) is not type(b):
        return False
    sa = str(a)
    if " at 0x" in sa or sa.startswith("<geocal_cxx"):
        return True
    return sa == str(b)


def property_names(cls: type) -> list[str]:
    names = []
    for klass in cls.__mro__:
        for k, v in vars(klass).items():
            # thisown is a SWIG internal, not part of the user interface
            if isinstance(v, property) and k not in names and k != "thisown":
                names.append(k)
    return names


# Properties that raise because the object doesn't have the optional thing
# asked for (e.g. a raster without a MapInfo or RPC) are not failures.
OPTIONAL_ERRORS = (
    "Do not have ",
    "No gcps",
    "Metadata ",
    "Label ",
    "Does not appear to be any",
)

# Properties that are broken in the wrappers (the Python property calls a
# method that doesn't exist). Bug reported, so they are not read.
BROKEN_PROPS = ("number_file_read",)
