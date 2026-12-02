#include "unit_test_support.h"
#include "image_ground_connection.h"
#include "orbit_data_image_ground_connection.h"
#include "orbit_offset_correction.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "geodetic.h"
#include "ecr.h"
#include "simple_dem.h"
#include "constant.h"
#include "derivative_test_support.h"
#include "raster_averaged.h"
#include "magnify_bilinear.h"

using namespace GeoCal;
using namespace blitz;

namespace {
std::shared_ptr<RasterImageMultiBand> mb_of(int Nl, int Ns)
{
  std::shared_ptr<RasterImageMultiBandVariable> res =
      std::make_shared<RasterImageMultiBandVariable>();
  res->add_raster_image(std::make_shared<MemoryRasterImage>(Nl, Ns));
  return res;
}

// A simple ImageGroundConnection with a trivially known answer. The
// ground location of pixel (line, sample) is
//   lat = 10 - 1e-3 * (line - pl), lon = 20 + 1e-3 * (sample - ps)
// where pl and ps are the two parameters. The camera is 700 km straight
// above the point. Image coordinates with a sample larger than
// max_sample fail.
class ToyIgc : public virtual ImageGroundConnection {
public:
  explicit ToyIgc(int Nline = 100, int Nsamp = 200)
    : ImageGroundConnection(std::make_shared<SimpleDem>(50.0),
                            std::make_shared<MemoryRasterImage>(Nline, Nsamp),
                            std::shared_ptr<RasterImageMultiBand>(), "Toy")
  {
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    if(std::abs(Ic.line - fail_line) < 0.5)
      throw ImageGroundConnectionFailed("toy ground failure");
    return D.surface_point(
        Geodetic(10 - 1e-3 * (Ic.line - pl), 20 + 1e-3 * (Ic.sample - ps)));
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    Geodetic g(Gc);
    ImageCoordinate res((10 - g.latitude()) / 1e-3 + pl,
                        (g.longitude() - 20) / 1e-3 + ps);
    if(res.sample > max_sample)
      throw ImageGroundConnectionFailed("toy image failure");
    return res;
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    std::shared_ptr<GroundCoordinate> g =
        ground_coordinate_dem(Ic, SimpleDem(0.0));
    Geodetic gg(*g);
    P = Geodetic(gg.latitude(), gg.longitude(), 700e3).convert_to_cf();
    Lv = CartesianFixedLookVector(*P, *g);
  }
  Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& UNUSED(Gc)) const override
  {
    // line = ... + pl, sample = ... + ps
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
    if(P.rows() != 2)
      throw Exception("Wrong size");
    pl = P(0);
    ps = P(1);
  }
  std::vector<std::string> parameter_name() const override
  {
    std::vector<std::string> res;
    res.emplace_back("pl");
    res.emplace_back("ps");
    return res;
  }
  void print(std::ostream& Os) const override { Os << "ToyIgc"; }
  double pl = 0, ps = 0;
  double max_sample = 3500;
  int fail_line = -1;
};

// ImageGroundConnection that only implements the required methods
class MinimalIgc : public ImageGroundConnection {
public:
  MinimalIgc() = default;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    return D.surface_point(
        Geodetic(10 - 1e-3 * Ic.line, 20 + 1e-3 * Ic.sample));
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    Geodetic g(Gc);
    return ImageCoordinate((10 - g.latitude()) / 1e-3,
                           (g.longitude() - 20) / 1e-3);
  }
};
}

// A connection with no image that has a size and time of its own (as an
// Ipi connection has from its camera and time table), and no parameters
class TimedIgc : public MinimalIgc {
public:
  int number_line() const override { return 101; }
  int number_sample() const override { return 100; }
  bool has_time() const override { return true; }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    return Time::time_pgs(1000 + Ic.line + 1e-3 * Ic.sample);
  }
};

// ToyIgc whose parameters can carry gradients
class ToyIgcAd : public ToyIgc {
public:
  ArrayAd<double, 1> pad{Array<double, 1>(2)};
  ToyIgcAd() { pad.value() = 0; }
  void parameter(const Array<double, 1>& P) override
  {
    ToyIgc::parameter(P);
    // Plain values have no gradient
    pad.reference(ArrayAd<double, 1>(P.copy()));
  }
  using ToyIgc::parameter;
  ArrayAd<double, 1> parameter_with_derivative() const override { return pad; }
  void parameter_with_derivative(const ArrayAd<double, 1>& P) override
  {
    ToyIgc::parameter(P.value());
    pad.reference(P.copy());
  }
};

BOOST_FIXTURE_TEST_SUITE(image_ground_connection, GlobalFixture)

// The wrappers forward the size and time of the connection they wrap
// when they have no image of their own (finding 144: they said 0 x 0, and
// the offset one had no time), and an offset over a connection with no
// parameters takes gradients (finding 49: it raised)
BOOST_AUTO_TEST_CASE(wrappers_forward_size_time_and_gradient)
{
  auto t = std::make_shared<TimedIgc>();
  ImageGroundConnectionCopy cp(t);
  BOOST_CHECK_EQUAL(cp.number_line(), 101);
  BOOST_CHECK_EQUAL(cp.number_sample(), 100);
  BOOST_CHECK(cp.has_time());
  OffsetImageGroundConnection off(t, 2.0, 3.0);
  BOOST_CHECK_EQUAL(off.number_line(), 101);
  BOOST_CHECK_EQUAL(off.number_sample(), 100);
  BOOST_CHECK(off.has_time());
  // Line 12, sample 5 of the offset is line 10, sample 2 of the original
  BOOST_CHECK_CLOSE(off.pixel_time(ImageCoordinate(12, 5)).pgs(), 1010.002,
                    1e-12);
  // With an image of its own, the copy has its image's size
  ImageGroundConnectionCopy cp2(t, t->dem_ptr(),
                                std::make_shared<MemoryRasterImage>(7, 9),
                                nullptr, "", nullptr, nullptr);
  BOOST_CHECK_EQUAL(cp2.number_line(), 7);
  BOOST_CHECK_EQUAL(cp2.number_sample(), 9);
  // Gradients of the offset alone
  for(int i = 0; i < 2; ++i) {
    off.add_identity_gradient();
    ArrayAd<double, 1> p = off.parameter_with_derivative();
    BOOST_CHECK_EQUAL(p.rows(), 2);
    BOOST_CHECK_EQUAL(p.number_variable(), 2);
    BOOST_CHECK_CLOSE(p.value()(0), 2.0, 1e-12);
    BOOST_CHECK_CLOSE(p.value()(1), 3.0, 1e-12);
    BOOST_CHECK_EQUAL(p.jacobian()(0, 0), 1.0);
    BOOST_CHECK_EQUAL(p.jacobian()(0, 1), 0.0);
    BOOST_CHECK_EQUAL(p.jacobian()(1, 0), 0.0);
    BOOST_CHECK_EQUAL(p.jacobian()(1, 1), 1.0);
  }
}

