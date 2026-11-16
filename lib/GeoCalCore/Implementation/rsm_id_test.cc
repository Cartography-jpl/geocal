#include "unit_test_support.h"
#include "rsm.h"
#include "rsm_id.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
#include <atomic>
#include <thread>
#include <vector>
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
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(), rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
                    rid->rsm_support_data_edition());
  r.rsm_id()->timing(boost::make_shared<RsmIdTiming>(2, 3, 0.1, 0.2));
  r.rsm_id()->image_sequence_identifier("iseq");
  r.rsm_id()->sensor_identifier("sena");
  r.rsm_id()->sensor_type("footype");
  Time t = Time::time_pgs(100.0);
  r.rsm_id()->image_acquistion_time(boost::make_shared<Time>(t));
  rid = RsmId::read_tre_string(r.rsm_id()->tre_string());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(), rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
                    rid->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_sequence_identifier(),
                    rid->image_sequence_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_identifier(), rid->sensor_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_type(), rid->sensor_type());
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

BOOST_AUTO_TEST_CASE(in_ground_domain_test)
{
  boost::shared_ptr<RsmId> rid = rsm->rsm_id();
  // Center of the domain is in, and the domain vertices are in
  double xm = (rsm->rsm_base()->min_x() + rsm->rsm_base()->max_x()) / 2;
  double ym = (rsm->rsm_base()->min_y() + rsm->rsm_base()->max_y()) / 2;
  double zm = (rsm->rsm_base()->min_z() + rsm->rsm_base()->max_z()) / 2;
  BOOST_CHECK(
      rid->in_ground_domain(*cconv->convert_from_coordinate(xm, ym, zm)));
  for(std::size_t i = 0; i < 8; ++i)
    BOOST_CHECK(rid->in_ground_domain(*rid->ground_domain_vertex()[i]));
  // Points just past each face of the box are out.
  double dx = (rsm->rsm_base()->max_x() - rsm->rsm_base()->min_x());
  double dy = (rsm->rsm_base()->max_y() - rsm->rsm_base()->min_y());
  double dz = (rsm->rsm_base()->max_z() - rsm->rsm_base()->min_z());
  for(double s : {-1.0, 1.0}) {
    BOOST_CHECK(!rid->in_ground_domain(
        *cconv->convert_from_coordinate(xm + s * dx, ym, zm)));
    BOOST_CHECK(!rid->in_ground_domain(
        *cconv->convert_from_coordinate(xm, ym + s * dy, zm)));
    BOOST_CHECK(!rid->in_ground_domain(
        *cconv->convert_from_coordinate(xm, ym, zm + s * dz)));
  }
}

