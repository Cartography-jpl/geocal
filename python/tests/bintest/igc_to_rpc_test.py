import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

import geocal


def check_rpc_igc(igc_in, igc_out, hmin, hmax, tol=0.1):
    """The RPC should reproduce the original IGC over the image and height
    range it was fit for"""
    for ln in (10, igc_in.number_line / 2, igc_in.number_line - 10):
        for smp in (10, igc_in.number_sample / 2, igc_in.number_sample - 10):
            for h in (hmin, (hmin + hmax) / 2, hmax):
                gp = igc_in.ground_coordinate_dem(
                    geocal.ImageCoordinate(ln, smp), geocal.SimpleDem(h)
                )
                ic1 = igc_in.image_coordinate(gp)
                ic2 = igc_out.image_coordinate(gp)
                assert ic2.line == pytest.approx(ic1.line, abs=tol)
                assert ic2.sample == pytest.approx(ic1.sample, abs=tol)


def rpc_igc(rpc):
    """The fixture RPC's image as an igc (a ConstantRasterImage, so the shelve
    is small). generate_rpc of the push broom fixture raises: a 78 term fit
    of it has a denominator that changes sign in the image (decision D5,
    finding 158), see test_igc_to_rpc_pole."""
    return geocal.RpcImageGroundConnection(
        rpc,
        geocal.SimpleDem(),
        geocal.ConstantRasterImage(
            int(rpc.line_offset * 2), int(rpc.sample_offset * 2), 0
        ),
    )


@require_serialize
def test_igc_to_rpc(isolated_dir, rpc):
    igc_in = rpc_igc(rpc)
    geocal.write_shelve("igc.xml", igc_in)
    run_bin(
        "igc_to_rpc",
        "--grid-number=10",
        "igc.xml",
        "rpc_igc.xml",
    )
    igc_out = geocal.read_shelve("rpc_igc.xml")
    assert isinstance(igc_out, geocal.RpcImageGroundConnection)
    # Default height range is 0 to 2000 m
    rpc = igc_out.rpc
    assert rpc.height_offset == pytest.approx(1000.0)
    assert rpc.height_scale == pytest.approx(1000.0)
    check_rpc_igc(igc_in, igc_out, 0.0, 2000.0)
    # By default we don't fit any parameters
    assert not any(rpc.fit_line_numerator)
    assert not any(rpc.fit_sample_numerator)
    assert not igc_out.fit_height_offset


@require_serialize
def test_igc_to_rpc_options(isolated_dir, rpc):
    igc_in = rpc_igc(rpc)
    geocal.write_shelve("igc.xml", igc_in)
    run_bin(
        "igc_to_rpc",
        "--grid-number=10",
        "--height-min=100",
        "--height-max=500",
        "--rpc-line-fit=0,3",
        "--rpc-sample-fit=1",
        "--fit-height-offset",
        "igc.xml",
        "rpc_igc.xml",
    )
    igc_out = geocal.read_shelve("rpc_igc.xml")
    rpc = igc_out.rpc
    assert rpc.height_offset == pytest.approx(300.0)
    assert rpc.height_scale == pytest.approx(200.0)
    assert [i for i, v in enumerate(rpc.fit_line_numerator) if v] == [0, 3]
    assert [i for i, v in enumerate(rpc.fit_sample_numerator) if v] == [1]
    assert igc_out.fit_height_offset
    check_rpc_igc(igc_in, igc_out, 100.0, 500.0)


@require_serialize
def test_igc_to_rpc_pole(isolated_dir, igc_two_meter_pushbroom):
    # The 78 term fit of this push broom has a denominator that changes sign
    # in the image (an RPC with a pole): refused with an error that says so
    geocal.write_shelve("igc.xml", igc_two_meter_pushbroom)
    r = run_bin("igc_to_rpc", "--grid-number=10", "igc.xml", "rpc_igc.xml", check=False)
    assert r.returncode != 0
    assert "pole" in r.stderr


@require_serialize
def test_igc_to_rpc_bad_input(isolated_dir):
    r = run_bin("igc_to_rpc", "nothere.xml", "out.xml", check=False)
    assert r.returncode != 0
