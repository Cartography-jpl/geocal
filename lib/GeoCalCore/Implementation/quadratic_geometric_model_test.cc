#include "unit_test_support.h"
#include "quadratic_geometric_model.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(quadratic_geometric_model, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<GeometricTiePoints> tp =
      boost::make_shared<GeometricTiePoints>();
  tp->add_point(ImageCoordinate(1, 2), ImageCoordinate(1, 1));
  tp->add_point(ImageCoordinate(1, 310), ImageCoordinate(1, 301));
  tp->add_point(ImageCoordinate(309, 2), ImageCoordinate(301, 1));
  ImageCoordinate ic(150, 150);
  ImageCoordinate icres_exp(146.13, 145.156);
  QuadraticGeometricModel m(tp, 9);
  BOOST_CHECK(m.original_image_coordinate(ic) == icres_exp);
}

namespace {
// Known quadratic map from "resampled" (x) to "original" (y) coordinates.
ImageCoordinate quad_map(const ImageCoordinate& x)
{
  double l = x.line, s = x.sample;
  return ImageCoordinate(
      2.0 + 0.99 * l + 0.02 * s + 1e-5 * l * l - 2e-5 * s * s + 3e-5 * l * s,
      -3.0 - 0.01 * l + 1.01 * s - 2e-5 * l * l + 1e-5 * s * s + 4e-5 * l * s);
}
ImageCoordinate affine_map(const ImageCoordinate& x)
{
  return ImageCoordinate(5.0 + 0.9 * x.line + 0.1 * x.sample,
                         -7.0 - 0.2 * x.line + 1.1 * x.sample);
}
boost::shared_ptr<GeometricTiePoints>
make_tp(ImageCoordinate (*f)(const ImageCoordinate&), int n)
{
  auto tp = boost::make_shared<GeometricTiePoints>();
  for(int i = 0; i < n; ++i)
    for(int j = 0; j < n; ++j) {
      ImageCoordinate x(10 + 90.0 * i, 20 + 80.0 * j);
      tp->add_point(x, f(x));
    }
  return tp;
}
}

BOOST_AUTO_TEST_CASE(linear_fit_recovers_affine)
{
  auto tp = make_tp(affine_map, 4);
  QuadraticGeometricModel m(tp, 3, QuadraticGeometricModel::LINEAR);
  BOOST_CHECK_EQUAL(m.fit_type(), QuadraticGeometricModel::LINEAR);
  BOOST_CHECK_EQUAL(m.min_number_tie_point_to_fit(), 3);
  BOOST_CHECK(m.enough_tie_point_to_fit());
  BOOST_CHECK(m.tie_points() == tp);
  // line = t0 l + t1 s + t2, sample = t6 l + t7 s + t8
  BOOST_CHECK_SMALL(m.transformation()(0) - 0.9, 1e-8);
  BOOST_CHECK_SMALL(m.transformation()(1) - 0.1, 1e-8);
  BOOST_CHECK_SMALL(m.transformation()(2) - 5.0, 1e-7);
  BOOST_CHECK_SMALL(m.transformation()(7) - 1.1, 1e-8);
  BOOST_CHECK_SMALL(m.transformation()(3), 1e-12);
  for(const ImageCoordinate& x :
      {ImageCoordinate(0, 0), ImageCoordinate(123.4, 56.7),
       ImageCoordinate(300, 400)}) {
    ImageCoordinate y = affine_map(x);
    ImageCoordinate y2 = m.original_image_coordinate(x);
    BOOST_CHECK_SMALL(y.line - y2.line, 1e-6);
    BOOST_CHECK_SMALL(y.sample - y2.sample, 1e-6);
    // Inverse is the inverse
    ImageCoordinate x2 = m.resampled_image_coordinate(y);
    BOOST_CHECK_SMALL(x.line - x2.line, 1e-6);
    BOOST_CHECK_SMALL(x.sample - x2.sample, 1e-6);
  }
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("fit_type: LINEAR"));
}

