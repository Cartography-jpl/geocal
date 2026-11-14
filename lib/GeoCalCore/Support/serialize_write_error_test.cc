#include "unit_test_support.h"
#include <sys/resource.h>
#include <csignal>
#include "generic_object_map.h"
#include "geodetic.h"
#include "ecr.h"
#include <boost/filesystem.hpp>
#include <stdexcept>
#include <fstream>
#include <iterator>

using namespace GeoCal;

// Archive writes report open and write errors (backport of develop_2_0's
// tests, in generic_object_map_test.cc there).

BOOST_FIXTURE_TEST_SUITE(serialize_write_error, GlobalFixture)

BOOST_AUTO_TEST_CASE(write_full_disk)
{
  // /dev/full accepts open and fails every write with "No space left on
  // device". Every write must throw, naming the file: a small archive
  // (written only when the file is closed) and a large one (written
  // during the archive), plain and .gz. Small archives used to
  // "succeed", and a gzip write error used to hang.
  if(!have_serialize_supported())
    return;
  if(!boost::filesystem::exists("/dev/full")) {
    BOOST_TEST_MESSAGE("no /dev/full, skipped");
    return;
  }
  boost::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  boost::shared_ptr<GenericObjectMap> large(new GenericObjectMap);
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i),
                       boost::shared_ptr<Ecr>(new Ecr(i, i, i)));
  boost::filesystem::create_directories("test_out");
  const char* fl[] = {"test_out/full.xml", "test_out/full.xml.gz",
		      "test_out/full.bin", "test_out/full.bin.gz"};
  for(const char* fc : fl) {
    std::string f(fc);
    boost::filesystem::remove(f);
    boost::filesystem::create_symlink("/dev/full", f);
    const bool xml = (f.find(".xml") != std::string::npos);
    for(int i = 0; i < 2; ++i) {
      boost::shared_ptr<GenericObject> obj =
          (i == 0 ? small : boost::shared_ptr<GenericObject>(large));
      BOOST_TEST_CONTEXT(f << (i == 0 ? " small" : " large"))
      {
        BOOST_CHECK_EXCEPTION(
            xml ? serialize_write(f, obj) : serialize_write_binary(f, obj),
            std::runtime_error, [&](const std::runtime_error& e) {
              const std::string w = e.what();
              return w.find("Trouble writing file " + f) != std::string::npos &&
                     w.find("No space left on device") != std::string::npos;
            });
      }
    }
    boost::filesystem::remove(f);
  }
}

BOOST_AUTO_TEST_CASE(write_unopenable_file)
{
  // A file in a directory that doesn't exist can't be opened. This used
  // to "succeed", writing nothing.
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string f = "test_out/no_such_dir/t.xml";
  BOOST_CHECK_EXCEPTION(serialize_write(f, obj), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          const std::string w = e.what();
                          return w.find("Trouble opening file " + f +
                                        " for writing: No such file or "
                                        "directory") != std::string::npos;
                        });
  BOOST_CHECK(!boost::filesystem::exists("test_out/no_such_dir"));
}

BOOST_AUTO_TEST_CASE(write_and_read_back)
{
  // Normal writes still work, plain and .gz
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<Geodetic> obj(new Geodetic(10, 20, 30));
  const char* fl[] = {"test_out/swe.xml", "test_out/swe.xml.gz",
		      "test_out/swe.bin", "test_out/swe.bin.gz"};
  for(const char* fc : fl) {
    std::string f(fc);
    if(f.find(".xml") != std::string::npos)
      serialize_write(f, obj);
    else
      serialize_write_binary(f, obj);
    BOOST_CHECK(boost::filesystem::file_size(f) > 0);
    // In 1.28 serialize_read reads only xml archives
    if(f.find(".xml") != std::string::npos) {
      boost::shared_ptr<Geodetic> r = serialize_read<Geodetic>(f);
      BOOST_CHECK_CLOSE(r->latitude(), 10.0, 1e-8);
      BOOST_CHECK_CLOSE(r->height_reference_surface(), 30.0, 1e-8);
    }
  }
}

