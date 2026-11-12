// Table entries for DEMs, datums and other classes that read external data.
// Entries whose data isn't available (TREX, Copernicus, Mars MOLA,
// DID datum, SPICE shape kernels at JPL paths) are skipped at
// runtime, as the existing tests for these classes do.
#include "serialize_all_instances.h"
#include "copernicus_dem.h"
#include "did_datum.h"
#include "geocal_datum.h"
#include "geodetic.h"
#include "landsat7_global.h"
#include "landsat7_panchromatic.h"
#include "mola_dem_file.h"
#include "planet_coordinate.h"
#include "spice_dem.h"
#include "spice_helper.h"
#include "srtm_dem.h"
#include "trex_dem.h"
#include "vicar_file.h"
#include <boost/filesystem.hpp>
#include <cstdlib>

using namespace GeoCal;
using namespace blitz;

namespace {
// True if F() runs without throwing. Used to find out if the data a class
// needs is present.
template<class F> bool works(F Func)
{
  try {
    Func();
    return true;
  } catch(const std::exception&) {
    return false;
  }
}

template<class D> void check_dem_height(const D& a, const D& b)
{
  Geodetic g(34.2, -118.03);
  BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                    b.height_reference_surface(g), 1e-6);
}

// SrtmDem uses the small synthetic tile set in unit_test_data/srtm_synthetic.
bool have_srtm()
{
  return boost::filesystem::is_directory(serialize_test_data_dir() +
                                         "srtm_synthetic");
}

// Reading an archive creates a default SrtmDem() before filling it in, which
// reads the directory from ELEV_ROOT. So we set ELEV_ROOT while we use the
// entry, and restore it afterwards (other tests use ELEV_ROOT to find the
// real SRTM data, and should not find the synthetic data).
class ScopedElevRoot {
public:
  ScopedElevRoot()
  {
    const char* old = getenv("ELEV_ROOT");
    had_old = (old != nullptr);
    if(old)
      old_value = old;
    setenv("ELEV_ROOT", (serialize_test_data_dir() + "srtm_synthetic").c_str(),
           1);
  }
  ScopedElevRoot(const ScopedElevRoot&) = delete;
  ScopedElevRoot& operator=(const ScopedElevRoot&) = delete;
  ~ScopedElevRoot()
  {
    if(had_old)
      setenv("ELEV_ROOT", old_value.c_str(), 1);
    else
      unsetenv("ELEV_ROOT");
  }
private:
  bool had_old;
  std::string old_value;
};

void use_scoped_elev_root(SerializeInstance& E)
{
  auto print = E.print;
  auto write = E.write;
  auto check = E.check;
  E.print = [print]() {
    ScopedElevRoot er;
    return print();
  };
  E.write = [write]() {
    ScopedElevRoot er;
    return write();
  };
  E.check = [check](const std::string& Xml) {
    ScopedElevRoot er;
    check(Xml);
  };
  auto rewrite = E.rewrite;
  E.rewrite = [rewrite](const std::string& Xml) {
    ScopedElevRoot er;
    return rewrite(Xml);
  };
}

void check_srtm_height(const SrtmDem& a, const SrtmDem& b)
{
  Geodetic g(34.5, -118.99985);
  BOOST_CHECK_CLOSE(a.height_reference_surface(g),
                    b.height_reference_surface(g), 1e-6);
  // Known value, from the synthetic data (see make_tiles.py)
  BOOST_CHECK_CLOSE(b.height_datum(g), 2001.58, 1e-6);
  BOOST_CHECK_CLOSE(b.height_reference_surface(g), 2011.58, 1e-6);
}

bool have_trex()
{
  return VicarFile::vicar_available() && works([]() {
           TrexDem d;
           d.height_reference_surface(Geodetic(34.2, -118.03));
         });
}

bool have_gdal_trex()
{
  return works([]() {
    GdalTrexDem d;
    d.height_reference_surface(Geodetic(34.2, -118.03));
  });
}

bool have_copernicus()
{
  return VicarFile::vicar_available() && works([]() {
           CopernicusDem d;
           d.height_reference_surface(Geodetic(34.2, -118.03));
         });
}

const char* mola_file = "/raid26/marsdem/meg128/megr44n270hb.lbl";
const char* did_file =
    "/data/bank/anc/DID/MeanSeaLevel/current/geoid_2160h_4320w.half";
// Landsat 7 uses the synthetic tiles in unit_test_data/landsat7_synthetic
std::string l7_dir()
{
  return serialize_test_data_dir() + "landsat7_synthetic";
}
const char* spice_files[] = {
    "/data/smyth/DawnGpuWork/SPC170222/SHAPE_SPC170222_1024.bds",
    "/data/smyth/DawnGpuWork/SPC170222/dawn_ceres_SPC170222.tpc",
    "/data/smyth/DawnGpuWork/SPC170222/traj_ceres18c.bsp"};

bool have_spice_dem()
{
  return SpiceHelper::spice_available() &&
         boost::filesystem::exists(spice_files[0]) &&
         boost::filesystem::exists(spice_files[1]) &&
         boost::filesystem::exists(spice_files[2]);
}
}

