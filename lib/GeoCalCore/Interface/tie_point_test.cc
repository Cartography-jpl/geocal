#include "unit_test_support.h"
#include "tie_point.h"
#include "ecr.h"
#include "geodetic.h"
#include "igc_array.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "simple_dem.h"
#include "ibis_file.h"
#include "igc_collection_orbit_data.h"
#include "orbit_offset_correction.h"
#include "quaternion_camera.h"
#include "geocal_thread_pool.h"
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tie_point, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  TiePoint tp(5);
  tp.ground_location(std::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, std::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  BOOST_CHECK_EQUAL(tp.id(), 10);
  BOOST_CHECK(tp.is_gcp());
  BOOST_CHECK(distance(*tp.ground_location(), Ecr(1, 2, 3)) < 0.1);
  BOOST_CHECK_EQUAL(tp.number_image(), 5);
  BOOST_CHECK_EQUAL(tp.number_image_location(), 2);
  BOOST_CHECK(!tp.image_coordinate(0));
  BOOST_CHECK(*tp.image_coordinate(1) == ImageCoordinate(3, 4));
  BOOST_CHECK(*tp.image_coordinate(3) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp.line_sigma(3), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(tp.line_sigma(1), 0.25, 1e-4);
  BOOST_CHECK_CLOSE(tp.sample_sigma(3), 0.3, 1e-4);
  BOOST_CHECK_CLOSE(tp.sample_sigma(1), 0.35, 1e-4);
}

BOOST_AUTO_TEST_CASE(tiepoint_collection_test)
{
  TiePointCollection tpcol;
  TiePoint tp(5);
  tp.ground_location(std::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, std::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  tpcol.push_back(std::make_shared<TiePoint>(tp));
  tp.id(11);
  tpcol.push_back(std::make_shared<TiePoint>(tp));
  tp.id(12);
  tp.is_gcp(false);
  tpcol.push_back(std::make_shared<TiePoint>(tp));
  BOOST_CHECK_EQUAL(static_cast<int>(tpcol.size()), 3);
  BOOST_CHECK_EQUAL(tpcol.number_gcp(), 2);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<TiePoint> tp = std::make_shared<TiePoint>(5);
  tp->ground_location(std::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp->id(10);
  tp->is_gcp(true);
  tp->image_coordinate(3, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp->image_coordinate(1, std::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  std::string d = serialize_write_string(tp);
  if(false)
    std::cerr << d;
  std::shared_ptr<TiePoint> tp2 = serialize_read_string<TiePoint>(d);
  BOOST_CHECK_EQUAL(tp2->id(), 10);
  BOOST_CHECK(tp2->is_gcp());
  BOOST_CHECK(distance(*tp2->ground_location(), Ecr(1, 2, 3)) < 0.1);
  BOOST_CHECK_EQUAL(tp2->number_image(), 5);
  BOOST_CHECK_EQUAL(tp2->number_image_location(), 2);
  BOOST_CHECK(!tp2->image_coordinate(0));
  BOOST_CHECK(*tp2->image_coordinate(1) == ImageCoordinate(3, 4));
  BOOST_CHECK(*tp2->image_coordinate(3) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp2->line_sigma(3), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(tp2->line_sigma(1), 0.25, 1e-4);
  BOOST_CHECK_CLOSE(tp2->sample_sigma(3), 0.3, 1e-4);
  BOOST_CHECK_CLOSE(tp2->sample_sigma(1), 0.35, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_coll)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<TiePointCollection> tpcol =
      std::make_shared<TiePointCollection>();
  TiePoint tp(5);
  tp.ground_location(std::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, std::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  tpcol->push_back(std::make_shared<TiePoint>(tp));
  tp.id(11);
  tpcol->push_back(std::make_shared<TiePoint>(tp));
  tp.id(12);
  tp.is_gcp(false);
  tpcol->push_back(std::make_shared<TiePoint>(tp));
  std::string d = serialize_write_string(tpcol);
  if(false)
    std::cerr << d;
  std::shared_ptr<TiePointCollection> tpcol2 =
      serialize_read_string<TiePointCollection>(d);
  BOOST_CHECK_EQUAL(static_cast<int>(tpcol2->size()), 3);
  BOOST_CHECK_EQUAL(tpcol2->number_gcp(), 2);
}

namespace {
std::shared_ptr<IgcArray> two_image_igc()
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::vector<std::shared_ptr<ImageGroundConnection>> igcv;
  for(int i = 0; i < 2; ++i) {
    std::shared_ptr<OrbitData> od = orb.orbit_data(tmin + 10.0 * i);
    std::shared_ptr<RasterImage> img(new ConstantRasterImage(
        cam->number_line(0), cam->number_sample(0), 10));
    igcv.emplace_back(
        std::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img));
  }
  return std::make_shared<IgcArray>(igcv);
}
}

BOOST_AUTO_TEST_CASE(copy_and_assign)
{
  TiePoint tp(3);
  tp.ground_location(std::make_shared<Geodetic>(10, 20, 30));
  tp.id(7);
  tp.is_gcp(true);
  tp.image_coordinate(2, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  TiePoint tp2(tp);
  BOOST_CHECK_EQUAL(tp2.id(), 7);
  BOOST_CHECK(tp2.is_gcp());
  BOOST_CHECK_EQUAL(tp2.number_image(), 3);
  BOOST_CHECK(!tp2.image_coordinate(0));
  BOOST_CHECK(*tp2.image_coordinate(2) == ImageCoordinate(1, 2));
  // Deep copy: changing the original doesn't change the copy
  BOOST_CHECK(tp2.image_coordinate(2) != tp.image_coordinate(2));
  tp.image_coordinate(2, std::make_shared<ImageCoordinate>(5, 6), 0.5, 0.6);
  BOOST_CHECK(*tp2.image_coordinate(2) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp2.line_sigma(2), 0.2, 1e-8);
  // Ground location is copied (as cartesian fixed)
  BOOST_CHECK(distance(*tp2.ground_location(), Geodetic(10, 20, 30)) < 1e-4);
  BOOST_CHECK(tp2.ground_location() != tp.ground_location());
  // Assignment
  TiePoint tp3(1);
  tp3.ground_location(std::make_shared<Geodetic>(0, 0, 0));
  tp3 = tp;
  BOOST_CHECK_EQUAL(tp3.id(), 7);
  BOOST_CHECK_EQUAL(tp3.number_image(), 3);
  BOOST_CHECK(*tp3.image_coordinate(2) == ImageCoordinate(5, 6));
  BOOST_CHECK_CLOSE(tp3.sample_sigma(2), 0.6, 1e-8);
  BOOST_CHECK(!tp3.image_coordinate(1));
  // Assignment leaves nothing of the old value: tp4 has a coordinate for
  // image 0, tp doesn't.
  TiePoint tp4(3);
  tp4.image_coordinate(0, std::make_shared<ImageCoordinate>(8, 9));
  tp4 = tp;
  BOOST_CHECK(!tp4.image_coordinate(0));
  tp4 = *&tp4; // Self assignment
  BOOST_CHECK(*tp4.image_coordinate(2) == ImageCoordinate(5, 6));
  // A tie point with no ground location yet can be copied and assigned
  // (this was a null pointer dereference).
  TiePoint tp5(2);
  TiePoint tp6(tp5); // NOLINT(performance-unnecessary-copy-initialization)
  BOOST_CHECK(!tp6.ground_location());
  BOOST_CHECK_EQUAL(tp6.number_image(), 2);
  tp4 = tp5;
  BOOST_CHECK(!tp4.ground_location());
  BOOST_CHECK_EQUAL(tp4.number_image(), 2);
  BOOST_CHECK_THROW(TiePoint(-1), Exception);
  // Range check
  BOOST_CHECK_THROW(tp.image_coordinate(3), Exception);
  BOOST_CHECK_THROW(tp.line_sigma(-1), Exception);
  BOOST_CHECK_THROW(tp.sample_sigma(3), Exception);
  BOOST_CHECK_THROW(
      tp.image_coordinate(3, std::make_shared<ImageCoordinate>(1, 1)),
      Exception);
}

BOOST_AUTO_TEST_CASE(print)
{
  TiePoint tp(2);
  std::ostringstream os0;
  tp.id(3);
  tp.is_gcp(false);
  tp.image_coordinate(1, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  // No ground location
  tp.print(os0);
  BOOST_CHECK(os0.str().contains("Ground location: None"));
  BOOST_CHECK(os0.str().contains("Is GCP:          False"));
  BOOST_CHECK(os0.str().contains("None"));
  tp.ground_location(std::make_shared<Geodetic>(10, 20, 30));
  tp.is_gcp(true);
  std::ostringstream os;
  os << tp;
  BOOST_CHECK(os.str().contains("Is GCP:          True"));
  BOOST_CHECK(os.str().contains("Id:              3"));
  BOOST_CHECK(os.str().contains("0.2"));
  BOOST_CHECK(!os.str().contains("Ground location: None"));
  TiePointCollection col;
  col.push_back(std::make_shared<TiePoint>(tp));
  std::ostringstream os2;
  os2 << col;
  BOOST_CHECK(os2.str().contains("Total number tp: 1"));
  BOOST_CHECK(os2.str().contains("Number GCPs:     1"));
}

BOOST_AUTO_TEST_CASE(ic_arrays)
{
  TiePoint tp(3);
  tp.ground_location(std::make_shared<Geodetic>(10, 20, 30));
  tp.image_coordinate(0, std::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(2, std::make_shared<ImageCoordinate>(3, 4), 0.4, 0.5);
  blitz::Array<double, 2> ic = tp.ic();
  BOOST_CHECK_EQUAL(ic.rows(), 2);
  BOOST_CHECK_EQUAL(ic.cols(), 3);
  BOOST_CHECK_EQUAL(ic(0, 0), 1.0);
  BOOST_CHECK_EQUAL(ic(1, 0), 2.0);
  BOOST_CHECK(std::isnan(ic(0, 1)));
  BOOST_CHECK(std::isnan(ic(1, 1)));
  BOOST_CHECK_EQUAL(ic(0, 2), 3.0);
  BOOST_CHECK_EQUAL(ic(1, 2), 4.0);
  blitz::Array<double, 2> sig = tp.ic_sigma();
  BOOST_CHECK_EQUAL(sig(0, 0), 0.2);
  BOOST_CHECK_EQUAL(sig(1, 0), 0.3);
  BOOST_CHECK(std::isnan(sig(0, 1)));
  BOOST_CHECK_EQUAL(sig(0, 2), 0.4);
  BOOST_CHECK_EQUAL(sig(1, 2), 0.5);
}

BOOST_AUTO_TEST_CASE(ic_pred_and_diff)
{
  std::shared_ptr<IgcArray> igccol = two_image_igc();
  // A ground point seen in image 0 at (0, 700) and image 1 at (0, 800)
  std::shared_ptr<GroundCoordinate> gc =
      igccol->ground_coordinate(0, ImageCoordinate(0, 700));
  ImageCoordinate ic1 = igccol->image_coordinate(1, *gc);
  TiePoint tp(2);
  tp.ground_location(gc);
  tp.image_coordinate(0, std::make_shared<ImageCoordinate>(0.5, 701.0));
  blitz::Array<double, 2> pred = tp.ic_pred(*igccol);
  BOOST_CHECK_SMALL(pred(0, 0) - 0.0, 1e-3);
  BOOST_CHECK_SMALL(pred(1, 0) - 700.0, 1e-3);
  // image 1 has no observation, so is NaN
  BOOST_CHECK(std::isnan(pred(0, 1)));
  // Difference is observed - predicted
  blitz::Array<double, 2> diff = tp.ic_diff(*igccol);
  BOOST_CHECK_SMALL(diff(0, 0) - 0.5, 1e-3);
  BOOST_CHECK_SMALL(diff(1, 0) - 1.0, 1e-3);
  BOOST_CHECK(std::isnan(diff(0, 1)));
  // Now with an observation in image 1 at the predicted location
  tp.image_coordinate(1, std::make_shared<ImageCoordinate>(ic1));
  diff.reference(tp.ic_diff(*igccol));
  BOOST_CHECK_SMALL(diff(0, 1), 1e-8);
  BOOST_CHECK_SMALL(diff(1, 1), 1e-8);
  // With no ground location these raise (finding 155: a null pointer
  // dereference)
  TiePoint tp2(2);
  tp2.image_coordinate(0, std::make_shared<ImageCoordinate>(0.5, 701.0));
  BOOST_CHECK_THROW(tp2.ic_pred(*igccol), Exception);
  BOOST_CHECK_THROW(tp2.ic_diff(*igccol), Exception);
}

namespace {
// A frame camera collection with parameters (an attitude correction per
// image), and tie points seen in several of its images.
struct BatchData {
  std::shared_ptr<IgcCollectionOrbitData> igccol;
  TiePointCollection tpcol;
  std::vector<std::shared_ptr<GroundCoordinate>> gp;
};

BatchData batch_data()
{
  BatchData d;
  Time tmin = Time::parse_time("1998-06-30T10:51:28.32Z");
  auto orb = std::make_shared<OrbitOffsetCorrection>(
      std::make_shared<KeplerOrbit>(tmin, tmin + 1000));
  auto cam = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648, 1.0 / 2500000,
      1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
      QuaternionCamera::LINE_IS_Y);
  d.igccol = std::make_shared<IgcCollectionOrbitData>(
      orb, cam, std::make_shared<SimpleDem>());
  const int nimg = 6;
  for(int i = 0; i < nimg; ++i) {
    Time tm = tmin + 0.2 * i;
    d.igccol->add_image(std::shared_ptr<RasterImage>(), tm,
                        "Image " + std::to_string(i));
    orb->insert_attitude_time_point(tm);
  }
  blitz::Array<double, 1> p = d.igccol->parameter_subset();
  // Attitude and position corrections start at 0; the camera parameters
  // are changed only a little.
  for(int i = 0; i < p.rows(); ++i)
    p(i) = (p(i) == 0 ? 0.5 * std::sin(i + 1.0)
                      : p(i) * (1 + 1e-5 * std::sin(i + 1.0)));
  d.igccol->parameter_subset(p);
  int k = 0;
  for(int ln = 200; ln < 3300; ln += 500)
    for(int smp = 200; smp < 3600; smp += 500, ++k) {
      std::shared_ptr<GroundCoordinate> gc =
          d.igccol->ground_coordinate(2, ImageCoordinate(ln, smp));
      auto tp = std::make_shared<TiePoint>(nimg);
      tp->ground_location(gc);
      // Every third tie point is missing image 1, and the sigmas vary.
      for(int i = 0; i < nimg; ++i)
        if(!(i == 1 && k % 3 == 0)) {
          ImageCoordinate ic = d.igccol->image_coordinate(i, *gc);
          tp->image_coordinate(
              i,
              std::make_shared<ImageCoordinate>(ic.line + 0.1 * (k % 5),
                                                ic.sample - 0.07 * (i + 1)),
              0.05 + 0.01 * i, 0.04 + 0.01 * (k % 4));
        }
      d.tpcol.push_back(tp);
      d.gp.push_back(gc->convert_to_cf());
    }
  return d;
}
} // namespace

BOOST_AUTO_TEST_CASE(collinearity_batch)
{
  BatchData d = batch_data();
  const IgcCollection& igccol = *d.igccol;
  int nloc = d.tpcol.number_image_location();
  BOOST_CHECK(nloc > 100);
  // The residuals and jacobians one location at a time.
  blitz::Array<double, 1> res_expect(2 * nloc);
  d.igccol->add_identity_gradient();
  int ncol = igccol.parameter_subset().rows() + 3;
  BOOST_CHECK(ncol > 3);
  blitz::Array<double, 3> jac_expect(nloc, 2, ncol);
  int k = 0;
  for(std::size_t i = 0; i < d.tpcol.size(); ++i) {
    const TiePoint& tp = *d.tpcol[i];
    for(int j = 0; j < tp.number_image(); ++j)
      if(tp.image_coordinate(j)) {
        blitz::Array<double, 1> r =
            igccol.collinearity_residual(j, *d.gp[i], *tp.image_coordinate(j));
        res_expect(2 * k) = r(0) * (1.0 / tp.line_sigma(j));
        res_expect(2 * k + 1) = r(1) * (1.0 / tp.sample_sigma(j));
        blitz::Array<double, 2> jac = igccol.collinearity_residual_jacobian(
            j, *d.gp[i], *tp.image_coordinate(j));
        jac_expect(k, 0, blitz::Range::all()) =
            jac(0, blitz::Range::all()) * (1.0 / tp.line_sigma(j));
        jac_expect(k, 1, blitz::Range::all()) =
            jac(1, blitz::Range::all()) * (1.0 / tp.sample_sigma(j));
        ++k;
      }
  }
  BOOST_CHECK_EQUAL(k, nloc);
  BOOST_CHECK(d.igccol->thread_safety() == ThreadSafety::THREAD_SAFE);
  ThreadPool::thread_pool().number_thread(4);
  std::uint64_t nserial = ThreadPool::serial_run_count();
  // The same in one task and in several, exactly.
  for(int ntask : {1, 3, -1}) {
    BOOST_TEST_MESSAGE("Number_task " << ntask);
    blitz::Array<double, 1> res =
        d.tpcol.collinearity_residual(igccol, d.gp, ntask);
    BOOST_CHECK(blitz::all(res == res_expect));
    blitz::Array<double, 3> jac =
        d.tpcol.collinearity_residual_jacobian(igccol, d.gp, ntask);
    BOOST_CHECK(jac.extent(0) == nloc && jac.extent(2) == ncol);
    BOOST_CHECK(blitz::all(jac == jac_expect));
  }
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial);
  // Geodetic isn't marked thread safe, so this runs serially, counted,
  // with the same answer (to round off: the residual goes through the
  // geodetic coordinates).
  std::vector<std::shared_ptr<GroundCoordinate>> gp_geod;
  gp_geod.reserve(d.gp.size());
  for(const auto& g : d.gp)
    gp_geod.push_back(std::make_shared<Geodetic>(*g));
  blitz::Array<double, 1> res =
      d.tpcol.collinearity_residual(igccol, gp_geod, 3);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial + 1);
  BOOST_CHECK(blitz::max(blitz::abs(res - res_expect)) < 1e-3);
  // One entry per tie point.
  std::vector<std::shared_ptr<GroundCoordinate>> gp_short(d.gp.begin(),
                                                          d.gp.end() - 1);
  BOOST_CHECK_THROW(d.tpcol.collinearity_residual(igccol, gp_short), Exception);
  ThreadPool::thread_pool().number_thread(ThreadPool::default_number_thread);
}

BOOST_AUTO_TEST_CASE(collinearity_batch_failure)
{
  // A location the connection can't do gets a residual of 0, and a
  // jacobian of 0 for ImageGroundConnectionFailed.
  class FailIgc : public OrbitDataImageGroundConnection {
  public:
    // ImageGroundConnection is a virtual base, so this class constructs it.
    FailIgc(const std::shared_ptr<OrbitData>& Od,
            const std::shared_ptr<Camera>& Cam, const std::shared_ptr<Dem>& D,
            const std::shared_ptr<RasterImage>& Img)
      : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                              ""),
        OrbitDataImageGroundConnection(Od, Cam, D, Img)
    {
    }
    blitz::Array<double, 1>
    collinearity_residual(const GroundCoordinate& Gc,
                          const ImageCoordinate& Ic_actual) const override
    {
      if(Ic_actual.line > 100)
        throw ImageGroundConnectionFailed();
      return OrbitDataImageGroundConnection::collinearity_residual(Gc,
                                                                   Ic_actual);
    }
    blitz::Array<double, 2> collinearity_residual_jacobian(
        const GroundCoordinate& Gc,
        const ImageCoordinate& Ic_actual) const override
    {
      if(Ic_actual.line > 100)
        throw ImageGroundConnectionFailed();
      return OrbitDataImageGroundConnection::collinearity_residual_jacobian(
          Gc, Ic_actual);
    }
  };
  std::shared_ptr<IgcArray> two = two_image_igc();
  std::vector<std::shared_ptr<ImageGroundConnection>> igcv;
  for(int i = 0; i < 2; ++i) {
    auto igc = std::dynamic_pointer_cast<OrbitDataImageGroundConnection>(
        two->image_ground_connection(i));
    igcv.push_back(std::make_shared<FailIgc>(igc->orbit_data(), igc->camera(),
                                             igc->dem_ptr(), igc->image()));
  }
  IgcArray igccol(igcv);
  TiePointCollection tpcol;
  std::vector<std::shared_ptr<GroundCoordinate>> gp;
  for(double ln : {10.0, 500.0}) {
    std::shared_ptr<GroundCoordinate> gc =
        igccol.ground_coordinate(0, ImageCoordinate(ln, 700));
    auto tp = std::make_shared<TiePoint>(2);
    tp->ground_location(gc);
    tp->image_coordinate(0, std::make_shared<ImageCoordinate>(ln, 701));
    tpcol.push_back(tp);
    gp.push_back(gc);
  }
  blitz::Array<double, 1> res = tpcol.collinearity_residual(igccol, gp);
  BOOST_CHECK_EQUAL(res.rows(), 4);
  BOOST_CHECK(std::abs(res(1)) > 1);
  BOOST_CHECK_EQUAL(res(2), 0.0);
  BOOST_CHECK_EQUAL(res(3), 0.0);
  igccol.add_identity_gradient();
  blitz::Array<double, 3> jac =
      tpcol.collinearity_residual_jacobian(igccol, gp);
  BOOST_CHECK(
      blitz::any(jac(0, blitz::Range::all(), blitz::Range::all()) != 0));
  BOOST_CHECK(
      blitz::all(jac(1, blitz::Range::all(), blitz::Range::all()) == 0));
  // A null tie point throws, rather than crashing.
  tpcol.push_back(std::shared_ptr<TiePoint>());
  gp.push_back(gp[0]);
  BOOST_CHECK_THROW(tpcol.collinearity_residual(igccol, gp), Exception);
}

BOOST_AUTO_TEST_CASE(data_array)
{
  TiePointCollection col;
  for(int i = 0; i < 3; ++i) {
    std::shared_ptr<TiePoint> tp = std::make_shared<TiePoint>(2);
    tp->id(i + 1);
    tp->is_gcp(i == 0);
    tp->ground_location(
        std::make_shared<Geodetic>(10.0 + i, 20.0 + 2 * i, 30.0 * i));
    if(i != 1)
      tp->image_coordinate(1, std::make_shared<ImageCoordinate>(i, i + 0.5),
                           0.1 * (i + 1), 0.2 * (i + 1));
    col.push_back(tp);
  }
  blitz::Array<double, 2> d = col.data_array(std::shared_ptr<RasterImage>());
  BOOST_CHECK_EQUAL(d.rows(), 3);
  BOOST_CHECK_EQUAL(d.cols(), 5 + 2 * 4);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_EQUAL(d(i, 0), i + 1);
    BOOST_CHECK_EQUAL(d(i, 1), i == 0 ? 1.0 : 0.0);
    BOOST_CHECK_CLOSE(d(i, 2), 20.0 + 2 * i, 1e-6);
    BOOST_CHECK_CLOSE(d(i, 3), 10.0 + i, 1e-6);
    BOOST_CHECK_SMALL(d(i, 4) - 30.0 * i, 1e-4);
    // Image 0 never has an observation
    for(int k = 5; k < 9; ++k)
      BOOST_CHECK(std::isnan(d(i, k)));
  }
  BOOST_CHECK_EQUAL(d(0, 9), 0.0);
  BOOST_CHECK_EQUAL(d(0, 10), 0.5);
  BOOST_CHECK_CLOSE(d(0, 11), 0.1, 1e-8);
  BOOST_CHECK_CLOSE(d(0, 12), 0.2, 1e-8);
  BOOST_CHECK(std::isnan(d(1, 9)));
  BOOST_CHECK_EQUAL(d(2, 9), 2.0);
  BOOST_CHECK_CLOSE(d(2, 11), 0.3, 1e-8);
  // With a reference image, we get the line and sample in it. The
  // image is 0.5 degree pixels, with the ulc at (19, 14).
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 19,
             14, 29, 9, 20, 10);
  std::shared_ptr<RasterImage> ref(new MemoryRasterImage(mi));
  blitz::Array<double, 2> d2 = col.data_array(ref);
  BOOST_CHECK_EQUAL(d2.cols(), 7 + 2 * 4);
  // point 0 is at lon 20, lat 10. Pixel centers are at +0.25, so
  // sample = (20 - 19) / 0.5 - 0.5 = 1.5, line = (14 - 10) / 0.5 - 0.5 = 7.5
  BOOST_CHECK_CLOSE(d2(0, 5), 7.5, 1e-6);
  BOOST_CHECK_CLOSE(d2(0, 6), 1.5, 1e-6);
  BOOST_CHECK_EQUAL(d2(0, 11), 0.0);
  BOOST_CHECK_EQUAL(d2(0, 12), 0.5);
  // The other columns are the same
  for(int i = 0; i < 3; ++i)
    for(int k = 0; k < 5; ++k)
      BOOST_CHECK_EQUAL(d2(i, k), d(i, k));
}

BOOST_AUTO_TEST_CASE(data_array_image_counts)
{
  // Bug hunt finding 185: the image count came from the first tie point,
  // so a later tie point's extra images were dropped.
  TiePointCollection col;
  auto tp1 = std::make_shared<TiePoint>(2);
  tp1->image_coordinate(0, std::make_shared<ImageCoordinate>(10, 20));
  auto tp2 = std::make_shared<TiePoint>(3);
  tp2->image_coordinate(0, std::make_shared<ImageCoordinate>(11, 21));
  tp2->image_coordinate(2, std::make_shared<ImageCoordinate>(12, 22));
  col.push_back(tp1);
  col.push_back(tp2);
  blitz::Array<double, 2> d = col.data_array(std::shared_ptr<RasterImage>());
  BOOST_REQUIRE_EQUAL(d.cols(), 5 + 3 * 4);
  BOOST_CHECK_EQUAL(d(1, 5 + 2 * 4), 12.0);
  BOOST_CHECK_EQUAL(d(1, 5 + 2 * 4 + 1), 22.0);
  // The first tie point has no third image
  for(int k = 5 + 2 * 4; k < 5 + 3 * 4; ++k)
    BOOST_CHECK(std::isnan(d(0, k)));
  BOOST_CHECK_EQUAL(d(0, 5), 10.0);
}

BOOST_AUTO_TEST_CASE(ibis_file)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(4, "DOUB");
  {
    IbisFile f("test_out/tie_point_grid.img", 3, fmt);
    // newline, newsamp, oldline, oldsamp. These are 1 based (vicar).
    std::array<std::array<double, 4>, 3> v = {
        {{1, 1, 11, 12}, {5, 10, 21, 22}, {3, 4, 31.5, 32.5}}};
    for(std::size_t i = 0; i < 3; ++i)
      for(int j = 0; j < 4; ++j)
        f.column<VicarDouble>(j).data[i] = v[i][static_cast<std::size_t>(j)];
    f.close();
  }
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 19,
             14, 29, 9, 20, 10);
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(mi));
  TiePointCollection col;
  col.add_ibis_file("test_out/tie_point_grid.img", img, std::shared_ptr<Dem>());
  BOOST_CHECK_EQUAL(static_cast<int>(col.size()), 3);
  BOOST_CHECK_EQUAL(col.number_gcp(), 3);
  BOOST_CHECK_EQUAL(col[0]->id(), 1);
  BOOST_CHECK_EQUAL(col[2]->id(), 3);
  BOOST_CHECK_EQUAL(col[0]->number_image(), 1);
  // Vicar line 1, sample 1 is the center of the ulc pixel, which is
  // at lon 19.25, lat 13.75
  Geodetic g0(*col[0]->ground_location());
  BOOST_CHECK_CLOSE(g0.longitude(), 19.25, 1e-6);
  BOOST_CHECK_CLOSE(g0.latitude(), 13.75, 1e-6);
  // Old coordinates are converted from vicar to 0 based
  BOOST_CHECK(*col[0]->image_coordinate(0) == ImageCoordinate(10, 11));
  BOOST_CHECK(*col[1]->image_coordinate(0) == ImageCoordinate(20, 21));
  BOOST_CHECK(*col[2]->image_coordinate(0) == ImageCoordinate(30.5, 31.5));
  // line 5, sample 10 is 0 based (4, 9): lon 19 + 9.5 * 0.5, lat 14 - 4.5 * 0.5
  Geodetic g1(*col[1]->ground_location());
  BOOST_CHECK_CLOSE(g1.longitude(), 23.75, 1e-6);
  BOOST_CHECK_CLOSE(g1.latitude(), 11.75, 1e-6);
  // With a Dem the height comes from the Dem
  TiePointCollection col2;
  col2.add_ibis_file("test_out/tie_point_grid.img", img,
                     std::make_shared<SimpleDem>(100.0));
  BOOST_CHECK_EQUAL(static_cast<int>(col2.size()), 3);
  BOOST_CHECK_CLOSE(
      Geodetic(*col2[1]->ground_location()).height_reference_surface(), 100.0,
      1e-6);
  BOOST_CHECK_CLOSE(Geodetic(*col2[1]->ground_location()).longitude(), 23.75,
                    1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
