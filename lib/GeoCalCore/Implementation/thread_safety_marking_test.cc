#include "unit_test_support.h"
#include "geocal_build_config.h"
#include "aircraft_orbit_data.h"
#include "camera.h"
#include "calc_raster.h"
#include "camera_radial_distortion.h"
#include "coordinate_converter.h"
#include "combine_orbit.h"
#include "geocal_datum.h"
#include "geocal_rpc.h"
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
#include "orbit_data_image_ground_connection.h"
#include "orbit_offset_correction.h"
#include "orbit_piecewise_correction.h"
#include "orbit_quaternion_list.h"
#include "orbit_quaternion_list_offset.h"
#include "piecewise_linear.h"
#include "quaternion_camera.h"
#include "raster_image_multi_band_variable.h"
#include "refraction_msp.h"
#include "rsm.h"
#include "rsm_rational_polynomial.h"
#include "simple_dem.h"
#include "time_table.h"
#include "tle_orbit.h"
#include "velocity_aberration_exact.h"
#include "eci_tod.h"
#include "igc_map_projected.h"
#include "igc_array.h"
#include "igc_collection_orbit_data.h"
#include "raster_averaged.h"
#ifdef HAVE_HDF5
#include "hdf_orbit.h"
#endif
#include <atomic>
#include <thread>

using namespace GeoCal;
using namespace blitz;

// The classes marked thread safe in Phase 8 step 8.6: group 2 (the ones
// 8.3 to 8.5 made safe) and group 3 (the simple classes the
// IgcMapProjected proof uses). Each is THREAD_SAFE when everything it
// holds is, names the first member that isn't otherwise, and lists every
// member serialization saves (check_thread_safety_members, with every
// optional member set). The group 3 classes also get a hammer test, run
// under TSan.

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
  explicit LazyOrbitList(double Toff = 0)
    : korb(Time::time_pgs(173357492.32 + Toff),
           Time::time_pgs(173357492.32 + Toff) + 1000)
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

// A subclass of a marked class isn't marked, so this is a DEM that
// isn't thread safe.
class UnmarkedDem : public SimpleDem {};

// An image that has a map, an RPC and an RSM, as the source for a
// MemoryRasterImage that copies all three.
class ImageWithEverything : public MemoryRasterImage {
public:
  explicit ImageWithEverything(const MapInfo& Mi) : MemoryRasterImage(Mi) {}
  bool has_rpc() const override { return true; }
  Rpc rpc() const override { return Rpc(); }
  bool has_rsm() const override { return true; }
  std::shared_ptr<Rsm> rsm() const override
  {
    return std::make_shared<Rsm>(
        std::make_shared<RsmRationalPolynomial>(1, 1, 1, 1, 1, 1, 1, 1),
        std::make_shared<GeodeticRadianConverter>());
  }
};

std::shared_ptr<MapInfo> geodetic_map_info()
{
  return std::make_shared<MapInfo>(std::make_shared<GeodeticConverter>(), 50,
                                   60, 51, 59, 100, 100);
}

const Time kepler_t0 = Time::time_pgs(173357492.32);

// OrbitDataImageGroundConnection with every optional member set.
std::shared_ptr<OrbitDataImageGroundConnection> full_od_igc()
{
  auto korb = std::make_shared<KeplerOrbit>(kepler_t0, kepler_t0 + 100);
  auto img = std::make_shared<MemoryRasterImage>(100, 100);
  for(int i = 0; i < 100; ++i)
    for(int j = 0; j < 100; ++j)
      img->write(i, j, i * 100 + j);
  auto igc = std::make_shared<OrbitDataImageGroundConnection>(
      korb, kepler_t0 + 10,
      std::make_shared<SimpleCamera>(0, 0, 0, 123.8e-3, 18e-6, 18e-6, 100, 100),
      std::make_shared<SimpleDem>(100), img, "test",
      std::make_shared<RefractionMsp>(),
      std::make_shared<VelocityAberrationExact>());
  igc->image_mask(std::make_shared<CombinedImageMask>());
  igc->ground_mask(std::make_shared<CombinedGroundMask>());
  return igc;
}
}

