# This defines fixtures that gives the paths to various directories with
# test data
import warnings
from pathlib import Path

import pytest

from geocal import SpiceHelper, pds_to_isis


@pytest.fixture(scope="function")
def unit_test_data():
    return Path(__file__).parent.parent.parent.parent.absolute() / "unit_test_data"


@pytest.fixture(scope="function")
def stereo_unit_test_data(unit_test_data):
    return unit_test_data / "Stereo"


@pytest.fixture(scope="function")
def mspi_unit_test_data(unit_test_data):
    return unit_test_data / "mspi"


@pytest.fixture(scope="function")
def shiva_test_data(unit_test_data):
    return unit_test_data / "shiva_test_case"


# RSM sample data. This is too big to carry in our source, so we have a
# separate directory.
# This comes from http://www.gwg.nga.mil/ntb/baseline/software/testfile/rsm/samples.htm
@pytest.fixture(scope="function")
def rsm_sample_data():
    for d in ("/bigdata/smyth/SampleRsm/", "/data2/smythdata/SampleRsm/"):
        f = Path(d)
        if f.exists():
            return f
    pytest.skip("Require SampleRsm test data to run")


# Have tests that require NITF sample files be available. We skip these if not
# available, tests are nice to make sure things don't break but not essential.
# Things that really matter have small test data sets put into unit_test_data,
# but we do want the option of running larger tests when available


@pytest.fixture(scope="function")
def nitf_sample_files():
    for f in (
        Path("/bigdata/smyth/NitfSamples"),
        Path("/opt/nitf_files/NitfSamples"),
        Path("/data2/smythdata/NitfSamples/"),
        Path("/data2/smythdata/NitfSamples/"),
        Path("/Users/smyth/NitfSamples/"),
    ):
        if f.exists():
            return f
    pytest.skip("Require NitfSamples test data to run")


@pytest.fixture(scope="function")
def nitf_sample_rip(nitf_sample_files):
    # Older version, but newer version of file doesn't work with MSP software
    fname = (
        nitf_sample_files
        / "rip"
        / "07APR2005_Hyperion_331405N0442002E_SWIR172_001_L1R.ntf"
    )
    # Suppress warnings messages about MATESA. This has changed, but since
    # we can't use the newer version of the RIP we just suppress the warning
    with warnings.catch_warnings():
        warnings.filterwarnings(
            action="ignore", message=".*Error while reading TRE b'MATESA'.*"
        )
        if fname.exists():
            yield fname
        else:
            pytest.skip(f"Required file {fname} not found, so skipping test")


@pytest.fixture(scope="function")
def nitf_sample_wv2(nitf_sample_files):
    fname = nitf_sample_files / "wv2/12JAN23015358-P1BS-052654848010_01_P003.NTF"
    if fname.exists():
        return fname
    pytest.skip(f"Required file {fname} not found, so skipping test")


@pytest.fixture(scope="function")
def mars_test_data():
    if not SpiceHelper.have_spice():
        pytest.skip("require spice")
    res = Path("/bigdata/smyth/MiplMarsTest")
    if not res.exists():
        pytest.skip("Required mars test data not found")
    return res


# Real AirMSPI Level 2 (GRP) files, Hanford 2013-01-18, all nine views of the
# ELLIPSOID and TERRAIN products (about 10 GB). Part of the afids data
# directory, which is too big for the source tree.
@pytest.fixture(scope="function")
def airmspi_test_data():
    res = Path("/bigdata/smyth/afids-data/airmspi")
    if not res.exists():
        pytest.skip("Don't have the afids AirMSPI test data")
    return res


# Data is way too big to check into source, so we put it here. This means
# we have tests that can only be run on pistol. We may fold this into
# the afids data area at some point.
@pytest.fixture(scope="function")
def geocal_test_data():
    res = Path("/data/geocal_test_data")
    if not res.exists():
        pytest.skip("Don't have geocal_test_data")
    return res


@pytest.fixture(scope="function")
def geocal_test_igc(geocal_test_data):
    return geocal_test_data / "igccol_rolling_shutter.xml"


@pytest.fixture(scope="function")
def geocal_test_igc_sim_error(geocal_test_data):
    return geocal_test_data / "igccol_rolling_shutter_simulated_error.xml"


@pytest.fixture(scope="function")
def geocal_test_tpcol(geocal_test_data):
    return geocal_test_data / "tpcol.xml"


# ISIS cubes used by the (manual) ISIS tests. These are expensive to create
# (ISIS import, spiceinit, ...) so we keep a copy of them here, and the
# tests normally just use that. Run with --recreate-isis-test-data to create
# them from the PDS data instead (which tests the import also). Each entry is
# the name of the cube and the PDS file(s) (the 2nd is for HiRISE, which
# comes in 2 pieces) it is created from.
isis_test_cube_dir = Path("/bigdata/smyth/IsisTestCubes")
_mars = "/bigdata/smyth/MiplMarsTest/"
_lunar = "/raid28/tllogan/Moon_Luna_Data/"
_hirise = "/raid26/tllogan/mars_map/hirise_gale/PDS_Image_Files/"
isis_test_cube_source = {
    "ctx.cub": (_mars + "P16_007388_2049_XI_24N020W.IMG",),
    "hirise.cub": (
        _hirise + "esp_025012_1745_red0_0.img",
        _hirise + "esp_025012_1745_red0_1.img",
    ),
    "wac.cub": (_lunar + "WAC/mixed_WAC_NAC_edr_cdr/M1124549036CC.IMG",),
    "lnac.cub": (_lunar + "WAC/mixed_WAC_NAC_edr_cdr/M1124549139LE.IMG",),
    "rnac.cub": (_lunar + "WAC/mixed_WAC_NAC_edr_cdr/M1124549139RE.IMG",),
    # Sampling factor 1 instead of 2
    "lnac2.cub": (_lunar + "NAC_pilot_PDS/M1192065066LE.IMG",),
    # A CTX case where the first sample isn't 0. We no longer have the PDS
    # data for this, so it can't be recreated
    "tom_problem.cub": (),
}


def create_isis_test_cube(name, directory):
    """Create the named ISIS test cube in the given directory, return the
    path."""
    src = isis_test_cube_source[name]
    if not src:
        pytest.skip(f"Don't have the PDS data to recreate {name}")
    for f in src:
        if not Path(f).exists():
            pytest.skip(f"Required file {f} not found, so skipping test")
    res = Path(directory) / name
    pds_to_isis(src[0], str(res), pds_fname2=src[1] if len(src) > 1 else None)
    return res


@pytest.fixture(scope="function")
def isis_cube(request, isolated_dir):
    """Returns a function that takes the name of an ISIS test cube
    (e.g. "ctx.cub") and returns the full path to it. This is the saved cube
    in isis_test_cube_dir, or if --recreate-isis-test-data is given a cube
    created from PDS data in the current (temporary) directory."""
    recreate = request.config.getoption("--recreate-isis-test-data")

    def f(name):
        if recreate:
            return str(create_isis_test_cube(name, Path.cwd()))
        res = isis_test_cube_dir / name
        if not res.exists():
            pytest.skip(
                f"Saved ISIS cube {res} not found, use --recreate-isis-test-data"
            )
        return str(res)

    return f
