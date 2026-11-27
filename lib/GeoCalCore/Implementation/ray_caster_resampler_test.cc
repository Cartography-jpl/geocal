#include "unit_test_support.h"
#include "ray_caster_resampler.h"
#include "igc_ray_caster.h"
#include "ipi_image_ground_connection.h"
#include "eci.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "coordinate_converter.h"
#include "map_info.h"
#include "geocal_thread_pool.h"
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

class RayCasterResamplerFixture : public GlobalFixture {
public:
  RayCasterResamplerFixture()
  {
    Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
    Time tmax = tmin + (10000 - 1) * 40.8e-3;
    std::shared_ptr<Orbit> orb(new KeplerOrbit);
    // Have camera only 10 samples, just so unit test runs faster
    cam = std::make_shared<SimpleCamera>(58 * Constant::deg_to_rad,
                                         -2.7 * Constant::deg_to_rad, 0,
                                         123.8e-3, 18e-6, 21e-6, 1, 10);
    std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
    std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, 0, tmin, tmax, tt));
    std::shared_ptr<Dem> dem(new SimpleDem());
    img = std::make_shared<MemoryRasterImage>(100, cam->number_sample(0), 0);
    igc = std::make_shared<IpiImageGroundConnection>(ipi, dem, img);
    // Map covering the ground of the first nline lines, with a margin
    double minlon = 1e10, maxlon = -1e10, minlat = 1e10, maxlat = -1e10;
    for(int l : {0, nline - 1})
      for(int s : {0, 9}) {
        Geodetic g(*igc->ground_coordinate(ImageCoordinate(l, s)));
        minlon = std::min(minlon, g.longitude());
        maxlon = std::max(maxlon, g.longitude());
        minlat = std::min(minlat, g.latitude());
        maxlat = std::max(maxlat, g.latitude());
      }
    double margin = 10 * res_deg;
    std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
    double ulx = minlon - margin, uly = maxlat + margin;
    double lrx = maxlon + margin, lry = minlat - margin;
    int nx = static_cast<int>(ceil((lrx - ulx) / res_deg));
    int ny = static_cast<int>(ceil((uly - lry) / res_deg));
    mi = std::make_shared<MapInfo>(conv, ulx, uly, ulx + nx * res_deg,
                                   uly - ny * res_deg, nx, ny);
  }
  std::shared_ptr<IgcRayCaster> caster() const
  {
    return std::make_shared<IgcRayCaster>(igc, 1, 0, nline);
  }
  // Map pixel (line, sample) where ground point of an image pixel is
  void expected_map_pixel(int l, int s, double& map_line,
                          double& map_sample) const
  {
    mi->coordinate(*igc->ground_coordinate(ImageCoordinate(l, s)), map_sample,
                   map_line);
  }
  const int nline = 20;
  const double res_deg = 0.001; // about 100 m
  std::shared_ptr<SimpleCamera> cam;
  std::shared_ptr<MemoryRasterImage> img;
  std::shared_ptr<IpiImageGroundConnection> igc;
  std::shared_ptr<MapInfo> mi;
};

BOOST_FIXTURE_TEST_SUITE(ray_caster_resampler, RayCasterResamplerFixture)

