# Operators and math functions of AutoDerivativeDouble, and the arrays of them.
# Derivatives are checked against hand derived values.
import math

import pytest

import geocal
from geocal import AutoDerivativeDouble as AD


def var(v, i=0, n=2):
    return AD(v, i, n)


def test_arithmetic_values_and_gradients():
    a = var(2.0, 0)
    b = var(3.0, 1)
    s = a + b
    assert s.value == 5.0 and list(s.gradient) == [1.0, 1.0]
    d = a - b
    assert d.value == -1.0 and list(d.gradient) == [1.0, -1.0]
    m = a * b
    assert m.value == 6.0 and list(m.gradient) == [3.0, 2.0]
    q = a.__div__(b)
    assert q.value == pytest.approx(2.0 / 3.0)
    assert list(q.gradient) == pytest.approx([1.0 / 3.0, -2.0 / 9.0])
    # With a plain float on either side
    assert (a + 1.0).value == 3.0 and list((a + 1.0).gradient) == [1.0, 0.0]
    assert (1.0 + a).value == 3.0 and list((1.0 + a).gradient) == [1.0, 0.0]
    assert (a - 1.0).value == 1.0
    r = 10.0 - a
    assert r.value == 8.0 and list(r.gradient) == [-1.0, 0.0]
    assert (3.0 * a).value == 6.0 and list((3.0 * a).gradient) == [3.0, 0.0]
    rd = a.__rdiv__(8.0)
    assert rd.value == 4.0 and list(rd.gradient) == pytest.approx([-2.0, 0.0])


# Bug: AutoDerivativeDouble defines the Python 2 __div__ and __rdiv__ but not
# __truediv__ / __rtruediv__, so "a / b" is a TypeError in Python 3 (only /= works)
@pytest.mark.xfail(strict=True, reason="no __truediv__ for AutoDerivativeDouble")
def test_true_division():
    assert (var(2.0) / var(4.0, 1)).value == 0.5


# Bug: no unary minus either (C++ has operator-)
@pytest.mark.xfail(strict=True, reason="no __neg__ for AutoDerivativeDouble")
def test_unary_minus():
    assert (-var(2.0)).value == -2.0


def test_inplace():
    a = var(2.0, 0)
    a += var(3.0, 1)
    assert a.value == 5.0 and list(a.gradient) == [1.0, 1.0]
    a -= 1.0
    assert a.value == 4.0
    a *= 2.0
    assert a.value == 8.0 and list(a.gradient) == [2.0, 2.0]
    a /= 4.0
    assert a.value == 2.0 and list(a.gradient) == pytest.approx([0.5, 0.5])


def test_pow():
    a = var(3.0, 0)
    p = a**2
    assert p.value == 9.0 and list(p.gradient) == [6.0, 0.0]
    # d/dx 2**x = ln(2) 2**x
    r = 2.0**a
    assert r.value == 8.0
    assert list(r.gradient) == pytest.approx([math.log(2) * 8.0, 0.0])


def test_compare():
    a, b = var(2.0), var(3.0, 1)
    assert a < b and not b < a
    assert a < 2.5
    assert a == var(2.0, 1)
    assert a != b


def test_value_gradient_set():
    a = var(2.0)
    a.value = 7.0
    assert a.value == 7.0
    g = geocal.BlitzArray_double_1(2)
    g.write(0, 0.5)
    g.write(1, 0.25)
    a.gradient = g
    assert list(a.gradient) == [0.5, 0.25]
    assert a.number_variable == 2
    assert not a.is_constant
    assert AD(4.0).is_constant


FUNCS = [
    (geocal.sqrt, math.sqrt, lambda x: 0.5 / math.sqrt(x), 2.5),
    (geocal.log, math.log, lambda x: 1.0 / x, 2.5),
    (geocal.log10, math.log10, lambda x: 1.0 / (x * math.log(10.0)), 2.5),
    (geocal.exp, math.exp, math.exp, 0.7),
    (geocal.sin, math.sin, math.cos, 0.7),
    (geocal.cos, math.cos, lambda x: -math.sin(x), 0.7),
    (geocal.tan, math.tan, lambda x: 1.0 / math.cos(x) ** 2, 0.7),
    (geocal.asin, math.asin, lambda x: 1.0 / math.sqrt(1 - x * x), 0.4),
    (geocal.acos, math.acos, lambda x: -1.0 / math.sqrt(1 - x * x), 0.4),
    (geocal.atan, math.atan, lambda x: 1.0 / (1 + x * x), 0.4),
]


