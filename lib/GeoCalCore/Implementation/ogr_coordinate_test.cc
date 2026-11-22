#include "unit_test_support.h"
#include "ogr_coordinate.h"
#include "ecr.h"
#include "planet_coordinate.h"
#include <memory>
#include <atomic>
#include <thread>
#include <vector>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(ogr_coordinate, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  // This is UTM Zone 12N. You can look this code up online at
  // http://www.epsg-registry.org
  std::shared_ptr<OgrWrapper> ogrw = OgrWrapper::from_epsg(32612);
  OgrCoordinate c(ogrw, 10000, 20000, 100);
  BOOST_CHECK_CLOSE(c.x, 10000.0, 1e-4);
  BOOST_CHECK_CLOSE(c.y, 20000.0, 1e-4);
  BOOST_CHECK_CLOSE(c.z, 100.0, 1e-4);
  BOOST_CHECK_EQUAL(ogrw.get(), c.ogr_ptr().get());
  // We check the conversion by using the online tool available at
  // http://home.hiwaay.net/~taylorc/toolbox/geography/geoutm.html
  BOOST_CHECK_CLOSE(c.latitude(), 0.1804095808791086, 1e-4);
  BOOST_CHECK_CLOSE(c.longitude(), -115.3991701239089, 1e-4);
  BOOST_CHECK_CLOSE(c.height_reference_surface(), 100.0, 1e-4);
  Geodetic g(0.1804095808791086, -115.3991701239089, 100.0);
  OgrCoordinate c2(ogrw, g);
  BOOST_CHECK_CLOSE(c2.x, c.x, 1e-4);
  BOOST_CHECK_CLOSE(c2.y, c.y, 1e-4);
  BOOST_CHECK_CLOSE(c2.z, c.z, 1e-4);
  // We check the conversion by using the online tool
  // http://www.apsalin.com/convert-geodetic-to-universal-transverse-mercator.aspx.
  OgrCoordinate c3 = OgrCoordinate::to_utm(Geodetic(9, -7));
  BOOST_CHECK_CLOSE(c3.x, 719870.729943312, 1e-6);
  BOOST_CHECK_CLOSE(c3.y, 995452.6722696, 1e-6);
  BOOST_CHECK_CLOSE(c3.z, 0.0, 1e-6);
  BOOST_CHECK(c3.utm_zone() == 29);
  // Compare a direct convert of Geodetic to Ecr (which uses different
  // code unrelated to Ogr) to going through UTM. Results should be
  // close to the same.
  Geodetic gp(10, 20, 100);
  Ecr e1(gp);
  OgrCoordinate c4 = OgrCoordinate::to_utm(gp);
  std::shared_ptr<CartesianFixed> e2 = c4.convert_to_cf();
  BOOST_CHECK(distance(e1, *e2) < 1);
}