BOOST_AUTO_TEST_CASE(write_replaces_file_at_the_end)
{
  // The archive is written to a temporary file that replaces the file
  // only when the write has finished, so a failed write leaves the old
  // file as it was.
  if(!have_serialize_supported())
    return;
  namespace fs = boost::filesystem;
  // 1.28's tests share test_out, so start from an empty directory.
  fs::remove_all("test_out/replace");
  fs::create_directories("test_out/replace");
  const std::string f = "test_out/replace/a.xml";
  boost::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  serialize_write(f, small);
  fs::permissions(f, fs::owner_read | fs::owner_write);
  const auto size_before = fs::file_size(f);
  auto number_file = [] {
    return std::distance(fs::directory_iterator("test_out/replace"),
                         fs::directory_iterator());
  };
  BOOST_CHECK_EQUAL(number_file(), 1);
  // A write that fails part way: no file may grow past 4096 bytes. (The
  // signal that comes with that is ignored.)
  boost::shared_ptr<GenericObjectMap> large(new GenericObjectMap);
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i),
                       boost::shared_ptr<Ecr>(new Ecr(i, i, i)));
  struct rlimit old_limit;
  getrlimit(RLIMIT_FSIZE, &old_limit);
  struct rlimit small_limit = old_limit;
  small_limit.rlim_cur = 4096;
  auto old_handler = std::signal(SIGXFSZ, SIG_IGN);
  setrlimit(RLIMIT_FSIZE, &small_limit);
  BOOST_CHECK_EXCEPTION(serialize_write(f, large), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          return std::string(e.what()).find(
                              "Trouble writing file " + f) !=
                              std::string::npos;
                        });
  setrlimit(RLIMIT_FSIZE, &old_limit);
  std::signal(SIGXFSZ, old_handler);
  // The old file is untouched, and the temporary file is gone.
  BOOST_CHECK_EQUAL(fs::file_size(f), size_before);
  BOOST_CHECK(serialize_read<Geodetic>(f));
  BOOST_CHECK_EQUAL(number_file(), 1);
  // A write that works replaces the file, keeps its permissions, and
  // leaves no temporary file.
  serialize_write(f, large);
  BOOST_CHECK(fs::file_size(f) > size_before);
  BOOST_CHECK(fs::status(f).permissions() ==
              (fs::owner_read | fs::owner_write));
  BOOST_CHECK_EQUAL(number_file(), 1);
  // A symbolic link stays a link, and the file it points to is written.
  const std::string lnk = "test_out/replace/link.xml";
  fs::create_symlink("a.xml", lnk);
  serialize_write(lnk, small);
  BOOST_CHECK(fs::is_symlink(lnk));
  BOOST_CHECK_EQUAL(fs::file_size(f), size_before);
  BOOST_CHECK_EQUAL(number_file(), 2);
}

BOOST_AUTO_TEST_CASE(read_errors_name_the_file)
{
  // A file that is missing, cut short or the wrong kind of archive used
  // to give "input stream error", or std::bad_alloc.
  if(!have_serialize_supported())
    return;
  boost::filesystem::create_directories("test_out");
  auto names_file = [](const std::string& F, const std::string& Start) {
    return [=](const std::runtime_error& e) {
      const std::string w = e.what();
      return w.rfind(Start + " " + F, 0) == 0;
    };
  };
  const std::string missing = "test_out/not_there.xml";
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(missing),
                        std::runtime_error, [&](const std::runtime_error& e) {
                          const std::string w = e.what();
                          return w.find("Trouble opening file " + missing +
                                        " for reading: No such file or "
                                        "directory") != std::string::npos;
                        });
  BOOST_CHECK_EXCEPTION((void)serialize_read_binary_generic(missing),
                        std::runtime_error,
                        names_file(missing, "Trouble opening file"));
  boost::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string good = "test_out/good.xml";
  serialize_write(good, obj);
  std::string content;
  {
    std::ifstream in(good);
    content.assign(std::istreambuf_iterator<char>(in),
                   std::istreambuf_iterator<char>());
  }
  const std::string cut = "test_out/cut.xml";
  std::ofstream(cut) << content.substr(0, content.size() / 2);
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(cut), std::runtime_error,
                        names_file(cut, "Trouble reading file"));
  const std::string empty = "test_out/empty.xml";
  std::ofstream(empty) << "";
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(empty), std::runtime_error,
                        names_file(empty, "Trouble reading file"));
  // XML read as binary (this was std::bad_alloc), and not gzip as gzip.
  BOOST_CHECK_EXCEPTION((void)serialize_read_binary_generic(good),
                        std::runtime_error,
                        names_file(good, "Trouble reading file"));
  const std::string notgz = "test_out/notgz.xml.gz";
  std::ofstream(notgz) << content;
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(notgz), std::runtime_error,
                        names_file(notgz, "Trouble reading file"));
  // The directory we were in is unchanged after a failed read.
  BOOST_CHECK(boost::filesystem::exists(good));
}

BOOST_AUTO_TEST_SUITE_END()
