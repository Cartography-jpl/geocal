import os
import subprocess

import pytest

import geocal


def test_create_kernel_json(isolated_dir, unit_test_data):
    """Use the PDS label (.lbl) files for the kernels, which don't need the
    SPICE brief programs."""
    pytest.importorskip("jsonpickle")
    spk = unit_test_data / "mars_kernel/mro_kernel/spk"
    subprocess.check_call(
        [
            "create_kernel_json",
            f"--spk-glob={spk}/mro_*_ssd_mro110c.lbl",
            f"--ck-glob={spk}/mro_psp[1-3]_*.lbl",
            "kernel.json",
        ]
    )
    d = geocal.read_shelve("kernel.json")
    assert set(d.keys()) == {"ck_kernel", "spk_kernel"}
    tm = geocal.Time.parse_time("2008-02-23T03:36:10.894Z")
    # Same as test in pds_label_test, for kernel covering this time
    assert d["spk_kernel"].kernel(tm) == f"{spk}/mro_psp6_ssd_mro110c.bsp"
    # The ck pattern only covers a subset of the kernels, so this time that
    # is in psp6 can't be found there.
    with pytest.raises(ValueError):
        d["ck_kernel"].kernel(tm)
    # But the time at the start of psp1 can be.
    d1 = geocal.pds_label(spk / "mro_psp1_ssd_mro110c.lbl")
    tm1 = geocal.Time.parse_time(d1["START_TIME"]) + 10.0
    assert d["ck_kernel"].kernel(tm1) == f"{spk}/mro_psp1_ssd_mro110c.bsp"


@pytest.fixture
def isis_env(isolated_dir, monkeypatch):
    # find_isis_kernel only needs these set, it never runs ISIS. Files that
    # already exist are used directly.
    os.makedirs("isisdata/base/kernels/lsk")
    monkeypatch.setenv("ISISROOT", os.getcwd())
    monkeypatch.setenv("ISISDATA", os.getcwd() + "/isisdata")
    monkeypatch.setenv("SPICECACHE", os.getcwd() + "/cache")


def test_boost_spice_kernel_list(isis_env, unit_test_data):
    k1 = str(unit_test_data / "spice/lsk/naif0012.tls")
    k2 = str(unit_test_data / "mars_kernel/mro_kernel/mro.ker")
    klist = geocal.SpiceKernelList([k1, k2], True)
    res = subprocess.run(
        ["boost_spice_kernel_list"],
        input=geocal.serialize_write_binary_string(klist),
        capture_output=True,
        check=True,
    )
    klist2 = geocal.serialize_read_binary_generic_string(res.stdout)
    assert list(klist2.kernel_list) == [k1, k2]


def test_boost_spice_kernel_list_isis_variable(isis_env):
    """A "$base" kernel that exists in ISISDATA is replaced with its full
    path."""
    fname = os.getcwd() + "/isisdata/base/kernels/lsk/naif0012.tls"
    with open(fname, "w") as fh:
        fh.write("fake kernel")
    klist = geocal.SpiceKernelList(["$base/kernels/lsk/naif0012.tls"], True)
    res = subprocess.run(
        ["boost_spice_kernel_list"],
        input=geocal.serialize_write_binary_string(klist),
        capture_output=True,
        check=True,
    )
    assert list(
        geocal.serialize_read_binary_generic_string(res.stdout).kernel_list
    ) == [fname]
