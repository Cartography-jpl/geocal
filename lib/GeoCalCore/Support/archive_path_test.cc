#include "unit_test_support.h"
#include "archive_path.h"
#include "gdal_raster_image.h"
#include "gdal_dem.h"
#include "vicar_lite_file.h"
#include "geodetic.h"
#include "geocal_datum.h"
#include "pos_export_orbit.h"
#include "spice_kernel_list.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(archive_path, GlobalFixture)

BOOST_AUTO_TEST_CASE(constructor)
{
  std::string cwd = std::filesystem::current_path().string();
  // Joined to the current directory, not normalized ("." and ".." are
  // left for the operating system, which follows symlinks).
  ArchivePath p("sub/../img.tif");
  BOOST_CHECK_EQUAL(p.written(), "sub/../img.tif");
  BOOST_CHECK_EQUAL(p.resolved(), cwd + "/sub/../img.tif");
  BOOST_CHECK(p.kind() == ArchivePath::Kind::PATH);
  // Absolute names as they are, including GDAL's "/vsizip//abs" form.
  BOOST_CHECK_EQUAL(ArchivePath("/data/x/./img.tif").resolved(),
                    "/data/x/./img.tif");
  BOOST_CHECK_EQUAL(ArchivePath("/vsizip//data/a.zip/img.tif").resolved(),
                    "/vsizip//data/a.zip/img.tif");
  // DRIVER:"file"rest: the file part is resolved.
  ArchivePath q("HDF5:\"f.h5\"://group/data");
  BOOST_CHECK(q.kind() == ArchivePath::Kind::QUOTED_FILE);
  BOOST_CHECK_EQUAL(q.resolved(), "HDF5:\"" + cwd + "/f.h5\"://group/data");
  // Other GDAL names: not paths.
  ArchivePath n("NETCDF:f.nc:var");
  BOOST_CHECK(n.kind() == ArchivePath::Kind::NOT_PATH);
  BOOST_CHECK_EQUAL(n.resolved(), "NETCDF:f.nc:var");
  BOOST_CHECK(ArchivePath("<VRTDataset rasterXSize=\"1\"/>").kind() ==
              ArchivePath::Kind::NOT_PATH);
  // A file name with a ':' that exists is a path (GDAL tries the file
  // first too); with Always_path every name is.
  std::ofstream("img_2026-11-25T08:44:41.tif") << "x";
  BOOST_CHECK(ArchivePath("img_2026-11-25T08:44:41.tif").kind() ==
              ArchivePath::Kind::PATH);
  BOOST_CHECK(ArchivePath("new_2026-11-25T08:44:41.tif").kind() ==
              ArchivePath::Kind::NOT_PATH);
  BOOST_CHECK_EQUAL(ArchivePath("new_2026-11-25T08:44:41.tif", true).resolved(),
                    cwd + "/new_2026-11-25T08:44:41.tif");
  // Environment style names, even with Always_path.
  BOOST_CHECK(ArchivePath("$mro/kernels/fk/mro_v16.tf", true).kind() ==
              ArchivePath::Kind::NOT_PATH);
  BOOST_CHECK_EQUAL(ArchivePath("$mro/x.tf").resolved(), "$mro/x.tf");
  BOOST_CHECK(ArchivePath().empty());
  BOOST_CHECK(ArchivePath("").resolved().empty());
  // Error messages give both names when they differ.
  BOOST_CHECK_EQUAL(p.description(),
                    "sub/../img.tif (resolved to " + p.resolved() + ")");
  BOOST_CHECK_EQUAL(ArchivePath("/a.tif").description(), "/a.tif");
}

BOOST_AUTO_TEST_CASE(base_directory)
{
  // While an archive is read, relative names are relative to its
  // directory, as when loading changed the current directory.
  ArchiveBaseDirectory b("/data/run1");
  ArchivePath p("img.tif");
  BOOST_CHECK_EQUAL(p.written(), "img.tif");
  BOOST_CHECK_EQUAL(p.resolved(), "/data/run1/img.tif");
  BOOST_CHECK_EQUAL(ArchivePath("../other/img.tif").resolved(),
                    "/data/run1/../other/img.tif");
  BOOST_CHECK_EQUAL(ArchivePath("/abs/img.tif").resolved(), "/abs/img.tif");
  BOOST_CHECK_EQUAL(ArchivePath("HDF5:\"f.h5\":x").resolved(),
                    "HDF5:\"/data/run1/f.h5\":x");
}