namespace {
// A CalcRaster marked thread safe that reads an image that can be
// swapped, and can rebind its argument (wrongly) on request.
class SwapImageCalc : public CalcRaster {
public:
  explicit SwapImageCalc(const std::shared_ptr<RasterImage>& Img)
    : CalcRaster(Img->number_line(), Img->number_sample(), 5, 5), img(Img)
  {
  }
  GEOCAL_THREAD_SAFE(SwapImageCalc)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    CalcRaster::thread_safety_members(Res);
    thread_safety_add(Res, img);
  }
  std::shared_ptr<RasterImage> img;
  bool rebind = false;
protected:
  void calc(int Lstart, int Sstart, Array<double, 2>& Res) const override
  {
    if(rebind)
      Res.reference(Array<double, 2>(Res.rows(), Res.cols()));
    for(int i = 0; i < Res.rows(); ++i)
      for(int j = 0; j < Res.cols(); ++j)
        Res(i, j) = img->read(Lstart + i, Sstart + j);
  }
};

// A memory image that isn't marked thread safe.
class UnmarkedImage : public MemoryRasterImage {
public:
  using MemoryRasterImage::MemoryRasterImage;
  ThreadSafety thread_safety_self() const override
  {
    return ThreadSafety::NOT_THREAD_SAFE;
  }
};
} // namespace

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
  auto orb2 = std::make_shared<OrbitOffsetCorrection>(
      std::make_shared<LazyOrbitList>());
  BOOST_CHECK(reason_has(*orb2, "LazyOrbitList"));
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
  orb->add_orbit(std::make_shared<LazyOrbitList>(400));
  BOOST_CHECK(reason_has(*orb, "LazyOrbitList"));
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
  BOOST_CHECK(ipi_full->thread_safety() == ThreadSafety::THREAD_SAFE);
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
  BOOST_CHECK(igc->thread_safety() == ThreadSafety::THREAD_SAFE);
  igc->dem(std::make_shared<UnmarkedDem>());
  BOOST_CHECK(reason_has(*igc, "UnmarkedDem"));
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
  BOOST_CHECK(mi2->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(mi2);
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
  ThreadErrors errs;
  std::thread walker(errs.wrap([&] {
    while(!done)
      (void)orb->thread_unsafe_reason();
  }));
  std::vector<std::thread> fillers;
  fillers.reserve(4);
  for(int i = 0; i < 4; ++i)
    fillers.emplace_back(errs.wrap([&, i] {
      for(int j = i; j < 1000; j += 4)
        (void)orb->orbit_data(lazy->min_time() + j + 0.5);
    }));
  for(auto& f : fillers)
    f.join();
  done = true;
  walker.join();
  errs.rethrow();
  BOOST_CHECK(reason_has(*orb, "LazyOrbitList"));
}

