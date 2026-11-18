#include "unit_test_support.h"
#include "local_rectangular_coordinate.h"
#include "rsm_fixture.h"
#include "vicar_file.h"
#include "srtm_dem.h"
#include "planet_coordinate.h"
#include "derivative_test_support.h"
#include <memory>
#include <sstream>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(local_rectangular_coordinate, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto local_cconv = std::make_shared<LocalRcConverter>(lp);
  auto lp_dem = std::make_shared<LocalZDem>(local_cconv, 100);
  ImageCoordinate ic_center(igc->number_line() / 2, igc->number_sample() / 2);
  ImageCoordinate ic_p1s(igc->number_line() / 2, igc->number_sample() / 2 + 1);
  ImageCoordinate ic_p1l(igc->number_line() / 2 + 1, igc->number_sample() / 2);
  LocalRectangularCoordinate lc(lp, *igc->ground_coordinate(ic_center));
  LocalRectangularCoordinate lc_expect(lp, 0, 0, 0);
  BOOST_CHECK(GeoCal::distance(lc, lc_expect) < 1e-4);
  BOOST_CHECK(GeoCal::distance(
                  lc, *local_cconv->convert_from_coordinate(0, 0, 0)) < 1e-4);
  LocalRectangularCoordinate lc2(
      lp, *igc->ground_coordinate_approx_height(ic_center, 10));
  LocalRectangularCoordinate lc2_expect(lp, 0, 0, 11.6381);
  BOOST_CHECK(GeoCal::distance(lc2, lc2_expect) < 1e-4);
  LocalRectangularCoordinate lc3(lp, *igc->ground_coordinate(ic_p1s));
  LocalRectangularCoordinate lc4(lp, *igc->ground_coordinate(ic_p1l));
  // lc3 should be mostly in x direction, with some in z because it
  // isn't orthogonal to z. Check that y is close to zero
  BOOST_CHECK(fabs(lc3.position[1]) < 0.001);
  // lc4 should be mostly in y direction.
  BOOST_CHECK(fabs(lc4.position[0]) < 0.001);
  ImageCoordinate ic(0, 0);
  double x, y, z;
  auto local_gp = igc->ground_coordinate_dem(ic, *lp_dem);
  local_cconv->convert_to_coordinate(*local_gp, x, y, z);
  BOOST_CHECK_CLOSE(z, lp_dem->z(), 1e-8);
  BOOST_CHECK_CLOSE(local_gp->height_reference_surface(),
                    lp_dem->height_reference_surface(*local_gp), 1e-8);
  auto gp2 = local_cconv->convert_from_coordinate(x, y, 0);
  auto gp3 = lp_dem->surface_point(*gp2);
  BOOST_CHECK(distance(*local_gp, *gp3) < 1e-3);
}

