#! /usr/bin/env python
"""Extract the serialized objects embedded in an ECOSTRESS L1B_GEO_QA file.

ECOSTRESS (ecostress-level1, python/ecostress/l1b_geo_qa_file.py) stores
geocal objects in the /PythonObject group of its L1B_GEO_QA HDF5 file: each
is the boost XML archive of the object (geocal.serialize_write_string),
gzip compressed, in a scalar dataset of HDF5 opaque type. This writes the
bytes of each such dataset, unchanged, as a .xml.gz file. The files in
unit_test_data/golden/ecostress came from this (see the README.md there
and claude_notes/ecostress_golden_archives_plan.md).

    extract_ecostress_archives.py [--list] [--prefix PREFIX] [--match TEXT] qa_file [out_dir]

The file names are PREFIX plus the dataset name in lower case, with "/"
and " " replaced by "_". Datasets that hold an empty string are skipped
(the per pass datasets of collection 3 files are empty when the run did
not use the sba program). --match takes only the datasets whose name
contains TEXT.
"""

from __future__ import annotations

import argparse
import gzip
import re
from pathlib import Path

import h5py


def archives(fname: str) -> list[tuple[str, bytes]]:
    """The (dataset name, gzip bytes) of each non empty archive in a file."""
    found: list[tuple[str, bytes]] = []

    def visit(name: str, obj: h5py.HLObject) -> None:
        if isinstance(obj, h5py.Dataset) and obj.dtype.kind == "V":
            data = bytes(obj[()])
            if gzip.decompress(data):
                found.append((name, data))

    with h5py.File(fname, "r") as f:
        f["PythonObject"].visititems(visit)
    return found


def describe(data: bytes) -> str:
    """Archive version and the classes named in an archive."""
    xml = gzip.decompress(data)
    ver = re.search(rb'serialization::archive" version="(\d+)"', xml)
    classes: list[str] = []
    for c, v in re.findall(rb'class_name="([^"]*)"[^>]*? version="(\d+)"', xml):
        t = f"{c.decode()} v{int(v)}"
        if t not in classes:
            classes.append(t)
    return (
        f"{len(data)} bytes, {len(xml)} of XML, "
        f"archive version {ver.group(1).decode() if ver else '?'}: "
        + ", ".join(classes)
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("qa_file")
    parser.add_argument("out_dir", nargs="?", default=".")
    parser.add_argument("--list", action="store_true", help="only list")
    parser.add_argument("--prefix", default="", help="start of each file name")
    parser.add_argument("--match", default="", help="only datasets containing this")
    args = parser.parse_args()
    for name, data in archives(args.qa_file):
        if args.match not in name:
            continue
        out = args.prefix + re.sub(r"[/ ]", "_", name).lower() + ".xml.gz"
        print(f"{name} -> {out}: {describe(data)}")
        if not args.list:
            (Path(args.out_dir) / out).write_bytes(data)


if __name__ == "__main__":
    main()
