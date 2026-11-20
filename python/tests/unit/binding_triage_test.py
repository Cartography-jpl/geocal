"""Tests for the Phase 6 rows of claude_notes/bug_triage_2026-11.md (#66,
#72 to #77): SWIG API gaps that the nanobind bindings fixed, a numpy view
lifetime bug found while checking them, and C++ TypeError reaching python
(Phase 6 step 7)."""

import gc
import pickle

import numpy as np
import pytest
from fixtures.require_check import require_spice
from swig_smoke_table import mk_camera

import geocal
from geocal import (
    AutoDerivativeDouble,
    CombinedImageMask,
    Ecr,
    GdalRasterImage,
    MemoryRasterImage,
    Quaternion_double,
    Time,
    TimeWithDerivative,
)


def test_quaternion_from_matrix():
    """#66: from_matrix(to_matrix()) aborted the process (the matrix came
    back opaque)."""
    q = Quaternion_double(0.5, 0.5, 0.5, 0.5)
    m = q.to_matrix()
    assert isinstance(m, np.ndarray) and m.shape == (3, 3)
    q2 = Quaternion_double.from_matrix(m)
    # The same rotation (the sign of a quaternion is arbitrary)
    assert np.allclose(q2.to_matrix(), m)
    with pytest.raises(RuntimeError, match="3x3"):
        Quaternion_double.from_matrix(np.zeros((2, 2)))


def test_vector_shared_ptr_append():
    """#72: a Vector_X of shared pointers couldn't be built or appended to
    from python."""
    v = geocal.Vector_Camera()
    v.append(mk_camera())
    assert len(v) == 1
    m = CombinedImageMask()
    m.mask_list = [geocal.ImageMaskImage(MemoryRasterImage(3, 3))]
    assert len(m.mask_list) == 1


def test_opaque_returns():
    """#73: about a dozen return types were opaque SWIG pointers."""
    ad = AutoDerivativeDouble
    m = geocal.Quaternion_AutoDerivative_double(
        ad(1.0), ad(0.0), ad(0.0), ad(0.0)
    ).to_matrix()
    # Arrays of AutoDerivative are nested tuples (intended changes §1)
    assert len(m) == 3 and m[0][0].value == pytest.approx(1.0)
    t = Time.time_j2000(100.0)
    pos = geocal.Eci(1e6, 2e6, 3e6)
    assert pos.ci_to_cf(t).shape == (3, 3)
    assert pos.ci_to_cf_with_vel(t).shape == (6, 6)
    assert Ecr(6e6, 0, 0).cf_to_ci_with_vel(t).shape == (6, 6)
    # The AutoDerivative forms of convert_position_and_velocity return their
    # outputs, as the double forms do
    cf = Ecr(6e6, 0, 0)
    vel = [1.0, 2.0, 3.0]
    ci, vel_ci = geocal.convert_position_and_velocity(t, cf, vel)
    ci2, ci_with_der, vel_ci2 = geocal.convert_position_and_velocity(
        TimeWithDerivative(t),
        cf,
        [ad(x) for x in cf.position],
        [ad(x) for x in vel],
    )
    assert ci2.position == pytest.approx(ci.position)
    assert [x.value for x in ci_with_der] == pytest.approx(ci.position)
    assert [x.value for x in vel_ci2] == pytest.approx(list(vel_ci))
    cf3, cf_with_der, vel_cf = geocal.convert_position_and_velocity(
        TimeWithDerivative(t), ci2, ci_with_der, vel_ci2
    )
    # A round trip, so allow for rounding (the expected y and z are 0)
    assert cf3.position == pytest.approx(cf.position, abs=1e-6)
    assert [x.value for x in cf_with_der] == pytest.approx(cf.position, abs=1e-6)
    assert [x.value for x in vel_cf] == pytest.approx(vel, abs=1e-9)


def test_fft():
    """#73 (FFT output arrays), checked against numpy."""
    d = np.arange(16.0).reshape(4, 4)
    f = geocal.Fft2dForward(4, 4)
    f.data_in = d
    f.run_fft()
    assert f.data_out == pytest.approx(np.fft.rfft2(d))
    b = geocal.Fft2dBackward(4, 4)
    b.data_in = f.data_out
    b.run_fft()
    # The transform doesn't normalize
    assert b.data_out == pytest.approx(d * 16)


def test_returned_array_keeps_object_alive():
    """An array returned from a C++ object stays valid after the object is
    gone; before, it read freed memory. A view of memory the object frees
    itself (MemoryMapArray, RsmLowOrderPolynomial; the FFT arrays were
    FFTW's buffers until Phase 7a.2) keeps the object alive, a view of
    memory blitz owns (the FFT arrays now) keeps that memory."""

    def fft_out():
        f = geocal.Fft2dForward(4, 4)
        f.data_in = np.ones((4, 4))
        f.run_fft()
        return f.data_out

    out = fft_out()
    gc.collect()
    # Reuse the freed memory, if it had been freed
    junk = [np.full((4, 3), 7.0 + 7j) for _ in range(200)]
    assert out[0, 0] == pytest.approx(16.0)
    assert np.all(out[1:, :] == 0)
    del junk


def test_gdal_linear_unit(unit_test_data):
    """#74: GdalBase.linear_unit_scale and linear_unit_name raised
    AttributeError. raster_band is a raw GDAL object, not bound (as
    OgrWrapper's GDAL objects, intended changes §1)."""
    b = GdalRasterImage(str(unit_test_data / "dem_foot.tif")).gdal_data_base
    assert b.linear_unit_name == "US survey foot"
    assert b.linear_unit_scale == pytest.approx(0.3048006096)
    assert not hasattr(b, "raster_band")


def test_rsm_polynomial_coefficient():
    """#75: the coefficient array is read only, as in C++; set the
    coefficients with fitted_coefficent (or set_rpc_coeff, or a fit)."""
    p = geocal.RsmPolynomial(1, 1, 1)
    c = np.array(p.fitted_coefficent)
    c[:] = np.arange(len(c))
    p.fitted_coefficent = c
    assert np.array(p.fitted_coefficent) == pytest.approx(c)
    assert not p.coefficient.flags.writeable


def test_number_tile_pickle():
    """#76: MagnifyReplicate and SmoothImage didn't pickle, their pickle
    asking for a number_tile they didn't have (now CalcRaster's)."""
    img = MemoryRasterImage(10, 10)
    for v in (geocal.MagnifyReplicate(img, 2, 3), geocal.SmoothImage(img, 1, 5)):
        v2 = pickle.loads(pickle.dumps(v))
        assert v2.number_tile == v.number_tile
        assert v2.number_line == v.number_line
    assert geocal.MagnifyReplicate(img, 2, 3).number_tile == 3
    for c in ("Srtm90mData", "UsgsDemData", "VicarCartLabMultifileSetup"):
        assert hasattr(getattr(geocal, c), "number_file_read")


@require_spice
def test_cxx_type_error():
    """A C++ GeoCal::TypeError (an argument of the wrong type) is a python
    TypeError; other C++ exceptions are RuntimeError."""
    mars = geocal.Planetocentric(10, 20, 30, geocal.PlanetConstant.MARS_NAIF_CODE)
    with pytest.raises(TypeError, match="cannot be converted to an Ecr"):
        Ecr(mars)
