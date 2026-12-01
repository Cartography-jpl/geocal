#include "unit_test_support.h"
#include "misc_array_function.h"
#include "ipi_image_ground_connection.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "geodetic.h"
#include <algorithm>
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(misc_array_function, GlobalFixture)

BOOST_AUTO_TEST_CASE(array_local_median_test)
{
  blitz::Array<double, 2> data(100, 100);
  double s = 10.0 / (data.rows() - 1);
  for(int i = 0; i < data.rows(); ++i)
    for(int j = 0; j < data.cols(); ++j)
      data(i, j) = i * s + j * s;
  data(10, 10) = 100.0;
  blitz::Array<double, 2> res = array_local_median(data, 1, 7);
  BOOST_CHECK_CLOSE(res(10, 10), 2.12121, 1e-2);
  BOOST_CHECK_CLOSE(res(0, 0), (data(0, 1) + data(0, 2)) / 2.0, 1e-2);
}

BOOST_AUTO_TEST_CASE(array_local_median_multiple_task)
{
  // Results should be the same using multiple tasks. Do this twice, to
  // check that the ThreadPool can be reused.
  blitz::Array<double, 2> data(100, 100);
  for(int i = 0; i < data.rows(); ++i)
    for(int j = 0; j < data.cols(); ++j)
      data(i, j) = (i * 37 + j * 11) % 23;
  blitz::Array<double, 2> expect =
      array_local_median(data, 3, 5, ARRAY_LOCAL_MEDIAN_TRUNCATE, 1);
  for(int pass = 0; pass < 2; ++pass) {
    blitz::Array<double, 2> res =
        array_local_median(data, 3, 5, ARRAY_LOCAL_MEDIAN_TRUNCATE, 5);
    BOOST_CHECK(blitz::all(res == expect));
  }
}

BOOST_AUTO_TEST_CASE(linear_gradient_bad_pixel_detection_test)
{
  int sz = 512;
  int number_task = 1;
  //int sz = 8192;
  //int number_task = 5;
  blitz::Array<double, 2> img(sz, sz);
  blitz::Array<double, 1> lnspace(sz);
  for(int i = 0; i < img.cols(); ++i)
    lnspace(i) = 10.0 / sz * i;
  for(int i = 0; i < img.rows(); ++i)
    img(i, blitz::Range::all()) = lnspace + lnspace(i);

  // Add a couple of bad pixels.
  blitz::Array<bool, 2> bad_expect(img.shape());
  bad_expect = false;
  img(100, 200) = 40.0;
  img(300, 400) = -40.0;
  img(0, 100) = -80.0;
  img(sz - 1, sz - 1) = 80.0;
  bad_expect(100, 200) = true;
  bad_expect(300, 400) = true;
  bad_expect(0, 100) = true;
  bad_expect(sz - 1, sz - 1) = true;
  blitz::Array<bool, 2> bad_pixel;
  if(false) {
    // For better timing
    for(int i = 0; i < 9; ++i)
      bad_pixel.reference(linear_gradient_bad_pixel_detection(
          img, 7, 90.0, 2, 75, ARRAY_LOCAL_MEDIAN_TRUNCATE, number_task));
  } else {
    bad_pixel.reference(linear_gradient_bad_pixel_detection(
        img, 7, 90.0, 2, 75, ARRAY_LOCAL_MEDIAN_TRUNCATE, number_task));
  }
  BOOST_CHECK(blitz::all(bad_pixel == bad_expect));
}

namespace {
// Straightforward median by sorting, to compare against
double ref_median(std::vector<double> v)
{
  std::ranges::sort(v);
  int n = static_cast<int>(v.size());
  return n % 2 == 1 ? v[static_cast<std::size_t>(n / 2)]
                    : (v[static_cast<std::size_t>(n / 2 - 1)] +
                       v[static_cast<std::size_t>(n / 2)]) /
                          2;
}

// Reference local median, with edge handling by truncation or zero fill
blitz::Array<double, 2> ref_local_median(const blitz::Array<double, 2>& In,
                                         int nr, int nc, bool zeropad)
{
  blitz::Array<double, 2> res(In.shape());
  for(int i = 0; i < In.rows(); ++i)
    for(int j = 0; j < In.cols(); ++j) {
      std::vector<double> v;
      for(int ii = i - nr / 2; ii <= i + nr / 2; ++ii)
        for(int jj = j - nc / 2; jj <= j + nc / 2; ++jj) {
          if(ii >= 0 && ii < In.rows() && jj >= 0 && jj < In.cols())
            v.push_back(In(ii, jj));
          else if(zeropad)
            v.push_back(0.0);
        }
      res(i, j) = ref_median(v);
    }
  return res;
}
}

