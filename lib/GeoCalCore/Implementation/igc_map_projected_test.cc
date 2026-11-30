#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "igc_map_projected.h"
#include "vicar_lite_file.h"
#include "gdal_raster_image.h"
#include "rpc_image_ground_connection.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "image_mask_image.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "coordinate_converter.h"
#include "geocal_thread_pool.h"
#include "raster_image_multi_band_variable.h"
#include <atomic>
#include <memory>
#include <sstream>
#ifdef HAVE_VICAR_RTL
#include "vicar_raster_image.h"
#endif

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(igc_map_projected, GlobalFixture)
BOOST_AUTO_TEST_CASE(full_res)
{
  std::shared_ptr<Dem> dem(
      new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<RasterImageMultiBandVariable> img_mb =
      std::make_shared<RasterImageMultiBandVariable>();
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  std::shared_ptr<ImageGroundConnection> igc(
      new RpcImageGroundConnection(img->rpc(), dem, img));
  std::shared_ptr<ImageGroundConnection> igc_mb(
      new RpcImageGroundConnection(img->rpc(), dem, img_mb));
  GdalRasterImage simg(stereo_test_data_dir() + "10MAY21-1_projected.tif");
  IgcMapProjected mp(simg.map_info(), igc);
  IgcMapProjectedMultiBand mp_mb(simg.map_info(), igc_mb);

  // Manually inspected output as ok. For testing, just check a single
  // value. If this fails, you may want to enable writing out the full
  // output and seeing what is going on.
  BOOST_CHECK_CLOSE(mp.read_double(473, 1000, 100, 100)(0, 0),
                    394.18319143107396, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(473, 1000, 100, 100)(0, 0, 0),
                    394.18319143107396, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(473, 1000, 100, 100)(1, 0, 0),
                    394.18319143107396, 1e-4);
  // Optionally write this out for manual inspection
  if(false) {
#ifdef HAVE_VICAR_RTL
    VicarRasterImage out("full_res.img", mp.map_info(), "HALF");
    copy(mp, out);
#endif
  }
}

BOOST_AUTO_TEST_CASE(averaged_res)
{
  std::shared_ptr<Dem> dem(
      new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<RasterImageMultiBandVariable> img_mb =
      std::make_shared<RasterImageMultiBandVariable>();
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  std::shared_ptr<ImageGroundConnection> igc(
      new RpcImageGroundConnection(img->rpc(), dem, img));
  std::shared_ptr<ImageGroundConnection> igc_mb(
      new RpcImageGroundConnection(img->rpc(), dem, img_mb));
  GdalRasterImage simg(stereo_test_data_dir() + "10MAY21-1_projected.tif");
  IgcMapProjected mp(simg.map_info().scale(2.5, 2.5), igc);
  IgcMapProjectedMultiBand mp_mb(simg.map_info().scale(2.5, 2.5), igc_mb);

  // Manually inspected output as ok. For testing, just check a single
  // value. If this fails, you may want to enable writing out the full
  // output and seeing what is going on.
  BOOST_CHECK_CLOSE(mp.read_double(273, 200, 100, 100)(0, 0),
                    448.04033680543279, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(273, 200, 100, 100)(0, 0, 0),
                    448.04033680543279, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(273, 200, 100, 100)(1, 0, 0),
                    448.04033680543279, 1e-4);
  // Optionally write this out for manual inspection
  if(false) {
#ifdef HAVE_VICAR_RTL
    VicarRasterImage out("averaged_res.img", mp.map_info(), "HALF");
    copy(mp, out);
#endif
  }
}

BOOST_AUTO_TEST_CASE(grid_res)
{
  std::shared_ptr<Dem> dem(
      new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<RasterImageMultiBandVariable> img_mb =
      std::make_shared<RasterImageMultiBandVariable>();
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  std::shared_ptr<ImageGroundConnection> igc(
      new RpcImageGroundConnection(img->rpc(), dem, img));
  std::shared_ptr<ImageGroundConnection> igc_mb(
      new RpcImageGroundConnection(img->rpc(), dem, img_mb));
  GdalRasterImage simg(stereo_test_data_dir() + "10MAY21-1_projected.tif");
  IgcMapProjected mp(simg.map_info(), igc, 10);
  IgcMapProjectedMultiBand mp_mb(simg.map_info(), igc_mb, 10);

  // Manually inspected output as ok. For testing, just check a single
  // value. If this fails, you may want to enable writing out the full
  // output and seeing what is going on.
  BOOST_CHECK_CLOSE(mp.read_double(473, 1000, 100, 100)(0, 0),
                    393.99503672488697, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(473, 1000, 100, 100)(0, 0, 0),
                    393.99503672488697, 1e-4);
  BOOST_CHECK_CLOSE(mp_mb.read_double(473, 1000, 100, 100)(1, 0, 0),
                    393.99503672488697, 1e-4);

  // Optionally write this out for manual inspection
  if(false) {
#ifdef HAVE_VICAR_RTL
    VicarRasterImage out("grid_res.img", mp.map_info(), "HALF");
    copy(mp, out);
#endif
  }
}

BOOST_AUTO_TEST_SUITE_END()

// The tests below use synthetic data, a frame camera looking down from a
// KeplerOrbit at a flat surface.
namespace {
const int nimg = 100;
// Image is a linear function of line and sample, so bilinear interpolation
// reproduces it exactly
inline double img_value(double line, double sample)
{
  return 100 + 2 * line + 3 * sample;
}
}

class IgcMapProjectedSyntheticFixture : public GlobalFixture {
public:
  IgcMapProjectedSyntheticFixture()
  {
    Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
    KeplerOrbit orb;
    std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
    cam = std::make_shared<SimpleCamera>(0, 0, 0, 123.8e-3, 18e-6, 18e-6, nimg,
                                         nimg);
    dem = std::make_shared<SimpleDem>(0);
    img = std::make_shared<MemoryRasterImage>(nimg, nimg);
    for(int i = 0; i < nimg; ++i)
      for(int j = 0; j < nimg; ++j)
        img->write(i, j, img_value(i, j));
    igc = std::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img);
    // Map about 20 percent bigger than the image footprint, at the image
    // resolution (so no averaging)
    Geodetic c(
        *igc->ground_coordinate(ImageCoordinate(nimg / 2.0, nimg / 2.0)));
    double res = igc->resolution_meter(ImageCoordinate(nimg / 2.0, nimg / 2.0));
    // Roughly 111 km per degree
    double deg = res / 111e3;
    nmap = 120;
    std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
    mi = std::make_shared<MapInfo>(conv, c.longitude() - nmap / 2 * deg,
                                   c.latitude() + nmap / 2 * deg,
                                   c.longitude() + nmap / 2 * deg,
                                   c.latitude() - nmap / 2 * deg, nmap, nmap);
  }
  // IGC like igc, but with a multiband image rather than a single band one
  std::shared_ptr<ImageGroundConnection>
  multi_band_igc(const std::shared_ptr<RasterImageMultiBand>& mb) const
  {
    std::shared_ptr<ImageGroundConnection> res(
        new ImageGroundConnectionCopy(igc));
    res->image(std::shared_ptr<RasterImage>());
    res->image_multi_band(mb);
    return res;
  }
  // Expected value for map pixel, or fill value if outside the data
  double expected(int ml, int ms, double fill, bool& interior) const
  {
    std::shared_ptr<GroundCoordinate> gc = mi->ground_coordinate(ms, ml, *dem);
    ImageCoordinate ic = igc->image_coordinate(*gc);
    interior = (ic.line > 3 && ic.line < nimg - 4 && ic.sample > 3 &&
                ic.sample < nimg - 4);
    // The image covers -0.5 to nimg - 0.5 (RasterImage's pixel convention);
    // in the outer half pixels the value is the edge's, which the tests
    // don't check (neither interior nor fill).
    if(ic.line < -0.5 || ic.line >= nimg - 0.5 || ic.sample < -0.5 ||
       ic.sample >= nimg - 0.5)
      return fill;
    return img_value(ic.line, ic.sample);
  }
  std::shared_ptr<SimpleCamera> cam;
  std::shared_ptr<Dem> dem;
  std::shared_ptr<MemoryRasterImage> img;
  std::shared_ptr<OrbitDataImageGroundConnection> igc;
  std::shared_ptr<MapInfo> mi;
  int nmap;
};

namespace {
// An IGC that reports failure for ground points that map above line
// Line_fail, so the grid falls back to doing each pixel near it.
class FailingIgc : public ImageGroundConnectionCopy {
public:
  FailingIgc(const std::shared_ptr<ImageGroundConnection>& Igc,
             double Line_fail)
    : ImageGroundConnectionCopy(Igc), line_fail(Line_fail)
  {
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ImageGroundConnectionCopy::image_coordinate_with_status(Gc, Res, Success);
    if(Success && Res.line < line_fail)
      Success = false;
  }
private:
  double line_fail;
};

// A subclass of a marked class isn't marked, so this is a DEM that
// isn't thread safe.
class UnmarkedDem : public SimpleDem {};

// An IGC that counts its image_coordinate_with_status calls. It is
// marked (the count is atomic), so the parallel read uses threads.
class CountingIgc : public ImageGroundConnectionCopy {
public:
  GEOCAL_THREAD_SAFE(CountingIgc);
  explicit CountingIgc(const std::shared_ptr<ImageGroundConnection>& Igc)
    : ImageGroundConnectionCopy(Igc)
  {
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ++count;
    ImageGroundConnectionCopy::image_coordinate_with_status(Gc, Res, Success);
  }
  mutable std::atomic<long> count = 0;
};

// Restores the ThreadPool's thread count after a test that changes it.
struct RestoreThreadPool {
  RestoreThreadPool() = default;
  RestoreThreadPool(const RestoreThreadPool&) = delete;
  RestoreThreadPool& operator=(const RestoreThreadPool&) = delete;
  ~RestoreThreadPool() { ThreadPool::thread_pool().number_thread(nthread); }
  int nthread = ThreadPool::thread_pool().number_thread();
};
}

BOOST_FIXTURE_TEST_SUITE(igc_map_projected_synthetic,
                         IgcMapProjectedSyntheticFixture)

BOOST_AUTO_TEST_CASE(matches_igc_image_coordinate)
{
  IgcMapProjected mp(*mi, igc, 1, 1, true, -1, -1, -999.0);
  BOOST_CHECK_EQUAL(mp.avg_factor(), 1);
  BOOST_CHECK_EQUAL(mp.grid_spacing(), 1);
  BOOST_CHECK(mp.read_into_memory());
  BOOST_CHECK_CLOSE(mp.fill_value(), -999.0, 1e-10);
  BOOST_CHECK(mp.igc_original() == igc);
  BOOST_CHECK_EQUAL(mp.number_line(), nmap);
  BOOST_CHECK_EQUAL(mp.number_sample(), nmap);
  int ninterior = 0, noutside = 0;
  blitz::Array<double, 2> d = mp.read_double(0, 0, nmap, nmap);
  for(int i = 0; i < nmap; i += 3)
    for(int j = 0; j < nmap; j += 3) {
      bool interior;
      double e = expected(i, j, -999.0, interior);
      if(interior) {
        BOOST_CHECK_SMALL(d(i, j) - e, 0.05);
        ++ninterior;
      } else if(e == -999.0) {
        // Clearly outside the image, we get the fill value
        BOOST_CHECK_CLOSE(d(i, j), -999.0, 1e-8);
        ++noutside;
      }
    }
  // We really did test both inside and outside
  BOOST_CHECK(ninterior > 100);
  BOOST_CHECK(noutside > 100);
  std::ostringstream os;
  os << mp;
  BOOST_CHECK(os.str().contains("IgcMapProjected"));
}

BOOST_AUTO_TEST_CASE(grid_spacing_and_not_in_memory)
{
  IgcMapProjected mp(*mi, igc, 1, 1, true);
  IgcMapProjected mp_grid(*mi, igc, 7, 1, true);
  IgcMapProjected mp_nomem(*mi, igc, 1, 1, false);
  BOOST_CHECK_EQUAL(mp_grid.grid_spacing(), 7);
  BOOST_CHECK(!mp_nomem.read_into_memory());
  blitz::Array<double, 2> d = mp.read_double(0, 0, nmap, nmap);
  blitz::Array<double, 2> dg = mp_grid.read_double(0, 0, nmap, nmap);
  blitz::Array<double, 2> dn = mp_nomem.read_double(0, 0, nmap, nmap);
  // The grid interpolates the ground to image calculation. For a frame
  // camera over a small area this is accurate to a small fraction of a
  // pixel, which is a fraction of a DN gradient (2 or 3 per pixel)
  for(int i = 0; i < nmap; ++i)
    for(int j = 0; j < nmap; ++j) {
      BOOST_CHECK_SMALL(dn(i, j) - d(i, j), 1e-8);
      bool interior;
      expected(i, j, 0.0, interior);
      if(interior)
        BOOST_CHECK_SMALL(dg(i, j) - d(i, j), 0.5);
    }
  // Reading a subset gives the same values as the whole thing
  blitz::Array<double, 2> sub = mp.read_double(30, 40, 20, 25);
  BOOST_CHECK_MATRIX_CLOSE_TOL(
      sub, d(blitz::Range(30, 49), blitz::Range(40, 64)), 1e-10);
  // Using tiles gives the same values
  IgcMapProjected mp_tile(*mi, igc, 1, 1, true, 32, 32);
  blitz::Array<double, 2> dt = mp_tile.read_double(0, 0, nmap, nmap);
  BOOST_CHECK_MATRIX_CLOSE_TOL(dt, d, 1e-8);
}

BOOST_AUTO_TEST_CASE(averaging)
{
  // Map pixels 2.5 times the nominal igc resolution, so we average 2 x 2
  MapInfo mi2 = mi->scale(2.5, 2.5);
  IgcMapProjected mp(mi2, igc);
  BOOST_CHECK_EQUAL(mp.avg_factor(), 2);
  // Average of a linear function is the function at the average location. The
  // averaged pixel (i, j) covers original pixels 2i, 2i+1, so is centered at
  // 2i+0.5. We just check that we are within a pixel's worth of gradient of
  // the unaveraged data
  IgcMapProjected mp1(mi2, igc, 1, 1);
  blitz::Array<double, 2> d =
      mp.read_double(0, 0, mp.number_line(), mp.number_sample());
  blitz::Array<double, 2> d1 =
      mp1.read_double(0, 0, mp1.number_line(), mp1.number_sample());
  int n = 0;
  for(int i = 0; i < mp.number_line(); ++i)
    for(int j = 0; j < mp.number_sample(); ++j) {
      bool interior;
      std::shared_ptr<GroundCoordinate> gc = mi2.ground_coordinate(j, i, *dem);
      ImageCoordinate ic = igc->image_coordinate(*gc);
      interior = (ic.line > 5 && ic.line < nimg - 6 && ic.sample > 5 &&
                  ic.sample < nimg - 6);
      if(interior) {
        BOOST_CHECK_SMALL(d(i, j) - d1(i, j), 6.0);
        ++n;
      }
    }
  BOOST_CHECK(n > 100);
}

BOOST_AUTO_TEST_CASE(multi_band)
{
  std::shared_ptr<MemoryRasterImage> img2 =
      std::make_shared<MemoryRasterImage>(nimg, nimg);
  for(int i = 0; i < nimg; ++i)
    for(int j = 0; j < nimg; ++j)
      img2->write(i, j, 1000 - i);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img2);
  std::shared_ptr<ImageGroundConnection> igc_mb = multi_band_igc(mb);
  IgcMapProjectedMultiBand mpm(*mi, igc_mb, 1, 1, true, -1, -1, -5.0);
  IgcMapProjected mp(*mi, igc, 1, 1, true, -1, -1, -5.0);
  BOOST_CHECK_EQUAL(mpm.number_band(), 2);
  BOOST_CHECK_CLOSE(mpm.fill_value(), -5.0, 1e-10);
  blitz::Array<double, 3> d = mpm.read_double(0, 0, nmap, nmap);
  blitz::Array<double, 2> d0 = mp.read_double(0, 0, nmap, nmap);
  BOOST_CHECK_EQUAL(d.extent(0), 2);
  int n = 0;
  for(int i = 0; i < nmap; ++i)
    for(int j = 0; j < nmap; ++j) {
      BOOST_CHECK_SMALL(d(0, i, j) - d0(i, j), 1e-8);
      bool interior;
      expected(i, j, 0.0, interior);
      if(interior) {
        std::shared_ptr<GroundCoordinate> gc =
            mi->ground_coordinate(j, i, *dem);
        ImageCoordinate ic = igc->image_coordinate(*gc);
        BOOST_CHECK_SMALL(d(1, i, j) - (1000 - ic.line), 0.05);
        ++n;
      }
    }
  BOOST_CHECK(n > 100);
  std::ostringstream os;
  os << mpm;
  BOOST_CHECK(os.str().contains("IgcMapProjectedMultiBand"));
  // Grid version
  IgcMapProjectedMultiBand mpm_grid(*mi, igc_mb, 7, 1, true, -1, -1, -5.0);
  blitz::Array<double, 3> dg = mpm_grid.read_double(0, 0, nmap, nmap);
  for(int i = 0; i < nmap; ++i)
    for(int j = 0; j < nmap; ++j) {
      bool interior;
      expected(i, j, 0.0, interior);
      if(interior)
        BOOST_CHECK_SMALL(dg(1, i, j) - d(1, i, j), 0.5);
    }
}

// The grid's fallback, where a corner of a grid cell fails. The multiband
// version used to loop over the bands there instead of the lines and
// samples, so it filled only the first two lines of each cell.
BOOST_AUTO_TEST_CASE(grid_fallback)
{
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img);
  auto igc_fail = std::make_shared<FailingIgc>(igc, nimg / 2.0);
  auto igc_mb_fail =
      std::make_shared<FailingIgc>(multi_band_igc(mb), nimg / 2.0);
  for(int grid_spacing : {1, 7}) {
    IgcMapProjected mp(*mi, igc_fail, grid_spacing, 1, true, -1, -1, -5.0);
    IgcMapProjectedMultiBand mpm(*mi, igc_mb_fail, grid_spacing, 1, true, -1,
                                 -1, -5.0);
    blitz::Array<double, 2> d = mp.read_double(0, 0, nmap, nmap);
    blitz::Array<double, 3> dm = mpm.read_double(0, 0, nmap, nmap);
    BOOST_CHECK_MATRIX_CLOSE(dm(0, blitz::Range::all(), blitz::Range::all()),
                             d);
    BOOST_CHECK_MATRIX_CLOSE(dm(1, blitz::Range::all(), blitz::Range::all()),
                             d);
    // Some of the map is filled because of the failures, some not.
    BOOST_CHECK(blitz::count(d == -5.0) > nmap);
    BOOST_CHECK(blitz::count(d != -5.0) > nmap);
  }
}

