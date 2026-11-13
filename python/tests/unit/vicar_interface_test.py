from pathlib import Path
from geocal import vicar_to_numpy
from fixtures.require_check import require_vicar, require_vicarb


@require_vicarb
@require_vicar
def test_vicar_to_numpy(isolated_dir):
    """Test vicar_to_numpy."""
    out = vicar_to_numpy("gen out NL=15 NS=15 IVAL=90")
    assert out[1, 2] == 93


@require_vicar
def test_log_file_closed(isolated_dir, monkeypatch):
    """The log file is closed after the run (it used to be left open)."""
    import geocal.vicar_interface as vi

    seen = []

    def fake_run_tee(cmd, out_fh=None, quiet=False):
        seen.append(out_fh)
        return ""

    monkeypatch.setattr(vi, "run_tee", fake_run_tee)
    v = vi.VicarInterface()
    v.cmd = "gen out NL=2 NS=2"
    v.log_file = Path("vicar.log")
    v.vicar_run()
    assert len(seen) == 1
    assert seen[0] is not None
    assert seen[0].closed
