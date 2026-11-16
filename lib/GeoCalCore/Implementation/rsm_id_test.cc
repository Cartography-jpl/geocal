#include "unit_test_support.h"
#include "rsm.h"
#include "rsm_id.h"
#include <thread>
#include <atomic>
#include <vector>
#include "rsm_fixture.h"
using namespace GeoCal;
using namespace blitz;

  
BOOST_FIXTURE_TEST_SUITE(rsm_id, RsmFixtureRadian)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(), "");
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(), "fake-1");
}

BOOST_AUTO_TEST_CASE(tre)
{
  Rsm r(rp_from_rpc, cconv);
  r.fill_in_ground_domain_vertex(*igc, rpc.height_offset - rpc.height_scale,
				 rpc.height_offset + rpc.height_scale);
  boost::shared_ptr<RsmId> rid =
    RsmId::read_tre_string(r.rsm_id()->tre_string());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(),
		    rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
		    rid->rsm_support_data_edition());
  r.rsm_id()->timing(boost::make_shared<RsmIdTiming>(2,3,0.1,0.2));
  r.rsm_id()->image_sequence_identifier("iseq");
  r.rsm_id()->sensor_identifier("sena");
  r.rsm_id()->sensor_type("footype");
  Time t = Time::time_pgs(100.0);
  r.rsm_id()->image_acquistion_time(boost::make_shared<Time>(t));
  rid = RsmId::read_tre_string(r.rsm_id()->tre_string());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(),
		    rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
		    rid->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_sequence_identifier(),
		    rid->image_sequence_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_identifier(),
		    rid->sensor_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_type(),
		    rid->sensor_type());
  BOOST_CHECK(fabs(*r.rsm_id()->image_acquistion_time() -
		   *rid->image_acquistion_time()) < 1e-7);
  BOOST_CHECK_EQUAL(r.rsm_id()->timing()->number_row_acquired_simultaneously(),
		    rid->timing()->number_row_acquired_simultaneously());
  BOOST_CHECK_EQUAL(r.rsm_id()->timing()->number_col_acquired_simultaneously(),
		    rid->timing()->number_col_acquired_simultaneously());
  BOOST_CHECK_CLOSE(r.rsm_id()->timing()->time_between_adjacent_row_group(),
		    rid->timing()->time_between_adjacent_row_group(), 1e-4);
  BOOST_CHECK_CLOSE(r.rsm_id()->timing()->time_between_adjacent_col_group(),
		    rid->timing()->time_between_adjacent_col_group(), 1e-4);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  r.rsm_id()->timing(boost::make_shared<RsmIdTiming>(2,3,0.1,0.2));
  r.rsm_id()->image_sequence_identifier("iseq");
  r.rsm_id()->sensor_identifier("sena");
  r.rsm_id()->sensor_type("footype");
  Time t = Time::time_pgs(100.0);
  r.rsm_id()->image_acquistion_time(boost::make_shared<Time>(t));
  std::string d = serialize_write_string(r.rsm_id());
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmId> rid = 
    serialize_read_string<RsmId>(d);
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(),
		    rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
		    rid->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_sequence_identifier(),
		    rid->image_sequence_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_identifier(),
		    rid->sensor_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_type(),
		    rid->sensor_type());
  BOOST_CHECK(fabs(*r.rsm_id()->image_acquistion_time() -
		   *rid->image_acquistion_time()) < 1e-7);
  BOOST_CHECK_EQUAL(r.rsm_id()->timing()->number_row_acquired_simultaneously(),
		    rid->timing()->number_row_acquired_simultaneously());
  BOOST_CHECK_EQUAL(r.rsm_id()->timing()->number_col_acquired_simultaneously(),
		    rid->timing()->number_col_acquired_simultaneously());
  BOOST_CHECK_CLOSE(r.rsm_id()->timing()->time_between_adjacent_row_group(),
		    rid->timing()->time_between_adjacent_row_group(), 1e-4);
  BOOST_CHECK_CLOSE(r.rsm_id()->timing()->time_between_adjacent_col_group(),
		    rid->timing()->time_between_adjacent_col_group(), 1e-4);
}

BOOST_AUTO_TEST_CASE(tre_string_concurrent)
{
  // Writing TREs from several threads at once gives the same string as
  // one thread. The writers used to share static boost::format objects,
  // which formatting changes (backport of the develop_2_0 fix).
  boost::shared_ptr<RsmId> rid = rsm->rsm_id();
  rid->full_number_line(1234);
  rid->full_number_sample(5678);
  boost::shared_ptr<RsmBase> rbase = rsm->rsm_base();
  const std::string expect = rid->tre_string();
  const std::string expect_base = rbase->base_tre_string();
  std::atomic<int> nbad(0);
  std::vector<std::thread> threads;
  threads.reserve(8);
  for(int t = 0; t < 8; ++t)
    threads.emplace_back([&]() {
      try {
        for(int i = 0; i < 200; ++i)
          if(rid->tre_string() != expect ||
             rbase->base_tre_string() != expect_base)
            ++nbad;
      } catch(...) {
        ++nbad;
      }
    });
  for(auto& t : threads)
    t.join();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_CASE(tre_partly_blank)
{
  // A timing group or ground reference point with some but not all of
  // its fields blank is an error. Only the first field used to be
  // checked, and the blank ones were then dereferenced (backport of the
  // develop_2_0 fix).
  boost::shared_ptr<RsmId> rid = rsm->rsm_id();
  std::string t = rid->tre_string();
  BOOST_CHECK_NO_THROW(RsmId::read_tre_string(t));
  // Position of the coordinate converter type, which follows the four
  // timing fields (NRG, NCG 8 characters, TRG, TCG 21).
  std::size_t pos = 80 + 40 * 4 + 4 + 2 * 4 + 9 + 8 + 8 + 21 * 2;
  BOOST_CHECK_EQUAL(t[pos], 'G');
  std::size_t tpos = pos - (8 + 8 + 21 * 2);
  std::string part = t;
  if(part.substr(tpos, 8) == std::string(8, ' '))
    part.replace(tpos, 8, "       5");
  else
    part.replace(pos - 21, 21, std::string(21, ' '));
  BOOST_CHECK_THROW(RsmId::read_tre_string(part), Exception);
  // The ground reference point (GRPX, GRPY, GRPZ, 21 characters each,
  // after the 12 converter numbers and the 8 vertices).
  rid->ground_reference_point(
      cconv->convert_from_coordinate(rsm->rsm_base()->min_x() + 1e-3,
                                     rsm->rsm_base()->min_y() + 1e-3, 1000.0));
  std::string t2 = rid->tre_string();
  BOOST_CHECK_NO_THROW(RsmId::read_tre_string(t2));
  std::size_t gpos = pos + 1 + 12 * 21 + 8 * 3 * 21;
  t2.replace(gpos + 2 * 21, 21, std::string(21, ' '));
  BOOST_CHECK_THROW(RsmId::read_tre_string(t2), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