// The parallel calculation gives exactly the serial answer, for any
// number of blocks, with and without the grid; and runs serially when
// something isn't thread safe.
BOOST_AUTO_TEST_CASE(read_double_parallel)
{
  RestoreThreadPool restore;
  ThreadPool::thread_pool().number_thread(4);
  for(int grid_spacing : {1, 3, 7}) {
    IgcMapProjected mp(*mi, igc, grid_spacing, 1, true, -1, -1, -999.0);
    blitz::Array<double, 2> d = mp.read_double(0, 0, nmap, nmap);
    auto nserial = ThreadPool::serial_run_count();
    for(int ntask : {-1, 1, 5, 13}) {
      blitz::Array<double, 2> dp =
          mp.read_double_parallel(0, 0, nmap, nmap, ntask);
      BOOST_CHECK(blitz::all(dp == d));
    }
    BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial);
    blitz::Array<double, 2> sub = mp.read_double_parallel(31, 17, 40, 50, 6);
    BOOST_CHECK(
        blitz::all(sub == d(blitz::Range(31, 70), blitz::Range(17, 66))));
  }
  IgcMapProjected mp(*mi, igc, 3, 1, true, -1, -1, -999.0);
  BOOST_CHECK_THROW(mp.read_double_parallel(nmap - 5, 0, 10, 10), Exception);
  BOOST_CHECK_EQUAL(mp.read_double_parallel(0, 0, 0, 10).size(), 0);
  // With a DEM that isn't thread safe, it runs serially (counted), and
  // gives the same answer (the DEM has the same height).
  auto igc_unsafe = std::make_shared<ImageGroundConnectionCopy>(igc);
  igc_unsafe->dem(std::make_shared<UnmarkedDem>());
  IgcMapProjected mpu(*mi, igc_unsafe, 3, 1, true, -1, -1, -999.0);
  auto nserial = ThreadPool::serial_run_count();
  blitz::Array<double, 2> du = mpu.read_double_parallel(0, 0, nmap, nmap);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial + 1);
  BOOST_CHECK(blitz::all(du == mp.read_double(0, 0, nmap, nmap)));
}