BOOST_AUTO_TEST_CASE(local_median_hand_calculation)
{
  // 3 x 3 array, 3 x 3 window.
  blitz::Array<double, 2> d(3, 3);
  d = 9, 1, 8, 2, 7, 3, 6, 4, 5;
  // Center: window is everything, median of 1..9 is 5
  blitz::Array<double, 2> r = array_local_median(d, 3, 3);
  BOOST_CHECK_CLOSE(r(1, 1), 5.0, 1e-8);
  // Truncated corner (0,0): values 9, 1, 2, 7 -> sorted 1 2 7 9 -> (2 + 7) / 2
  BOOST_CHECK_CLOSE(r(0, 0), 4.5, 1e-8);
  // Truncated edge (0, 1): 9 1 8 2 7 3 -> sorted 1 2 3 7 8 9 -> 5
  BOOST_CHECK_CLOSE(r(0, 1), 5.0, 1e-8);
  // Zero padded corner: 0 0 0 0 0 9 1 2 7 -> median is 0
  blitz::Array<double, 2> rz =
      array_local_median(d, 3, 3, ARRAY_LOCAL_MEDIAN_ZEROPAD);
  BOOST_CHECK_SMALL(rz(0, 0), 1e-12);
  // Zero padded edge (0, 1): 0 0 0 9 1 8 2 7 3 -> sorted 0 0 0 1 2 3 7 8 9 -> 2
  BOOST_CHECK_CLOSE(rz(0, 1), 2.0, 1e-8);
  BOOST_CHECK_CLOSE(rz(1, 1), 5.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(local_median_against_sort)
{
  // Compare with a straightforward sort for window sizes covering the
  // small (<= 30 elements, odd and even counts at the edges) and large
  // (nth_element) code paths.
  blitz::Array<double, 2> d(23, 29);
  for(int i = 0; i < d.rows(); ++i)
    for(int j = 0; j < d.cols(); ++j)
      d(i, j) = ((i * 131 + j * 17 + i * j * 7) % 101) * 0.37;
  auto wins = std::to_array<std::array<int, 2>>(
      {{3, 3}, {1, 7}, {5, 3}, {7, 7}, {11, 7}, {9, 9}, {1, 1}});
  for(auto& w : wins) {
    blitz::Array<double, 2> r = array_local_median(d, w[0], w[1]);
    blitz::Array<double, 2> e = ref_local_median(d, w[0], w[1], false);
    blitz::Array<double, 2> rz =
        array_local_median(d, w[0], w[1], ARRAY_LOCAL_MEDIAN_ZEROPAD);
    blitz::Array<double, 2> ez = ref_local_median(d, w[0], w[1], true);
    for(int i = 0; i < d.rows(); ++i)
      for(int j = 0; j < d.cols(); ++j) {
        BOOST_CHECK_SMALL(r(i, j) - e(i, j), 1e-10);
        BOOST_CHECK_SMALL(rz(i, j) - ez(i, j), 1e-10);
      }
  }
}

BOOST_AUTO_TEST_CASE(local_median_repeat)
{
  blitz::Array<double, 2> d(12, 14);
  for(int i = 0; i < d.rows(); ++i)
    for(int j = 0; j < d.cols(); ++j)
      d(i, j) = ((i * 31 + j * 13) % 17) * 1.5;
  int hnr = 1, hnc = 2;
  blitz::Array<double, 2> r = array_local_median(d, 2 * hnr + 1, 2 * hnc + 1,
                                                 ARRAY_LOCAL_MEDIAN_REPEAT);
  blitz::Array<double, 2> e =
      ref_local_median(d, 2 * hnr + 1, 2 * hnc + 1, false);
  // Interior is the normal median; the border takes the nearest interior one.
  for(int i = hnr; i < d.rows() - hnr; ++i)
    for(int j = hnc; j < d.cols() - hnc; ++j)
      BOOST_CHECK_SMALL(r(i, j) - e(i, j), 1e-10);
  for(int j = hnc; j < d.cols() - hnc; ++j) {
    BOOST_CHECK_SMALL(r(0, j) - e(hnr, j), 1e-10);
    BOOST_CHECK_SMALL(r(d.rows() - 1, j) - e(d.rows() - hnr - 1, j), 1e-10);
  }
  for(int i = hnr; i < d.rows() - hnr; ++i) {
    BOOST_CHECK_SMALL(r(i, 0) - e(i, hnc), 1e-10);
    BOOST_CHECK_SMALL(r(i, 1) - e(i, hnc), 1e-10);
    BOOST_CHECK_SMALL(r(i, d.cols() - 1) - e(i, d.cols() - hnc - 1), 1e-10);
  }
}

// ARRAY_LOCAL_MEDIAN_REPEAT gives the border the value of the nearest window
// that fits entirely in the array, including the corners (the border used to
// be processed in place, so the left corners picked up a truncated window
// value).
BOOST_AUTO_TEST_CASE(local_median_repeat_corners)
{
  blitz::Array<double, 2> d(12, 14);
  for(int i = 0; i < d.rows(); ++i)
    for(int j = 0; j < d.cols(); ++j)
      d(i, j) = ((i * 31 + j * 13) % 17) * 1.5;
  int hnr = 1, hnc = 2;
  blitz::Array<double, 2> r = array_local_median(d, 2 * hnr + 1, 2 * hnc + 1,
                                                 ARRAY_LOCAL_MEDIAN_REPEAT);
  blitz::Array<double, 2> e =
      ref_local_median(d, 2 * hnr + 1, 2 * hnc + 1, false);
  int nr = d.rows(), nc = d.cols();
  BOOST_CHECK_SMALL(r(0, 0) - e(hnr, hnc), 1e-10);
  BOOST_CHECK_SMALL(r(0, nc - 1) - e(hnr, nc - hnc - 1), 1e-10);
  BOOST_CHECK_SMALL(r(nr - 1, 0) - e(nr - hnr - 1, hnc), 1e-10);
  BOOST_CHECK_SMALL(r(nr - 1, nc - 1) - e(nr - hnr - 1, nc - hnc - 1), 1e-10);
  // Every pixel
  for(int i = 0; i < nr; ++i)
    for(int j = 0; j < nc; ++j)
      BOOST_CHECK_SMALL(r(i, j) - e(std::min(std::max(i, hnr), nr - hnr - 1),
                                    std::min(std::max(j, hnc), nc - hnc - 1)),
                        1e-10);
  // Array narrower than the window: that direction stays truncated
  blitz::Array<double, 2> d2 = d(blitz::Range::all(), blitz::Range(0, 3));
  blitz::Array<double, 2> r2 = array_local_median(d2, 2 * hnr + 1, 2 * hnc + 1,
                                                  ARRAY_LOCAL_MEDIAN_REPEAT);
  blitz::Array<double, 2> e2 =
      ref_local_median(d2, 2 * hnr + 1, 2 * hnc + 1, false);
  for(int i = 0; i < nr; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_SMALL(
          r2(i, j) - e2(std::min(std::max(i, hnr), nr - hnr - 1), j), 1e-10);
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  blitz::Array<double, 2> d(10, 10);
  d = 1.0;
  BOOST_CHECK_THROW(array_local_median(d, 2, 3), Exception);
  BOOST_CHECK_THROW(array_local_median(d, 3, 4), Exception);
  BOOST_CHECK_THROW(linear_gradient_bad_pixel_detection(d, 3, 101.0),
                    Exception);
  BOOST_CHECK_THROW(linear_gradient_bad_pixel_detection(d, 3, -1.0), Exception);
  BOOST_CHECK_THROW(linear_gradient_bad_pixel_detection(d, 3, 90.0, 2.0, 120.0),
                    Exception);
}

namespace {
std::shared_ptr<ImageGroundConnection> small_ray_cast_igc()
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (50 - 1) * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera(58 * Constant::deg_to_rad,
                                               -2.7 * Constant::deg_to_rad, 0,
                                               123.8e-3, 18e-6, 21e-6, 1, 6));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, 0, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(50, 6, 0));
  return std::shared_ptr<ImageGroundConnection>(
      new IpiImageGroundConnection(ipi, dem, img));
}
}

