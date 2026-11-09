import pytest
from fixtures.require_check import require_pynitf
from fixtures.run_bin_program import run_bin


@require_pynitf
def test_nitfinfo(unit_test_data):
    """Default output is gdalinfo, with the USE00A TRE printed in a readable
    form in front of the corner coordinates."""
    r = run_bin("nitfinfo", unit_test_data / "test_use00a.ntf")
    out = r.stdout
    assert "Driver: NITF" in out
    assert "Size is 10, 10" in out
    assert "NITF_USE00A_MEAN_GSD=105.2" in out
    assert "Use00A tre:" in out
    assert "mean_gsd      : 105.2" in out
    assert "sun_el        : 68.5" in out
    assert out.index("NITF_USE00A_SUN_EL") < out.index("Use00A tre:")
    assert out.index("Use00A tre:") < out.index("Corner Coordinates:")
    assert out.index("Corner Coordinates:") < out.index("Band 1 Block=10x1")


@require_pynitf
def test_nitfinfo_no_use00a(unit_test_data):
    """A file without a USE00A TRE has no Use00A section, but still has the
    corner coordinates and RPC."""
    r = run_bin("nitfinfo", unit_test_data / "rpc.ntf")
    assert "Driver: NITF" in r.stdout
    assert "Use00A tre:" not in r.stdout
    assert "Corner Coordinates:" in r.stdout
    assert "RPC Metadata:" in r.stdout


@require_pynitf
@pytest.mark.parametrize("extra", [[], ["--debug"]])
def test_nitfinfo_full(unit_test_data, extra):
    """The full option uses pynitf to print the whole file"""
    r = run_bin("nitfinfo", "--full", *extra, unit_test_data / "rpc.ntf")
    out = r.stdout
    assert "File Header:" in out
    assert "numi   : 1" in out
    assert "Image segment 1 of 1" in out
    assert "RPC:" in out
    assert "Driver: NITF" not in out


@require_pynitf
def test_nitfinfo_full_use00a(unit_test_data):
    r = run_bin("nitfinfo", "--full", unit_test_data / "test_use00a.ntf")
    assert "USE00A" in r.stdout
    assert "mean_gsd" in r.stdout


def test_nitfinfo_missing_file():
    r = run_bin("nitfinfo", "does_not_exist.ntf", check=False)
    assert r.returncode != 0