BOOST_AUTO_TEST_CASE(read_double_parallel_work)
{
  // The parallel read splits the work in whole rows of grid cells, so
  // it makes no more IGC calls than the serial read, for any task count
  // and a request that starts and ends inside a cell.
  RestoreThreadPool restore;
  ThreadPool::thread_pool().number_thread(4);
  auto cigc = std::make_shared<CountingIgc>(igc);
  BOOST_CHECK(cigc->thread_safety() == ThreadSafety::THREAD_SAFE);
  for(int grid_spacing : {1, 7, 10}) {
    IgcMapProjected mp(*mi, cigc, grid_spacing, 1, true, -1, -1, -999.0);
    blitz::Array<double, 2> d = mp.read_double(3, 5, nmap - 10, nmap - 20);
    // One task is the serial calculation of just this area.
    cigc->count = 0;
    blitz::Array<double, 2> d1 =
        mp.read_double_parallel(3, 5, nmap - 10, nmap - 20, 1);
    long nserial_call = cigc->count;
    BOOST_CHECK(nserial_call > 0);
    BOOST_CHECK(blitz::all(d1 == d));
    auto nserial = ThreadPool::serial_run_count();
    for(int ntask : {5, 13, 1000}) {
      cigc->count = 0;
      blitz::Array<double, 2> dp =
          mp.read_double_parallel(3, 5, nmap - 10, nmap - 20, ntask);
      BOOST_CHECK(blitz::all(dp == d));
      BOOST_CHECK_EQUAL(cigc->count.load(), nserial_call);
    }
    BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial);
  }
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  // Image based version requires an image
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  std::shared_ptr<ImageGroundConnection> igc_mb = multi_band_igc(mb);
  BOOST_CHECK_THROW(IgcMapProjected(*mi, igc_mb), Exception);
  // Grid spacing has to be at least 1
  BOOST_CHECK_THROW(IgcMapProjected(*mi, igc, 0), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<IgcMapProjected> mp =
      std::make_shared<IgcMapProjected>(*mi, igc, 3, 1, true, -1, -1, -7.0);
  std::string d = serialize_write_string(mp);
  std::shared_ptr<IgcMapProjected> mpr =
      serialize_read_string<IgcMapProjected>(d);
  BOOST_CHECK_EQUAL(mpr->grid_spacing(), 3);
  BOOST_CHECK_EQUAL(mpr->avg_factor(), 1);
  BOOST_CHECK_CLOSE(mpr->fill_value(), -7.0, 1e-10);
  blitz::Array<double, 2> d1 = mp->read_double(10, 10, 50, 50);
  blitz::Array<double, 2> d2 = mpr->read_double(10, 10, 50, 50);
  BOOST_CHECK_MATRIX_CLOSE_TOL(d1, d2, 1e-8);
}

