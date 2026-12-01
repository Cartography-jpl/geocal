#include "unit_test_support.h"
#include <atomic>
#include <thread>
#include <vector>
#include "dem_map_info.h"
#include "gdal_dem.h"
#include "srtm_dem.h"
#include "ecr.h"
#include "planet_coordinate.h"
#include <filesystem>
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(dem_map_info, GlobalFixture)

class DemMapInfoTest : public DemMapInfo {
public:
  DemMapInfoTest()
    : DemMapInfo(
          std::shared_ptr<Datum>(new SimpleDatum(10)),
          MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                  50, 60, 50 + 100, 60 + 25, 100, 25))
  {
  }
  void print(std::ostream& Os) const override { Os << "DemMapInfoTest\n"; }
  double elevation(int Y_index, int X_index) const override
  {
    return 2 * Y_index + X_index;
  }
};

// Same as DemMapInfoTest, but with the option of outside the Dem being an
// error.
class DemMapInfoPlane : public DemMapInfo {
public:
  explicit DemMapInfoPlane(bool Outside_is_error)
    : DemMapInfo(
          std::shared_ptr<Datum>(new SimpleDatum(10)),
          MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                  50, 60, 50 + 100, 60 + 25, 100, 25),
          Outside_is_error)
  {
  }
  void print(std::ostream& Os) const override { Os << "DemMapInfoPlane\n"; }
  double elevation(int Y_index, int X_index) const override
  {
    return 2 * Y_index + X_index;
  }
};

// A datum whose undulation is the longitude, so x and y can't be confused
class DatumLongitude : public Datum {
public:
  double undulation(const GroundCoordinate& Gc) const override
  {
    return Gc.longitude();
  }
  double undulation(const Geodetic& Gc) const override
  {
    return Gc.longitude();
  }
  void print(std::ostream& Os) const override { Os << "DatumLongitude\n"; }
};

// A DEM of constant height, below the ellipsoid
class DemMapInfoConstant : public DemMapInfo {
public:
  explicit DemMapInfoConstant(const std::shared_ptr<Datum>& D, double H)
    : DemMapInfo(D, MapInfo(std::shared_ptr<CoordinateConverter>(
                                new GeodeticConverter),
                            50, 60, 50 + 100, 60 + 25, 100, 25)),
      h(H)
  {
  }
  void print(std::ostream& Os) const override { Os << "DemMapInfoConstant\n"; }
  double elevation(int /*Y_index*/, int /*X_index*/) const override
  {
    return h;
  }
  double h;
};

BOOST_AUTO_TEST_CASE(height_range_datum_and_negative)
{
  // The datum is taken at the right pixel (finding 57: line and sample
  // were swapped), and a range below the ellipsoid has its maximum there
  // (finding 62: the maximum started at the smallest positive double).
  DemMapInfoConstant d(std::make_shared<DatumLongitude>(), -50);
  double min_h, max_h;
  // Longitude 60.2 to 69.8 is x index 9.7 to 19.3, so x 9 to 20; pixel
  // centres are at longitude 50.5 + x
  d.height_range(Geodetic(80.0, 60.2, 0), Geodetic(65.0, 69.8, 0), min_h, max_h,
                 0);
  BOOST_CHECK_CLOSE(min_h, -50 + 50.5 + 9, 1e-8);
  BOOST_CHECK_CLOSE(max_h, -50 + 50.5 + 20, 1e-8);
  DemMapInfoConstant d2(std::make_shared<SimpleDatum>(0), -50);
  d2.height_range(Geodetic(80.0, 60.2, 0), Geodetic(65.0, 69.8, 0), min_h,
                  max_h, 0);
  BOOST_CHECK_CLOSE(min_h, -50, 1e-8);
  BOOST_CHECK_CLOSE(max_h, -50, 1e-8);
}

