"""Candidate F166: DatumGeoid96.undulation near the poles.

Run: py.sh python candidates/f166_geoid96_poles.py

DatumGeoid96::undulation (datum_geoid96.cc:78, :92) clamps the sample of the
grid coordinate (the date line) and not the line. The grid is 3600 x 7200
pixels of 0.05 degree, pixel is area, so the first row of centres is at
latitude 89.975 and the last at -89.975: closer to a pole than that the line
is outside 0 to 3599 and interpolate() refuses it.

Right answer: a datum has an undulation everywhere on the Earth; at the pole
the EGM96 geoid is 13.61 m (north) and -29.53 m (south), which is what the
first and last rows hold.

Result: raises within 0.025 degree of either pole (lines -0.5 to 0 and
3599 to 3599.5 are refused by RasterImage::interpolate).
"""

import geocal

d = geocal.DatumGeoid96()
img = geocal.VicarLiteRasterImage(d.file_name)
print(
    f"grid {img.number_line} x {img.number_sample}; first row mean "
    f"{img.read_double(0, 0, 1, img.number_sample).mean() * 0.01:.3f} m, last row "
    f"mean {img.read_double(img.number_line - 1, 0, 1, img.number_sample).mean() * 0.01:.3f} m"
)
for lat in (90, 89.99, 89.976, 89.974, 89.9, -89.9, -89.974, -89.976, -89.99, -90):
    try:
        r = f"{d.undulation(geocal.Geodetic(lat, 10.0)):.3f} m"
    except RuntimeError as e:
        m = str(e).split("\n")
        r = "raises: " + " ".join(x.strip() for x in m[:4])[:120]
    print(f"  latitude {lat:8.3f}: {r}")
