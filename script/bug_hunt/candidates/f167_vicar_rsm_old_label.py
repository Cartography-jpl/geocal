"""Candidate F167: VicarFile::rsm deletes the label of the other RSM file
kind with the key and the property swapped, so the old label stays.

Run: py.sh python candidates/f167_vicar_rsm_old_label.py

VicarFile::rsm(R, RSM_XML_FILE) means to delete the RSM_NITF_FILE label of
the GEOTIFF property (and RSM_NITF_FILE the RSM_XML_FILE label) before it
writes its own (vicar_file.cc:1014, :1002). The call is

    zldel(unit, "PROPERTY", "GEOTIFF", "PROPERTY", "RSM_NITF_FILE")

which asks for the key GEOTIFF in a property called RSM_NITF_FILE; every
other zldel in the file is zldel(unit, "PROPERTY", key, "PROPERTY", prop)
(label_delete, :611). The answer NO_SUCH_PROPERTY is accepted, so nothing
is deleted and nothing is said. note_label_delete then removes the label
from VicarFile's own list, so the object that wrote it doesn't see it.
igc_glas_gfm (:1058, :1070) has the same call.

Both readers (VicarFile::rsm, VicarLiteFile::rsm) take RSM_NITF_FILE first
when the file has both. So a file that had an RSM written as NITF and then
gets a new RSM written as XML gives back the OLD RSM once it is reopened.

Shown: the labels in the file after each step, and the RSM read back
(its line offset, which differs between the two RSMs we write).
Right answer: after set_rsm(rsm2, RSM_XML_FILE) the file reads rsm2.
"""

import os
import tempfile

import geocal
import numpy as np


def make_rsm(line_offset):
    r = geocal.Rpc()
    r.rpc_type = geocal.Rpc.RPC_B
    r.line_offset, r.line_scale = line_offset, 50
    r.sample_offset, r.sample_scale = 50, 50
    r.latitude_offset, r.latitude_scale = 35, 0.1
    r.longitude_offset, r.longitude_scale = -118, 0.1
    r.height_offset, r.height_scale = 100, 500
    ln = [0.0] * 20
    sn = [0.0] * 20
    ld = [0.0] * 20
    sd = [0.0] * 20
    ln[2], sn[1], ld[0], sd[0] = -1.0, 1.0, 1.0, 1.0
    r.line_numerator, r.line_denominator = ln, ld
    r.sample_numerator, r.sample_denominator = sn, sd
    igc = geocal.RpcImageGroundConnection(
        r, geocal.SimpleDem(), geocal.MemoryRasterImage(100, 100, 0)
    )
    rp = geocal.RsmRationalPolynomial(2, 2, 2, 2, 2, 2, 2, 2)
    conv = geocal.GeodeticRadianConverter()
    rp.fit(igc, conv, -400, 600, 0, 100, 0, 100)
    rsm = geocal.Rsm(rp, conv)
    rsm.fill_in_ground_domain_vertex(igc, -400, 600)
    return rsm, igc


def ic_of(rsm, igc):
    """Image line of the ground point of pixel (10, 10) of the RPC that
    made rsm1, through rsm."""
    g = igc.ground_coordinate(geocal.ImageCoordinate(10, 10))
    return rsm.image_coordinate(g)[0].line


def labels(fname):
    lst = geocal.VicarFile(fname).label_list()
    return [k for k in ("RSM_NITF_FILE", "RSM_XML_FILE") if "GEOTIFF " + k in lst]


rsm1, igc1 = make_rsm(50)
rsm2, _ = make_rsm(60)
print(
    f"rsm1 puts the test point at line {ic_of(rsm1, igc1):.3f}, "
    f"rsm2 at line {ic_of(rsm2, igc1):.3f}"
)
with tempfile.TemporaryDirectory() as d:
    for first, second in (
        (geocal.VicarFile.RSM_NITF_FILE, geocal.VicarFile.RSM_XML_FILE),
        (geocal.VicarFile.RSM_XML_FILE, geocal.VicarFile.RSM_NITF_FILE),
    ):
        fname = os.path.join(d, f"f{int(first)}.img")
        f = geocal.VicarRasterImage(fname, "BYTE", 100, 100)
        f.write(0, 0, np.zeros((100, 100), dtype=np.int32))
        f.set_rsm(rsm1, first)
        f.close()
        print(f"set rsm1 as {first.name}: labels in the file {labels(fname)}")
        f = geocal.VicarRasterImage(fname, 1, geocal.VicarFile.UPDATE)
        f.set_rsm(rsm2, second)
        same = "GEOTIFF " + first.name in f.vicar_file.label_list()
        f.close()
        print(
            f"  then rsm2 as {second.name}: labels in the file {labels(fname)}"
            f" (the object that wrote it says it has {first.name}: {same})"
        )
        for name, img in (
            ("VicarRasterImage", geocal.VicarRasterImage(fname)),
            ("VicarLiteRasterImage", geocal.VicarLiteRasterImage(fname)),
        ):
            line = ic_of(img.rsm, igc1)
            which = "rsm2" if abs(line - ic_of(rsm2, igc1)) < 1e-3 else "rsm1"
            print(
                f"  {name:20s} reads an RSM putting it at line {line:.3f}: "
                f"{which} (right: rsm2)"
            )