BOOST_AUTO_TEST_CASE(axes_for_each_creation_choice)
{
  // For every choice the rows of cf_to_rc are orthonormal (x, y, z), right
  // handed, and z is the look direction at the origin.
  using LP = LocalRcParameter;
  std::array<LP::CoordinateCreation, 4> choices = {
      LP::FOLLOW_SAMPLE_LOCAL, LP::FOLLOW_LINE_LOCAL, LP::FOLLOW_SAMPLE_FULL,
      LP::FOLLOW_LINE_FULL};
  ImageCoordinate ic(igc->number_line() / 2, igc->number_sample() / 2);
  std::shared_ptr<GroundCoordinate> g0 =
      igc->ground_coordinate_approx_height(ic, 5.0);
  std::shared_ptr<GroundCoordinate> g1 =
      igc->ground_coordinate_approx_height(ic, 105.0);
  std::array<double, 3> look{};
  for(std::size_t i = 0; i < 3; ++i)
    look[i] =
        g1->convert_to_cf()->position[i] - g0->convert_to_cf()->position[i];
  double lnorm = norm(look);
  for(auto& choice : choices) {
    LP lp(*igc, 5.0, -1, -1, choice);
    for(std::size_t i = 0; i < 3; ++i)
      for(std::size_t j = 0; j < 3; ++j)
        BOOST_CHECK_SMALL(
            dot(lp.cf_to_rc[i], lp.cf_to_rc[j]) - (i == j ? 1.0 : 0.0), 1e-10);
    // z is along the look direction
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(lp.cf_to_rc[2][i], look[i] / lnorm, 1e-6);
    // x cross y = z
    const std::array<double, 3>& x = lp.cf_to_rc[0];
    const std::array<double, 3>& y = lp.cf_to_rc[1];
    BOOST_CHECK_SMALL(x[1] * y[2] - x[2] * y[1] - lp.cf_to_rc[2][0], 1e-10);
    BOOST_CHECK_SMALL(x[2] * y[0] - x[0] * y[2] - lp.cf_to_rc[2][1], 1e-10);
    BOOST_CHECK_SMALL(x[0] * y[1] - x[1] * y[0] - lp.cf_to_rc[2][2], 1e-10);
    // origin is the point at height 5
    LocalRectangularCoordinate lc(std::make_shared<LP>(lp), *g0);
    BOOST_CHECK_SMALL(lc.position[0], 1e-4);
    BOOST_CHECK_SMALL(lc.position[1], 1e-4);
    BOOST_CHECK_SMALL(lc.position[2], 1e-4);
  }
  // Following the line direction puts the next line along y (x about 0),
  // while following the sample direction puts the next sample along x.
  auto lps = std::make_shared<LP>(*igc, 0, -1, -1, LP::FOLLOW_SAMPLE_LOCAL);
  auto lpl = std::make_shared<LP>(*igc, 0, -1, -1, LP::FOLLOW_LINE_LOCAL);
  ImageCoordinate ics(ic.line, ic.sample + 1);
  ImageCoordinate icl(ic.line + 1, ic.sample);
  LocalRectangularCoordinate a(lps,
                               *igc->ground_coordinate_approx_height(ics, 0));
  LocalRectangularCoordinate b(lpl,
                               *igc->ground_coordinate_approx_height(icl, 0));
  BOOST_CHECK_SMALL(a.position[1], 1e-4);
  BOOST_CHECK(a.position[0] > 0.1);
  BOOST_CHECK_SMALL(b.position[0], 1e-4);
  BOOST_CHECK(fabs(b.position[1]) > 0.1);
  // Optional line and sample for the origin
  LP lp2(*igc, 0, 100, 200);
  LocalRectangularCoordinate o(
      std::make_shared<LP>(lp2),
      *igc->ground_coordinate_approx_height(ImageCoordinate(100, 200), 0));
  BOOST_CHECK_SMALL(o.position[0], 1e-4);
  BOOST_CHECK_SMALL(o.position[2], 1e-4);
  // Bad choice
  BOOST_CHECK_THROW(
      LP(*igc, 0, -1, -1, static_cast<LP::CoordinateCreation>(17)), Exception);
  // Check assumption prints dot products
  std::ostringstream os;
  std::streambuf* old = std::cout.rdbuf(os.rdbuf());
  LP::check_rc_assumption(*igc, 0);
  std::cout.rdbuf(old);
  BOOST_CHECK(os.str().contains("dot(Look direction, Sample direction)"));
}

