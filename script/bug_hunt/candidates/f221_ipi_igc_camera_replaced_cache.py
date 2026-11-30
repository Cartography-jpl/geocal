"""Candidate F221: IpiImageGroundConnection keeps its look vector cache, and
keeps observing the old camera, when the Ipi's camera is replaced.

Run: py.sh python candidates/f221_ipi_igc_camera_replaced_cache.py

IpiImageGroundConnection observes ipi_->camera() once, in its constructor
(ipi_image_ground_connection.h:47) and clears its cache of spacecraft look
vectors only in notify_update(Camera) (:49). Ipi::camera(Cam) and
Ipi::band(B) (ipi.h:144, :161) just replace the member. So after
igc.ipi.camera = cam2, cf_look_vector_arr still returns the old camera's
look vectors, and changes to cam2 never reach the cache. The cache is keyed
on the number of subpixels only (ipi_image_ground_connection.cc:78), not
the band. cf_look_vector (no cache) uses the new camera.

Oracle: cf_look_vector_lv of the same pixel.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")


def qcam(focal):
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        focal,
        geocal.FrameCoordinate(0, 50),
    )


def ang(a, b):
    a = np.array(a) / np.linalg.norm(a)
    b = np.array(b) / np.linalg.norm(b)
    return np.degrees(np.arccos(min(1.0, float(np.dot(a, b))))) * 3600


tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
ipi = geocal.Ipi(geocal.KeplerOrbit(), qcam(700.0), 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
ic = geocal.ImageCoordinate(10, 0)


def check(label):
    a = igc.cf_look_vector_arr(10, 0, 1, 1)[0, 0, 0, 0, 0, 1, :]
    lv = igc.cf_look_vector_lv(ic).look_vector
    print(f"{label}: cf_look_vector_arr vs cf_look_vector {ang(a, lv):.3f} arcsec")


check("start")
cam2 = qcam(350.0)
igc.ipi.camera = cam2
check("after igc.ipi.camera = camera with focal 350")
cam2.focal_length = 175.0
check("after cam2.focal_length = 175")
print("Right answer: 0 arcsec (one pixel is about 0.6 to 2.4 arcsec here)")
