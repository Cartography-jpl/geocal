#include "unit_test_support.h"
#include "igc_rolling_shutter.h"
#include "rolling_shutter_constant_time_table.h"
#include "quaternion_camera.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "ecr.h"
#include "geocal_build_config.h"
#ifdef HAVE_HDF5
#include "hdf_orbit.h"
#endif
#include "eci_tod.h"
#include "orbit_offset_correction.h"
#include "igc_collection.h"
#include <memory>
#include <sstream>
#include <filesystem>
#include <fstream>
#include "geocal_serialize_support.h"
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
#include <boost/archive/polymorphic_binary_iarchive.hpp>
#include <boost/archive/polymorphic_binary_oarchive.hpp>
#include <array>
#endif
using namespace GeoCal;
using namespace blitz;

class IgcRollingShutterFixture : public GlobalFixture {
public:
  IgcRollingShutterFixture()
  {
    // tmin = Time::parse_time("2003-01-01T11:11:00Z");
    // orb.reset(new KeplerOrbit());
    std::string fname = test_data_dir() + "sample_orbit.h5";
    tmin = Time::time_acs(215077459.472);
#ifdef HAVE_HDF5
    std::shared_ptr<Orbit> orb_uncorr(
        new HdfOrbit<EciTod, TimeAcsCreator>(fname));
    orb = std::make_shared<OrbitOffsetCorrection>(orb_uncorr);
    orb->insert_position_time_point(tmin);
    orb->insert_attitude_time_point(tmin);
    orb->insert_attitude_time_point(tmin + 10);
#endif
    cam = std::make_shared<QuaternionCamera>(
        quat_rot("zyx", 0.1, 0.2, 0.3), 3375, 3648, 1.0 / 2500000,
        1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera::LINE_IS_Y);
    dem = std::make_shared<SimpleDem>(100);
    std::shared_ptr<RasterImage> img;
    tspace = 1e-3;
    tt = std::make_shared<RollingShutterConstantTimeTable>(
        tmin, tmin + cam->number_line(0) * tspace, tspace);
    if(orb)
      igc = std::make_shared<IgcRollingShutter>(orb, tt, cam, dem, img);
  }
  Time tmin;
  std::shared_ptr<OrbitOffsetCorrection> orb;
  std::shared_ptr<QuaternionCamera> cam;
  std::shared_ptr<Dem> dem;
  double tspace;
  std::shared_ptr<TimeTable> tt;
  std::shared_ptr<IgcRollingShutter> igc;
};

BOOST_FIXTURE_TEST_SUITE(igc_rolling_shutter, IgcRollingShutterFixture)

BOOST_AUTO_TEST_CASE(resolution)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  BOOST_CHECK_CLOSE(igc->resolution_meter(), 0.26959054043292852, 1e-2);
}

BOOST_AUTO_TEST_CASE(footprint_resolution)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;

  // Check resolution calculation. We just compare to expected results
  // we previously verified by hand.

  double lres, sres;
  igc->footprint_resolution(igc->number_line() / 2, igc->number_sample() / 2,
                            lres, sres);
  BOOST_CHECK_CLOSE(lres, 0.27269241745720268, 1e-1);
  BOOST_CHECK_CLOSE(sres, 0.26963127284746102, 1e-1);
}

BOOST_AUTO_TEST_CASE(ground_position)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  // Check ground and spacecraft position by directly calculating
  ImageCoordinate ic(100, 200);
  std::shared_ptr<OrbitData> od = orb->orbit_data(tmin + 100 * tspace);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  std::shared_ptr<GroundCoordinate> gcexpect =
      od->surface_intersect(*cam, FrameCoordinate(100, 200), *dem, 1, 0, 100);
  BOOST_CHECK(GeoCal::distance(*gc, *gcexpect) < 1e-2);
}

BOOST_AUTO_TEST_CASE(image_coordinate)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;

  // Check we get back to the original image_coordinate. Note that ==
  // is already done with a tolerance for ImageCoordinate
  ImageCoordinate ic(100, 200);
  BOOST_CHECK(igc->image_coordinate(*igc->ground_coordinate(ic)) == ic);
}

