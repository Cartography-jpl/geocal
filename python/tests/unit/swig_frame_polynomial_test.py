# FrameCoordinate setters, RsmPolynomial evaluation, RsmMultiSection sections.

import numpy as np
import pytest

import geocal
from geocal import AutoDerivativeDouble as AD
from geocal import FrameCoordinate


def test_frame_coordinate_setters():
    fc = FrameCoordinate(1.0, 2.0)
    fc.line = 3.5
    fc.sample = 4.5
    assert (fc.line, fc.sample) == (3.5, 4.5)
    fcd = geocal.FrameCoordinateWithDerivative(AD(1.0, 0, 2), AD(2.0, 1, 2))
    fcd.line = AD(5.0, 0, 2)
    fcd.sample = AD(6.0, 1, 2)
    assert (fcd.line.value, fcd.sample.value) == (5.0, 6.0)
    assert list(fcd.sample.gradient) == [0.0, 1.0]


def test_rsm_multi_section_sections(rsm_ms_rp, igc_rpc):
    ms = rsm_ms_rp.rsm_base
    nl, ns = igc_rpc.number_line, igc_rpc.number_sample
    # A point in a section is found by line/sample, and by x/y/z
    s1 = ms.section_ls(10.0, 10.0)
    s2 = ms.section_ls(nl - 10.0, ns - 10.0)
    assert s1 is not None and s2 is not None
    assert s1.min_line < s2.min_line or s1.min_sample < s2.min_sample
    gc = igc_rpc.ground_coordinate_dem(
        geocal.ImageCoordinate(10.0, 10.0), geocal.SimpleDem(igc_rpc.rpc.height_offset)
    )
    x, y, z = rsm_ms_rp.coordinate_converter.convert_to_coordinate(gc)
    assert ms.section_xyz(x, y, z) is not None


def test_rsm_polynomial_evaluate(rsm_rational_polynomial):
    # A fitted numerator polynomial (the coefficients can't be set from Python)
    p = rsm_rational_polynomial.line_numerator
    pts = [(0.1, -0.2, 0.3), (0.5, 0.25, -0.4), (-0.3, 0.6, 0.0)]
    xa, ya, za = (np.array(v) for v in zip(*pts, strict=True))
    r = p(xa, ya, za)
    for i, (a, b, c) in enumerate(pts):
        assert r[i] == pytest.approx(p(a, b, c))
    # Also for 2 and 3 dimensional arrays of points
    r2 = p(xa.reshape(3, 1), ya.reshape(3, 1), za.reshape(3, 1))
    assert r2.shape == (3, 1)
    assert r2[:, 0] == pytest.approx(r)
    r3 = p(xa.reshape(3, 1, 1), ya.reshape(3, 1, 1), za.reshape(3, 1, 1))
    assert r3.shape == (3, 1, 1)
    assert r3[:, 0, 0] == pytest.approx(r)
    # jacobian wrt x, y, z, against finite differences
    x, y, z = pts[0]
    j = p.jacobian(x, y, z)
    eps = 1e-6
    fd = [
        (p(x + eps, y, z) - p(x - eps, y, z)) / (2 * eps),
        (p(x, y + eps, z) - p(x, y - eps, z)) / (2 * eps),
        (p(x, y, z + eps) - p(x, y, z - eps)) / (2 * eps),
    ]
    assert list(j) == pytest.approx(fd, rel=1e-5, abs=1e-6)
    # jacobian wrt the fitted coefficients: the monomials, so multiplying by
    # the coefficients gives the polynomial value
    jc = p.jacobian_fitted_coefficent(xa, ya, za)
    assert jc.shape[0] == 3
    coef = np.asarray(p.fitted_coefficent)
    assert jc.shape[1] == len(coef)
    assert jc @ coef == pytest.approx(list(r), rel=1e-8, abs=1e-8)


def test_rsm_polynomial_misc(rsm_rational_polynomial):
    p = geocal.RsmPolynomial(1, 1, 1, True)
    assert p.is_denominator
    assert isinstance(
        rsm_rational_polynomial.line_numerator.check_zero_crossing(0.1), bool
    )


# set_rpc_coeff raised SystemError whatever it was given (triage #75); it
# takes a std::array<double, 20> since Phase 4: a list or numpy array
def test_rsm_polynomial_set_rpc_coeff():
    p3 = geocal.RsmPolynomial(3, 3, 3, False, 3)
    p3.set_rpc_coeff([float(i + 1) for i in range(20)])
    assert p3(0.0, 0.0, 0.0) == pytest.approx(1.0)
    p3.set_rpc_coeff(np.arange(2.0, 22.0))
    assert p3(0.0, 0.0, 0.0) == pytest.approx(2.0)
    # The wrong length is a TypeError (SWIG: ValueError), as the argument
    # doesn't convert
    with pytest.raises(TypeError):
        p3.set_rpc_coeff([1.0, 2.0])