// Pixel reads follow a change of the connection (finding 124): after the
// DEM or the camera changes, a pixel read (through the kept tiles) agrees
// with read_double and with a new object, for each way the connection is
// used (as is, an in memory copy, averaged, on a grid) and through a
// wrapper.
BOOST_AUTO_TEST_CASE(follows_igc_change)
{
  struct Config {
    int grid, avg;
    bool mem;
  };
  const int ln = 30, smp = 35;
  for(const Config& cfg : {Config{.grid = 1, .avg = 1, .mem = false},
                           Config{.grid = 1, .avg = 1, .mem = true},
                           Config{.grid = 3, .avg = 1, .mem = true},
                           Config{.grid = 1, .avg = 2, .mem = true},
                           Config{.grid = 1, .avg = 2, .mem = false},
                           Config{.grid = 3, .avg = 2, .mem = true}})
    for(int kind = 0; kind < 3; ++kind) {
      BOOST_TEST_CONTEXT("grid " << cfg.grid << " avg " << cfg.avg << " mem "
                                 << cfg.mem << " kind " << kind)
      {
        auto ig = std::make_shared<OrbitDataImageGroundConnection>(
            igc->orbit_data(), cam, dem, img);
        std::shared_ptr<ImageGroundConnection> top = ig;
        if(kind == 2)
          top = std::make_shared<OffsetImageGroundConnection>(ig, 0.0, 0.0);
        auto make = [&] {
          return std::make_shared<IgcMapProjected>(*mi, top, cfg.grid, cfg.avg,
                                                   cfg.mem, -1, -1, -5.0);
        };
        std::shared_ptr<IgcMapProjected> mp = make();
        double before = mp->unchecked_read_double(ln, smp);
        if(kind == 0)
          ig->dem(std::make_shared<SimpleDem>(3000));
        else
          ig->camera(std::make_shared<SimpleCamera>(0, 0, 0, 123.8e-3 * 1.01,
                                                    18e-6, 18e-6, nimg, nimg));
        double after = mp->unchecked_read_double(ln, smp);
        BOOST_CHECK(std::abs(after - before) > 1e-3);
        BOOST_CHECK_CLOSE(after, mp->read_double(ln, smp, 1, 1)(0, 0), 1e-10);
        BOOST_CHECK_CLOSE(after, make()->unchecked_read_double(ln, smp), 1e-10);
      }
    }
}