// Round trips to 0.02 pixel in line and sample, also for the first and
// last lines (finding 40: line 0 failed, the bracket test excluded its
// end, and the sample was 0.2 pixel off where the image moves fast)
BOOST_AUTO_TEST_CASE(image_coordinate_round_trip_edges)
{
  if(!orb)
    return;
  int nl = cam->number_line(0);
  for(double ln : {0.0, 1.0, nl / 2.0, nl - 2.0, nl - 1.0})
    for(double smp : {100.0, 1800.0}) {
      ImageCoordinate ic(ln, smp);
      ImageCoordinate ic2 = igc->image_coordinate(*igc->ground_coordinate(ic));
      BOOST_CHECK_MESSAGE(fabs(ic2.line - ic.line) < 0.02 &&
                              fabs(ic2.sample - ic.sample) < 0.02,
                          ic << " -> " << ic2);
    }
}

// The time tolerance follows a new time table (finding 172: it kept the
// old one's: built with a table of 100 times the spacing, the tolerance
// is 0.01 of a line of the new table, where it should be 1e-4)
BOOST_AUTO_TEST_CASE(time_table_setter_tolerance)
{
  if(!orb)
    return;
  double tspace2 = tspace * 100;
  auto igc2 = std::make_shared<IgcRollingShutter>(
      orb,
      std::make_shared<RollingShutterConstantTimeTable>(
          tmin, tmin + cam->number_line(0) * tspace2, tspace2),
      cam, dem, std::shared_ptr<RasterImage>());
  igc2->time_table(tt);
  for(const ImageCoordinate& ic :
      {ImageCoordinate(100, 200), ImageCoordinate(2000, 3000)}) {
    ImageCoordinate ic2 = igc2->image_coordinate(*igc2->ground_coordinate(ic));
    BOOST_CHECK(fabs(ic2.line - ic.line) < 0.002);
    BOOST_CHECK(fabs(ic2.sample - ic.sample) < 0.002);
  }
}

// The setters notify the observers, as do a change of the orbit and the
// camera (following a replaced camera), also after a serialization round
// trip (finding 124)
BOOST_AUTO_TEST_CASE(setters_notify)
{
  if(!orb)
    return;
  std::vector<std::shared_ptr<IgcRollingShutter>> igcs{igc};
  if(have_serialize_supported())
    igcs.push_back(
        serialize_read_string<IgcRollingShutter>(serialize_write_string(igc)));
  for(const auto& ig : igcs) {
    CountObserver<ImageGroundConnection> c;
    ig->add_observer(c);
    int n = 0;
    ig->dem(std::make_shared<SimpleDem>(10.0));
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->resolution(20);
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->band(0);
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->max_height(5000);
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->refraction(std::shared_ptr<Refraction>());
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->time_table(ig->time_table());
    BOOST_CHECK_EQUAL(c.count, ++n);
    ig->orbit(ig->orbit());
    BOOST_CHECK_EQUAL(c.count, ++n);
    auto o = std::dynamic_pointer_cast<OrbitOffsetCorrection>(ig->orbit());
    BOOST_REQUIRE(o);
    blitz::Array<double, 1> p = o->parameter();
    o->parameter(p);
    BOOST_CHECK(c.count > n);
    n = c.count;
    auto cm = std::dynamic_pointer_cast<QuaternionCamera>(ig->camera());
    BOOST_REQUIRE(cm);
    cm->focal_length(cm->focal_length());
    BOOST_CHECK(c.count > n);
    n = c.count;
    auto cam2 = std::make_shared<QuaternionCamera>(
        quat_rot("zyx", 0.1, 0.2, 0.3), 3375, 3648, 1.0 / 2500000,
        1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
        QuaternionCamera::LINE_IS_Y);
    ig->camera(cam2);
    BOOST_CHECK_EQUAL(c.count, ++n);
    cm->focal_length(cm->focal_length());
    BOOST_CHECK_EQUAL(c.count, n);
    cam2->focal_length(cam2->focal_length());
    BOOST_CHECK(c.count > n);
  }
}

