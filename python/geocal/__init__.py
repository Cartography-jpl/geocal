# Just import any files we find in this directory, rather than listing
# everything.

import glob as _glob
import os as _os
import re as _re

from geocal_cxx import *  # type: ignore

for _i in _glob.glob(_os.path.dirname(__file__) + "/*.py"):
    mname = _os.path.basename(_i).split(".")[0]
    # Don't load ipython, which is ipython magic extensions, or unit tests
    if mname != "ipython" and mname != "cython_try" and not _re.search("_test", mname):
        exec(f"from .{mname} import *")  # noqa: S102

# mypy can't follow the exec above, so __init__.pyi lists the modules
# explicitly for type checkers.

# The modules above import standard library modules and names, which
# "from geocal import *" would then export (a script relying on that breaks
# when a module stops importing one, and a name like "stat" hides the
# script's own). Don't export them: any standard library module, anything
# defined in one (typing.Any, pathlib.Path, the __future__ features), and
# jsonpickle. numpy (np), scipy and matplotlib are still exported, as in
# 1.x; review pass 3 decides about those.
import sys as _sys

for _m, _v in list(globals().items()):
    if _m.startswith("_"):
        continue
    if isinstance(_v, type(_sys)):
        _top = _v.__name__.split(".")[0]
        _drop = _top in _sys.stdlib_module_names or _top == "jsonpickle"
    else:
        _mod = getattr(_v, "__module__", None)
        _drop = (
            isinstance(_mod, str)
            and _mod != "builtins"
            and _mod.split(".")[0] in _sys.stdlib_module_names
        )
    if _drop:
        del globals()[_m]
del _m, _v, _drop
globals().pop("_top", None)
globals().pop("_mod", None)
del _sys

del _i
del mname
del _re
del _os
del _glob
