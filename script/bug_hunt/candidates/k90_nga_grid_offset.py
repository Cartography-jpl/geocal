"""Candidate K90: NGA's grid RSM sample i_6130e can't be read; finding 202 is
one of two reasons.

Run: py.sh python candidates/k90_nga_grid_offset.py
(/data2/smythdata/SampleRsm on frenchpeas, /bigdata/smyth/SampleRsm on rifle,
or $BH_SAMPLERSM.)

Finding 202: NGA's i_6130e (case 5, rational polynomial plus a 3 section
grid) has RSMGGA initial x offsets of -1 to -12 per plane, which STDI-0002
allows, and RsmGrid::read_tre_string refuses any nonzero offset
(rsm_grid.cc:833 to :842). pynitf then keeps the TRE as TreUnknown and
geocal_nitf_rsm.py raises a bare AttributeError.

The same sections also have a different number of x and y points in each
plane (12 x 29, 13 x 29, 13 x 28, ...), and read_tre_string refuses that too
("We don't currently support variable x/y size", rsm_grid.cc:858 to :867).
So a fix of the offset check alone still can't read the file.

A third obstacle comes after both: i_6130e is a polynomial plus a
multi-section grid, and RsmRpPlusGrid takes only a single RsmGrid
(rsm_rp_plus_grid.h:15), so geocal_nitf_rsm.py:289 would raise TypeError
(printed by k91). The grids themselves would then be evaluated with geocal's
3 point interpolation, not the INTORD 3 they ask for (k91).

Printed, for i_6130e:
1. what reading it through pynitf gives (the bare AttributeError);
2. per RSMGGA: the offsets and point counts per plane, and what
   RsmGrid.read_tre_string says about the TRE as written;
3. the same with only the offsets set to +000 (not the same grid: just to
   show the next refusal);
4. the same TRE rewritten as the equivalent grid geocal can hold (initial
   x moved to the smallest offset, every plane padded with blank values to
   one size; rsm_samples_independent.pad_grid_tre): read_tre_string accepts
   it, and the value at one point against an independent numpy evaluation of
   the TRE as written (cubic, INTORD 3; geocal's own interpolation is k91).
When the Phase 11 fix is in, step 2 should read every section, and step 4's
value is what it should give.
"""

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

import geocal
import pynitf
import rsm_samples_independent as ind

fn = os.path.join(ind.SRC, "i_6130e.ntf")
print("file:", fn)

print("\n1. pynitf + geocal_nitf_rsm:")
try:
    rsm = pynitf.NitfFile(fn).image_segment[0].rsm
    print("   read, rsm =", type(rsm).__name__)
except Exception as e:  # noqa: BLE001
    print(f"   {type(e).__name__}: {e!r}")


def try_read(s: str) -> str:
    try:
        geocal.RsmGrid.read_tre_string(s)
        return "read OK"
    except Exception as e:  # noqa: BLE001
        return f"{type(e).__name__}: " + " | ".join(str(e).strip().splitlines())


tres = ind.read_tres(fn)
for s in (s for t, s in tres if t == "RSMGGA"):
    gr = ind.Grid(s)
    sizes = [p[0].shape for p in gr.planes]
    print(
        f"\n   RSMGGA section ({gr.rsn},{gr.csn}): INTORD {gr.intord}, {gr.npln} planes"
    )
    print("   x offsets per plane:", gr.xoff)
    print("   points per plane (x, y):", " ".join(f"{a}x{b}" for a, b in sizes))
    print("2. as written:      ", try_read(s))
    print("3. offsets zeroed:  ", try_read(ind.pad_grid_tre(s, zero_offsets_only=True)))
    p = ind.pad_grid_tre(s)
    print("4. padded:          ", try_read(p))
    g = geocal.RsmGrid.read_tre_string(p)
    x = gr.x0 + 4.3 * gr.dx
    y = gr.y0 + 12.6 * gr.dy
    z = gr.z0 + 10.45 * gr.dz
    ic = g.image_coordinate(x, y, z)
    v = gr(x, y, z)
    print(
        f"   at x0+4.3dx, y0+12.6dy, z0+10.45dz: geocal (padded) {ic.line:.6f} {ic.sample:.6f},"
        f" independent (as written, cubic) {v[0]:.6f} {v[1]:.6f}"
    )
