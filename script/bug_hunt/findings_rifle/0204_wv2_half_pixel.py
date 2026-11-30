"""Finding 204 (open, likely MSP or file side): two WorldView-2 files with the
same TRE set (PIAIMC, RPC00B, STDIDC, USE00A) and the same IMD version. geocal
reads the RPC00B offsets as written in both. MSP's image_coordinate is +0.5 line
and +0.5 sample from geocal's for 10APR30183803 and equal for 10AUG01064635.
Run: BH_PAM=YES py.sh python rpc_msp_compare.py FILE ... ; or this file."""
from geocal import GdalRasterImage, IgcMsp, ImageCoordinate
for fn in ["/bigdata/smyth/OlderStuff/CloudDataRaw/10APR30183803-M1BS-052356630010_01_P001.NTF",
           "/bigdata/smyth/OlderStuff/CloudDataRaw/10AUG01064635-M1BS-052382654060_01_P001.NTF"]:
    r = GdalRasterImage(fn).rpc
    m = IgcMsp(fn)
    gp = r.ground_coordinate(ImageCoordinate(1000, 1000), r.height_offset)
    a, b = r.image_coordinate(gp), m.image_coordinate(gp)
    print(fn[-35:], "MSP - geocal: line %.4f sample %.4f" % (b.line - a.line, b.sample - a.sample))
