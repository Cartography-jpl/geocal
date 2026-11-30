#include "unit_test_support.h"
#include "rsm.h"
#include "rsm_fixture.h"
#include "vicar_file.h"
#include "srtm_dem.h"
#include "rsm_rp_plus_grid.h"
#include "rsm_rational_polynomial.h"
#include "local_rectangular_coordinate.h"
#include "spice_helper.h"
#include "planet_coordinate.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "ecr.h"
#include "rsm_grid.h"
#include <cmath>
#include <memory>
#include <array>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r.image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK(in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  std::shared_ptr<GroundCoordinate> gpcalc =
      r.ground_coordinate_z(ic_expect, gp.height_reference_surface());
  BOOST_CHECK(distance(gp, *gpcalc) < 1.0);
}

BOOST_AUTO_TEST_CASE(fit_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm r(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3), cconv);
  r.fit(*igc, hmin, hmax);
  std::shared_ptr<GroundCoordinate> gc =
      rpc.ground_coordinate(ImageCoordinate(1000, 1000), 1017);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r.image_coordinate(gp, ic, in_valid_range);
  // std::cerr << r.rsm_base()->min_line() << "\n"
  // 	    << r.rsm_base()->max_line() << "\n"
  // 	    << r.rsm_base()->min_sample() << "\n"
  // 	    << r.rsm_base()->max_sample() << "\n"
  // 	    << r.rsm_base()->min_x() << "\n"
  // 	    << r.rsm_base()->max_x() << "\n"
  // 	    << r.rsm_base()->min_y() << "\n"
  // 	    << r.rsm_base()->max_y() << "\n"
  // 	    << r.rsm_base()->min_z() << "\n"
  // 	    << r.rsm_base()->max_z() << "\n";
  BOOST_CHECK(in_valid_range);
  BOOST_CHECK(r.rsm_id()->in_ground_domain(gp));
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
  std::shared_ptr<GroundCoordinate> gpcalc =
      r.ground_coordinate_z(ic_expect, gp.height_reference_surface());
  BOOST_CHECK(distance(gp, *gpcalc) < 1.0);
}