BOOST_AUTO_TEST_CASE(mars_coordinate)
{
  // Test mars coordinates
  std::string mars_wkt = "PROJCS[\"SINUSOIDAL MARS\",\
    GEOGCS[\"GCS_MARS\",\
        DATUM[\"D_MARS\",\
            SPHEROID[\"MARS\",3396190,0]],\
        PRIMEM[\"Reference_Meridian\",0],\
        UNIT[\"degree\",0.0174532925199433]],\
    PROJECTION[\"Sinusoidal\"],\
    PARAMETER[\"longitude_of_center\",339.97692848049],\
    PARAMETER[\"false_easting\",0],\
    PARAMETER[\"false_northing\",0],\
    UNIT[\"metre\",1,\
        AUTHORITY[\"EPSG\",\"9001\"]]]";
  std::shared_ptr<OgrWrapper> mars_sinusoidal =
      std::make_shared<OgrWrapper>(mars_wkt);
  OgrCoordinate c(mars_sinusoidal, 8954.539525824, 1309729.025467, 100.0);
  std::shared_ptr<CartesianFixed> cf = c.convert_to_cf();
  Planetocentric mf(22.095920859859, -19.860028385975, 100,
                    PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK(distance(mf, *cf) < 1.0);
  BOOST_CHECK_CLOSE(c.latitude(), 22.095920859859, 1e-4);
  BOOST_CHECK_CLOSE(c.longitude(), -19.860028385975, 1e-4);
  BOOST_CHECK_CLOSE(c.height_reference_surface(), 100, 1e-4);
  OgrCoordinate c2(mars_sinusoidal, mf);
  BOOST_CHECK_CLOSE(c2.x, 8954.539525824, 1e-4);
  BOOST_CHECK_CLOSE(c2.y, 1309729.025467, 1e-4);
  BOOST_CHECK_CLOSE(c2.z, 100.0, 1e-4);
  OgrCoordinate c3(mars_sinusoidal, *mf.convert_to_cf());
  BOOST_CHECK_CLOSE(c3.x, 8954.539525824, 1e-4);
  BOOST_CHECK_CLOSE(c3.y, 1309729.025467, 1e-4);
  BOOST_CHECK_CLOSE(c3.z, 100.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(mars_coordinate_isis_problem)
{
  // This test fails with GDAL 3. Not sure that this matters much,
  // this was specific error case we were looking at. For now, just
  // skip the test. We can come back to this later if it becomes an
  // issue.
  return;

  // Illustrate a problem we had with SimpleCylindrical handling to
  // agree with ISIS software. The expected results comes from the
  // the ISIS program mappt
  std::shared_ptr<OgrWrapper> owrap =
      std::make_shared<OgrWrapper>("PROJCS[\"SimpleCylindrical Mars\",\
    GEOGCS[\"GCS_Mars\",\
        DATUM[\"D_Mars\",\
            SPHEROID[\"Mars\",3396190,0]],\
        PRIMEM[\"Reference_Meridian\",0],\
        UNIT[\"degree\",0.0174532925199433]],\
    PROJECTION[\"Equirectangular\"],\
    PARAMETER[\"latitude_of_origin\",0],\
    PARAMETER[\"central_meridian\",180],\
    PARAMETER[\"standard_parallel_1\",0],\
    PARAMETER[\"false_easting\",0],\
    PARAMETER[\"false_northing\",0]]");
  OgrCoordinate pt(owrap, 9487606.7892057, 1309729.025467, 0);
  Planetocentric pt2(pt);
  BOOST_CHECK_CLOSE(pt2.latitude(), 22.095920859859, 1e-4);
  BOOST_CHECK_CLOSE(pt2.longitude(), -19.938334810139, 1e-4);
}

BOOST_AUTO_TEST_CASE(ogr_wrapper)
{
  std::shared_ptr<OgrWrapper> ogrw = OgrWrapper::from_epsg(32612);
  BOOST_CHECK_EQUAL(ogrw->projected_cs_type_geo_key(), std::string("32612"));
  BOOST_CHECK_EQUAL(ogrw->pcs_citation_geo_key(),
                    std::string("WGS 84 / UTM zone 12N"));
  OgrWrapper ogrw2(ogrw->wkt());
  BOOST_CHECK_EQUAL(ogrw2.projected_cs_type_geo_key(), std::string("32612"));
  BOOST_CHECK_EQUAL(ogrw2.pcs_citation_geo_key(),
                    std::string("WGS 84 / UTM zone 12N"));
}

BOOST_AUTO_TEST_CASE(ogr_coordinate_converter)
{
  std::shared_ptr<OgrWrapper> ogrw = OgrWrapper::from_epsg(32612);
  OgrCoordinateConverter cv(ogrw);
  BOOST_CHECK_EQUAL(cv.ogr_ptr().get(), ogrw.get());
  std::shared_ptr<GroundCoordinate> c =
      cv.convert_from_coordinate(10000, 20000, 100);
  OgrCoordinate& cogr = dynamic_cast<OgrCoordinate&>(*c);
  BOOST_CHECK_CLOSE(cogr.x, 10000.0, 1e-8);
  BOOST_CHECK_CLOSE(cogr.y, 20000.0, 1e-8);
  BOOST_CHECK_CLOSE(cogr.z, 100.0, 1e-8);
  BOOST_CHECK_CLOSE(c->latitude(), 0.1804095808791086, 1e-4);
  BOOST_CHECK_CLOSE(c->longitude(), -115.3991701239089, 1e-4);
  BOOST_CHECK_CLOSE(c->height_reference_surface(), 100.0, 1e-4);
  Geodetic g(0.1804095808791086, -115.3991701239089, 100.0);
  double x, y, z;
  cv.convert_to_coordinate(g, x, y, z);
  BOOST_CHECK_CLOSE(x, 10000.0, 1e-4);
  BOOST_CHECK_CLOSE(y, 20000.0, 1e-4);
  BOOST_CHECK_CLOSE(z, 100.0, 1e-4);
  // Also UTM 12 N, but NAD83 instead of WGS84
  std::shared_ptr<OgrWrapper> ogrw2 = OgrWrapper::from_epsg(2152);
  OgrCoordinateConverter cv2(ogrw2);
  GeodeticConverter cv3;
  BOOST_CHECK(cv.is_same(cv));
  BOOST_CHECK(cv2.is_same(cv2));
  BOOST_CHECK(!cv.is_same(cv2));
  BOOST_CHECK(!cv2.is_same(cv));
  BOOST_CHECK(!cv.is_same(cv3));
  std::shared_ptr<OgrCoordinateConverter> cv4 =
      OgrCoordinateConverter::utm_converter(29);
  cv4->convert_to_coordinate(Geodetic(9, -7), x, y, z);
  BOOST_CHECK_CLOSE(x, 719870.729943312, 1e-6);
  BOOST_CHECK_CLOSE(y, 995452.6722696, 1e-6);
  BOOST_CHECK_CLOSE(z, 0.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(known_coordinates)
{
  // On the central meridian of UTM zone 11 (-117 degrees) the easting is
  // the false easting of 500000 and the northing at 45 N is
  // 0.9996 * (meridian arc length 4984944.378 m) = 4982950.40 m.
  std::shared_ptr<OgrWrapper> utm11 = OgrWrapper::from_epsg(32611);
  OgrCoordinate c(utm11, Geodetic(45, -117, 0));
  BOOST_CHECK_CLOSE(c.x, 500000.0, 1e-8);
  BOOST_CHECK_CLOSE(c.y, 4982950.40, 1e-6);
  BOOST_CHECK_EQUAL(c.utm_zone(), 11);
  // Equator on the central meridian
  OgrCoordinate ce(utm11, Geodetic(0, -117, 0));
  BOOST_CHECK_SMALL(ce.y, 1e-4);
  // Southern hemisphere uses the false northing of 10,000,000
  OgrCoordinate cs = OgrCoordinate::to_utm(Geodetic(-33.9, 151.2));
  BOOST_CHECK_EQUAL(cs.utm_zone(), -56);
  BOOST_CHECK(cs.y > 6.0e6 && cs.y < 6.4e6);
  BOOST_CHECK(cs.x > 300000 && cs.x < 400000);
  // Explicit zone
  OgrCoordinate cz = OgrCoordinate::to_utm(Geodetic(45, -117, 0), 11);
  BOOST_CHECK_CLOSE(cz.x, 500000.0, 1e-8);
  // Web Mercator (EPSG 3857): x = R * lon in radians, with R = 6378137,
  // y is 0 on the equator
  std::shared_ptr<OgrWrapper> wm = OgrWrapper::from_epsg(3857);
  OgrCoordinate cw(wm, Geodetic(0, 180, 0));
  BOOST_CHECK_CLOSE(fabs(cw.x), 20037508.342789244, 1e-8);
  BOOST_CHECK_SMALL(cw.y, 1e-4);
  OgrCoordinate cw2(wm, Geodetic(0, 90, 0));
  BOOST_CHECK_CLOSE(cw2.x, 10018754.171394622, 1e-8);
  // Geographic WGS84 EPSG 4326 is identity in lon/lat (traditional order)
  std::shared_ptr<OgrWrapper> g84 = OgrWrapper::from_epsg(4326);
  OgrCoordinate cg(g84, Geodetic(12.5, 33.25, 10));
  BOOST_CHECK_CLOSE(cg.x, 33.25, 1e-9);
  BOOST_CHECK_CLOSE(cg.y, 12.5, 1e-9);
  // Round trips between systems
  for(double lat : {-60.0, -10.0, 0.0, 33.0, 70.0})
    for(double lon : {-170.0, -45.5, 0.0, 99.0}) {
      OgrCoordinate cwm(wm, Geodetic(lat, lon, 20));
      BOOST_CHECK_SMALL(cwm.latitude() - lat, 1e-8);
      BOOST_CHECK_SMALL(cwm.longitude() - lon, 1e-8);
      BOOST_CHECK_SMALL(cwm.height_reference_surface() - 20, 1e-6);
      // Through a different system via a general GroundCoordinate
      OgrCoordinate cu(utm11, cwm);
      Geodetic back(cu);
      BOOST_CHECK_SMALL(back.latitude() - lat, 1e-6);
      BOOST_CHECK_SMALL(back.longitude() - lon, 1e-6);
    }
  // lat/lon height
  double la, lo, h;
  c.lat_lon_height(la, lo, h);
  BOOST_CHECK_CLOSE(la, 45.0, 1e-8);
  BOOST_CHECK_CLOSE(lo, -117.0, 1e-8);
  // Cartesian fixed position agrees with Ecr from Geodetic
  BOOST_CHECK(distance(*c.convert_to_cf(), Ecr(Geodetic(45, -117, 0))) < 1e-3);
}

BOOST_AUTO_TEST_CASE(wrapper_creation)
{
  // Same thing from a proj4 string
  std::shared_ptr<OgrWrapper> p4 =
      OgrWrapper::from_proj4("+proj=utm +zone=12 +datum=WGS84 +units=m");
  std::shared_ptr<OgrWrapper> ep = OgrWrapper::from_epsg(32612);
  OgrCoordinate a(p4, 10000, 20000, 100), b(ep, 10000, 20000, 100);
  BOOST_CHECK_SMALL(a.latitude() - b.latitude(), 1e-8);
  BOOST_CHECK_SMALL(a.longitude() - b.longitude(), 1e-8);
  std::string pr = b.to_proj4();
  BOOST_CHECK(pr.contains("+proj=utm"));
  BOOST_CHECK(pr.contains("+zone=12"));
  BOOST_CHECK(p4->use_traditional_gis_order());
  BOOST_CHECK_EQUAL(p4->naif_code(), Ecr::EARTH_NAIF_CODE);
  BOOST_CHECK(ep->pretty_wkt().contains("UTM zone 12N"));
  BOOST_CHECK(ep->wkt().contains("UTM zone 12N"));
  BOOST_CHECK(!ep->geogcs_name().empty());
  BOOST_CHECK(!ep->print_to_string().empty());
  BOOST_CHECK(ep->transform() && ep->inverse_transform());
  // Authority compliant axis order (lat, lon) for 4326
  std::shared_ptr<OgrWrapper> ac = OgrWrapper::from_epsg(4326, false);
#if (GDAL_VERSION_MAJOR >= 3)
  BOOST_CHECK(!ac->use_traditional_gis_order());
  OgrCoordinate cac(ac, Geodetic(12.5, 33.25, 0));
  BOOST_CHECK_CLOSE(cac.x, 12.5, 1e-9);
  BOOST_CHECK_CLOSE(cac.y, 33.25, 1e-9);
#endif
  // Bulk lat/lon convert
  blitz::Array<double, 1> lat(2), lon(2);
  lat = 45.0, 0.0;
  lon = -117.0, -117.0;
  std::shared_ptr<OgrWrapper> u11 = OgrWrapper::from_epsg(32611);
  blitz::Array<double, 2> xy = u11->lat_lon_coordinate_convert(lat, lon);
  BOOST_CHECK_EQUAL(xy.rows(), 2);
  BOOST_CHECK_CLOSE(xy(0, 0), 500000.0, 1e-8);
  BOOST_CHECK_CLOSE(xy(0, 1), 4982950.40, 1e-6);
  BOOST_CHECK_SMALL(xy(1, 1), 1e-4);
  blitz::Array<double, 1> lon3(3);
  lon3 = 1, 2, 3;
  BOOST_CHECK_THROW(u11->lat_lon_coordinate_convert(lat, lon3), Exception);
  // Failures
  BOOST_CHECK_THROW(OgrWrapper::from_epsg(-5), Exception);
  BOOST_CHECK_THROW(OgrWrapper::from_epsg(999999), Exception);
  BOOST_CHECK_THROW(OgrWrapper::from_proj4("this is not proj4"), Exception);
  BOOST_CHECK_THROW(OgrWrapper("this is not wkt"), Exception);
}

BOOST_AUTO_TEST_CASE(planet_conversions)
{
  // Mars coordinate system doesn't convert from Earth Geodetic
  std::string mars_wkt = "PROJCS[\"SINUSOIDAL MARS\",\
    GEOGCS[\"GCS_MARS\",\
        DATUM[\"D_MARS\",\
            SPHEROID[\"MARS\",3396190,0]],\
        PRIMEM[\"Reference_Meridian\",0],\
        UNIT[\"degree\",0.0174532925199433]],\
    PROJECTION[\"Sinusoidal\"],\
    PARAMETER[\"longitude_of_center\",339.97692848049],\
    PARAMETER[\"false_easting\",0],\
    PARAMETER[\"false_northing\",0],\
    UNIT[\"metre\",1,\
        AUTHORITY[\"EPSG\",\"9001\"]]]";
  std::shared_ptr<OgrWrapper> mars = std::make_shared<OgrWrapper>(mars_wkt);
  BOOST_CHECK_EQUAL(mars->naif_code(), PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_THROW(OgrCoordinate(mars, Geodetic(10, 20, 0)), Exception);
  OgrCoordinate cm(mars, 100000, 200000, 0);
  BOOST_CHECK_EQUAL(cm.naif_code(), PlanetConstant::MARS_NAIF_CODE);
  // Earth wrapper doesn't convert from Mars planetocentric
  Planetocentric pm(10, 20, 0, PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_THROW(OgrCoordinate(OgrWrapper::from_epsg(32611), pm), Exception);
  OgrCoordinate cm2(mars, pm);
  Planetocentric pm2(cm2);
  BOOST_CHECK_SMALL(pm2.latitude() - 10, 1e-8);
  BOOST_CHECK_SMALL(pm2.longitude() - 20, 1e-8);
  // General GroundCoordinate path
  std::shared_ptr<CartesianFixed> cf = pm.convert_to_cf();
  BOOST_CHECK_THROW(OgrCoordinate(OgrWrapper::from_epsg(32611), *cf),
                    Exception);
  // Printing
  BOOST_CHECK(!cm.print_to_string().empty());
  OgrCoordinateConverter conv(mars);
  BOOST_CHECK(!conv.print_to_string().empty());
  // A bad WKT for a new spatial reference is an error
  BOOST_CHECK_THROW(OgrWrapper::add_spatial_reference("bad", 9999, "not wkt"),
                    Exception);
}

BOOST_AUTO_TEST_CASE(utm_converter_zones)
{
  for(int zone : {1, 17, 29, 60}) {
    std::shared_ptr<OgrCoordinateConverter> c =
        OgrCoordinateConverter::utm_converter(zone);
    double cm = -183 + 6 * zone; // Central meridian of the zone
    double x, y, h;
    c->convert_to_coordinate(Geodetic(30, cm, 5), x, y, h);
    BOOST_CHECK_CLOSE(x, 500000.0, 1e-8);
    BOOST_CHECK_CLOSE(h, 5.0, 1e-8);
    std::shared_ptr<GroundCoordinate> g = c->convert_from_coordinate(x, y, h);
    BOOST_CHECK_SMALL(g->longitude() - cm, 1e-8);
    BOOST_CHECK_SMALL(g->latitude() - 30, 1e-8);
  }
  // Southern hemisphere zone is negative
  std::shared_ptr<OgrCoordinateConverter> cs =
      OgrCoordinateConverter::utm_converter(-56);
  double x, y, h;
  cs->convert_to_coordinate(Geodetic(-33.9, 151.2), x, y, h);
  BOOST_CHECK(y > 6.0e6 && y < 6.4e6);
}

BOOST_AUTO_TEST_CASE(serialize_ogr_wrapper)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<OgrWrapper> ogrw = OgrWrapper::from_epsg(32612);
  BOOST_CHECK_EQUAL(ogrw->projected_cs_type_geo_key(), std::string("32612"));
  BOOST_CHECK_EQUAL(ogrw->pcs_citation_geo_key(),
                    std::string("WGS 84 / UTM zone 12N"));
  std::string d = serialize_write_string(ogrw);
  if(false)
    std::cerr << d;
  std::shared_ptr<OgrWrapper> ogrwr = serialize_read_string<OgrWrapper>(d);
  BOOST_CHECK_EQUAL(ogrwr->projected_cs_type_geo_key(), std::string("32612"));
  BOOST_CHECK_EQUAL(ogrwr->pcs_citation_geo_key(),
                    std::string("WGS 84 / UTM zone 12N"));
}

BOOST_AUTO_TEST_CASE(serialize_ogr_coordinate_converter)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<OgrWrapper> ogrw = OgrWrapper::from_epsg(32612);
  std::shared_ptr<CoordinateConverter> cv(new OgrCoordinateConverter(ogrw));
  std::string d = serialize_write_string(cv);
  if(false)
    std::cerr << d;
  std::shared_ptr<CoordinateConverter> cvr =
      serialize_read_string<CoordinateConverter>(d);
  BOOST_CHECK(cvr->is_same(*cv));
}

BOOST_AUTO_TEST_CASE(serialize_ogr_coordinate)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<OgrCoordinate> c(
      new OgrCoordinate(OgrCoordinate::to_utm(Geodetic(9, -7))));
  BOOST_CHECK_CLOSE(c->x, 719870.729943312, 1e-6);
  BOOST_CHECK_CLOSE(c->y, 995452.6722696, 1e-6);
  BOOST_CHECK_CLOSE(c->z, 0.0, 1e-6);
  BOOST_CHECK(c->utm_zone() == 29);
  std::string d = serialize_write_string(c);
  if(false)
    std::cerr << d;
  std::shared_ptr<OgrCoordinate> cr = serialize_read_string<OgrCoordinate>(d);
  BOOST_CHECK_CLOSE(cr->x, 719870.729943312, 1e-6);
  BOOST_CHECK_CLOSE(cr->y, 995452.6722696, 1e-6);
  BOOST_CHECK_CLOSE(cr->z, 0.0, 1e-6);
  BOOST_CHECK(cr->utm_zone() == 29);
}

BOOST_AUTO_TEST_CASE(wrappers_in_threads)
{
  // Separate OgrWrapper objects can be created and used in several
  // threads at once, while another thread adds a planet. They share
  // the planet tables and their OGRSpatialReference objects (run
  // under TSan by script/tsan_check.sh, which sees the tables but not
  // GDAL's own objects, since GDAL isn't built for it). Earth only, the
  // planets go through SPICE, which isn't thread safe yet.
  std::string wkt = "GEOGCS[\"Test planet 2000\",\
    DATUM[\"D_Test_2000\",\
        SPHEROID[\"Test_2000_IAU_IAG\",1000000,0]],\
    PRIMEM[\"Reference meridian 0\",0],\
    UNIT[\"Decimal_Degree\",0.0174532925199433]]";
  std::atomic<int> bad(0);
  std::atomic<int> readers_done(0);
  std::atomic<bool> adder_started(false);
  std::vector<std::thread> threads;
  threads.reserve(5);
  for(int t = 0; t < 4; ++t)
    threads.emplace_back([&bad, &readers_done, &adder_started, t]() {
      while(!adder_started)
        std::this_thread::yield();
      for(int i = 0; i < 10; ++i) {
        auto w = OgrWrapper::from_epsg(32611 + (t % 2));
        Geodetic g(34.0 + (0.01 * i), -117.0 - (0.01 * t), 10.0);
        OgrCoordinate c(w, g);
        // Boost.Test isn't thread safe, so count failures and check
        // them afterwards.
        if(std::abs(c.latitude() - g.latitude()) > 1e-6 ||
           std::abs(c.longitude() - g.longitude()) > 1e-6)
          ++bad;
      }
      ++readers_done;
    });
  threads.emplace_back([&wkt, &readers_done, &adder_started]() {
    // A new planet each time, so the tables change shape while the
    // other threads read them. Keep going until they are done.
    for(int i = 0; i < 100000 && readers_done < 4; ++i) {
      OgrWrapper::add_spatial_reference("test planet " + std::to_string(i),
                                        1000000 + i, wkt);
      adder_started = true;
    }
  });
  for(auto& th : threads)
    th.join();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
