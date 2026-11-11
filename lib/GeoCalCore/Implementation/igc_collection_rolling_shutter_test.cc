#include "unit_test_support.h"
#include "igc_collection_rolling_shutter.h"
#include "simple_dem.h"
#include "quaternion_camera.h"
#include "rolling_shutter_constant_time_table.h"
#include <boost/lexical_cast.hpp>
#include <sstream>
using namespace GeoCal;

class IgcCollectionRollingShutterFixture : public GlobalFixture {
public:
  IgcCollectionRollingShutterFixture()
  {
    boost::shared_ptr<Dem> d(new SimpleDem());
    boost::shared_ptr<Camera> cam(new QuaternionCamera(
        boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648, 1.0 / 2500000,
        1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera::LINE_IS_Y));
    Time tmin = Time::parse_time("1998-06-30T10:51:28.32Z");
    boost::shared_ptr<Orbit> orb_uncorr(new KeplerOrbit(tmin, tmin + 1000));
    igccol.reset(new IgcCollectionRollingShutter(orb_uncorr, cam, d));
    for(int i = 0; i < 10; ++i) {
      Time tstart = tmin + 20 * i;
      double tspace = 1e-3;
      boost::shared_ptr<TimeTable> tt(new RollingShutterConstantTimeTable(
          tstart, tstart + cam->number_line(0) * tspace, tspace));
      boost::shared_ptr<RasterImage> img;
      igccol->add_image(img, tt,
                        "Image" + boost::lexical_cast<std::string>(i + 1));
    }
  }
  ~IgcCollectionRollingShutterFixture() override = default;
  boost::shared_ptr<IgcCollectionRollingShutter> igccol;
};

BOOST_FIXTURE_TEST_SUITE(igc_collection_rolling_shutter,
                         IgcCollectionRollingShutterFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  BOOST_CHECK_EQUAL(igccol->number_image(), 10);
}

BOOST_AUTO_TEST_CASE(image_ground_connection)
{
  // Titles come from add_image
  BOOST_CHECK_EQUAL(igccol->title(0), "Image1");
  BOOST_CHECK_EQUAL(igccol->title(9), "Image10");
  boost::shared_ptr<ImageGroundConnection> igc =
      igccol->image_ground_connection(3);
  BOOST_CHECK(boost::dynamic_pointer_cast<IgcRollingShutter>(igc));
  BOOST_CHECK_EQUAL(igc->title(), "Image4");
  // The igc is cached, so we get the same object again
  BOOST_CHECK(igc == igccol->image_ground_connection(3));
  // Ground <-> image round trip through the collection
  ImageCoordinate ic(100, 200);
  boost::shared_ptr<GroundCoordinate> gc = igccol->ground_coordinate(3, ic);
  ImageCoordinate ic2 = igccol->image_coordinate(3, *gc);
  // IgcRollingShutter interpolates the orbit between the ends of the time
  // table for ground_coordinate, but image_coordinate uses the orbit
  // directly for the look vector, so with a rotating Kepler orbit the round
  // trip is only good to a fraction of a pixel (observed 0.08 sample).
  BOOST_CHECK_SMALL(ic2.line - ic.line, 0.1);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 0.2);
  // Different images are at different times, so see different ground
  BOOST_CHECK(GeoCal::distance(*gc, *igccol->ground_coordinate(4, ic)) > 1e3);
}

BOOST_AUTO_TEST_CASE(range_failure)
{
  BOOST_CHECK_THROW(igccol->image_ground_connection(10), Exception);
  BOOST_CHECK_THROW(igccol->image_ground_connection(-1), Exception);
}

BOOST_AUTO_TEST_CASE(print)
{
  std::ostringstream os;
  os << *igccol;
  BOOST_CHECK(os.str().find("IgcCollectionRollingShutter") !=
              std::string::npos);
  BOOST_CHECK(os.str().find("Number of images: 10") != std::string::npos);
  BOOST_CHECK(os.str().find("Image7") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(subset)
{
  std::vector<int> idx;
  idx.push_back(7);
  idx.push_back(2);
  boost::shared_ptr<IgcCollection> sub = igccol->subset(idx);
  BOOST_CHECK_EQUAL(sub->number_image(), 2);
  BOOST_CHECK_EQUAL(sub->title(0), "Image8");
  BOOST_CHECK_EQUAL(sub->title(1), "Image3");
  // The subset sees the same geometry as the original for the same image
  ImageCoordinate ic(100, 200);
  BOOST_CHECK(GeoCal::distance(*sub->ground_coordinate(0, ic),
                               *igccol->ground_coordinate(7, ic)) < 1e-3);
  BOOST_CHECK(GeoCal::distance(*sub->ground_coordinate(1, ic),
                               *igccol->ground_coordinate(2, ic)) < 1e-3);
  idx.push_back(10);
  BOOST_CHECK_THROW(igccol->subset(idx), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(igccol);
  if(false)
    std::cerr << d;
  boost::shared_ptr<IgcCollectionRollingShutter> igccolr =
      serialize_read_string<IgcCollectionRollingShutter>(d);
  ImageCoordinate ic(100, 200);
  BOOST_CHECK(igccolr->image_coordinate(0, *igccol->ground_coordinate(0, ic)) ==
              ic);
  BOOST_CHECK_MATRIX_CLOSE(igccol->parameter(), igccolr->parameter());
}

BOOST_AUTO_TEST_CASE(timing)
{
  // This test looks at timing information, so we can speed the code
  // up. We don't normally run this.
  return;

  boost::shared_ptr<IgcCollectionRollingShutter> local_igccol =
      serialize_read<IgcCollectionRollingShutter>(
          "/data/geocal_test_data/igccol_rolling_shutter.xml");
  boost::shared_ptr<ImageGroundConnection> igc =
      local_igccol->image_ground_connection(0);
  boost::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(ImageCoordinate(100, 200));
  for(int i = 0; i < 10000; ++i)
    ImageCoordinate ic = igc->image_coordinate(*gc);
}

BOOST_AUTO_TEST_SUITE_END()
