"""Candidate F257: OgrWrapper takes an Earth coordinate system for Mars when
the name of its GEOGCS contains "mars": EPSG:4732, "Marshall Islands 1960".

Run: py.sh python candidates/f257_ogr_marshall_islands_mars.py
(also py128.sh FILE)

OgrWrapper::init picks the planet by a substring test of the lower case
GEOGCS name against the planet names "earth", "mars", "moon"
(ogr_coordinate.cc:306 to :314: `gname.contains(i.first)`). "marshall
islands 1960" contains "mars", so naif_code is 499 and the transforms go to
the Mars 2000 sphere. The control is EPSG:4326 and EPSG:4258 (ETRS89).
A search of the EPSG geodetic CRS names in the env's proj.db found this one
match (and no "moon").
"""

import geocal

for epsg in (4326, 4258, 4732):
    try:
        w = geocal.OgrWrapper.from_epsg(epsg)
    except Exception as e:  # noqa: BLE001
        print(f"EPSG:{epsg}: {type(e).__name__}: {str(e).splitlines()[0][:120]}")
        continue
    print(f"EPSG:{epsg} {w.geogcs_name!r}: naif_code {w.naif_code}")
    try:
        c = geocal.OgrCoordinate(w, 169.0, 7.0, 0.0)
        print(
            f"   OgrCoordinate(169, 7, 0): lat {c.latitude:.6f} lon "
            f"{c.longitude:.6f} h {c.height_reference_surface:.3f}; "
            f"convert_to_cf {type(c.convert_to_cf()).__name__}"
        )
    except Exception as e:  # noqa: BLE001
        print(f"   OgrCoordinate: {type(e).__name__}: {str(e).splitlines()[0][:120]}")
    try:
        g = geocal.Geodetic(7.0, 169.0, 0.0)
        c2 = geocal.OgrCoordinate(w, g)
        print(f"   from Geodetic(7, 169): x {c2.x:.6f} y {c2.y:.6f}")
    except Exception as e:  # noqa: BLE001
        print(f"   from Geodetic: {type(e).__name__}: {str(e).splitlines()[0][:120]}")
print("expected: EPSG:4732 is an Earth datum (naif_code 399); 169, 7 is about")
print("lat 7, lon 169 within a few hundred metres of WGS84")