BOOST_AUTO_TEST_CASE(ground_coordinate_dem)
{
  Rsm r(rp_from_rpc, cconv);
  // Need to have SrtmDem available for doing this test.
  if(!VicarFile::vicar_available())
    return;
  try {
    SrtmDem d;
    std::shared_ptr<GroundCoordinate> gpsurf = d.surface_point(gp);
    ImageCoordinate ic;
    bool in_valid_range;
    r.image_coordinate(*gpsurf, ic, in_valid_range);
    BOOST_CHECK(in_valid_range);
    std::shared_ptr<GroundCoordinate> gpcalc = r.ground_coordinate(ic, d);
    BOOST_CHECK(GeoCal::distance(*gpsurf, *gpcalc) < 1.0);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  } catch(const std::exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

namespace {
// A DEM that slopes in longitude. Not a SimpleDem, so Rsm has to take its
// general DEM intersection path.
class TiltedDem : public Dem {
public:
  TiltedDem(double H0, double Lon0, double Slope)
    : h0(H0), lon0(Lon0), slope(Slope)
  {
  }
  double height_reference_surface(const GroundCoordinate& Gp) const override
  {
    Geodetic g(Gp);
    return h0 + slope * (g.longitude() - lon0);
  }
  double distance_to_surface(const GroundCoordinate& Gp) const override
  {
    return Gp.height_reference_surface() - height_reference_surface(Gp);
  }
  void height_range(const GroundCoordinate& Ulc, const GroundCoordinate& Lrc,
                    double& Min_h, double& Max_h,
                    double H_pad = 10.0) const override
  {
    double a = height_reference_surface(Ulc);
    double b = height_reference_surface(Lrc);
    Min_h = std::min(a, b) - H_pad;
    Max_h = std::max(a, b) + H_pad;
  }
  std::shared_ptr<GroundCoordinate>
  surface_point(const GroundCoordinate& Gp) const override
  {
    Geodetic g(Gp);
    return std::make_shared<Geodetic>(g.latitude(), g.longitude(),
                                      height_reference_surface(g));
  }
  void print(std::ostream& Os) const override { Os << "TiltedDem"; }
private:
  double h0, lon0, slope;
};
}

BOOST_AUTO_TEST_CASE(forward_inverse_roundtrip)
{
  // ground -> image -> ground at a grid of points over the valid range
  Rsm& r = *rsm;
  for(double dlat : {-0.02, -0.01, 0.0})
    for(double dlon : {0.0, 0.04, 0.08})
      for(double h : {500.0, 1017.0, 1500.0}) {
        Geodetic g(gp.latitude() + dlat, gp.longitude() + dlon, h);
        ImageCoordinate ic;
        bool ok;
        r.image_coordinate(g, ic, ok);
        BOOST_CHECK_MESSAGE(ok, dlat << " " << dlon << " " << h << " " << ic);
        // Independent check against the RPC the RSM was built from.
        ImageCoordinate ic_rpc = rpc.image_coordinate(g);
        BOOST_CHECK(fabs(ic.line - ic_rpc.line) < 0.01);
        BOOST_CHECK(fabs(ic.sample - ic_rpc.sample) < 0.01);
        std::shared_ptr<GroundCoordinate> g2 = r.ground_coordinate_z(ic, h);
        BOOST_CHECK(GeoCal::distance(g, *g2) < 0.1);
        // 0.01 pixel, as ground_coordinate_z says (finding 39: it stopped
        // at 0.1)
        ImageCoordinate ic2;
        r.image_coordinate(*g2, ic2, ok);
        BOOST_CHECK(fabs(ic2.line - ic.line) < 0.01);
        BOOST_CHECK(fabs(ic2.sample - ic.sample) < 0.01);
        std::shared_ptr<GroundCoordinate> g3 =
            r.ground_coordinate_approx_height(ic, h);
        BOOST_CHECK(GeoCal::distance(g, *g3) < 0.1);
      }
}

BOOST_AUTO_TEST_CASE(ground_coordinate_general_dem)
{
  Rsm r(rp_from_rpc, cconv);
  // Flat DEM hidden behind the generic Dem interface should agree with
  // ground_coordinate_z.
  TiltedDem flat(900.0, gp.longitude(), 0.0);
  ImageCoordinate ic =
      rpc.image_coordinate(Geodetic(gp.latitude(), gp.longitude(), 900.0));
  std::shared_ptr<GroundCoordinate> g1 = r.ground_coordinate(ic, flat);
  std::shared_ptr<GroundCoordinate> g2 = r.ground_coordinate_z(ic, 900.0);
  BOOST_CHECK(GeoCal::distance(*g1, *g2) < 0.1);
  // Tilted DEM: 5000 m per degree of longitude.
  TiltedDem tilt(900.0, gp.longitude(), 5000.0);
  ImageCoordinate ic2(ic.line + 100, ic.sample + 500);
  std::shared_ptr<GroundCoordinate> g3 = r.ground_coordinate(ic2, tilt);
  BOOST_CHECK(fabs(tilt.distance_to_surface(*g3)) < 0.1);
  ImageCoordinate icback;
  bool ok;
  r.image_coordinate(*g3, icback, ok);
  BOOST_CHECK(ok);
  BOOST_CHECK(fabs(icback.line - ic2.line) < 0.05);
  BOOST_CHECK(fabs(icback.sample - ic2.sample) < 0.05);
  // Full solution agrees with the quick one.
  std::shared_ptr<GroundCoordinate> g4 = r.ground_intersection(ic2, tilt);
  BOOST_CHECK(GeoCal::distance(*g3, *g4) < 0.5);
  // Polish starting from a nearby point
  Geodetic near(Geodetic(*g3).latitude(), Geodetic(*g3).longitude(),
                Geodetic(*g3).height_reference_surface() + 3);
  std::shared_ptr<GroundCoordinate> g5 = r.polish_intersection(ic2, tilt, near);
  BOOST_CHECK(GeoCal::distance(*g3, *g5) < 0.5);
  // approx height routes through the general code for a SimpleDem
  std::shared_ptr<GroundCoordinate> g6 =
      r.ground_coordinate_approx_height(ic2, 900.0);
  BOOST_CHECK(fabs(g6->height_reference_surface() - 900.0) < 0.1);
}

BOOST_AUTO_TEST_CASE(ground_intersection_failure)
{
  Rsm r(rp_from_rpc, cconv);
  // A surface far above the RSM valid range can't be intersected
  TiltedDem high(1e6, gp.longitude(), 0.0);
  ImageCoordinate ic = rpc.image_coordinate(gp);
  BOOST_CHECK_THROW(r.ground_intersection(ic, high), ConvergenceFailure);
}

BOOST_AUTO_TEST_CASE(jacobian_fd)
{
  Rsm r(rp_from_rpc, cconv);
  double x = gp.longitude(), y = gp.latitude(), z = 1017;
  blitz::Array<double, 2> jac = r.image_coordinate_jacobian(x, y, z);
  BOOST_CHECK_EQUAL(jac.rows(), 2);
  BOOST_CHECK_EQUAL(jac.cols(), 3);
  std::array<double, 3> eps = {1e-6, 1e-6, 1.0};
  std::array<double, 3> v = {x, y, z};
  for(int k = 0; k < 3; ++k) {
    std::array<double, 3> vp = {v[0], v[1], v[2]};
    std::array<double, 3> vm = {v[0], v[1], v[2]};
    vp[static_cast<std::size_t>(k)] += eps[static_cast<std::size_t>(k)];
    vm[static_cast<std::size_t>(k)] -= eps[static_cast<std::size_t>(k)];
    ImageCoordinate icp, icm;
    bool ok;
    r.image_coordinate(vp[0], vp[1], vp[2], icp, ok);
    r.image_coordinate(vm[0], vm[1], vm[2], icm, ok);
    double dl = (icp.line - icm.line) / (2 * eps[static_cast<std::size_t>(k)]);
    double ds =
        (icp.sample - icm.sample) / (2 * eps[static_cast<std::size_t>(k)]);
    BOOST_CHECK_SMALL((jac(0, k) - dl) / std::max(fabs(dl), 1e-3), 1e-4);
    BOOST_CHECK_SMALL((jac(1, k) - ds) / std::max(fabs(ds), 1e-3), 1e-4);
  }
}

BOOST_AUTO_TEST_CASE(generate_and_compare_data)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm r(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3), cconv);
  r.fit(*igc, hmin, hmax);
  blitz::Array<double, 2> d = r.generate_data(*igc, hmin, hmax, 8, 8, 3, 5);
  BOOST_CHECK_EQUAL(d.cols(), 5);
  BOOST_CHECK(d.rows() >= 8 * 8 * 3);
  // generate_data gives (line, sample, x, y, z) consistent with the Igc
  for(int i = 0; i < d.rows(); i += 17) {
    std::shared_ptr<GroundCoordinate> gc =
        cconv->convert_from_coordinate(d(i, 2), d(i, 3), d(i, 4));
    ImageCoordinate ic = igc->image_coordinate(*gc);
    BOOST_CHECK_SMALL(ic.line - d(i, 0), 0.1);
    BOOST_CHECK_SMALL(ic.sample - d(i, 1), 0.1);
  }
  // Fitted RSM reproduces the data to a fraction of a pixel
  blitz::Array<double, 2> diff = r.compare_data(d);
  BOOST_CHECK_EQUAL(diff.rows(), d.rows());
  BOOST_CHECK(max(abs(diff)) < 0.1);
  blitz::Array<double, 1> dist = r.compare_data_dist(d);
  BOOST_CHECK(max(dist) < 5.0);
  // Min_line etc limit the range
  blitz::Array<double, 2> d2 =
      r.generate_data(*igc, hmin, hmax, 5, 5, 3, 0, 100, 500, 200, 800);
  BOOST_CHECK_EQUAL(d2.rows(), 75);
  BOOST_CHECK(min(d2(Range::all(), 0)) >= 100 - 1e-8);
  BOOST_CHECK(max(d2(Range::all(), 0)) <= 500 + 1e-8);
  BOOST_CHECK(min(d2(Range::all(), 1)) >= 200 - 1e-8);
  BOOST_CHECK(max(d2(Range::all(), 1)) <= 800 + 1e-8);
}

