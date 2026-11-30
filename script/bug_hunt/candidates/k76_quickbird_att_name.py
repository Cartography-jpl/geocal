"""Candidate K76: QuickBirdOrbit's attitude file name from the ephemeris
name.

Run: py.sh python candidates/k76_quickbird_att_name.py

With no attitude file, the constructor "fill[s] in the attitude by
replacing ".EPH" with ".ATT"" (quickbird_orbit.cc:91) with
atf.replace(t, t + 4, ".ATT") (:104): the count is t + 4, not 4, so
everything after ".EPH" up to t + 4 characters goes too. With ".EPH" at
the end of the name (the usual case) the count is clamped and the result
is right; text after ".EPH" is lost. find() also takes the first ".EPH",
which may be in a directory name.

Shown: the test data's .EPH and .ATT copied as (1) the usual names,
(2) with a suffix after the extension (name.EPH.txt and name.ATT.txt), and
(3) into a directory called run.EPH. Right answer: each opens.
"""

import os
import shutil
import tempfile

import geocal

base = os.environ["BH_REPO"] + "/unit_test_data/06JAN06033849-P1BS-005545519120_01_P001"
with tempfile.TemporaryDirectory() as d:
    cases = (
        ("usual", os.path.join(d, "a"), ".EPH", ".ATT"),
        ("suffix", os.path.join(d, "b"), ".EPH.txt", ".ATT.txt"),
        ("dir run.EPH", os.path.join(d, "run.EPH"), ".EPH", ".ATT"),
    )
    for name, dd, eext, aext in cases:
        os.makedirs(dd, exist_ok=True)
        e = os.path.join(dd, "qb" + eext)
        shutil.copyfile(base + ".EPH", e)
        shutil.copyfile(base + ".ATT", os.path.join(dd, "qb" + aext))
        try:
            o = geocal.QuickBirdOrbit(e)
            print(f"{name:12s}: opens, min_time {o.min_time}")
        except RuntimeError as ex:
            msg = str(ex).replace(d, "<dir>").splitlines()[0]
            print(f"{name:12s}: raises {msg[:90]}")
print("Right answer: each opens")
