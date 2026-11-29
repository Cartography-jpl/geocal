"""Step F7.2: the starting inputs for fuzz_target, from real objects.

Usage: py.sh python fuzz_seeds.py     (writes $BH_WORK/fuzz/corpus/TARGET/)

The same sources as damage.py: the time strings, the TRE and DES strings of
the factory's objects, and the golden archives (XML and binary, the small
ones: a fuzzer makes little progress on a large input).
"""

import hashlib
import os

import damage
import factory

TRE = {
    "RsmId": "tre_id",
    "RsmAdjustableParameterA": "tre_adj_a",
    "RsmAdjustableParameterB": "tre_adj_b",
    "RsmDirectCovarianceA": "tre_dcov_a",
    "RsmIndirectCovarianceB": "tre_icov_b",
    "RsmGrid": "tre_grid",
    "RsmMultiSection": "tre_ms",
    "RsmRationalPolynomial": "tre_rp",
}
DES = {"PosCsephb": "des_pos", "AttCsattb": "des_att"}
ARCHIVE_CAP = 30_000
top = os.path.join(factory.WORK, "fuzz", "corpus")
count = {}


def put(target, data):
    d = os.path.join(top, target)
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, hashlib.sha1(data).hexdigest()[:16]), "wb") as fh:
        fh.write(data)
    count[target] = count.get(target, 0) + 1


for _, _, d in damage.time_sources():
    put("time", d)
    put("time_unix", d)
for label, _, d in damage.tre_sources():
    put(TRE[label.split(".")[0]], d)
for label, _, d in damage.des_sources():
    put(DES[label.split(".")[0]], d)
for _, _, d in damage.archive_sources():
    if len(d) <= ARCHIVE_CAP:
        put("xml", d)
for _, _, d in damage.bin_sources():
    if len(d) <= ARCHIVE_CAP:
        put("bin", d)
print(count)
