"""A python subclass of Camera, called from python and from C++."""

from geocal import Camera, SubCamera


class PyCamera(Camera):
    """Defines only the pure virtual functions."""

    def __init__(self) -> None:
        super().__init__()

    def number_line(self, band: int) -> int:
        return 10

    def number_sample(self, band: int) -> int:
        return 20


class PyCameraThreeBand(PyCamera):
    def _v_number_band(self) -> int:
        return 3


def test_number_band_not_overridden():
    """number_band is the C++ default, from python and through C++. It was
    bound as a method and then as a property of the same name, so the
    trampoline took the property for a python override and called the int
    it gave (TypeError: 'int' object is not callable), found by
    cxx-python-skeleton's check_binding_names.py."""
    cam = PyCamera()
    assert cam.number_band == 1
    assert SubCamera(cam, 0, 0, 5, 5).number_band == 1
    assert cam.number_line(0) == 10


def test_number_band_overridden():
    """A python subclass overrides the virtual property with _v_number_band,
    as for ImageGroundConnection."""
    cam = PyCameraThreeBand()
    assert cam.number_band == 3
    assert SubCamera(cam, 0, 0, 5, 5).number_band == 3