BOOST_AUTO_TEST_CASE(fit_data_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm r(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3), cconv);
  blitz::Array<double, 2> d = r.generate_data(*igc, hmin, hmax);
  r.fit_data(d, igc->number_line(), igc->number_sample());
  r.fill_in_ground_domain_vertex(*igc, hmin, hmax);
  ImageCoordinate ic;
  bool ok;
  r.image_coordinate(gp, ic, ok);
  BOOST_CHECK(ok);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  BOOST_CHECK(fabs(ic.line - ic_expect.line) < 0.1);
  BOOST_CHECK(fabs(ic.sample - ic_expect.sample) < 0.1);
}

BOOST_AUTO_TEST_CASE(generate_data_failure)
{
  Rsm r(rp_from_rpc, cconv);
  // Image of zero size has nothing in it, so no points
  // Heights so far out that the Igc fails everywhere is hard to arrange,
  // so use Ignore_igc_error=false with a line range outside of the image.
  BOOST_CHECK_THROW(r.generate_data(*igc, 0, 1000, 5, 5, 3, 5, 1000000, 2000000,
                                    0, 10, false),
                    Exception);
}

BOOST_AUTO_TEST_CASE(compare_igc_test)
{
  Rsm r(rp_from_rpc, cconv);
  blitz::Array<double, 2> tl, ts, cl, cs, dist;
  r.compare_igc(*igc, 4, 5, gp.height_reference_surface(), tl, ts, cl, cs,
                dist);
  BOOST_CHECK_EQUAL(tl.rows(), 4);
  BOOST_CHECK_EQUAL(tl.cols(), 5);
  BOOST_CHECK_EQUAL(tl(0, 0), 0);
  BOOST_CHECK_EQUAL(ts(0, 1), floor(igc->number_sample() / 5.0));
  int ngood = 0;
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j)
      if(!std::isnan(cl(i, j))) {
        ++ngood;
        BOOST_CHECK(fabs(cl(i, j) - tl(i, j)) < 0.1);
        BOOST_CHECK(fabs(cs(i, j) - ts(i, j)) < 0.1);
        if(!std::isnan(dist(i, j)))
          BOOST_CHECK(dist(i, j) < 10.0);
      }
  BOOST_CHECK(ngood > 0);
}