BOOST_AUTO_TEST_CASE(ray_cast_matches_igc)
{
  std::shared_ptr<IgcRayCaster> rc = caster();
  RayCasterResampler rcr(rc, mi);
  BOOST_CHECK(rcr.ray_caster() == rc);
  BOOST_CHECK(rcr.map_info() == mi);
  Array<int, 6> res(nline, rc->shape(1), rc->shape(2), rc->shape(3),
                    rc->shape(4), 2);
  res = -99999;
  rcr.ray_cast_step(res);
  BOOST_CHECK(rc->last_position());
  // Every entry was filled in
  BOOST_CHECK(blitz::all(res > -99999));
  // The pixel locations are where the igc says they are. The pixel footprint
  // is about a map pixel, so allow a few.
  double max_dev = 0, sum_dev = 0;
  int n = 0;
  for(int l = 0; l < nline; ++l)
    for(int s = 0; s < 10; ++s) {
      double ml, ms;
      expected_map_pixel(l, s, ml, ms);
      for(int k1 = 0; k1 < res.extent(2); ++k1)
        for(int k2 = 0; k2 < res.extent(3); ++k2)
          for(int k3 = 0; k3 < res.extent(4); ++k3) {
            double d = std::max(fabs(res(l, s, k1, k2, k3, 0) - ml),
                                fabs(res(l, s, k1, k2, k3, 1) - ms));
            max_dev = std::max(max_dev, d);
            sum_dev += d;
            ++n;
          }
    }
  BOOST_CHECK(max_dev < 4.0);
  BOOST_CHECK(sum_dev / n < 2.0);
  // All the results are inside the map
  BOOST_CHECK(blitz::min(res(Range::all(), Range::all(), Range::all(),
                             Range::all(), Range::all(), 0)) >= 0);
  BOOST_CHECK(blitz::max(res(Range::all(), Range::all(), Range::all(),
                             Range::all(), Range::all(), 0)) <
              mi->number_y_pixel());
  BOOST_CHECK(blitz::min(res(Range::all(), Range::all(), Range::all(),
                             Range::all(), Range::all(), 1)) >= 0);
  BOOST_CHECK(blitz::max(res(Range::all(), Range::all(), Range::all(),
                             Range::all(), Range::all(), 1)) <
              mi->number_x_pixel());
  std::ostringstream os;
  os << rcr;
  BOOST_CHECK(os.str().contains("RayCasterResampler"));
}

