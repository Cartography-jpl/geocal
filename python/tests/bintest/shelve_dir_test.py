"""shelve_dir is deprecated with the sqlite shelve (2026-11-09), but kept
in case something downstream uses it. Check it still works and warns."""

import warnings

from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

from geocal import ImageCoordinate, SQLiteShelf


@require_serialize
def test_shelve_dir(isolated_dir):
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", FutureWarning)
        d = SQLiteShelf("t.db")
        d["b_key"] = ImageCoordinate(1, 2)
        d["a_key"] = 3
        d.close()
    r = run_bin("shelve_dir", "t.db")
    assert r.stdout.split() == ["a_key", "b_key"]
    # One warning, for the program; not repeated for SQLiteShelf.
    assert r.stderr.count("FutureWarning") == 1
    assert "shelve_dir is deprecated" in r.stderr
