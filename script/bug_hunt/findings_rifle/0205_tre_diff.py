"""Finding 205: RSMIDA/RSMPCA fields of geocal's fitted RP RSM (rsm_rp.ntf from
rsm_fit_msp_compare.py, which MSP refuses) next to NGA's i_6130a (accepted)."""
import sys, pynitf, geocal  # noqa: F401
def tres(fn):
    seg = pynitf.NitfFile(fn).image_segment[0]
    return {t.tre_tag: t for t in seg.tre_list if t.tre_tag in ("RSMIDA", "RSMPCA")}
a, b = tres("/bigdata/smyth/SampleRsm/i_6130a.ntf"), tres("rsm_rp.ntf")
for tag in sys.argv[1:] or ("RSMIDA", "RSMPCA"):
    sa, sb = str(a[tag]).splitlines(), str(b[tag]).splitlines()
    print("=====", tag)
    for la, lb in zip(sa, sb):
        print(f"{la[:75]:75} | {lb[:75]}")
