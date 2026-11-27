import pickle

import pytest
from fixtures.require_check import require_afids_data, require_serialize

from geocal import (
    Geodetic,
    SimpleDatum,
    SrtmDem,
    SrtmDemData,
    SrtmLwmData,
)


# Synthetic tile directory, see unit_test_data/srtm_synthetic/make_tiles.py.
# The height is exactly linear in lat/lon, so bilinear interpolation
# reproduces it.
def synthetic_height(lat, lon):
    return 11000.5 + 7200 * (lon + 119) + 3600 * (lat - 37)


@pytest.fixture()
def srtm_dir(unit_test_data):
    return str(unit_test_data / "srtm_synthetic")


def test_srtm_dem_heights(srtm_dir):
    d = SrtmDem(srtm_dir, True, SimpleDatum(10.0))
    assert d.directory_base == srtm_dir
    for lat, lon in [
        (34.5, -118.99985),
        (35.00005, -118.99985),  # across the lat 35 tile boundary
        (36.9998, -118.00003),  # across the lon -118 tile boundary
        (36.9998, -117.99995),
    ]:
        g = Geodetic(lat, lon)
        assert d.height_datum(g) == pytest.approx(synthetic_height(lat, lon), abs=1e-6)
        assert d.height_reference_surface(g) == pytest.approx(
            synthetic_height(lat, lon) + 10.0, abs=1e-6
        )


def test_srtm_dem_no_coverage(srtm_dir):
    d = SrtmDem(srtm_dir, True, SimpleDatum(10.0))
    with pytest.raises(RuntimeError):
        d.height_datum(Geodetic(50.0, 10.0))
    with pytest.raises(RuntimeError):
        d.height_datum(Geodetic(34.5, -118.5))
    d2 = SrtmDem(srtm_dir, False, SimpleDatum(10.0))
    assert d2.height_reference_surface(Geodetic(50.0, 10.0)) == pytest.approx(
        0.0, abs=1e-8
    )


def test_srtm_data_and_lwm(srtm_dir):
    d = SrtmDemData(srtm_dir)
    assert d.read(2, 3) == 11005
    lwm = SrtmLwmData(srtm_dir)
    assert lwm.read(100, 3) == 3
    assert lwm.read(5000, 1) == 0


def test_srtm_dem_bad_directory(tmp_path):
    with pytest.raises(RuntimeError):
        SrtmDem(str(tmp_path), True, SimpleDatum(0.0))


@require_serialize
def test_srtm_dem_pickle(srtm_dir, monkeypatch):
    # Unpickling creates a default SrtmDem first, which uses ELEV_ROOT
    monkeypatch.setenv("ELEV_ROOT", srtm_dir)
    d = SrtmDem(srtm_dir, True, SimpleDatum(10.0))
    d2 = pickle.loads(pickle.dumps(d))
    assert d2.directory_base == srtm_dir
    g = Geodetic(34.5, -118.99985)
    assert d2.height_reference_surface(g) == pytest.approx(
        d.height_reference_surface(g), abs=1e-8
    )


@require_afids_data
def test_srtm_dem_default_datum(srtm_dir):
    """Without a datum, SrtmDem uses a DatumGeoid96 made for it (the binding
    no longer makes one at import, which needed AFIDS_VDEV_DATA to import
    geocal at all); None is the same as leaving it out."""
    d = SrtmDem(srtm_dir, True)
    assert type(d.datum).__name__ == "DatumGeoid96"
    d2 = SrtmDem(srtm_dir, True, None)
    assert type(d2.datum).__name__ == "DatumGeoid96"
    assert d.datum is not d2.datum
