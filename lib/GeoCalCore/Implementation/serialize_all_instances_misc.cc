// Table entries for cameras, rolling shutter, multifiles, Mspi and other
// classes that don't fit elsewhere
#include "serialize_all_instances.h"
#include "camera_radial_distortion_and_transform.h"
#include "cart_lab_multifile.h"
#include "generic_object_map.h"
#include "geodetic.h"
#include "frame_coordinate.h"
#include "igc_rolling_shutter.h"
#include "memory_raster_image.h"
#include "orbit.h"
#include "orbit_offset_correction.h"
#include "paint_class.h"
#include "quaternion_camera.h"
#include "rolling_shutter_constant_time_table.h"
#include "simple_dem.h"
#include "worldview2_cloudmask.h"
#include "raster_image_multi_band_variable.h"
#include "map_info.h"
#include "coordinate_converter.h"
#include <boost/filesystem.hpp>
#include "argus_camera.h"
#include "argus_orbit.h"
#include "ground_mspi_igc.h"
#include "ground_mspi_orbit.h"
#include "mspi_camera.h"
#include "mspi_config_file.h"
#include "mspi_gimbal.h"
#include "mspi_paraxial_transform.h"
#include "pos_export_orbit.h"
#include "quickbird_camera.h"
#include "quickbird_orbit.h"
#include "quickbird_time_table.h"
#include "spot_camera.h"
#include "spot_orbit.h"
#include "srtm_90m_dem.h"
#include "usgs_dem.h"
#include "vicar_dem.h"
#include "vicar_file.h"
#include "vicar_lite_file.h"
#include "vicar_raster_image.h"
#ifdef HAVE_MSPI_SHARED
#include "air_mspi_igc.h"
#include "air_mspi_igc_collection.h"
#include "air_mspi_l1b1.h"
#include "air_mspi_time_table.h"
#endif

using namespace GeoCal;
using namespace blitz;

namespace {
Time t0()
{
  return Time::time_pgs(215077459.472);
}

boost::shared_ptr<RasterImage> mem_img(int nl = 12, int ns = 10, int off = 0)
{
  auto img = boost::make_shared<MemoryRasterImage>(nl, ns);
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      img->write(i, j, off + i * ns + j);
  return img;
}

void check_raster(const RasterImage& a, const RasterImage& b)
{
  BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
  BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
  BOOST_CHECK_EQUAL(a(1, 2), b(1, 2));
}

boost::shared_ptr<MapInfo> map_info()
{
  boost::shared_ptr<CoordinateConverter> cc(new GeodeticConverter());
  return boost::make_shared<MapInfo>(cc, -120.0, 35.0, -119.9, 34.9, 10, 12);
}

#ifdef HAVE_MSPI_SHARED
std::string mspi(const char* f)
{
  return serialize_test_data_dir() + "mspi/" + f;
}
#endif
}

