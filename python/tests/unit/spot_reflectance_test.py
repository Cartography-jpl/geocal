import math
import xml.etree.ElementTree as ET

import numpy as np
import pytest

from geocal import SpotReflectance


def test_print(unit_test_data):
    """Test printing of metadata"""
    sr = SpotReflectance(
        str(unit_test_data / "spot6_multi_meta.xml"),
        str(unit_test_data / "spot6_pan_meta.xml"),
    )
    sr.printMetadata()


@pytest.fixture
def sr(unit_test_data):
    return SpotReflectance(
        str(unit_test_data / "spot6_multi_meta.xml"),
        str(unit_test_data / "spot6_pan_meta.xml"),
    )


def test_refl(sr):
    """Test reflectance calculation. Expected values are from a hand
    calculation: L = DN / gain + bias,
    refl = pi * L * d^2 / (esun * cos(solar zenith))"""
    dn = np.array([[252, 199, 200], [241, 155, 142], [224, 142, 124]])
    # Band 3 of this scene: gain 12.733, bias 0. Date 2012-12-07 10:20:27.1,
    # solar elevation at center 23.3965755374 degrees.
    d = 0.9851099015236523
    sza = math.radians(90 - 23.3965755374)
    expect = np.pi * (dn / 12.733) * d**2 / (1094.747446 * math.cos(sza))
    np.testing.assert_allclose(sr.dn2TOAReflectance(dn, 3), expect, rtol=1e-12)
    # Value recorded in the original (disabled) version of this test
    ref_expect = np.array(
        [
            [0.1388, 0.1096, 0.1102],
            [0.1327, 0.08537, 0.07821],
            [0.1234, 0.07821, 0.06830],
        ]
    )
    np.testing.assert_allclose(sr.dn2TOAReflectance(dn, 3), ref_expect, atol=1e-3)


def test_metadata_values(sr, unit_test_data):
    """Gains agree with what is in the xml file"""
    root = ET.parse(unit_test_data / "spot6_multi_meta.xml").getroot()
    expect = {}
    for b in root.iter("Band_Radiance"):
        expect[b.find("BAND_ID").text] = (
            float(b.find("GAIN").text),
            float(b.find("BIAS").text),
        )
    for name, (gain, bias) in expect.items():
        assert sr.gain[int(name[1])] == gain
        assert sr.bias[int(name[1])] == bias
    assert (sr.year, sr.month, sr.day) == (2012, 12, 7)
    assert (sr.hh, sr.mm, sr.ssdd) == (10, 20, 27.1)
    assert sr.solarElevation == pytest.approx(23.3965755374)
    assert sr.solarZenithAngle == pytest.approx(90 - 23.3965755374)
    assert sr.pan_year == 2012
    assert sr.gain[4] == pytest.approx(9.9225)
    assert sr.pan_band() == 4
    # Earth sun distance in December is a bit less than 1 AU
    assert 0.98 < sr.solarDist < 0.99
    assert sr.pan_solarDist == pytest.approx(sr.solarDist, abs=1e-4)


def test_radiance(sr):
    dn = np.array([10.0, 100.0])
    np.testing.assert_allclose(
        sr.dn2TOARadiance(dn, 0), dn / sr.gain[0] + sr.bias[0], rtol=1e-14
    )
    # Pan band reflectance uses pan geometry
    r = sr.dn2TOAReflectance(dn, 4)
    expect = (
        np.pi
        * (dn / sr.gain[4])
        * sr.pan_solarDist**2
        / (sr.esun[4] * math.cos(sr.pan_solarZenithAngleInRadians))
    )
    np.testing.assert_allclose(r, expect, rtol=1e-12)


def test_errors(sr):
    with pytest.raises(ValueError, match="Band should be"):
        sr.dn2TOAReflectance(np.array([1.0]), 5)
    with pytest.raises(ValueError, match="Band should be"):
        sr.checkInstrumentPreconditions(-1)
    with pytest.raises(RuntimeError, match="should not be called"):
        sr.dn2TOARadiance_factor(0)
    sr.gain[2] = -999.0
    with pytest.raises(ValueError, match="calibration"):
        sr.dn2TOAReflectance(np.array([1.0]), 2)


def test_no_metadata():
    """Without metadata files nothing is set"""
    s = SpotReflectance(None, None)
    assert s.solarDist == -999.0
    with pytest.raises(ValueError):
        s.dn2TOAReflectance(np.array([1.0]), 0)
    s.gain[0] = 2.0
    s.bias[0] = 0.0
    with pytest.raises(ValueError, match="Solar"):
        s.dn2TOAReflectance(np.array([1.0]), 0)


def test_bad_metadata(isolated_dir, unit_test_data):
    with open("bad.xml", "w") as fh:
        fh.write("<root><Band_Radiance><GAIN>1</GAIN></Band_Radiance></root>")
    with pytest.raises(RuntimeError, match="Trouble reading"):
        SpotReflectance("bad.xml", None)
    with open("bad2.xml", "w") as fh:
        fh.write("<root></root>")
    with pytest.raises(RuntimeError, match="Trouble reading"):
        SpotReflectance("bad2.xml", None)
