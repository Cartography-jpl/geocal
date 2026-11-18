import os

import pytest
from fixtures.require_check import require_spice

from geocal import Ecr, SpiceHelper, Time

# SPICE has a hard coded limit of 255 characters for file names and for
# the PATH_VALUES in a meta-kernel. SpiceHelper.add_kernel works around
# this by loading kernels with long paths through symbolic links in a
# temporary directory. These tests put kernels in a deeply nested
# directory to check this.


def long_dir(min_len: int = 300) -> str:
    """Create a nested directory in the current directory whose absolute
    path is at least min_len characters long. Each component is kept well
    under the 255 character file name limit of the file system."""
    d = os.path.abspath("x" * 50)
    while len(d) < min_len:
        d = os.path.join(d, "y" * 50)
    os.makedirs(d)
    return d


def kernel_string_values(s: str) -> str:
    """Strings in a SPICE text kernel are limited to 80 characters, so
    split s up using the "+" continuation."""
    t = [f"'{s[i : i + 60]}+'" for i in range(0, len(s), 60)]
    t[-1] = t[-1].replace("+'", "'")
    return ",\n  ".join(t)


def write_test_kernel(fname: str, value: float) -> None:
    """Write a text kernel that sets GEOCAL_LONG_PATH_TEST to value."""
    with open(fname, "w") as fh:
        print(
            f"""KPL/PCK
\\begindata
GEOCAL_LONG_PATH_TEST = {value}
\\begintext
""",
            file=fh,
        )


@pytest.fixture(scope="function")
def spice_reset():
    """Reset the kernel pool when we are done, so the kernels we load
    don't affect other tests run in the same process."""
    spice_data = os.environ["SPICEDATA"]
    yield
    os.environ["SPICEDATA"] = spice_data
    SpiceHelper.spice_setup("geocal.ker", True)


@require_spice
def test_kernel_file_name_too_long(isolated_dir, spice_reset):
    """A kernel whose full path is longer than 255 characters. SPICE gives
    the error SPICE(FILENAMETOOLONG) if we pass this path directly."""
    f = long_dir() + "/test.tk"
    assert len(f) > 255
    write_test_kernel(f, 42)
    SpiceHelper.add_kernel(f)
    assert SpiceHelper.kernel_loaded(f)
    assert SpiceHelper.kernel_data_double("GEOCAL_LONG_PATH_TEST") == 42


@require_spice
def test_meta_kernel_path_too_long(isolated_dir, spice_reset):
    """A meta-kernel (like $SPICEDATA/geocal.ker) whose PATH_VALUES is
    longer than 255 characters, even though the meta-kernel itself has a
    short path. SPICE gives the error SPICE(PATHTOOLONG) if we pass this
    meta-kernel directly."""
    d = long_dir()
    write_test_kernel(d + "/test.tk", 43)
    with open("test.ker", "w") as fh:
        print(
            f"""\\begindata
PATH_VALUES = (
  {kernel_string_values(d)}
)
PATH_SYMBOLS = ( 'A' )
KERNELS_TO_LOAD = ( '$A/test.tk' )
\\begintext
""",
            file=fh,
        )
    SpiceHelper.add_kernel("test.ker")
    assert SpiceHelper.kernel_loaded("test.ker")
    assert SpiceHelper.kernel_data_double("GEOCAL_LONG_PATH_TEST") == 43


@require_spice
def test_spice_data_too_long(isolated_dir, spice_reset):
    """$SPICEDATA in a long directory, which is how we ran into this. Both
    geocal.ker and its PATH_VALUES are longer than 255 characters."""
    sdata = os.environ["SPICEDATA"]
    # Values using the binary PCK and SPK kernels, with the normal SPICEDATA
    t = Time.parse_time("2020-01-01T00:00:00Z")
    q_expect = SpiceHelper.conversion_quaternion("J2000", "ITRF93", t)
    pos_expect = Ecr.sub_solar_point(t).position
    d = long_dir()
    for f in os.listdir(sdata):
        if f != "geocal.ker":
            os.symlink(f"{sdata}/{f}", f"{d}/{f}")
    # Point PATH_VALUES at the new directory, like the afids-data conda
    # package does when it installs geocal.ker
    with open(f"{sdata}/geocal.ker") as fh:
        ktext = fh.read()
    path_values = f"PATH_VALUES = (\n  {kernel_string_values(d)}\n)"
    if "PATH_VALUES" in ktext:
        start = ktext.index("PATH_VALUES")
        end = ktext.index(")", start) + 1
        ktext = ktext[:start] + path_values + ktext[end:]
    else:
        # The unit_test_data geocal.ker (make installcheck) lists the
        # kernels relative to its directory: add the path symbol.
        start = ktext.index("KERNELS_TO_LOAD")
        end = ktext.index(")", start) + 1
        kernels = ktext[start:end].replace("'", "'$A/", 1)
        kernels = kernels.replace(",\n  '", ",\n  '$A/")
        ktext = (
            ktext[:start]
            + path_values
            + "\nPATH_SYMBOLS = ( 'A' )\n"
            + kernels
            + ktext[end:]
        )
    with open(f"{d}/geocal.ker", "w") as fh:
        fh.write(ktext)
    os.environ["SPICEDATA"] = d
    SpiceHelper.spice_setup("geocal.ker", True)
    assert SpiceHelper.kernel_loaded(f"{d}/geocal.ker")
    assert SpiceHelper.fixed_frame_name(399) == "ITRF93"
    q = SpiceHelper.conversion_quaternion("J2000", "ITRF93", t)
    for i in range(1, 5):
        assert getattr(q, f"R_component_{i}") == pytest.approx(
            getattr(q_expect, f"R_component_{i}")
        )
    pos = Ecr.sub_solar_point(t).position
    assert pos == pytest.approx(pos_expect)
