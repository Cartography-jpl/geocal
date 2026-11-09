#include "unit_test_support.h"
#include "geometric_model_image.h"
#include "quadratic_geometric_model.h"
#include "vicar_lite_file.h"
#include "memory_raster_image.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(geometric_model_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  // This matches some data that appears in the old picmtch4 tests.
  boost::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim2"));
  boost::shared_ptr<QuadraticGeometricModel> geom_model(
      new QuadraticGeometricModel());
  GeometricModelImage gimg(img, geom_model, 300, 300);
  GeometricTiePoints tp;
  tp.add_point(ImageCoordinate(1, 2), ImageCoordinate(1, 1));
  tp.add_point(ImageCoordinate(1, 310), ImageCoordinate(1, 301));
  tp.add_point(ImageCoordinate(309, 2), ImageCoordinate(301, 1));
  geom_model->fit_transformation(tp);
  Array<int, 2> data = gimg.read(150 - 96 / 2, 150 - 96 / 2, 96, 96);
  BOOST_CHECK(data(0, 0) == 114);
  BOOST_CHECK(data(0, 1) == 154);
}

namespace {
double rd(const GeometricModelImage& g, int i, int j)
{
  return g.read_double(i, j, 1, 1)(0, 0);
}
// Image where value is 10 * line + sample, so interpolation is exact.
boost::shared_ptr<MemoryRasterImage> ramp()
{
  auto img = boost::make_shared<MemoryRasterImage>(20, 30, 0.0);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 30; ++j)
      img->write(i, j, 10 * i + j);
  return img;
}
boost::shared_ptr<QuadraticGeometricModel> shift_model(double dl, double ds)
{
  auto m = boost::make_shared<QuadraticGeometricModel>();
  m->transformation() = 1, 0, dl, 0, 0, 0, 0, 1, ds, 0, 0, 0;
  return m;
}
}

BOOST_AUTO_TEST_CASE(shift_bilinear)
{
  // Output (i, j) comes from input (i + 2.5, j + 3.25). Bilinear is exact for
  // a linear ramp.
  GeometricModelImage gimg(ramp(), shift_model(2.5, 3.25), 10, 12, -1.0);
  BOOST_CHECK_EQUAL(gimg.number_line(), 10);
  BOOST_CHECK_EQUAL(gimg.number_sample(), 12);
  BOOST_CHECK_EQUAL(gimg.itype(), GeometricModelImage::BILINEAR);
  BOOST_CHECK_CLOSE(gimg.fill_value(), -1.0, 1e-10);
  for(int i : {0, 4, 9})
    for(int j : {0, 5, 11}) {
      double expect = 10 * (i + 2.5) + (j + 3.25);
      BOOST_CHECK_SMALL(rd(gimg, i, j) - expect, 1e-8);
    }
  // Off the end of the input: fill value. Input is 20x30, so
  // output line 18 (input 20.5) is outside.
  GeometricModelImage gimg2(ramp(), shift_model(12.0, 0.0), 10, 5, -1.0);
  BOOST_CHECK_SMALL(rd(gimg2, 2, 1) - (10 * 14 + 1), 1e-8);
  BOOST_CHECK_SMALL(rd(gimg2, 8, 1) + 1.0, 1e-8);
  // Interpolate function: same calculation as read, but with the 1-based
  // convention it documents; with a shift model the 1 cancels.
  blitz::Array<double, 2> d = gimg.interpolate(1, 2, 3, 4, -5.0);
  BOOST_CHECK_EQUAL(d.rows(), 3);
  BOOST_CHECK_EQUAL(d.cols(), 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_SMALL(d(i, j) - (10 * (i + 1 + 2.5) + (j + 2 + 3.25)), 1e-8);
  // Fill value for interpolate comes from the argument
  blitz::Array<double, 2> d2 = gimg.interpolate(100, 100, 2, 2, -5.0);
  BOOST_CHECK_SMALL(d2(0, 0) + 5.0, 1e-10);
}

BOOST_AUTO_TEST_CASE(shift_nearest_neighbor)
{
  GeometricModelImage gimg(ramp(), shift_model(2.4, 3.6), 10, 12, -1.0,
                           GeometricModelImage::NEAREST_NEIGHBOR);
  BOOST_CHECK_EQUAL(gimg.itype(), GeometricModelImage::NEAREST_NEIGHBOR);
  // (i + 2.4, j + 3.6) rounds to (i + 2, j + 4)
  BOOST_CHECK_SMALL(rd(gimg, 3, 4) - (10 * 5 + 8), 1e-10);
  BOOST_CHECK_SMALL(rd(gimg, 0, 0) - 24, 1e-10);
  GeometricModelImage gimg2(ramp(), shift_model(30.0, 0.0), 3, 3, -1.0,
                            GeometricModelImage::NEAREST_NEIGHBOR);
  BOOST_CHECK_SMALL(rd(gimg2, 0, 0) + 1.0, 1e-10);
  blitz::Array<double, 2> d = gimg.interpolate(0, 0, 2, 2, -5.0);
  // 1 based: (1+0+1+2.4-1, 1+0+1+3.6-1) = (3.4, 4.6) -> (3, 5)
  BOOST_CHECK_SMALL(d(1, 1) - (10 * 3 + 5), 1e-10);
  // Print mentions the pieces
  std::ostringstream os;
  os << gimg;
  BOOST_CHECK(os.str().find("GeometricModelImage") != std::string::npos);
  BOOST_CHECK(os.str().find("QuadraticGeometricModel") != std::string::npos);
  BOOST_CHECK(gimg.raw_data());
  BOOST_CHECK(gimg.geometric_model());
}

BOOST_AUTO_TEST_CASE(serialize_values)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<GeometricModelImage> gimg =
      boost::make_shared<GeometricModelImage>(ramp(), shift_model(2.5, 3.25),
                                              10, 12, -1.0);
  std::string d = serialize_write_string(gimg);
  auto g2 = serialize_read_string<GeometricModelImage>(d);
  BOOST_CHECK_EQUAL(g2->number_line(), 10);
  BOOST_CHECK_SMALL(rd(*g2, 4, 5) - rd(*gimg, 4, 5), 1e-10);
  BOOST_CHECK_SMALL(rd(*g2, 9, 11) - rd(*gimg, 9, 11), 1e-10);
}

BOOST_AUTO_TEST_SUITE_END()
