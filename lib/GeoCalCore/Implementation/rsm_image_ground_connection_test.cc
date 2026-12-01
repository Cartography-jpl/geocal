#include "unit_test_support.h"
#include "rsm_image_ground_connection.h"
#include "geodetic.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "ecr.h"
#include "rsm_fixture.h"
#include "rsm_adjustable_parameter_a.h"
#include "raster_image_multi_band_variable.h"
#include "geocal_rpc.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(rsm_image_ground_connection, RsmFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<Dem> dem = std::make_shared<SimpleDem>(1017);
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  std::shared_ptr<Rsm> local_rsm = std::make_shared<Rsm>(rp_from_rpc, cconv);
  RsmImageGroundConnection ig(local_rsm, dem, img);
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(ig.image_coordinate(g), ic_expect);
  BOOST_CHECK_CLOSE(ig.resolution_meter(ic_expect), 0.79234757774130682, 1e-4);
  std::shared_ptr<GroundCoordinate> gcalc = ig.ground_coordinate(ic_expect);
  BOOST_CHECK(distance(*gcalc, g) < 0.1);
  std::shared_ptr<GroundCoordinate> gcalc2 = ig.ground_coordinate_approx_height(
      ic_expect, g.height_reference_surface());
  BOOST_CHECK(distance(*gcalc2, g) < 0.1);
  Ecr ecr(g);
  blitz::Array<double, 2> jac = ig.image_coordinate_jac_cf(ecr);
  ImageCoordinate ic0 = ig.image_coordinate(ecr);
  double eps = 10;
  ImageCoordinate ic2;
  for(int i = 0; i < 3; ++i) {
    ecr.position[static_cast<std::size_t>(i)] += eps;
    ic2 = ig.image_coordinate(ecr);
    ecr.position[static_cast<std::size_t>(i)] -= eps;
    BOOST_CHECK_CLOSE((ic2.line - ic0.line) / eps, jac(0, i), 1e-1);
    BOOST_CHECK_CLOSE((ic2.sample - ic0.sample) / eps, jac(1, i), 1e-1);
  }
}

BOOST_AUTO_TEST_CASE(consistency_with_rpc)
{
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  RsmImageGroundConnection ig(this->rsm, std::make_shared<SimpleDem>(1017),
                              img);
  for(double dlat : {-0.02, -0.01, 0.0})
    for(double dlon : {0.0, 0.04, 0.08}) {
      Geodetic g(gp.latitude() + dlat, gp.longitude() + dlon, 1017);
      ImageCoordinate ic = ig.image_coordinate(g);
      ImageCoordinate ic_rpc = rpc.image_coordinate(g);
      BOOST_CHECK_SMALL(ic.line - ic_rpc.line, 0.01);
      BOOST_CHECK_SMALL(ic.sample - ic_rpc.sample, 0.01);
      bool success;
      ImageCoordinate ic2, ic3;
      ig.image_coordinate_with_status(g, ic2, success);
      BOOST_CHECK(success);
      BOOST_CHECK_EQUAL(ic2, ic);
      ig.image_coordinate_extended(g, ic3, success);
      BOOST_CHECK(success);
      BOOST_CHECK_EQUAL(ic3, ic);
      // Round trip through the Dem version
      std::shared_ptr<GroundCoordinate> g2 = ig.ground_coordinate(ic);
      BOOST_CHECK(distance(g, *g2) < 0.1);
      std::shared_ptr<GroundCoordinate> g3 =
          ig.ground_coordinate_dem(ic, SimpleDem(1017));
      BOOST_CHECK(distance(g, *g3) < 0.1);
    }
}

