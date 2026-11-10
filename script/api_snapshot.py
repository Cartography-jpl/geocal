#!/usr/bin/env python
"""Write a text snapshot of the python API of geocal.

    api_snapshot.py [module ...] > api.txt

With no modules, snapshots ``geocal`` (which includes everything from
``geocal_swig``). For every class and function, sorted, this writes the
kind (class with its bases, function, method, static method, property), the
signature python reports and the docstring. SWIG wrappers mostly report
``(*args)``, but their docstrings (from Doxygen, with the C++ signatures)
are included, so comparing the snapshot before and after a change shows
every change to the python API: names, docstrings, class hierarchy and
properties.

Run before and after each phase of
claude_documents/cpp_modernization_and_library_plan.md and diff the output.
geocal has to be importable (an installed geocal, or the build's setup).
Memory addresses in reprs and SWIG pointer constants are replaced by 0, so
the output is the same from run to run.
"""

from __future__ import annotations

import importlib
import inspect
import re
import sys
import warnings
from typing import Any

ADDR = re.compile(r"0x[0-9a-fA-F]+")
# SWIG function pointer constants, e.g. "swig_ptr: _d09435563b7f0000_p_f_..."
SWIG_PTR = re.compile(r"swig_ptr: _[0-9a-f]+_p_")


def clean(s: str) -> str:
    return SWIG_PTR.sub("swig_ptr: _0_p_", ADDR.sub("0x0", s))


def describe_callable(obj: Any) -> list[str]:
    res = []
    try:
        res.append(f"  signature: {clean(str(inspect.signature(obj)))}")
    except (TypeError, ValueError):
        pass
    if getattr(obj, "__doc__", None):
        res.append(f"  doc: {clean(repr(obj.__doc__))}")
    return res


def describe_member(name: str, obj: Any) -> list[str]:
    if isinstance(obj, property):
        res = [f" property {name}" + (" (read only)" if obj.fset is None else "")]
        if obj.__doc__:
            res.append(f"  doc: {clean(repr(obj.__doc__))}")
        return res
    if isinstance(obj, staticmethod):
        return [f" staticmethod {name}", *describe_callable(obj.__func__)]
    if isinstance(obj, classmethod):
        return [f" classmethod {name}", *describe_callable(obj.__func__)]
    if callable(obj):
        return [f" method {name}", *describe_callable(obj)]
    return [f" attribute {name} = {clean(repr(obj))}"]


SKIP = {"__module__", "__doc__", "__dict__", "__weakref__", "__swig_destroy__"}


def describe_class(cls: type) -> list[str]:
    bases = ", ".join(f"{b.__module__}.{b.__qualname__}" for b in cls.__bases__)
    res = [f"class {cls.__module__}.{cls.__qualname__}({bases})"]
    if cls.__doc__:
        res.append(f" doc: {clean(repr(cls.__doc__))}")
    for name in sorted(vars(cls)):
        if name in SKIP:
            continue
        res.extend(describe_member(name, vars(cls)[name]))
    return res


def snapshot(module_name: str) -> list[str]:
    m = importlib.import_module(module_name)
    res = [f"module {module_name}"]
    for name in sorted(vars(m)):
        if name.startswith("__"):
            continue
        obj = vars(m)[name]
        if inspect.isclass(obj):
            if obj.__name__ != name:
                res.append(f"alias {name} = {obj.__module__}.{obj.__qualname__}")
                continue
            res.extend(describe_class(obj))
        elif inspect.ismodule(obj):
            res.append(f"module attribute {name} -> {obj.__name__}")
        elif callable(obj):
            res.append(f"function {name}")
            res.extend(describe_callable(obj))
        else:
            res.append(f"attribute {name} = {clean(repr(obj))[:200]}")
    return res


def main(argv: list[str]) -> int:
    if len(argv) > 1 and argv[1] in ("-h", "--help"):
        print(__doc__, file=sys.stderr)
        return 0
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        for module_name in argv[1:] or ["geocal"]:
            print("\n".join(snapshot(module_name)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
