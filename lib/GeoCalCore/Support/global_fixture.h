#ifndef GLOBAL_FIXTURE_H
#define GLOBAL_FIXTURE_H
#include <memory>
#include <string>

namespace GeoCal {
class DirChange;

/****************************************************************/ /**
  This is a global fixture that is available to all unit tests.

  Each test case that uses it runs in its own directory,
  test_runs/<suite>/<test case>/ (under the directory the tests
  started in, or under $GEOCAL_TEST_RUN_DIR if set), which has an
  empty test_out/ subdirectory. The directory is emptied when the
  test case starts and kept afterwards, so the files of a failed test
  can be looked at. So test cases can write to relative paths like
  "test_out/foo.img" without seeing files from other test cases,
  including ones running at the same time in another process (make
  -jN check), and without depending on the order tests run in. Test
  data paths (test_data_dir()) are absolute.

  This is the C++ version of the python tests' isolated_dir fixture.
*******************************************************************/
class GlobalFixture {
public:
  GlobalFixture();
  virtual ~GlobalFixture();
  GlobalFixture(const GlobalFixture&) = delete;
  GlobalFixture& operator=(const GlobalFixture&) = delete;
  std::string test_data_dir() const;
  std::string mspi_test_data_dir() const { return test_data_dir() + "mspi/"; }
  std::string shiva_test_data_dir() const
  {
    return test_data_dir() + "shiva_test_case/";
  }
  std::string stereo_test_data_dir() const
  {
    return test_data_dir() + "Stereo/";
  }
  /// The directory this test case runs in, or an empty string if this
  /// fixture didn't change directory (one made outside a test case, or
  /// inside a test case that already has its directory).
  const std::string& test_run_dir() const { return test_run_dir_; }
private:
  void set_default_value();
  void isolate_test_case();
  std::string test_run_dir_;
  std::unique_ptr<DirChange> dir_change_;
};
} // namespace GeoCal
#endif