void GeoCal::add_serialize_instances_misc(SerializeInstanceTable& t)
{
  add_object<CameraRadialDistortionAndTransform>(
      t, "CameraRadialDistortionAndTransform",
      []() {
        // MRO CTX like camera, with a made up transform
        Array<double, 1> k(3), ccd_off(2), ccd_cen(2), t_off(2), tinv_off(2);
        Array<double, 2> t_m(2, 2), tinv_m(2, 2);
        k = 0.00734339259200545, -0.0000283758786362417,
        -0.0000000128419891240271;
        ccd_off = 0.5, 38.0;
        ccd_cen = 0.0, 2500.0;
        t_off = 1.0, 2.0;
        tinv_off = -1.0, -2.0;
        t_m = 1.0, 0.01, -0.01, 1.0;
        tinv_m = 1.0, -0.01, 0.01, 1.0;
        return boost::make_shared<CameraRadialDistortionAndTransform>(
            boost::math::quaternion<double>(1, 0, 0, 0), k, 1, 5000, 7e-3, 7e-3,
            352.9271664, 1, ccd_off, ccd_cen, t_off, t_m, tinv_off, tinv_m);
      },
      [](const CameraRadialDistortionAndTransform& a,
         const CameraRadialDistortionAndTransform& b) {
        BOOST_CHECK_EQUAL(a.number_sample(0), b.number_sample(0));
        FrameCoordinate fc(0.5, 1000.5);
        ScLookVector la = a.sc_look_vector(fc, 0);
        ScLookVector lb = b.sc_look_vector(fc, 0);
        for(int i = 0; i < 3; ++i)
          BOOST_CHECK_CLOSE(la.look_vector[i], lb.look_vector[i], 1e-8);
      });
  add_object<GenericObjectMap>(
      t, "GenericObjectMap",
      []() {
        auto m = boost::make_shared<GenericObjectMap>();
        boost::shared_ptr<GenericObject> g(new Geodetic(10.5, 20.5, 30.0));
        m->set_generic("g1", g);
        // Same object under two keys, should still be one object after
        // reading
        m->set_generic("g2", g);
        m->set_generic("fc", boost::make_shared<FrameCoordinate>(1.5, 2.5));
        return m;
      },
      [](const GenericObjectMap& a, const GenericObjectMap& b) {
        BOOST_CHECK_EQUAL(a.keys().size(), b.keys().size());
        BOOST_CHECK(b.get_generic("g1") == b.get_generic("g2"));
      });
  add_object<IgcRollingShutter>(
      t, "IgcRollingShutter",
      []() {
        boost::shared_ptr<Orbit> orb(new KeplerOrbit(t0(), t0() + 1000));
        auto orb_corr = boost::make_shared<OrbitOffsetCorrection>(orb);
        orb_corr->insert_position_time_point(t0());
        orb_corr->insert_attitude_time_point(t0());
        orb_corr->insert_attitude_time_point(t0() + 10);
        boost::shared_ptr<Camera> cam(new QuaternionCamera(
            quat_rot("zyx", 0.1, 0.2, 0.3), 3375, 3648, 1.0 / 2500000,
            1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
            QuaternionCamera::LINE_IS_Y));
        boost::shared_ptr<Dem> dem(new SimpleDem(100));
        // Printing an IgcRollingShutter without an image segfaults
        boost::shared_ptr<RasterImage> img = mem_img();
        double tspace = 1e-3;
        boost::shared_ptr<TimeTable> tt(new RollingShutterConstantTimeTable(
            t0(), t0() + cam->number_line(0) * tspace, tspace));
        return boost::make_shared<IgcRollingShutter>(orb_corr, tt, cam, dem,
                                                     img);
      },
      [](const IgcRollingShutter& a, const IgcRollingShutter& b) {
        BOOST_CHECK_MATRIX_CLOSE(a.parameter(), b.parameter());
        ImageCoordinate ic(100, 200);
        auto gp = a.ground_coordinate(ic);
        ImageCoordinate ica = a.image_coordinate(*gp);
        ImageCoordinate icb = b.image_coordinate(*gp);
        BOOST_CHECK_SMALL(ica.line - icb.line, 1e-6);
        BOOST_CHECK_SMALL(ica.sample - icb.sample, 1e-6);
      });
  add_object<PaintClass>(
      t, "PaintClass",
      []() {
        Array<int, 2> color(3, 3);
        color = 255, 0, 0, 0, 255, 0, 0, 0, 255;
        return boost::make_shared<PaintClass>(mem_img(12, 10, 8881), mem_img(),
                                              color);
      },
      [](const PaintClass& a, const PaintClass& b) {
        BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
        check_raster(a.raster_image(0), b.raster_image(0));
      });
  add_object<WorldView2CloudMask>(
      t, "WorldView2CloudMask",
      []() {
        RasterImageMultiBandVariable mb;
        for(int i = 0; i < 8; ++i)
          mb.add_raster_image(mem_img(12, 10, i * 5));
        return boost::make_shared<WorldView2CloudMask>(mb, 2, 50.0, 0.1);
      },
      check_raster);
  // The helper class that WorldView2CloudMask holds isn't registered
  t.back().known_round_trip_failure =
      "WorldView2CloudMaskHelper isn't registered for serialization";
  add_object<VicarCartLabMultifileSetup>(
      t, "VicarCartLabMultifileSetup",
      []() {
        auto m = boost::make_shared<VicarCartLabMultifileSetup>(map_info());
        m->file_add(0, 0, 9, 11, "fake_file.img");
        return m;
      },
      [](const VicarCartLabMultifileSetup& a,
         const VicarCartLabMultifileSetup& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
      });
  // load() reads the (fake) directory
  t.back().known_round_trip_failure =
      "CartLabMultifile::load reads the directory, which doesn't exist";

  // CartLab and Mspi classes that work from the small files in unit_test_data
  auto td = []() { return serialize_test_data_dir(); };
  add_object<MspiGimbal>(
      t, "MspiGimbal",
      []() { return boost::make_shared<MspiGimbal>(1.25, 0.5, 0.059); },
      [](const MspiGimbal& a, const MspiGimbal& b) {
        BOOST_CHECK_CLOSE(a.epsilon(), b.epsilon(), 1e-10);
        BOOST_CHECK_CLOSE(a.theta(), b.theta(), 1e-10);
        BOOST_CHECK_CLOSE(a.station_to_sc(0.3).R_component_3(),
                          b.station_to_sc(0.3).R_component_3(), 1e-8);
      });
  add_object<MspiConfigFile>(
      t, "MspiConfigFile",
      [td]() {
        return boost::make_shared<MspiConfigFile>(td() +
                                                  "mspi_config_file_test.txt");
      },
      [](const MspiConfigFile& a, const MspiConfigFile& b) {
        BOOST_CHECK_CLOSE(a.value<double>("parameter1"),
                          b.value<double>("parameter1"), 1e-10);
      });
  add_object<MspiParaxialTransform>(
      t, "MspiParaxialTransform",
      [td]() {
        return boost::make_shared<MspiParaxialTransform>(
            td() + "mspi_camera_test.config");
      },
      [](const MspiParaxialTransform& a, const MspiParaxialTransform& b) {
        double x1, y1, x2, y2;
        a.paraxial_to_real(32, 0.1, -0.2, x1, y1);
        b.paraxial_to_real(32, 0.1, -0.2, x2, y2);
        BOOST_CHECK_CLOSE(x1, x2, 1e-10);
        BOOST_CHECK_CLOSE(y1, y2, 1e-10);
      });
  add_object<MspiCamera>(
      t, "MspiCamera",
      [td]() {
        return boost::make_shared<MspiCamera>(td() + "mspi_camera_test.config");
      },
      [](const MspiCamera& a, const MspiCamera& b) {
        BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
        FrameCoordinate fc(0, 700);
        ScLookVector la = a.sc_look_vector(fc, 0);
        ScLookVector lb = b.sc_look_vector(fc, 0);
        for(int i = 0; i < 3; ++i)
          BOOST_CHECK_CLOSE(la.look_vector[i], lb.look_vector[i], 1e-8);
      });
  add_object<GroundMspiOrbit>(t, "GroundMspiOrbit", []() {
    boost::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
    return boost::make_shared<GroundMspiOrbit>(
        Time::parse_time("1996-07-03T04:13:57.987654Z") + 10, p, 40, 50, 1.7);
  });
  add_object<GroundMspiIgc>(t, "GroundMspiIgc", [td]() {
    Time tstart = Time::parse_time("1996-07-03T04:13:47.987654Z") + 10;
    boost::shared_ptr<GroundCoordinate> p(new Geodetic(50, 60, 1));
    std::vector<Time> time_tag;
    for(int i = 0; i < 3; ++i)
      time_tag.push_back(tstart + i * 5.1);
    return boost::make_shared<GroundMspiIgc>(
        tstart, p, 45.0, -10.0, 1.7, time_tag,
        td() + "ground_mspi_camera_test.config", 2);
  });
  add_object<SpotCamera>(t, "SpotCamera", []() {
    std::vector<double> psi_x(3), psi_y(3);
    psi_x[0] = -0.0095544910301;
    psi_x[1] = -0.0095545017004;
    psi_x[2] = -0.0095545133715;
    psi_y[0] = 0.067955961852;
    psi_y[1] = 0.067967964881;
    psi_y[2] = 0.067979966909;
    return boost::make_shared<SpotCamera>(psi_x, psi_y);
  });
  add_object<SpotOrbit>(t, "SpotOrbit", []() {
    blitz::Array<double, 2> eph(2, 6);
    blitz::Array<double, 2> ypr(2, 3);
    std::vector<Time> tr;
    tr.push_back(Time::time_unix(1268937566.0));
    tr.push_back(Time::time_unix(1268937596.0));
    eph = -2085112.0269, -4633286.4834, 5100226.2779, -3914.121458,
    -3891.038691, -5122.558975, -2201773.2664, -4747531.396, 4944120.8796,
    -3862.554142, -3724.717958, -5283.635313;
    ypr = 8.3039658465e-04, -4.3067777528e-04, 2.7552616219e-04,
    8.3045120787e-04, -4.3021004885e-04, 2.7427261489e-04;
    return boost::make_shared<SpotOrbit>(tr, eph, tr, ypr);
  });
  add_object<QuickBirdCamera>(t, "QuickBirdCamera", []() {
    return boost::make_shared<QuickBirdCamera>();
  });
  add_object<QuickBirdOrbit>(t, "QuickBirdOrbit", [td]() {
    return boost::make_shared<QuickBirdOrbit>(
        td() + "06JAN06033849-P1BS-005545519120_01_P001.EPH");
  });
  add_object<QuickBirdTimeTable>(
      t, "QuickBirdTimeTable",
      [td]() {
        return boost::make_shared<QuickBirdTimeTable>(
            td() + "06JAN06033849-P1BS-005545519120_01_P001.IMD");
      },
      [](const QuickBirdTimeTable& a, const QuickBirdTimeTable& b) {
        BOOST_CHECK_EQUAL(a.max_line(), b.max_line());
        BOOST_CHECK_CLOSE(a.max_time() - a.min_time(),
                          b.max_time() - b.min_time(), 1e-8);
      });
  // QuickBirdTimeTable has no serialization support at all
  t.back().known_round_trip_failure =
      "QuickBirdTimeTable isn't registered for serialization";
  add_object<ArgusCamera>(t, "ArgusCamera", []() {
    return boost::make_shared<ArgusCamera>(10.0, 20.0, 30.0, 400.0);
  });
  add_object<ArgusOrbit>(
      t, "ArgusOrbit",
      [td]() { return boost::make_shared<ArgusOrbit>(td() + "argus.csv"); },
      [](const ArgusOrbit& a, const ArgusOrbit& b) {
        BOOST_CHECK_EQUAL(a.number_row(), b.number_row());
      });
  add_object<PosExportOrbit>(
      t, "PosExportOrbit",
      [td]() {
        return boost::make_shared<PosExportOrbit>(td() + "s251_sbet_subset.txt",
                                                  Time::time_pgs(100));
      },
      [](const PosExportOrbit& a, const PosExportOrbit& b) {
        BOOST_CHECK_CLOSE(a.min_time() - b.min_time() + 1, 1.0, 1e-8);
      });
  add_object<VicarLiteFile>(
      t, "VicarLiteFile",
      [td]() { return boost::make_shared<VicarLiteFile>(td() + "vicar.img"); },
      [](const VicarLiteFile& a, const VicarLiteFile& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.read_int(0, 3, 4), b.read_int(0, 3, 4));
      });
  add_object<VicarLiteRasterImage>(
      t, "VicarLiteRasterImage",
      [td]() {
        return boost::make_shared<VicarLiteRasterImage>(td() + "vicar.img");
      },
      check_raster);
  add_object<VicarLiteDem>(
      t, "VicarLiteDem",
      [td]() { return boost::make_shared<VicarLiteDem>(td() + "vicar.img"); },
      [](const VicarLiteDem& a, const VicarLiteDem& b) {
        Geodetic g(35.9, 44.800, 100);
        BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                          b.height_reference_surface(g), 1e-8);
      });
  // The following need the VICAR RTL
  add_object<VicarFile>(
      t, "VicarFile",
      [td]() { return boost::make_shared<VicarFile>(td() + "vicar.img"); },
      [](const VicarFile& a, const VicarFile& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
      },
      []() { return VicarFile::vicar_available(); });
  add_object<VicarRasterImage>(
      t, "VicarRasterImage",
      [td]() {
        return boost::make_shared<VicarRasterImage>(td() + "vicar.img");
      },
      check_raster, []() { return VicarFile::vicar_available(); });
  add_object<VicarDem>(
      t, "VicarDem",
      [td]() { return boost::make_shared<VicarDem>(td() + "vicar.img"); },
      [](const VicarDem& a, const VicarDem& b) {
        Geodetic g(35.9, 44.800, 100);
        BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                          b.height_reference_surface(g), 1e-8);
      },
      []() { return VicarFile::vicar_available(); });
  add_object<UsgsDem>(
      t, "UsgsDem",
      [td]() {
        boost::shared_ptr<Datum> datum(new SimpleDatum(10.0));
        return boost::make_shared<UsgsDem>(td() + "usgs_dem", false, datum);
      },
      [](const UsgsDem& a, const UsgsDem& b) {
        Geodetic g(43.5, -68.5);
        BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                          b.height_reference_surface(g), 1e-8);
      });
  add_object<Srtm90mDem>(
      t, "Srtm90mDem",
      [td]() {
        boost::shared_ptr<Datum> datum(new SimpleDatum(10.0));
        return boost::make_shared<Srtm90mDem>(td() + "srtm_90m_dem", false,
                                              datum);
      },
      [](const Srtm90mDem& a, const Srtm90mDem& b) {
        Geodetic g(43.5, -68.5);
        BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                          b.height_reference_surface(g), 1e-8);
      });
