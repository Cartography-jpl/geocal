"""Finding 76: an XML archive that has lost a closing tag ends the process.

The archive of an Ecr is written to a string and one line is taken out:
the closing tag of the object. Reading it should raise. The object is in
fact read, then the archive's destructor finds the stream at its end and
throws, and an exception leaving a destructor is std::terminate: the
process aborts (exit status -6, "terminate called after throwing an
instance of 'boost::archive::archive_exception'"). A file cut off inside
that tag (argument "cut"), as a full disk or an interrupted copy leaves
it, raises as it should.
"""

import sys

import geocal

s = geocal.serialize_write_string(geocal.Ecr(7e6, 1e5, -2e5))
if isinstance(s, bytes):
    s = s.decode()
tag = "</geocal_object>"
i = s.index(tag)
if sys.argv[1:] == ["cut"]:
    bad = s[: i + 5]
else:
    bad = s[:i] + s[i + len(tag) + 1 :]
print("reading", flush=True)
try:
    print("read:", geocal.serialize_read_generic_string(bad), flush=True)
except Exception as e:  # noqa: BLE001
    print("raised:", type(e).__name__, e, flush=True)
