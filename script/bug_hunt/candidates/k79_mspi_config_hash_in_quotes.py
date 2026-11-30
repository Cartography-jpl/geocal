"""Candidate K79: MspiConfigFile (through IfstreamCs) cuts a value at a
"#" inside quotes.

Run: py.sh python candidates/k79_mspi_config_hash_in_quotes.py

IfstreamCs's CommentFilter (ifstream_cs.cc:26) removes from every "#" to
the end of the line, with no notion of quotes. MspiConfigFile's parser
does know quotes ("value" : key, mspi_config_file.cc:96 and :210), so a
quoted value holding a "#" loses its end and, when the key is on the same
line, its key: the entry is gone or merged into the next one. The class
comment (mspi_config_file.h) says comments "start with a "#" and go to the
end of the line" and says nothing of quotes, so this may be the format.

Shown: a file with "band #1" : name, a plain entry after it, and a path
with a "#". Printed: what each key reads as.
"""

import os
import tempfile

import geocal

txt = """# a comment
"band #1" : name
5 : count
/data/run#3/file.hdf : path
7 : last
"""
with tempfile.TemporaryDirectory() as d:
    fn = os.path.join(d, "c.cfg")
    with open(fn, "w") as fh:
        fh.write(txt)
    c = geocal.MspiConfigFile(fn)
    for k in ("name", "count", "path", "last"):
        if c.have_key(k):
            print(f"{k:6s}: {c.value_string(k)!r}")
        else:
            print(f"{k:6s}: missing")
print("Written: name 'band #1', count '5', path '/data/run#3/file.hdf', last '7'")
