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
#include "raster_image_multi_band_variable.h"
#ifdef HAVE_VICAR_RTL
#include "vicar_raster_image.h"
#endif

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(igc_map_projected, GlobalFixture)
BOOST_AUTO_TEST_CASE(full_res)
{
  boost::shared_ptr<Dem> 
    dem(new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  boost::shared_ptr<RasterImage> 
    img(new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  boost::shared_ptr<RasterImageMultiBandVariable>
    img_mb(new RasterImageMultiBandVariable());
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  boost::shared_ptr<ImageGroundConnection>
    igc(new RpcImageGroundConnection(img->rpc(), dem, img));
  boost::shared_ptr<ImageGroundConnection>
    igc_mb(new RpcImageGroundConnection(img->rpc(), dem, img_mb));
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
  boost::shared_ptr<Dem> 
    dem(new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  boost::shared_ptr<RasterImage> 
    img(new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  boost::shared_ptr<RasterImageMultiBandVariable>
    img_mb(new RasterImageMultiBandVariable());
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  boost::shared_ptr<ImageGroundConnection>
    igc(new RpcImageGroundConnection(img->rpc(), dem, img));
  boost::shared_ptr<ImageGroundConnection>
    igc_mb(new RpcImageGroundConnection(img->rpc(), dem, img_mb));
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
  boost::shared_ptr<Dem> 
    dem(new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  boost::shared_ptr<RasterImage> 
    img(new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  boost::shared_ptr<RasterImageMultiBandVariable>
    img_mb(new RasterImageMultiBandVariable());
  img_mb->add_raster_image(img);
  img_mb->add_raster_image(img);
  boost::shared_ptr<ImageGroundConnection>
    igc(new RpcImageGroundConnection(img->rpc(), dem, img));
  boost::shared_ptr<ImageGroundConnection>
    igc_mb(new RpcImageGroundConnection(img->rpc(), dem, img_mb));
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

// Synthetic data tests (backported from develop_2_0): a frame camera looking
// down from a KeplerOrbit at a flat surface.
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
    boost::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
    cam.reset(new SimpleCamera(0, 0, 0, 123.8e-3, 18e-6, 18e-6, nimg, nimg));
    dem.reset(new SimpleDem(0));
    img.reset(new MemoryRasterImage(nimg, nimg));
    for(int i = 0; i < nimg; ++i)
      for(int j = 0; j < nimg; ++j)
        img->write(i, j, img_value(i, j));
    igc.reset(new OrbitDataImageGroundConnection(od, cam, dem, img));
    // Map about 20 percent bigger than the image footprint, at the image
    // resolution (so no averaging)
    Geodetic c(
        *igc->ground_coordinate(ImageCoordinate(nimg / 2.0, nimg / 2.0)));
    double res = igc->resolution_meter(ImageCoordinate(nimg / 2.0, nimg / 2.0));
    // Roughly 111 km per degree
    double deg = res / 111e3;
    nmap = 120;
    boost::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
    mi.reset(new MapInfo(conv, c.longitude() - nmap / 2 * deg,
                         c.latitude() + nmap / 2 * deg,
                         c.longitude() + nmap / 2 * deg,
                         c.latitude() - nmap / 2 * deg, nmap, nmap));
  }
  // IGC like igc, but with a multiband image rather than a single band one
  boost::shared_ptr<ImageGroundConnection>
  multi_band_igc(const boost::shared_ptr<RasterImageMultiBand>& mb) const
  {
    boost::shared_ptr<ImageGroundConnection> res(
        new ImageGroundConnectionCopy(igc));
    res->image(boost::shared_ptr<RasterImage>());
    res->image_multi_band(mb);
    return res;
  }
  // Expected value for map pixel, or fill value if outside the data
  double expected(int ml, int ms, double fill, bool& interior) const
  {
    boost::shared_ptr<GroundCoordinate> gc =
        mi->ground_coordinate(ms, ml, *dem);
    ImageCoordinate ic = igc->image_coordinate(*gc);
    interior = (ic.line > 3 && ic.line < nimg - 4 && ic.sample > 3 &&
                ic.sample < nimg - 4);
    if(ic.line < 0 || ic.line > nimg - 1 || ic.sample < 0 ||
       ic.sample > nimg - 1)
      return fill;
    return img_value(ic.line, ic.sample);
  }
  boost::shared_ptr<SimpleCamera> cam;
  boost::shared_ptr<Dem> dem;
  boost::shared_ptr<MemoryRasterImage> img;
  boost::shared_ptr<OrbitDataImageGroundConnection> igc;
  boost::shared_ptr<MapInfo> mi;
  int nmap;
};

BOOST_FIXTURE_TEST_SUITE(igc_map_projected_synthetic,
                         IgcMapProjectedSyntheticFixture)


BOOST_AUTO_TEST_CASE(image_mask)
{
  // A map pixel whose image coordinate is in the square up to one pixel
  // above and left of a masked pixel interpolates with that pixel, so it
  // should be fill. The grid interpolation used to check only the pixel
  // the image coordinate truncates to (backport of the develop_2_0 fix).
  const int lmask = 50, smask = 50;
  boost::shared_ptr<MemoryRasterImage> mimg(
      new MemoryRasterImage(nimg, nimg, 1));
  mimg->write(lmask, smask, 0);
  boost::shared_ptr<ImageGroundConnection> igc_mask(
      new ImageGroundConnectionCopy(igc));
  igc_mask->image_mask(boost::make_shared<ImageMaskImage>(mimg));
  boost::shared_ptr<RasterImageMultiBandVariable> mb(
      new RasterImageMultiBandVariable());
  mb->add_raster_image(img);
  mb->add_raster_image(img);
  boost::shared_ptr<ImageGroundConnection> igc_mb = multi_band_igc(mb);
  igc_mb->image_mask(boost::make_shared<ImageMaskImage>(mimg));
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
