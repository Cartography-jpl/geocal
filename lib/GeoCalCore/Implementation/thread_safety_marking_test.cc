#include "unit_test_support.h"
#include "geocal_build_config.h"
#include "aircraft_orbit_data.h"
#include "camera_radial_distortion.h"
#include "combine_orbit.h"
#include "geodetic.h"
#include "glas_gfm_camera.h"
#include "ground_mask.h"
#include "image_mask.h"
#include "ipi.h"
#include "ipi_image_ground_connection.h"
#include "map_info.h"
#include "memory_raster_image.h"
#include "ogr_coordinate.h"
#include "orbit_array.h"
#include "orbit_offset_correction.h"
#include "orbit_piecewise_correction.h"
#include "orbit_quaternion_list.h"
#include "orbit_quaternion_list_offset.h"
#include "piecewise_linear.h"
#include "refraction_msp.h"
#include "simple_dem.h"
#include "time_table.h"
#include "tle_orbit.h"
#include "velocity_aberration_exact.h"
#ifdef HAVE_HDF5
#include "eci_tod.h"
#include "hdf_orbit.h"
#endif
#include <atomic>
#include <thread>

using namespace GeoCal;
using namespace blitz;

// The classes marked thread safe in Phase 8 step 8.6 group 2 (the ones
// 8.3 to 8.5 made safe): each is THREAD_SAFE when everything it holds
// is, names the first member that isn't otherwise, and lists every
// member serialization saves (check_thread_safety_members, with every
// optional member set).

namespace {
const std::string test_tle =
    "1 25544U 98067A   98181.45241138  .00052817  00000-0  61391-3 0  1309\n"
    "2 25544  51.5925 252.5961 0040262 205.7224 154.0999 15.60052573  8618";

// An orbit list made from a KeplerOrbit, marked thread safe.
std::shared_ptr<OrbitQuaternionList> safe_orbit(double Toff = 0)
{
  Time t0 = Time::time_pgs(173357492.32 + Toff);
  KeplerOrbit korb(t0, t0 + 100);
  std::vector<std::shared_ptr<QuaternionOrbitData>> v;
  for(int i = 0; i <= 10; ++i)
    v.push_back(std::dynamic_pointer_cast<QuaternionOrbitData>(
        korb.orbit_data(t0 + 10.0 * i)));
  return std::make_shared<OrbitQuaternionList>(v);
}

std::shared_ptr<PiecewiseLinear> piecewise(const Time& T)
{
  Array<Time, 1> x(3);
  Array<int, 1> tp(2);
  x = T, T + 10, T + 20;
  tp = PiecewiseLinear::LINEAR, PiecewiseLinear::LINEAR_TO_ZERO;
  // One value, plus one per LINEAR segment.
  Array<double, 1> y(2);
  y = 1, 2;
  return std::make_shared<PiecewiseLinear>(x, y, tp);
}

std::shared_ptr<CameraRadialDistortion> safe_camera()
{
  Array<double, 1> k(3);
  k = -0.0073, 2.8e-5, 1.3e-8;
  return std::make_shared<CameraRadialDistortion>(
      boost::math::quaternion<double>(1, 0, 0, 0), k, 1, 5000, 7e-3, 7e-3,
      352.9, FrameCoordinate(0, 2500));
}

// Ipi with every optional member set.
std::shared_ptr<Ipi> full_ipi()
{
  auto orb = safe_orbit();
  return std::make_shared<Ipi>(orb, safe_camera(), 0, orb->min_time(),
                               orb->max_time(),
                               std::make_shared<ConstantSpacingTimeTable>(
                                   orb->min_time(), orb->max_time(), 1.0),
                               std::make_shared<RefractionMsp>(),
                               std::make_shared<VelocityAberrationExact>());
}

// The orbit lists fill their orbit data lazily, so they don't list it;
// these are the classes saved in and under it.
const std::vector<std::string> orbit_data_classes = {"QuaternionOrbitData",
                                                     "Eci", "Ecr"};

bool reason_has(const GenericObject& Obj, const std::string& S)
{
  std::string r = Obj.thread_unsafe_reason();
  BOOST_TEST_MESSAGE(r);
  return r.contains(S);
}

// An orbit list that fills its orbit data on demand, as HdfOrbit does.
class LazyOrbitList : public OrbitQuaternionList {
public:
  LazyOrbitList()
    : korb(Time::time_pgs(173357492.32), Time::time_pgs(173357492.32) + 1000)
  {
    for(int i = 0; i <= 1000; ++i)
      orbit_data_map[korb.min_time() + 1.0 * i] =
          std::shared_ptr<QuaternionOrbitData>();
    initialize();
  }
  std::shared_ptr<QuaternionOrbitData> orbit_data_create(Time T) const override
  {
    return std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(T));
  }

private:
  KeplerOrbit korb;
};
}

