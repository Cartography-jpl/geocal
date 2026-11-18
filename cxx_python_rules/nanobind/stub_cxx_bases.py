"""Add the C++ bases nanobind doesn't have to a stub from nanobind.stubgen.

nanobind has single, non virtual inheritance only, so a bound class whose C++
base is virtual, or is a second base, has no python base for it
(isinstance is False). The binding records such bases in the class's own
_cxx_bases (cxx_python_rules_nb::cxx_bases). This lists them as bases in the
stub too, so mypy follows the C++ hierarchy (e.g., a function annotated to
return the base can return the derived class).

Usage: python stub_cxx_bases.py MODULE STUB_FILE (run where MODULE imports).
"""

from __future__ import annotations

import importlib
import re
import sys


def cxx_bases(module_name: str) -> dict[str, tuple[str, ...]]:
    """The _cxx_bases of each class in the module (its own, not inherited)."""
    mod = importlib.import_module(module_name)
    return {
        name: tuple(c.__dict__["_cxx_bases"])
        for name, c in vars(mod).items()
        if isinstance(c, type) and "_cxx_bases" in c.__dict__
    }


def add_bases(stub: str, bases: dict[str, tuple[str, ...]]) -> str:
    """Add the bases to the top level "class Name:" or "class Name(...):"
    lines of the stub."""
    pat = re.compile(r"^class (\w+)(?:\(([^)]*)\))?:", re.MULTILINE)

    def repl(m: re.Match[str]) -> str:
        name = m.group(1)
        if name not in bases:
            return m.group(0)
        have = [b.strip() for b in (m.group(2) or "").split(",") if b.strip()]
        new = have + [b for b in bases[name] if b not in have and b != name]
        return f"class {name}({', '.join(new)}):"

    res = pat.sub(repl, stub)
    missing = [n for n in bases if not re.search(rf"^class {n}\(", res, re.MULTILINE)]
    if missing:
        raise RuntimeError(f"Classes with _cxx_bases not found in the stub: {missing}")
    return res


def main() -> None:
    module_name, stub_file = sys.argv[1:3]
    bases = cxx_bases(module_name)
    with open(stub_file) as fh:
        stub = fh.read()
    with open(stub_file, "w") as fh:
        fh.write(add_bases(stub, bases))


if __name__ == "__main__":
    main()
