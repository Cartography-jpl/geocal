from geocal import write_shelve, read_shelve
import pytest


def test_json_shelve_non_string_keys(isolated_dir):
    """Non-string dict keys round trip (jsonpickle keys=True); without it
    they come back as strings. Backport of the develop_2_0 fix."""
    pytest.importorskip("jsonpickle")
    val = {"a": [1, 2], 3: "int key", (1, 2): "tuple key"}
    write_shelve("t.json", val)
    assert read_shelve("t.json") == val
    # Still human readable json
    with open("t.json") as fh:
        assert '"a": [' in fh.read()