BOOST_AUTO_TEST_CASE(cf_look_vector)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  // Check look vector and spacecraft position by directly calculating
  ImageCoordinate ic(100, 200);
  std::shared_ptr<OrbitData> od = orb->orbit_data(tmin + 100 * tspace);
  BOOST_CHECK(GeoCal::distance(*igc->cf_look_vector_pos(ic),
                               *od->position_cf()) < 1e-2);
  CartesianFixedLookVector cl_expect =
      od->cf_look_vector(cam->sc_look_vector(FrameCoordinate(100, 200), 0));
  BOOST_CHECK_CLOSE(cl_expect.look_vector[0],
                    igc->cf_look_vector_lv(ic)->look_vector[0], 1e-2);
  BOOST_CHECK_CLOSE(cl_expect.look_vector[1],
                    igc->cf_look_vector_lv(ic)->look_vector[1], 1e-2);
  BOOST_CHECK_CLOSE(cl_expect.look_vector[2],
                    igc->cf_look_vector_lv(ic)->look_vector[2], 1e-2);
}

BOOST_AUTO_TEST_CASE(cf_look_vector_arr)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  // Test cf_look_vector_lv by comparing a point of the array with a
  // direct calculation.
  int lstart = 10;
  int nline = 4;
  int sstart = 20;
  int nsamp = 5;
  int nsub_line = 3;
  int nsub_samp = 4;
  int integration_step = 0;
  int nintegration_step = 2;
  int line_check = 12;
  int samp_check = 23;
  int subline_check = 2;
  int subsamp_check = 2;
  Array<double, 7> cf_lv = igc->cf_look_vector_arr(
      lstart, sstart, nline, nsamp, nsub_line, nsub_samp, nintegration_step);
  std::shared_ptr<OrbitData> od = orb->orbit_data(tmin + line_check * tspace);
  Array<double, 2> cf_lv_check =
      cf_lv(line_check - lstart, samp_check - sstart, subline_check,
            subsamp_check, integration_step, Range::all(), Range::all());
  Ecr pexpect(cf_lv_check(0, 0), cf_lv_check(0, 1), cf_lv_check(0, 2));
  BOOST_CHECK(distance(*od->position_cf(), pexpect) < 1e-2);
  CartesianFixedLookVector cl_expect = od->cf_look_vector(cam->sc_look_vector(
      FrameCoordinate(
          line_check + subline_check / (static_cast<double>(nsub_line)),
          samp_check + subsamp_check / (static_cast<double>(nsub_samp))),
      0));
  BOOST_CHECK_CLOSE(cl_expect.look_vector[0], cf_lv_check(1, 0), 1e-2);
  BOOST_CHECK_CLOSE(cl_expect.look_vector[1], cf_lv_check(1, 1), 1e-2);
  BOOST_CHECK_CLOSE(cl_expect.look_vector[2], cf_lv_check(1, 2), 1e-2);
}

BOOST_AUTO_TEST_CASE(jacobian)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  igc->add_identity_gradient();
  std::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(ImageCoordinate(100, 200));
  Array<double, 2> jac_calc = igc->image_coordinate_jac_parm(*gc);

  blitz::Array<double, 1> eps(17);
  eps = 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.00001, 0.00001, 0.00001, 1e-9, 1e-9, 0.001,
  0.1, 0.1;
  Array<double, 2> jac_fd(2, eps.rows());
  Array<double, 1> p0(igc->parameter_subset());
  ImageCoordinate ic0 = igc->image_coordinate(*gc);
  for(int i = 0; i < eps.rows(); ++i) {
    Array<double, 1> p = p0.copy();
    p(i) += eps(i);
    igc->parameter_subset(p);
    ImageCoordinate ic = igc->image_coordinate(*gc);
    jac_fd(0, i) = (ic.line - ic0.line) / eps(i);
    jac_fd(1, i) = (ic.sample - ic0.sample) / eps(i);
  }
  // These are wildly different in scale, so check each item
  // separately so it can be scaled.
  for(int i = 0; i < jac_fd.rows(); ++i)
    for(int j = 0; j < jac_fd.cols(); ++j)
      if(fabs(jac_calc(i, j)) > 0)
        BOOST_CHECK_CLOSE(jac_calc(i, j), jac_fd(i, j), 3.6);
      else
        BOOST_CHECK(fabs(jac_fd(i, j)) < 2e-1);
}

