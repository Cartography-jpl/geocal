#include <memory>
#include "unit_test_support.h"
#include "igc_collection.h"
#include "igc_array.h"
#include "orbit_data_image_ground_connection.h"
#include "orbit_offset_correction.h"
#include "constant_raster_image.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "ecr.h"
#include <array>

using namespace GeoCal;
using namespace blitz;

namespace {
// Minimal IgcCollection, to test the default behavior of the base class
class MinimalCollection : public IgcCollection {
public:
  explicit MinimalCollection(
      const std::vector<std::shared_ptr<ImageGroundConnection>>& V)
    : v(V)
  {
  }
  int number_image() const override { return static_cast<int>(v.size()); }
  std::shared_ptr<ImageGroundConnection>
  image_ground_connection(int I) const override
  {
    range_check(I, 0, number_image());
    return v[static_cast<std::size_t>(I)];
  }
  std::shared_ptr<IgcCollection>
  subset(const std::vector<int>& Index_set) const override
  {
    std::vector<std::shared_ptr<ImageGroundConnection>> r;
    r.reserve(Index_set.size());
    for(int i : Index_set)
      r.push_back(v[static_cast<std::size_t>(i)]);
    return std::make_shared<MinimalCollection>(r);
  }
  std::vector<std::shared_ptr<ImageGroundConnection>> v;
};

// ImageGroundConnection with two parameters, a line and sample shift.
class ShiftIgc : public virtual ImageGroundConnection {
public:
  explicit ShiftIgc(double Lat0)
    : ImageGroundConnection(std::make_shared<SimpleDem>(0.0),
                            std::shared_ptr<RasterImage>(),
                            std::shared_ptr<RasterImageMultiBand>(), "Shift"),
      lat0(Lat0)
  {
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    return D.surface_point(
        Geodetic(lat0 - 1e-3 * (Ic.line - pl), 20 + 1e-3 * (Ic.sample - ps)));
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    Geodetic g(Gc);
    return ImageCoordinate((lat0 - g.latitude()) / 1e-3 + pl,
                           (g.longitude() - 20) / 1e-3 + ps);
  }
  Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& UNUSED(Gc)) const override
  {
    Array<double, 2> res(2, 2);
    res = 1, 0, 0, 1;
    return res;
  }
  Array<double, 1> parameter() const override
  {
    Array<double, 1> res(2);
    res = pl, ps;
    return res;
  }
  void parameter(const Array<double, 1>& P) override
  {
    pl = P(0);
    ps = P(1);
  }
  double lat0;
  double pl = 0, ps = 0;
};

class IgcCollectionFixture : public GlobalFixture {
public:
  IgcCollectionFixture()
  {
    tmin = Time::parse_time("2003-01-01T11:11:00Z");
    cam = std::make_shared<SimpleCamera>();
    dem = std::make_shared<SimpleDem>(100);
    for(int i = 0; i < 2; ++i) {
      orb[static_cast<std::size_t>(i)] =
          std::make_shared<OrbitOffsetCorrection>(
              std::make_shared<KeplerOrbit>());
      Time t = tmin + 10.0 * i;
      orb[static_cast<std::size_t>(i)]->insert_attitude_time_point(t);
      orb[static_cast<std::size_t>(i)]->insert_position_time_point(t);
      img[static_cast<std::size_t>(i)] = std::make_shared<ConstantRasterImage>(
          cam->number_line(0), cam->number_sample(0), 10 + i);
      igc[static_cast<std::size_t>(i)] =
          std::make_shared<OrbitDataImageGroundConnection>(
              orb[static_cast<std::size_t>(i)], t, cam, dem,
              img[static_cast<std::size_t>(i)], "Image " + std::to_string(i));
    }
  }
  Time tmin;
  std::shared_ptr<Camera> cam;
  std::shared_ptr<Dem> dem;
  std::array<std::shared_ptr<OrbitOffsetCorrection>, 2> orb{};
  std::array<std::shared_ptr<RasterImage>, 2> img{};
  std::array<std::shared_ptr<OrbitDataImageGroundConnection>, 2> igc{};
};
}

BOOST_FIXTURE_TEST_SUITE(igc_collection, IgcCollectionFixture)

