#include "geocal_build_config.h"
#include "air_mspi_l1b1.h"
#include "unit_test_support.h"
#include <iostream>
#include <filesystem>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(air_mspi_l1b1, GlobalFixture)

BOOST_AUTO_TEST_CASE(air_mspi_l1b1_file)
{
#ifdef HAVE_MSPI_SHARED
  AirMspiL1b1File f(mspi_test_data_dir() + "3.l1b1.hdf5");
  BOOST_CHECK_EQUAL(f.number_row_index(), 13);
  BOOST_CHECK_EQUAL(f.swath_to_use(), "660-I");
  BOOST_CHECK_EQUAL(f.row_index_to_use(), 6);
  BOOST_CHECK_EQUAL(f.row_number_to_use(), 32);
  BOOST_CHECK_EQUAL(f.row_number_to_row_index(32), 6);
  BOOST_CHECK_EQUAL(f.granule_id(), "3.l1b1.hdf5");
  BOOST_CHECK_CLOSE(f.wavelength(f.row_index_to_use()), 660.0, 1e-4);
  BOOST_CHECK_EQUAL(f.swath_name(0), "935-I");
  BOOST_CHECK_EQUAL(f.swath_name(12), "355-I");
  BOOST_CHECK_EQUAL(f.size()[0], 10);
  BOOST_CHECK_EQUAL(f.size()[1], 1536);
  std::vector<Time> t = f.time();
  BOOST_CHECK_EQUAL(static_cast<int>(t.size()), 10);
  BOOST_CHECK(fabs(t[0] - Time::parse_time("2010-10-07T19:12:12.289056Z")) <
              1e-5);
  BOOST_CHECK_CLOSE(t[1] - t[0], 0.039891004562, 1e-4);
  BOOST_CHECK_THROW(
      AirMspiL1b1File(mspi_test_data_dir() + "3.l1b1.hdf5", "no-such-swath"),
      Exception);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiL1b1 test, because we haven't "
                            "build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(air_mspi_l1b1)
{
#ifdef HAVE_MSPI_SHARED
  AirMspiL1b1 f(mspi_test_data_dir() + "3.l1b1.hdf5");
  BOOST_CHECK_EQUAL(f.number_line(), 10);
  BOOST_CHECK_EQUAL(f.number_sample(), 1536);
  // Expected values read from the file with h5py. The first line and
  // the last line used to be off by one (the tile size was passed as the
  // first L1B1 line).
  BOOST_CHECK_CLOSE(f.read_double(0, 0, 1, 1)(0, 0), 0.02406402, 1e-4);
  BOOST_CHECK_CLOSE(f.read_double(5, 700, 1, 1)(0, 0), 0.06694523, 1e-4);
  BOOST_CHECK_CLOSE(f.read_double(9, 1535, 1, 1)(0, 0), -9999.0, 1e-4);
  // A different swath
  AirMspiL1b1 f2(mspi_test_data_dir() + "3.l1b1.hdf5", "355-I");
  BOOST_CHECK_EQUAL(f2.l1b1_file()->row_number_to_use(), 62);
  BOOST_CHECK_CLOSE(f2.read_double(5, 700, 1, 1)(0, 0), -0.0032017212, 1e-4);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiL1b1 test, because we haven't "
                            "build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(q_and_u_rows)
{
#ifdef HAVE_MSPI_SHARED
  // P16 S52: a Q or U row is read from its own field (it was always "I",
  // which these rows don't have, so reading them raised)
  auto f =
      std::make_shared<AirMspiL1b1File>(mspi_test_data_dir() + "3.l1b1.hdf5");
  BOOST_CHECK_EQUAL(f->field_to_use(), "I");
  BOOST_CHECK_EQUAL(f->field_name(2), "Q");
  BOOST_CHECK_EQUAL(f->field_name(1), "U");
  BOOST_CHECK_EQUAL(f->field_name(0), "I");
  // Expected values read from the file with h5py (865-Q/Q, 865-U/U)
  f->row_index_to_use(2);
  AirMspiL1b1 q(f);
  BOOST_CHECK_CLOSE(q.read_double(5, 700, 1, 1)(0, 0), 0.0019867532, 1e-4);
  BOOST_CHECK_CLOSE(q.read_double(0, 0, 1, 1)(0, 0), 0.0038240459, 1e-4);
  f->row_index_to_use(1);
  AirMspiL1b1 u(f);
  BOOST_CHECK_CLOSE(u.read_double(5, 700, 1, 1)(0, 0), -0.0016101439, 1e-4);
  BOOST_CHECK_CLOSE(u.read_double(0, 0, 1, 1)(0, 0), 0.004663177, 1e-4);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiL1b1 test, because we haven't "
                            "build with MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(serialization)
{
#ifdef HAVE_MSPI_SHARED
  if(!have_serialize_supported())
    return;
  std::shared_ptr<AirMspiL1b1> l1b1(
      new AirMspiL1b1(mspi_test_data_dir() + "3.l1b1.hdf5"));
  std::string d = serialize_write_string(l1b1);
  if(false)
    std::cerr << d;
  std::shared_ptr<AirMspiL1b1> l1b1r = serialize_read_string<AirMspiL1b1>(d);
  BOOST_CHECK_EQUAL(l1b1r->number_line(), l1b1->number_line());
  BOOST_CHECK_EQUAL(l1b1r->number_sample(), l1b1->number_sample());
  BOOST_CHECK_EQUAL(l1b1r->l1b1_file()->swath_to_use(), "660-I");
  BOOST_CHECK_CLOSE(l1b1r->read_double(5, 700, 1, 1)(0, 0),
                    l1b1->read_double(5, 700, 1, 1)(0, 0), 1e-8);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiL1b1 test, because we haven't "
                            "build with MSPI_SHARED support");
#endif
}
BOOST_AUTO_TEST_SUITE_END()