BOOST_AUTO_TEST_CASE(dem_map_info_test)
{
  DemMapInfoTest d;
  BOOST_CHECK(fabs(d.height_reference_surface(Geodetic(30, 40, 0)) - 0.0) <
              1e-6);
  double height1 = 100;
  Geodetic g1(81.5, 56.5, height1);
  double height_expect = 2 * 21 + 6;
  BOOST_CHECK_CLOSE(d.height_datum(g1), height_expect, 1e-4);
  BOOST_CHECK_CLOSE(d.height_reference_surface(g1), height_expect + 10, 1e-4);
  BOOST_CHECK_CLOSE(d.distance_to_surface(g1), height1 - (height_expect + 10),
                    1e-4);
  Geodetic g1_expect(g1.latitude(), g1.longitude(), height_expect + 10);
  BOOST_CHECK(distance(*d.surface_point(g1), g1_expect) < 1e-4);
  double min_h, max_h;
  double pad = 5;
  d.height_range(Geodetic(60.6, 50.6, 0), Geodetic(80.9, 55.9, 0), min_h, max_h,
                 pad);
  double min_h_expect = 0 + 10 - pad;
  double max_h_expect = height_expect + 10 + pad;
  BOOST_CHECK_CLOSE(min_h, min_h_expect, 1e-4);
  BOOST_CHECK_CLOSE(max_h, max_h_expect, 1e-4);
}

BOOST_AUTO_TEST_CASE(slope_aspect)
{
  // We calculated these values using the python library richdem to
  // compare. Note there are slight differences, richdem uses float32
  // while we use double, we also convert everything to meters (with
  // slight round off) and richdem leaves in the native length (feet
  // in this case). But we should mostly agree.
  //
  // Note I also compared to gdaldem
  // (see https://gdal.org/programs/gdaldem.html)
  // gdaldem aspect dem_foot.tif aspect.tif -alg Horn
  // gdaldem slope dem_foot.tif slope.tif -alg Horn
  // This gives the same values as richdem, and matches what we have here.
  GdalDem d(test_data_dir() + "dem_foot.tif");
  BOOST_CHECK_CLOSE(d.slope_riserun(20, 19), 0.6217460352558923, 1e-2);
  BOOST_CHECK_CLOSE(d.slope_percentage(20, 19), 0.6217460352558923 * 100, 1e-2);
  BOOST_CHECK_CLOSE(d.slope_radian(20, 19), atan(0.6217460352558923), 1e-2);
  BOOST_CHECK_CLOSE(d.slope_degree(20, 19),
                    atan(0.6217460352558923) * Constant::rad_to_deg, 1e-2);
  // Check each quadrant, to make sure we handle correctly
  BOOST_CHECK_CLOSE(d.aspect(20, 19), 30.17352, 1e-2);
  BOOST_CHECK_CLOSE(d.aspect(2, 59), 138.81407, 1e-2);
  BOOST_CHECK_CLOSE(d.aspect(3, 33), 213.36636, 1e-2);
  BOOST_CHECK_CLOSE(d.aspect(2, 87), 326.30994, 1e-2);
  double slope, aspect;
  d.slope_and_aspect(*d.map_info().ground_coordinate(19, 20), slope, aspect);
  BOOST_CHECK_CLOSE(slope, atan(0.6217460352558923) * Constant::rad_to_deg,
                    1e-2);
  BOOST_CHECK_CLOSE(aspect, 30.17352, 1e-2);

  try {
    std::string dbase = SrtmDem().directory_base();
    GdalDem d2(dbase + "/n34e119_L2.hlf");
    // Check handling of flat areas
    BOOST_CHECK_EQUAL(d2.slope_riserun(3555, 3560), 0.0);
    BOOST_CHECK_EQUAL(d2.aspect(3555, 3560), 270.0);
    // Check handling where aspect cross 0/360 line
    BOOST_CHECK(d2.aspect(2448, 826) > 350);
    BOOST_CHECK(d2.aspect(2448 + 1, 826) < 10);
    d2.slope_and_aspect(*d2.map_info().ground_coordinate(826 + 0.5, 2448 + 0.5),
                        slope, aspect);
    BOOST_CHECK_CLOSE(slope, 48.81526238991841, 1e-4);
    BOOST_CHECK_CLOSE(aspect, 358.99614600730774, 1e-4);
  } catch(const std::filesystem::filesystem_error&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
  }
}