BOOST_AUTO_TEST_CASE(ray_cast_step_in_parts)
{
  // Cast in parts in the ThreadPool (RayCaster::subset): every entry
  // filled, the same as a serial cast except where a part's own
  // starting guess lands a ray in the next map pixel.
  ThreadPool& tp = ThreadPool::thread_pool();
  const int nthread_save = tp.number_thread();
  tp.number_thread(4);
  BOOST_CHECK_MESSAGE(igc->thread_safety() == ThreadSafety::THREAD_SAFE,
                      igc->thread_unsafe_reason());
  std::shared_ptr<IgcRayCaster> rc1 = caster();
  RayCasterResampler r1(rc1, mi);
  Array<int, 6> res1(nline, rc1->shape(1), rc1->shape(2), rc1->shape(3),
                     rc1->shape(4), 2);
  res1 = -99999;
  r1.ray_cast_step(res1);
  for(int ntask : {2, 5, -1}) {
    std::shared_ptr<IgcRayCaster> rc2 = caster();
    RayCasterResampler r2(rc2, mi);
    Array<int, 6> res2(res1.shape());
    res2 = -99999;
    const auto nserial = ThreadPool::serial_run_count();
    r2.ray_cast_step(res2, ntask);
    BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial);
    // The parts were cast, not rc2 itself.
    BOOST_CHECK(!rc2->last_position());
    BOOST_CHECK(blitz::all(res2 > -99999));
    BOOST_CHECK(blitz::max(blitz::abs(res2 - res1)) <= 1);
    BOOST_CHECK(blitz::count(res2 != res1) <=
                static_cast<int>(res1.size() / 100));
  }
  // A subset has the parent's settings, inside its range.
  std::shared_ptr<RayCaster> sub = rc1->subset(5, 10);
  BOOST_REQUIRE(sub);
  BOOST_CHECK_EQUAL(sub->start_position(), 5);
  BOOST_CHECK_EQUAL(sub->number_position(), 10);
  for(int i = 1; i < 6; ++i)
    BOOST_CHECK_EQUAL(sub->shape(i), rc1->shape(i));
  BOOST_CHECK_THROW(rc1->subset(5, nline), Exception);
  BOOST_CHECK_THROW(rc1->subset(-1, 2), Exception);
  // A large Resolution (one subpixel) with a fine intersection
  // resolution: a subset keeps the parent's subpixels (it doesn't derive
  // them again from the intersection resolution, which would ask for
  // far too many), and casts in parts.
  auto rc3 = std::make_shared<IgcRayCaster>(igc, 1, 0, nline, 2, 1e4, 10e3, 0,
                                            -1, false, 0.001);
  std::shared_ptr<RayCaster> sub3 = rc3->subset(4, 8);
  BOOST_REQUIRE(sub3);
  for(int i = 0; i < 6; ++i)
    BOOST_CHECK_EQUAL(sub3->shape(i), rc3->shape(i));
  RayCasterResampler r3(rc3, mi);
  Array<int, 6> res3(nline, rc3->shape(1), rc3->shape(2), rc3->shape(3),
                     rc3->shape(4), 2);
  res3 = -99999;
  r3.ray_cast_step(res3, 3);
  BOOST_CHECK(blitz::all(res3 > -99999));
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_CASE(final_radiance)
{
  std::shared_ptr<IgcRayCaster> rc = caster();
  RayCasterResampler rcr(rc, mi);
  Array<int, 6> res(nline, rc->shape(1), rc->shape(2), rc->shape(3),
                    rc->shape(4), 2);
  rcr.ray_cast_step(res);
  // Constant input image: output is the same constant wherever any ray lands,
  // and 0 elsewhere.
  MemoryRasterImage cimg(nline, 10, 7);
  Array<int, 2> rad(mi->number_y_pixel(), mi->number_x_pixel());
  Array<int, 2> cnt(mi->number_y_pixel(), mi->number_x_pixel());
  rad = 0;
  cnt = 0;
  rcr.final_rad_step(cimg, res, rad, cnt);
  BOOST_CHECK(blitz::any(cnt > 0));
  BOOST_CHECK(blitz::all((cnt > 0) == (rad == 7)));
  BOOST_CHECK(blitz::all((cnt == 0) == (rad == 0)));
  // Total number of rays is accounted for (all are inside the map)
  BOOST_CHECK_EQUAL(blitz::sum(cnt), static_cast<int>(res.extent(0)) *
                                         res.extent(1) * res.extent(2) *
                                         res.extent(3) * res.extent(4));
  // The map pixel of the center of each image pixel was hit
  for(int l = 0; l < nline; ++l)
    for(int s = 0; s < 10; ++s) {
      double ml, ms;
      expected_map_pixel(l, s, ml, ms);
      bool hit = false;
      for(int dl = -1; dl <= 1; ++dl)
        for(int ds = -1; ds <= 1; ++ds)
          if(cnt(static_cast<int>(floor(ml)) + dl,
                 static_cast<int>(floor(ms)) + ds) > 0)
            hit = true;
      BOOST_CHECK(hit);
    }
  // Gradient image in the line direction. The resampled map has the line
  // number of the data that landed on it, here the line number is also
  // something we can compare to the igc.
  MemoryRasterImage gimg(nline, 10);
  for(int l = 0; l < nline; ++l)
    for(int s = 0; s < 10; ++s)
      gimg.write(l, s, 100 + l);
  Array<double, 2> radd(mi->number_y_pixel(), mi->number_x_pixel());
  Array<int, 2> cntd(mi->number_y_pixel(), mi->number_x_pixel());
  radd = 0;
  cntd = 0;
  rcr.final_rad_step_double(gimg, res, radd, cntd);
  BOOST_CHECK(blitz::all(cntd == cnt));
  BOOST_CHECK(blitz::all((cntd > 0) == (radd >= 100)));
  BOOST_CHECK(blitz::max(radd) < 100 + nline);
  for(int l = 1; l < nline - 1; ++l) {
    double ml, ms;
    expected_map_pixel(l, 5, ml, ms);
    double v = radd(static_cast<int>(floor(ml)), static_cast<int>(floor(ms)));
    // Rays from neighboring lines land on the same map pixel
    BOOST_CHECK(fabs(v - (100 + l)) < 3.0);
  }
  // Constant image gives the same as the integer version
  MemoryRasterImage cimg2(nline, 10, 7);
  Array<double, 2> radd2(mi->number_y_pixel(), mi->number_x_pixel());
  Array<int, 2> cntd2(mi->number_y_pixel(), mi->number_x_pixel());
  radd2 = 0;
  cntd2 = 0;
  rcr.final_rad_step_double(cimg2, res, radd2, cntd2);
  BOOST_CHECK(blitz::all((cntd2 > 0) == (radd2 > 6.99999)));
  BOOST_CHECK(blitz::all(
      blitz::where(cntd2 > 0, fabs(radd2 - 7.0) < 1e-10, radd2 == 0.0)));
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  std::shared_ptr<IgcRayCaster> rc = caster();
  RayCasterResampler rcr(rc, mi);
  // Not big enough for the number of positions
  Array<int, 6> res_small(nline - 1, rc->shape(1), rc->shape(2), rc->shape(3),
                          rc->shape(4), 2);
  BOOST_CHECK_THROW(rcr.ray_cast_step(res_small), Exception);
  // Wrong shape in the other dimensions
  Array<int, 6> res_bad(nline, rc->shape(1) + 1, rc->shape(2), rc->shape(3),
                        rc->shape(4), 2);
  BOOST_CHECK_THROW(rcr.ray_cast_step(res_bad), Exception);
  Array<int, 6> res_bad2(nline, rc->shape(1), rc->shape(2), rc->shape(3),
                         rc->shape(4), 3);
  BOOST_CHECK_THROW(rcr.ray_cast_step(res_bad2), Exception);
  Array<int, 6> res(nline, rc->shape(1), rc->shape(2), rc->shape(3),
                    rc->shape(4), 2);
  res = 0;
  MemoryRasterImage cimg(nline, 10, 7);
  Array<int, 2> rad_bad(mi->number_y_pixel() + 1, mi->number_x_pixel());
  Array<int, 2> cnt(mi->number_y_pixel(), mi->number_x_pixel());
  Array<int, 2> rad(mi->number_y_pixel(), mi->number_x_pixel());
  Array<int, 2> cnt_bad(mi->number_y_pixel(), mi->number_x_pixel() - 1);
  BOOST_CHECK_THROW(rcr.final_rad_step(cimg, res, rad_bad, cnt), Exception);
  BOOST_CHECK_THROW(rcr.final_rad_step(cimg, res, rad, cnt_bad), Exception);
  Array<double, 2> radd_bad(mi->number_y_pixel(), mi->number_x_pixel() + 1);
  Array<double, 2> radd(mi->number_y_pixel(), mi->number_x_pixel());
  BOOST_CHECK_THROW(rcr.final_rad_step_double(cimg, res, radd_bad, cnt),
                    Exception);
  BOOST_CHECK_THROW(rcr.final_rad_step_double(cimg, res, radd, cnt_bad),
                    Exception);
  // Image too small for the ray cast results is an error in the double version
  res(0, 0, 0, 0, 0, 0) = 0;
  res(0, 0, 0, 0, 0, 1) = 0;
  MemoryRasterImage tiny(nline - 1, 10, 7);
  Array<int, 2> cnt2(mi->number_y_pixel(), mi->number_x_pixel());
  cnt2 = 0;
  radd = 0;
  BOOST_CHECK_THROW(rcr.final_rad_step_double(tiny, res, radd, cnt2),
                    Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<IgcRayCaster> rc = caster();
  std::shared_ptr<RayCasterResampler> rcr =
      std::make_shared<RayCasterResampler>(rc, mi);
  std::string d = serialize_write_string(rcr);
  std::shared_ptr<RayCasterResampler> rcrr =
      serialize_read_string<RayCasterResampler>(d);
  BOOST_CHECK_EQUAL(rcrr->map_info()->number_x_pixel(), mi->number_x_pixel());
  BOOST_CHECK_EQUAL(rcrr->map_info()->number_y_pixel(), mi->number_y_pixel());
  BOOST_CHECK_EQUAL(rcrr->ray_caster()->number_position(), nline);
  Array<int, 6> res(nline, rc->shape(1), rc->shape(2), rc->shape(3),
                    rc->shape(4), 2);
  Array<int, 6> resr(res.shape());
  rcr->ray_cast_step(res);
  rcrr->ray_cast_step(resr);
  BOOST_CHECK(blitz::all(res == resr));
}

BOOST_AUTO_TEST_SUITE_END()
