#include "geocal_build_config.h"
#include "air_mspi_igc_collection.h"
#include "unit_test_support.h"
#include "serialize_function.h"
#include <iostream>
#include <filesystem>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(air_mspi_igc_collection, GlobalFixture)

BOOST_AUTO_TEST_CASE(chain_test)
{
#ifdef HAVE_MSPI_SHARED
  AirMspiIgcCollection igcol(test_data_dir() + "mspi/3.master.config",
                             test_data_dir() + "mspi/3.nav_gimbal.hdf4",
                             test_data_dir() + "mspi/3.l1b1_table", "660-I",
                             test_data_dir() + "mspi");
  BOOST_CHECK_EQUAL(igcol.number_image(), 2);
  BOOST_CHECK_EQUAL(igcol.number_band(0), 14);
  BOOST_CHECK_EQUAL(igcol.band(0), 6);
  BOOST_CHECK_EQUAL(igcol.min_l1b1_line(0), 0);
  BOOST_CHECK_EQUAL(igcol.max_l1b1_line(0), 7);
  BOOST_CHECK(std::filesystem::equivalent(
      igcol.l1b1_file_name(1), test_data_dir() + "mspi/3.l1b1.hdf5"));
  BOOST_CHECK_EQUAL(igcol.parameter().rows(), 6);
  for(int i = 0; i < igcol.number_image(); ++i) {
    BOOST_CHECK_EQUAL(igcol.image_ground_connection(i)->number_line(), 6);
    for(int ln = 0; ln < 6; ++ln)
      for(int smp = 0; smp < 1536; smp += 128) {
        ImageCoordinate ic(ln, smp);
        ImageCoordinate ic2 =
            igcol.image_coordinate(i, *igcol.ground_coordinate(i, ic));
        BOOST_CHECK_MESSAGE(fabs(ic2.line - ln) < 0.01 &&
                                fabs(ic2.sample - smp) < 0.01,
                            "Round trip " << ic << " gave " << ic2);
      }
  }
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgcCollection test, because we "
                            "haven't build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(subset)
{
#ifdef HAVE_MSPI_SHARED
  AirMspiIgcCollection igcol(test_data_dir() + "mspi/3.master.config",
                             test_data_dir() + "mspi/3.nav_gimbal.hdf4",
                             test_data_dir() + "mspi/3.l1b1_table", "660-I",
                             test_data_dir() + "mspi");
  std::shared_ptr<IgcCollection> sub = igcol.subset({1});
  BOOST_CHECK_EQUAL(sub->number_image(), 1);
  // An index outside the collection: the exception was built and never
  // thrown (Phase 10 finding 15).
  BOOST_CHECK_THROW(igcol.subset({2}), Exception);
  BOOST_CHECK_THROW(igcol.subset({-1}), Exception);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgcCollection test, because we "
                            "haven't build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(serialization)
{
#ifdef HAVE_MSPI_SHARED
  if(!have_serialize_supported())
    return;
  std::shared_ptr<IgcCollection> igcol(
      new AirMspiIgcCollection(test_data_dir() + "mspi/3.master.config",
                               test_data_dir() + "mspi/3.nav_gimbal.hdf4",
                               test_data_dir() + "mspi/3.l1b1_table", "660-I",
                               test_data_dir() + "mspi"));
  std::string d = serialize_write_string(igcol);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  std::shared_ptr<AirMspiIgcCollection> igcol2 =
      serialize_read_string<AirMspiIgcCollection>(d);
  BOOST_CHECK_EQUAL(igcol2->number_image(), 2);
  BOOST_CHECK_EQUAL(igcol2->number_band(0), 14);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgcCollection test, because we "
                            "haven't build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(empty_base_directory)
{
  // An empty base directory is the directory of the archive being read
  // (or the current directory): saved into another directory, it must
  // still name that directory (a6's 8.7 groups 3-4 review). Not compiled
  // on frenchpeas (no MSPI-Shared): first run on rifle's
  // build-mspi-shared.
#ifdef HAVE_MSPI_SHARED
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  std::string mspi = test_data_dir() + "mspi";
  std::shared_ptr<IgcCollection> igcol = [&] {
    // As during a load from the mspi directory.
    ArchiveBaseDirectory b(mspi);
    return std::make_shared<AirMspiIgcCollection>(
        mspi + "/3.master.config", mspi + "/3.nav_gimbal.hdf4",
        mspi + "/3.l1b1_table", "660-I", "");
  }();
  fs::create_directories("run2");
  serialize_write("run2/c.xml", igcol);
  auto igcol2 = serialize_read<AirMspiIgcCollection>("run2/c.xml");
  BOOST_CHECK(fs::equivalent(igcol2->l1b1_file_name(1), mspi + "/3.l1b1.hdf5"));
  BOOST_CHECK_EQUAL(igcol2->number_image(), 2);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgcCollection test, because we "
                            "haven't build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(timing)
{
  // Don't normally run this. Used this while speeding up MSPI
  // code. We'll leave this in place in case we need to return to
  // this, but isn't a normal unit test.
  return;
  // Temporary test case to look at timing.
  std::shared_ptr<IgcCollection> igc = serialize_read<IgcCollection>(
      "/data/smyth/MSPI-Ground/scripts_test/2013-01-31/sba/"
      "AirMSPI_ER2_CA-Mojave_SBA_20130131_211051-1_V010-test1/"
      "igccol_initial.xml");
  std::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(0, ImageCoordinate(100, 100));
  for(int i = 0; i < 40000; ++i)
    ImageCoordinate ic = igc->image_coordinate(0, *gc);
}
BOOST_AUTO_TEST_SUITE_END()
