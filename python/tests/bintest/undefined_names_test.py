import shutil
import subprocess
from pathlib import Path

import pytest

bin_dir = Path(__file__).parent.parent.parent / "bin"

# Some of the programs are only run for real on machines with data we don't
# have everywhere (AirMSPI and WorldView imagery etc.), so mistakes such as
# using a name that was never imported only show up when the program runs. This
# is a static check that catches the simple version of that (abachd and
# airmspi_dem were both broken this way).
_programs = [
    "abachd",
    "airmspi_dem",
    "boost_spice_kernel_list",
    "create_kernel_json",
    "doughnut_diff",
    "gtproj2",
    "mars_generate_rsm",
    "mars_import_vicar",
    "mars_nest",
    "msp_check",
    "pomm_generate_model",
    "rpcorrsmfwd",
    "sample_vicar_python",
    "shelve_airmspi_igc",
    "srtm_90m_create_ocean_tile",
    "usgs_create_ocean_tile",
]


@pytest.mark.skipif(shutil.which("ruff") is None, reason="need ruff to run")
@pytest.mark.parametrize("prog", _programs)
def test_no_undefined_names(prog):
    res = subprocess.run(
        [
            "ruff",
            "check",
            "--isolated",
            # No cache in the current directory, which may not be writable.
            "--no-cache",
            "--select",
            "F821,F823",
            "--output-format",
            "concise",
            str(bin_dir / prog),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert res.returncode == 0, res.stdout
