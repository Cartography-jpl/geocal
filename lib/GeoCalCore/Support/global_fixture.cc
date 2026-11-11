#include "global_fixture.h"
#include "dir_change.h"
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <cstdlib>
#include <ranges>
#include <vector>
using namespace GeoCal;
namespace fs = boost::filesystem;
namespace but = boost::unit_test;

namespace {
// Number of GlobalFixtures that changed directory and are still alive. A
// fixture made inside a test case that already has its directory (e.g.,
// serialize_test_data_dir()) leaves it alone.
int isolated_count = 0;

// Top of the per test case directories. Fixed by the first test case, so a
// test that changes directory doesn't move it.
const fs::path& test_run_base()
{
  static fs::path base = [] {
    const char* d = getenv("GEOCAL_TEST_RUN_DIR");
    return fs::absolute(d && *d ? fs::path(d) : fs::path("test_runs"));
  }();
  return base;
}
} // namespace

//-----------------------------------------------------------------------
/// Setup for all unit tests.
//-----------------------------------------------------------------------

GlobalFixture::GlobalFixture()
{
  set_default_value();
  // Some environment variables various unit tests depend on.
  setenv("PGS_PC_INFO_FILE", (test_data_dir() + "PCF").c_str(), 1);
  setenv("SPICEDATA", (test_data_dir() + "spice").c_str(), 1);
  isolate_test_case();
}

GlobalFixture::~GlobalFixture()
{
  if(dir_change_) {
    dir_change_.reset();
    --isolated_count;
  }
}

//-----------------------------------------------------------------------
/// Change to a fresh directory for this test case (see the class
/// description).
//-----------------------------------------------------------------------

void GlobalFixture::isolate_test_case()
{
  if(isolated_count > 0)
    return;
  but::test_unit_id id = but::framework::current_test_case_id();
  if(id == but::INV_TEST_UNIT_ID)
    return;
  const but::test_unit* tu = &but::framework::get(id, but::TUT_ANY);
  if(tu->p_type != but::TUT_CASE)
    return;
  // Suite names down to the test case, without the master suite
  std::vector<std::string> names;
  while(tu->p_id != but::framework::master_test_suite().p_id) {
    names.push_back(tu->p_name);
    tu = &but::framework::get(tu->p_parent_id, but::TUT_ANY);
  }
  fs::path dir = test_run_base();
  for(auto& name : std::views::reverse(names))
    dir /= name;
  fs::remove_all(dir);
  fs::create_directories(dir / "test_out");
  dir_change_ = std::make_unique<DirChange>(dir.string());
  test_run_dir_ = dir.string();
  ++isolated_count;
}