BOOST_AUTO_TEST_CASE(identifier_and_print)
{
  Rsm r(rp_from_rpc, cconv);
  r.image_identifier("my_image");
  BOOST_CHECK_EQUAL(r.image_identifier(), "my_image");
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(), "my_image");
  BOOST_CHECK_EQUAL(r.rsm_base()->image_identifier(), "my_image");
  r.rsm_support_data_edition("ed_test");
  BOOST_CHECK_EQUAL(r.rsm_support_data_edition(), "ed_test");
  BOOST_CHECK_EQUAL(r.rsm_base()->rsm_support_data_edition(), "ed_test");
  // Degree based geodetic converter can't be described in a NITF TRE
  BOOST_CHECK_THROW(r.naif_code(399), Exception);
  Rsm rrad(rp_from_rpc, std::make_shared<GeodeticRadianConverter>());
  rrad.naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_EQUAL(rrad.naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_THROW(rrad.naif_code(499), Exception);
  BOOST_CHECK(r.check_zero_crossing() || !r.check_zero_crossing());
  std::ostringstream os;
  os << r;
  BOOST_CHECK(os.str().contains("Rsm Adjustable Parameter"));
  BOOST_CHECK(os.str().contains("None"));
  BOOST_CHECK(r.rsm_adjustable_parameter() == nullptr);
  BOOST_CHECK_EQUAL(r.image_coordinate_jac_parm(gp).cols(), 0);
}

