"""MspiCamera.ypr set then get gives different angles in the oracle run. Same rotation?"""
import sys; sys.path.insert(0, "/ssdata/smyth/geocal-repo/script/bug_hunt")
import numpy as np, factory
from geocal import ImageCoordinate, FrameCoordinate
for o in factory.instances("MspiCamera")[:2]:
    c = o[1] if isinstance(o, tuple) else o
    y0 = np.array(c.ypr)
    print("ypr", y0)
    fc = FrameCoordinate(0, 100)
    lv0 = c.sc_look_vector(fc, 0).look_vector
    c.ypr = y0
    y1 = np.array(c.ypr)
    lv1 = c.sc_look_vector(fc, 0).look_vector
    print("  after c.ypr = ypr:", y1, "look vector change", max(abs(a - b) for a, b in zip(lv0, lv1)))
