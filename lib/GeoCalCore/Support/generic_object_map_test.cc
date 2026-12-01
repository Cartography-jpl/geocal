#include "unit_test_support.h"
#include <sys/resource.h>
#include <csignal>
#include <fstream>
#include <iterator>
// serialize_shared_ptr.h a second time (geocal_serialize_support.h
// includes it too): checks its include guard.
#include "geocal_serialize_support.h"
#include "serialize_shared_ptr.h"
#include "generic_object_map.h"
#include "generic_object.h"
#include "geodetic.h"
#include "ecr.h"
#include <filesystem>
#include <memory>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(generic_object_map, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  GenericObjectMap m;
  BOOST_CHECK(m.keys().empty());
  BOOST_CHECK(!m.get_generic("a"));
  BOOST_CHECK(!m.get<Geodetic>("a"));
  std::shared_ptr<Geodetic> g = std::make_shared<Geodetic>(10, 20, 30);
  std::shared_ptr<Ecr> e = std::make_shared<Ecr>(1, 2, 3);
  m.set_generic("geo", g);
  m.set_generic("ecr", e);
  std::vector<std::string> k = m.keys();
  // std::map is ordered, so keys come out sorted
  BOOST_REQUIRE_EQUAL(k.size(), 2u);
  BOOST_CHECK_EQUAL(k[0], "ecr");
  BOOST_CHECK_EQUAL(k[1], "geo");
  BOOST_CHECK(m.get_generic("geo") == g);
  BOOST_CHECK(m.get<Geodetic>("geo") == g);
  BOOST_CHECK(m.get<Ecr>("ecr") == e);
  // Wrong type gives a null pointer, as does a missing key
  BOOST_CHECK(!m.get<Ecr>("geo"));
  BOOST_CHECK(!m.get<Geodetic>("missing"));
  // Setting again replaces
  std::shared_ptr<Geodetic> g2 = std::make_shared<Geodetic>(-1, -2);
  m.set_generic("geo", g2);
  BOOST_CHECK(m.get<Geodetic>("geo") == g2);
  BOOST_CHECK_EQUAL(m.keys().size(), 2u);
  std::ostringstream os;
  os << m;
  BOOST_CHECK_EQUAL(os.str(), "GenericObjectMap");
}

BOOST_AUTO_TEST_CASE(version)
{
  BOOST_CHECK(!geocal_version().empty());
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  // The point of the map is that an object stored under two keys is
  // still a single object after a round trip.
  std::shared_ptr<GenericObjectMap> m = std::make_shared<GenericObjectMap>();
  std::shared_ptr<Geodetic> g = std::make_shared<Geodetic>(10, 20, 30);
  std::shared_ptr<Ecr> e = std::make_shared<Ecr>(1, 2, 3);
  m->set_generic("geo", g);
  m->set_generic("geo_again", g);
  m->set_generic("ecr", e);
  std::string d = serialize_write_string(m);
  std::shared_ptr<GenericObjectMap> mr =
      serialize_read_string<GenericObjectMap>(d);
  BOOST_REQUIRE_EQUAL(mr->keys().size(), 3u);
  std::shared_ptr<Geodetic> gr = mr->get<Geodetic>("geo");
  BOOST_REQUIRE(gr);
  BOOST_CHECK(gr == mr->get<Geodetic>("geo_again"));
  BOOST_CHECK(gr != g);
  BOOST_CHECK_CLOSE(gr->latitude(), 10, 1e-8);
  BOOST_CHECK_CLOSE(gr->longitude(), 20, 1e-8);
  BOOST_CHECK_CLOSE(gr->height_reference_surface(), 30, 1e-8);
  std::shared_ptr<Ecr> er = mr->get<Ecr>("ecr");
  BOOST_REQUIRE(er);
  BOOST_CHECK_CLOSE(er->position[2], 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(write_full_disk)
{
  // /dev/full accepts open and fails every write with "No space left on
  // device". Every write must throw, naming the file: a small archive
  // (written only when the file is closed) and a large one (written
  // during the archive), plain and .gz. Small archives used to
  // "succeed", and a gzip write error used to hang.
  if(!have_serialize_supported())
    return;
  if(!std::filesystem::exists("/dev/full")) {
    BOOST_TEST_MESSAGE("no /dev/full, skipped");
    return;
  }
  std::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  std::shared_ptr<GenericObjectMap> large =
      std::make_shared<GenericObjectMap>();
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i), std::make_shared<Ecr>(i, i, i));
  std::filesystem::create_directories("test_out");
  for(std::string f : {"test_out/full.xml", "test_out/full.xml.gz",
                       "test_out/full.bin", "test_out/full.bin.gz"}) {
    std::filesystem::create_symlink("/dev/full", f);
    const bool xml = (f.contains(".xml"));
    for(int i = 0; i < 2; ++i) {
      std::shared_ptr<GenericObject> obj =
          (i == 0 ? small : std::shared_ptr<GenericObject>(large));
      BOOST_TEST_CONTEXT(f << (i == 0 ? " small" : " large"))
      {
        BOOST_CHECK_EXCEPTION(
            xml ? serialize_write(f, obj) : serialize_write_binary(f, obj),
            std::runtime_error, [&](const std::runtime_error& e) {
              const std::string w = e.what();
              return w.contains("Trouble writing file " + f) &&
                     w.contains("No space left on device");
            });
      }
    }
  }
}

