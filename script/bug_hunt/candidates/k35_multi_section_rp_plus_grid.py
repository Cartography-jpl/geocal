"""Candidate K35: RsmMultiSection with an RsmRpPlusGrid prototype.

Run: py.sh python candidates/k35_multi_section_rp_plus_grid.py

The constructor sets each section's row and column section number
(rsm_multi_section.cc:93); RsmRpPlusGrid doesn't override the setters, so
RsmBase's default throws "Not Implemented" (rsm_base.h:82). The question
is only whether the failure is a clear error at once (fine: the RSM TRE
has no way to write a polynomial plus grid section) or something later.

Printed: what RsmMultiSection(..., RsmRpPlusGrid(...)) does, and for
comparison RsmRationalPolynomial and RsmGrid prototypes.
"""

import geocal

protos = {
    "RsmRationalPolynomial": geocal.RsmRationalPolynomial(2, 2, 2, 2, 2, 2),
    "RsmGrid": geocal.RsmGrid(10, 10, 3),
    "RsmRpPlusGrid": geocal.RsmRpPlusGrid(
        geocal.RsmRationalPolynomial(2, 2, 2, 2, 2, 2), geocal.RsmGrid(10, 10, 3)
    ),
}
for name, p in protos.items():
    try:
        r = geocal.RsmMultiSection(1000, 1000, 2, 2, p)
        print(f"{name}: made, {type(r.section(0, 0)).__name__} sections")
    except Exception as e:  # noqa: BLE001
        print(f"{name}: {type(e).__name__}: {e}")
