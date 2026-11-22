import math
import re
import timeit

import matplotlib.pyplot as plt
import numpy as np
import pytest
from conftest import manual

from geocal import IterativeMorphologicalDilation, LinearGradientBadPixelDetection


def test_linear_gradient_bad_pixel_detection():
    """Test detection of bad/outlier pixels"""
    sz = 2048
    original_data = np.empty((sz, sz))
    fill_data = np.linspace(0.0, 10.0, sz)
    for i in range(original_data.shape[0]):
        original_data[i, :] = fill_data + fill_data[i]
    if False:
        plt.imshow(original_data, cmap=plt.cm.gray, vmin=0.0, vmax=20.0)
        plt.show()

    # Add a couple bad pixels
    original_data[100, 200] = 40.0
    original_data[300, 400] = -40.0
    original_data[0, 100] = -80
    original_data[-1, -1] = 80

    bpixdetect = LinearGradientBadPixelDetection(thresh_fact=2.5)
    is_bad = bpixdetect.bad_pixel_detection(original_data)
    assert (
        np.argwhere(is_bad == True)
        == [
            [0, 100],
            [100, 200],
            [300, 400],
            [2047, 2047],
        ]
    ).all()


def test_bad_pixel_fill():
    """Test bad pixel fill with IterativeMorphologicalDilation.

    Note that this isn't actually in
    linear_gradient_bad_pixel_detection, instead this is C++ code. But
    it is closely related and it is useful to have a python level unit test.
    So we stick it in here for testing."""

    sz = 100
    original_data = np.empty((sz, sz))
    fill_data = np.linspace(0.0, 10.0, sz)
    for i in range(original_data.shape[0]):
        original_data[i, :] = fill_data + fill_data[i]
    data_with_bad_pixel = original_data.copy()
    mask = np.empty((sz, sz), dtype=bool)
    mask[:, :] = False
    data_with_bad_pixel[10:16, 20:31] = -9999
    mask[10:16, 20:31] = True
    kernel = np.empty((5, 5))
    krhs = 2
    kchs = 2
    sigma = 1.0
    for i in range(-krhs, krhs + 1):
        for j in range(-kchs, kchs + 1):
            kernel[i + krhs, j + kchs] = math.exp(
                -(i * i + j * j) / (2 * sigma * sigma)
            )
    if False:
        plt.imshow(data_with_bad_pixel, cmap=plt.cm.gray, vmin=0.0, vmax=20.0)
        plt.show()
    try:
        m = IterativeMorphologicalDilation(data_with_bad_pixel, mask)
        m.fill_missing_data()
    except RuntimeError as e:
        if not re.search(r"requires C\+\+ 11 features", str(e)):
            raise
        # Test will fail if compiler doesn't have C++11. This is true on
        # centos 6 systems
        pytest.skip("fill_missing_data failed, likely because we don't have C++11")
    if False:
        print(m.filled_image[10:16, 20:31])
        print(original_data[10:16, 20:31])
    # Bit hard to know what a "good" result is here. We check that most of
    # the data is pretty close the original - the pixels are spaced 0.1 in value
    assert (
        np.median(np.abs(original_data[10:16, 20:31] - m.filled_image[10:16, 20:31]))
        < 0.2
    )
    if False:
        plt.imshow(m.filled_image, cmap=plt.cm.gray, vmin=0.0, vmax=20.0)
        plt.show()


@manual  # timing test, only for manual runs
# Larger set for timing
def test_timing_linear_gradient_bad_pixel_detection():
    """Test detection of bad/outlier pixels"""
    sz = 8192
    original_data = np.empty((sz, sz))
    fill_data = np.linspace(0.0, 10.0, sz)
    for i in range(original_data.shape[0]):
        original_data[i, :] = fill_data + fill_data[i]
    if False:
        plt.imshow(original_data, cmap=plt.cm.gray, vmin=0.0, vmax=20.0)
        plt.show()

    # Add a couple bad pixels
    original_data[100, 200] = 40.0
    original_data[300, 400] = -40.0
    original_data[0, 100] = -80
    original_data[-1, -1] = 80

    bpixdetect = LinearGradientBadPixelDetection(number_task=5)
    start_time = timeit.default_timer()
    is_bad = bpixdetect.bad_pixel_detection(original_data)
    print(f"Time: {timeit.default_timer() - start_time}")
    assert (
        np.argwhere(is_bad == True)
        == [
            [0, 100],
            [100, 200],
            [300, 400],
            [8191, 8191],
        ]
    ).all()


