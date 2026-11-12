#include "ground_mspi_igc.h"
#include "mspi_camera.h"
#include "unit_test_support.h"
#include <iostream>
#include <array>
#include "ecr.h"

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(ground_mspi_igc, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time tstart = Time::parse_time("1996-07-03T04:13:47.987654Z") + 10;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(50, 60, 1));
  std::vector<Time> time_tag;
  time_tag.push_back(tstart + 0 * 5.1);
  time_tag.push_back(tstart + 1 * 5.1);
  time_tag.push_back(tstart + 2 * 5.1);
  GroundMspiIgc igc(tstart, p, 45.0, -10.0, 1.7, time_tag,
                    test_data_dir() + "ground_mspi_camera_test.config", 2);
  CartesianFixedLookVector lv;
  boost::shared_ptr<CartesianFixed> p2;
  igc.cf_look_vector(ImageCoordinate(0, 0), lv, p2);
  LnLookVector ln(lv, *p2);
  BOOST_CHECK_CLOSE(ln.view_zenith(), 1.75848329e+00 * Constant::rad_to_deg,
                    1e-4);
  BOOST_CHECK_CLOSE(ln.view_azimuth(), 3.66389728e+00 * Constant::rad_to_deg,
                    1e-4);
}

namespace {
// Detector look vectors aren't normalized (the length depends on the
// camera focal length), so we compare directions.
std::array<double, 3> unit(const DcsLookVector& v)
{
  double l = sqrt(v.look_vector[0] * v.look_vector[0] +
                  v.look_vector[1] * v.look_vector[1] +
                  v.look_vector[2] * v.look_vector[2]);
  return {{v.look_vector[0] / l, v.look_vector[1] / l, v.look_vector[2] / l}};
}
double dot(const std::array<double, 3>& a, const std::array<double, 3>& b)
{
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
}

BOOST_AUTO_TEST_CASE(look_vectors)
{
  Time tstart = Time::parse_time("1996-07-03T04:13:47.987654Z") + 10;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(50, 60, 1));
  std::vector<Time> time_tag;
  time_tag.push_back(tstart + 0 * 5.1);
  time_tag.push_back(tstart + 1 * 5.1);
  time_tag.push_back(tstart + 2 * 5.1);
  std::string cfg = test_data_dir() + "ground_mspi_camera_test.config";
  GroundMspiIgc igc(tstart, p, 45.0, -10.0, 1.7, time_tag, cfg, 2);
  // The normal changes with the line since the instrument rotates (the
  // rotation rate is 1.7 deg/s, so 5.1 s is 8.67 degrees). The angle
  // between normals on 2 lines is the rotation angle.
  std::array<double, 3> n0 = unit(igc.normal_look(0));
  std::array<double, 3> n1 = unit(igc.normal_look(1));
  BOOST_CHECK_CLOSE(acos(dot(n0, n1)) * Constant::rad_to_deg, 1.7 * 5.1, 1e-4);
  // Sun direction in the detector frame is a unit direction, and
  // changes as the instrument rotates
  std::array<double, 3> s0 = unit(igc.solar_look(0));
  std::array<double, 3> s1 = unit(igc.solar_look(1));
  BOOST_CHECK(acos(std::min(1.0, dot(s0, s1))) > 1e-3);
  // Pixel look vectors differ between samples
  std::array<double, 3> pl0 = unit(igc.pixel_look(0));
  std::array<double, 3> pl1 = unit(igc.pixel_look(100));
  BOOST_CHECK(acos(dot(pl0, pl1)) > 1e-5);
  // Constructing with a camera gives the same result as the config file
  boost::shared_ptr<QuaternionCamera> cam(new MspiCamera(cfg));
  GroundMspiIgc igc2(tstart, p, 45.0, -10.0, 1.7, time_tag, cam, 2);
  CartesianFixedLookVector lv1, lv2;
  boost::shared_ptr<CartesianFixed> p1, p2;
  igc.cf_look_vector(ImageCoordinate(1.5, 200), lv1, p1);
  igc2.cf_look_vector(ImageCoordinate(1.5, 200), lv2, p2);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv1.look_vector[i], lv2.look_vector[i], 1e-8);
  // A point 100 m along the look vector of a pixel goes back to that pixel
  // (we don't intersect with the surface because the ground is only a
  // few meters from the station, which limits how well the intersection is
  // determined).
  ImageCoordinate ic(0.5, 300);
  CartesianFixedLookVector lv3;
  boost::shared_ptr<CartesianFixed> p3;
  igc.cf_look_vector(ic, lv3, p3);
  boost::array<double, 3> dir = lv3.direction();
  Ecr pt(p3->position[0] + 100 * dir[0], p3->position[1] + 100 * dir[1],
         p3->position[2] + 100 * dir[2]);
  ImageCoordinate ic2 = igc.image_coordinate(pt);
  // Accepted limitation (see the class comment): image_coordinate only
  // inverts the look vector to about 2 samples, so the sample tolerance
  // is loose.
  BOOST_CHECK_SMALL(ic.line - ic2.line, 1e-2);
  BOOST_CHECK_SMALL(ic.sample - ic2.sample, 5.0);
  BOOST_CHECK_THROW(GroundMspiIgc(tstart, p, 45.0, -10.0, 1.7, time_tag,
                                  "test_out/no_such_camera.config", 2),
                    Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time tstart = Time::parse_time("1996-07-03T04:13:47.987654Z") + 10;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(50, 60, 1));
  std::vector<Time> time_tag;
  time_tag.push_back(tstart + 0 * 5.1);
  time_tag.push_back(tstart + 1 * 5.1);
  time_tag.push_back(tstart + 2 * 5.1);
  boost::shared_ptr<ImageGroundConnection> igc(
      new GroundMspiIgc(tstart, p, 45.0, -10.0, 1.7, time_tag,
                        test_data_dir() + "ground_mspi_camera_test.config", 2));
  std::string d = serialize_write_string(igc);
  if(false)
    std::cerr << d;
  boost::shared_ptr<ImageGroundConnection> igcr =
      serialize_read_string<ImageGroundConnection>(d);

  CartesianFixedLookVector lv;
  boost::shared_ptr<CartesianFixed> p2;
  igcr->cf_look_vector(ImageCoordinate(0, 0), lv, p2);
  LnLookVector ln(lv, *p2);
  BOOST_CHECK_CLOSE(ln.view_zenith(), 1.75848329e+00 * Constant::rad_to_deg,
                    1e-4);
  BOOST_CHECK_CLOSE(ln.view_azimuth(), 3.66389728e+00 * Constant::rad_to_deg,
                    1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
