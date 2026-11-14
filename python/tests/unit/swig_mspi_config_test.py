# MSPI configuration file and table, and the MspiCamera queries.
import pytest

import geocal
from geocal import FrameCoordinate


@pytest.fixture
def cf(unit_test_data):
    return geocal.MspiConfigFile(str(unit_test_data / "mspi_config_file_test.txt"))


def test_config_file_values(cf):
    assert cf.have_key("parameter1")
    assert not cf.have_key("no_such_parameter")
    assert cf.value_double("parameter1") == pytest.approx(1.1)
    assert list(cf.value_vector_double("parameter2")) == pytest.approx([2.1, -3.1])
    # A scalar accessor on a multi-valued keyword is an error
    with pytest.raises(RuntimeError, match="Can.t convert .* to an integer"):
        cf.value_int("parameter3")
    assert list(cf.value_vector_int("parameter3")) == [4, -5, 6]
    assert cf.value_string("parameter7") == "alpha beta gamma"
    assert list(cf.value_vector_string("parameter7")) == ["alpha", "beta", "gamma"]
    with pytest.raises(RuntimeError, match="convert to boolean"):
        cf.value_bool("parameter4")
    # (std::vector<bool> comes back as an opaque object, not a list)
    assert cf.value_vector_bool("parameter4") is not None
    assert cf.value_double("parameter6") == pytest.approx(1.00000001)


def test_config_file_add_and_errors(cf, unit_test_data):
    cf.add("new_key", "5 6")
    assert cf.have_key("new_key")
    assert list(cf.value_vector_int("new_key")) == [5, 6]
    cf.add("flag_t", "TRUE")
    cf.add("flag_f", ".false.")
    assert cf.value_bool("flag_t") is True
    assert cf.value_bool("flag_f") is False
    cf.add_file(str(unit_test_data / "mspi_config_file_test2.txt"))
    # The second file overrides the first
    assert cf.value_double("parameter6") == pytest.approx(2.00000001)
    assert cf.value_int("parameter10") == 3
    with pytest.raises(RuntimeError):
        cf.value_double("no_such_parameter")


def test_config_table(cf, unit_test_data):
    cf.add_file(str(unit_test_data / "mspi_config_file_test2.txt"))
    t = geocal.MspiConfigTable(cf, "L1B1")
    assert t.value_string(0, "view_name") == "660F"
    assert t.value_string(1, "l1b1_file") == "file2.hdf"
    assert t.value_int(0, "view_number") == 6
    assert t.value_int(1, "view_number") == 7
    assert t.value_double(0, "resolution") == 10.0
    assert t.value_double(1, "resolution") == 20.0
    with pytest.raises(RuntimeError):
        t.value_int(0, "no_such_column")


def test_mspi_camera_queries(unit_test_data):
    cam = geocal.MspiCamera(str(unit_test_data / "mspi_camera_test.config"))
    nb = cam.number_band
    assert nb > 1
    # row_number and band_number are inverses of each other
    for b in range(nb):
        assert cam.band_number(cam.row_number(b)) == b
    sep = cam.angular_separation(0, nb - 1)
    assert sep == pytest.approx(-cam.angular_separation(nb - 1, 0), abs=1e-9)
    assert cam.angular_separation(0, 0) == pytest.approx(0.0, abs=1e-12)
    assert cam.paraxial_offset(0, FrameCoordinate(0, 100)) is not None
    cam.read_config_file(str(unit_test_data / "mspi_camera_test.config"))
    assert cam.number_band == nb