// The set oracle (fix plan 2, C9): the object changed later, its pickled
// copy changed the same way and a new object agree (finding 124)
BOOST_AUTO_TEST_CASE(follows_igc_change_serialized)
{
  if(!have_serialize_supported())
    return;
  const int ln = 30, smp = 35;
  for(int avg : {1, 2}) {
    auto ig = std::make_shared<OrbitDataImageGroundConnection>(
        igc->orbit_data(), cam, dem, img);
    auto mp =
        std::make_shared<IgcMapProjected>(*mi, ig, 1, avg, true, -1, -1, -5.0);
    mp->unchecked_read_double(ln, smp);
    auto mpr =
        serialize_read_string<IgcMapProjected>(serialize_write_string(mp));
    mpr->unchecked_read_double(ln, smp);
    ig->dem(std::make_shared<SimpleDem>(3000));
    mpr->igc_original()->dem(std::make_shared<SimpleDem>(3000));
    double fresh = IgcMapProjected(*mi, ig, 1, avg, true, -1, -1, -5.0)
                       .unchecked_read_double(ln, smp);
    BOOST_CHECK_CLOSE(mp->unchecked_read_double(ln, smp), fresh, 1e-10);
    BOOST_CHECK_CLOSE(mpr->unchecked_read_double(ln, smp), fresh, 1e-10);
  }
}