BOOST_AUTO_TEST_CASE(defaults)
{
  std::vector<std::shared_ptr<ImageGroundConnection>> v;
  v.emplace_back(igc[0]);
  v.emplace_back(igc[1]);
  MinimalCollection col(v);
  BOOST_CHECK_EQUAL(col.number_image(), 2);
  BOOST_CHECK_EQUAL(col.title(1), "Image 1");
  BOOST_CHECK(col.image(0) == img[0]);
  BOOST_CHECK(col.dem(1) == dem);
  BOOST_CHECK(col.image_ground_connection(1) == igc[1]);
  BOOST_CHECK_THROW(col.image_ground_connection(2), Exception);
  // Ground coordinate uses the dem of the igc
  ImageCoordinate ic(0, 700);
  Geodetic g(*col.ground_coordinate(0, ic));
  BOOST_CHECK_SMALL(g.height_reference_surface() - 100.0, 1e-3);
  BOOST_CHECK(distance(g, *igc[0]->ground_coordinate(ic)) < 1e-8);
  // And explicit dem
  SimpleDem d2(500.0);
  Geodetic g2(*col.ground_coordinate_dem(0, ic, d2));
  BOOST_CHECK_SMALL(g2.height_reference_surface() - 500.0, 1e-3);
  // Round trip image coordinate
  ImageCoordinate ic2 = col.image_coordinate(0, g);
  BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-3);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-3);
  // Collinearity
  Array<double, 1> r =
      col.collinearity_residual(0, g, ImageCoordinate(0.25, 701.0));
  BOOST_CHECK_SMALL(r(0) + 0.25, 1e-3);
  BOOST_CHECK_SMALL(r(1) + 1.0, 1e-3);
  Array<double, 2> j = col.collinearity_residual_jacobian(0, g, ic);
  BOOST_CHECK_EQUAL(j.rows(), 2);
  // 6 orbit parameters + 3 position
  BOOST_CHECK_EQUAL(j.cols(), igc[0]->parameter().rows() + 3);
  // Jacobian in position is passed through
  Ecr e(g);
  BOOST_CHECK_MATRIX_CLOSE(col.image_coordinate_jac_cf(0, e),
                           igc[0]->image_coordinate_jac_cf(e));
  BOOST_CHECK_MATRIX_CLOSE(col.image_coordinate_jac_cf_fd(0, e, 1.0),
                           igc[0]->image_coordinate_jac_cf_fd(e, 1.0));
  // Position jacobian, compared to a central finite difference
  Array<double, 2> jcf = col.image_coordinate_jac_cf(0, e);
  for(int k = 0; k < 3; ++k) {
    Ecr ep(e.position[0], e.position[1], e.position[2]);
    Ecr em(e.position[0], e.position[1], e.position[2]);
    ep.position[static_cast<std::size_t>(k)] += 1.0;
    em.position[static_cast<std::size_t>(k)] -= 1.0;
    ImageCoordinate icp = col.image_coordinate(0, ep);
    ImageCoordinate icm = col.image_coordinate(0, em);
    BOOST_CHECK_SMALL((icp.line - icm.line) / 2.0 - jcf(0, k), 1e-5);
    BOOST_CHECK_SMALL((icp.sample - icm.sample) / 2.0 - jcf(1, k), 1e-5);
  }
  // Default parameters: none
  BOOST_CHECK_EQUAL(col.parameter().rows(), 0);
  BOOST_CHECK_EQUAL(col.parameter_with_derivative().rows(), 0);
  col.parameter(Array<double, 1>(0));
  col.parameter_with_derivative(ArrayAd<double, 1>(0, 0));
  BOOST_CHECK_THROW(col.parameter(Array<double, 1>(1)), Exception);
  BOOST_CHECK_EQUAL(
      col.image_coordinate_jac_parm_fd(0, e, Array<double, 1>(0)).cols(), 0);
  BOOST_CHECK_THROW(col.image_coordinate_jac_parm_fd(0, e, Array<double, 1>(2)),
                    Exception);
  std::ostringstream os;
  os << col;
  BOOST_CHECK_EQUAL(os.str(), "IgcCollection");
  // Subset
  std::shared_ptr<IgcCollection> sub = col.subset(std::vector<int>(1, 1));
  BOOST_CHECK_EQUAL(sub->number_image(), 1);
  BOOST_CHECK(sub->image_ground_connection(0) == igc[1]);
  // The base class has no images
  struct Empty : public IgcCollection {
    std::shared_ptr<ImageGroundConnection>
    image_ground_connection(int) const override
    {
      throw Exception("none");
    }
    std::shared_ptr<IgcCollection>
    subset(const std::vector<int>&) const override
    {
      throw Exception("none");
    }
  } empty;
  BOOST_CHECK_EQUAL(empty.number_image(), 0);
}

