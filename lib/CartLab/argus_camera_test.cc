#include "unit_test_support.h"
#include "argus_camera.h"
#include "ecr.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(argus_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
// Not actually used anymore, we hardwire the line and sample pitch.
//   std::string fname = std::string(getenv("srcdir")) + 
//     "/test_data/argus_camera6.jpg";
  ArgusCamera cam(10);
  BOOST_CHECK_CLOSE(cam.focal_length(), 400.0, 1e-4);
  BOOST_CHECK_CLOSE(cam.line_pitch(),   0.00641026, 1e-4);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 0.00641026, 1e-4);
  FrameCoordinate fc1(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0);
  BOOST_CHECK_CLOSE(fc1.line, cam.frame_coordinate(cam.sc_look_vector(fc1, 0), 
						   0).line, 1e-4);
  BOOST_CHECK_CLOSE(fc1.sample, 
		    cam.frame_coordinate(cam.sc_look_vector(fc1, 0), 
					 0).sample, 1e-4);
  ScLookVector slv = cam.sc_look_vector(fc1, 0);
  BOOST_CHECK_CLOSE(slv.direction()[0], 0.0,1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[1], 0.0,1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[2], 1.0,1e-4);
  FrameCoordinate fc2(1, 1);
  BOOST_CHECK_CLOSE(fc2.line, cam.frame_coordinate(cam.sc_look_vector(fc2, 0), 
						   0).line, 1e-4);
  BOOST_CHECK_CLOSE(fc2.sample, 
		    cam.frame_coordinate(cam.sc_look_vector(fc2, 0), 
					 0).sample, 1e-4);
  slv = cam.sc_look_vector(fc2, 0);
  BOOST_CHECK_CLOSE(slv.direction()[0], 0.0372854, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[1], -0.0390369, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[2], 0.998542, 1e-4);
}


BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  boost::shared_ptr<Camera> cam(new ArgusCamera(10));
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  boost::shared_ptr<ArgusCamera> camr =
    serialize_read_string<ArgusCamera>(d);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  FrameCoordinate f3 = cam->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(camr->focal_length(), 400.0, 1e-4);
  BOOST_CHECK_CLOSE(camr->line_pitch(),   0.00641026, 1e-4);
  BOOST_CHECK_CLOSE(camr->sample_pitch(), 0.00641026, 1e-4);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
}

// The fit flags are the QuaternionCamera ones. The parameter mask used to be
// left empty, so these read past the end (a segfault from python).
BOOST_AUTO_TEST_CASE(fit_flags)
{
  ArgusCamera cam;
  BOOST_CHECK_EQUAL(cam.parameter_mask().rows(), 8);
  BOOST_CHECK(cam.fit_epsilon());
  BOOST_CHECK(cam.fit_focal_length());
  cam.fit_focal_length(false);
  BOOST_CHECK(!cam.fit_focal_length());
  BOOST_CHECK_EQUAL(cam.parameter_subset().rows(), 7);
}

// An archive written before this fix has an empty parameter mask; loading
// it gives the QuaternionCamera one.
BOOST_AUTO_TEST_CASE(fit_flags_old_archive)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<ArgusCamera> cam =
    serialize_read<ArgusCamera>(test_data_dir() +
                                "argus_camera_before_2_0.xml");
  BOOST_CHECK_EQUAL(cam->parameter_mask().rows(), 8);
  BOOST_CHECK(cam->fit_epsilon());
}

BOOST_AUTO_TEST_SUITE_END()