void GeoCal::add_serialize_instances_dem(SerializeInstanceTable& t)
{
  add_object<PlanetSimpleDem>(
      t, "PlanetSimpleDem",
      []() {
        return boost::make_shared<PlanetSimpleDem>(
            12.5, PlanetConstant::MARS_NAIF_CODE);
      },
      [](const PlanetSimpleDem& a, const PlanetSimpleDem& b) {
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
        Planetocentric gp(10, 20, 0, PlanetConstant::MARS_NAIF_CODE);
        BOOST_CHECK_CLOSE(a.height_reference_surface(gp),
                          b.height_reference_surface(gp), 1e-8);
      });
  add_object<SrtmDem>(
      t, "SrtmDem",
      []() {
        return boost::make_shared<SrtmDem>(
            serialize_test_data_dir() + "srtm_synthetic", true,
            boost::shared_ptr<Datum>(new SimpleDatum(10.0)));
      },
      check_srtm_height, have_srtm);
  use_scoped_elev_root(t.back());
  add_object<SrtmDemData>(
      t, "SrtmDemData",
      []() {
        return boost::make_shared<SrtmDemData>(serialize_test_data_dir() +
                                               "srtm_synthetic");
      },
      [](const SrtmDemData& a, const SrtmDemData& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
        BOOST_CHECK_EQUAL(a(2, 3), b(2, 3));
        // Known value, from the synthetic data (see make_tiles.py)
        BOOST_CHECK_EQUAL(b(2, 3), 11005);
      },
      have_srtm);
  add_object<SrtmLwmData>(
      t, "SrtmLwmData",
      []() {
        return boost::make_shared<SrtmLwmData>(serialize_test_data_dir() +
                                               "srtm_synthetic");
      },
      [](const SrtmLwmData& a, const SrtmLwmData& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a(100, 3), b(100, 3));
        BOOST_CHECK_EQUAL(b(100, 3), 3);
      },
      have_srtm);
  add_object<TrexDem>(
      t, "TrexDem", []() { return boost::make_shared<TrexDem>(); },
      check_dem_height<TrexDem>, have_trex);
  add_object<GdalTrexDem>(
      t, "GdalTrexDem", []() { return boost::make_shared<GdalTrexDem>(); },
      check_dem_height<GdalTrexDem>, have_gdal_trex);
  add_object<CopernicusDem>(
      t, "CopernicusDem", []() { return boost::make_shared<CopernicusDem>(); },
      check_dem_height<CopernicusDem>, have_copernicus);
  add_object<MolaDemFile>(
      t, "MolaDemFile",
      []() { return boost::make_shared<MolaDemFile>(mola_file); },
      [](const MolaDemFile& a, const MolaDemFile& b) {
        Planetocentric gp(22.1074, -19.9284, 0, PlanetConstant::MARS_NAIF_CODE);
        BOOST_CHECK_CLOSE(a.height_reference_surface(gp),
                          b.height_reference_surface(gp), 1e-8);
      },
      []() { return boost::filesystem::exists(mola_file); });
  add_object<DidDatum>(
      t, "DidDatum", []() { return boost::make_shared<DidDatum>(did_file); },
      [](const DidDatum& a, const DidDatum& b) {
        BOOST_CHECK_CLOSE(a.undulation(Geodetic(40, -100, 0)),
                          b.undulation(Geodetic(40, -100, 0)), 1e-8);
      },
      []() { return boost::filesystem::exists(did_file); });
  add_object<Landsat7Panchromatic>(
      t, "Landsat7Panchromatic",
      []() { return boost::make_shared<Landsat7Panchromatic>(l7_dir()); },
      [](const Landsat7Panchromatic& a, const Landsat7Panchromatic& b) {
        // Value from the synthetic data (see make_tiles.py there)
        Geodetic g(45 - 1.5 / 7580, -75 + 0.5 / 7580);
        double expect =
            20000 + 7580 * (g.longitude() + 80) + 7580 * (g.latitude() - 50);
        BOOST_CHECK_CLOSE(a.interpolate(a.coordinate(g)), expect, 1e-8);
        BOOST_CHECK_CLOSE(b.interpolate(b.coordinate(g)), expect, 1e-8);
      },
      []() { return boost::filesystem::is_directory(l7_dir()); });
  add_object<Landsat7Global>(
      t, "Landsat7Global",
      []() {
        return boost::make_shared<Landsat7Global>(l7_dir(),
                                                  Landsat7Global::BAND62);
      },
      [](const Landsat7Global& a, const Landsat7Global& b) {
        Geodetic g(45 - 1.5 / 1895, -75 + 0.5 / 1895);
        double expect =
            20000 + 1895 * (g.longitude() + 80) + 1895 * (g.latitude() - 50);
        BOOST_CHECK_CLOSE(a.interpolate(a.coordinate(g)), expect, 1e-8);
        BOOST_CHECK_CLOSE(b.interpolate(b.coordinate(g)), expect, 1e-8);
      },
      []() { return boost::filesystem::is_directory(l7_dir()); });
  add_object<SpiceDem>(
      t, "SpiceDem",
      []() {
        std::vector<std::string> klist(spice_files, spice_files + 3);
        return boost::make_shared<SpiceDem>(
            2000001, Time::parse_time("2016-01-01T00:00:00Z"), klist);
      },
      [](const SpiceDem& a, const SpiceDem& b) {
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
        BOOST_CHECK_EQUAL(a.kernel_list().kernel_list()[0],
                          b.kernel_list().kernel_list()[0]);
      },
      have_spice_dem);
}
