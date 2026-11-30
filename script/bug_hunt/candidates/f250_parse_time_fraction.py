"""Candidate F250: SpiceHelper::parse_time takes the first decimal fraction
in the string as seconds, whatever field it belongs to.

Run: py.sh python candidates/f250_parse_time_fraction.py
(also py128.sh FILE)

spice_helper.cc:866 removes every ".ddd" from the string before str2et_c,
and :869 adds the first ".ddd" found back as seconds (`Time::time_et(et) +
frac`). That is right for "...10:00:00.5Z", where the fraction is of the
seconds, but str2et_c also takes a Julian date ("JD 2457056.91667") and a
fraction on the last field given (minutes "10:30.5", day of year). There
the fraction is of a day or a minute, and is added as seconds.

The right answer is computed independently from the whole-field forms
(JD 2457056.5 is 2015-02-03 00:00:00 UTC; 10:30.5 is 10:30:30).
"""

import geocal

T = geocal.Time.parse_time

cases = [
    # (string, the same instant written with whole fields)
    ("JD 2457056.5", "2015-02-03T00:00:00Z"),
    ("JD 2457056.75", "2015-02-03T06:00:00Z"),
    ("2015-02-03 10:30.5 UTC", "2015-02-03T10:30:30Z"),
    ("2015-02-03T10:00:00.5Z", "2015-02-03T10:00:00Z"),
]
for s, ref in cases:
    try:
        got = T(s)
    except Exception as e:  # noqa: BLE001
        print(f"{s!r}: {type(e).__name__}: {str(e).splitlines()[0][:100]}")
        continue
    want = T(ref)
    if "10:00:00.5Z" in s:
        want = want + 0.5
    print(f"{s!r:30} -> {got}   expected {want}   difference {got - want:.3f} s")
