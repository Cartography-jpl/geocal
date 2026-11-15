# Calls of wrapped methods of Rpc, Rsm, RsmBase and RsmGrid not reached by the
# smoke table. The RPC image ground connection is the reference: an RSM fit to
# it has to agree with it.
import numpy as np
import pytest

import geocal
from geocal import Geodetic, ImageCoordinate, SimpleDem


def dem_mid(igc_rpc):
    return SimpleDem(igc_rpc.rpc.height_offset)


# ---------------------------------------------------------------------
# Rpc
# ---------------------------------------------------------------------
def test_rpc_resolution_and_jacobian(igc_rpc):
    rpc = igc_rpc.rpc
    res = rpc.resolution_meter(dem_mid(igc_rpc))
    assert 0.1 < res < 50.0
    lat, lon, h = (
        rpc.latitude_offset,
        rpc.longitude_offset,
        rpc.height_offset,
    )
    jac = rpc.image_coordinate_jac(lat, lon, h)
    assert jac.shape == (2, 3)
    # check against finite differences of image_coordinate
    gd = Geodetic(lat, lon, h)
    base = rpc.image_coordinate(gd)
    eps = 1e-6
    ic_lat = rpc.image_coordinate(Geodetic(lat + eps, lon, h))
    fd_line = (ic_lat.line - base.line) / eps
    fd_samp = (ic_lat.sample - base.sample) / eps
    assert jac[0, 0] == pytest.approx(fd_line, rel=1e-3, abs=1e-3)
    assert jac[1, 0] == pytest.approx(fd_samp, rel=1e-3, abs=1e-3)
    # An RPC has 90 parameters (not the offsets/scales), so the parameter
    # jacobian has a column for each
    jp = rpc.image_coordinate_jac_parm(gd)
    assert jp.shape[0] == 2
    jp2 = rpc.image_coordinate_jac_parm(lat, lon, h)
    assert jp2 == pytest.approx(jp)


# ---------------------------------------------------------------------
# Rsm
# ---------------------------------------------------------------------
def test_rsm_ground_coordinate(rsm, igc_rpc):
    dem = dem_mid(igc_rpc)
    h = igc_rpc.rpc.height_offset
    for ic in (ImageCoordinate(1000, 1000), ImageCoordinate(1100, 1200)):
        ref = igc_rpc.ground_coordinate_dem(ic, dem)
        # A few ways to find the intersection with the DEM / height
        for gc in (
            rsm.ground_coordinate(ic, dem),
            rsm.ground_intersection(ic, dem),
            rsm.ground_coordinate_approx_height(ic, h),
        ):
            assert geocal.distance(gc, ref) < 1.0
        gz = rsm.ground_coordinate_z(ic, h)
        assert geocal.distance(gz, ref) < 1.0
        # Polishing starts from a nearby surface point (here one 50 m too
        # high) and gets to the DEM intersection
        near = rsm.ground_coordinate_z(ic, h + 50.0)
        pol = rsm.polish_intersection(ic, dem, near)
        assert geocal.distance(pol, ref) < 0.5
        # round trip
        back, ok = rsm.image_coordinate(ref)
        assert ok
        assert (back.line, back.sample) == pytest.approx((ic.line, ic.sample), abs=0.1)


def test_rsm_jacobians(rsm, igc_rpc):
    ic = ImageCoordinate(1000, 1000)
    gc = igc_rpc.ground_coordinate_dem(ic, dem_mid(igc_rpc))
    conv = rsm.coordinate_converter
    x, y, z = conv.convert_to_coordinate(gc)
    jac = rsm.image_coordinate_jacobian(x, y, z)
    assert jac.shape == (2, 3)
    # finite difference in x (in the coordinate converters units)
    eps = 1e-6
    ic0, _ = rsm.image_coordinate(gc)
    gc1 = conv.convert_from_coordinate(x + eps, y, z)
    ic1, _ = rsm.image_coordinate(gc1)
    assert jac[0, 0] == pytest.approx((ic1.line - ic0.line) / eps, rel=1e-3, abs=1e-1)
    assert jac[1, 0] == pytest.approx(
        (ic1.sample - ic0.sample) / eps, rel=1e-3, abs=1e-1
    )
    # No adjustable parameters in this RSM
    assert rsm.image_coordinate_jac_parm(gc).shape[0] == 2


def test_rsm_data_methods(rsm, igc_rpc):
    h = igc_rpc.rpc.height_offset
    hs = igc_rpc.rpc.height_scale
    data = rsm.generate_data(igc_rpc, h - hs, h + hs, 6, 6, 3, 6)
    assert data.ndim == 2 and data.shape[1] >= 5
    # The RSM was fit to this IGC, so comparing with the data it was fit to
    # gives small differences
    cmp = rsm.compare_data(data)
    assert cmp.shape[0] == data.shape[0]
    assert np.abs(cmp).max() < 1.0
    dist = rsm.compare_data_dist(data)
    assert dist.shape == (data.shape[0],)
    assert dist.max() < 5.0
    # The mapping matrix needs an IGC with parameters, and the RPC one has none
    with pytest.raises(RuntimeError, match="nonempty jacobian"):
        rsm.mapping_matrix(igc_rpc, h - hs, h + hs, 6, 6, 3)


