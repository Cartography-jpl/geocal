import runpy
import sys

import matplotlib.pyplot as plt
import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import bin_dir, make_stereo_shelf

import geocal


@pytest.fixture
def tp_show_data(isolated_dir, stereo_unit_test_data):
    """Shelf with the igccol, a tie point collection with a normal tie point
    and a GCP seen in all 3 images, the reference image, and the images
    projected to the reference image"""
    make_stereo_shelf(stereo_unit_test_data)
    dem = geocal.read_shelve("dem_initial.xml")
    igccol = geocal.read_shelve("igc.xml")
    ref = geocal.VicarLiteRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    geocal.write_shelve("ref.bin", ref)
    tpcol = geocal.TiePointCollection()
    for k, (x, y) in enumerate([(600, 500), (500, 700)]):
        gp = dem.surface_point(ref.ground_coordinate(x, y))
        tp = geocal.TiePoint(igccol.number_image)
        tp.id = k + 1
        tp.is_gcp = k == 1
        tp.ground_location = gp
        for i in range(igccol.number_image):
            tp.image_coordinate(i, igccol.image_coordinate(i, gp))
        tpcol.append(tp)
    geocal.write_shelve("tpcol.xml", tpcol)
    projected = [
        geocal.IgcMapProjected(ref.map_info, igccol.image_ground_connection(i))
        for i in range(igccol.number_image)
    ]
    # Output of surface_image_project, a GenericObjectMap keyed by image index
    m = geocal.GenericObjectMap()
    for i, p in enumerate(projected):
        m[str(i)] = p
    geocal.write_shelve("projected.bin", m)
    return projected


def run_tp_show(monkeypatch, *args):
    """Run tp_show in this process (starting a python process takes a few
    seconds), with plt.show replaced by a function that saves the figure we
    would have displayed. Returns that figure."""
    figs = []
    monkeypatch.setattr(plt, "show", lambda *a, **k: figs.append(plt.gcf()))
    monkeypatch.setattr(sys, "argv", ["tp_show", *[str(a) for a in args]])
    runpy.run_path(str(bin_dir / "tp_show"), run_name="__main__")
    assert len(figs) == 1
    return figs[0]


@require_serialize
def test_tp_show(tp_show_data, monkeypatch):
    fig = run_tp_show(monkeypatch, "igc.xml", "tpcol.xml", "0")
    # One panel per image, titled with the image title
    assert [ax.get_title() for ax in fig.axes] == ["Image 1", "Image 2", "Image 3"]
    fig.savefig("tp.png")
    assert plt.imread("tp.png").shape[2] >= 3


@require_serialize
def test_tp_show_ref_image(tp_show_data, monkeypatch):
    """With a reference image and a GCP, there is an extra panel for the
    reference image. Number row is also used for the layout"""
    fig = run_tp_show(
        monkeypatch,
        "--ref-image=ref.bin",
        "--number-row=1",
        "--size=100",
        "igc.xml",
        "tpcol.xml",
        "1",
    )
    assert [ax.get_title() for ax in fig.axes] == [
        "Image 1",
        "Image 2",
        "Image 3",
        "Reference Image",
    ]
    # One row means all the panels are at the same height
    assert len({round(ax.get_position().y0, 3) for ax in fig.axes}) == 1
    # Size is the size of the chip displayed
    assert fig.axes[0].images[0].get_array().shape[0] <= 100


@require_serialize
def test_tp_show_project_ref_image(tp_show_data, monkeypatch):
    fig = run_tp_show(
        monkeypatch,
        "--ref-image=ref.bin",
        "--project-ref-image",
        "--size=100",
        "igc.xml",
        "tpcol.xml",
        "1",
    )
    assert len(fig.axes) == 4


@require_serialize
def test_tp_show_surface_image(tp_show_data, monkeypatch):
    fig = run_tp_show(
        monkeypatch,
        "--size=100",
        "igc.xml",
        "tpcol.xml",
        "projected.bin",
        "0",
    )
    assert [ax.get_title() for ax in fig.axes] == ["Image 1", "Image 2", "Image 3"]


@require_serialize
def test_tp_show_surface_image_list(tp_show_data, monkeypatch):
    """Older versions of surface_image_project wrote a plain python list
    (which can't be held in a .xml/.bin file), which we still accept."""
    projected = tp_show_data
    real_read_shelve = geocal.read_shelve

    def read_shelve(fname):
        if fname == "projected_list":
            return projected
        return real_read_shelve(fname)

    monkeypatch.setattr(geocal, "read_shelve", read_shelve)
    fig = run_tp_show(
        monkeypatch, "--size=100", "igc.xml", "tpcol.xml", "projected_list", "0"
    )
    assert [ax.get_title() for ax in fig.axes] == ["Image 1", "Image 2", "Image 3"]


@require_serialize
def test_tp_show_bad_index(tp_show_data, monkeypatch):
    with pytest.raises(IndexError):
        run_tp_show(monkeypatch, "igc.xml", "tpcol.xml", "10")
