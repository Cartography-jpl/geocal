// Table entries for look vectors, coordinates and similar small classes
#include "serialize_all_instances.h"
#include "array_ad.h"
#include "coordinate_converter.h"
#include "frame_coordinate.h"
#include "geodetic.h"
#include "image_coordinate.h"
#include "look_vector.h"
#include "velocity_aberration.h"

using namespace GeoCal;
using namespace blitz;

namespace {
AutoDerivative<double> ad(double v, double g1, double g2)
{
  Array<double, 1> g(2);
  g = g1, g2;
  return AutoDerivative<double>(v, g);
}

template<class T> void check_lv(const T& a, const T& b)
{
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(a.look_vector[i], b.look_vector[i], 1e-8);
}

template<class T> void check_lv_ad(const T& a, const T& b)
{
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(a.look_vector[i].value(), b.look_vector[i].value(), 1e-8);
    BOOST_CHECK_MATRIX_CLOSE(a.look_vector[i].gradient(),
                             b.look_vector[i].gradient());
  }
}

template<class T> void add_lv(SerializeInstanceTable& t, const char* name)
{
  add_object<T>(
      t, name, []() { return boost::make_shared<T>(1.5, -2.25, 3.125); },
      check_lv<T>);
}

template<class T> void add_lv_ad(SerializeInstanceTable& t, const char* name)
{
  add_object<T>(
      t, name,
      []() {
        return boost::make_shared<T>(ad(1.5, 1, 2), ad(-2.25, 3, 4),
                                     ad(3.125, 5, 6));
      },
      check_lv_ad<T>);
}

template<int D>
void check_array_ad(const ArrayAd<double, D>& a, const ArrayAd<double, D>& b)
{
  BOOST_CHECK_EQUAL(a.number_variable(), b.number_variable());
  BOOST_CHECK_EQUAL(a.rows(), b.rows());
  BOOST_CHECK_MATRIX_CLOSE(a.value(), b.value());
  BOOST_CHECK_MATRIX_CLOSE(a.jacobian(), b.jacobian());
}
}

