import geocal.landsat_update as lu
from geocal import LandsatUpdate


def test_landsat_update_tiles(monkeypatch):
    """LandsatUpdate normally reads tile names from /bigdata. Here we supply
    a fake directory listing, and check the layout of the tiles."""
    names = [
        "n40w080_gcp_15m_b8.vic",
        "n41w080_gcp_15m_b8.vic",
        "n40w079_gcp_15m_b8.vic",
        "s02e010_gcp_15m_b8.vic",  # Far away, southern/eastern hemisphere
        "junk.vic",  # Doesn't match name pattern, ignored
    ]
    monkeypatch.setattr(
        lu.glob, "glob", lambda pat: [f"/nonexistent/{n}" for n in names]
    )
    lu_all = LandsatUpdate()
    mi = lu_all.map_info
    # Tolerance is half a pixel (1/14400 degree), pixel coordinates are pixel
    # centers. Bounding box covers lon -80 to 10 (90 degrees), lat -2 to 42
    # (1 degree is 7200 pixels, tiles are 7200 pixels with 1 degree spacing).
    assert mi.number_x_pixel == 7200 * 91
    assert mi.number_y_pixel == 7200 * 44
    ulc = mi.ground_coordinate(0, 0)
    assert abs(ulc.longitude - (-80)) < 1e-4
    assert abs(ulc.latitude - 42) < 1e-4
    lrc = mi.ground_coordinate(mi.number_x_pixel, mi.number_y_pixel)
    assert abs(lrc.longitude - 11) < 1e-4
    assert abs(lrc.latitude - (-2)) < 1e-4