BOOST_AUTO_TEST_CASE(jacobian_parameter_fd)
{
  std::shared_ptr<ShiftIgc> s0 = std::make_shared<ShiftIgc>(10.0);
  std::shared_ptr<ShiftIgc> s1 = std::make_shared<ShiftIgc>(30.0);
  s1->pl = 4.0;
  std::vector<std::shared_ptr<ImageGroundConnection>> v;
  v.emplace_back(s0);
  v.emplace_back(s1);
  IgcArray col(v);
  BOOST_CHECK_EQUAL(col.parameter_subset().rows(), 4);
  Array<double, 1> p0(col.parameter_subset().copy());
  Ecr g0(Geodetic(9.98, 20.03, 0.0));
  Array<double, 1> pstep(4);
  pstep = 0.01, 0.02, 0.03, 0.04;
  Array<double, 2> jfd = col.image_coordinate_jac_parm_fd(0, g0, pstep);
  BOOST_CHECK_EQUAL(jfd.rows(), 2);
  BOOST_CHECK_EQUAL(jfd.cols(), 4);
  // Image 0 depends on the first 2 parameters (line shift and sample
  // shift) with unit derivative, and not on the second image
  BOOST_CHECK_CLOSE(jfd(0, 0), 1.0, 1e-6);
  BOOST_CHECK_CLOSE(jfd(1, 1), 1.0, 1e-6);
  BOOST_CHECK_SMALL(jfd(0, 1), 1e-8);
  BOOST_CHECK_SMALL(jfd(1, 0), 1e-8);
  for(int k = 2; k < 4; ++k) {
    BOOST_CHECK_SMALL(jfd(0, k), 1e-8);
    BOOST_CHECK_SMALL(jfd(1, k), 1e-8);
  }
  // Same as the analytic derivative, a column per parameter of the
  // collection (finding 50: this had image 0's columns only)
  BOOST_CHECK_MATRIX_CLOSE_TOL(col.image_coordinate_jac_parm(0, g0), jfd, 1e-6);
  // Image 1 depends on the second two parameters
  Ecr g1(Geodetic(29.98, 20.03, 0.0));
  Array<double, 2> jfd1 = col.image_coordinate_jac_parm_fd(1, g1, pstep);
  BOOST_CHECK_SMALL(jfd1(0, 0), 1e-8);
  BOOST_CHECK_CLOSE(jfd1(0, 2), 1.0, 1e-6);
  BOOST_CHECK_CLOSE(jfd1(1, 3), 1.0, 1e-6);
  BOOST_CHECK_MATRIX_CLOSE_TOL(col.image_coordinate_jac_parm(1, g1), jfd1,
                               1e-6);
  // Parameters are restored
  BOOST_CHECK_MATRIX_CLOSE_TOL(col.parameter_subset(), p0, 1e-14);
  BOOST_CHECK_EQUAL(s1->pl, 4.0);
  // Wrong size
  BOOST_CHECK_THROW(
      col.image_coordinate_jac_parm_fd(0, g0, Array<double, 1>(3)), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  // Base class serialization is exercised through IgcArray
  std::vector<std::shared_ptr<ImageGroundConnection>> v;
  v.emplace_back(igc[0]);
  v.emplace_back(igc[1]);
  std::shared_ptr<IgcCollection> col = std::make_shared<IgcArray>(v);
  std::string d = serialize_write_string(col);
  std::shared_ptr<IgcCollection> colr = serialize_read_string<IgcCollection>(d);
  BOOST_CHECK_EQUAL(colr->number_image(), 2);
  BOOST_CHECK_EQUAL(colr->title(1), "Image 1");
  BOOST_CHECK_EQUAL(colr->parameter().rows(), col->parameter().rows());
}

BOOST_AUTO_TEST_SUITE_END()
