"""Per bound class, what python itself can do with an object: hash, set an
attribute, weak reference, copy, deepcopy, ==, bool, subclass.

Usage: py.sh python misc_one.py > a.txt; py128.sh misc_one.py > b.txt; diff a.txt b.txt
A line that differs between the versions is a change in behavior (the
re-review of review pass 2, §4.3 and §4.4).
"""

import copy
import operator
import os
import sys
import warnings
import weakref

warnings.simplefilter("ignore")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import factory

E = factory.BaseExc


def t(f):
    try:
        f()
        return "y"
    except E:
        return "n"


def report(n, c, o):
    def dyn():
        o.zzz_review = 1

    def cp():
        assert type(copy.copy(o)) is type(o)

    def dcp():
        assert type(copy.deepcopy(o)) is type(o)

    print(
        n,
        "hash=" + t(lambda: hash(o)),
        "dyn=" + t(dyn),
        "weak=" + t(lambda: weakref.ref(o)),
        "copy=" + t(cp),
        "deepcopy=" + t(dcp),
        "eq=" + t(lambda: operator.eq(o, o)),
        "bool=" + t(lambda: bool(o)),
        "subclass=" + t(lambda: type("S", (c,), {})),
    )


for n, c in sorted(factory.bound_classes().items()):
    o = factory.instance(n)
    if o is not None:
        report(n, c, o)
