"""F104: what Rsm.fit puts in the RsmId: the full image size and the ground domain.

Run: py.sh python candidates/f104_rsm_ground_domain_full_size.py

(a) Rsm::fill_in_ground_domain_vertex sets
rid->full_number_line(rp->max_line()) and full_number_sample(rp->max_sample())
(rsm.cc:695, :696 and :762, :763). max_line is the last line, number_line - 1
(Rsm::fit passes Igc.number_line() - 1, and rsm_base.h:164 says the range is
inclusive), so the full image size written to RSMIDA (FULLR, FULLC, "number
of rows/columns in the full image") is one short. Printed: the image size,
min/max line and full_number_line, and the characters of the TRE.

(b) The same function ends with a check that the image's corners at 10
heights are inside the ground domain just made, and falls back to the
bounding box of the RSM if one isn't. The corners are meant to be half a
pixel inside the image: iclist2 is made for that at rsm.cc:706, but the
third and fourth points are appended to iclist (:709, :710, not iclist2)
and the loop at :715 reads iclist[0..3], the exact corners the domain was
built from. Those lie on the faces of the domain, so in_ground_domain
there is decided by round off. Printed: whether the RsmId ended up with
the bounding box; then, with the domain the function builds from the image
before that check (rebuilt here in python the way rsm.cc:599 to :694 does
it, and put in the RsmId), how many of the exact corners and of the half
pixel inset corners at the 10 heights RsmId.in_ground_domain calls outside.
Expected: the inset corners are all inside, so no fall back.

(c) For a LocalRcConverter the top and bottom of that domain are made with
LocalZDem(lconv, min_z) (rsm.cc:628, :629), and LocalZDem's constructor
takes "int Z" (local_rectangular_coordinate.h:164): the z is truncated to
a whole number, so the top of the domain is up to 1 m below max_z and the
corners at the top height are outside it. Both variants are printed.
In python LocalZDem(conv, 100.5) is a TypeError.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
NL, NS = 300, 256
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    NS,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, NS / 2),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * (NL - 1), 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(NL, NS)
)
H0, H1 = 100.3, 900.7


def xyz(conv, gp):
    return np.array(conv.convert_to_coordinate(gp))


for cname, conv in (
    ("GeodeticRadianConverter", geocal.GeodeticRadianConverter()),
    ("LocalRcConverter", geocal.LocalRcConverter(geocal.LocalRcParameter(igc))),
):
    rsm = geocal.Rsm(geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3), conv)
    rsm.fit(igc, H0, H1)
    rid = rsm.rsm_id
    b = rsm.rsm_base
    print(f"--- {cname}")
    print(
        f"(a) image {igc.number_line} x {igc.number_sample}; rsm_id line"
        f" {rid.min_line} to {rid.max_line}, sample {rid.min_sample} to"
        f" {rid.max_sample}; full_number_line {rid.full_number_line}"
        f" (expected {igc.number_line}), full_number_sample"
        f" {rid.full_number_sample} (expected {igc.number_sample})"
    )
    s = rid.tre_string()
    # FULLR, FULLC, MINR, MAXR, MINC, MAXC are the 6 fields of 8 before
    # the last 21 fields of 21 characters
    f = s[-(21 * 21 + 48) : -(21 * 21)]
    print(
        "    RSMIDA FULLR FULLC MINR MAXR MINC MAXC:",
        [f[i : i + 8] for i in range(0, 48, 8)],
    )
    v = np.array([xyz(conv, g) for g in rid.ground_domain_vertex])
    box = np.array(
        [
            [x, y, z]
            for z in (b.min_z, b.max_z)
            for y in (b.min_y, b.max_y)
            for x in (b.min_x, b.max_x)
        ]
    )
    is_box = np.allclose(v, box, rtol=1e-12, atol=1e-9)
    print(
        f"(b) the ground domain of the RsmId is the bounding box of the RSM: {is_box}"
    )
    # The domain as rsm.cc:599 to :694 builds it
    corner = [(0, 0), (NL - 1, 0), (NL - 1, NS - 1), (0, NS - 1)]

    def at_height(c, h, conv=conv):
        return xyz(
            conv, igc.ground_coordinate_approx_height(geocal.ImageCoordinate(*c), h)
        )

    zl = [at_height(c, h)[2] for h in (H0, H1) for c in corner]
    min_z, max_z = max(min(zl), b.min_z), min(max(zl), b.max_z)

    def at_z(c, z, cname=cname):
        """The point of the pixel's ray at z of the converter. The ray is a
        straight line, so for the local rectangular system this is exact."""
        p0, p1 = at_height(c, H0), at_height(c, H1)
        if cname == "LocalRcConverter":
            return p0 + (p1 - p0) * (z - p0[2]) / (p1[2] - p0[2])
        return at_height(c, z)

    variant = [("as intended", min_z, max_z)]
    if cname == "LocalRcConverter":
        # LocalZDem(Cconv, int Z): rsm.cc:628 passes the double
        variant.append(("as built, z truncated by LocalZDem", int(min_z), int(max_z)))
    for vname, z0, z1 in variant:
        bot = [at_z(c, z0) for c in corner]
        top = [at_z(c, z1) for c in corner]
        pt = [0, 1, 2, 3]
        if not np.cross(bot[1] - bot[0], bot[3] - bot[0])[2] < 0:
            pt[1], pt[3] = pt[3], pt[1]
        for _ in range(5):
            if not (bot[pt[0]][1] > bot[pt[1]][1] or bot[pt[0]][0] > bot[pt[3]][0]):
                break
            pt = pt[1:] + pt[:1]
        pt2 = [pt[0], pt[3], pt[1], pt[2]]
        rid.ground_domain_vertex = [
            conv.convert_from_coordinate(*p[k]) for p in (bot, top) for k in pt2
        ]
        print(
            f"    domain from the image corners ({vname}, z {float(z0)!r} to {float(z1)!r})"
            " put in the RsmId:"
        )
        for nm, d in (
            ("exact corners (what is checked)", 0.0),
            ("half pixel inside (the comment)", 0.5),
        ):
            n_out = 0
            n = 0
            for h in np.linspace(H0, H1, 10):
                for ln, smp in (
                    (d, d),
                    (NL - 1 - d, d),
                    (NL - 1 - d, NS - 1 - d),
                    (d, NS - 1 - d),
                ):
                    gp = igc.ground_coordinate_approx_height(
                        geocal.ImageCoordinate(ln, smp), h
                    )
                    n += 1
                    if not rid.in_ground_domain(gp):
                        n_out += 1
            print(f"      {nm}: {n_out} of {n} points outside")

conv = geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
print("--- (c) LocalZDem")
print("LocalZDem(conv, 100).z =", geocal.LocalZDem(conv, 100).z)
try:
    print("LocalZDem(conv, 100.5).z =", geocal.LocalZDem(conv, 100.5).z)
except TypeError as e:
    print("LocalZDem(conv, 100.5): TypeError:", str(e).split("\n")[1].strip())