BOOST_FIXTURE_TEST_SUITE(thread_safety_marking, GlobalFixture)

BOOST_AUTO_TEST_CASE(orbit_quaternion_list)
{
  auto orb = safe_orbit();
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  // The orbit data is filled lazily, so it isn't listed.
  check_thread_safety_members(orb, orbit_data_classes);
  // A subclass isn't marked by its base's mark.
  BOOST_CHECK(std::make_shared<LazyOrbitList>()->thread_safety() ==
              ThreadSafety::NOT_THREAD_SAFE);
#ifdef HAVE_HDF5
  // Nor is a subclass of a marked template: HdfOrbit is an OrbitArray.
  using HdfOrbitT = HdfOrbit<EciTod, TimeAcsCreator>;
  auto horb = std::make_shared<HdfOrbitT>(test_data_dir() + "sample_orbit.h5");
  BOOST_CHECK(horb->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
#endif
}

BOOST_AUTO_TEST_CASE(orbit_array)
{
  Time t0 = Time::time_pgs(173357492.32);
  KeplerOrbit korb(t0 - 10, t0 + 30);
  int n = 11;
  Array<double, 1> tm(n);
  Array<double, 2> pos(n, 3), vel(n, 3), quat(n, 4);
  for(int i = 0; i < n; ++i) {
    Time t = t0 + 2.0 * i;
    tm(i) = t.pgs();
    auto od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t));
    for(int j = 0; j < 3; ++j) {
      pos(i, j) = od->position_ci()->position[static_cast<std::size_t>(j)];
      vel(i, j) = od->velocity_ci()[static_cast<std::size_t>(j)];
    }
    boost::math::quaternion<double> q = od->sc_to_ci();
    quat(i, 0) = q.R_component_1();
    quat(i, 1) = q.R_component_2();
    quat(i, 2) = q.R_component_3();
    quat(i, 3) = q.R_component_4();
  }
  auto orb = std::make_shared<OrbitArray_Eci_TimePgs>(tm, pos, vel, tm, quat);
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb, orbit_data_classes);
}

BOOST_AUTO_TEST_CASE(orbit_quaternion_list_offset)
{
  Array<double, 1> off(3);
  off = 10, 20, 30;
  auto orb = std::make_shared<OrbitQuaternionListOffset>(safe_orbit(), off);
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb, orbit_data_classes);
  auto orb2 = std::make_shared<OrbitQuaternionListOffset>(
      std::make_shared<LazyOrbitList>(), off);
  BOOST_CHECK(orb2->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(reason_has(*orb2, "LazyOrbitList"));
}

BOOST_AUTO_TEST_CASE(orbit_offset_correction)
{
  auto orb = std::make_shared<OrbitOffsetCorrection>(safe_orbit());
  orb->insert_position_time_point(orb->min_time() + 10);
  orb->insert_attitude_time_point(orb->min_time() + 10);
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb, orbit_data_classes);
  auto orb2 =
      std::make_shared<OrbitOffsetCorrection>(std::make_shared<KeplerOrbit>());
  BOOST_CHECK(reason_has(*orb2, "KeplerOrbit"));
}

BOOST_AUTO_TEST_CASE(orbit_piecewise_correction)
{
  auto under = safe_orbit();
  Time t = under->min_time() + 10;
  auto pl = piecewise(t);
  BOOST_CHECK(pl->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(pl);
  auto orb = std::make_shared<OrbitPiecewiseCorrection>(under, pl, piecewise(t),
                                                        piecewise(t));
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb, orbit_data_classes);
}