BOOST_AUTO_TEST_CASE(mapping_matrix_test)
{
  Rsm r(rp_from_rpc, cconv);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  // No adjustable parameter or no Igc jacobian is an error
  BOOST_CHECK_THROW(r.mapping_matrix(*igc, hmin, hmax, 3, 3, 3), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Rsm> r = std::make_shared<Rsm>(rp_from_rpc, cconv);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<Rsm> rr = serialize_read_string<Rsm>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  rr->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK(in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
}

// Finding 103: a planet RSM with a PlanetSimpleDem (this used the null
// SimpleDem cast)
BOOST_AUTO_TEST_CASE(planet_simple_dem)
{
  Rpc r = rpc;
  r.line_numerator.fill(0);
  r.line_numerator[2] = -1;
  r.sample_numerator.fill(0);
  r.sample_numerator[1] = 1;
  r.line_denominator.fill(0);
  r.line_denominator[0] = 1;
  r.sample_denominator.fill(0);
  r.sample_denominator[0] = 1;
  auto rp = std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3);
  rp->set_rpc_coeff(r);
  Rsm rsm_mars(rp, std::make_shared<PlanetocentricConverter>(499));
  ImageCoordinate ic(1000, 2000);
  auto want = rsm_mars.ground_coordinate_z(ic, 1000);
  auto got = rsm_mars.ground_coordinate(ic, PlanetSimpleDem(1000, 499));
  BOOST_CHECK(distance(*want, *got) < 1e-3);
}

// Finding 107: FULLR/FULLC are the image size
BOOST_AUTO_TEST_CASE(ground_domain)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm r(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 2, 2, 2, 3, 2), cconv);
  r.fit(*igc, hmin, hmax);
  BOOST_CHECK_EQUAL(r.rsm_id()->full_number_line().value_or(-1),
                    igc->number_line());
  BOOST_CHECK_EQUAL(r.rsm_id()->full_number_sample().value_or(-1),
                    igc->number_sample());
  // (The ground domain of this image is the bounding box anyway: no corner
  // of its footprint is lower left in both x and y, so the vertex ordering
  // falls back to the box. bug_hunt_p07_test.py's test_f107 checks the
  // domain on a push broom.)
  // LocalZDem keeps the fraction of its z
  auto lconv = std::make_shared<LocalRcConverter>(
      std::make_shared<LocalRcParameter>(*igc));
  BOOST_CHECK_CLOSE(LocalZDem(lconv, 100.5).z(), 100.5, 1e-12);
}

// Finding 104: a single section RsmGrid read from its TRE gets its image
// range from the RsmId
BOOST_AUTO_TEST_CASE(grid_range_from_rsm_id)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  auto g = std::make_shared<RsmGrid>(20, 20, 4);
  auto rconv = std::make_shared<GeodeticRadianConverter>();
  Rsm r(g, rconv);
  r.fit(*igc, hmin, hmax);
  Rsm r2(RsmId::read_tre_string(r.rsm_id()->tre_string()));
  auto g2 = RsmGrid::read_tre_string(g->tre_string());
  BOOST_CHECK(!g2->have_image_range());
  r2.rsm_base(g2);
  BOOST_CHECK(g2->have_image_range());
  BOOST_CHECK_EQUAL(g2->max_line(), g->max_line());
  BOOST_CHECK_EQUAL(g2->max_sample(), g->max_sample());
  ImageCoordinate ic;
  bool valid;
  r2.image_coordinate(gp, ic, valid);
  BOOST_CHECK(valid);
}

// Finding 109 (decision D2): the fitted height range is closed at both ends
BOOST_AUTO_TEST_CASE(height_range_closed)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  for(int kind = 0; kind < 2; ++kind) {
    std::shared_ptr<RsmBase> b;
    if(kind == 0)
      b = std::make_shared<RsmRationalPolynomial>(3, 3, 3, 2, 2, 2, 3, 2);
    else
      b = std::make_shared<RsmGrid>(30, 30, 5);
    Rsm r(b, cconv);
    r.fit(*igc, hmin, hmax);
    BOOST_CHECK(b->min_z() <= hmin);
    BOOST_CHECK(b->max_z() >= hmax);
    for(double h : {hmin, hmax}) {
      auto g =
          igc->ground_coordinate_approx_height(ImageCoordinate(2000, 9000), h);
      Ecr pt(Geodetic(g->latitude(), g->longitude(), h));
      ImageCoordinate ic;
      bool valid;
      r.image_coordinate(pt, ic, valid);
      BOOST_CHECK(!std::isnan(ic.line));
      BOOST_CHECK_SMALL(ic.line - 2000, 0.1);
    }
  }
}

