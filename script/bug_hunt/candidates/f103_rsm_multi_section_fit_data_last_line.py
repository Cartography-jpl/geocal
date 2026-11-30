"""F103: RsmMultiSection.fit_start(Data) loses the last line or sample.

Run: py.sh python candidates/f103_rsm_multi_section_fit_data_last_line.py

The constructor keeps nline_sec = Nline / Nrow_section as a double.
fit_start(Data) (the python parallel fit: fit_start, then fit_section for
each section) gets the image size back with
static_cast<int>(nline_sec * sec.rows()) - 1 (rsm_multi_section.cc:284,
:286), a truncation: for many sizes Nline / n * n is just under Nline in
floating point, so max_line is Nline - 2. read_tre_string does the same
sum with floor(x + 0.5) (:570) and clone() truncates too
(rsm_multi_section.h:22).

Printed first: how many (Nline, Nrow_section) pairs truncate, for Nline
up to 20000 and 2 to 12 sections (only 7 and 11 sections do, of those;
13, 14, 15, 19 and more do too). Then for the first such image of 300
lines or more with at most 7 sections: max_line and
max_sample after fit() with the image ground connection, after
fit_start(Data) and fit_section, and after fit_data(Data, ...); and what
Rsm.image_coordinate says for a point on the last line.
Expected: max_line = Nline - 1 and the last line valid in all three.
"""

import geocal

bad = [(n, k) for n in range(1, 20001) for k in range(2, 13) if int(n / k * k) != n]
print(f"{len(bad)} of {20000 * 11} (Nline, sections) pairs truncate, e.g.", bad[:8])
NL, NSEC = next((n, k) for n, k in bad if n >= 300 and k <= 7)
NS = NL
print(f"image used: {NL} lines, {NS} samples, {NSEC} x {NSEC} sections")

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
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
print("igc size", igc.number_line, igc.number_sample)
H0, H1 = 0.0, 1000.0
conv = geocal.GeodeticRadianConverter()


def make():
    proto = geocal.RsmRationalPolynomial(2, 2, 2, 1, 1, 1, -1, -1, 10, 10, 5, 0)
    ms = geocal.RsmMultiSection(NL, NS, NSEC, NSEC, proto)
    return geocal.Rsm(ms, conv), ms


def report(name, rsm, ms):
    last = ms.section(NSEC - 1, NSEC - 1)
    gp = igc.ground_coordinate_approx_height(
        geocal.ImageCoordinate(NL - 1, NS - 1), 500.0
    )
    ic, valid = rsm.image_coordinate(gp)
    print(
        f"{name:34s} max_line {ms.max_line} (expected {NL - 1}), max_sample"
        f" {ms.max_sample} (expected {NS - 1}); last section line"
        f" {last.min_line} to {last.max_line}; point at ({NL - 1}, {NS - 1}):"
        f" ({ic.line:.3f}, {ic.sample:.3f}) in_valid_range {valid}"
    )


rsm, ms = make()
rsm.fit(igc, H0, H1)
report("fit(igc)", rsm, ms)

rsm, ms = make()
data = rsm.generate_data(igc, H0, H1, 60, 60, 5, 0)
ms.fit_start(data)
for i in range(NSEC):
    for j in range(NSEC):
        ms.fit_section(i, j, data)
report("fit_start(Data), fit_section", rsm, ms)

rsm, ms = make()
rsm.fit_data(data, NL, NS)
report("Rsm.fit_data(Data, Nline, Nsamp)", rsm, ms)

ms2 = geocal.RsmMultiSection.read_tre_string(ms.tre_string())
print(f"read_tre_string: max_line {ms2.max_line}, max_sample {ms2.max_sample}")
c = ms.clone()
print(
    f"clone(): number_line_per_section {c.number_line_per_section!r} against"
    f" {ms.number_line_per_section!r}"
)
