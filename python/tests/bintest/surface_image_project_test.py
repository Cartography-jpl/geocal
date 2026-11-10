import os

import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import make_stereo_shelf, run_bin

import geocal


@pytest.fixture
def stereo_shelf(isolated_dir, stereo_unit_test_data):
    make_stereo_shelf(stereo_unit_test_data)
    ref = geocal.VicarLiteRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    geocal.write_shelve("ref.bin", ref)
    return ref


def run_project(*args):
    return run_bin(
        "surface_image_project",
        "--grid-spacing=20",
        "--ref-image=ref.bin",
        *args,
        "igc.xml",
        "surf",
        "surf.bin",
    )


def read_surf():
    """The output is a GenericObjectMap with keys "0", "1", ...; return the
    images as a list."""
    m = geocal.read_shelve("surf.bin")
    assert isinstance(m, geocal.GenericObjectMap)
    return [m[str(i)] for i in range(len(m.keys()))]


def center_window(img, size=100):
    ln, smp = img.number_line // 2, img.number_sample // 2
    return img.read_double(ln - size // 2, smp - size // 2, size, size)


@require_serialize
@require_vicar
def test_surface_image_project(stereo_shelf):
    """All three images are projected to the same map as the base image, which
    uses the reference image resolution."""
    r = run_project()
    assert "Done with 2" in r.stdout
    surf = read_surf()
    igccol = geocal.read_shelve("igc.xml")
    assert len(surf) == 3
    mi0 = surf[0].map_info
    assert mi0.resolution_meter == pytest.approx(
        stereo_shelf.map_info.resolution_meter, rel=1e-3
    )
    for i, img in enumerate(surf):
        assert os.path.exists(f"surf{i}.img")
        # Same projection and extent for all the images
        assert img.map_info.ulc_x == pytest.approx(mi0.ulc_x)
        assert img.map_info.ulc_y == pytest.approx(mi0.ulc_y)
        assert img.number_line == surf[0].number_line
        assert img.number_sample == surf[0].number_sample
        # The projected image is the original image at the right place. Take
        # the center of the projected image, and compare to the original.
        igc = igccol.image_ground_connection(i)
        d = center_window(img, 40)
        ln, smp = img.number_line // 2, img.number_sample // 2
        expect = np.empty_like(d)
        for j in range(d.shape[0]):
            for k in range(d.shape[1]):
                gp = igc.dem.surface_point(
                    img.ground_coordinate(ln - 20 + j, smp - 20 + k)
                )
                ic = igc.image_coordinate(gp)
                expect[j, k] = igc.image.read_double(
                    int(round(ic.line)), int(round(ic.sample)), 1, 1
                )[0, 0]
        assert d.std() > 20
        assert np.corrcoef(d.ravel(), expect.ravel())[0, 1] > 0.9


@require_serialize
@require_vicar
def test_surface_image_project_cover_scale(stereo_shelf):
    """With --cover-image each image covers its own area, and --scale scales
    the data. Note this also covers a combination (--cover-image with --scale)
    that failed because the cover was calculated on the scaled igc."""

    def read_all(surf):
        return [
            (
                s.number_line,
                s.number_sample,
                s.read_double(0, 0, s.number_line, s.number_sample),
            )
            for s in surf
        ]

    # The output files have the same names, so read the data before the
    # second run overwrites it
    run_project("--cover-image", "--base-image-index=1", "--scale=0.5")
    scaled = read_all(read_surf())
    run_project("--cover-image", "--base-image-index=1")
    unscaled = read_all(read_surf())
    # The images are not at the same place, so the sizes differ
    assert len({(nl, ns) for nl, ns, _ in unscaled}) == 3
    for (nls, nss, ds), (nlu, nsu, du) in zip(scaled, unscaled, strict=True):
        assert (nls, nss) == (nlu, nsu)
        good = du > 0
        assert good.sum() > 0.5 * du.size
        # HALF output, so values are rounded
        assert np.abs(ds[good] - du[good] * 0.5).max() <= 1.0


@require_serialize
@require_vicar
def test_surface_image_project_parallel(stereo_shelf):
    run_project("--number-process=2")
    surf = read_surf()
    assert len(surf) == 3
    for img in surf:
        assert center_window(img, 20).std() > 5
