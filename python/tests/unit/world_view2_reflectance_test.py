import os

import numpy as np
import numpy.testing as npt
import pytest

from geocal import WorldView2Reflectance


def test_print(unit_test_data):
    """Test printing of metadata"""
    wv2 = WorldView2Reflectance(
        unit_test_data / "10MAY07185751-M1BS-052360785020_01_P001.IMD",
        unit_test_data / "10MAY07185751-P1BS-052360785020_01_P001.IMD",
    )
    wv2.printMetadata()


def test_refl(unit_test_data):
    """Test reflectance calculation."""
    wv2 = WorldView2Reflectance(
        unit_test_data / "10MAY07185751-M1BS-052360785020_01_P001.IMD",
        unit_test_data / "10MAY07185751-P1BS-052360785020_01_P001.IMD",
    )
    dn = np.array([[416, 398, 378], [435, 403, 369], [438, 409, 375]])
    ref_expect = np.array(
        [
            [0.18104724, 0.17321347, 0.16450928],
            [0.18931623, 0.17538952, 0.16059239],
            [0.19062186, 0.17800078, 0.16320365],
        ]
    )
    npt.assert_almost_equal(wv2.dn2TOAReflectance(dn, 8), ref_expect, 8)


# This test doesn't actually work. Turns out the absCalFactors aren't
# constant. Talked to Steve, and in the short term we'll just need
# to pretend these are constant.
@pytest.mark.skip(
    reason="Listed as not working; needs the WorldView NITF data in /raid10/sba_gold/mali_cosi, so can't be verified on machines without it"
)
def test_nitf():
    nitf_test_data = "/raid10/sba_gold/mali_cosi/"
    # We can  only do this if data is available. If it isn't, just skip
    # the test.
    if not os.path.exists(nitf_test_data):
        pytest.skip("Missing tests data")
    wv2_imd = WorldView2Reflectance(
        nitf_test_data + "12MAR10105443-M1BS-052683561010_04_P007.IMD",
        nitf_test_data + "12MAR10105443-P1BS-052683561010_04_P007.IMD",
    )
    wv2_nitf = WorldView2Reflectance(
        nitf_test_data + "12MAR10105443-M1BS-052683561010_04_P007.NTF",
        nitf_test_data + "12MAR10105443-P1BS-052683561010_04_P007.NTF",
    )
    # Test data only has a few bands
    for i in range(9):
        if wv2_imd.absCalFactors[i] > -999:
            print(wv2_imd.dn2TOAReflectance_factor(i))
            print(wv2_nitf.dn2TOAReflectance_factor(i))
            npt.assert_almost_equal(
                wv2_imd.dn2TOAReflectance_factor(i),
                wv2_nitf.dn2TOAReflectance_factor(i),
            )


class _FakeNitf(dict):
    """Stand in for GdalRasterImage with the NITF metadata we use"""

    def __init__(self, fname):
        super().__init__(
            {
                "NITF_CSDIDA_TIME": "20120310105443",
                "NITF_CSEXRA_TIME_FIRST_LINE_IMAGE": "43.25",
                "NITF_CSEXRA_SUN_ELEVATION": "45.5",
            }
        )


def _wv2_module():
    import sys

    return sys.modules["geocal.world_view2_reflectance"]


