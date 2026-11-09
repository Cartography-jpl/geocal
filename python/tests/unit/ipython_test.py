from unittest.mock import MagicMock

import numpy as np
import pytest

pytest.importorskip("matplotlib")
import importlib
import sys
import types

import matplotlib

matplotlib.use("Agg")

# geocal.ipython needs ipywidgets, which is an optional dependency that may
# not be installed. All we use from it is "interact", which the tests replace
# anyway, so if it is missing we put a stub module in its place for the import.
if importlib.util.find_spec("ipywidgets") is None:
    _stub = types.ModuleType("ipywidgets")
    _stub.interact = lambda *args, **kwargs: None  # type: ignore[attr-defined]
    sys.modules["ipywidgets"] = _stub
    try:
        ip = importlib.import_module("geocal.ipython")
    finally:
        del sys.modules["ipywidgets"]
else:
    ip = importlib.import_module("geocal.ipython")


def make_tp(is_gcp):
    tp = MagicMock()
    tp.number_image = 3
    tp.ic_diff.return_value = np.array([[0.1, -0.2, 0.3], [0.0, 0.5, -0.5]])
    tp.ic_sigma = np.array([[0.1, 0.1, 0.1], [0.2, 0.2, 0.2]])
    tp.is_gcp = is_gcp
    tp.id = 7
    return tp


@pytest.mark.parametrize("is_gcp", [False, True])
def test_tie_point_display(monkeypatch, is_gcp):
    tp = make_tp(is_gcp)
    tpcol = MagicMock()
    tpcol.__getitem__.side_effect = lambda i: tp
    igccol = MagicMock()
    igccol.number_image = 3
    captured = {}

    def fake_interact(f, **kwargs):
        captured["f"] = f
        captured["kwargs"] = kwargs

    monkeypatch.setattr(ip, "interact", fake_interact)
    monkeypatch.setattr(ip.plt, "show", lambda: None)
    ip.tie_point_display(tpcol, igccol, surface_image=["s"], ref_image="r", tpind=2)
    # The widget is set up with the tiepoint index we asked for
    assert captured["kwargs"]["tpind"] == "2"
    assert captured["kwargs"]["scale"] == 3
    # Run the widget callback as the widget would
    captured["f"](scale=1, size="40", tpind="2")
    tpcol.__getitem__.assert_called_with(2)
    tp.display.assert_called_once_with(igccol, 40, surface_image=["s"], ref_image="r")
    tp.ic_diff.assert_called_once_with(igccol)
    title = ip.plt.gca().get_title()
    assert title == (f"GCP ID {7:d} residual" if is_gcp else "Tiepoint ID 7 residual")
    assert ip.plt.gca().get_xlim() == (0, 3)
    ip.plt.close("all")


def test_ipython_extension_hooks():
    shell = MagicMock()
    ip.load_ipython_extension(shell)
    shell.ex.assert_called_once_with("from geocal.ipython import tie_point_display")
    ip.unload_ipython_extension(shell)