BOOST_AUTO_TEST_CASE(kepler_orbit_and_orbit_data)
{
  auto korb = std::make_shared<KeplerOrbit>();
  BOOST_CHECK(korb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(korb);
  auto od = std::dynamic_pointer_cast<QuaternionOrbitData>(
      korb->orbit_data(kepler_t0));
  BOOST_CHECK(od->thread_safety() == ThreadSafety::THREAD_SAFE);
  // pos_ci is filled lazily (when made from CartesianFixed data), so
  // it isn't listed.
  check_thread_safety_members(od, {"Eci"});
}

BOOST_AUTO_TEST_CASE(simple_cameras)
{
  auto cam = std::make_shared<SimpleCamera>();
  BOOST_CHECK(cam->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(cam);
  auto qcam = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 100, 200, 7e-3, 8e-3, 123.8,
      FrameCoordinate(50, 100));
  BOOST_CHECK(qcam->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(qcam);
}

BOOST_AUTO_TEST_CASE(dem_datum_time_table_aberration)
{
  std::vector<std::shared_ptr<GenericObject>> objs = {
      std::make_shared<SimpleDem>(10),
      std::make_shared<SimpleDatum>(5),
      std::make_shared<ConstantSpacingTimeTable>(kepler_t0, kepler_t0 + 10),
      std::make_shared<VelocityAberrationExact>(),
      std::make_shared<GeodeticConverter>(),
      std::make_shared<Geodetic360Converter>(),
      std::make_shared<GeodeticRadianConverter>(),
      std::make_shared<GeodeticRadian2piConverter>()};
  for(const auto& obj : objs) {
    BOOST_CHECK_MESSAGE(obj->thread_safety() == ThreadSafety::THREAD_SAFE,
                        obj->thread_unsafe_reason());
    check_thread_safety_members(obj);
  }
  BOOST_CHECK(std::make_shared<UnmarkedDem>()->thread_safety() ==
              ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(memory_images_and_masks)
{
  auto mi = geodetic_map_info();
  auto img = std::make_shared<MemoryRasterImage>(*mi);
  BOOST_CHECK(img->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(img);
  // With an RPC and an RSM, which aren't marked (the reason names the
  // first one the walk reaches).
  // As a RasterImage, so this isn't the copy constructor.
  ImageWithEverything src(*mi);
  auto img2 =
      std::make_shared<MemoryRasterImage>(static_cast<const RasterImage&>(src));
  BOOST_CHECK(img2->has_rpc() && img2->has_rsm());
  // Rsm isn't marked, and doesn't list its own members (it will when
  // marked), so what it saves isn't checked here. Its converter is a
  // different class from the map's, so this doesn't skip that one.
  check_thread_safety_members(img2,
                              {"RsmId", "RsmRationalPolynomial",
                               "RsmPolynomial", "GeodeticRadianConverter"});
  BOOST_CHECK(img2->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(reason_has(*img2, "Rpc") || reason_has(*img2, "Rsm"));
  auto mb = std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(std::make_shared<MemoryRasterImage>(10, 10));
  BOOST_CHECK(mb->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(mb);
  mb->add_raster_image(img2);
  BOOST_CHECK(reason_has(*mb, "Rpc") || reason_has(*mb, "Rsm"));
  auto imask = std::make_shared<CombinedImageMask>(
      std::vector<std::shared_ptr<ImageMask>>{
          std::make_shared<CombinedImageMask>()});
  BOOST_CHECK(imask->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(imask);
  auto gmask = std::make_shared<CombinedGroundMask>(
      std::vector<std::shared_ptr<GroundMask>>{
          std::make_shared<CombinedGroundMask>()});
  BOOST_CHECK(gmask->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(gmask);
}

BOOST_AUTO_TEST_CASE(orbit_data_igc_and_copy)
{
  auto igc = full_od_igc();
  BOOST_CHECK(igc->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(igc, {"Eci"});
  // The copy, with a multiband image (which the other IGCs here don't
  // have).
  auto mb = std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(igc->image());
  auto cp = std::make_shared<ImageGroundConnectionCopy>(
      igc, igc->dem_ptr(), igc->image(), mb, "copy", igc->image_mask(),
      igc->ground_mask());
  BOOST_CHECK(cp->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(cp, {"Eci"});
  cp->dem(std::make_shared<UnmarkedDem>());
  BOOST_CHECK(reason_has(*cp, "UnmarkedDem"));
}

BOOST_AUTO_TEST_CASE(igc_collections)
{
  auto igc = full_od_igc();
  auto arr = std::make_shared<IgcArray>(
      std::vector<std::shared_ptr<ImageGroundConnection>>{igc, full_od_igc()});
  BOOST_CHECK(arr->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(arr, {"Eci"});
  arr->add_igc(std::make_shared<OrbitDataImageGroundConnection>(
      igc->orbit_data(), igc->camera(), std::make_shared<UnmarkedDem>(),
      igc->image()));
  BOOST_CHECK(reason_has(*arr, "UnmarkedDem"));
  auto korb = std::make_shared<KeplerOrbit>(kepler_t0, kepler_t0 + 100);
  auto col = std::make_shared<IgcCollectionOrbitData>(
      korb, igc->camera(), std::make_shared<SimpleDem>(100));
  col->add_image(std::make_shared<MemoryRasterImage>(10, 10), kepler_t0 + 10,
                 "image 1");
  col->add_image(std::make_shared<MemoryRasterImage>(10, 10), kepler_t0 + 20,
                 "image 2");
  BOOST_CHECK(col->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(col, {"Eci"});
  auto col2 = std::make_shared<IgcCollectionOrbitData>(
      korb, igc->camera(), std::make_shared<UnmarkedDem>());
  col2->add_image(std::make_shared<MemoryRasterImage>(10, 10), kepler_t0 + 10,
                  "image 1");
  BOOST_CHECK(reason_has(*col2, "UnmarkedDem"));
}

// The group 3 classes used from several threads at once, each result
// compared with the one calculated serially first. TSan reports a race
// in any of them (the image block reads cover Blitz's shared reference
// counts).
BOOST_AUTO_TEST_CASE(hammer)
{
  auto igc = full_od_igc();
  auto cp = std::make_shared<ImageGroundConnectionCopy>(igc);
  auto korb =
      std::dynamic_pointer_cast<OrbitDataImageGroundConnection>(igc)->orbit();
  auto tt = std::make_shared<ConstantSpacingTimeTable>(kepler_t0,
                                                       kepler_t0 + 10, 0.1);
  auto qcam = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 100, 200, 7e-3, 8e-3, 123.8,
      FrameCoordinate(50, 100));
  GeodeticConverter conv;
  Geodetic360Converter conv360;
  SimpleDatum datum(5);
  // A multiband image of the IGC's image, and a block of each read
  // serially (block reads slice the image's array, which changes the
  // shared reference count).
  auto mb = std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(cp->image());
  Array<double, 2> block_expect = cp->image()->read_double(10, 20, 30, 40);
  Array<int, 2> iblock_expect = cp->image()->read(10, 20, 30, 40);
  const int n = 40;
  std::vector<ImageCoordinate> ic_expect;
  std::vector<double> lat_expect, x_expect, pix_expect;
  std::vector<std::shared_ptr<GroundCoordinate>> gcs;
  for(int i = 0; i < n; ++i) {
    ImageCoordinate ic(2.0 * i + 0.5, 99 - 2.0 * i - 0.5);
    auto gc = cp->ground_coordinate(ic);
    gcs.push_back(gc);
    ic_expect.push_back(cp->image_coordinate(*gc));
    lat_expect.push_back(gc->latitude());
    x_expect.push_back(korb->position_cf(kepler_t0 + i)->position[0]);
    pix_expect.push_back(cp->image()->interpolate(ic.line, ic.sample));
  }
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> threads;
  threads.reserve(4);
  for(int t = 0; t < 4; ++t)
    threads.emplace_back(errs.wrap([&, t] {
      for(int rep = 0; rep < 5; ++rep)
        for(int k = 0; k < n; ++k) {
          int i = (k + t * 7) % n;
          auto u = static_cast<std::size_t>(i);
          ImageCoordinate ic(2.0 * i + 0.5, 99 - 2.0 * i - 0.5);
          auto gc = cp->ground_coordinate(ic);
          ImageCoordinate ic2 = cp->image_coordinate(*gcs[u]);
          bool ok = std::abs(gc->latitude() - lat_expect[u]) < 1e-10 &&
                    std::abs(ic2.line - ic_expect[u].line) < 1e-6 &&
                    std::abs(ic2.sample - ic_expect[u].sample) < 1e-6;
          ok = ok && std::abs(korb->position_cf(kepler_t0 + i)->position[0] -
                              x_expect[u]) < 1e-6;
          ok = ok &&
               cp->image()->interpolate(ic.line, ic.sample) == pix_expect[u];
          ok = ok && !cp->image_mask()->mask(i, i) &&
               !cp->ground_mask()->mask(*gc);
          double x, y, z;
          conv.convert_to_coordinate(*gc, x, y, z);
          ok = ok && std::abs(y - lat_expect[u]) < 1e-10;
          Time tm;
          FrameCoordinate fc;
          tt->time(ImageCoordinate(i, 5), tm, fc);
          ok = ok && std::abs(tm - (kepler_t0 + 0.1 * i)) < 1e-6;
          FrameCoordinate fc2 = qcam->frame_coordinate(
              qcam->sc_look_vector(FrameCoordinate(i, 2 * i), 0), 0);
          ok = ok && std::abs(fc2.line - i) < 1e-6 &&
               std::abs(fc2.sample - 2 * i) < 1e-6;
          ok = ok && std::abs(datum.undulation(*gc) - 5) < 1e-10;
          conv360.convert_to_coordinate(*gc, x, y, z);
          ok = ok && std::abs(y - lat_expect[u]) < 1e-10;
          ok = ok && blitz::all(cp->image()->read_double(10, 20, 30, 40) ==
                                block_expect);
          ok = ok &&
               blitz::all(cp->image()->read(10, 20, 30, 40) == iblock_expect);
          ok = ok && blitz::all(mb->raster_image(0).read_double(
                                    10, 20, 30, 40) == block_expect);
          if(!ok)
            ++bad;
        }
    }));
  for(auto& th : threads)
    th.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_CASE(calc_raster_shared_tiles)
{
  // A CalcRaster marked thread safe shares its tiles between threads:
  // per pixel reads from 8 threads of a fresh object match a serial
  // read.
  auto igc = full_od_igc();
  MapInfo mi = igc->cover(*geodetic_map_info());
  mi = mi.subset(0, 0, std::min(mi.number_x_pixel(), 40),
                 std::min(mi.number_y_pixel(), 40));
  auto avg_img = std::make_shared<MemoryRasterImage>(100, 100);
  for(int i = 0; i < 100; ++i)
    for(int j = 0; j < 100; ++j)
      avg_img->write(i, j, (i * 7 + j * 3) % 101);
  std::vector<std::shared_ptr<CalcRaster>> objs = {
      std::make_shared<IgcMapProjected>(mi, igc, 1, -1, false, 8, 8),
      std::make_shared<IgcMapProjected>(mi, igc, 3, -1, false, 8, 8),
      std::make_shared<RasterAveraged>(avg_img, 2, 2)};
  for(const auto& obj : objs) {
    BOOST_CHECK_MESSAGE(obj->thread_safety() == ThreadSafety::THREAD_SAFE,
                        obj->thread_unsafe_reason());
    // The orbit data's pos_ci is filled lazily (see
    // kepler_orbit_and_orbit_data), so it isn't listed.
    check_thread_safety_members(obj, {"Eci"});
    const int nl = obj->number_line();
    const int ns = obj->number_sample();
    Array<double, 2> expect = obj->read_double(0, 0, nl, ns);
    std::atomic<int> bad{0};
    ThreadErrors errs;
    std::vector<std::thread> th;
    th.reserve(8);
    for(int t = 0; t < 8; ++t)
      th.emplace_back(errs.wrap([&, t] {
        for(int k = 0; k < nl * ns; ++k) {
          const int u = (k * 7 + t * 13) % (nl * ns);
          const int i = u / ns;
          const int j = u % ns;
          if(obj->unchecked_read_double(i, j) != expect(i, j))
            ++bad;
        }
        // The same through a reader per row (RasterImage::Reader, the
        // shared tiles found once per row).
        for(int i = 0; i < nl - 1; ++i) {
          auto rd = obj->reader();
          for(int j = 0; j < ns - 1; ++j) {
            const double l = i + 0.25, s = j + 0.5;
            if(rd->unchecked_read_double(i, j) != expect(i, j) ||
               rd->unchecked_interpolate(l, s) !=
                   bilinear_interpolate(
                       [&](int I, int J) { return expect(I, J); }, l, s))
              ++bad;
          }
        }
      }));
    for(auto& x : th)
      x.join();
    errs.rethrow();
    BOOST_CHECK_EQUAL(bad.load(), 0);
  }
}

BOOST_AUTO_TEST_CASE(calc_raster_mode_sticks)
{
  // Read first while its image isn't thread safe: it keeps its own
  // tiles, and stays not thread safe after a thread safe image is
  // swapped in (its own tiles have no lock).
  auto c =
      std::make_shared<SwapImageCalc>(std::make_shared<UnmarkedImage>(20, 20));
  BOOST_CHECK(c->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  (void)c->unchecked_read_double(3, 4);
  c->img = std::make_shared<MemoryRasterImage>(20, 20);
  BOOST_CHECK(c->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(c->thread_unsafe_reason().contains("CalcRasterOwnTiles"));
  // Thread safe from the start: shared tiles, and a calc that rebinds
  // its argument is caught.
  auto c2 = std::make_shared<SwapImageCalc>(
      std::make_shared<MemoryRasterImage>(20, 20));
  BOOST_CHECK(c2->thread_safety() == ThreadSafety::THREAD_SAFE);
  c2->rebind = true;
  BOOST_CHECK_THROW((void)c2->unchecked_read_double(3, 4), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