BOOST_AUTO_TEST_CASE(tre_all_fields)
{
  boost::shared_ptr<RsmId> rid = rsm->rsm_id();
  rid->full_number_line(1234);
  rid->full_number_sample(5678);
  rid->ground_reference_point(
      cconv->convert_from_coordinate(rsm->rsm_base()->min_x() + 1e-3,
                                     rsm->rsm_base()->min_y() + 1e-3, 1000.0));
  boost::shared_ptr<RsmId> r2 = RsmId::read_tre_string(rid->tre_string());
  BOOST_REQUIRE(r2->full_number_line());
  BOOST_CHECK_EQUAL(r2->full_number_line().value_or(-1), 1234);
  BOOST_CHECK_EQUAL(r2->full_number_sample().value_or(-1), 5678);
  BOOST_CHECK_EQUAL(r2->min_line(), rid->min_line());
  BOOST_CHECK_EQUAL(r2->max_line(), rid->max_line());
  BOOST_CHECK_EQUAL(r2->min_sample(), rid->min_sample());
  BOOST_CHECK_EQUAL(r2->max_sample(), rid->max_sample());
  BOOST_REQUIRE(r2->ground_reference_point());
  BOOST_CHECK(distance(*r2->ground_reference_point(),
                       *rid->ground_reference_point()) < 1e-3);
  for(std::size_t i = 0; i < 8; ++i)
    BOOST_CHECK(distance(*r2->ground_domain_vertex()[i],
                         *rid->ground_domain_vertex()[i]) < 1e-3);
  BOOST_CHECK(boost::dynamic_pointer_cast<GeodeticRadianConverter>(
      r2->coordinate_converter()));
  // Without the optional values
  rid->full_number_line(std::optional<int>());
  rid->full_number_sample(std::optional<int>());
  rid->ground_reference_point(boost::shared_ptr<GroundCoordinate>());
  r2 = RsmId::read_tre_string(rid->tre_string());
  BOOST_CHECK(!r2->full_number_line());
  BOOST_CHECK(!r2->full_number_sample());
  BOOST_CHECK(!r2->ground_reference_point());
  // Printing, with and without optional fields
  std::ostringstream os;
  os << *rid;
  BOOST_CHECK(os.str().contains("Image acquisition time:     Not used"));
  BOOST_CHECK(os.str().contains("Timing:                    Not used"));
  rid->timing(boost::make_shared<RsmIdTiming>(2, 3, 0.1, 0.2));
  rid->image_acquistion_time(boost::make_shared<Time>(Time::time_pgs(100.0)));
  std::ostringstream os2;
  os2 << *rid;
  BOOST_CHECK(os2.str().contains("Number row acquired simultaneously: 2"));
  BOOST_CHECK(!os2.str().contains("Not used"));
}

BOOST_AUTO_TEST_CASE(tre_other_converters)
{
  // GeodeticRadian2piConverter ("H")
  Rsm r2pi(rp_from_rpc, boost::make_shared<GeodeticRadian2piConverter>());
  r2pi.fill_in_ground_domain_vertex(*igc, rpc.height_offset - rpc.height_scale,
                                    rpc.height_offset + rpc.height_scale);
  boost::shared_ptr<RsmId> rid =
      RsmId::read_tre_string(r2pi.rsm_id()->tre_string());
  BOOST_CHECK(boost::dynamic_pointer_cast<GeodeticRadian2piConverter>(
      rid->coordinate_converter()));
  BOOST_CHECK(distance(*rid->ground_domain_vertex()[3],
                       *r2pi.rsm_id()->ground_domain_vertex()[3]) < 1e-3);
  r2pi.rsm_id()->naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_THROW(r2pi.rsm_id()->naif_code(499), Exception);
  // LocalRcConverter ("R")
  boost::shared_ptr<LocalRcConverter> lconv =
      boost::make_shared<LocalRcConverter>(
          boost::make_shared<LocalRcParameter>(*igc));
  Rsm rl(boost::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
         lconv);
  rl.fit(*igc, rpc.height_offset - rpc.height_scale,
         rpc.height_offset + rpc.height_scale);
  rid = RsmId::read_tre_string(rl.rsm_id()->tre_string());
  boost::shared_ptr<LocalRcConverter> lconv2 =
      boost::dynamic_pointer_cast<LocalRcConverter>(
          rid->coordinate_converter());
  BOOST_REQUIRE(lconv2);
  for(std::size_t i = 0; i < 8; ++i)
    BOOST_CHECK(distance(*rid->ground_domain_vertex()[i],
                         *rl.rsm_id()->ground_domain_vertex()[i]) < 1e-3);
  // Setting NAIF code changes the Local coordinate prototype
  rl.rsm_id()->naif_code(499);
  BOOST_CHECK_EQUAL(rl.rsm_id()->naif_code(), 499);
  rl.rsm_id()->naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_EQUAL(rl.rsm_id()->naif_code(),
                    CoordinateConverter::EARTH_NAIF_CODE);
}