BOOST_AUTO_TEST_CASE(base_directory_absolute)
{
  // A relative base directory is made absolute when it is set, so a name
  // resolved against it doesn't follow a later change of the current
  // directory. An empty one (nothing being read) stays empty.
  std::filesystem::path cwd = std::filesystem::current_path();
  BOOST_CHECK(archive_base_directory().empty());
  {
    ArchiveBaseDirectory b("run1");
    BOOST_CHECK_EQUAL(archive_base_directory(), cwd / "run1");
    BOOST_CHECK_EQUAL(ArchivePath("img.tif").resolved(),
                      (cwd / "run1/img.tif").string());
    {
      ArchiveBaseDirectory b2("");
      BOOST_CHECK(archive_base_directory().empty());
    }
    BOOST_CHECK_EQUAL(archive_base_directory(), cwd / "run1");
  }
  BOOST_CHECK(archive_base_directory().empty());
  // And after reading an archive.
  if(have_serialize_supported()) {
    std::filesystem::create_directories("run2");
    serialize_write("run2/p.xml", std::make_shared<SimpleDatum>(10));
    BOOST_CHECK(serialize_read<SimpleDatum>("run2/p.xml"));
    BOOST_CHECK(archive_base_directory().empty());
  }
}

BOOST_AUTO_TEST_CASE(save_dot)
{
  // A directory saved as "." (AirMspiIgcCollection's empty base
  // directory): "." in place, relative from another directory. An empty
  // name is kept as it is, so it can't be used for this.
  ArchiveWriteDirectory w("/data/run2");
  BOOST_CHECK_EQUAL(archive_save_path(".", "/data/run1").string(), "../run1");
  BOOST_CHECK_EQUAL(archive_save_path("", "/data/run1").string(), "");
}

BOOST_AUTO_TEST_CASE(not_path)
{
  ArchivePath p = ArchivePath::not_path("INP Instance: 2");
  BOOST_CHECK(p.kind() == ArchivePath::Kind::NOT_PATH);
  BOOST_CHECK_EQUAL(p.resolved(), "INP Instance: 2");
  BOOST_CHECK_EQUAL(p.save_name(), "INP Instance: 2");
  // Even a name that looks like a quoted GDAL file.
  ArchivePath q = ArchivePath::not_path("HDF5:\"f.h5\":x");
  BOOST_CHECK_EQUAL(q.resolved(), "HDF5:\"f.h5\":x");
  BOOST_CHECK_EQUAL(q.save_name(), "HDF5:\"f.h5\":x");
}

BOOST_AUTO_TEST_CASE(save_name)
{
  // Directories that don't exist: the names are compared lexically
  // (std::filesystem::weakly_canonical leaves them as they are).
  ArchivePath p = [] {
    ArchiveBaseDirectory b("/data/run1");
    return ArchivePath("img.tif");
  }();
  ArchivePath q = [] {
    ArchiveBaseDirectory b("/data/run1");
    return ArchivePath("HDF5:\"f.h5\"://x");
  }();
  BOOST_CHECK(archive_write_directory().empty());
  // Not writing to a file (a string at the top level): absolute.
  BOOST_CHECK_EQUAL(p.save_name(), "/data/run1/img.tif");
  BOOST_CHECK_EQUAL(q.save_name(), "HDF5:\"/data/run1/f.h5\"://x");
  {
    // Another directory: relative to it.
    ArchiveWriteDirectory w("/data/run2");
    BOOST_CHECK_EQUAL(p.save_name(), "../run1/img.tif");
    BOOST_CHECK_EQUAL(q.save_name(), "HDF5:\"../run1/f.h5\"://x");
    {
      // Nested scopes restore the outer one; an empty one clears it.
      ArchiveWriteDirectory w2{std::filesystem::path()};
      BOOST_CHECK_EQUAL(p.save_name(), "/data/run1/img.tif");
    }
    BOOST_CHECK_EQUAL(p.save_name(), "../run1/img.tif");
    // Absolute and non-path names are saved as written.
    BOOST_CHECK_EQUAL(ArchivePath("/abs/img.tif").save_name(), "/abs/img.tif");
    BOOST_CHECK_EQUAL(ArchivePath("NETCDF:f.nc:v").save_name(),
                      "NETCDF:f.nc:v");
    BOOST_CHECK(ArchivePath().save_name().empty());
    // Per thread: another thread sees no write directory.
    std::filesystem::path other("x");
    ThreadErrors errs;
    std::thread(errs.wrap([&] { other = archive_write_directory(); })).join();
    errs.rethrow();
    BOOST_CHECK(other.empty());
  }
  {
    // Only the root in common: absolute.
    ArchiveWriteDirectory w("/other/tree");
    BOOST_CHECK_EQUAL(p.save_name(), "/data/run1/img.tif");
  }
  BOOST_CHECK(archive_write_directory().empty());
}

