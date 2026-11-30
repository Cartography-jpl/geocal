// Phase 11 decision D6: every RasterImage class whose values can be real
// says so (copy_needs_double), and then read_double, copy and the
// in-memory copy (memory_raster_image_copy) keep the fractions. The
// test builds each class with a Float32 (or other real) source, and
// checks that every class deriving from RasterImage in the headers is
// either built here or listed with the reason it isn't, so a new class
// can't miss it.
#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "apply_mask.h"
#include "copernicus_dem.h"
#include "dem_to_raster.h"
#include "gdal_raster_image.h"
#include "geodetic.h"
#include "igc_map_projected.h"
#include "igc_simulated.h"
#include "magnify_bilinear.h"
#include "magnify_replicate.h"
#include "map_info_image_ground_connection.h"
#include "map_reprojected_image.h"
#include "memory_raster_image.h"
#include "memory_raster_image_float.h"
#include "quick_mosaic.h"
#include "raster_averaged.h"
#include "raster_subsample.h"
#include "rpc_image.h"
#include "scale_image.h"
#include "simple_dem.h"
#include "smooth_image.h"
#include "sub_raster_image.h"
#include "vicar_lite_file.h"
#include "vicar_raster_image.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace GeoCal;
using namespace blitz;

namespace {
const int nline = 20, nsamp = 20;

// The values: smooth (so interpolating them is close to them) and
// fractional everywhere.
double value(int I, int J) { return 100.25 + 1.5 * I + 0.375 * J; }

Array<double, 2> data(int Nl = nline, int Ns = nsamp)
{
  Array<double, 2> d(Nl, Ns);
  for(int i = 0; i < Nl; ++i)
    for(int j = 0; j < Ns; ++j)
      d(i, j) = value(i, j);
  return d;
}

MapInfo test_map(int Nl = nline, int Ns = nsamp)
{
  return MapInfo(std::make_shared<GeodeticConverter>(), 10.0, 11.0,
                 10.0 + 0.001 * Ns, 11.0 - 0.001 * Nl, Ns, Nl);
}

std::shared_ptr<RasterImage> memory_float()
{
  auto r = std::make_shared<MemoryRasterImageFloat>(test_map());
  r->write(0, 0, data());
  return r;
}

template<class T> std::shared_ptr<RasterImage> memory_ref()
{
  auto v = std::make_shared<std::vector<T>>(nline * nsamp);
  for(int i = 0; i < nline; ++i)
    for(int j = 0; j < nsamp; ++j)
      (*v)[static_cast<std::size_t>(i * nsamp + j)] =
          static_cast<T>(value(i, j));
  return std::make_shared<MemoryRasterImageRef<T>>(v, 0, nline, nsamp);
}

std::shared_ptr<RasterImage> gdal_float()
{
  {
    GdalRasterImage f("test_out/conform.tif", "GTiff", test_map(), 1,
                      GdalRasterImage::Float32);
    f.write(0, 0, data());
    f.close();
  }
  return std::make_shared<GdalRasterImage>("test_out/conform.tif");
}

void vicar_float(const std::string& Fname)
{
  VicarRasterImage f(Fname, test_map(), "REAL");
  f.write(0, 0, data());
  f.close();
}

// A simple RPC that sees test_map (latitude down the lines, longitude
// across the samples).
Rpc test_rpc()
{
  MapInfo mi = test_map();
  Rpc r;
  r.rpc_type = Rpc::RPC_B;
  r.line_offset = nline / 2.0;
  r.line_scale = nline / 2.0;
  r.sample_offset = nsamp / 2.0;
  r.sample_scale = nsamp / 2.0;
  r.latitude_offset = (mi.ulc_y() + mi.lrc_y()) / 2;
  r.latitude_scale = (mi.ulc_y() - mi.lrc_y()) / 2;
  r.longitude_offset = (mi.ulc_x() + mi.lrc_x()) / 2;
  r.longitude_scale = (mi.lrc_x() - mi.ulc_x()) / 2;
  r.height_offset = 0;
  r.height_scale = 100;
  r.line_numerator[2] = -1; // -latitude
  r.line_denominator[0] = 1;
  r.sample_numerator[1] = 1; // longitude
  r.sample_denominator[0] = 1;
  return r;
}

// The middle of test_map, for the classes that resample it (so the
// edges, where they fill, are left out).
MapInfo inner_map() { return test_map().subset(4, 4, 12, 12); }

std::shared_ptr<RasterImage> map_igc_image(bool Simulated)
{
  auto dem = std::make_shared<SimpleDem>(0.0);
  auto igc = std::make_shared<MapInfoImageGroundConnection>(gdal_float(), dem);
  if(Simulated)
    return std::make_shared<IgcSimulated>(igc, memory_float());
  return std::make_shared<IgcMapProjected>(inner_map(), igc);
}

std::shared_ptr<RasterImage> copernicus()
{
  // A Float32 tile of CopernicusDemData's reference map (3600 pixels a
  // degree), holding the test values.
  std::filesystem::create_directories("test_out/copernicus");
  MapInfo mi =
      MapInfo(std::make_shared<GeodeticConverter>(), 100, 1, 101, 0, 3600, 3600)
          .subset(0, 0, nsamp, nline);
  {
    GdalRasterImage f("test_out/copernicus/n0e100_cop_v1_L2.tif", "GTiff", mi,
                      1, GdalRasterImage::Float32);
    f.write(0, 0, data());
    f.close();
  }
  auto d = std::make_shared<CopernicusDemData>("test_out/copernicus", true);
  ImageCoordinate ic = d->coordinate(Geodetic(0.9999, 100.0001));
  return std::make_shared<SubRasterImage>(
      d, static_cast<int>(std::round(ic.line)),
      static_cast<int>(std::round(ic.sample)), nline, nsamp);
}

using factory = std::function<std::shared_ptr<RasterImage>()>;

// The classes built here, with a real source. Each entry names the
// classes it checks (an image wrapped in another counts for both).
struct Case {
  std::string name;
  std::vector<std::string> classes;
  factory make;
};

std::vector<Case> cases()
{
  std::vector<Case> c;
  c.push_back({"MemoryRasterImageFloat", {"MemoryRasterImageFloat"},
               memory_float});
  c.push_back({"MemoryRasterImageRef<float>", {"MemoryRasterImageRef"},
               memory_ref<float>});
  c.push_back({"MemoryRasterImageRef<double>", {"MemoryRasterImageRef"},
               memory_ref<double>});
  c.push_back({"GdalRasterImage Float32",
               {"GdalRasterImage", "RasterImageTiledFile"},
               gdal_float});
  c.push_back({"GdalRasterImage::read_all_bands Float32", {}, [] {
                 gdal_float();
                 return GdalRasterImage::read_all_bands(
                     "test_out/conform.tif")[0];
               }});
  c.push_back({"SubRasterImage", {"SubRasterImage"}, [] {
                 return std::make_shared<SubRasterImage>(gdal_float(), 2, 3,
                                                         12, 14);
               }});
  c.push_back({"RasterSubSample", {"RasterSubSample"}, [] {
                 return std::make_shared<RasterSubSample>(gdal_float(), 2, 2);
               }});
  c.push_back({"MapReprojectedImage", {"MapReprojectedImage"}, [] {
                 return std::make_shared<MapReprojectedImage>(gdal_float(),
                                                              inner_map());
               }});
  c.push_back({"RasterAveraged", {"RasterAveraged"}, [] {
                 return std::make_shared<RasterAveraged>(gdal_float(), 2, 2);
               }});
  c.push_back({"ScaleImage", {"ScaleImage"}, [] {
                 return std::make_shared<ScaleImage>(gdal_float(), 1.5);
               }});
  c.push_back({"SmoothImage", {"SmoothImage"}, [] {
                 return std::make_shared<SmoothImage>(gdal_float(), 1);
               }});
  c.push_back({"ApplyMask", {"ApplyMask"}, [] {
                 return std::make_shared<ApplyMask>(
                     gdal_float(),
                     std::make_shared<MemoryRasterImage>(nline, nsamp, 0));
               }});
  c.push_back({"MagnifyBilinear", {"MagnifyBilinear"}, [] {
                 return std::make_shared<MagnifyBilinear>(gdal_float(), 2);
               }});
  c.push_back({"MagnifyReplicate", {"MagnifyReplicate"}, [] {
                 return std::make_shared<MagnifyReplicate>(gdal_float(), 2);
               }});
  c.push_back({"QuickMosaic, NaN fill", {"QuickMosaic"}, [] {
                 std::vector<std::shared_ptr<RasterImage>> l{gdal_float()};
                 return std::make_shared<QuickMosaic>(
                     test_map(), l, -1, -1,
                     std::numeric_limits<double>::quiet_NaN());
               }});
  c.push_back({"DemToRaster", {"DemToRaster"}, [] {
                 return std::make_shared<DemToRaster>(
                     std::make_shared<SimpleDem>(100.25), test_map());
               }});
  c.push_back({"IgcMapProjected (read into memory)", {"IgcMapProjected"},
               [] { return map_igc_image(false); }});
  c.push_back({"IgcSimulated (read into memory)", {"IgcSimulated"},
               [] { return map_igc_image(true); }});
  c.push_back({"RpcImage (averaged in memory)", {"RpcImage"}, [] {
                 return std::make_shared<RpcImage>(
                     gdal_float(), test_rpc(),
                     std::make_shared<SimpleDem>(0.0), inner_map(), 2);
               }});
  c.push_back({"CopernicusDemData Float32 tile",
               {"CopernicusDemData", "RasterMultifile", "CartLabMultifile",
                "GdalCartLabMultifile"},
               copernicus});
  c.push_back({"VicarLiteRasterImage REAL", {"VicarLiteRasterImage"}, [] {
                 vicar_float("test_out/conform_lite.img");
                 return std::make_shared<VicarLiteRasterImage>(
                     "test_out/conform_lite.img");
               }});
  c.push_back({"VicarRasterImage REAL", {"VicarRasterImage"}, [] {
                 vicar_float("test_out/conform_vicar.img");
                 return std::make_shared<VicarRasterImage>(
                     "test_out/conform_vicar.img");
               }});
  return c;
}

// The classes deriving from RasterImage that aren't built above, and why.
const std::map<std::string, std::string>& not_built()
{
  static const std::map<std::string, std::string> m = {
      {"RasterImage", "abstract"},
      {"RasterImageVariable", "abstract"},
      {"CalcRaster",
       "abstract; copy_needs_double is true and read_double is its own "
       "(calc), for every CalcRaster: checked through its subclasses here"},
      {"VicarCartLabMultifile", "abstract (a RasterMultifile)"},
      {"VicarCartLabMultifileSetup", "abstract (a RasterMultifile)"},
      {"MemoryRasterImage", "int by design (memory_raster_image_copy picks "
                            "MemoryRasterImageFloat for real values)"},
      {"ConstantRasterImage", "an int value by construction"},
      {"ImagePointDisplay", "a Byte display image (a GdalRasterImage)"},
      {"ContextSqrtDecodeImage", "decodes integer DN (a CalcRaster)"},
      {"MaterialDetect", "class numbers (a CalcRaster)"},
      {"WorldView2CloudMask", "a mask (a CalcRaster)"},
      {"GeometricModelImage", "a CalcRaster; needs a GeometricModel"},
      {"IgcSimulatedRayCaster", "a CalcRaster; needs a ray caster"},
      {"RasterImageWrapCvdNorm", "a CalcRaster over DoughnutAverage"},
      {"RasterImageWrapPandif", "a CalcRaster over DoughnutAverage"},
      {"Landsat7Global", "a CartLabMultifile of integer Landsat tiles"},
      {"Landsat7Panchromatic", "a CartLabMultifile of integer Landsat tiles"},
      {"SrtmDemData", "a CartLabMultifile, as CopernicusDemData (HALF tiles)"},
      {"SrtmLwmData", "a CartLabMultifile land water mask"},
      {"CopernicusLwmData", "a CartLabMultifile land water mask"},
      {"TrexDemData", "a CartLabMultifile, as CopernicusDemData (HALF tiles)"},
      {"TrexLwmData", "a CartLabMultifile land water mask"},
      {"GdalTrexDemData", "a CartLabMultifile, as CopernicusDemData"},
      {"AirMspiL1b1",
       "MSPI-Shared, not built here: a float TiledFile, so "
       "RasterImageTiledFile::copy_needs_double is true"},
      {"Srtm90mData", "MSPI-Shared, not built here (a RasterMultifile)"},
      {"UsgsDemData", "MSPI-Shared, not built here (a RasterMultifile)"},
  };
  return m;
}

// Every class deriving from RasterImage (directly or not) in the headers
// under Dir.
std::set<std::string> raster_image_classes(const std::filesystem::path& Dir)
{
  const std::regex cls(R"(class\s+(\w+)\s*(?:final\s*)?:\s*([^{;]*)\{)");
  const std::regex base(R"((?:public|protected|private)\s+(?:virtual\s+)?([\w:]+))");
  std::map<std::string, std::set<std::string>> parents;
  for(const auto& f : std::filesystem::recursive_directory_iterator(Dir)) {
    if(f.path().extension() != ".h")
      continue;
    std::ifstream in(f.path());
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string s = ss.str();
    for(std::sregex_iterator i(s.begin(), s.end(), cls), e; i != e; ++i) {
      const std::string bases = (*i)[2];
      for(std::sregex_iterator k(bases.begin(), bases.end(), base), ke;
          k != ke; ++k) {
        std::string b = (*k)[1];
        parents[(*i)[1]].insert(b.substr(b.rfind(':') == std::string::npos
                                             ? 0
                                             : b.rfind(':') + 1));
      }
    }
  }
  std::set<std::string> res{"RasterImage"};
  for(bool changed = true; changed;) {
    changed = false;
    for(const auto& [c, b] : parents)
      if(!res.contains(c))
        for(const auto& p : b)
          if(res.contains(p)) {
            res.insert(c);
            changed = true;
            break;
          }
  }
  return res;
}

void check_real_values(const RasterImage& Img)
{
  const int nl = Img.number_line();
  const int ns = Img.number_sample();
  BOOST_CHECK(Img.copy_needs_double());
  Array<double, 2> d = Img.read_double(0, 0, nl, ns);
  // read_double against interpolate at the whole pixels (interpolate
  // reads unchecked_read_double)
  bool fraction = false;
  double max_diff = 0;
  for(int i = 0; i < nl - 1; ++i)
    for(int j = 0; j < ns - 1; ++j) {
      max_diff = std::max(max_diff, std::abs(d(i, j) - Img.interpolate(i, j)));
      if(std::abs(d(i, j) - std::round(d(i, j))) > 1e-3)
        fraction = true;
    }
  BOOST_CHECK_SMALL(max_diff, 1e-6);
  BOOST_CHECK(fraction); // there is a fraction to lose
  // copy keeps the fractions
  MemoryRasterImageFloat out(nl, ns);
  GeoCal::copy(Img, out);
  Array<double, 2> diff(blitz::abs(out.data() - d));
  BOOST_CHECK_SMALL(blitz::max(diff), 1e-6);
  // and so does the in-memory copy
  std::shared_ptr<RasterImage> m = memory_raster_image_copy(Img);
  diff = blitz::abs(m->read_double(0, 0, nl, ns) - d);
  BOOST_CHECK_SMALL(blitz::max(diff), 1e-6);
}
}