BOOST_AUTO_TEST_CASE(failures)
{
  boost::shared_ptr<RsmId> rid = rsm->rsm_id();
  std::string t = rid->tre_string();
  // Truncated TRE and unknown ground domain type
  BOOST_CHECK_THROW(RsmId::read_tre_string(t.substr(0, t.size() - 10)),
                    Exception);
  BOOST_CHECK_THROW(RsmId::read_tre_string(t + "x"), Exception);
  size_t pos = 80 + 40 * 4 + 4 + 2 * 4 + 9 + 8 + 8 + 21 * 2;
  BOOST_CHECK_EQUAL(t[pos], 'G');
  std::string bad = t;
  bad[pos] = 'Q';
  BOOST_CHECK_THROW(RsmId::read_tre_string(bad), Exception);
  // The four timing fields (NRG, NCG 8 characters, TRG, TCG 21, just before
  // the converter type) partly blank
  std::size_t tpos = pos - (8 + 8 + 21 * 2);
  std::string part = t;
  if(part.substr(tpos, 8) == std::string(8, ' '))
    part.replace(tpos, 8, "       5");
  else
    part.replace(pos - 21, 21, std::string(21, ' '));
  BOOST_CHECK_THROW(RsmId::read_tre_string(part), Exception);
  // The ground reference point (GRPX, GRPY, GRPZ, 21 characters each, after
  // the 12 converter numbers and the 8 vertices) partly blank
  boost::shared_ptr<RsmId> rid2 = rsm->rsm_id();
  rid2->ground_reference_point(
      cconv->convert_from_coordinate(rsm->rsm_base()->min_x() + 1e-3,
                                     rsm->rsm_base()->min_y() + 1e-3, 1000.0));
  std::string t2 = rid2->tre_string();
  BOOST_CHECK_NO_THROW(RsmId::read_tre_string(t2));
  std::size_t gpos = pos + 1 + 12UL * 21 + 8UL * 3 * 21;
  t2.replace(gpos + 2UL * 21, 21, std::string(21, ' '));
  BOOST_CHECK_THROW(RsmId::read_tre_string(t2), Exception);
  // Wrong number of vertices
  std::vector<boost::shared_ptr<GroundCoordinate>> v3(3);
  BOOST_CHECK_THROW(rid->ground_domain_vertex(v3), Exception);
  // Vertices not filled in
  RsmId empty(rp_from_rpc, cconv);
  BOOST_CHECK_THROW(empty.tre_string(), Exception);
  RsmId empty2(rp_from_rpc, boost::make_shared<GeodeticRadianConverter>());
  BOOST_CHECK_THROW(empty2.tre_string(), Exception);
  // Vertices in the wrong order
  RsmId wrong(rp_from_rpc, boost::make_shared<GeodeticRadianConverter>());
  std::vector<boost::shared_ptr<GroundCoordinate>> vs =
      rid->ground_domain_vertex();
  std::swap(vs[0], vs[1]);
  wrong.ground_domain_vertex(vs);
  BOOST_CHECK_THROW(wrong.tre_string(), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  r.rsm_id()->timing(boost::make_shared<RsmIdTiming>(2, 3, 0.1, 0.2));
  r.rsm_id()->image_sequence_identifier("iseq");
  r.rsm_id()->sensor_identifier("sena");
  r.rsm_id()->sensor_type("footype");
  Time t = Time::time_pgs(100.0);
  r.rsm_id()->image_acquistion_time(boost::make_shared<Time>(t));
  std::string d = serialize_write_string(r.rsm_id());
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmId> rid = serialize_read_string<RsmId>(d);
  BOOST_CHECK_EQUAL(r.rsm_id()->image_identifier(), rid->image_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->rsm_support_data_edition(),
                    rid->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(r.rsm_id()->image_sequence_identifier(),
                    rid->image_sequence_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_identifier(), rid->sensor_identifier());
  BOOST_CHECK_EQUAL(r.rsm_id()->sensor_type(), rid->sensor_type());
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
  // which formatting changes.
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

BOOST_AUTO_TEST_SUITE_END()
