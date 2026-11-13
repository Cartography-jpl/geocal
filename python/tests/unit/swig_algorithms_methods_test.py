# Calls of wrapped methods of array helper classes, quaternions, RPC/RSM,
# and other numerical classes that the table driven smoke test doesn't reach.
import numpy as np
import pytest

import geocal
from geocal import (
    AutoDerivativeDouble as AD,
)
from geocal import (
    Quaternion_double,
)


# ---------------------------------------------------------------------
# ArrayAd and the fixed size Array classes
# ---------------------------------------------------------------------
def test_array_ad_read_write_copy_reference():
    a = geocal.ArrayAd_double_2(2, 3, 2)
    a.write(1, 2, AD(5.0, 1, 2))
    v = a.read(1, 2)
    assert v.value == 5.0 and list(v.gradient) == [0.0, 1.0]
    # copy has its own storage
    c = a.copy()
    assert c.read(1, 2).value == 5.0
    c.write(1, 2, AD(6.0, 0, 2))
    assert a.read(1, 2).value == 5.0
    # reference shares it
    b = geocal.ArrayAd_double_2(1, 1, 2)
    b.reference(a)
    assert (b.rows, b.cols) == (2, 3)
    a.write(0, 0, AD(7.0, 0, 2))
    assert b.read(0, 0).value == 7.0


def test_array_ad_resize():
    a = geocal.ArrayAd_double_2(2, 3, 2)
    a.resize(4, 5, 3)
    assert (a.rows, a.cols, a.number_variable) == (4, 5, 3)
    a.resize_number_variable(7)
    assert a.number_variable == 7


@pytest.mark.parametrize("rank", [1, 3, 4])
def test_array_ad_other_ranks(rank):
    cls = getattr(geocal, f"ArrayAd_double_{rank}")
    a = cls(*([2] * rank), 1)
    idx = (1,) * rank
    a.write(*idx, AD(2.0, 0, 1))
    assert a.read(*idx).value == 2.0
    c = a.copy()
    assert c.read(*idx).value == 2.0
    b = cls(*([1] * rank), 1)
    b.reference(a)
    assert b.read(*idx).value == 2.0
    a.resize(*([3] * rank), 2)
    a.resize_number_variable(4)
    assert a.number_variable == 4


@pytest.mark.parametrize("n", [3, 12, 14, 20])
def test_boost_array_double(n):
    a = getattr(geocal, f"Array_double_{n}")()
    for i in range(n):
        a[i] = i * 1.5
    assert [a[i] for i in range(n)] == [i * 1.5 for i in range(n)]
    # The printed form is returned as an opaque string pointer by the wrapper
    assert a.print_to_string() is not None


def test_boost_array_bool():
    a = geocal.Array_bool_20()
    a[3] = True
    assert a[3] is True and a[4] is False
    assert a.print_to_string() is not None


# Bug: Array_double_N[i] and a[i] = v have no bounds check, so an index past
# the end reads and writes outside the array (undefined behavior). Not tested.


# ---------------------------------------------------------------------
# Quaternion_double
# ---------------------------------------------------------------------
def qv(q):
    return np.array(
        [q.R_component_1, q.R_component_2, q.R_component_3, q.R_component_4]
    )


def test_quaternion_double_arithmetic():
    q1, q2 = Quaternion_double(1, 2, 3, 4), Quaternion_double(0.5, -1, 2, 0)
    assert qv(q1 + q2) == pytest.approx([1.5, 1, 5, 4])
    assert qv(q1 - q2) == pytest.approx([0.5, 3, 1, 4])
    assert qv(q1.__div__(2.0)) == pytest.approx([0.5, 1, 1.5, 2])
    assert q1.print_to_string() is not None
    # quat_normalize works in place
    geocal.quat_normalize(q1)
    assert np.linalg.norm(qv(q1)) == pytest.approx(1.0)


@pytest.mark.xfail(strict=True, reason="no __truediv__ for Quaternion_double")
def test_quaternion_double_truediv():
    assert qv(Quaternion_double(1, 2, 3, 4) / 2.0) == pytest.approx([0.5, 1, 1.5, 2])


# ---------------------------------------------------------------------
# VicarFile labels, FFTW
# ---------------------------------------------------------------------
def test_vicar_file_labels(tmp_path):
    fname = str(tmp_path / "l.img")
    vf = geocal.VicarFile(fname, 4, 5, "BYTE")
    vf["DBL"] = 1.234567890123
    vf["FLT"] = 1.5
    vf["INT"] = 7
    vf["STR"] = "abc"
    # The label list is kept current for a file open for writing
    assert {"DBL", "FLT", "INT", "STR"} <= set(vf.label_list())
    vf.flush()
    vf.close()
    vf = geocal.VicarFile(fname)
    # A Python float is written as a double. VICAR reports it as a REAL
    # label, which reads as float or (at full precision) double
    assert vf.label_float("DBL")[0] == pytest.approx(1.234568, rel=1e-5)
    assert vf.label_double("DBL")[0] == pytest.approx(1.234567890123, rel=1e-12)
    assert vf["DBL"][0] == pytest.approx(1.234567890123, rel=1e-12)
    assert vf.label_float("FLT")[0] == pytest.approx(1.5)
    assert vf.label_int("INT")[0] == 7
    assert vf.label_string("STR")[0] == "abc"
    assert {"DBL", "FLT", "INT", "STR"} <= set(vf.label_list())
    assert isinstance(list(vf.property_list()), list)
    # Gives a (new) VICAR unit number
    assert geocal.VicarFile.file_name_to_unit(fname) >= 1


def test_vicar_file_label_delete(tmp_path):
    fname = str(tmp_path / "l.img")
    vf = geocal.VicarFile(fname, 4, 5, "BYTE")
    vf["DBL"] = 2.5
    vf["INT"] = 7
    vf.flush()
    vf.close()
    vf = geocal.VicarFile(fname, geocal.VicarFile.UPDATE)
    vf.label_delete("DBL")
    vf.flush()
    vf.close()
    vf = geocal.VicarFile(fname)
    assert "DBL" not in set(vf.label_list())
    assert "INT" in set(vf.label_list())


def test_fftw_runs():
    # The output is a complex array that isn't usable from Python, so we
    # can only check the transforms can be set up and run
    f = geocal.Fftw2dForward(4, 4)
    for i in range(4):
        for j in range(4):
            f.data_in.write(i, j, float(i * 4 + j))
    f.run_fft()
    geocal.Fftw2dBackward(4, 4).run_fft()