def test_ntf_metadata(monkeypatch):
    """Reading metadata from NITF headers rather than an IMD file"""
    monkeypatch.setattr(_wv2_module(), "GdalRasterImage", _FakeNitf)
    wv2 = WorldView2Reflectance("multi.ntf", "pan.ntf")
    assert (wv2.year, wv2.month, wv2.day) == (2012, 3, 10)
    assert (wv2.hh, wv2.mm) == (10, 54)
    # seconds are from the CSDIDA time (43) plus fractional part from first
    # line time (.25)
    assert wv2.ssdd == pytest.approx(43.25)
    assert wv2.solarElevation == 45.5
    assert wv2.solarZenithAngle == 90 - 45.5
    assert wv2.solarZenithAngleInRadians == pytest.approx(np.radians(44.5))
    assert (wv2.pan_year, wv2.pan_month, wv2.pan_day) == (2012, 3, 10)
    assert wv2.pan_ssdd == pytest.approx(43.25)
    assert wv2.pan_solarZenithAngle == 44.5
    # Assumed (not truly constant) calibration values are filled in
    assert wv2.absCalFactors[0] == pytest.approx(9.295654e-03)
    assert wv2.effectiveBandwidths[7] == pytest.approx(9.960000e-02)
    assert wv2.absCalFactors[8] == pytest.approx(5.678345e-02)
    assert wv2.effectiveBandwidths[8] == pytest.approx(2.846e-01)
    # Solar distance from the date, 10 March is a bit under 1 AU. Check
    # against an independent low precision formula for the Earth-Sun
    # distance, d = 1 - 0.01672 cos(0.9856 (day of year - 4) deg)
    doy = 31 + 29 + 10
    d = 1 - 0.01672 * np.cos(np.radians(0.9856 * (doy - 4)))
    assert wv2.solarDist == pytest.approx(d, abs=1e-3)
    assert wv2.pan_solarDist == pytest.approx(wv2.solarDist)
    # Reflectance by hand
    dn = np.array([100.0, 200.0])
    expect = (
        dn
        * (9.295654e-03 / 4.73e-02)
        * wv2.solarDist**2
        * np.pi
        / (wv2.esun[0] * np.cos(np.radians(44.5)))
    )
    npt.assert_allclose(wv2.dn2TOAReflectance(dn, 0), expect, rtol=1e-12)
    expect_pan = (
        dn
        * (5.678345e-02 / 2.846e-01)
        * wv2.pan_solarDist**2
        * np.pi
        / (wv2.esun[8] * np.cos(np.radians(44.5)))
    )
    npt.assert_allclose(wv2.dn2TOAReflectance(dn, 8), expect_pan, rtol=1e-12)


def test_errors():
    wv2 = WorldView2Reflectance(None, None)
    assert wv2.pan_band() == 8
    with pytest.raises(ValueError, match="Band should be"):
        wv2.checkInstrumentPreconditions(9)
    with pytest.raises(ValueError, match="Band should be"):
        wv2.dn2TOARadiance_factor(-1)
    with pytest.raises(ValueError, match="Absolute calibration"):
        wv2.dn2TOARadiance_factor(0)
    with pytest.raises(ValueError, match="date time"):
        wv2.calculatePanSolarDistance()
    with pytest.raises(ValueError, match="date time"):
        wv2.calculateSolarDistance()
    # Calibration set, but not the solar geometry
    wv2.absCalFactors[8] = 1.0
    wv2.effectiveBandwidths[8] = 1.0
    wv2.absCalFactors[0] = 1.0
    wv2.effectiveBandwidths[0] = 1.0
    with pytest.raises(ValueError, match="Pan solar"):
        wv2.dn2TOAReflectance_factor(8)
    with pytest.raises(ValueError, match="Solar Distance"):
        wv2.dn2TOAReflectance_factor(0)


def test_january_date(isolated_dir):
    """January and February are treated as months 13 and 14 of the previous
    year in the Julian date calculation."""
    wv2 = WorldView2Reflectance(None, None)
    for pre in ("", "pan_"):
        setattr(wv2, pre + "year", 2012.0)
        setattr(wv2, pre + "month", 1.0)
        setattr(wv2, pre + "day", 3.0)
        setattr(wv2, pre + "hh", 12.0)
        setattr(wv2, pre + "mm", 0.0)
        setattr(wv2, pre + "ssdd", 0.0)
    wv2.calculateSolarDistance()
    wv2.calculatePanSolarDistance()
    # Earth is at perihelion in early January: about 0.9833 AU
    assert wv2.solarDist == pytest.approx(0.9833, abs=5e-4)
    assert wv2.pan_solarDist == pytest.approx(wv2.solarDist)


def test_imd_file_handling(isolated_dir):
    """A minimal IMD file with the keywords used."""
    with open("m.IMD", "w") as fh:
        fh.write(
            "BEGIN_GROUP = IMAGE_1\n"
            "  firstLineTime = 2010-05-07T18:57:51.123456Z;\n"
            "  meanSunEl = 62.5;\n"
            "END_GROUP = IMAGE_1\n"
        )
    wv2 = WorldView2Reflectance("m.IMD", None)
    assert (wv2.year, wv2.month, wv2.day) == (2010, 5, 7)
    assert (wv2.hh, wv2.mm) == (18, 57)
    assert wv2.ssdd == pytest.approx(51.123456)
    assert wv2.solarElevation == 62.5
    assert wv2.solarZenithAngle == 27.5
    assert 0.98 < wv2.solarDist < 1.02
