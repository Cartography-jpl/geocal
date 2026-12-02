#include "unit_test_support.h"
#include "rsm_multi_section.h"
#include "rsm_fixture.h"
using namespace GeoCal;
using namespace blitz;

  
BOOST_FIXTURE_TEST_SUITE(rsm_multi_section, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  RsmRationalPolynomial rp(3,3,3,3,3,3,3,3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 3, 2,
		    rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r.fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
	igc->number_sample() - 1);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
					  gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}

BOOST_AUTO_TEST_CASE(tre)
{
  RsmRationalPolynomial rp(3,3,3,3,3,3,3,3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 3, 2,
		    rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r.fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
	igc->number_sample() - 1);
  boost::shared_ptr<RsmMultiSection> r2 =
    RsmMultiSection::read_tre_string(r.tre_string());
  BOOST_CHECK_EQUAL(r.number_row_section(), r2->number_row_section());
  BOOST_CHECK_EQUAL(r.number_col_section(), r2->number_col_section());
  BOOST_CHECK_CLOSE(r.number_line_per_section(),
		    r2->number_line_per_section(), 1e-4);
  BOOST_CHECK_CLOSE(r.number_sample_per_section(),
		    r2->number_sample_per_section(), 1e-4);
  BOOST_CHECK_EQUAL(r.min_line(), r2->min_line());
  BOOST_CHECK_EQUAL(r.max_line(), r2->max_line());
  BOOST_CHECK_EQUAL(r.min_sample(), r2->min_sample());
  BOOST_CHECK_EQUAL(r.max_sample(), r2->max_sample());
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  RsmRationalPolynomial rp(3,3,3,3,3,3,3,3);
  boost::shared_ptr<RsmMultiSection> r = boost::make_shared<RsmMultiSection>
    (igc->number_line(), igc->number_sample(), 3, 2, rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r->fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
	igc->number_sample() - 1);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmMultiSection> rr = 
    serialize_read_string<RsmMultiSection>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
					    gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}
// fit_start(Data) sets the line/sample range of the low order polynomial
// (it used to be left unset, so fit_section(Data), as the python parallel
// fit uses it, got an empty range and GSL aborted the process).
BOOST_AUTO_TEST_CASE(fit_by_section_from_data)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm rs(boost::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
         cconv);
  blitz::Array<double, 2> data =
    rs.generate_data(*igc, hmin, hmax, 12, 12, 4, 6);
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  RsmMultiSection r2(igc->number_line(), igc->number_sample(), 2, 2, rp);
  r2.fit_start(data);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j) {
      boost::shared_ptr<RsmBase> s = r2.fit_section(i, j, data);
      BOOST_CHECK(s == r2.section(i, j));
    }
  ImageCoordinate ic2 =
    r2.image_coordinate(gp.longitude(), gp.latitude(), 1017);
  BOOST_CHECK_SMALL(ic2.line - ic_expect.line, 0.5);
  BOOST_CHECK_SMALL(ic2.sample - ic_expect.sample, 0.5);
}

BOOST_AUTO_TEST_CASE(tre_huge_section)
{
  // Geocal 2.0 finding 92: a section size that doesn't fit an int was
  // undefined behaviour
  RsmRationalPolynomial rp(3,3,3,3,3,3,3,3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 3, 2,
		    rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r.fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
	igc->number_sample() - 1);
  std::string s = r.tre_string();
  std::string bad = s.substr(0, s.size() - 42) + 
    "+4.00000000000000E+12" + s.substr(s.size() - 21);
  BOOST_CHECK_THROW(RsmMultiSection::read_tre_string(bad), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