BOOST_AUTO_TEST_CASE(image_coordinate_timing)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  // Run image_coordinate a number of times to check the timing.
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  for(int i = 0; i < 1000; ++i)
    ImageCoordinate ic_inner = igc->image_coordinate(*gc);
}

BOOST_AUTO_TEST_CASE(handling_outside_points)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  // Test handling ground points either before or after the coverage
  // of the Igc
  Time local_tmin = igc->time_table()->min_time();
  std::shared_ptr<OrbitData> od = igc->orbit()->orbit_data(local_tmin - 10.0);
  std::shared_ptr<GroundCoordinate> gc = od->surface_intersect(
      *igc->camera(), FrameCoordinate(0, 100), igc->dem());
  BOOST_CHECK_THROW(igc->image_coordinate(*gc), ImageGroundConnectionFailed);
  Time tmax = igc->time_table()->max_time();
  od = igc->orbit()->orbit_data(local_tmin + 10.0);
  gc = od->surface_intersect(*igc->camera(), FrameCoordinate(4000, 100),
                             igc->dem());
  BOOST_CHECK_THROW(igc->image_coordinate(*gc), ImageGroundConnectionFailed);
}

BOOST_AUTO_TEST_CASE(roll_sample_direction_not_supported)
{
  if(!orb)
    return;
  std::shared_ptr<RasterImage> img;
  BOOST_CHECK_THROW(IgcRollingShutter(orb, tt, cam, dem, img,
                                      IgcRollingShutter::ROLL_SAMPLE_DIRECTION),
                    Exception);
  BOOST_CHECK(igc->roll_direction() == IgcRollingShutter::ROLL_LINE_DIRECTION);
}

BOOST_AUTO_TEST_CASE(basic_properties)
{
  if(!orb)
    return;
  BOOST_CHECK(igc->has_time());
  BOOST_CHECK_EQUAL(igc->number_line(), cam->number_line(0));
  BOOST_CHECK_EQUAL(igc->number_sample(), cam->number_sample(0));
  BOOST_CHECK_EQUAL(igc->number_band(), 1);
  BOOST_CHECK_EQUAL(igc->band(), 0);
  BOOST_CHECK_CLOSE(igc->resolution(), 30.0, 1e-8);
  BOOST_CHECK_CLOSE(igc->max_height(), 9000.0, 1e-8);
  BOOST_CHECK(!igc->refraction());
  // Pixel time follows the time table: line i is at tmin + i * tspace
  BOOST_CHECK(fabs(igc->pixel_time(ImageCoordinate(100, 200)) -
                   (tmin + 100 * tspace)) < 1e-6);
  // Setters
  igc->band(0);
  igc->resolution(10.0);
  BOOST_CHECK_CLOSE(igc->resolution(), 10.0, 1e-8);
  igc->max_height(8000.0);
  BOOST_CHECK_CLOSE(igc->max_height(), 8000.0, 1e-8);
  igc->resolution(30.0);
  igc->max_height(9000.0);
}

BOOST_AUTO_TEST_CASE(print)
{
  if(!orb)
    return;
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(2, 2));
  IgcRollingShutter igc2(orb, tt, cam, dem, img);
  std::ostringstream os;
  os << igc2;
  BOOST_CHECK(os.str().contains("IgcRollingShutter"));
  BOOST_CHECK(os.str().contains("No refraction model included"));
  // The fixture's igc has no image (printing it used to crash)
  std::ostringstream os2;
  os2 << *igc;
  BOOST_CHECK(os2.str().contains("No image"));
}

BOOST_AUTO_TEST_CASE(approx_height)
{
  if(!orb)
    return;
  ImageCoordinate ic(100, 200);
  std::shared_ptr<OrbitData> od = orb->orbit_data(tmin + 100 * tspace);
  std::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate_approx_height(ic, 50.0);
  std::shared_ptr<GroundCoordinate> gcexpect =
      od->reference_surface_intersect_approximate(
          *cam, FrameCoordinate(100, 200), 0, 50.0);
  BOOST_CHECK(GeoCal::distance(*gc, *gcexpect) < 1e-2);
  BOOST_CHECK_SMALL(gc->height_reference_surface() - 50.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(round_trip_many_points)
{
  if(!orb)
    return;
  // Image -> ground -> image over the whole image, including points
  // near the edges of the time table.
  const auto lines = std::to_array<int>({1, 500, 1500, 2500, 3300});
  const auto samps = std::to_array<int>({0, 800, 1800, 3000, 3640});
  for(int l : lines)
    for(int s : samps) {
      ImageCoordinate ic(l, s);
      ImageCoordinate ic2 = igc->image_coordinate(*igc->ground_coordinate(ic));
      BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-2);
      BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-2);
    }
}

