import subprocess
import sys


def test_safe_matplotlib_import_bad_display():
    """With a DISPLAY that isn't there, safe_matplotlib_import falls back to
    the agg backend so pyplot works. It used to never try pyplot (so never
    fell back), and its fallback used matplotlib.use(warn=...), which
    matplotlib no longer accepts."""
    code = (
        "import os; os.environ['DISPLAY'] = ':9999'; "
        "os.environ.pop('MPLBACKEND', None); "
        "import geocal.safe_matplotlib_import; "
        "import matplotlib; import matplotlib.pyplot as plt; "
        "plt.figure(); print(matplotlib.get_backend().lower())"
    )
    res = subprocess.run(
        [sys.executable, "-c", code], capture_output=True, text=True, check=True
    )
    assert res.stdout.strip().endswith("agg")