BOOST_AUTO_TEST_CASE(quadratic_fit_recovers_quadratic)
{
  auto tp = make_tp(quad_map, 4); // 16 points, >= 12 needed for quadratic
  QuadraticGeometricModel m(tp, 12, QuadraticGeometricModel::QUADRATIC);
  BOOST_CHECK_SMALL(m.transformation()(3) - 1e-5, 1e-9);
  BOOST_CHECK_SMALL(m.transformation()(4) + 2e-5, 1e-9);
  BOOST_CHECK_SMALL(m.transformation()(5) - 3e-5, 1e-9);
  BOOST_CHECK_SMALL(m.transformation()(9) + 2e-5, 1e-9);
  for(const ImageCoordinate& x :
      {ImageCoordinate(0, 0), ImageCoordinate(123.4, 56.7),
       ImageCoordinate(300, 400)}) {
    ImageCoordinate y = quad_map(x);
    ImageCoordinate y2 = m.original_image_coordinate(x);
    BOOST_CHECK_SMALL(y.line - y2.line, 1e-5);
    BOOST_CHECK_SMALL(y.sample - y2.sample, 1e-5);
    // The inverse is a separate fit of a quadratic, so only approximately
    // the inverse (the map is nearly linear)
    ImageCoordinate x2 = m.resampled_image_coordinate(y);
    BOOST_CHECK_SMALL(x.line - x2.line, 0.05);
    BOOST_CHECK_SMALL(x.sample - x2.sample, 0.05);
  }
  // With too few points for a quadratic we get a linear fit instead
  auto tp2 = make_tp(quad_map, 3); // 9 points
  QuadraticGeometricModel m2(tp2, 3, QuadraticGeometricModel::QUADRATIC);
  BOOST_CHECK_SMALL(m2.transformation()(3), 1e-12);
  BOOST_CHECK_SMALL(m2.transformation()(0) - 0.99, 0.05);
}

BOOST_AUTO_TEST_CASE(magnify_and_observer)
{
  auto tp = boost::make_shared<GeometricTiePoints>();
  for(const ImageCoordinate& x :
      {ImageCoordinate(0, 0), ImageCoordinate(100, 0), ImageCoordinate(0, 100)})
    tp->add_point(x, affine_map(x));
  QuadraticGeometricModel m(tp, 4, QuadraticGeometricModel::LINEAR, 2.0, 0.5);
  BOOST_CHECK_CLOSE(m.magnify_line(), 2.0, 1e-10);
  BOOST_CHECK_CLOSE(m.magnify_sample(), 0.5, 1e-10);
  BOOST_CHECK(!m.enough_tie_point_to_fit());
  // The magnification applies to the resampled coordinates before the fit
  // transformation
  ImageCoordinate ic = m.original_image_coordinate(ImageCoordinate(10, 20));
  ImageCoordinate ice = affine_map(ImageCoordinate(20, 10));
  BOOST_CHECK_SMALL(ic.line - ice.line, 1e-6);
  BOOST_CHECK_SMALL(ic.sample - ice.sample, 1e-6);
  // And the inverse divides back out
  ImageCoordinate ic2 = m.resampled_image_coordinate(ice);
  BOOST_CHECK_SMALL(ic2.line - 10, 1e-6);
  BOOST_CHECK_SMALL(ic2.sample - 20, 1e-6);
  // Adding tie points refits when the minimum is reached (observer). Use a
  // different map to see that it refit.
  for(int i = 0; i < 4; ++i) {
    ImageCoordinate x(10.0 * i + 1, 7.0 * i * i + 2);
    tp->add_point(x, ImageCoordinate(x.line + 100, x.sample - 50));
  }
  BOOST_CHECK(m.enough_tie_point_to_fit());
  m.magnify_line(1.0);
  m.magnify_sample(1.0);
  // Fit should now be to a mix of two maps, so is no longer the affine one
  ImageCoordinate y = m.original_image_coordinate(ImageCoordinate(30, 50));
  ImageCoordinate ye = affine_map(ImageCoordinate(30, 50));
  BOOST_CHECK(fabs(y.line - ye.line) > 1.0);
  // Default constructed model is the identity
  QuadraticGeometricModel id;
  ImageCoordinate yi = id.original_image_coordinate(ImageCoordinate(3, 4));
  BOOST_CHECK_SMALL(yi.line - 3, 1e-12);
  BOOST_CHECK_SMALL(yi.sample - 4, 1e-12);
  BOOST_CHECK(!id.enough_tie_point_to_fit());
}

BOOST_AUTO_TEST_CASE(serialize_values)
{
  if(!have_serialize_supported())
    return;
  auto tp = make_tp(quad_map, 4);
  boost::shared_ptr<QuadraticGeometricModel> m =
      boost::make_shared<QuadraticGeometricModel>(
          tp, 12, QuadraticGeometricModel::QUADRATIC);
  std::string d = serialize_write_string(m);
  auto mr = serialize_read_string<QuadraticGeometricModel>(d);
  BOOST_CHECK_EQUAL(mr->fit_type(), QuadraticGeometricModel::QUADRATIC);
  BOOST_CHECK_EQUAL(mr->tie_points()->number_point(), 16);
  ImageCoordinate x(123.4, 56.7);
  ImageCoordinate y1 = m->original_image_coordinate(x);
  ImageCoordinate y2 = mr->original_image_coordinate(x);
  BOOST_CHECK_SMALL(y1.line - y2.line, 1e-10);
  BOOST_CHECK_SMALL(y1.sample - y2.sample, 1e-10);
}