BOOST_AUTO_TEST_CASE(ray_cast_ground_coordinate_test)
{
  std::shared_ptr<ImageGroundConnection> igc = small_ray_cast_igc();
  GeodeticConverter conv;
  blitz::Array<double, 2> res = ray_cast_ground_coordinate(igc, conv);
  BOOST_REQUIRE_EQUAL(res.rows(), 50 * 6);
  BOOST_REQUIRE_EQUAL(res.cols(), 5);
  for(int i = 0; i < res.rows(); i += 7) {
    // Each row is (line, sample, x, y, z) with line and sample the pixel
    BOOST_CHECK_EQUAL(static_cast<int>(res(i, 0)), i / 6);
    BOOST_CHECK_EQUAL(static_cast<int>(res(i, 1)), i % 6);
    Geodetic g(*igc->ground_coordinate(ImageCoordinate(res(i, 0), res(i, 1))));
    // The resolution passed to the ray caster is huge (to force one subpixel)
    // and is also used as the accuracy of the surface intersection, so the
    // points are only accurate to a few km (observed up to 2.6 km in height, 7 km in latitude),
    // reported as a possible accuracy problem. Only check gross consistency.
    BOOST_CHECK_SMALL(res(i, 2) - g.longitude(), 0.5);
    BOOST_CHECK_SMALL(res(i, 3) - g.latitude(), 0.5);
    BOOST_CHECK_SMALL(res(i, 4) - g.height_reference_surface(), 20000.0);
  }
}