// The same for IgcMapProjectedMultiBand
BOOST_AUTO_TEST_CASE(multi_band_follows_igc_change)
{
  const int ln = 30, smp = 35;
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img);
  for(int avg : {1, 2}) {
    std::shared_ptr<ImageGroundConnection> igc_mb = multi_band_igc(mb);
    auto make = [&] {
      return std::make_shared<IgcMapProjectedMultiBand>(*mi, igc_mb, 1, avg,
                                                        true, -1, -1, -5.0);
    };
    auto mpm = make();
    double before = mpm->raster_image(1).unchecked_read_double(ln, smp);
    mpm->read_double(ln, smp, 1, 1);
    igc_mb->dem(std::make_shared<SimpleDem>(3000));
    double after = mpm->raster_image(1).unchecked_read_double(ln, smp);
    BOOST_CHECK(std::abs(after - before) > 1e-3);
    BOOST_CHECK_CLOSE(after, mpm->read_double(ln, smp, 1, 1)(1, 0, 0), 1e-10);
    BOOST_CHECK_CLOSE(
        after, make()->raster_image(1).unchecked_read_double(ln, smp), 1e-10);
  }
}

BOOST_AUTO_TEST_CASE(image_mask)
{
  // A map pixel whose image coordinate is in the square up to one pixel
  // above and left of a masked pixel interpolates with that pixel, so it
  // should be fill. The grid interpolation used to check only the pixel
  // the image coordinate truncates to.
  const int lmask = 50, smask = 50;
  std::shared_ptr<MemoryRasterImage> mimg =
      std::make_shared<MemoryRasterImage>(nimg, nimg, 1);
  mimg->write(lmask, smask, 0);
  std::shared_ptr<ImageGroundConnection> igc_mask(
      new ImageGroundConnectionCopy(igc));
  igc_mask->image_mask(std::make_shared<ImageMaskImage>(mimg));
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img);
  std::shared_ptr<ImageGroundConnection> igc_mb = multi_band_igc(mb);
  igc_mb->image_mask(std::make_shared<ImageMaskImage>(mimg));
  // Map 4 times finer than the image, so several map pixels fall in
  // each image pixel.
  MapInfo mi4 = mi->scale(0.25, 0.25);
  double x, y;
  mi4.coordinate(*igc->ground_coordinate(ImageCoordinate(lmask, smask)), x, y);
  const int n = 24;
  int lstart = static_cast<int>(y) - n / 2,
      sstart = static_cast<int>(x) - n / 2;
  for(int grid_spacing : {1, 5}) {
    IgcMapProjected mp(mi4, igc_mask, grid_spacing, 1, true, -1, -1, -999.0);
    IgcMapProjectedMultiBand mp_mb(mi4, igc_mb, grid_spacing, 1, true, -1, -1,
                                   -999.0);
    blitz::Array<double, 2> d = mp.read_double(lstart, sstart, n, n);
    blitz::Array<double, 3> d_mb = mp_mb.read_double(lstart, sstart, n, n);
    // Both bands are the same image, so the multiband version agrees.
    BOOST_CHECK_MATRIX_CLOSE(d_mb(0, blitz::Range::all(), blitz::Range::all()),
                             d);
    BOOST_CHECK_MATRIX_CLOSE(d_mb(1, blitz::Range::all(), blitz::Range::all()),
                             d);
    int nfill = 0, ndata = 0;
    for(int i = 0; i < n; ++i)
      for(int j = 0; j < n; ++j) {
        ImageCoordinate ic = igc->image_coordinate(
            *mi4.ground_coordinate(sstart + j, lstart + i, *dem));
        // Stay a little away from the edges, where the grid's
        // interpolated image coordinate could be on the other side.
        if(ic.line > lmask - 0.9 && ic.line < lmask + 0.9 &&
           ic.sample > smask - 0.9 && ic.sample < smask + 0.9) {
          BOOST_CHECK_CLOSE(d(i, j), -999.0, 1e-8);
          ++nfill;
        }
        if(fabs(ic.line - lmask) > 1.1 || fabs(ic.sample - smask) > 1.1) {
          BOOST_CHECK(d(i, j) != -999.0);
          ++ndata;
        }
      }
    BOOST_CHECK(nfill > 10);
    BOOST_CHECK(ndata > 100);
  }
}

BOOST_AUTO_TEST_SUITE_END()