BOOST_AUTO_TEST_CASE(symlinks)
{
  // A ".." after a symlink is left for the operating system, and the
  // saved name compares physical paths, so a symlinked directory gives
  // the same names as the real one.
  namespace fs = std::filesystem;
  fs::path cwd = fs::current_path();
  fs::create_directories("real/a");
  fs::create_directories("real/b");
  std::ofstream("real/x.tif") << "x";
  std::ofstream("real/b/y.tif") << "y";
  fs::create_directory_symlink(cwd / "real/a", "link");
  // link/.. is real/, not the current directory.
  ArchivePath p("link/../x.tif");
  BOOST_CHECK(fs::exists(p.resolved()));
  BOOST_CHECK(!fs::exists("x.tif"));
  // Saved through a symlinked write directory: the same relative name as
  // through the real one, not one climbing out to the root and back.
  ArchivePath y((cwd / "real/b/y.tif").string());
  ArchivePath yr = [&] {
    ArchiveBaseDirectory b(cwd / "real/b");
    return ArchivePath("y.tif");
  }();
  {
    ArchiveWriteDirectory w(cwd / "link");
    BOOST_CHECK_EQUAL(yr.save_name(), "../b/y.tif");
  }
  {
    ArchiveWriteDirectory w(cwd / "real/a");
    BOOST_CHECK_EQUAL(yr.save_name(), "../b/y.tif");
  }
  // Saved in place: the name as written, unchanged.
  {
    ArchiveWriteDirectory w(cwd / "real/b");
    BOOST_CHECK_EQUAL(yr.save_name(), "y.tif");
  }
}

namespace {
std::string file_text(const std::string& Fname)
{
  std::ifstream f(Fname);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}

// A small GeoTIFF with map info, so it can also be read as a Dem.
void write_image(const std::string& Fname)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.75, 36.0,
             25, 20);
  GdalRasterImage out(Fname, "GTiff", mi, 1, GdalRasterImage::Float32);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 25; ++j)
      out.write(i, j, (i * 0.5 + j));
}
}

BOOST_AUTO_TEST_CASE(gdal_round_trip)
{
  // A relative file name in an archive is relative to the archive's
  // directory: saved into the directory of the file it is the bare
  // name, saved into another directory it is relative to that one,
  // saved to a string it is absolute, and an archive moved with its
  // file still loads.
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::path cwd = fs::current_path();
  fs::create_directories("run1");
  fs::create_directories("run2");
  write_image("run1/img.tif");
  auto img = std::make_shared<GdalRasterImage>("run1/img.tif");
  BOOST_CHECK_EQUAL(img->file_names()[0], "run1/img.tif");
  BOOST_CHECK_EQUAL(img->resolved_file_names()[0],
                    (cwd / "run1/img.tif").string());
  serialize_write("run1/img.xml", img);
  BOOST_CHECK(
      file_text("run1/img.xml").contains("<file_name>img.tif</file_name>"));
  auto img1 = serialize_read<GdalRasterImage>("run1/img.xml");
  BOOST_CHECK_EQUAL(img1->file_names()[0], "img.tif");
  BOOST_CHECK_EQUAL(img1->resolved_file_names()[0],
                    (cwd / "run1/img.tif").string());
  BOOST_CHECK_CLOSE(img1->read_double(3, 4, 1, 1)(0, 0), 5.5, 1e-8);
  // Saved into another directory.
  serialize_write("run2/img.xml", img1);
  BOOST_CHECK(file_text("run2/img.xml")
                  .contains("<file_name>../run1/img.tif</file_name>"));
  auto img2 = serialize_read<GdalRasterImage>("run2/img.xml");
  // Not normalized: run2/../run1/img.tif, the same file.
  BOOST_CHECK_EQUAL(img2->resolved_file_names()[0],
                    (cwd / "run2/../run1/img.tif").string());
  BOOST_CHECK(fs::equivalent(img2->resolved_file_names()[0], "run1/img.tif"));
  // To a string (a copy): absolute.
  std::string d = serialize_write_string(img1);
  BOOST_CHECK(d.contains("<file_name>" + (cwd / "run1/img.tif").string() +
                         "</file_name>"));
  auto img3 = serialize_read_string<GdalRasterImage>(d);
  BOOST_CHECK_EQUAL(img3->file_names()[0], (cwd / "run1/img.tif").string());
  // An archive moved together with its file.
  fs::rename("run1", "run3");
  auto img4 = serialize_read<GdalRasterImage>("run3/img.xml");
  BOOST_CHECK_EQUAL(img4->resolved_file_names()[0],
                    (cwd / "run3/img.tif").string());
  BOOST_CHECK_CLOSE(img4->read_double(3, 4, 1, 1)(0, 0), 5.5, 1e-8);
}

