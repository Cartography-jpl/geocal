"""Finding 74: writing to a VicarRasterImage opened with UPDATE raises, and
the process then aborts when the object is destroyed.

The write is refused ("file access must by WRITE, not UPDATE or READ"),
which python can catch. But the refused tile stays marked as changed, so
the destructor tries to write it again, the exception leaves a destructor
and the process ends with std::terminate (SIGABRT). The same with READ.
Run with one argument, UPDATE or READ; the exit status is -6.
"""

import sys

import geocal

acc = getattr(geocal.VicarFile, sys.argv[1] if len(sys.argv) > 1 else "UPDATE")
f = geocal.VicarRasterImage("f74.img", "BYTE", 10, 10)
f.write(0, 0, 1)
f.close()
f = geocal.VicarRasterImage("f74.img", 1, acc)
try:
    f.write(0, 0, 5)
    print("write accepted")
except RuntimeError as e:
    print("write refused:", e)
print("deleting the object")
del f
print("still alive")
