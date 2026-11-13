#include "unit_test_support.h"
#include "image_ground_connection.h"
#include "memory_raster_image.h"
#include "simple_dem.h"
#include "geodetic.h"
#include <cmath>

using namespace GeoCal;
using namespace blitz;

namespace {
//-----------------------------------------------------------------------
// A simple image ground connection: line and sample map linearly to
// latitude and longitude, shifted by pl and ps. ground_coordinate
// fails at fail_line, image_coordinate fails past max_sample.
// (Backported from develop_2_0's image_ground_connection_test.cc.)
//-----------------------------------------------------------------------

class ToyIgc : public virtual ImageGroundConnection {
public:
  ToyIgc(int Nline = 100, int Nsamp = 200)
    : ImageGroundConnection(boost::shared_ptr<Dem>(new SimpleDem(50.0)),
              boost::shared_ptr<RasterImage>(new MemoryRasterImage(Nline, Nsamp)),
              boost::shared_ptr<RasterImageMultiBand>(), "Toy")
  {
  }
  virtual ~ToyIgc() {}
  virtual boost::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const
  {
    if(std::abs(Ic.line - fail_line) < 0.5)
      throw ImageGroundConnectionFailed("toy ground failure");
    return D.surface_point(
        Geodetic(10 - 1e-3 * (Ic.line - pl), 20 + 1e-3 * (Ic.sample - ps)));
  }
  virtual ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const
  {
    Geodetic g(Gc);
    ImageCoordinate res((10 - g.latitude()) / 1e-3 + pl,
                        (g.longitude() - 20) / 1e-3 + ps);
    if(res.sample > max_sample)
      throw ImageGroundConnectionFailed("toy image failure");
    return res;
  }
  double pl = 0, ps = 0;
  double fail_line = -1000;
  double max_sample = 3500;
};
}

BOOST_FIXTURE_TEST_SUITE(image_ground_connection, GlobalFixture)

BOOST_AUTO_TEST_CASE(compare_igc)
{
  ToyIgc a(100, 6000);
  ToyIgc truth(100, 6000);
  truth.pl = 2.0;
  Array<double, 2> tl, ts, cl, cs, d;
  a.compare_igc(truth, 4, 4, 0.0, tl, ts, cl, cs, d);
  BOOST_CHECK_EQUAL(tl.rows(), 4);
  BOOST_CHECK_EQUAL(tl.cols(), 4);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 4; ++j) {
      BOOST_CHECK_EQUAL(tl(i, j), 25 * i);
      BOOST_CHECK_EQUAL(ts(i, j), 1500 * j);
      if(1500 * j > 3500) {
        // Image coordinate calculation fails
        BOOST_CHECK(std::isnan(cl(i, j)));
        BOOST_CHECK(std::isnan(cs(i, j)));
        BOOST_CHECK(std::isnan(d(i, j)));
        continue;
      }
      // The truth is shifted by 2 lines, so the a image coordinate is
      // 2 lines less
      BOOST_CHECK_SMALL(cl(i, j) - (25 * i - 2.0), 1e-6);
      BOOST_CHECK_SMALL(cs(i, j) - 1500.0 * j, 1e-6);
      if(i == 0)
        // Outside of the image
        BOOST_CHECK(std::isnan(d(i, j)));
      else
        // Two pixels of 1e-3 degree latitude, about 221 m
        BOOST_CHECK(d(i, j) > 218 && d(i, j) < 224);
    }
  // Failure in the true igc ground coordinate for line 25. The distance
  // used to be left at its value from the previous call.
  truth.fail_line = 25;
  a.compare_igc(truth, 4, 4, 0.0, tl, ts, cl, cs, d);
  BOOST_CHECK(std::isnan(cl(1, 0)));
  BOOST_CHECK(std::isnan(d(1, 0)));
  BOOST_CHECK(!std::isnan(cl(2, 0)));
  // Failure in the true igc ground coordinate when going back to the
  // calculated line (25 - 2 = 23)
  truth.fail_line = 23;
  a.compare_igc(truth, 4, 4, 0.0, tl, ts, cl, cs, d);
  BOOST_CHECK(!std::isnan(cl(1, 0)));
  BOOST_CHECK(std::isnan(d(1, 0)));
  BOOST_CHECK(!std::isnan(d(2, 0)));
}

BOOST_AUTO_TEST_SUITE_END()
