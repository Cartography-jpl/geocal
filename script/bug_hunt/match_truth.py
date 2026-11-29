"""Step F4b.1: the image matchers against a shift that is known.

Usage: py.sh python match_truth.py [matcher ...]         (results on stdout)

The reference image is a sum of 60 plane waves of equal strength (wavelengths
4 to 24 pixels, so there is texture inside a 9 pixel template; BH_SMOOTH=1
gives 6 to 60 with the long ones stronger, a scene with little texture at
that size), so its value at any real line and sample is exact, and the "new" image
is the same function moved by (dl, ds), turned by a small angle or scaled:
the place in the new image of a point of the reference is known with no
interpolation. Images are stored as integers over a range of values (8 bit,
11 bit, 16 bit, 30 bit), with and without noise.

For each matcher, range and movement, 25 points are matched with the first
guess at the true place rounded to a pixel, and again with the guess up to
2 pixels off. A line per case:

  ok     matches that report success
  err    the largest and the root mean square distance (pixels) between the
         place returned and the true one, over the successes
  sig    the median uncertainty the matcher reports
  WRONG  a success more than 5 times its reported uncertainty and more than
         0.3 pixel from the truth (the count)
  guess  with the guess off: how many successes are nearer to the guess
         than to the truth (the matcher gave the guess back)

Then the cases with no answer: a flat image and pure noise (success there is
WRONG), points at the edge of the image (an exception other than a failure
reported is WRONG), and a mask over the point.
"""

import os
import subprocess
import sys

import numpy as np

N = 300
if os.environ.get("BH_VERSION") == "1.28":
    sys.modules.setdefault("geocal", __import__("geocal_swig"))
RANGES = {"8bit": 255, "11bit": 2047, "16bit": 65535, "30bit": 2**30 - 1}
MOVES = [
    ("none", 0.0, 0.0, 0.0, 1.0),
    ("line+1", 1.0, 0.0, 0.0, 1.0),
    ("sample+1", 0.0, 1.0, 0.0, 1.0),
    ("3,-2", 3.0, -2.0, 0.0, 1.0),
    ("line+0.5", 0.5, 0.0, 0.0, 1.0),
    ("sample+0.5", 0.0, 0.5, 0.0, 1.0),
    ("0.25,-0.3", 0.25, -0.3, 0.0, 1.0),
    ("2.4,1.7", 2.4, 1.7, 0.0, 1.0),
    ("-4.6,5.3", -4.6, 5.3, 0.0, 1.0),
    ("turn 1 deg", 0.3, 0.2, 1.0, 1.0),
    ("scale 1.02", 0.3, 0.2, 0.0, 1.02),
]


class Scene:
    """A function of (line, sample) known everywhere."""

    def __init__(self, seed=1):
        r = np.random.default_rng(seed)
        if os.environ.get("BH_SMOOTH"):
            wl = r.uniform(6, 60, 40)
            self.a = r.uniform(0.3, 1.0, 40) * wl**0.5
        else:
            wl = r.uniform(4, 24, 60)
            self.a = np.ones(60)
        n = len(wl)
        ang = r.uniform(0, 2 * np.pi, n)
        self.u = np.cos(ang) / wl
        self.v = np.sin(ang) / wl
        self.ph = r.uniform(0, 2 * np.pi, n)

    def value(self, line, samp):
        t = 2 * np.pi * (line[..., None] * self.u + samp[..., None] * self.v) + self.ph
        return (self.a * np.cos(t)).sum(-1)


def new_to_scene(line, samp, mv):
    """The scene place a pixel of the new image shows."""
    _, dl, ds, deg, sc = mv
    c = (N - 1) / 2
    th = np.radians(deg)
    x, y = (line - dl - c) / sc, (samp - ds - c) / sc
    return c + np.cos(th) * x + np.sin(th) * y, c - np.sin(th) * x + np.cos(th) * y