void GeoCal::add_serialize_instances_geometry(SerializeInstanceTable& t)
{
  add_lv<ScLookVector>(t, "ScLookVector");
  add_lv<CartesianInertialLookVector>(t, "CartesianInertialLookVector");
  add_lv<CartesianFixedLookVector>(t, "CartesianFixedLookVector");
  add_lv<LnLookVector>(t, "LnLookVector");
  add_lv<DcsLookVector>(t, "DcsLookVector");
  add_lv_ad<ScLookVectorWithDerivative>(t, "ScLookVectorWithDerivative");
  add_lv_ad<CartesianInertialLookVectorWithDerivative>(
      t, "CartesianInertialLookVectorWithDerivative");
  add_lv_ad<CartesianFixedLookVectorWithDerivative>(
      t, "CartesianFixedLookVectorWithDerivative");
  add_lv_ad<LnLookVectorWithDerivative>(t, "LnLookVectorWithDerivative");
  add_lv_ad<DcsLookVectorWithDerivative>(t, "DcsLookVectorWithDerivative");

  add_object<FrameCoordinate>(
      t, "FrameCoordinate",
      []() { return boost::make_shared<FrameCoordinate>(1.5, 2.5); },
      [](const FrameCoordinate& a, const FrameCoordinate& b) {
        BOOST_CHECK_CLOSE(a.line, b.line, 1e-8);
        BOOST_CHECK_CLOSE(a.sample, b.sample, 1e-8);
      });
  add_object<FrameCoordinateWithDerivative>(
      t, "FrameCoordinateWithDerivative", []() {
        auto f = boost::make_shared<FrameCoordinateWithDerivative>();
        f->line = ad(1.5, 1, 2);
        f->sample = ad(2.5, 3, 4);
        return f;
      });
  add_object<VicarImageCoordinate>(
      t, "VicarImageCoordinate",
      []() { return boost::make_shared<VicarImageCoordinate>(1.5, 2.5); },
      [](const VicarImageCoordinate& a, const VicarImageCoordinate& b) {
        BOOST_CHECK_CLOSE(a.line, b.line, 1e-8);
        BOOST_CHECK_CLOSE(a.sample, b.sample, 1e-8);
      });
  add_object<ImageCoordinateWithDerivative>(
      t, "ImageCoordinateWithDerivative",
      []() {
        return boost::make_shared<ImageCoordinateWithDerivative>(ad(1.5, 1, 2),
                                                                 ad(2.5, 3, 4));
      },
      [](const ImageCoordinateWithDerivative& a,
         const ImageCoordinateWithDerivative& b) {
        BOOST_CHECK_CLOSE(a.line.value(), b.line.value(), 1e-8);
        BOOST_CHECK_MATRIX_CLOSE(a.sample.gradient(), b.sample.gradient());
      });
  add_object<Geodetic360>(
      t, "Geodetic360",
      []() { return boost::make_shared<Geodetic360>(10.5, 200.25, 30.0); },
      [](const Geodetic360& a, const Geodetic360& b) {
        BOOST_CHECK_CLOSE(a.latitude(), b.latitude(), 1e-8);
        BOOST_CHECK_CLOSE(a.longitude(), b.longitude(), 1e-8);
        BOOST_CHECK_CLOSE(a.height_reference_surface(),
                          b.height_reference_surface(), 1e-8);
      });
  add_object<Geodetic360Converter>(
      t, "Geodetic360Converter",
      []() { return boost::make_shared<Geodetic360Converter>(); },
      [](const Geodetic360Converter& a, const Geodetic360Converter& b) {
        BOOST_CHECK(a.is_same(b));
      });
  add_object<GeodeticRadian2piConverter>(
      t, "GeodeticRadian2piConverter",
      []() { return boost::make_shared<GeodeticRadian2piConverter>(); },
      [](const GeodeticRadian2piConverter& a,
         const GeodeticRadian2piConverter& b) { BOOST_CHECK(a.is_same(b)); });
  add_object<NoVelocityAberration>(t, "NoVelocityAberration", []() {
    return boost::make_shared<NoVelocityAberration>();
  });
  add_object<VelocityAberrationFirstOrder>(
      t, "VelocityAberrationFirstOrder",
      []() { return boost::make_shared<VelocityAberrationFirstOrder>(); });

  add_object<ArrayAd<double, 1>>(
      t, "ArrayAd<double,1>",
      []() {
        Array<double, 1> v(3);
        Array<double, 2> j(3, 2);
        v = 1, 2, 3;
        j = 1, 2, 3, 4, 5, 6;
        return boost::make_shared<ArrayAd<double, 1>>(v, j);
      },
      check_array_ad<1>);
  add_object<ArrayAd<double, 2>>(
      t, "ArrayAd<double,2>",
      []() {
        Array<double, 2> v(2, 2);
        Array<double, 3> j(2, 2, 2);
        v = 1, 2, 3, 4;
        j = 1, 2, 3, 4, 5, 6, 7, 8;
        return boost::make_shared<ArrayAd<double, 2>>(v, j);
      },
      check_array_ad<2>);
  add_object<ArrayAd<double, 3>>(
      t, "ArrayAd<double,3>",
      []() {
        Array<double, 3> v(2, 1, 2);
        Array<double, 4> j(2, 1, 2, 2);
        v = 1, 2, 3, 4;
        j = 1, 2, 3, 4, 5, 6, 7, 8;
        return boost::make_shared<ArrayAd<double, 3>>(v, j);
      },
      check_array_ad<3>);
  add_object<ArrayAd<double, 4>>(
      t, "ArrayAd<double,4>",
      []() {
        Array<double, 4> v(1, 2, 1, 2);
        Array<double, 5> j(1, 2, 1, 2, 2);
        v = 1, 2, 3, 4;
        j = 1, 2, 3, 4, 5, 6, 7, 8;
        return boost::make_shared<ArrayAd<double, 4>>(v, j);
      },
      check_array_ad<4>);
}