BOOST_FIXTURE_TEST_SUITE(raster_image_conformance, GlobalFixture)

BOOST_AUTO_TEST_CASE(real_values)
{
  for(const Case& c : cases()) {
    if(c.name.starts_with("Vicar") && !VicarFile::vicar_available())
      continue;
    BOOST_TEST_CONTEXT(c.name)
    {
      try {
        check_real_values(*c.make());
      } catch(const std::exception& e) {
        BOOST_ERROR(e.what());
      }
    }
  }
}

BOOST_AUTO_TEST_CASE(every_class_listed)
{
  std::set<std::string> listed;
  for(const Case& c : cases())
    listed.insert(c.classes.begin(), c.classes.end());
  for(const auto& [c, why] : not_built())
    listed.insert(c);
  std::set<std::string> found =
      raster_image_classes(std::filesystem::path(test_data_dir()) / ".." / "lib");
  BOOST_CHECK(found.size() > 40);
  for(const auto& c : found)
    BOOST_CHECK_MESSAGE(listed.contains(c),
                        "RasterImage class "
                            << c
                            << " is not in raster_image_conformance_test.cc: "
                               "add a case with a real source, or say why not");
  for(const auto& c : listed)
    BOOST_CHECK_MESSAGE(found.contains(c), "Listed class " << c
                                                           << " isn't found");
}

BOOST_AUTO_TEST_SUITE_END()