BOOST_AUTO_TEST_CASE(coordinate_conversions)
{
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  LocalRectangularCoordinate lc(lp, 12.0, -7.0, 3.0);
  // To cf and back
  std::shared_ptr<CartesianFixed> cf = lc.convert_to_cf();
  LocalRectangularCoordinate lc2(lp, *cf);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(lc2.position[i] - lc.position[i], 1e-6);
  // Local coordinate distance is the straight line distance
  BOOST_CHECK_CLOSE(
      GeoCal::distance(lc, LocalRectangularCoordinate(lp, 0, 0, 0)),
      sqrt(12.0 * 12 + 7 * 7 + 3 * 3), 1e-6);
  // Copy from another with the same parameter
  LocalRectangularCoordinate lc3(lp, lc);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(lc3.position[i] - lc.position[i], 1e-12);
  // Different parameter with the same Gc is converted through cf
  auto lp2 = std::make_shared<LocalRcParameter>(*igc, 0, 100, 200);
  LocalRectangularCoordinate lc4(lp2, lc);
  BOOST_CHECK(GeoCal::distance(lc4, lc) < 1e-6);
  // A coordinate from another planet is an error
  PlanetFixed mars(1e6, 2e6, 3e6, PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_THROW(LocalRectangularCoordinate(lp, mars), Exception);
  std::ostringstream os;
  os << lc;
  BOOST_CHECK(os.str().contains("LocalRectangularCoordinate"));
  BOOST_CHECK_EQUAL(lc.naif_code(), 399);
}

BOOST_AUTO_TEST_CASE(converter)
{
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  LocalRcConverter conv(lp);
  BOOST_CHECK(conv.parameter() == lp);
  BOOST_CHECK_EQUAL(conv.naif_code(), 399);
  // The plain double functions
  std::shared_ptr<GroundCoordinate> gc = conv.convert_from_coordinate(5, 6, 7);
  double x, y, z;
  conv.convert_to_coordinate(*gc, x, y, z);
  BOOST_CHECK_SMALL(x - 5, 1e-6);
  BOOST_CHECK_SMALL(y - 6, 1e-6);
  BOOST_CHECK_SMALL(z - 7, 1e-6);
  Geodetic g(*gc);
  conv.convert_to_coordinate(g, x, y, z);
  BOOST_CHECK_SMALL(x - 5, 1e-5);
  BOOST_CHECK_SMALL(z - 7, 1e-5);
  std::shared_ptr<GroundCoordinate> gc2 = conv.create(g);
  BOOST_CHECK(GeoCal::distance(*gc, *gc2) < 1e-5);
  // With derivatives, the cf coordinate is rotation * x + offset, and the
  // Jacobian is the transpose of the rotation. Compare value with plain
  // version and derivative with finite difference.
  Array<double, 1> cf_plain(3);
  {
    std::shared_ptr<CartesianFixed> cf = gc->convert_to_cf();
    cf_plain = cf->position[0], cf->position[1], cf->position[2];
  }
  ArrayAd<double, 1> cfad = conv.convert_to_cf(AutoDerivative<double>(5, 0, 3),
                                               AutoDerivative<double>(6, 1, 3),
                                               AutoDerivative<double>(7, 2, 3));
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(cfad.value()(i), cf_plain(i), 1e-8);
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_CLOSE(cfad.jacobian()(i, j) + 1.0,
                        lp->cf_to_rc[static_cast<std::size_t>(j)]
                                    [static_cast<std::size_t>(i)] +
                            1.0,
                        1e-8);
  }
  // And back
  AutoDerivative<double> xa, ya, za;
  ArrayAd<double, 1> cfin(3, 3);
  cfin.value() = cf_plain;
  cfin.jacobian() = 0;
  for(int i = 0; i < 3; ++i)
    cfin.jacobian()(i, i) = 1.0;
  conv.convert_from_cf(cfin, xa, ya, za);
  BOOST_CHECK_CLOSE(xa.value(), 5.0, 1e-6);
  BOOST_CHECK_CLOSE(ya.value(), 6.0, 1e-6);
  BOOST_CHECK_CLOSE(za.value(), 7.0, 1e-6);
  for(int j = 0; j < 3; ++j) {
    BOOST_CHECK_CLOSE(xa.gradient()(j) + 1.0,
                      lp->cf_to_rc[0][static_cast<std::size_t>(j)] + 1.0, 1e-8);
    BOOST_CHECK_CLOSE(ya.gradient()(j) + 1.0,
                      lp->cf_to_rc[1][static_cast<std::size_t>(j)] + 1.0, 1e-8);
    BOOST_CHECK_CLOSE(za.gradient()(j) + 1.0,
                      lp->cf_to_rc[2][static_cast<std::size_t>(j)] + 1.0, 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(is_same)
{
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto lp_same = std::make_shared<LocalRcParameter>(*igc);
  auto lp_other = std::make_shared<LocalRcParameter>(*igc, 0, 100, 200);
  LocalRcConverter c1(lp), c2(lp_same), c3(lp_other);
  BOOST_CHECK(c1.is_same(c1));
  BOOST_CHECK(c1.is_same(c2));
  BOOST_CHECK(!c1.is_same(c3));
  GeodeticConverter gconv;
  BOOST_CHECK(!c1.is_same(gconv));
}

BOOST_AUTO_TEST_CASE(local_z_dem)
{
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto local_cconv = std::make_shared<LocalRcConverter>(lp);
  LocalZDem dem(local_cconv, 50);
  BOOST_CHECK_EQUAL(dem.z(), 50);
  BOOST_CHECK(dem.coordinate_converter() == local_cconv);
  // A point 8 m above the plane z = 50 is a distance 8 from the surface
  LocalRectangularCoordinate p(lp, 3, 4, 58);
  BOOST_CHECK_CLOSE(dem.distance_to_surface(p), 8.0, 1e-6);
  std::shared_ptr<GroundCoordinate> sp = dem.surface_point(p);
  LocalRectangularCoordinate spl(lp, *sp);
  BOOST_CHECK_SMALL(spl.position[0] - 3, 1e-6);
  BOOST_CHECK_SMALL(spl.position[1] - 4, 1e-6);
  BOOST_CHECK_SMALL(spl.position[2] - 50, 1e-6);
  BOOST_CHECK_CLOSE(dem.height_reference_surface(p),
                    sp->height_reference_surface(), 1e-8);
  double hmin, hmax;
  BOOST_CHECK_THROW(dem.height_range(p, p, hmin, hmax), Exception);
  std::ostringstream os;
  os << dem;
  BOOST_CHECK(os.str().contains("Local RC Z Dem, Z 50"));
}

BOOST_AUTO_TEST_CASE(serialize_coordinate)
{
  if(!have_serialize_supported())
    return;
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto lc = std::make_shared<LocalRectangularCoordinate>(lp, 0, 1, 2);
  std::string d = serialize_write_string(lc);
  if(false)
    std::cerr << d;
  auto lcr = serialize_read_string<LocalRectangularCoordinate>(d);
  BOOST_CHECK(GeoCal::distance(*lc, *lcr) < 1e-4);
}

BOOST_AUTO_TEST_CASE(serialize_cconv)
{
  if(!have_serialize_supported())
    return;
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto local_cconv = std::make_shared<LocalRcConverter>(lp);
  std::string d = serialize_write_string(local_cconv);
  if(false)
    std::cerr << d;
  auto cconvr = serialize_read_string<LocalRcConverter>(d);
  BOOST_CHECK(GeoCal::distance(*local_cconv->convert_from_coordinate(0, 1, 2),
                               *cconvr->convert_from_coordinate(0, 1, 2)) <
              1e-4);
}

BOOST_AUTO_TEST_CASE(serialize_dem)
{
  if(!have_serialize_supported())
    return;
  auto lp = std::make_shared<LocalRcParameter>(*igc);
  auto local_cconv = std::make_shared<LocalRcConverter>(lp);
  auto lp_dem = std::make_shared<LocalZDem>(local_cconv, 100);
  std::string d = serialize_write_string(lp_dem);
  if(false)
    std::cerr << d;
  auto lp_demr = serialize_read_string<LocalZDem>(d);
  BOOST_CHECK_CLOSE(lp_dem->z(), lp_demr->z(), 1e-8);
  ImageCoordinate ic(0, 0);
  double x, y, z;
  auto local_gp = igc->ground_coordinate_dem(ic, *lp_demr);
  local_cconv->convert_to_coordinate(*local_gp, x, y, z);
  BOOST_CHECK_CLOSE(z, lp_dem->z(), 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