def scene_to_new(line, samp, mv):
    _, dl, ds, deg, sc = mv
    c = (N - 1) / 2
    th = np.radians(deg)
    x, y = line - c, samp - c
    return (
        c + dl + sc * (np.cos(th) * x - np.sin(th) * y),
        c + ds + sc * (np.sin(th) * x + np.cos(th) * y),
    )


def to_image(v, top, noise, rng):
    import geocal

    amp = 3.2 * np.sqrt((Scene().a ** 2).sum() / 2)
    d = (v / amp + 1) / 2
    if noise:
        d = d + rng.normal(0, noise, d.shape)
    d = np.clip(np.rint(d * top), 0, top).astype(np.int32)
    img = geocal.MemoryRasterImage(d.shape[0], d.shape[1])
    img.write(0, 0, d)
    return img


def matchers():
    import geocal

    return {
        "CcorrMatcher": geocal.CcorrMatcher,
        "LsmMatcher": geocal.LsmMatcher,
        "CcorrLsmMatcher": geocal.CcorrLsmMatcher,
        "PhaseCorrelationMatcher": geocal.PhaseCorrelationMatcher,
        "PhaseCorrelationMatcher64": lambda: geocal.PhaseCorrelationMatcher(32, 64),
    }


def one_case(m, ref, new, mv, guess_off, rng):
    import geocal

    pts = [(float(a), float(b)) for a in range(60, 241, 45) for b in range(60, 241, 45)]
    err, sig, nok, wrong, exc, isguess = [], [], 0, 0, {}, 0
    for ln, sm in pts:
        tl, ts = scene_to_new(ln, sm, mv)
        g = (round(float(tl)), round(float(ts)))
        if guess_off:
            g = (g[0] + rng.integers(-2, 3), g[1] + rng.integers(-2, 3))
        try:
            ic, lsig, ssig, ok, _ = m.match(
                ref,
                new,
                geocal.ImageCoordinate(ln, sm),
                geocal.ImageCoordinate(float(g[0]), float(g[1])),
            )
        except Exception as e:  # noqa: BLE001  every exception is a result
            k = f"{type(e).__name__}: {str(e).strip().splitlines()[-1][:80]}"
            exc[k] = exc.get(k, 0) + 1
            continue
        if not ok:
            continue
        nok += 1
        e = float(np.hypot(ic.line - tl, ic.sample - ts))
        s = float(np.hypot(lsig, ssig))
        err.append(e)
        sig.append(s)
        if e > 0.3 and e > 5 * s:
            wrong += 1
        if guess_off and np.hypot(ic.line - g[0], ic.sample - g[1]) < e:
            isguess += 1
    return len(pts), nok, err, sig, wrong, exc, isguess


