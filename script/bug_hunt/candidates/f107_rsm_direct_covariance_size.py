"""F107: RsmDirectCovarianceA.tre_string writes a covariance its counts don't describe.

Run: py.sh python candidates/f107_rsm_direct_covariance_size.py

tre_string writes NPART, the total number of parameters, as the sum of the
parameter counts given to add_image (rsm_direct_covariance_a.cc:51, :306)
and then the upper triangle of whatever array `covariance` holds (:75),
with no check that the array is NPART x NPART. read_tre_string reads an
NPART x NPART matrix (:156) and does not look at what follows it.

add_image, number_image, image_identifier_i and number_parameter_i are not
bound in python (rsm_direct_covariance_a_nb.cc; nor were they in 1.28's
rsm_direct_covariance_a.i), so from python the image list is always empty
and NPART is always 0: a covariance set from python is written and can't
be read back.

Printed: whether the python class has add_image; then, for an object with
7 active parameters and a 7 x 7 covariance: whether tre_string raises, the
counts in the TRE and the covariance read back. Expected: an error from
tre_string, or the same matrix back.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
)
rsm = geocal.Rsm(
    geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3), geocal.GeodeticRadianConverter()
)
rsm.fit(igc, 0, 1000)


print(
    "RsmDirectCovarianceA has add_image:",
    hasattr(geocal.RsmDirectCovarianceA, "add_image"),
)
d = geocal.RsmDirectCovarianceA(igc, rsm.rsm_id, "", False, True)
cov = np.diag(np.arange(1.0, 8.0))
d.covariance = cov
print(f"{len(d.parameter_name)} active parameters, covariance {cov.shape}")
s = d.tre_string()
print(
    f"tre_string: no error, {len(s)} characters, NPAR NIMGE NPART =",
    s[160:162],
    s[162:165],
    s[165:170],
)
d2 = geocal.RsmDirectCovarianceA.read_tre_string(s)
c2 = d2.covariance
same = c2.shape == cov.shape and np.allclose(c2, cov)
print(f"read back: covariance {c2.shape}, the same as written: {same}")