#ifdef HAVE_MSPI_SHARED
  // The Mspi classes only exist when built with MSPI_SHARED. The data is in
  // unit_test_data/mspi.
  add_object<AirMspiTimeTable>(
      t, "AirMspiTimeTable",
      []() {
        return boost::make_shared<AirMspiTimeTable>(mspi("3.l1b1.hdf5"));
      },
      [](const AirMspiTimeTable& a, const AirMspiTimeTable& b) {
        BOOST_CHECK_EQUAL(a.max_line(), b.max_line());
      });
  add_object<AirMspiL1b1File>(t, "AirMspiL1b1File", []() {
    return boost::make_shared<AirMspiL1b1File>(mspi("3.l1b1.hdf5"));
  });
  add_object<AirMspiL1b1>(t, "AirMspiL1b1", []() {
    return boost::make_shared<AirMspiL1b1>(mspi("3.l1b1.hdf5"));
  });
  add_object<AirMspiIgc>(t, "AirMspiIgc", []() {
    return boost::make_shared<AirMspiIgc>(
        mspi("3.master.config"), mspi("3.nav_gimbal.hdf4"), mspi("3.l1b1.hdf5"),
        "660-I", serialize_test_data_dir() + "mspi");
  });
  add_object<AirMspiIgcCollection>(t, "AirMspiIgcCollection", []() {
    return boost::make_shared<AirMspiIgcCollection>(
        mspi("3.master.config"), mspi("3.nav_gimbal.hdf4"),
        mspi("3.l1b1_table"), "660-I", serialize_test_data_dir() + "mspi");
  });
#endif
}