BOOST_AUTO_TEST_CASE(gradient_plane)
{
  DemMapInfoPlane d(false);
  double rx = d.map_info().resolution_x();
  double ry = d.map_info().resolution_y();
  // Elevation is 2 * y + x, so the gradient is constant in the interior
  double dzx, dzy;
  d.gradient(10, 20, dzx, dzy);
  BOOST_CHECK_CLOSE(dzx, 1.0 / rx, 1e-6);
  BOOST_CHECK_CLOSE(dzy, 2.0 / ry, 1e-6);
  BOOST_CHECK_CLOSE(d.slope_riserun(10, 20), hypot(1.0 / rx, 2.0 / ry), 1e-6);
  // At the left edge, the missing neighbors are filled in with the center
  // value. Calculated by hand from the 3x3 window (see DemMapInfo::gradient)
  // for pixel (y=5, x=0).
  d.gradient(5, 0, dzx, dzy);
  BOOST_CHECK_CLOSE(dzx, 0.5 / rx, 1e-6);
  BOOST_CHECK_CLOSE(dzy, 1.5 / ry, 1e-6);
  // Outside the Dem, gradient is 0 unless that is an error
  d.gradient(-3, 200, dzx, dzy);
  BOOST_CHECK_EQUAL(dzx, 0.0);
  BOOST_CHECK_EQUAL(dzy, 0.0);
  // The last row and column have a gradient too (Phase 11 decision D2),
  // with the same edge handling as the first: for a plane, the same.
  double dzx0, dzy0;
  d.gradient(0, 10, dzx0, dzy0);
  d.gradient(24, 10, dzx, dzy);
  BOOST_CHECK_CLOSE(dzx, dzx0, 1e-6);
  BOOST_CHECK_CLOSE(dzy, dzy0, 1e-6);
  DemMapInfoPlane derr(true);
  BOOST_CHECK(derr.outside_dem_is_error());
  BOOST_CHECK_THROW(derr.gradient(-1, 10, dzx, dzy), Exception);
  BOOST_CHECK_THROW(derr.gradient(10, 100, dzx, dzy), Exception);
  // Nearest neighbor and bilinear slope and aspect agree with the
  // gradient for a plane.
  Geodetic g(60 + 10.0 + 0.5, 50 + 20 + 0.5, 0);
  double slope1, aspect1, slope2, aspect2;
  d.slope_and_aspect_nearest_neighbor(g, slope1, aspect1);
  d.slope_and_aspect(g, slope2, aspect2);
  BOOST_CHECK_CLOSE(slope1, d.slope_degree(10, 20), 1e-6);
  BOOST_CHECK_CLOSE(aspect1, d.aspect(10, 20), 1e-6);
  BOOST_CHECK_CLOSE(slope2, slope1, 1e-4);
  BOOST_CHECK_CLOSE(aspect2, aspect1, 1e-4);
  BOOST_CHECK(aspect1 >= 0 && aspect1 < 360);
  // Uphill is towards +x and +y (dzx, dzy > 0), so downhill is to the
  // "west, north" side: aspect between 270 and 360 for x east, y south.
  // The y axis here is increasing latitude, but gradient treats it as
  // given, so just check the quadrant from the gradient signs.
  BOOST_CHECK(aspect1 > 270 && aspect1 < 360);
}

