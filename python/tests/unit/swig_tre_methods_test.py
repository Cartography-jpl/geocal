# TRE string conversion and activation flags of the RSM adjustable parameter
# and covariance classes.
import numpy as np
import pytest

import geocal
from geocal import RsmBSubgroup


@pytest.fixture
def rsm_id(rsm_rational_polynomial):
    return geocal.RsmId(rsm_rational_polynomial, geocal.GeodeticRadianConverter())


@pytest.fixture
def hrange(igc_rpc):
    rpc = igc_rpc.rpc
    return rpc.height_offset - rpc.height_scale, rpc.height_offset + rpc.height_scale


@pytest.mark.parametrize("cls", ["RsmAdjustableParameterA", "RsmDirectCovarianceA"])
def test_rsm_a_tre_and_activate(cls, igc_rpc, rsm_id):
    c = getattr(geocal, cls)(igc_rpc, rsm_id, "triang-id")
    s = c.tre_string()
    assert len(s) > 0
    c2 = getattr(geocal, cls).read_tre_string(s)
    assert type(c2) is type(c)
    assert c2.tre_string() == s
    # Each correction can be turned on, and the TRE still round trips
    for activate in (
        c.activate_image_correction,
        c.activate_ground_rotation,
        c.activate_ground_correction,
    ):
        activate()
        s = c.tre_string()
        assert getattr(geocal, cls).read_tre_string(s).tre_string() == s
    with pytest.raises(RuntimeError):
        getattr(geocal, cls).read_tre_string("not a tre")


def test_rsm_indirect_covariance_b(igc_rpc, rsm_id, hrange):
    cov = geocal.RsmIndirectCovarianceB(igc_rpc, *hrange, rsm_id)
    cov.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
    cov.col_power = cov.row_power
    sg1 = RsmBSubgroup(np.diag([10**2] * 3), 1, 1, 0, 0, 10)
    sg2 = RsmBSubgroup(np.diag([1.0]), 1, 1, 0, 0, 100)
    cov.add_subgroup(sg1)
    cov.add_subgroup(sg2)
    assert cov.subgroup_i(0).covariance.shape == (3, 3)
    assert cov.subgroup_i(1).covariance.shape == (1, 1)
    assert cov.subgroup_i(0).covariance[0, 0] == pytest.approx(100.0)
    # The TRE needs the mapping matrix from the adjustable parameters, which
    # we haven't set up
    with pytest.raises(RuntimeError, match="mapping_matrix"):
        cov.tre_string()
    with pytest.raises(RuntimeError):
        geocal.RsmIndirectCovarianceB.read_tre_string("not a tre")