@pytest.mark.parametrize("f,fref,dfref,x", FUNCS, ids=[f[0].__name__ for f in FUNCS])
def test_math_functions(f, fref, dfref, x):
    r = f(var(x, 1))
    assert r.value == pytest.approx(fref(x), rel=1e-12)
    assert list(r.gradient) == pytest.approx([0.0, dfref(x)], rel=1e-10)


def test_array_autoderivative_1():
    a = geocal.ArrayAutoDerivativeDouble_1(3, 2)
    assert a.size() == 3 and a.shape0() == 3
    a.write(1, var(4.0, 1))
    r = a.read(1)
    assert r.value == 4.0 and list(r.gradient) == [0.0, 1.0]
    assert a.data() is not None and a.datav() is not None


def test_array_autoderivative_3():
    # std::array<AutoDerivative<double>, 3>, SWIG's own std::array wrapper
    a = geocal.ArrayAutoDerivativeDouble_3()
    assert len(a) == 3
    for i, v in enumerate([var(1.0, 0), var(2.0, 1), var(3.0, 0)]):
        a[i] = v
    assert [t.value for t in a] == [1.0, 2.0, 3.0]
    a[1] = var(9.0, 0)
    assert a[1].value == 9.0
    assert list(a[1].gradient) == [1.0, 0.0]
    with pytest.raises(IndexError):
        a[3]
    # A list or tuple of 3 AutoDerivativeDouble works as an argument, and a
    # returned array is a tuple
    lv = geocal.CartesianFixedLookVectorWithDerivative(
        [var(1.0, 0), var(2.0, 1), var(3.0, 0)]
    )
    assert isinstance(lv.look_vector, tuple)
    assert [t.value for t in lv.look_vector] == [1.0, 2.0, 3.0]
    assert list(lv.look_vector[1].gradient) == [0.0, 1.0]
    lv2 = geocal.CartesianFixedLookVectorWithDerivative(a)
    assert lv2.look_vector[1].value == 9.0
    # The wrong length or type is an error
    with pytest.raises((TypeError, ValueError)):
        geocal.CartesianFixedLookVectorWithDerivative([var(1.0, 0), var(2.0, 1)])
    with pytest.raises((TypeError, ValueError)):
        lv.look_vector = [var(1.0, 0)]
    lv.look_vector = (var(4.0, 0), var(5.0, 1), var(6.0, 0))
    assert [t.value for t in lv.look_vector] == [4.0, 5.0, 6.0]


def test_array_ad_element_assign():
    # Element access on the ArrayAd wrapper goes through AutoDerivativeRefDouble
    aa = geocal.ArrayAd_double_1(3, 2)
    aa[0] = var(5.0, 1)
    assert aa[0].value == 5.0
    assert list(aa[0].gradient) == [0.0, 1.0]


def test_image_coordinate_with_derivative():
    ic = geocal.ImageCoordinateWithDerivative(var(1.0, 0), var(2.0, 1))
    assert ic.line.value == 1.0 and ic.sample.value == 2.0
    ic.line = var(7.0, 0)
    ic.sample = var(8.0, 1)
    assert ic.line.value == 7.0 and ic.sample.value == 8.0
    v = ic.value
    v = v() if callable(v) else v
    assert (v.line, v.sample) == (7.0, 8.0)


def test_vicar_image_coordinate_set():
    v = geocal.VicarImageCoordinate(3.0, 4.0)
    assert (v.line, v.sample) == (3.0, 4.0)
    v.line = 5.0
    v.sample = 6.0
    assert (v.line, v.sample) == (5.0, 6.0)
    ic = geocal.ImageCoordinate(1.5, 2.5)
    v2 = geocal.VicarImageCoordinate(ic)
    # Vicar coordinates are 1 based
    assert (v2.line, v2.sample) == (2.5, 3.5)