def run(name):
    import geocal

    m = matchers()[name]()
    sc = Scene()
    rng = np.random.default_rng(7)
    ll, ss = np.meshgrid(
        np.arange(N, dtype=float), np.arange(N, dtype=float), indexing="ij"
    )
    base = sc.value(ll, ss)
    print(f"== {name}: {str(m).strip().splitlines()[0][:100]}")
    for rname, top in RANGES.items():
        for noise in (0.0, 0.02):
            ref = to_image(base, top, noise, rng)
            for mv in MOVES:
                nv = sc.value(*new_to_scene(ll, ss, mv))
                new = to_image(nv, top, noise, rng)
                for goff in (False, True):
                    n, nok, err, sig, wrong, exc, isg = one_case(
                        m, ref, new, mv, goff, rng
                    )
                    e = (
                        f"err max {max(err):6.3f} rms {np.sqrt(np.mean(np.square(err))):6.3f}"
                        f" sig {np.median(sig):6.3f}"
                        if err
                        else "err      -                 "
                    )
                    flag = f"  WRONG {wrong}" if wrong else ""
                    if isg:
                        flag += f"  guess {isg}"
                    x = f"  EXC {exc}" if exc else ""
                    print(
                        f"  {rname:6} noise {noise:4} {mv[0]:11} guess "
                        f"{'off  ' if goff else 'right'} ok {nok:2}/{n} {e}{flag}{x}",
                        flush=True,
                    )
    # Nothing to match.
    flat = geocal.MemoryRasterImage(N, N)
    flat.write(0, 0, np.full((N, N), 100, dtype=np.int32))
    a = to_image(rng.normal(0, 3, (N, N)), 2047, 0, rng)
    b = to_image(rng.normal(0, 3, (N, N)), 2047, 0, rng)
    ref = to_image(base, 2047, 0, rng)
    for label, r, nw in (
        ("flat, flat", flat, flat),
        ("scene, flat", ref, flat),
        ("noise, other noise", a, b),
    ):
        n, nok, err, _, _, exc, _ = one_case(m, r, nw, MOVES[0], False, rng)
        print(
            f"  no answer: {label:20} ok {nok}/{n}"
            + ("  WRONG (success with nothing to match)" if nok else "")
            + (f"  EXC {exc}" if exc else "")
        )
    # The edge of the image.
    for ln, sm in (
        (0, 0),
        (0, 150),
        (150, 0),
        (N - 1, N - 1),
        (3, 3),
        (N - 4, 150),
        (-5, 150),
        (N + 5, 150),
    ):
        try:
            ic, _, _, ok, diag = m.match(
                ref, ref, geocal.ImageCoordinate(ln, sm), geocal.ImageCoordinate(ln, sm)
            )
            e = np.hypot(ic.line - ln, ic.sample - sm) if ok else 0
            r = f"success {ok} diagnostic {diag}" + (f" err {e:.3f}" if ok else "")
            if ok and e > 0.3:
                r += "  WRONG"
        except Exception as e:  # noqa: BLE001
            r = f"{type(e).__name__}: {str(e).strip().splitlines()[-1][:100]}"
        print(f"  edge ({ln}, {sm}): {r}")
    # A mask over the point, in either image.
    mask = geocal.MemoryRasterImage(N, N)
    # ImageMaskImage: a pixel is masked where the image has the mask value, 0.
    d = np.ones((N, N), dtype=np.int32)
    d[145:156, 145:156] = 0
    mask.write(0, 0, d)
    mk = geocal.ImageMaskImage(mask)
    none = geocal.CombinedImageMask()
    p = geocal.ImageCoordinate(150, 150)
    for label, m1, m2 in (
        ("reference", mk, none),
        ("new", none, mk),
        ("neither", none, none),
    ):
        try:
            ic, _, _, ok, diag = m.match_mask(ref, m1, ref, m2, p, p)
            r = f"success {ok} diagnostic {diag}"
            if ok and label != "neither":
                r += "  WRONG (a masked point matched)"
            if not ok and label == "neither":
                r += "  WRONG (no mask, same image, no match)"
        except Exception as e:  # noqa: BLE001
            r = f"{type(e).__name__}: {str(e).strip().splitlines()[-1][:100]}"
        print(f"  mask on {label}: {r}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["--one"]:
        run(a[1])
        sys.exit(0)
    for nm in a or [
        "CcorrMatcher",
        "LsmMatcher",
        "CcorrLsmMatcher",
        "PhaseCorrelationMatcher",
        "PhaseCorrelationMatcher64",
    ]:
        try:
            p = subprocess.run(
                [sys.executable, os.path.abspath(__file__), "--one", nm],
                capture_output=True,
                text=True,
                timeout=3000,
                check=False,
            )
            print(p.stdout, end="")
            if p.returncode:
                print(f"  ENDED with exit {p.returncode}: {p.stderr.strip()[-600:]}")
        except subprocess.TimeoutExpired as e:
            print((e.stdout or b"").decode()[-3000:])
            print(f"  HANG {nm}")
        sys.stdout.flush()
