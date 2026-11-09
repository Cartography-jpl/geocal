try:
    from osgeo import ogr

    from geocal import ShapeFile, ShapeLayer
except ImportError:
    # Let this fail, it just means we can't run the unit test
    pass
import shutil

import pytest


@pytest.mark.skip(
    reason="Test data FRST_POIof090514.shp isn't in unit_test_data, and test needs updating"
)
def test_read(unit_test_data):
    """Test basic reading"""
    try:
        ShapeFile  # noqa: B018
    except NameError:
        pytest.skip("ShapeFile not available")
    sf = ShapeFile(str(unit_test_data / "FRST_POIof090514.shp"))
    assert sf.file_name, "FRST_POIof090514.shp"
    assert list(sf.keys()) == ["FRST_POIof090514"]
    assert sf["FRST_POIof090514"].name == "FRST_POIof090514"
    assert sf["FRST_POIof090514"].field_list == ["GM_LAYER", "GM_TYPE", "NAME", "LAYER"]
    assert len(sf["FRST_POIof090514"]) == 11
    assert sf["FRST_POIof090514"][3]["NAME"] == "Point_4"


@pytest.mark.skip(
    reason="Needs poi.shp/footprint.shp data that isn't available, and test needs updating"
)
def test_footprint_poi_intersect(unit_test_data):
    """Test finding footprints that match a particular POI set."""
    try:
        ShapeFile  # noqa: B018
    except NameError:
        pytest.skip("ShapeFile not available")
    sh = ShapeFile(str(unit_test_data / "poi.shp"))
    fp = ShapeFile(str(unit_test_data / "footprint.shp"))
    ly = fp["footprint"]
    assert len(ly) == 16830
    ly.set_spatial_filter(sh["poi"].geometry_collection())
    ly.set_attribute_filter("Camera = 1")
    assert len(ly) == 30


@pytest.mark.skip(
    reason="Not currently working, needs to be updated for current ShapeFile/ogr"
)
def test_write():
    """Test basic writing"""
    try:
        ShapeFile  # noqa: B018
    except NameError:
        pytest.skip("ShapeFile not available")
    shutil.rmtree("test_dir", True)
    with ShapeFile("test_dir", "w") as f:
        lay = f.add_layer(
            "test",
            ogr.wkbPolygon,
            [["File", ogr.OFTString, 100], ["Row", ogr.OFTInteger]],
        )
        lay.add_feature(
            {
                "File": "f1.txt",
                "Row": 10,
                "Geometry": ShapeLayer.polygon_2d([(1, 1), (2, 1), (2, 2), (1, 2)]),
            }
        )
        lay.add_feature(
            {
                "File": "f2.txt",
                "Row": 11,
                "Geometry": ShapeLayer.polygon_2d([(1, 1), (3, 1), (3, 3), (1, 3)]),
            }
        )
        lay = f.add_layer(
            "test2",
            ogr.wkbPoint,
            [["File2", ogr.OFTString, 100], ["Row2", ogr.OFTInteger]],
        )
        lay.add_feature(
            {
                "File2": "f3.txt",
                "Row2": 12,
                "Geometry": ShapeLayer.point_2d(1, 1),
                "Style": "BRUSH(fc:#0000FF)",
            }
        )
        lay.add_feature(
            {"File2": "f4.txt", "Row2": 13, "Geometry": ShapeLayer.point_2d(2, 2)}
        )
    f = ShapeFile("test_dir")
    assert f.file_name == "test_dir"
    assert f.layers["test2"] is not None
    assert f.layers["test"] is not None


def _make_file(dirname):
    with ShapeFile(dirname, "w") as f:
        lay = f.add_layer(
            "test",
            ogr.wkbPolygon,
            [["File", ogr.OFTString, 100], ["Row", ogr.OFTInteger]],
        )
        lay.add_feature(
            {
                "File": "f1.txt",
                "Row": 10,
                "Geometry": ShapeLayer.polygon_2d([(1, 1), (2, 1), (2, 2), (1, 2)]),
            }
        ).add_feature(
            {
                "File": "f2.txt",
                "Row": 11,
                "Geometry": ShapeLayer.polygon_2d([(1, 1), (3, 1), (3, 3), (1, 3)]),
            }
        )
        lay2 = f.add_layer(
            "pts",
            ogr.wkbPoint,
            [["Name", ogr.OFTString, 20], ["Val", ogr.OFTReal, 10, 3]],
        )
        for i in range(5):
            lay2.add_feature(
                {
                    "Name": f"Point_{i + 1}",
                    "Val": 0.5 * i,
                    "Geometry": ShapeLayer.point_2d(i, 10 + i),
                    "Style": "BRUSH(fc:#0000FF)",
                }
            )