BOOST_AUTO_TEST_CASE(write_unopenable_file)
{
  // A file in a directory that doesn't exist can't be opened. This used
  // to "succeed", writing nothing.
  if(!have_serialize_supported())
    return;
  std::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string f = "test_out/no_such_dir/t.xml";
  BOOST_CHECK_EXCEPTION(serialize_write(f, obj), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          const std::string w = e.what();
                          return w.contains("Trouble opening file " + f +
                                            " for writing: No such file or "
                                            "directory");
                        });
  BOOST_CHECK(!std::filesystem::exists("test_out/no_such_dir"));
}

BOOST_AUTO_TEST_CASE(write_replaces_file_at_the_end)
{
  // The archive is written to a temporary file that replaces the file
  // only when the write has finished, so a failed write leaves the old
  // file as it was.
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::create_directories("test_out/replace");
  const std::string f = "test_out/replace/a.xml";
  std::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  serialize_write(f, small);
  fs::permissions(f, fs::perms::owner_read | fs::perms::owner_write);
  const auto size_before = fs::file_size(f);
  auto number_file = [] {
    return std::distance(fs::directory_iterator("test_out/replace"),
                         fs::directory_iterator());
  };
  BOOST_CHECK_EQUAL(number_file(), 1);
  // A write that fails part way: no file may grow past 4096 bytes. (The
  // signal that comes with that is ignored.)
  std::shared_ptr<GenericObjectMap> large =
      std::make_shared<GenericObjectMap>();
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i), std::make_shared<Ecr>(i, i, i));
  struct rlimit old_limit{};
  getrlimit(RLIMIT_FSIZE, &old_limit);
  struct rlimit small_limit = old_limit;
  small_limit.rlim_cur = 4096;
  auto old_handler = std::signal(SIGXFSZ, SIG_IGN);
  setrlimit(RLIMIT_FSIZE, &small_limit);
  BOOST_CHECK_EXCEPTION(serialize_write(f, large), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          return std::string(e.what()).contains(
                              "Trouble writing file " + f);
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
              (fs::perms::owner_read | fs::perms::owner_write));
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
  namespace fs = std::filesystem;
  fs::create_directories("test_out");
  auto names_file = [](const std::string& F, const std::string& Start) {
    return [=](const std::runtime_error& e) {
      const std::string w = e.what();
      return w.starts_with(Start + " " + F);
    };
  };
  const std::string missing = "test_out/not_there.xml";
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(missing),
                        std::runtime_error, [&](const std::runtime_error& e) {
                          const std::string w = e.what();
                          return w.contains("Trouble opening file " + missing +
                                            " for reading: No such file or "
                                            "directory");
                        });
  BOOST_CHECK_EXCEPTION((void)serialize_read_binary_generic(missing),
                        std::runtime_error,
                        names_file(missing, "Trouble opening file"));
  std::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string good = "test_out/good.xml";
  serialize_write(good, obj);
  std::string content;
  {
    std::ifstream in(good);
    content.assign(std::istreambuf_iterator<char>(in), {});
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
  // AddressSanitizer stops the program at the huge allocation the binary
  // archive asks for, rather than throwing std::bad_alloc, so that case
  // can't run there.
#ifndef __SANITIZE_ADDRESS__
  BOOST_CHECK_EXCEPTION((void)serialize_read_binary_generic(good),
                        std::runtime_error,
                        names_file(good, "Trouble reading file"));
#endif
  const std::string notgz = "test_out/notgz.xml.gz";
  std::ofstream(notgz) << content;
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(notgz), std::runtime_error,
                        names_file(notgz, "Trouble reading file"));
  // The directory we were in is unchanged after a failed read.
  BOOST_CHECK(fs::exists(good));
}

BOOST_AUTO_TEST_CASE(xml_archive_lost_top_end_tag)
{
  // Bug hunt finding 76: with the top object's end tag gone, boost read the
  // object and then threw from the archive's destructor, which ended the
  // process. It is now an error naming the file (or saying it is a
  // string).
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::create_directories("test_out");
  std::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string s = serialize_write_string(obj);
  const std::string tag = "</geocal_object>\n";
  const std::size_t i = s.find(tag);
  BOOST_REQUIRE(i != std::string::npos);
  const std::string bad = s.substr(0, i) + s.substr(i + tag.size());
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic_string(bad),
                        std::runtime_error, [](const std::runtime_error& e) {
                          return std::string(e.what()).contains(
                              "doesn't end with </geocal_object>");
                        });
  const std::string f = "test_out/lost_tag.xml";
  std::ofstream(f) << bad;
  BOOST_CHECK_EXCEPTION((void)serialize_read_generic(f), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          return std::string(e.what()).starts_with(
                              "Trouble reading file " + f);
                        });
  // Nothing after the top end tag, or text after the archive's: refused
  // too
  BOOST_CHECK_THROW((void)serialize_read_generic_string(s.substr(0, i)),
                    std::runtime_error);
  BOOST_CHECK_THROW((void)serialize_read_generic_string(s + "x"),
                    std::runtime_error);
  // Other white space at the end (a file edited on Windows) is fine
  std::string crlf =
      s.substr(0, i) + "</geocal_object>\r\n" + s.substr(i + tag.size());
  crlf.insert(crlf.rfind('\n'), "\r");
  crlf += " \t\r\n";
  BOOST_CHECK_CLOSE(
      std::dynamic_pointer_cast<Geodetic>(serialize_read_generic_string(crlf))
          ->latitude(),
      10.0, 1e-12);
  const std::string fz = "test_out/good_end.xml.gz";
  serialize_write(fz, obj);
  BOOST_CHECK_CLOSE(
      std::dynamic_pointer_cast<Geodetic>(serialize_read_generic(fz))
          ->longitude(),
      20.0, 1e-12);
}

BOOST_AUTO_TEST_SUITE_END()
