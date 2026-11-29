"""Step F4b.2: the feature detector on corners at known places.

Usage: py.sh python feature_truth.py                     (results on stdout)

Images of bright rectangles on a dark ground (edges sharp, and smoothed over
a pixel), so the corners are known. ForstnerFeatureDetector.interest_point_detect
should put its points on corners and not on straight edges or flat ground;
interest_point_grid should give at most one point per cell, inside the
image and inside its cell. A line per check, WRONG where it isn't so.
"""

import subprocess
import sys

import geocal
import numpy as np


def scene(n, smooth, rng, noise=0.0):
    d = np.full((n, n), 50.0)
    corners = []
    for r0 in range(30, n - 60, 70):
        for c0 in range(30, n - 60, 70):
            h, w = int(rng.integers(20, 40)), int(rng.integers(20, 40))
            d[r0 : r0 + h, c0 : c0 + w] = 200.0
            # A corner of the rectangle, at the meeting point of four pixels.
            corners += [
                (r0 - 0.5, c0 - 0.5),
                (r0 - 0.5, c0 + w - 0.5),
                (r0 + h - 0.5, c0 - 0.5),
                (r0 + h - 0.5, c0 + w - 0.5),
            ]
    if smooth:
        k = np.array([0.25, 0.5, 0.25])
        d = np.apply_along_axis(lambda x: np.convolve(x, k, mode="same"), 0, d)
        d = np.apply_along_axis(lambda x: np.convolve(x, k, mode="same"), 1, d)
    if noise:
        d = d + rng.normal(0, noise, d.shape)
    img = geocal.MemoryRasterImage(n, n)
    img.write(0, 0, np.rint(d).astype(np.int32))
    return img, np.array(corners)


def dist_to(pts, corners):
    return np.sqrt(((pts[:, None, :] - corners[None, :, :]) ** 2).sum(-1))


rng = np.random.default_rng(5)
fd = geocal.ForstnerFeatureDetector()
print(str(fd).strip().splitlines()[0])
for n in (300, 301):
    for smooth in (False, True):
        for noise in (0.0, 3.0):
            img, corners = scene(n, smooth, rng, noise)
            ip = fd.interest_point_detect(img)
            pts = np.array(
                [[p.image_coordinate.line, p.image_coordinate.sample] for p in ip]
            )
            label = f"size {n} {'smooth' if smooth else 'sharp '} noise {noise}:"
            if len(pts) == 0:
                print(label, "no points  WRONG")
                continue
            d = dist_to(pts, corners)
            near = d.min(1)
            found = (d.min(0) < 2.0).sum()
            wt = np.array([p.weight for p in ip])
            best = near[np.argsort(-wt)[: len(corners)]]
            off = pts[near < 2.0] - corners[d.argmin(1)[near < 2.0]]
            print(
                label,
                f"{len(pts)} points; {found}/{len(corners)} corners have a point within 2 pixels;",
                f"of the {len(corners)} points of most weight {int((best < 2.0).sum())} are on a corner;",
                f"points not within 2 pixels of a corner: {int((near >= 2.0).sum())};",
                f"mean offset from the corner ({off[:, 0].mean():+.2f}, {off[:, 1].mean():+.2f})",
                "" if found >= 0.9 * len(corners) else " WRONG (corners missed)",
            )
            inside = (
                (pts[:, 0] >= 0)
                & (pts[:, 0] <= n - 1)
                & (pts[:, 1] >= 0)
                & (pts[:, 1] <= n - 1)
            )
            if not inside.all():
                print("   WRONG: points outside the image:", pts[~inside][:5])
# The grid: one point per cell.
img, corners = scene(300, True, rng)
for nl, ns in ((3, 3), (4, 5), (7, 7), (1, 1)):
    for border in (0, 20):
        what = f"grid {nl} x {ns} border {border}:"
        try:
            g = fd.interest_point_grid(img, nl, ns, border)
        except Exception as e:  # noqa: BLE001  every exception is a result
            print(what, f"{type(e).__name__}: {str(e).splitlines()[-1][:120]}")
            continue
        g = [x for x in g if x is not None]
        p = np.array([[x.line, x.sample] for x in g]) if g else np.zeros((0, 2))
        bad = []
        if len(p) > nl * ns:
            bad.append("more points than cells")
        if len(p) and ((p < border).any() or (p > 299 - border).any()):
            bad.append(f"points in the border or outside: {p.min(0)} to {p.max(0)}")
        if len(p):
            sp = [round((300 - 2 * border) / nl), round((300 - 2 * border) / ns)]
            cell = np.floor((p - border) / sp).astype(int)
            if len({tuple(c) for c in cell}) < len(p):
                bad.append("two points in one cell")
            d = dist_to(p, corners).min(1)
            what += f" {int((d < 2).sum())} of {len(p)} points on a corner"
        else:
            what += " no points"
        print(what, ("WRONG: " + "; ".join(bad)) if bad else "")
# More cells than lines inside the border: a cell with no lines. In a process
# of its own (it is a segmentation fault: blitz::mean of an empty array in
# interest_point_detect; with no border the cells have one line and there
# are no points).
for border in (0, 20):
    r = subprocess.run(
        [
            sys.executable,
            "-c",
            (
                "import geocal\nimg = geocal.MemoryRasterImage(300, 300)\n"
                f"print(len(geocal.ForstnerFeatureDetector().interest_point_grid(img, 300, 1, {border})))"
            ),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    print(
        f"grid 300 x 1 border {border}: exit {r.returncode}",
        r.stdout.strip() + " points" if r.returncode == 0 else " WRONG (a crash)",
    )
