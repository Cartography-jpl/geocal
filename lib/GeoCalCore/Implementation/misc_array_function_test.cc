#include "unit_test_support.h"
#include "misc_array_function.h"
#include "ipi_image_ground_connection.h"
#include "simple_dem.h"
#include "camera.h"
#include "memory_raster_image.h"
#include "geodetic.h"
#include "coordinate_converter.h"
#include "constant.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(misc_array_function, GlobalFixture)

BOOST_AUTO_TEST_CASE(array_local_median_test)
{
  blitz::Array<double, 2> data(100,100);
  double s = 10.0 / (data.rows() - 1);
  for(int i = 0; i < data.rows(); ++i)
    for(int j = 0; j < data.cols(); ++j)
      data(i,j) = i * s + j * s;
  data(10,10) = 100.0;
  blitz::Array<double, 2> res = array_local_median(data, 1, 7);
  BOOST_CHECK_CLOSE(res(10,10), 2.12121, 1e-2);
  BOOST_CHECK_CLOSE(res(0,0), (data(0,1) + data(0,2)) / 2.0, 1e-2);
}

BOOST_AUTO_TEST_CASE(linear_gradient_bad_pixel_detection_test)
{
  int sz = 512;
  int number_task = 1;
  //int sz = 8192;
  //int number_task = 5;
  blitz::Array<double, 2> img(sz,sz);
  blitz::Array<double, 1> lnspace(sz);
  for(int i = 0; i < img.cols(); ++i)
    lnspace(i) = 10.0/sz * i;
  for(int i = 0; i < img.rows(); ++i)
    img(i,blitz::Range::all()) = lnspace + lnspace(i);

  // Add a couple of bad pixels.
  blitz::Array<bool, 2> bad_expect(img.shape());
  bad_expect = false;
  img(100,200) = 40.0;
  img(300,400) = -40.0;
  img(0,100) = -80.0;
  img(sz-1,sz-1) = 80.0;
  bad_expect(100,200) = true;
  bad_expect(300,400) = true;
  bad_expect(0,100) = true;
  bad_expect(sz-1,sz-1) = true;
  blitz::Array<bool, 2> bad_pixel;
  if(false) {
    // For better timing
    for(int i = 0; i < 9; ++i)
      bad_pixel.reference(linear_gradient_bad_pixel_detection(img, 7, 90.0, 2,
			      75, ARRAY_LOCAL_MEDIAN_TRUNCATE, number_task));
  } else {
    bad_pixel.reference(linear_gradient_bad_pixel_detection(img, 7, 90.0, 2,
			    75, ARRAY_LOCAL_MEDIAN_TRUNCATE, number_task));
  }
  BOOST_CHECK(blitz::all(bad_pixel == bad_expect));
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

namespace {
boost::shared_ptr<ImageGroundConnection> small_ray_cast_igc()
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (50 - 1) * 40.8e-3;
  boost::shared_ptr<Orbit> orb(new KeplerOrbit);
  boost::shared_ptr<Camera> cam(new SimpleCamera(58 * Constant::deg_to_rad,
                                                 -2.7 * Constant::deg_to_rad, 0,
                                                 123.8e-3, 18e-6, 21e-6, 1, 6));
  boost::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  boost::shared_ptr<Ipi> ipi(new Ipi(orb, cam, 0, tmin, tmax, tt));
  boost::shared_ptr<Dem> dem(new SimpleDem());
  boost::shared_ptr<RasterImage> img(new MemoryRasterImage(50, 6, 0));
  return boost::shared_ptr<ImageGroundConnection>
    (new IpiImageGroundConnection(ipi, dem, img));
}
}

// ray_cast_ground_coordinate calls the ray caster with a huge resolution
// (to force one subpixel). That used to be the accuracy of the surface
// intersection too, so the ground locations were off by km.
BOOST_AUTO_TEST_CASE(ray_cast_ground_coordinate_accuracy)
{
  boost::shared_ptr<ImageGroundConnection> igc = small_ray_cast_igc();
  GeodeticConverter conv;
  blitz::Array<double, 2> res = ray_cast_ground_coordinate(igc, conv);
  BOOST_REQUIRE_EQUAL(res.rows(), 50 * 6);
  int i = 25 * 6 + 3;
  Geodetic g(*igc->ground_coordinate(ImageCoordinate(res(i, 0), res(i, 1))));
  BOOST_CHECK_SMALL(res(i, 2) - g.longitude(), 1e-4);
  BOOST_CHECK_SMALL(res(i, 3) - g.latitude(), 1e-4);
  BOOST_CHECK_SMALL(res(i, 4) - g.height_reference_surface(), 10.0);
}

// ARRAY_LOCAL_MEDIAN_REPEAT gives the border the value of the nearest window
// that fits entirely in the array, including the corners (the border used to
// be processed in place, so the left corners picked up a truncated window
// value). Interior pixels have a full window, so the TRUNCATE result there is
// the expected value.
BOOST_AUTO_TEST_CASE(local_median_repeat_corners)
{
  blitz::Array<double, 2> d(12, 14);
  for(int i = 0; i < d.rows(); ++i)
    for(int j = 0; j < d.cols(); ++j)
      d(i, j) = ((i * 31 + j * 13) % 17) * 1.5;
  int hnr = 1, hnc = 2;
  blitz::Array<double, 2> r = array_local_median(d, 2 * hnr + 1, 2 * hnc + 1,
                                                 ARRAY_LOCAL_MEDIAN_REPEAT);
  blitz::Array<double, 2> e = array_local_median(d, 2 * hnr + 1, 2 * hnc + 1,
                                                 ARRAY_LOCAL_MEDIAN_TRUNCATE);
  int nr = d.rows(), nc = d.cols();
  for(int i = 0; i < nr; ++i)
    for(int j = 0; j < nc; ++j)
      BOOST_CHECK_SMALL(r(i, j) - e(std::min(std::max(i, hnr), nr - hnr - 1),
                                    std::min(std::max(j, hnc), nc - hnc - 1)),
                        1e-10);
}

// The same result with several tasks, twice in a row. The ThreadPool used
// to refer to add_task's arguments after it returned (so tasks could
// process the wrong rows), and couldn't be used again after
// wait_tasks_finish (so the second call silently did nothing).
BOOST_AUTO_TEST_CASE(local_median_multiple_task)
{
  blitz::Array<double, 2> d(57, 31);
  for(int i = 0; i < d.rows(); ++i)
    for(int j = 0; j < d.cols(); ++j)
      d(i, j) = ((i * 37 + j * 11) % 23) * 0.5;
  blitz::Array<double, 2> e = array_local_median(d, 5, 3,
						 ARRAY_LOCAL_MEDIAN_TRUNCATE, 1);
  for(int k = 0; k < 2; ++k) {
    blitz::Array<double, 2> r = array_local_median(d, 5, 3,
						   ARRAY_LOCAL_MEDIAN_TRUNCATE,
						   7);
    BOOST_CHECK_MATRIX_CLOSE(r, e);
  }
}

BOOST_AUTO_TEST_SUITE_END()