def test_write_and_read(isolated_dir):
    _make_file("test_dir")
    f = ShapeFile("test_dir")
    assert f.file_name == "test_dir"
    assert sorted(f.keys()) == ["pts", "test"]
    assert len(f) == 2
    assert set(iter(f)) == {"pts", "test"}
    lay = f["test"]
    assert lay.name == "test"
    assert lay.field_list == ["File", "Row"]
    assert len(lay) == 2
    assert lay[1]["File"] == "f2.txt"
    assert lay[1]["Row"] == 11
    # Polygon area from a hand calculation: 2x2 square
    # Keep the feature alive, the geometry is a reference into it
    ft1 = lay[1]
    ft0 = lay[0]
    assert ft1["Geometry"].GetArea() == pytest.approx(4.0)
    assert ft0["Geometry"].GetArea() == pytest.approx(1.0)
    pts = f["pts"]
    assert len(pts) == 5
    assert pts[3]["Name"] == "Point_4"
    assert pts[3]["Val"] == pytest.approx(1.5)
    ft = pts[3]
    g = ft["Geometry"]
    assert (g.GetX(), g.GetY()) == (3.0, 13.0)
    # Iterating the layer (Sequence mixin)
    assert [ft["Name"] for ft in pts] == [f"Point_{i}" for i in range(1, 6)]


def test_feature_mapping(isolated_dir):
    _make_file("test_dir")
    f = ShapeFile("test_dir")
    ft = f["test"][0]
    assert ft.keys() == ["Geometry", "File", "Row"]
    assert list(ft) == ["Geometry", "File", "Row"]
    assert len(ft) == 3
    with pytest.raises(KeyError):
        ft["Missing"]


def test_layer_index_error(isolated_dir):
    _make_file("test_dir")
    f = ShapeFile("test_dir")
    with pytest.raises(IndexError):
        f["test"][2]
    with pytest.raises(IndexError):
        f["test"][-1]


def test_filters(isolated_dir):
    _make_file("test_dir")
    f = ShapeFile("test_dir")
    pts = f["pts"]
    # Points are at (i, 10+i), i = 0..4
    pts.set_filter_rect(1.5, 11.5, 3.5, 13.5)
    assert [ft["Name"] for ft in pts] == ["Point_3", "Point_4"]
    pts.clear_filter()
    assert len(pts) == 5
    pts.set_attribute_filter("Val >= 1.0")
    assert len(pts) == 3
    pts.set_filter_rect(-1, -1, 2.5, 20)
    assert [ft["Name"] for ft in pts] == ["Point_3"]
    pts.clear_filter()
    assert len(pts) == 5
    # Spatial filter with a polygon geometry
    pts.set_spatial_filter(
        ShapeLayer.polygon_2d([(-1, 9), (1.5, 9), (1.5, 12), (-1, 12)])
    )
    assert len(pts) == 2


def test_geometry_collection(isolated_dir):
    _make_file("test_dir")
    f = ShapeFile("test_dir")
    gc = f["pts"].geometry_collection()
    assert gc.GetGeometryCount() == 5
    assert gc.GetGeometryRef(2).GetX() == 2.0
    # Use as a filter on the other layer (same area)
    f["test"].set_spatial_filter(f["test"].geometry_collection())
    assert len(f["test"]) == 2


def test_polygon_with_hole():
    """Interior rings are subtracted from the area"""
    g = ShapeLayer.polygon_2d(
        [(0, 0), (4, 0), (4, 4), (0, 4)], [(1, 1), (2, 1), (2, 2), (1, 2)]
    )
    assert g.GetGeometryCount() == 2
    assert g.GetArea() == pytest.approx(15.0)
    ring = ShapeLayer.linear_ring_2d([(0, 0), (1, 0), (1, 1)])
    assert ring.GetPointCount() == 3


def test_modes_and_errors(isolated_dir):
    with pytest.raises(RuntimeError, match="Invalid mode"):
        ShapeFile("test_dir", "x")
    with pytest.raises(RuntimeError, match="No such file|Error opening"):
        ShapeFile("does_not_exist.shp")


def test_close_twice(isolated_dir):
    f = ShapeFile("test_dir", "w")
    f.add_layer("a", ogr.wkbPoint, [["N", ogr.OFTInteger]])
    f.close()
    f.close()
    assert f.data_source is None


def test_single_shp_file(isolated_dir):
    """A .shp file has one layer named after the file"""
    with ShapeFile("single.shp", "w") as f:
        f.add_layer("single", ogr.wkbPoint, [["N", ogr.OFTInteger]]).add_feature(
            {"N": 7, "Geometry": ShapeLayer.point_2d(1, 2)}
        )
    f = ShapeFile("single.shp")
    assert list(f.keys()) == ["single"]
    assert f["single"][0]["N"] == 7


# Note ShapeFile.__init__ has a check that is meant to remove an existing .shp
# before rewriting, but compares splitext's tuple to '.shp' so is dead code.
# OGR overwrites anyways, which is what we test here.
def test_overwrite_shp(isolated_dir):
    for val in (1, 2):
        with ShapeFile("over.shp", "w") as f:
            f.add_layer("over", ogr.wkbPoint, [["N", ogr.OFTInteger]]).add_feature(
                {"N": val, "Geometry": ShapeLayer.point_2d(1, 2)}
            )
    f = ShapeFile("over.shp")
    assert len(f["over"]) == 1
