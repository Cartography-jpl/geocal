"""Finding 204: the image subheader and the TREs of the two WV2 files, side by side, differing lines only."""
import pynitf, geocal  # noqa: F401
d = "/bigdata/smyth/OlderStuff/CloudDataRaw/"
fs = [d + "10APR30183803-M1BS-052356630010_01_P001.NTF", d + "10AUG01064635-M1BS-052382654060_01_P001.NTF"]
txt = []
for fn in fs:
    seg = pynitf.NitfFile(fn).image_segment[0]
    t = str(seg.subheader).splitlines()
    for tre in seg.tre_list:
        if tre.tre_tag != "RPC00B":
            t += [f"{tre.tre_tag}: {x}" for x in str(tre).splitlines()]
    txt.append(t)
for a, b in zip(*txt):
    if a != b and not any(k in a.lower() for k in ("date", "time", "iid", "title", "igeolo", "nrows", "ncols", "nbpr", "nbpc", "id ", "ftitle", "isorce")):
        print(f"{a.strip()[:70]:70} | {b.strip()[:70]}")
