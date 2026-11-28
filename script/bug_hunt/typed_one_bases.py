"""The C++ class hierarchy of the bound classes (2.0), with the bases
nanobind can't have (recorded in _cxx_bases)."""

import inspect

import geocal_cxx._bindings as b


def bases(c):
    r = set()
    for k in c.__mro__:
        r.add(k.__name__)
        for x in getattr(k, "_cxx_bases", ()):
            r.add(x)
            if hasattr(b, x):
                r |= bases(getattr(b, x))
    return r


_bases = None


def subclasses(name):
    """The names of the bound classes that are a `name`, itself included."""
    global _bases
    if _bases is None:
        _bases = {
            n: bases(getattr(b, n)) for n in dir(b) if inspect.isclass(getattr(b, n))
        }
    return [n for n, bs in _bases.items() if name in bs]