BOOST_AUTO_TEST_CASE(outside_dem)
{
  DemMapInfoPlane d(false);
  DemMapInfoPlane derr(true);
  Geodetic out(10, 10, 100);
  // Outside the Dem is height 0 relative to the reference surface, i.e.
  // -undulation relative to the datum
  BOOST_CHECK_CLOSE(d.height_datum(static_cast<const GroundCoordinate&>(out)),
                    -10.0, 1e-8);
  BOOST_CHECK_CLOSE(d.height_datum(out), -10.0, 1e-8);
  BOOST_CHECK_SMALL(d.height_reference_surface(out), 1e-8);
  BOOST_CHECK_SMALL(
      d.height_reference_surface(static_cast<const GroundCoordinate&>(out)),
      1e-8);
  BOOST_CHECK_THROW(derr.height_datum(out), Exception);
  BOOST_CHECK_THROW(
      derr.height_datum(static_cast<const GroundCoordinate&>(out)), Exception);
  BOOST_CHECK_THROW(derr.height_reference_surface(out), Exception);
  // Inside, the Geodetic and GroundCoordinate versions agree
  Geodetic in(70.3, 100.7, 100);
  BOOST_CHECK_CLOSE(d.height_datum(in),
                    d.height_datum(static_cast<const GroundCoordinate&>(in)),
                    1e-8);
  // Bilinear interpolation of a plane is exact. y index = lat - 60 - 0.5,
  // x index = lon - 50 - 0.5
  BOOST_CHECK_CLOSE(d.height_datum(in),
                    2 * (70.3 - 60 - 0.5) + (100.7 - 50 - 0.5), 1e-6);
  // height_range, with points outside of the dem
  double minh, maxh;
  d.height_range(Geodetic(30, 20, 0), Geodetic(40, 30, 0), minh, maxh, 2.0);
  BOOST_CHECK_CLOSE(minh, -2.0, 1e-8);
  BOOST_CHECK_CLOSE(maxh, 2.0, 1e-8);
  // With outside an error, we ignore the points outside, and if there is
  // nothing left we get 0
  derr.height_range(Geodetic(30, 20, 0), Geodetic(40, 30, 0), minh, maxh, 2.0);
  BOOST_CHECK_CLOSE(minh, -2.0, 1e-8);
  BOOST_CHECK_CLOSE(maxh, 2.0, 1e-8);
  // Partly overlapping region: only Dem points count
  derr.height_range(Geodetic(55, 45, 0), Geodetic(62, 53, 0), minh, maxh, 0.0);
  BOOST_CHECK(minh >= 10.0);
  BOOST_CHECK(maxh < 10 + 2 * 3 + 4);
}

BOOST_AUTO_TEST_CASE(surface_point_in_dem_projection)
{
  // A point already in the DEM's map projection (UTM here) gets its
  // height from its own map coordinates; the result is the same as for
  // the point given as a Geodetic.
  GdalDem d(test_data_dir() + "usgs_dem/n44w069_10m.tif");
  const MapInfo& mi = d.map_info();
  for(auto [xi, yi] : {std::pair{10.3, 20.7}, std::pair{500.5, 300.25},
                       std::pair{mi.number_x_pixel() - 3.5, 2.5}}) {
    std::shared_ptr<GroundCoordinate> gp = mi.ground_coordinate(xi, yi);
    double x, y, z;
    BOOST_REQUIRE(mi.coordinate_converter().native_coordinate(*gp, x, y, z));
    std::shared_ptr<GroundCoordinate> sp = d.surface_point(*gp);
    std::shared_ptr<GroundCoordinate> sp_expect =
        d.surface_point(Geodetic(*gp));
    BOOST_CHECK_CLOSE(sp->latitude(), sp_expect->latitude(), 1e-10);
    BOOST_CHECK_CLOSE(sp->longitude(), sp_expect->longitude(), 1e-10);
    BOOST_CHECK_CLOSE(sp->height_reference_surface(),
                      sp_expect->height_reference_surface(), 1e-6);
    BOOST_CHECK_CLOSE(sp->height_reference_surface(),
                      d.height_reference_surface(*gp), 1e-6);
  }
  // Outside the DEM, the same as before: an error, or height 0.
  std::shared_ptr<GroundCoordinate> out = mi.ground_coordinate(-100.0, -100.0);
  BOOST_CHECK_SMALL(d.surface_point(*out)->height_reference_surface(), 1e-8);
  GdalDem derr(test_data_dir() + "usgs_dem/n44w069_10m.tif",
               std::make_shared<NoDatum>(), 1, true);
  out = derr.map_info().ground_coordinate(-100.0, -100.0);
  BOOST_CHECK_THROW(derr.surface_point(*out), Exception);
}

// A Mars DEM that overrides height_reference_surface, as MolaDemFile
// does (its file has radii, less an offset).
class DemMapInfoMars : public DemMapInfo {
public:
  DemMapInfoMars()
    : DemMapInfo(std::make_shared<SimpleDatum>(0),
                 MapInfo(std::make_shared<PlanetocentricConverter>(499), 50, 60,
                         50 + 100, 60 + 25, 100, 25))
  {
  }
  void print(std::ostream& Os) const override { Os << "DemMapInfoMars\n"; }
  double elevation(int Y_index, int X_index) const override
  {
    return 2 * Y_index + X_index;
  }
  double height_reference_surface(const GroundCoordinate& Gp) const override
  {
    return DemMapInfo::height_reference_surface(Gp) + 1000;
  }
};