BOOST_AUTO_TEST_CASE(gdal_dem_round_trip)
{
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::path cwd = fs::current_path();
  fs::create_directories("run1");
  fs::create_directories("run2");
  write_image("run1/dem.tif");
  auto dem = std::make_shared<GdalDem>("run1/dem.tif",
                                       std::make_shared<SimpleDatum>(10));
  serialize_write("run1/dem.xml", dem);
  BOOST_CHECK(file_text("run1/dem.xml").contains("<fname>dem.tif</fname>"));
  auto dem1 = serialize_read<GdalDem>("run1/dem.xml");
  BOOST_CHECK_EQUAL(dem1->file_name(), "dem.tif");
  BOOST_CHECK_EQUAL(dem1->resolved_file_name(),
                    (cwd / "run1/dem.tif").string());
  serialize_write("run2/dem.xml", dem1);
  BOOST_CHECK(
      file_text("run2/dem.xml").contains("<fname>../run1/dem.tif</fname>"));
  Geodetic g(36.1, 44.6);
  BOOST_CHECK_CLOSE(
      serialize_read<GdalDem>("run2/dem.xml")->height_reference_surface(g),
      dem->height_reference_surface(g), 1e-8);
}

BOOST_AUTO_TEST_CASE(vicar_lite_round_trip)
{
  // The same for a VICAR file read by VicarLiteFile (Always_path).
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::create_directories("run1");
  fs::create_directories("run2");
  {
    GdalRasterImage out("run1/v.img", "VICAR", 10, 12, 1,
                        GdalRasterImage::Byte);
    for(int i = 0; i < 10; ++i)
      for(int j = 0; j < 12; ++j)
        out.write(i, j, i + j);
  }
  auto img = std::make_shared<VicarLiteRasterImage>("run1/v.img");
  serialize_write("run1/v.xml", img);
  BOOST_CHECK(file_text("run1/v.xml").contains("<fname>v.img</fname>"));
  auto img1 = serialize_read<VicarLiteRasterImage>("run1/v.xml");
  BOOST_CHECK_EQUAL(img1->file().file_name(), "v.img");
  BOOST_CHECK(fs::equivalent(img1->file().resolved_file_name(), "run1/v.img"));
  serialize_write("run2/v.xml", img1);
  BOOST_CHECK(file_text("run2/v.xml").contains("<fname>../run1/v.img</fname>"));
  BOOST_CHECK_EQUAL(
      serialize_read<VicarLiteRasterImage>("run2/v.xml")->read(3, 4), 7);
}

BOOST_AUTO_TEST_CASE(text_file_round_trip)
{
  // A class that reads a text file again when it is loaded
  // (PosExportOrbit), and a list of names (SpiceKernelList, with an ISIS
  // style name that isn't a path).
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::create_directories("run1");
  fs::create_directories("run2");
  fs::copy_file(test_data_dir() + "s251_sbet_subset.txt", "run1/pos.txt");
  Time epoch = Time::time_pgs(100);
  auto orb = std::make_shared<PosExportOrbit>("run1/pos.txt", epoch);
  serialize_write("run1/pos.xml", orb);
  BOOST_CHECK(file_text("run1/pos.xml").contains("<fname>pos.txt</fname>"));
  auto orb1 = serialize_read<PosExportOrbit>("run1/pos.xml");
  BOOST_CHECK_EQUAL(orb1->file_name(), "pos.txt");
  BOOST_CHECK(fs::equivalent(orb1->resolved_file_name(), "run1/pos.txt"));
  serialize_write("run2/pos.xml", orb1);
  BOOST_CHECK(
      file_text("run2/pos.xml").contains("<fname>../run1/pos.txt</fname>"));
  BOOST_CHECK_CLOSE(serialize_read<PosExportOrbit>("run2/pos.xml")->min_time() -
                        epoch,
                    orb->min_time() - epoch, 1e-8);
  std::ofstream("run1/k.tls") << "x";
  auto klist = std::make_shared<SpiceKernelList>(
      std::vector<std::string>{"run1/k.tls", "$mro/kernels/fk/x.tf"}, true);
  serialize_write("run1/k.xml", klist);
  auto klist1 = serialize_read<SpiceKernelList>("run1/k.xml");
  BOOST_CHECK_EQUAL(klist1->kernel_list()[0], "k.tls");
  BOOST_CHECK(fs::equivalent(klist1->resolved_kernel_list()[0], "run1/k.tls"));
  BOOST_CHECK_EQUAL(klist1->kernel_list()[1], "$mro/kernels/fk/x.tf");
  BOOST_CHECK_EQUAL(klist1->resolved_kernel_list()[1], "$mro/kernels/fk/x.tf");
}

// A kernel list set after a load is loaded by the next load_kernel (part
// of finding 66: it was taken as loaded already)
BOOST_AUTO_TEST_CASE(spice_kernel_list_set_after_load)
{
  SpiceKernelList k{std::vector<std::string>{}};
  k.load_kernel(false);
  k.kernel_list(std::vector<std::string>{"no_such_dir/no_such_kernel.bsp"});
  BOOST_CHECK_THROW(k.load_kernel(false), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