BOOST_AUTO_TEST_CASE(image_coordinate_with_status)
{
  if(!orb)
    return;
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  ImageCoordinate res;
  bool success = false;
  igc->image_coordinate_with_status(*gc, res, success);
  BOOST_CHECK(success);
  BOOST_CHECK(res == ic);
  // Point before the time table
  std::shared_ptr<OrbitData> od = igc->orbit()->orbit_data(tmin - 10.0);
  std::shared_ptr<GroundCoordinate> gcout = od->surface_intersect(
      *igc->camera(), FrameCoordinate(0, 100), igc->dem());
  igc->image_coordinate_with_status(*gcout, res, success);
  BOOST_CHECK(!success);
  BOOST_CHECK_THROW(igc->image_coordinate_jac_parm(*gcout),
                    ImageGroundConnectionFailed);
}

BOOST_AUTO_TEST_CASE(collinearity_residual)
{
  if(!orb)
    return;
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  // At the true image coordinate the residual is zero
  Array<double, 1> r = igc->collinearity_residual(*gc, ic);
  BOOST_CHECK_SMALL(r(0), 1e-4);
  BOOST_CHECK_SMALL(r(1), 1e-4);
  // Moving the actual coordinate by a sample offset changes the
  // residual by the opposite amount, in the sample direction only.
  r = igc->collinearity_residual(*gc, ImageCoordinate(100, 203));
  BOOST_CHECK_SMALL(r(0), 1e-4);
  BOOST_CHECK_CLOSE(r(1), -3.0, 1e-2);
}

BOOST_AUTO_TEST_CASE(collinearity_residual_jacobian)
{
  if(!orb)
    return;
  igc->add_identity_gradient();
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  Array<double, 2> jac = igc->collinearity_residual_jacobian(*gc, ic);
  int np = jac.cols() - 3;
  BOOST_CHECK_EQUAL(np, igc->parameter_subset().rows());
  Array<double, 1> r0 = igc->collinearity_residual(*gc, ic);
  // Finite difference for the cf position part (last 3 columns).
  std::shared_ptr<CartesianFixed> cf = gc->convert_to_cf();
  for(int i = 0; i < 3; ++i) {
    std::array<double, 3> p = cf->position;
    double eps = 0.1;
    p[static_cast<std::size_t>(i)] += eps;
    Ecr gc2(p[0], p[1], p[2]);
    Array<double, 1> r = igc->collinearity_residual(gc2, ic);
    BOOST_CHECK_SMALL((r(0) - r0(0)) / eps - jac(0, np + i), 1e-3);
    BOOST_CHECK_SMALL((r(1) - r0(1)) / eps - jac(1, np + i), 1e-3);
  }
  // Parameter columns. Compare the non-negligible ones with finite
  // differences, using the same step sizes as the jacobian test.
  blitz::Array<double, 1> eps(np);
  eps = 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.00001, 0.00001, 0.00001, 1e-9, 1e-9, 0.001,
  0.1, 0.1;
  BOOST_REQUIRE_EQUAL(np, 17);
  Array<double, 1> p0(igc->parameter_subset());
  for(int i = 0; i < np; ++i) {
    Array<double, 1> p = p0.copy();
    p(i) += eps(i);
    igc->parameter_subset(p);
    Array<double, 1> r = igc->collinearity_residual(*gc, ic);
    // Finite differences are noisy when the other row's derivative is huge
    // (tiny steps), so scale the tolerance by the whole column.
    double scale = std::max(fabs(jac(0, i)), fabs(jac(1, i)));
    for(int j = 0; j < 2; ++j) {
      double fd = (r(j) - r0(j)) / eps(i);
      BOOST_CHECK_SMALL(jac(j, i) - fd, 0.05 * scale + 0.2);
    }
  }
  igc->parameter_subset(p0);
}