# ---------------------------------------------------------------------
# RsmBase (through a RsmRationalPolynomial) and RsmGrid
# ---------------------------------------------------------------------
def test_rsm_base_methods(rsm_rational_polynomial, igc_rpc):
    rp = rsm_rational_polynomial
    c = rp.clone()
    assert c is not rp
    assert type(c) is type(rp)
    gc = igc_rpc.ground_coordinate_dem(ImageCoordinate(1000, 1000), dem_mid(igc_rpc))
    x, y, z = geocal.GeodeticRadianConverter().convert_to_coordinate(gc)
    jac = rp.image_coordinate_jacobian(x, y, z)
    assert jac.shape == (2, 3)
    zg = rp.initial_guess_z(1000.0, 1000.0)
    assert rp.min_z <= zg <= rp.max_z
    # Zero crossing check of the denominator on the fit domain
    assert isinstance(rp.check_zero_crossing(0.1), bool)
    # set_z_range is only used by the multi section / grid classes, it does
    # nothing for a rational polynomial
    zmin = rp.min_z
    rp.set_z_range(zg - 100, zg + 100)
    assert rp.min_z == zmin


def test_rsm_base_generate_and_fit_data(igc_rpc):
    conv = geocal.GeodeticRadianConverter()
    h = igc_rpc.rpc.height_offset
    hs = igc_rpc.rpc.height_scale
    gd = igc_rpc.ground_coordinate_dem(ImageCoordinate(1000, 1000), dem_mid(igc_rpc))
    x0, y0, _ = conv.convert_to_coordinate(gd)
    data = geocal.RsmBase.generate_data(
        igc_rpc,
        conv,
        x0 - 1e-3,
        x0 + 1e-3,
        y0 - 1e-3,
        y0 + 1e-3,
        h - hs,
        h + hs,
        4,
        4,
        3,
    )
    # (line/sample, x, y, z)
    assert data.shape == (2, 4, 4, 3)
    assert np.isfinite(data).all()


def test_rsm_grid_methods(rsm_grid, igc_rpc):
    g = rsm_grid
    assert g.number_x(0) > 0 and g.number_y(0) > 0
    assert isinstance(g.x_offset(0), int) and isinstance(g.y_offset(0), int)
    assert g.tre_size() > 0
    gc = igc_rpc.ground_coordinate_dem(ImageCoordinate(1000, 1000), dem_mid(igc_rpc))
    x, y, z = geocal.GeodeticRadianConverter().convert_to_coordinate(gc)
    jac = g.image_coordinate_jacobian(x, y, z)
    assert jac.shape == (2, 3)
    assert g.image_coordinate_jacobian(x, y, z, False).shape == (2, 3)
    g.extrapolate_x_direction()
    g.extrapolate_y_direction()
    g.extrapolate_z_direction()


@pytest.mark.parametrize(
    "cls",
    [
        geocal.RsmAdjustableParameterA,
        geocal.RsmAdjustableParameterB,
        geocal.RsmDirectCovarianceA,
        geocal.RsmIndirectCovarianceB,
        geocal.RsmBParameterDesc,
    ],
)
def test_rsm_default_constructed_print(cls):
    """Printing a default constructed object used to segfault (null
    coordinate converter)."""
    assert "(none)" in str(cls())


# ---------------------------------------------------------------------
# std::optional members (RsmId, RsmRationalPolynomial): None for empty, in
# and out, also through pickle; a value of the wrong type raises
# ---------------------------------------------------------------------
def test_rsm_optional_members(rsm):
    import pickle

    rid = rsm.rsm_id
    rid.full_number_line = 100
    rid.full_number_sample = None
    assert rid.full_number_line == 100
    assert rid.full_number_sample is None
    r2 = pickle.loads(pickle.dumps(rid))
    assert r2.full_number_line == 100
    assert r2.full_number_sample is None
    rid.full_number_line = None
    assert pickle.loads(pickle.dumps(rid)).full_number_line is None
    with pytest.raises(TypeError):
        rid.full_number_line = "abc"
    rp = geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3)
    assert rp.line_fit_error is None
    rp.line_fit_error = 1.5
    rp2 = pickle.loads(pickle.dumps(rp))
    assert rp2.line_fit_error == 1.5
    assert rp2.sample_fit_error is None
    with pytest.raises(TypeError):
        rp.sample_fit_error = "abc"
