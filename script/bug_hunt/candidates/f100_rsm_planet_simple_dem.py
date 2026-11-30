"""F100: Rsm.ground_coordinate with a PlanetocentricConverter and a PlanetSimpleDem.

Run: py.sh python candidates/f100_rsm_planet_simple_dem.py

rsm.cc:196 to :201 has a short cut for a planet: "if(pdem && pconv) return
ground_coordinate_z(Ic, sdem->h())". pdem is the PlanetSimpleDem; sdem is
the dynamic_cast to SimpleDem made at :185, which is null here
(PlanetSimpleDem derives from Dem, not SimpleDem). So the planet short cut
dereferences a null pointer. The same call with a GeodeticRadianConverter
and a SimpleDem (the earth short cut, :194) is printed for comparison, and
the documented result is ground_coordinate_z(ic, h), also printed.

The call that may crash runs in a subprocess.
"""

import subprocess
import sys

import geocal

SETUP = """
import geocal
r = geocal.Rpc()
r.rpc_type = geocal.Rpc.RPC_B
r.line_offset, r.line_scale = 2881, 2921
r.sample_offset, r.sample_scale = 13763, 14238
r.latitude_offset, r.latitude_scale = 35.8606, 0.0209
r.longitude_offset, r.longitude_scale = 44.9534, 0.1239
r.height_offset, r.height_scale = 1017, 634
r.line_numerator = [0.0, 0.0, -1.0] + [0.0] * 17
r.line_denominator = [1.0] + [0.0] * 19
r.sample_numerator = [0.0, 1.0] + [0.0] * 18
r.sample_denominator = [1.0] + [0.0] * 19
rp = geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)
rp.set_rpc_coeff(r)
ic = geocal.ImageCoordinate(1000, 2000)
"""

EARTH = (
    SETUP
    + """
rsm = geocal.Rsm(rp, geocal.GeodeticConverter())
print("earth, SimpleDem(1000):       ", rsm.ground_coordinate(ic, geocal.SimpleDem(1000)))
print("earth, ground_coordinate_z:   ", rsm.ground_coordinate_z(ic, 1000))
"""
)

PLANET = (
    SETUP
    + """
rsm = geocal.Rsm(rp, geocal.PlanetocentricConverter(499))
print("mars, ground_coordinate_z:    ", rsm.ground_coordinate_z(ic, 1000), flush=True)
print("mars, PlanetSimpleDem(1000):  ", rsm.ground_coordinate(ic, geocal.PlanetSimpleDem(1000, 499)))
"""
)

print("geocal", geocal.__file__)
for name, code in (("earth", EARTH), ("planet", PLANET)):
    p = subprocess.run(
        [sys.executable, "-c", code], check=False, capture_output=True, text=True
    )
    out = "\n".join(
        ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln
    )
    print(out)
    print(f"  [{name}: exit status {p.returncode}]")
print(
    "Expected: the planet call returns the same point as ground_coordinate_z"
    " (exit status 0); a negative exit status is a signal (-11 is SIGSEGV)."
)