BOOST_AUTO_TEST_CASE(replace_components)
{
  if(!orb)
    return;
  ImageCoordinate ic(100, 200);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  // Replacing the camera with an identical copy gives the same result
  igc->camera(cam);
  BOOST_CHECK(igc->image_coordinate(*gc) == ic);
  // Changing the camera focal length moves the ground point
  std::shared_ptr<QuaternionCamera> cam2 =
      std::make_shared<QuaternionCamera>(*cam);
  cam2->focal_length(cam->focal_length() * 1.01);
  igc->camera(cam2);
  BOOST_CHECK(GeoCal::distance(*igc->ground_coordinate(ic), *gc) > 0.5);
  igc->camera(cam);
  BOOST_CHECK(GeoCal::distance(*igc->ground_coordinate(ic), *gc) < 1e-3);
  // Re-setting orbit and time table
  igc->orbit(orb);
  igc->time_table(tt);
  BOOST_CHECK(igc->image_coordinate(*gc) == ic);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  if(!have_serialize_supported() || !orb)
    return;
  std::string d = serialize_write_string(igc);
  if(false)
    std::cerr << d;
  std::shared_ptr<IgcRollingShutter> igcr =
      serialize_read_string<IgcRollingShutter>(d);
  ImageCoordinate ic(100, 200);
  BOOST_CHECK(igcr->image_coordinate(*igc->ground_coordinate(ic)) == ic);
  BOOST_CHECK_MATRIX_CLOSE(igc->parameter(), igcr->parameter());
}

BOOST_AUTO_TEST_CASE(expected_points)
{
  // This take a fair chunk of time to run in debug mode, so don't normally run
  // this.
  return;
  // Skip test if we don't have HDF5 support
  if(!orb)
    return;
  if(!have_serialize_supported())
    return;
  // Run only if we have the test data.
  if(!std::filesystem::exists(
         "/data/geocal_test_data/igccol_rolling_shutter.xml"))
    return;
  std::shared_ptr<IgcCollection> igccol = serialize_read<IgcCollection>(
      "/data/geocal_test_data/igccol_rolling_shutter.xml");
  std::shared_ptr<ImageGroundConnection> local_igc =
      igccol->image_ground_connection(10);
  // Generate expected results
  if(false) {
    std::vector<ImageCoordinate> iclist;
    std::vector<std::shared_ptr<GroundCoordinate>> gclist;
    for(int i = 0; i < local_igc->number_line() - 1; i += 10)
      for(int j = 0; j < local_igc->number_sample(); j += 10) {
        ImageCoordinate ic(i + 0.5, j);
        iclist.push_back(ic);
        gclist.push_back(local_igc->ground_coordinate(ic));
      }
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
    std::ofstream os(
        "/data/geocal_test_data/igccol_rolling_shutter_test_expect.dat");
    boost::archive::polymorphic_binary_oarchive oa(os);
    oa << boost::serialization::make_nvp("iclist", iclist)
       << boost::serialization::make_nvp("gclist", gclist);
#else
    throw Exception("GeoCal was not built with boost::serialization support");
#endif
  }
  // Read previously generated test data.
  std::vector<ImageCoordinate> iclist;
  std::vector<std::shared_ptr<GroundCoordinate>> gclist;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  std::ifstream is(
      "/data/geocal_test_data/igccol_rolling_shutter_test_expect.dat");
  boost::archive::polymorphic_binary_iarchive ia(is);
  ia >> boost::serialization::make_nvp("iclist", iclist) >>
      boost::serialization::make_nvp("gclist", gclist);
#else
  throw Exception("GeoCal was not built with boost::serialization support");
#endif
  for(std::size_t i = 0; i < iclist.size(); ++i) {
    BOOST_CHECK(local_igc->image_coordinate(*gclist[i]) == iclist[i]);
    BOOST_CHECK(GeoCal::distance(*local_igc->ground_coordinate(iclist[i]),
                                 *gclist[i]) < 0.1);
  }
}

BOOST_AUTO_TEST_SUITE_END()