// The averaged and magnified connections forward the time of the
// connection they wrap, at the original image's position of their pixel
// (finding 176: has_time was false and pixel_time raised)
BOOST_AUTO_TEST_CASE(averaged_and_magnified_forward_time)
{
  auto t = std::make_shared<TimedIgc>();
  AveragedImageGroundConnection avg(t, 2, 4);
  BOOST_CHECK(avg.has_time());
  // Averaged (10, 5) is original (20.5, 21.5)
  BOOST_CHECK_CLOSE(avg.pixel_time(ImageCoordinate(10, 5)).pgs(),
                    1000 + 20.5 + 21.5e-3, 1e-12);
  MagnifyBilinearImageGroundConnection mag(t, 2);
  BOOST_CHECK(mag.has_time());
  // Magnified (10, 5) is original (4.75, 2.25)
  BOOST_CHECK_CLOSE(mag.pixel_time(ImageCoordinate(10, 5)).pgs(),
                    1000 + 4.75 + 2.25e-3, 1e-12);
  auto m = std::make_shared<MinimalIgc>();
  BOOST_CHECK(!AveragedImageGroundConnection(m, 2, 2).has_time());
  BOOST_CHECK(!MagnifyBilinearImageGroundConnection(m, 2).has_time());
}

BOOST_AUTO_TEST_CASE(basic_accessors)
{
  ToyIgc igc;
  BOOST_CHECK_EQUAL(igc.number_line(), 100);
  BOOST_CHECK_EQUAL(igc.number_sample(), 200);
  BOOST_CHECK_EQUAL(igc.number_band(), 1);
  BOOST_CHECK_EQUAL(igc.title(), "Toy");
  igc.title("New title");
  BOOST_CHECK_EQUAL(igc.title(), "New title");
  BOOST_CHECK(!igc.has_time());
  BOOST_CHECK_THROW(igc.pixel_time(ImageCoordinate(0, 0)), Exception);
  // Masks are created as empty combined masks by default
  BOOST_CHECK(igc.image_mask());
  BOOST_CHECK(igc.ground_mask());
  BOOST_CHECK(!igc.image_mask()->mask(0, 0));
  BOOST_CHECK(!igc.ground_mask()->mask(Geodetic(10, 20)));
  std::shared_ptr<ImageMask> im(new CombinedImageMask);
  std::shared_ptr<GroundMask> gm(new CombinedGroundMask);
  igc.image_mask(im);
  igc.ground_mask(gm);
  BOOST_CHECK(igc.image_mask() == im);
  BOOST_CHECK(igc.ground_mask() == gm);
  // Multi band image only
  std::shared_ptr<RasterImageMultiBand> mb = mb_of(30, 40);
  igc.image(std::shared_ptr<RasterImage>());
  BOOST_CHECK_EQUAL(igc.number_line(), 0);
  BOOST_CHECK_EQUAL(igc.number_sample(), 0);
  BOOST_CHECK_EQUAL(igc.number_band(), 0);
  igc.image_multi_band(mb);
  BOOST_CHECK(igc.image_multi_band() == mb);
  BOOST_CHECK_EQUAL(igc.number_line(), 30);
  BOOST_CHECK_EQUAL(igc.number_sample(), 40);
  BOOST_CHECK_EQUAL(igc.number_band(), 1);
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(5, 6));
  igc.image(img);
  BOOST_CHECK(igc.image() == img);
  BOOST_CHECK_EQUAL(igc.number_line(), 5);
  std::ostringstream os;
  os << igc;
  BOOST_CHECK_EQUAL(os.str(), "ToyIgc");
  // Default parameter behavior for class not overriding it
  MinimalIgc mi;
  BOOST_CHECK_EQUAL(mi.parameter().rows(), 0);
  BOOST_CHECK_EQUAL(mi.parameter_with_derivative().rows(), 0);
  mi.parameter(Array<double, 1>(0));
  BOOST_CHECK_THROW(mi.parameter(Array<double, 1>(2)), Exception);
  mi.parameter_with_derivative(ArrayAd<double, 1>(0, 0));
  BOOST_CHECK_EQUAL(mi.image_coordinate_jac_parm(Geodetic(10, 20)).rows(), 2);
  BOOST_CHECK_EQUAL(mi.image_coordinate_jac_parm(Geodetic(10, 20)).cols(), 0);
  std::ostringstream os2;
  os2 << mi;
  BOOST_CHECK_EQUAL(os2.str(), "ImageGroundConnection");
}

