#include "unit_test_support.h"
#include "igc_collection_rolling_shutter.h"
#include "simple_dem.h"
#include "quaternion_camera.h"
#include "rolling_shutter_constant_time_table.h"
#include <atomic>
#include <latch>
#include <memory>
#include <thread>
#include <vector>
#include <sstream>
using namespace GeoCal;

class IgcCollectionRollingShutterFixture : public GlobalFixture {
public:
  IgcCollectionRollingShutterFixture()
  {
    std::shared_ptr<Dem> d(new SimpleDem());
    std::shared_ptr<Camera> cam(new QuaternionCamera(
        boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648, 1.0 / 2500000,
        1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera::LINE_IS_Y));
    Time tmin = Time::parse_time("1998-06-30T10:51:28.32Z");
    std::shared_ptr<Orbit> orb_uncorr(new KeplerOrbit(tmin, tmin + 1000));
    igccol = std::make_shared<IgcCollectionRollingShutter>(orb_uncorr, cam, d);
    for(int i = 0; i < 10; ++i) {
      Time tstart = tmin + 20 * i;
      double tspace = 1e-3;
      std::shared_ptr<TimeTable> tt(new RollingShutterConstantTimeTable(
          tstart, tstart + cam->number_line(0) * tspace, tspace));
      std::shared_ptr<RasterImage> img;
      igccol->add_image(img, tt, "Image" + std::to_string(i + 1));
    }
  }
  std::shared_ptr<IgcCollectionRollingShutter> igccol;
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
  std::shared_ptr<ImageGroundConnection> igc =
      igccol->image_ground_connection(3);
  BOOST_CHECK(std::dynamic_pointer_cast<IgcRollingShutter>(igc));
  BOOST_CHECK_EQUAL(igc->title(), "Image4");
  // The igc is cached, so we get the same object again
  BOOST_CHECK(igc == igccol->image_ground_connection(3));
  // Ground <-> image round trip through the collection
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igccol->ground_coordinate(3, ic);
  ImageCoordinate ic2 = igccol->image_coordinate(3, *gc);
  // image_coordinate solves for the line to about 0.01 (it used to use the
  // full orbit rather than the interpolated one ground_coordinate uses, so
  // the round trip was 0.08 sample off).
  BOOST_CHECK_SMALL(ic2.line - ic.line, 0.01);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 0.01);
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
  BOOST_CHECK(os.str().contains("IgcCollectionRollingShutter"));
  BOOST_CHECK(os.str().contains("Number of images: 10"));
  BOOST_CHECK(os.str().contains("Image7"));
}