BOOST_AUTO_TEST_CASE(surface_point_planet_override)
{
  // surface_point uses the overridden height_reference_surface (for a
  // point in the DEM's map projection, and native_coordinate true, it is
  // given that point; the same virtual call).
  DemMapInfoMars d;
  BOOST_CHECK_EQUAL(d.naif_code(), 499);
  Planetocentric p(70.3, 100.7, 5, 499);
  const double h_expect = 2 * (70.3 - 60 - 0.5) + (100.7 - 50 - 0.5) + 1000;
  BOOST_CHECK_CLOSE(d.surface_point(p)->height_reference_surface(), h_expect,
                    1e-6);
  std::shared_ptr<GroundCoordinate> gp =
      d.map_info().ground_coordinate(100.7 - 50 - 0.5, 70.3 - 60 - 0.5);
  BOOST_CHECK_CLOSE(d.surface_point(*gp)->height_reference_surface(), h_expect,
                    1e-6);
}

BOOST_AUTO_TEST_CASE(dem_intersect)
{
  DemMapInfoPlane d(true);
  Geodetic start(70.3, 100.7, 5000);
  Ecr pos(start);
  // Look straight down: towards the center of the Earth is close enough to
  // nadir that we land on the Dem.
  CartesianFixedLookVector lv(-pos.position[0], -pos.position[1],
                              -pos.position[2]);
  std::shared_ptr<CartesianFixed> res = d.intersect(pos, lv, 1.0, 5000);
  BOOST_CHECK(fabs(d.distance_to_surface(*res)) < 1e-2);
  BOOST_CHECK(Geodetic(*res).height_reference_surface() > 10.0);
  // Starting outside the Dem and looking away gives a point outside the
  // Dem, which is an error since this one has outside_dem_is_error
  Geodetic start2(10, 10, 5000);
  Ecr pos2(start2);
  CartesianFixedLookVector lv2(-pos2.position[0], -pos2.position[1],
                               -pos2.position[2]);
  BOOST_CHECK_THROW(d.intersect(pos2, lv2, 1.0, 5000), Exception);
  // The error state is restored even after an exception.
  BOOST_CHECK(d.outside_dem_is_error());
  // But with outside_dem_is_error false, this works, hitting height 0
  DemMapInfoPlane d2(false);
  std::shared_ptr<CartesianFixed> res2 = d2.intersect(pos2, lv2, 1.0, 5000);
  BOOST_CHECK(fabs(Geodetic(*res2).height_reference_surface()) < 1e-2);
  // surface_point is on the surface
  std::shared_ptr<GroundCoordinate> sp = d.surface_point(start);
  BOOST_CHECK_CLOSE(sp->height_reference_surface(),
                    d.height_reference_surface(start), 1e-8);
}

BOOST_AUTO_TEST_CASE(intersect_threads)
{
  // intersect used to turn outside_dem_is_error off on the object while
  // it ran, so another thread asking for a height outside the Dem got a
  // value instead of an exception. Boost.Test isn't thread safe, so the
  // threads count what is wrong and we check here.
  const DemMapInfoPlane d(true);
  Ecr pos(Geodetic(70.3, 100.7, 5000));
  CartesianFixedLookVector lv(-pos.position[0], -pos.position[1],
                              -pos.position[2]);
  const std::array<double, 3> expect =
      d.intersect(pos, lv, 1.0, 5000)->position;
  const Geodetic out(10, 10, 100);
  const std::size_t nthread = 8;
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t t = 0; t < nthread; ++t)
    workers.emplace_back(errs.wrap([&, t] {
      for(int rep = 0; rep < 200; ++rep) {
        if(t % 2 == 0) {
          if(d.intersect(pos, lv, 1.0, 5000)->position != expect)
            ++nbad;
        } else {
          try {
            d.height_datum(out);
            ++nbad;
          } catch(const Exception&) {
          }
        }
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