BOOST_AUTO_TEST_CASE(ground_and_image_coordinate)
{
  ToyIgc igc;
  // Default ground_coordinate uses the Dem, which is at 50 m.
  Geodetic g(*igc.ground_coordinate(ImageCoordinate(20, 30)));
  BOOST_CHECK_CLOSE(g.latitude(), 10 - 0.020, 1e-8);
  BOOST_CHECK_CLOSE(g.longitude(), 20.030, 1e-8);
  BOOST_CHECK_CLOSE(g.height_reference_surface(), 50.0, 1e-6);
  // Approx height uses a SimpleDem of the height
  Geodetic g2(
      *igc.ground_coordinate_approx_height(ImageCoordinate(20, 30), 300));
  BOOST_CHECK_CLOSE(g2.height_reference_surface(), 300.0, 1e-6);
  BOOST_CHECK_CLOSE(g2.latitude(), g.latitude(), 1e-8);
  // Round trip
  ImageCoordinate ic = igc.image_coordinate(g);
  BOOST_CHECK_CLOSE(ic.line, 20.0, 1e-6);
  BOOST_CHECK_CLOSE(ic.sample, 30.0, 1e-6);
  // The base class naif_code and cartesian_fixed use a ground point
  BOOST_CHECK_EQUAL(igc.naif_code(), Ecr::EARTH_NAIF_CODE);
  std::shared_ptr<CartesianFixed> cf = igc.cartesian_fixed();
  BOOST_CHECK_EQUAL(cf->naif_code(), Ecr::EARTH_NAIF_CODE);
  // Status versions
  ImageCoordinate res;
  bool success = false;
  igc.image_coordinate_with_status(g, res, success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(res.line, 20.0, 1e-6);
  success = false;
  igc.image_coordinate_extended(g, res, success);
  BOOST_CHECK(success);
  Geodetic gfar(10.0, 26.0);
  BOOST_CHECK_THROW(igc.image_coordinate(gfar), ImageGroundConnectionFailed);
  igc.image_coordinate_with_status(gfar, res, success);
  BOOST_CHECK(!success);
  igc.image_coordinate_extended(gfar, res, success);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(look_vectors)
{
  ToyIgc igc;
  ImageCoordinate ic(20, 30);
  std::shared_ptr<CartesianFixedLookVector> lv = igc.cf_look_vector_lv(ic);
  std::shared_ptr<CartesianFixed> pos = igc.cf_look_vector_pos(ic);
  // The camera position is 700 km up
  Geodetic gpos(*pos);
  BOOST_CHECK_CLOSE(gpos.height_reference_surface(), 700e3, 1e-6);
  BOOST_CHECK_CLOSE(gpos.latitude(), 10 - 0.020, 1e-8);
  // Going along the look vector from the camera hits the ground
  std::shared_ptr<GroundCoordinate> g =
      igc.ground_coordinate_approx_height(ic, 0);
  double dist = distance(*pos, *g);
  double lvn = std::sqrt(lv->look_vector[0] * lv->look_vector[0] +
                         lv->look_vector[1] * lv->look_vector[1] +
                         lv->look_vector[2] * lv->look_vector[2]);
  Ecr hit(pos->position[0] + dist * lv->look_vector[0] / lvn,
          pos->position[1] + dist * lv->look_vector[1] / lvn,
          pos->position[2] + dist * lv->look_vector[2] / lvn);
  BOOST_CHECK(distance(hit, *g) < 1e-3);
  // Array version, including subpixels
  Array<double, 7> a = igc.cf_look_vector_arr(10, 20, 2, 3);
  BOOST_CHECK_EQUAL(a.extent(0), 2);
  BOOST_CHECK_EQUAL(a.extent(1), 3);
  BOOST_CHECK_EQUAL(a.extent(2), 1);
  BOOST_CHECK_EQUAL(a.extent(3), 1);
  BOOST_CHECK_EQUAL(a.extent(4), 1);
  BOOST_CHECK_EQUAL(a.extent(5), 2);
  BOOST_CHECK_EQUAL(a.extent(6), 3);
  // Pixel (1,2) with offset (10, 20) is pixel (11, 22). The subpixel
  // offset for one subpixel is 0, so we should get the same as the
  // direct call.
  std::shared_ptr<CartesianFixed> p2 =
      igc.cf_look_vector_pos(ImageCoordinate(11, 22));
  std::shared_ptr<CartesianFixedLookVector> l2 =
      igc.cf_look_vector_lv(ImageCoordinate(11, 22));
  for(int k = 0; k < 3; ++k) {
    BOOST_CHECK_CLOSE(a(1, 2, 0, 0, 0, 0, k),
                      p2->position[static_cast<std::size_t>(k)], 1e-8);
    BOOST_CHECK_CLOSE(a(1, 2, 0, 0, 0, 1, k),
                      l2->look_vector[static_cast<std::size_t>(k)], 1e-8);
  }
  // 2 x 2 subpixels, 2 integration steps. Subpixel centers are at
  // -0.25 and +0.25 relative to the pixel center.
  Array<double, 7> b = igc.cf_look_vector_arr(10, 20, 1, 1, 2, 2, 2);
  BOOST_CHECK_EQUAL(b.extent(2), 2);
  BOOST_CHECK_EQUAL(b.extent(4), 2);
  std::shared_ptr<CartesianFixed> p3 =
      igc.cf_look_vector_pos(ImageCoordinate(10 - 0.25, 20 + 0.25));
  for(int k = 0; k < 3; ++k) {
    BOOST_CHECK_CLOSE(b(0, 0, 0, 1, 0, 0, k),
                      p3->position[static_cast<std::size_t>(k)], 1e-8);
    BOOST_CHECK_CLOSE(b(0, 0, 0, 1, 1, 0, k),
                      p3->position[static_cast<std::size_t>(k)], 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(collinearity)
{
  ToyIgc igc;
  Geodetic g(10 - 0.020, 20.030, 50.0);
  Array<double, 1> r =
      igc.collinearity_residual(g, ImageCoordinate(18.5, 31.0));
  // predicted is (20, 30)
  BOOST_CHECK_CLOSE(r(0), 1.5, 1e-6);
  BOOST_CHECK_CLOSE(r(1), -1.0, 1e-6);
  Array<double, 2> j =
      igc.collinearity_residual_jacobian(g, ImageCoordinate(0, 0));
  BOOST_CHECK_EQUAL(j.rows(), 2);
  // 2 parameters, then 3 columns for position
  BOOST_CHECK_EQUAL(j.cols(), 5);
  Array<double, 2> jcf = igc.image_coordinate_jac_cf(*g.convert_to_cf());
  Array<double, 2> jp = igc.image_coordinate_jac_parm(g);
  BOOST_CHECK_MATRIX_CLOSE_TOL(j(Range::all(), Range(0, 1)), jp, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(j(Range::all(), Range(2, 4)), jcf, 1e-12);
}

BOOST_AUTO_TEST_CASE(jacobian_cf)
{
  ToyIgc igc;
  Geodetic g(10 - 0.020, 20.030, 50.0);
  std::shared_ptr<CartesianFixed> cf = g.convert_to_cf();
  Array<double, 2> j = igc.image_coordinate_jac_cf(*cf);
  Array<double, 2> jfd = igc.image_coordinate_jac_cf_fd(*cf, 1.0);
  BOOST_CHECK_EQUAL(j.rows(), 2);
  BOOST_CHECK_EQUAL(j.cols(), 3);
  // The mapping is nearly linear on these scales, so different step
  // sizes agree. j is in pixels per meter, jfd is the same.
  for(int i = 0; i < 2; ++i)
    for(int k = 0; k < 3; ++k)
      BOOST_CHECK_SMALL(j(i, k) - jfd(i, k), 2e-5 * 10 + 1e-7);
  // Independent check of the size. One pixel is 1e-3 degree, so moving
  // by 1 meter in the east direction changes the sample by about
  // (180 / pi) / (N cos(lat)) / 1e-3, where N is the prime vertical
  // radius of curvature (about 6.38e6 m). Moving 1 m north changes the
  // line by -(180 / pi) / M / 1e-3 with M the meridional radius (6.34e6).
  double lat = g.latitude() * Constant::deg_to_rad;
  double sample_grad =
      std::sqrt(j(1, 0) * j(1, 0) + j(1, 1) * j(1, 1) + j(1, 2) * j(1, 2));
  double expect_s = (180 / Constant::pi) / (6.38e6 * std::cos(lat)) / 1e-3;
  BOOST_CHECK_CLOSE(sample_grad, expect_s, 1.0);
  double line_grad =
      std::sqrt(j(0, 0) * j(0, 0) + j(0, 1) * j(0, 1) + j(0, 2) * j(0, 2));
  double expect_l = (180 / Constant::pi) / 6.34e6 / 1e-3;
  BOOST_CHECK_CLOSE(line_grad, expect_l, 1.0);
  // The original position is not changed
  Ecr e(g);
  Array<double, 2> j2 = igc.image_coordinate_jac_cf_fd(e, 0.5);
  BOOST_CHECK_SMALL(j2(1, 0) - jfd(1, 0), 1e-4);
  BOOST_CHECK_CLOSE(e.position[0], Ecr(g).position[0], 1e-12);
}

BOOST_AUTO_TEST_CASE(jacobian_parameter)
{
  ToyIgc igc;
  igc.pl = 1.0;
  igc.ps = -2.0;
  Geodetic g(10 - 0.020, 20.030, 50.0);
  Array<double, 1> eps(2);
  eps = 0.01, 0.02;
  Array<double, 2> j = igc.image_coordinate_jac_parm_fd(g, eps);
  // line = (10 - lat)/1e-3 + pl, sample = ... + ps
  BOOST_CHECK_EQUAL(j.rows(), 2);
  BOOST_CHECK_EQUAL(j.cols(), 2);
  BOOST_CHECK_CLOSE(j(0, 0), 1.0, 1e-5);
  BOOST_CHECK_SMALL(j(0, 1), 1e-6);
  BOOST_CHECK_SMALL(j(1, 0), 1e-6);
  BOOST_CHECK_CLOSE(j(1, 1), 1.0, 1e-5);
  // Parameters are put back
  Array<double, 1> p = igc.parameter();
  BOOST_CHECK_EQUAL(p(0), 1.0);
  BOOST_CHECK_EQUAL(p(1), -2.0);
  // Wrong size
  BOOST_CHECK_THROW(igc.image_coordinate_jac_parm_fd(g, Array<double, 1>(3)),
                    Exception);
  // Failure
  Geodetic gfar(10.0, 26.0);
  BOOST_CHECK_THROW(igc.image_coordinate_jac_parm_fd(gfar, eps),
                    ImageGroundConnectionFailed);
  // Failure only after a parameter is changed (sample is 28 at p, and
  // 28.02 when ps is changed by eps). Parameters are still put back.
  igc.max_sample = 28.01;
  BOOST_CHECK_THROW(igc.image_coordinate_jac_parm_fd(g, eps),
                    ImageGroundConnectionFailed);
  p = igc.parameter();
  BOOST_CHECK_EQUAL(p(0), 1.0);
  BOOST_CHECK_EQUAL(p(1), -2.0);
}

BOOST_AUTO_TEST_CASE(jacobian_parameter_keeps_gradient)
{
  // P16 S7: image_coordinate_jac_parm_fd put the parameters back as plain
  // values, dropping their gradients
  ToyIgcAd igc;
  ArrayAd<double, 1> p(2, 2);
  p.value() = 1.0, -2.0;
  p.jacobian() = 1, 0, 0, 1;
  igc.parameter_with_derivative(p);
  Geodetic g(10 - 0.020, 20.030, 50.0);
  Array<double, 1> eps(2);
  eps = 0.01, 0.02;
  Array<double, 2> j = igc.image_coordinate_jac_parm_fd(g, eps);
  BOOST_CHECK_CLOSE(j(0, 0), 1.0, 1e-5);
  ArrayAd<double, 1> p2 = igc.parameter_with_derivative();
  BOOST_CHECK_EQUAL(p2.value()(0), 1.0);
  BOOST_CHECK_EQUAL(p2.value()(1), -2.0);
  BOOST_REQUIRE_EQUAL(p2.number_variable(), 2);
  BOOST_CHECK_MATRIX_CLOSE(p2.jacobian(), p.jacobian());
}

BOOST_AUTO_TEST_CASE(resolution)
{
  ToyIgc igc;
  // One pixel is 1e-3 degree. A degree of latitude is about 110.6 km at
  // latitude 10, and a degree of longitude is about 111.3 * cos(lat) km.
  double lat = 10 - 0.020;
  double lres, sres;
  igc.footprint_resolution(20, 30, lres, sres);
  BOOST_CHECK(lres > 110.0 && lres < 111.5);
  double expect_s = 111.32 * std::cos(lat * Constant::deg_to_rad);
  BOOST_CHECK_CLOSE(sres, expect_s, 1.0);
  BOOST_CHECK_CLOSE(igc.footprint_resolution_line(20, 30), lres, 1e-8);
  BOOST_CHECK_CLOSE(igc.footprint_resolution_sample(20, 30), sres, 1e-8);
  // Resolution is the max of line and sample
  BOOST_CHECK_CLOSE(igc.resolution_meter(ImageCoordinate(20, 30)),
                    std::max(lres, sres), 1e-8);
  // Resolution at the center
  double r = igc.resolution_meter();
  BOOST_CHECK_CLOSE(r, igc.resolution_meter(ImageCoordinate(50, 100)), 1e-8);
}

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
  // Failure in the true igc ground coordinate for line 25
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

BOOST_AUTO_TEST_CASE(cover)
{
  ToyIgc igc;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 19,
             11, 21, 9, 200, 200); // 0.01 degree pixel
  MapInfo c = igc.cover(mi);
  // Image is 99 lines by 199 samples of 1e-3 degree between pixel centers
  // so covers about 0.099 x 0.199 degree, which is 10 x 20 map pixels.
  BOOST_CHECK(c.number_x_pixel() >= 20 && c.number_x_pixel() <= 22);
  BOOST_CHECK(c.number_y_pixel() >= 10 && c.number_y_pixel() <= 12);
  // All corners are in the result
  for(double l : {0.0, 99.0})
    for(double s : {0.0, 199.0}) {
      double x, y;
      c.coordinate(*igc.ground_coordinate(ImageCoordinate(l, s)), x, y);
      BOOST_CHECK(x >= 0 && x <= c.number_x_pixel());
      BOOST_CHECK(y >= 0 && y <= c.number_y_pixel());
    }
  MapInfo c2 = igc.cover(mi, 5);
  BOOST_CHECK_EQUAL(c2.number_x_pixel(), c.number_x_pixel() + 10);
  BOOST_CHECK_EQUAL(c2.number_y_pixel(), c.number_y_pixel() + 10);
}

BOOST_AUTO_TEST_CASE(offset)
{
  std::shared_ptr<ToyIgc> toy = std::make_shared<ToyIgc>();
  toy->pl = 0.5;
  OffsetImageGroundConnection oi(toy, 3.0, 5.0);
  BOOST_CHECK_EQUAL(oi.line_offset(), 3.0);
  BOOST_CHECK_EQUAL(oi.sample_offset(), 5.0);
  BOOST_CHECK(oi.original_image_ground_connection() == toy);
  BOOST_CHECK_EQUAL(oi.title(), "Toy");
  BOOST_CHECK_EQUAL(oi.number_line(), 100);
  // Pixel (10, 20) of the offset is (7, 15) of the original
  ImageCoordinate ic(10, 20);
  Geodetic g1(*oi.ground_coordinate_dem(ic, SimpleDem(0.0)));
  Geodetic g2(
      *toy->ground_coordinate_dem(ImageCoordinate(7, 15), SimpleDem(0.0)));
  BOOST_CHECK(distance(g1, g2) < 1e-6);
  Geodetic g3(*oi.ground_coordinate_approx_height(ic, 10.0));
  Geodetic g4(
      *toy->ground_coordinate_approx_height(ImageCoordinate(7, 15), 10.0));
  BOOST_CHECK(distance(g3, g4) < 1e-6);
  ImageCoordinate ic2 = oi.image_coordinate(g2);
  BOOST_CHECK_CLOSE(ic2.line, 10.0, 1e-6);
  BOOST_CHECK_CLOSE(ic2.sample, 20.0, 1e-6);
  ImageCoordinate ic3;
  bool success;
  oi.image_coordinate_with_status(g2, ic3, success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(ic3.line, 10.0, 1e-6);
  oi.image_coordinate_with_status(Geodetic(10, 26), ic3, success);
  BOOST_CHECK(!success);
  // Look vectors
  std::shared_ptr<CartesianFixed> p1 = oi.cf_look_vector_pos(ic);
  std::shared_ptr<CartesianFixed> p2 =
      toy->cf_look_vector_pos(ImageCoordinate(7, 15));
  BOOST_CHECK(distance(*p1, *p2) < 1e-6);
  // Position jacobian passes through
  Array<double, 2> j1 = oi.image_coordinate_jac_cf(*g2.convert_to_cf());
  Array<double, 2> j2 = toy->image_coordinate_jac_cf(*g2.convert_to_cf());
  BOOST_CHECK_MATRIX_CLOSE(j1, j2);
  // Parameters: 2 offsets, then the toy parameters
  Array<double, 1> p = oi.parameter();
  BOOST_CHECK_EQUAL(p.rows(), 4);
  BOOST_CHECK_EQUAL(p(0), 3.0);
  BOOST_CHECK_EQUAL(p(1), 5.0);
  BOOST_CHECK_EQUAL(p(2), 0.5);
  BOOST_CHECK_EQUAL(p(3), 0.0);
  std::vector<std::string> names = oi.parameter_name();
  BOOST_CHECK_EQUAL(names.size(), 4u);
  BOOST_CHECK_EQUAL(names[0], "Line offset");
  BOOST_CHECK_EQUAL(names[1], "Sample offset");
  BOOST_CHECK_EQUAL(names[2], "pl");
  Array<bool, 1> mask = oi.parameter_mask();
  BOOST_CHECK_EQUAL(mask.rows(), 4);
  BOOST_CHECK(mask(0) && mask(1) && mask(2) && mask(3));
  ArrayAd<double, 1> pad = oi.parameter_with_derivative();
  BOOST_CHECK_EQUAL(pad.rows(), 4);
  BOOST_CHECK_EQUAL(pad.value()(1), 5.0);
  Array<double, 2> jp = oi.image_coordinate_jac_parm(g2);
  BOOST_CHECK_EQUAL(jp.rows(), 2);
  BOOST_CHECK_EQUAL(jp.cols(), 4);
  BOOST_CHECK_EQUAL(jp(0, 0), 1.0);
  BOOST_CHECK_EQUAL(jp(1, 1), 1.0);
  BOOST_CHECK_EQUAL(jp(0, 1), 0.0);
  BOOST_CHECK_EQUAL(jp(1, 0), 0.0);
  // Jacobian wrt parameters against finite differences
  Array<double, 1> eps(4);
  eps = 0.01, 0.01, 0.01, 0.01;
  Array<double, 2> jfd = oi.image_coordinate_jac_parm_fd(g2, eps);
  BOOST_CHECK_EQUAL(jfd.cols(), 4);
  BOOST_CHECK_CLOSE(jfd(0, 0), 1.0, 1e-5);
  BOOST_CHECK_CLOSE(jfd(1, 1), 1.0, 1e-5);
  BOOST_CHECK_SMALL(jfd(0, 1), 1e-6);
  // Set the parameters
  Array<double, 1> pnew(4);
  pnew = 1.0, 2.0, 3.0, 4.0;
  oi.parameter(pnew);
  BOOST_CHECK_EQUAL(oi.line_offset(), 1.0);
  BOOST_CHECK_EQUAL(oi.sample_offset(), 2.0);
  BOOST_CHECK_EQUAL(toy->pl, 3.0);
  BOOST_CHECK_EQUAL(toy->ps, 4.0);
  BOOST_CHECK_THROW(oi.parameter(Array<double, 1>(3)), Exception);
  ArrayAd<double, 1> pnew2(4, 0);
  pnew2.value() = 5.0, 6.0, 7.0, 8.0;
  oi.parameter_with_derivative(pnew2);
  BOOST_CHECK_EQUAL(oi.sample_offset(), 6.0);
  BOOST_CHECK_EQUAL(toy->ps, 8.0);
  BOOST_CHECK_THROW(oi.parameter_with_derivative(ArrayAd<double, 1>(3, 0)),
                    Exception);
  // Printing
  std::ostringstream os;
  os << oi;
  BOOST_CHECK(os.str().contains("OffsetImageGroundConnection"));
  BOOST_CHECK(os.str().contains("Line offset:   5"));
}

BOOST_AUTO_TEST_CASE(offset_subset)
{
  std::shared_ptr<ToyIgc> toy = std::make_shared<ToyIgc>();
  // A subset starting at line 10, sample 20, of size 30 x 40
  OffsetImageGroundConnection oi(toy, 10, 20, 30, 40);
  BOOST_CHECK_EQUAL(oi.number_line(), 30);
  BOOST_CHECK_EQUAL(oi.number_sample(), 40);
  BOOST_CHECK_EQUAL(oi.line_offset(), -10.0);
  BOOST_CHECK_EQUAL(oi.sample_offset(), -20.0);
  // pixel (0, 0) of subset is pixel (10, 20) of the original
  Geodetic g1(*oi.ground_coordinate_dem(ImageCoordinate(0, 0), SimpleDem(0.0)));
  Geodetic g2(
      *toy->ground_coordinate_dem(ImageCoordinate(10, 20), SimpleDem(0.0)));
  BOOST_CHECK(distance(g1, g2) < 1e-6);
  // The image is a subset of the original
  toy->image()->write(10, 20, 77);
  BOOST_CHECK_EQUAL(oi.image()->read(0, 0), 77);
  // Multi band version of subset
  std::shared_ptr<RasterImageMultiBand> mb = mb_of(100, 200);
  toy->image_multi_band(mb);
  OffsetImageGroundConnection oi2(toy, 10, 20, 30, 40);
  BOOST_CHECK_EQUAL(oi2.image_multi_band()->raster_image(0).number_line(), 30);
  BOOST_CHECK_EQUAL(oi2.image_multi_band()->raster_image(0).number_sample(),
                    40);
}

BOOST_AUTO_TEST_CASE(igc_copy)
{
  std::shared_ptr<ToyIgc> toy = std::make_shared<ToyIgc>();
  toy->pl = 0.5;
  ImageGroundConnectionCopy cp(toy);
  BOOST_CHECK(cp.igc_original() == toy);
  BOOST_CHECK_EQUAL(cp.title(), "Toy");
  BOOST_CHECK_EQUAL(cp.number_line(), 100);
  ImageCoordinate ic(10, 20);
  BOOST_CHECK(distance(*cp.ground_coordinate_dem(ic, SimpleDem(0.0)),
                       *toy->ground_coordinate_dem(ic, SimpleDem(0.0))) < 1e-8);
  BOOST_CHECK(distance(*cp.ground_coordinate_approx_height(ic, 10.0),
                       *toy->ground_coordinate_approx_height(ic, 10.0)) < 1e-8);
  Geodetic g(*cp.ground_coordinate(ic));
  ImageCoordinate ic2 = cp.image_coordinate(g);
  BOOST_CHECK_CLOSE(ic2.line, 10.0, 1e-6);
  bool success;
  ImageCoordinate ic3;
  cp.image_coordinate_with_status(g, ic3, success);
  BOOST_CHECK(success);
  cp.image_coordinate_with_status(Geodetic(10, 26), ic3, success);
  BOOST_CHECK(!success);
  BOOST_CHECK(distance(*cp.cf_look_vector_pos(ic),
                       *toy->cf_look_vector_pos(ic)) < 1e-8);
  BOOST_CHECK_CLOSE(cp.cf_look_vector_lv(ic)->look_vector[2],
                    toy->cf_look_vector_lv(ic)->look_vector[2], 1e-8);
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  cp.cf_look_vector(ic, lv, p);
  BOOST_CHECK(distance(*p, *toy->cf_look_vector_pos(ic)) < 1e-8);
  BOOST_CHECK_MATRIX_CLOSE(cp.image_coordinate_jac_cf(*g.convert_to_cf()),
                           toy->image_coordinate_jac_cf(*g.convert_to_cf()));
  BOOST_CHECK_EQUAL(cp.image_coordinate_jac_parm(g).cols(), 2);
  BOOST_CHECK(!cp.has_time());
  BOOST_CHECK_THROW(cp.pixel_time(ic), Exception);
  // Parameters are passed through to the underlying igc
  BOOST_CHECK_EQUAL(cp.parameter().rows(), 2);
  BOOST_CHECK_EQUAL(cp.parameter_name()[1], "ps");
  BOOST_CHECK_EQUAL(cp.parameter_mask().rows(), 2);
  Array<double, 1> pn(2);
  pn = 1.0, 2.0;
  cp.parameter(pn);
  BOOST_CHECK_EQUAL(toy->ps, 2.0);
  ArrayAd<double, 1> pn2(2, 0);
  pn2.value() = 3.0, 4.0;
  cp.parameter_with_derivative(pn2);
  BOOST_CHECK_EQUAL(toy->ps, 4.0);
  BOOST_CHECK_EQUAL(cp.parameter_with_derivative().rows(), 2);
  // A copy where we change image, dem and title doesn't change original
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(7, 8));
  ImageGroundConnectionCopy cp2(toy, std::make_shared<SimpleDem>(500.0), img,
                                std::shared_ptr<RasterImageMultiBand>(),
                                "Other", std::shared_ptr<ImageMask>(),
                                std::shared_ptr<GroundMask>());
  BOOST_CHECK_EQUAL(cp2.title(), "Other");
  BOOST_CHECK_EQUAL(toy->title(), "Toy");
  BOOST_CHECK_EQUAL(cp2.number_line(), 7);
  BOOST_CHECK_EQUAL(toy->number_line(), 100);
  BOOST_CHECK_CLOSE(
      Geodetic(*cp2.ground_coordinate(ic)).height_reference_surface(), 500.0,
      1e-6);
  std::ostringstream os;
  os << cp2;
  BOOST_CHECK(os.str().contains("ImageGroundConnectionCopy"));
  BOOST_CHECK(os.str().contains("Title: Other"));
  // With a multiband image the printing includes it
  std::shared_ptr<RasterImageMultiBand> mb = mb_of(7, 8);
  ImageGroundConnectionCopy cp3(toy, std::make_shared<SimpleDem>(500.0), img,
                                mb, "Other", std::shared_ptr<ImageMask>(),
                                std::shared_ptr<GroundMask>());
  std::ostringstream os3;
  os3 << cp3;
  BOOST_CHECK(os3.str().contains("Image multi-band"));
}

BOOST_AUTO_TEST_CASE(image_coordinate_derivative_orbit_parameters)
{
  // OrbitDataImageGroundConnection::image_coordinate_with_derivative has
  // derivatives with respect to the parameters of the orbit correction,
  // check against finite difference.
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  std::shared_ptr<OrbitOffsetCorrection> orb =
      std::make_shared<OrbitOffsetCorrection>(std::make_shared<KeplerOrbit>());
  orb->insert_attitude_time_point(tmin);
  orb->insert_position_time_point(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  OrbitDataImageGroundConnection igc(orb, tmin, cam, dem, img);
  ImageCoordinate ic(0, 700);
  std::shared_ptr<GroundCoordinate> gc = igc.ground_coordinate(ic);
  int np = orb->parameter_subset().rows();
  BOOST_CHECK_EQUAL(np, 6);
  std::vector<double> p;
  Array<double, 1> p0 = orb->parameter_subset().copy();
  p.reserve(static_cast<std::size_t>(np));
  for(int i = 0; i < np; ++i)
    p.push_back(p0(i));
  auto setp = [&orb, np](const std::vector<AutoDerivative<double>>& v) {
    Array<AutoDerivative<double>, 1> a(np);
    for(int i = 0; i < np; ++i)
      a(i) = v[static_cast<std::size_t>(i)];
    orb->parameter_with_derivative_subset(ArrayAd<double, 1>(a));
  };
  auto fl = [&](const std::vector<AutoDerivative<double>>& v) {
    setp(v);
    return igc.image_coordinate_with_derivative(*gc).line;
  };
  auto fs = [&](const std::vector<AutoDerivative<double>>& v) {
    setp(v);
    return igc.image_coordinate_with_derivative(*gc).sample;
  };
  // The attitude parameters are in radians-ish units and the position
  // ones in meters, so the derivatives have different scales. Use a small
  // step, and compare with the largest derivative.
  double sl = check_derivative(fl, p, 1e-4, 1e-5, "line wrt orbit parameters");
  double ss =
      check_derivative(fs, p, 1e-4, 1e-5, "sample wrt orbit parameters");
  BOOST_CHECK(sl > 1e-3);
  BOOST_CHECK(ss > 1e-3);
  // And the value agrees with image_coordinate. And the Jacobian from
  // image_coordinate_jac_parm is the same one.
  std::vector<AutoDerivative<double>> pv;
  pv.reserve(static_cast<std::size_t>(np));
  for(int i = 0; i < np; ++i)
    pv.emplace_back(p[static_cast<std::size_t>(i)], i, np);
  setp(pv);
  ImageCoordinateWithDerivative icd = igc.image_coordinate_with_derivative(*gc);
  ImageCoordinate ic2 = igc.image_coordinate(*gc);
  BOOST_CHECK_SMALL(icd.line.value() - ic2.line, 1e-8);
  BOOST_CHECK_SMALL(icd.sample.value() - ic2.sample, 1e-8);
  Array<double, 2> jp = igc.image_coordinate_jac_parm(*gc);
  BOOST_CHECK_EQUAL(jp.cols(), np);
  for(int i = 0; i < np; ++i) {
    BOOST_CHECK_SMALL(jp(0, i) - icd.line.gradient()(i), 1e-8);
    BOOST_CHECK_SMALL(jp(1, i) - icd.sample.gradient()(i), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  std::shared_ptr<ImageGroundConnection> igc(
      new OrbitDataImageGroundConnection(od, cam, dem, img));
  std::shared_ptr<ImageGroundConnection> oi(
      new OffsetImageGroundConnection(igc, 1.0, 2.0));
  std::shared_ptr<ImageGroundConnection> cp(new ImageGroundConnectionCopy(igc));
  ImageCoordinate ic(0, 700);
  for(const auto& i : {oi, cp}) {
    std::string d = serialize_write_string(i);
    std::shared_ptr<ImageGroundConnection> ir =
        serialize_read_string<ImageGroundConnection>(d);
    BOOST_CHECK(
        distance(*ir->ground_coordinate(ic), *i->ground_coordinate(ic)) < 1e-6);
  }
  std::string d = serialize_write_string(oi);
  std::shared_ptr<OffsetImageGroundConnection> oir =
      serialize_read_string<OffsetImageGroundConnection>(d);
  BOOST_CHECK_EQUAL(oir->line_offset(), 1.0);
  BOOST_CHECK_EQUAL(oir->sample_offset(), 2.0);
  // P16 S8: a subset of a connection with no image keeps the size it was
  // given, also through serialization (archive version 1)
  std::shared_ptr<ImageGroundConnection> igc_noimg(
      new OrbitDataImageGroundConnection(od, cam, dem, nullptr));
  auto sub =
      std::make_shared<OffsetImageGroundConnection>(igc_noimg, 5, 6, 7, 8);
  BOOST_CHECK_EQUAL(sub->number_line(), 7);
  BOOST_CHECK_EQUAL(sub->number_sample(), 8);
  std::shared_ptr<OffsetImageGroundConnection> subr =
      serialize_read_string<OffsetImageGroundConnection>(
          serialize_write_string(sub));
  BOOST_CHECK_EQUAL(subr->number_line(), 7);
  BOOST_CHECK_EQUAL(subr->number_sample(), 8);
  // The offset constructor still has the original's size
  OffsetImageGroundConnection off(igc_noimg, 1.0, 2.0);
  BOOST_CHECK_EQUAL(off.number_line(), igc_noimg->number_line());
}

// The setters that change the results notify the observers, and the
// wrappers pass on the changes of the connection they wrap, also after
// a serialization round trip (finding 124)
BOOST_AUTO_TEST_CASE(setters_notify)
{
  auto toy = std::make_shared<ToyIgc>();
  CountObserver<ImageGroundConnection> c;
  toy->add_observer(c);
  toy->dem(std::make_shared<SimpleDem>(10.0));
  BOOST_CHECK_EQUAL(c.count, 1);
  toy->image(std::make_shared<MemoryRasterImage>(10, 10));
  BOOST_CHECK_EQUAL(c.count, 2);
  toy->image_multi_band(mb_of(10, 10));
  BOOST_CHECK_EQUAL(c.count, 3);
  toy->image_mask(std::shared_ptr<ImageMask>());
  BOOST_CHECK_EQUAL(c.count, 4);
  toy->ground_mask(std::shared_ptr<GroundMask>());
  BOOST_CHECK_EQUAL(c.count, 5);
  toy->notify_change();
  BOOST_CHECK_EQUAL(c.count, 6);
  // The title doesn't change the results
  toy->title("Other");
  BOOST_CHECK_EQUAL(c.count, 6);
  toy->remove_observer(c);
  toy->dem(std::make_shared<SimpleDem>(20.0));
  BOOST_CHECK_EQUAL(c.count, 6);

  // Each wrapper passes on a change of the connection it wraps, and
  // notifies for its own setters
  std::vector<std::shared_ptr<ImageGroundConnection>> wrapper{
      std::make_shared<OffsetImageGroundConnection>(toy, 1.0, 2.0),
      std::make_shared<OffsetImageGroundConnection>(toy, 0, 0, 10, 10),
      std::make_shared<ImageGroundConnectionCopy>(toy),
      std::make_shared<AveragedImageGroundConnection>(toy, 2, 2),
      std::make_shared<MagnifyBilinearImageGroundConnection>(toy, 2)};
  for(const auto& w : wrapper) {
    CountObserver<ImageGroundConnection> cw;
    w->add_observer(cw);
    toy->dem(std::make_shared<SimpleDem>(30.0));
    BOOST_CHECK_EQUAL(cw.count, 1);
    toy->notify_change();
    BOOST_CHECK_EQUAL(cw.count, 2);
    w->dem(std::make_shared<SimpleDem>(40.0));
    BOOST_CHECK_EQUAL(cw.count, 3);
  }

  // After a serialization round trip the loaded wrappers observe the
  // loaded connection
  if(!have_serialize_supported())
    return;
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<ImageGroundConnection> igc =
      std::make_shared<OrbitDataImageGroundConnection>(
          orb.orbit_data(tmin), std::make_shared<SimpleCamera>(),
          std::make_shared<SimpleDem>(100),
          std::make_shared<MemoryRasterImage>(10, 1504));
  std::vector<std::shared_ptr<ImageGroundConnection>> wrapper2{
      std::make_shared<OffsetImageGroundConnection>(igc, 1.0, 2.0),
      std::make_shared<ImageGroundConnectionCopy>(igc),
      std::make_shared<AveragedImageGroundConnection>(igc, 2, 2),
      std::make_shared<MagnifyBilinearImageGroundConnection>(igc, 2)};
  for(const auto& w : wrapper2) {
    // Saving doesn't add observers to the original
    CountObserver<ImageGroundConnection> co;
    w->add_observer(co);
    std::string d = serialize_write_string(w);
    std::shared_ptr<ImageGroundConnection> wr =
        serialize_read_string<ImageGroundConnection>(d);
    CountObserver<ImageGroundConnection> cw;
    wr->add_observer(cw);
    std::shared_ptr<ImageGroundConnection> inner;
    if(auto o = std::dynamic_pointer_cast<OffsetImageGroundConnection>(wr))
      inner = o->original_image_ground_connection();
    else if(auto cp = std::dynamic_pointer_cast<ImageGroundConnectionCopy>(wr))
      inner = cp->igc_original();
    else if(auto a =
                std::dynamic_pointer_cast<AveragedImageGroundConnection>(wr))
      inner = a->original_image_ground_connection();
    else if(auto m =
                std::dynamic_pointer_cast<MagnifyBilinearImageGroundConnection>(
                    wr))
      inner = m->original_image_ground_connection();
    BOOST_REQUIRE(inner);
    inner->dem(std::make_shared<SimpleDem>(200));
    BOOST_CHECK_EQUAL(cw.count, 1);
    // The saved one didn't see the loaded copy's change
    BOOST_CHECK_EQUAL(co.count, 0);
  }
}

BOOST_AUTO_TEST_SUITE_END()
