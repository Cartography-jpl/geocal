import math

import numpy as np
import pytest

from geocal.instrument_reflectance import (
    InstrumentReflectance,
    PanInstrumentReflectance,
)


class _Inst(InstrumentReflectance):
    """Minimal concrete instrument, radiance = 2 * dn"""

    def __init__(self):
        super().__init__()
        self.esun = [1500.0]

    def dn2TOARadiance_factor(self, band):
        return 2.0


def _set_date(obj, year, month, day, hh=0.0, mm=0.0, ss=0.0, prefix=""):
    for k, v in zip(
        ("year", "month", "day", "hh", "mm", "ssdd"), (year, month, day, hh, mm, ss)
    ):
        setattr(obj, prefix + k, float(v))


def test_defaults_and_abstract():
    inst = InstrumentReflectance()
    assert inst.pan_band() is None
    assert inst.solarDist == -999.0
    with pytest.raises(NotImplementedError):
        inst.checkInstrumentPreconditions(0)
    with pytest.raises(NotImplementedError):
        inst.readMetaData("x")
    with pytest.raises(NotImplementedError):
        inst.dn2TOARadiance_factor(0)
    with pytest.raises(NotImplementedError):
        PanInstrumentReflectance().readPanMetaData("x")


def test_solar_distance_known_dates():
    """Earth-Sun distance at perihelion (about Jan 3) and aphelion (about
    July 4) are 0.9833 and 1.0167 AU."""
    inst = _Inst()
    _set_date(inst, 2010, 7, 4, 12)
    inst.calculateSolarDistance()
    assert inst.solarDist == pytest.approx(1.0167, abs=5e-4)
    inst = _Inst()
    _set_date(inst, 2010, 1, 3, 12)
    inst.calculateSolarDistance()
    assert inst.solarDist == pytest.approx(0.9833, abs=5e-4)
    # Time of day matters a little
    a = _Inst()
    b = _Inst()
    _set_date(a, 2010, 4, 1, 0)
    _set_date(b, 2010, 4, 1, 23, 59, 59)
    a.calculateSolarDistance()
    b.calculateSolarDistance()
    assert a.solarDist != b.solarDist
    assert abs(a.solarDist - b.solarDist) < 1e-3


def test_pan_matches_main():
    """The pan version of the calculation is the same formula"""
    inst = _Inst()
    pan = PanInstrumentReflectance()
    _set_date(inst, 2011, 10, 15, 3, 20, 10)
    _set_date(pan, 2011, 10, 15, 3, 20, 10, prefix="pan_")
    inst.calculateSolarDistance()
    pan.calculatePanSolarDistance()
    assert pan.pan_solarDist == pytest.approx(inst.solarDist, rel=1e-14)
    # January/February are treated as months of the previous year, so this
    # exercises the other branch for both
    inst = _Inst()
    pan = PanInstrumentReflectance()
    _set_date(inst, 2012, 2, 15)
    _set_date(pan, 2012, 2, 15, prefix="pan_")
    inst.calculateSolarDistance()
    pan.calculatePanSolarDistance()
    assert pan.pan_solarDist == pytest.approx(inst.solarDist, rel=1e-14)
    assert inst.solarDist == pytest.approx(0.9879, abs=1e-3)


def test_solar_distance_errors():
    with pytest.raises(ValueError, match="date time"):
        _Inst().calculateSolarDistance()
    with pytest.raises(ValueError, match="date time"):
        PanInstrumentReflectance().calculatePanSolarDistance()
    # Out of range date can't be distinguished, but month 13+ gives
    # a distance that fails the sanity check only for crazy years. Check the
    # check itself by an absurd year.
    inst = _Inst()
    _set_date(inst, 2010, 4, 1)
    inst.year = 1e9
    # Whatever distance comes out, it is either valid or ValueError
    try:
        inst.calculateSolarDistance()
        assert 0.983 <= inst.solarDist <= 1.017
    except ValueError as e:
        assert "between" in str(e)
    pan = PanInstrumentReflectance()
    _set_date(pan, 2010, 4, 1, prefix="pan_")
    pan.pan_year = 1e9
    try:
        pan.calculatePanSolarDistance()
        assert 0.983 <= pan.pan_solarDist <= 1.017
    except ValueError as e:
        assert "between" in str(e)


def test_reflectance_formulas():
    inst = _Inst()
    dn = np.array([[1.0, 2.0], [3.0, 4.0]])
    np.testing.assert_allclose(inst.dn2TOARadiance(dn, 0), 2 * dn)
    with pytest.raises(ValueError, match="Solar Distance"):
        inst.dn2TOAReflectance_factor(0)
    inst.solarDist = 1.01
    inst.solarZenithAngleInRadians = math.radians(30)
    expect = 2.0 * 1.01**2 * math.pi / (1500.0 * math.cos(math.radians(30)))
    assert inst.dn2TOAReflectance_factor(0) == pytest.approx(expect, rel=1e-14)
    np.testing.assert_allclose(inst.dn2TOAReflectance(dn, 0), dn * expect, rtol=1e-14)
