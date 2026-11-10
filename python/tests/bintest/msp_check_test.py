import subprocess

import numpy as np
import pytest
from fixtures.require_check import require_msp, require_pynitf

pynitf = pytest.importorskip("pynitf")


def _nitf_with_rsm(rsm, fname="msp_check.ntf"):
    f = pynitf.NitfFile()
    for iid1 in ("Image 1", "Other"):
        img = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
        img.subheader.idlvl = len(f.image_segment) + 1
        img.subheader.iid1 = iid1
        for i in range(9):
            for j in range(10):
                img[0, i, j] = (i + j) % 256
        f.image_segment.append(pynitf.NitfImageSegment(img))
    rsm.rsm_id.full_number_line = 9
    rsm.rsm_id.full_number_sample = 10
    f.image_segment[0].rsm = rsm
    f.write(fname)
    return fname


def _run(*args):
    return subprocess.run(
        ["msp_check", *args], capture_output=True, text=True, check=False
    )


@require_pynitf
def test_msp_check_no_image_selected(isolated_dir, rsm):
    """If the iid1 regex doesn't select anything there is nothing to fail."""
    fname = _nitf_with_rsm(rsm)
    res = _run("--rsm", fname, "^nothing_like_this$")
    assert res.returncode == 0
    assert "Check succeed" in res.stdout
    assert "Plugin" not in res.stdout


# The following need the MSP library, so can't be run on all machines.
# Note that these haven't been verified on a machine with MSP.
@require_msp
@require_pynitf
def test_msp_check_rsm(isolated_dir, rsm):
    fname = _nitf_with_rsm(rsm)
    res = _run("--rsm", fname, "Image 1")
    assert res.returncode == 0, res.stdout
    assert "Plugin:  RSM" in res.stdout
    assert "Check succeed" in res.stdout


@require_msp
@require_pynitf
def test_msp_check_missing_plugin(isolated_dir, rsm):
    """The file only has RSM for the first image, GLAS and the second image
    should fail."""
    fname = _nitf_with_rsm(rsm)
    res = _run("--glas", fname, "Image 1")
    assert res.returncode == 1
    assert "Check failed" in res.stdout
    res = _run("--rsm", fname, "Other")
    assert res.returncode == 1
    assert "Check failed" in res.stdout
    # Regex matches both images, one of which fails
    res = _run("--rsm", fname, ".*")
    assert res.returncode == 1