// After reading from serialization the model is still refit when tie
// points are added (load() re-adds it as an observer). This used to fail
// because adding a point (rather than replacing one) didn't notify.
BOOST_AUTO_TEST_CASE(serialize_observer)
{
  if(!have_serialize_supported())
    return;
  auto tp = make_tp(quad_map, 4);
  boost::shared_ptr<QuadraticGeometricModel> m =
      boost::make_shared<QuadraticGeometricModel>(
          tp, 12, QuadraticGeometricModel::QUADRATIC);
  auto mr =
      serialize_read_string<QuadraticGeometricModel>(serialize_write_string(m));
  ImageCoordinate x(123.4, 56.7);
  ImageCoordinate y2 = mr->original_image_coordinate(x);

  mr->tie_points()->add_point(ImageCoordinate(500, 500), ImageCoordinate(0, 0));
  ImageCoordinate y3 = mr->original_image_coordinate(x);
  BOOST_CHECK(fabs(y3.line - y2.line) > 1e-6);
  // Same as the original model with the same point added
  tp->add_point(ImageCoordinate(500, 500), ImageCoordinate(0, 0));
  ImageCoordinate y4 = m->original_image_coordinate(x);
  BOOST_CHECK_SMALL(y3.line - y4.line, 1e-8);
  BOOST_CHECK_SMALL(y3.sample - y4.sample, 1e-8);
}

// Fewer than 3 tie points can't be fit: we throw rather than abort in GSL.
// A model with too few points is the identity until there are enough.
BOOST_AUTO_TEST_CASE(too_few_tie_points)
{
  BOOST_CHECK_EQUAL(QuadraticGeometricModel::min_tp_for_fit, 3);
  auto tp = boost::make_shared<GeometricTiePoints>();
  QuadraticGeometricModel m(tp, 0);
  BOOST_CHECK_THROW(m.fit_transformation(*tp), Exception);
  BOOST_CHECK(!m.enough_tie_point_to_fit());
  ImageCoordinate y = m.original_image_coordinate(ImageCoordinate(3, 4));
  BOOST_CHECK_SMALL(y.line - 3, 1e-12);
  BOOST_CHECK_SMALL(y.sample - 4, 1e-12);
  std::vector<ImageCoordinate> x{ImageCoordinate(0, 0), ImageCoordinate(100, 0),
                                 ImageCoordinate(0, 100)};
  tp->add_point(x[0], affine_map(x[0]));
  tp->add_point(x[1], affine_map(x[1]));
  BOOST_CHECK_THROW(m.fit_transformation(*tp), Exception);
  BOOST_CHECK(!m.enough_tie_point_to_fit());
  // The third point refits
  tp->add_point(x[2], affine_map(x[2]));
  BOOST_CHECK(m.enough_tie_point_to_fit());
  ImageCoordinate ic(30, 50);
  y = m.original_image_coordinate(ic);
  BOOST_CHECK_SMALL(y.line - affine_map(ic).line, 1e-6);
  BOOST_CHECK_SMALL(y.sample - affine_map(ic).sample, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<GeometricTiePoints> tp =
      boost::make_shared<GeometricTiePoints>();
  tp->add_point(ImageCoordinate(1, 2), ImageCoordinate(1, 1));
  tp->add_point(ImageCoordinate(1, 310), ImageCoordinate(1, 301));
  tp->add_point(ImageCoordinate(309, 2), ImageCoordinate(301, 1));
  boost::shared_ptr<QuadraticGeometricModel> m =
      boost::make_shared<QuadraticGeometricModel>(tp, 9);
  std::string d = serialize_write_string(m);
  if(false)
    std::cerr << d;
  boost::shared_ptr<QuadraticGeometricModel> mr =
      serialize_read_string<QuadraticGeometricModel>(d);
  ImageCoordinate ic(150, 150);
  ImageCoordinate icres_exp(146.13, 145.156);
  BOOST_CHECK(mr->original_image_coordinate(ic) == icres_exp);
}
BOOST_AUTO_TEST_SUITE_END()