BOOST_AUTO_TEST_CASE(outside_valid_range)
{
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  RsmImageGroundConnection ig(this->rsm, std::make_shared<SimpleDem>(1017),
                              img);
  // Well outside of the image / RSM valid range
  Geodetic far(gp.latitude() + 1.0, gp.longitude(), 1017);
  BOOST_CHECK_THROW(ig.image_coordinate(far), ImageGroundConnectionFailed);
  bool success = true;
  ImageCoordinate ic;
  ig.image_coordinate_with_status(far, ic, success);
  BOOST_CHECK(!success);
  // The "extended" version still gives an answer, which is the point of it
  ig.image_coordinate_extended(far, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK(!std::isnan(ic.line));
}

BOOST_AUTO_TEST_CASE(look_vector)
{
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  RsmImageGroundConnection ig(this->rsm, std::make_shared<SimpleDem>(1017),
                              img);
  Geodetic g(gp.latitude() - 0.01, gp.longitude() + 0.04, 1017);
  ImageCoordinate ic = ig.image_coordinate(g);
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  ig.cf_look_vector(ic, lv, p);
  BOOST_CHECK(lv.length() > 0);
  // Points along the look vector from the start point are all in the same
  // place in the image, to a small fraction of a pixel. The vector spans
  // the RSM's z range, from its top to its bottom.
  for(double t : {0.1, 0.25, 0.5, 0.9}) {
    Ecr q(p->position[0] + t * lv.look_vector[0],
          p->position[1] + t * lv.look_vector[1],
          p->position[2] + t * lv.look_vector[2]);
    ImageCoordinate icq = ig.image_coordinate(q);
    BOOST_CHECK_SMALL(icq.line - ic.line, 0.2);
    BOOST_CHECK_SMALL(icq.sample - ic.sample, 0.2);
  }
  // The look vector points down, from the top of the z range, as every
  // other connection's does (decision D7b, finding 38: it pointed up)
  Ecr q(p->position[0] + lv.look_vector[0], p->position[1] + lv.look_vector[1],
        p->position[2] + lv.look_vector[2]);
  BOOST_CHECK(q.height_reference_surface() < p->height_reference_surface());
  BOOST_CHECK_CLOSE(p->height_reference_surface(),
                    this->rsm->rsm_base()->max_z(), 1e-3);
  // So a walk along it from the position meets the DEM at the ground point
  std::shared_ptr<CartesianFixed> s = ig.dem().intersect(*p, lv, 1.0);
  BOOST_CHECK(distance(*s, g) < 5.0);
}

BOOST_AUTO_TEST_CASE(print_and_accessors)
{
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  RsmImageGroundConnection ig(this->rsm, std::make_shared<SimpleDem>(1017),
                              img);
  BOOST_CHECK(ig.rsm() == this->rsm);
  std::ostringstream os;
  os << ig;
  BOOST_CHECK(os.str().contains("RsmImageGroundConnection"));
  // No adjustable parameters
  BOOST_CHECK_EQUAL(ig.parameter().rows(), 0);
  BOOST_CHECK_EQUAL(ig.image_coordinate_jac_parm(gp).cols(), 0);
}

BOOST_AUTO_TEST_CASE(multi_band_constructor)
{
  // The constructor taking a multi band image
  std::shared_ptr<RasterImageMultiBand> mb =
      std::make_shared<RasterImageMultiBandVariable>(
          std::vector<std::shared_ptr<RasterImage>>(
              1, std::make_shared<MemoryRasterImage>(100, 300, 0)));
  RsmImageGroundConnection ig(this->rsm, std::make_shared<SimpleDem>(1017), mb,
                              "multi band title");
  BOOST_CHECK_EQUAL(ig.title(), "multi band title");
  BOOST_CHECK(ig.image_multi_band());
  ImageCoordinate ic = ig.image_coordinate(gp);
  BOOST_CHECK_SMALL(ic.line - rpc.image_coordinate(gp).line, 0.01);
}

BOOST_AUTO_TEST_CASE(adjustable_parameters_nested)
{
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  std::shared_ptr<Rsm> r = std::make_shared<Rsm>(rp_from_rpc, cconv);
  RsmImageGroundConnection ig(r, std::make_shared<SimpleDem>(1017), img);
  auto adj = std::make_shared<RsmAdjustableParameterA>(
      *igc, *r->rsm_id(), "Tri", true, false, false);
  r->rsm_adjustable_parameter(adj);
  BOOST_CHECK_EQUAL(ig.parameter().rows(), 20);
  ImageCoordinate ic0 = ig.image_coordinate(gp);
  blitz::Array<double, 1> p(20);
  p = 0;
  p(0) = 2.0;
  p(10) = -1.0;
  ig.parameter(p);
  ImageCoordinate ic1 = ig.image_coordinate(gp);
  BOOST_CHECK_SMALL(ic1.line - ic0.line - 2.0, 1e-6);
  BOOST_CHECK_SMALL(ic1.sample - ic0.sample + 1.0, 1e-6);
  blitz::Array<double, 2> jac = ig.image_coordinate_jac_parm(gp);
  BOOST_CHECK_EQUAL(jac.rows(), 2);
  BOOST_CHECK_EQUAL(jac.cols(), 20);
  // A constant row correction has derivative 1 for line, 0 for sample
  BOOST_CHECK_SMALL(jac(0, 0) - 1.0, 1e-8);
  BOOST_CHECK_SMALL(jac(1, 0), 1e-8);
  BOOST_CHECK_SMALL(jac(1, 10) - 1.0, 1e-8);
  auto pad = ig.parameter_with_derivative();
  BOOST_CHECK_EQUAL(pad.rows(), 20);
  ig.parameter_with_derivative(pad);
  // The parameter setters notify the observers (finding 124)
  CountObserver<ImageGroundConnection> c;
  ig.add_observer(c);
  ig.parameter(p);
  BOOST_CHECK_EQUAL(c.count, 1);
  ig.parameter_with_derivative(pad);
  BOOST_CHECK_EQUAL(c.count, 2);
  ig.dem(std::make_shared<SimpleDem>(1000));
  BOOST_CHECK_EQUAL(c.count, 3);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Dem> dem = std::make_shared<SimpleDem>(1017);
  std::shared_ptr<RasterImage> img =
      std::make_shared<MemoryRasterImage>(100, 300, 0);
  std::shared_ptr<Rsm> local_rsm = std::make_shared<Rsm>(rp_from_rpc, cconv);
  std::shared_ptr<RsmImageGroundConnection> ig =
      std::make_shared<RsmImageGroundConnection>(local_rsm, dem, img);
  std::string d = serialize_write_string(ig);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmImageGroundConnection> igr =
      serialize_read_string<RsmImageGroundConnection>(d);
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(igr->image_coordinate(g), ic_expect);
  BOOST_CHECK_CLOSE(igr->resolution_meter(ic_expect), 0.79234757774130682,
                    1e-4);
}

BOOST_AUTO_TEST_CASE(size_without_image)
{
  // Finding 210: without an image the size comes from the Rsm (it was
  // 0 x 0, and Rpc::generate_rpc failed with a NaN message).
  auto dem = std::make_shared<SimpleDem>(1017);
  RsmImageGroundConnection ig(rsm, dem, std::shared_ptr<RasterImage>());
  // FULLR and FULLC of the RsmId
  BOOST_CHECK(rsm->rsm_id()->full_number_line().has_value());
  BOOST_CHECK_EQUAL(ig.number_line(),
                    rsm->rsm_id()->full_number_line().value_or(-1));
  BOOST_CHECK_EQUAL(ig.number_sample(),
                    rsm->rsm_id()->full_number_sample().value_or(-1));
  rsm->rsm_id()->full_number_line(1234);
  rsm->rsm_id()->full_number_sample(2345);
  BOOST_CHECK_EQUAL(ig.number_line(), 1234);
  BOOST_CHECK_EQUAL(ig.number_sample(), 2345);
  rsm->rsm_id()->full_number_line(rp_from_rpc->max_line() + 1);
  rsm->rsm_id()->full_number_sample(rp_from_rpc->max_sample() + 1);
  // An image's size comes first
  RsmImageGroundConnection ig_img(
      rsm, dem, std::make_shared<MemoryRasterImage>(100, 300, 0));
  BOOST_CHECK_EQUAL(ig_img.number_line(), 100);
  BOOST_CHECK_EQUAL(ig_img.number_sample(), 300);
  // Without FULLR and FULLC, the RsmBase's image range
  auto rsm2 = std::make_shared<Rsm>(rp_from_rpc, cconv);
  rsm2->rsm_id()->full_number_line(std::nullopt);
  rsm2->rsm_id()->full_number_sample(std::nullopt);
  RsmImageGroundConnection ig2(rsm2, dem, std::shared_ptr<RasterImage>());
  BOOST_CHECK_EQUAL(ig2.number_line(), rp_from_rpc->max_line() + 1);
  BOOST_CHECK_EQUAL(ig2.number_sample(), rp_from_rpc->max_sample() + 1);
  BOOST_CHECK(ig2.number_line() > 1 && ig2.number_sample() > 1);
  // So an RPC can be generated from it
  Rpc r = Rpc::generate_rpc(ig, rpc.height_offset - rpc.height_scale,
                            rpc.height_offset + rpc.height_scale);
  BOOST_CHECK_EQUAL(r.line_offset, std::floor(ig.number_line() / 2.0 + 0.5));
  ImageCoordinate ic(ig.number_line() / 3.0, ig.number_sample() / 4.0);
  std::shared_ptr<GroundCoordinate> g = ig.ground_coordinate(ic);
  ImageCoordinate ic2 = r.image_coordinate(*g);
  BOOST_CHECK_SMALL(ic2.line - ic.line, 0.1);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 0.1);
}

BOOST_AUTO_TEST_SUITE_END()