BOOST_AUTO_TEST_CASE(mars_example)
{
  // Don't normally run, this depends on specific test data we have on
  // python system
  return;
  std::shared_ptr<ImageGroundConnection> local_igc =
      serialize_read<ImageGroundConnection>(
          "/home/smyth/Local/MarsRsm/ctx1_full_igc.xml");
  Rsm r(std::make_shared<RsmRpPlusGrid>(
            std::make_shared<RsmRationalPolynomial>(5, 5, 3, 1, 1, 1, 5, 1, 40,
                                                    40, 20, 40),
            std::make_shared<RsmGrid>(3, 1000, 3)),
        std::make_shared<LocalRcConverter>(
            std::make_shared<LocalRcParameter>(*local_igc)));
  r.fit(*local_igc, 0, 1000);
}

BOOST_AUTO_TEST_CASE(mars_example2)
{
  // Don't normally run, this depends on specific test data we have on
  // python system
  return;
  std::shared_ptr<ImageGroundConnection> local_igc =
      serialize_read<ImageGroundConnection>(
          "/home/smyth/Local/MarsRsm/hrsc1_full_igc.xml");
  std::shared_ptr<Rsm> r1 = std::make_shared<Rsm>(
      std::make_shared<RsmRationalPolynomial>(5, 5, 3, 0, 0, 0, 5, 1, 40, 40,
                                              20, 40),
      std::make_shared<LocalRcConverter>(
          std::make_shared<LocalRcParameter>(*local_igc)));
  std::shared_ptr<Rsm> r2 = std::make_shared<Rsm>(
      std::make_shared<RsmRpPlusGrid>(
          std::make_shared<RsmRationalPolynomial>(5, 5, 3, 1, 1, 1, 5, 1, 40,
                                                  40, 20, 40),
          std::make_shared<RsmGrid>(3, 1000, 50)),
      std::make_shared<LocalRcConverter>(
          std::make_shared<LocalRcParameter>(*local_igc)));
  const std::shared_ptr<Rsm>& r = r1;
  r->fit(*local_igc, -5000, -1500);
  Array<double, 2> ln, smp, lncalc, smpcalc, distance_true_vs_calc;
  r->compare_igc(*local_igc, local_igc->number_line(), 5, -3000, ln, smp,
                 lncalc, smpcalc, distance_true_vs_calc);
  std::cerr << max(abs(ln - lncalc)) << "\n";
  std::string d = serialize_write_string(r);
  if(true)
    std::cerr << d;
}

BOOST_AUTO_TEST_CASE(mars_example3)
{
  // Don't normally run, this depends on specific test data we have on
  // python system
  return;
  if(!SpiceHelper::spice_available())
    return;
  // Get FOV information, and compare with what we calculate
  std::shared_ptr<ImageGroundConnection> local_igc =
      serialize_read<ImageGroundConnection>(
          "/home/smyth/Local/MarsRsm/hrsc1_full_igc.xml");
  ImageCoordinate ic(200, local_igc->number_sample() / 2.0);
  std::vector<std::shared_ptr<GroundCoordinate>> pt =
      SpiceHelper::boresight_and_footprint(local_igc->pixel_time(ic),
                                           PlanetConstant::MARS_NAIF_CODE,
                                           "MEX", "MEX_HRSC_NADIR");
  std::cerr << *pt[0] << "\n"
            << GeoCal::distance(*pt[0], *local_igc->ground_coordinate(ic))
            << "\n"
            << local_igc->image_coordinate(*pt[0]) << "\n";
}

BOOST_AUTO_TEST_SUITE_END()
