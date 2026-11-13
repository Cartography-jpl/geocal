import math

import numpy as np

from geocal import SpotReflectance


def test_refl(unit_test_data):
    """dn2TOAReflectance always raised for Spot (it has a gain and bias
    rather than a scale factor). Backport of the develop_2_0 fix. Expected
    values are from a hand calculation: L = DN / gain + bias,
    refl = pi * L * d^2 / (esun * cos(solar zenith))"""
    sr = SpotReflectance(
        str(unit_test_data / "spot6_multi_meta.xml"),
        str(unit_test_data / "spot6_pan_meta.xml"),
    )
    dn = np.array([[252, 199, 200], [241, 155, 142], [224, 142, 124]])
    # Band 3 of this scene: gain 12.733, bias 0. Date 2012-12-07 10:20:27.1,
    # solar elevation at center 23.3965755374 degrees.
    d = 0.9851099015236523
    sza = math.radians(90 - 23.3965755374)
    expect = np.pi * (dn / 12.733) * d**2 / (1094.747446 * math.cos(sza))
    np.testing.assert_allclose(sr.dn2TOAReflectance(dn, 3), expect, rtol=1e-12)
