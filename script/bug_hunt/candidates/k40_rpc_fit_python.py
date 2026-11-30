"""Candidate K40: Rpc.fit from python (its Blunder argument is std::set<int>&).

Run: py.sh python candidates/k40_rpc_fit_python.py
     py128.sh candidates/k40_rpc_fit_python.py   (1.28)

geocal_rpc_nb.cc:27 binds Rpc::fit directly; Blunder is an output (the
indexes of the points taken as blunders). A python set converts to a
temporary std::set, if at all, so the output can't come back. The question:
can it be called, does the fit happen (it changes the Rpc itself), and is
the blunder list returned anywhere.

Printed: an RPC from generate_rpc, moved by 2 lines (line_offset), then
fit to 30 true points of the image ground connection plus one point 50
lines off: whether fit raises, the line error at a test point before and
after, and what the python set holds afterwards (expected: {30}).
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
)
rpc = geocal.Rpc.generate_rpc(igc, 0, 1000)
rpc.line_offset = rpc.line_offset + 2
gcs, ics = [], []
for i in range(30):
    ln, smp = 8.0 * i + 5, 7.0 * ((i * 7) % 30) + 10
    ic = geocal.ImageCoordinate(ln, smp)
    gcs.append(igc.ground_coordinate_approx_height(ic, 100.0 * (i % 9)))
    ics.append(ic)
gcs.append(igc.ground_coordinate_approx_height(geocal.ImageCoordinate(100, 100), 0))
ics.append(geocal.ImageCoordinate(150, 100))
test_ic = geocal.ImageCoordinate(128, 128)
test_gc = igc.ground_coordinate_approx_height(test_ic, 500)
print(
    f"line error before fit: {rpc.image_coordinate(test_gc).line - test_ic.line:+.4f}"
)
rpc.fit_line_numerator = [True] + [False] * 19
rpc.fit_sample_numerator = [True] + [False] * 19
blunder = set()
for name, arg in (
    ("a set", blunder),
    ("a list", []),
    ("a set, Ic a Vector_ImageCoordinate", None),
):
    try:
        if arg is None:
            rpc.fit(
                gcs,
                geocal.Vector_ImageCoordinate(ics),
                [0.1] * len(ics),
                [0.1] * len(ics),
                blunder,
            )
        else:
            rpc.fit(gcs, ics, [0.1] * len(ics), [0.1] * len(ics), arg)
        print(f"Blunder as {name}: fit returned without error")
    except Exception as e:  # noqa: BLE001
        msg = str(e).splitlines()
        print(f"Blunder as {name}: {type(e).__name__}: {msg[0][:120]}")
        for ln in msg[1:]:
            if "fit(" in ln or "Blunder" in ln:
                print("   ", ln.strip()[:300])
print(
    f"line error after fit:  {rpc.image_coordinate(test_gc).line - test_ic.line:+.4f}"
)
print(f"blunder set afterwards: {blunder}  (expected {{30}})")