BOOST_AUTO_TEST_CASE(subset)
{
  std::vector<int> idx;
  idx.push_back(7);
  idx.push_back(2);
  std::shared_ptr<IgcCollection> sub = igccol->subset(idx);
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
  std::shared_ptr<IgcCollectionRollingShutter> igccolr =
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

  std::shared_ptr<IgcCollectionRollingShutter> local_igccol =
      serialize_read<IgcCollectionRollingShutter>(
          "/data/geocal_test_data/igccol_rolling_shutter.xml");
  std::shared_ptr<ImageGroundConnection> igc =
      local_igccol->image_ground_connection(0);
  std::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(ImageCoordinate(100, 200));
  for(int i = 0; i < 10000; ++i)
    ImageCoordinate ic = igc->image_coordinate(*gc);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // A collection and a subset of it (which shares its orbit) used by
  // several threads at once. A const call must not change the shared
  // orbit (before, the first call for an image made its
  // ImageGroundConnection, which registers with the orbit, and two
  // collections did that without a common lock). Each thread must get
  // its collection's connection for each image, and the same answers
  // as a collection used by one thread.
  IgcCollectionRollingShutterFixture serial_fixture;
  auto& serial = *serial_fixture.igccol;
  const int nimg = igccol->number_image();
  ImageCoordinate ic(100, 200);
  std::vector<std::shared_ptr<GroundCoordinate>> expect;
  expect.reserve(static_cast<std::size_t>(nimg));
  for(int i = 0; i < nimg; ++i)
    expect.push_back(serial.ground_coordinate(i, ic));
  std::vector<int> all_index;
  all_index.reserve(static_cast<std::size_t>(nimg));
  for(int i = 0; i < nimg; ++i)
    all_index.push_back(i);
  const std::vector<std::shared_ptr<IgcCollection>> col = {
      igccol, igccol->subset(all_index)};
  const int nthread = 4;
  std::atomic<int> bad(0);
  std::vector<std::vector<ImageGroundConnection*>> got(
      nthread, std::vector<ImageGroundConnection*>(
                   static_cast<std::size_t>(nimg), nullptr));
  std::latch start(nthread);
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(int th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&, th]() {
      start.arrive_and_wait();
      for(int j = 0; j < nimg; ++j) {
        int i = (j + (th * 3)) % nimg;
        const auto& c = *col[static_cast<std::size_t>(th % 2)];
        auto& g = got[static_cast<std::size_t>(th)];
        g[static_cast<std::size_t>(i)] = c.image_ground_connection(i).get();
        std::shared_ptr<GroundCoordinate> gc = c.ground_coordinate(i, ic);
        const auto& e = *expect[static_cast<std::size_t>(i)];
        if(gc->latitude() != e.latitude() || gc->longitude() != e.longitude())
          ++bad;
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
  for(int th = 2; th < nthread; ++th)
    BOOST_CHECK(got[static_cast<std::size_t>(th)] ==
                got[static_cast<std::size_t>(th % 2)]);
  for(int i = 0; i < nimg; ++i)
    BOOST_CHECK(got[0][static_cast<std::size_t>(i)] ==
                col[0]->image_ground_connection(i).get());
}

BOOST_AUTO_TEST_CASE(errors)
{
  // A connection that can't be made (here an image time outside the
  // orbit) makes add_image and the orbit setter throw and change
  // nothing; a load keeps the collection, and only that image throws.
  Time tmin = igccol->orbit()->min_time();
  std::vector<ImageGroundConnection*> before;
  before.reserve(10);
  for(int i = 0; i < igccol->number_image(); ++i)
    before.push_back(igccol->image_ground_connection(i).get());
  auto unchanged = [&]() {
    BOOST_CHECK_EQUAL(igccol->number_image(), 10);
    for(int i = 0; i < igccol->number_image(); ++i)
      BOOST_CHECK(igccol->image_ground_connection(i).get() ==
                  before[static_cast<std::size_t>(i)]);
  };
  std::shared_ptr<RasterImage> img;
  double tspace = 1e-3;
  auto tt = std::make_shared<RollingShutterConstantTimeTable>(
      tmin + 2000, tmin + 2000 + igccol->camera()->number_line(0) * tspace,
      tspace);
  BOOST_CHECK_THROW(igccol->add_image(img, tt, "Bad"), Exception);
  unchanged();
  std::shared_ptr<Orbit> orb = igccol->orbit();
  auto short_orb = std::make_shared<KeplerOrbit>(tmin, tmin + 100);
  BOOST_CHECK_THROW(igccol->orbit(short_orb), Exception);
  BOOST_CHECK(igccol->orbit() == orb);
  unchanged();
  BOOST_CHECK_THROW(igccol->orbit(nullptr), Exception);
  BOOST_CHECK_THROW(igccol->camera(nullptr), Exception);
  unchanged();
  if(!have_serialize_supported())
    return;
  // An archive whose orbit ends at tmin + 100: images 5 to 9 are
  // outside it. Edit the orbit's max_tm (the first in the archive).
  auto max_pgs = [](const std::string& S) {
    std::size_t b = S.find("<time_pgs>", S.find("<max_tm")) + 10;
    return std::make_pair(b, S.find("</time_pgs>", b) - b);
  };
  std::string d = serialize_write_string(igccol);
  std::string ds = serialize_write_string(short_orb);
  auto [db, dn] = max_pgs(d);
  auto [sb, sn] = max_pgs(ds);
  d.replace(db, dn, ds.substr(sb, sn));
  auto col = serialize_read_string<IgcCollectionRollingShutter>(d);
  BOOST_CHECK_EQUAL(col->number_image(), 10);
  BOOST_CHECK(col->image_ground_connection(4));
  BOOST_CHECK_THROW(col->image_ground_connection(5), Exception);
  BOOST_CHECK_THROW(col->ground_coordinate(9, ImageCoordinate(100, 200)),
                    Exception);
  // Repaired by setting an orbit that covers all the images.
  col->orbit(orb);
  BOOST_CHECK(col->image_ground_connection(9));
}

BOOST_AUTO_TEST_SUITE_END()
