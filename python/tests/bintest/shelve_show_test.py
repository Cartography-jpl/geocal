from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

import geocal


@require_serialize
def test_shelve_show(isolated_dir):
    """The output should be the same as printing the object we put in"""
    mi = geocal.cib01_mapinfo(100.0)
    geocal.write_shelve("mi.xml", mi)
    r = run_bin("shelve_show", "mi.xml")
    assert r.stdout.strip() == str(geocal.read_shelve("mi.xml")).strip()
    assert f"Number:    ({mi.number_x_pixel}, {mi.number_y_pixel})" in r.stdout


@require_serialize
def test_shelve_show_dem(isolated_dir):
    geocal.write_shelve("dem.xml", geocal.SimpleDem(12.5))
    r = run_bin("shelve_show", "dem.xml")
    assert "12.5" in r.stdout


@require_serialize
def test_shelve_show_missing_key(isolated_dir):
    geocal.write_shelve("dem.xml", geocal.SimpleDem(12.5))
    r = run_bin("shelve_show", "nothere.xml", check=False)
    assert r.returncode != 0
