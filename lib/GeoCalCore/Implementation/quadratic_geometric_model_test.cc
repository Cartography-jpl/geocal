#include "unit_test_support.h"
#include "quadratic_geometric_model.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(quadratic_geometric_model, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<GeometricTiePoints> tp =
    boost::make_shared<GeometricTiePoints>();
  tp->add_point(ImageCoordinate(1,2), ImageCoordinate(1,1));
  tp->add_point(ImageCoordinate(1,310), ImageCoordinate(1,301));
  tp->add_point(ImageCoordinate(309,2), ImageCoordinate(301, 1));
  ImageCoordinate ic(150, 150);
  ImageCoordinate icres_exp(146.13, 145.156);
  QuadraticGeometricModel m(tp, 9);
  BOOST_CHECK(m.original_image_coordinate(ic) == icres_exp);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<GeometricTiePoints> tp =
    boost::make_shared<GeometricTiePoints>();
  tp->add_point(ImageCoordinate(1,2), ImageCoordinate(1,1));
  tp->add_point(ImageCoordinate(1,310), ImageCoordinate(1,301));
  tp->add_point(ImageCoordinate(309,2), ImageCoordinate(301, 1));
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
namespace {
ImageCoordinate affine_map(const ImageCoordinate& x)
{
  return ImageCoordinate(5.0 + 0.9 * x.line + 0.1 * x.sample,
                         -7.0 - 0.2 * x.line + 1.1 * x.sample);
}
}

// Adding a tie point (rather than replacing one) notifies the observers, so
// the model is refit. This used to only notify when replacing a point.
BOOST_AUTO_TEST_CASE(add_point_notifies)
{
  boost::shared_ptr<GeometricTiePoints> tp =
    boost::make_shared<GeometricTiePoints>();
  ImageCoordinate x[] = {ImageCoordinate(0, 0), ImageCoordinate(100, 0),
                         ImageCoordinate(0, 100)};
  for(int i = 0; i < 3; ++i)
    tp->add_point(x[i], affine_map(x[i]));
  QuadraticGeometricModel m(tp, 3, QuadraticGeometricModel::LINEAR);
  ImageCoordinate ic(30, 50);
  ImageCoordinate y1 = m.original_image_coordinate(ic);
  BOOST_CHECK_SMALL(y1.line - affine_map(ic).line, 1e-6);
  // A point that doesn't fit the affine map changes the least squares fit
  tp->add_point(ImageCoordinate(100, 100), ImageCoordinate(0, 0));
  ImageCoordinate y2 = m.original_image_coordinate(ic);
  BOOST_CHECK(fabs(y2.line - y1.line) > 1e-3);
}

// Fewer than 3 tie points can't be fit: we throw rather than abort in GSL.
// A model with too few points is the identity until there are enough.
BOOST_AUTO_TEST_CASE(too_few_tie_points)
{
  BOOST_CHECK_EQUAL(QuadraticGeometricModel::min_tp_for_fit, 3);
  boost::shared_ptr<GeometricTiePoints> tp =
    boost::make_shared<GeometricTiePoints>();
  QuadraticGeometricModel m(tp, 0);
  BOOST_CHECK_THROW(m.fit_transformation(*tp), Exception);
  BOOST_CHECK(!m.enough_tie_point_to_fit());
  ImageCoordinate y = m.original_image_coordinate(ImageCoordinate(3, 4));
  BOOST_CHECK_SMALL(y.line - 3, 1e-12);
  BOOST_CHECK_SMALL(y.sample - 4, 1e-12);
  ImageCoordinate x[] = {ImageCoordinate(0, 0), ImageCoordinate(100, 0),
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

BOOST_AUTO_TEST_SUITE_END()