BOOST_AUTO_TEST_CASE(combine_orbit)
{
  auto orb = std::make_shared<CombineOrbit>();
  orb->add_orbit(safe_orbit());
  orb->add_orbit(safe_orbit(200));
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb, orbit_data_classes);
  orb->add_orbit(std::make_shared<KeplerOrbit>(
      Time::time_pgs(173357492.32 + 400), Time::time_pgs(173357492.32 + 500)));
  BOOST_CHECK(reason_has(*orb, "KeplerOrbit"));
}

BOOST_AUTO_TEST_CASE(tle_orbit)
{
  auto orb = std::make_shared<TleOrbit>(test_tle);
  BOOST_CHECK(orb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(orb);
}

BOOST_AUTO_TEST_CASE(ipi_marking)
{
  auto ipi_full = full_ipi();
  check_thread_safety_members(ipi_full, orbit_data_classes);
  // Not marked yet. When group 3 marks both, this fails: change it
  // to check THREAD_SAFE then.
  BOOST_CHECK(reason_has(*ipi_full, "ConstantSpacingTimeTable") ||
              reason_has(*ipi_full, "VelocityAberrationExact"));
  // Null members count as safe.
  auto orb = safe_orbit();
  auto ipi2 = std::make_shared<Ipi>(orb, safe_camera(), 0, orb->min_time(),
                                    orb->max_time());
  ipi2->refraction(std::make_shared<RefractionMsp>());
  BOOST_CHECK(ipi2->thread_safety() == ThreadSafety::THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(ipi_image_ground_connection)
{
  auto igc = std::make_shared<IpiImageGroundConnection>(
      full_ipi(), std::make_shared<SimpleDem>(),
      std::make_shared<MemoryRasterImage>(10, 10, 0));
  igc->image_mask(std::make_shared<CombinedImageMask>());
  igc->ground_mask(std::make_shared<CombinedGroundMask>());
  check_thread_safety_members(igc, orbit_data_classes);
  BOOST_CHECK(igc->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(igc->thread_safety_self() == ThreadSafety::THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(cameras_and_refraction)
{
  auto cam = safe_camera();
  BOOST_CHECK(cam->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(cam);
  auto gcam = std::make_shared<GlasGfmCamera>();
  BOOST_CHECK(gcam->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(gcam);
  auto ref = std::make_shared<RefractionMsp>();
  BOOST_CHECK(ref->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(ref);
}

BOOST_AUTO_TEST_CASE(map_info_and_ogr)
{
  auto ogr = OgrWrapper::from_epsg(32612);
  BOOST_CHECK(ogr->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(ogr);
  auto conv = std::make_shared<OgrCoordinateConverter>(ogr);
  BOOST_CHECK(conv->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(conv);
  auto mi = std::make_shared<MapInfo>(conv, 500000, 4000000, 501000, 3999000,
                                      100, 100);
  BOOST_CHECK(mi->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(mi);
  auto mi2 = std::make_shared<MapInfo>(std::make_shared<GeodeticConverter>(),
                                       50, 60, 51, 59, 100, 100);
  BOOST_CHECK(reason_has(*mi2, "GeodeticConverter"));
}

// One thread walks while others fill an orbit list's data lazily. TSan
// reports a race if a class lists a member its const functions fill.
BOOST_AUTO_TEST_CASE(walk_while_filling)
{
  Array<double, 1> off(3);
  off = 10, 20, 30;
  auto lazy = std::make_shared<LazyOrbitList>();
  auto orb = std::make_shared<OrbitQuaternionListOffset>(lazy, off);
  std::atomic<bool> done{false};
  std::thread walker([&] {
    while(!done)
      (void)orb->thread_unsafe_reason();
  });
  std::vector<std::thread> fillers;
  fillers.reserve(4);
  for(int i = 0; i < 4; ++i)
    fillers.emplace_back([&, i] {
      for(int j = i; j < 1000; j += 4)
        (void)orb->orbit_data(lazy->min_time() + j + 0.5);
    });
  for(auto& f : fillers)
    f.join();
  done = true;
  walker.join();
  BOOST_CHECK(reason_has(*orb, "LazyOrbitList"));
}

BOOST_AUTO_TEST_SUITE_END()