# Example of using line_profiler. This isn't a requirement, so we don't normally include
# this. But you can. Note when you run you need the environment variable LINE_PROFILE=1
# (e.g. LINE_PROFILE=1 pytest -s -k test_timing_bad_pixel_fill).
# import line_profiler


# @pytest.mark.skip # Don't normally run
# @line_profiler.profile
def test_timing_bad_pixel_fill():
    """Test bad pixel fill with IterativeMorphologicalDilation.
    Larger size to check timing.
    """

    sz = 8192
    original_data = np.empty((sz, sz))
    fill_data = np.linspace(0.0, 10.0, sz)
    for i in range(original_data.shape[0]):
        original_data[i, :] = fill_data + fill_data[i]
    data_with_bad_pixel = original_data.copy()
    mask = np.empty((sz, sz), dtype=bool)
    mask[:, :] = False
    # Really large area to fill, just so we test the timing
    data_with_bad_pixel[10:116, 20:131] = -9999
    mask[10:116, 20:131] = True
    m = IterativeMorphologicalDilation(data_with_bad_pixel, mask)
    start_time = timeit.default_timer()
    m.fill_missing_data()
    print(f"Time: {timeit.default_timer() - start_time}")
    # Don't worry about results, filling most of the image is pretty hokey and likely
    # won't work all that well
    # assert np.median(np.abs(original_data[10:16,20:31] - m.filled_image[10:16,20:31])) < 0.2


def _gradient_image(sz):
    original_data = np.empty((sz, sz))
    fill_data = np.linspace(0.0, 10.0, sz)
    for i in range(sz):
        original_data[i, :] = fill_data + fill_data[i]
    return original_data


def test_python_reference_matches_cpp():
    """The python reference implementation and the C++ code should agree."""
    data = _gradient_image(200)
    data[50, 60] = 40.0
    data[120, 30] = -40.0
    data[0, 10] = -80
    data[-1, -1] = 80
    det = LinearGradientBadPixelDetection(window_size=5, thresh_fact=2.5)
    cpp = det.bad_pixel_detection(data)
    py = det._bad_pixel_detection_python(data)
    assert py.shape == data.shape
    assert np.array_equal(cpp, py)
    # And they found the pixels we planted
    assert [50, 60] in np.argwhere(py).tolist()
    assert [199, 199] in np.argwhere(py).tolist()


def test_bad_pixel_detection_options():
    data = _gradient_image(100)
    data[40, 40] = 60.0
    det = LinearGradientBadPixelDetection(thresh_fact=2.5, number_task=2)
    assert det.number_task == 2
    is_bad = det.bad_pixel_detection(data)
    assert np.argwhere(is_bad).tolist() == [[40, 40]]
    # A clean gradient has nothing bad
    assert (
        not LinearGradientBadPixelDetection()
        .bad_pixel_detection(_gradient_image(100))
        .any()
    )


def test_threads_share_pool():
    """Several python threads using the ThreadPool at once each wait their
    turn (they used to get "ThreadPool is already being used by another
    thread"), and get the same answer as a call on its own."""
    import concurrent.futures

    data = _gradient_image(400)
    data[50, 60] = 40.0
    data[300, 30] = -40.0
    det = LinearGradientBadPixelDetection(thresh_fact=2.5, number_task=8)
    expect = det.bad_pixel_detection(data)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        res = list(ex.map(lambda _: det.bad_pixel_detection(data), range(16)))
    for r in res:
        assert np.array_equal(r, expect)
    # array_local_median already released the GIL before the pool let
    # threads wait, so this is the case that used to throw.
    from geocal import array_local_median

    expect = array_local_median(data, 5, 5, Number_task=8)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        res = list(
            ex.map(lambda _: array_local_median(data, 5, 5, Number_task=8), range(16))
        )
    for r in res:
        assert np.array_equal(r, expect)