// The ray caster is called with a huge resolution (to force one subpixel).
// That used to be the accuracy of the surface intersection too, so the
// ground locations were off by km.
BOOST_AUTO_TEST_CASE(ray_cast_ground_coordinate_accuracy)
{
  std::shared_ptr<ImageGroundConnection> igc = small_ray_cast_igc();
  GeodeticConverter conv;
  blitz::Array<double, 2> res = ray_cast_ground_coordinate(igc, conv);
  int i = 25 * 6 + 3;
  Geodetic g(*igc->ground_coordinate(ImageCoordinate(res(i, 0), res(i, 1))));
  BOOST_CHECK_SMALL(res(i, 2) - g.longitude(), 1e-4);
  BOOST_CHECK_SMALL(res(i, 3) - g.latitude(), 1e-4);
  BOOST_CHECK_SMALL(res(i, 4) - g.height_reference_surface(), 10.0);
}

// We've moved away from openmp, instead use C++ threads.
//#include <omp.h>

// Sample omp test. Leave in place as an example now, but we don't
// really want to run this regularly.
// BOOST_AUTO_TEST_CASE(timing_test)
// {
//   return;
//   blitz::Array<int, 3> data(900,1000,1024);
//   blitz::Array<double, 2> coeff(1000,1024);
//   data = 1;
//   coeff = 2;
//   blitz::Array<double, 3> res(900,1000,1024);
//   std::cerr << "Hi, starting.\n";
//   std::cerr << omp_get_max_threads() << " threads\n";
//   omp_set_num_threads(10);
//   std::cerr << omp_get_max_threads() << " threads\n";
// #pragma omp parallel for
//   for(int i1 = 0; i1 < data.rows(); ++i1) {
//     std::cerr << "Hi from " << omp_get_thread_num() << "\n";
//     for(int i2 = 0; i2 < data.cols(); ++i2)
//       for(int i3 = 0; i3 < data.depth(); ++i3) {
// 	res(i1,i2,i3) = coeff(i2,i3) * data(i1, i2, i3);
//       }
//   }
//   std::cerr << "Hi, done.\n";
// }

BOOST_AUTO_TEST_CASE(bad_pixel_percentile_100)
{
  // Bug hunt finding 140: a percentile of 100 (or one that rounds to the
  // size) was refused although the range check accepts it. It is the
  // largest difference, as numpy's percentile gives.
  blitz::Array<double, 2> img(40, 50);
  for(int i = 0; i < img.rows(); ++i)
    for(int j = 0; j < img.cols(); ++j)
      img(i, j) = 1000 + ((i * 7 + j * 13) % 11) * 0.5;
  img(5, 7) += 500;
  img(20, 20) += 500;
  for(double p : {99.98, 100.0}) {
    blitz::Array<bool, 2> bad = linear_gradient_bad_pixel_detection(img, 7, p);
    // The threshold is the largest difference (times 2), so nothing is
    // over it.
    BOOST_CHECK_EQUAL(blitz::count(bad), 0);
  }
  blitz::Array<bool, 2> bad = linear_gradient_bad_pixel_detection(img, 7, 90);
  BOOST_CHECK(bad(5, 7) && bad(20, 20));
  BOOST_CHECK_THROW(
      linear_gradient_bad_pixel_detection(blitz::Array<double, 2>(1, 5), 7, 90),
      Exception);
}

BOOST_AUTO_TEST_SUITE_END()
