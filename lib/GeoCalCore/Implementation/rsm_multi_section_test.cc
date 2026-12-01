#include "unit_test_support.h"
#include "rsm_multi_section.h"
#include "rsm_fixture.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_multi_section, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 3, 2, rp);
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
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 3, 2, rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r.fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
        igc->number_sample() - 1);
  std::shared_ptr<RsmMultiSection> r2 =
      RsmMultiSection::read_tre_string(r.tre_string());
  BOOST_CHECK_EQUAL(r.number_row_section(), r2->number_row_section());
  BOOST_CHECK_EQUAL(r.number_col_section(), r2->number_col_section());
  BOOST_CHECK_CLOSE(r.number_line_per_section(), r2->number_line_per_section(),
                    1e-4);
  BOOST_CHECK_CLOSE(r.number_sample_per_section(),
                    r2->number_sample_per_section(), 1e-4);
  BOOST_CHECK_EQUAL(r.min_line(), r2->min_line());
  BOOST_CHECK_EQUAL(r.max_line(), r2->max_line());
  BOOST_CHECK_EQUAL(r.min_sample(), r2->min_sample());
  BOOST_CHECK_EQUAL(r.max_sample(), r2->max_sample());
}

namespace {
// Common set up: a multi-section RSM fit to the fixture Igc.
std::shared_ptr<RsmMultiSection> fit_multi(const RsmFixture& f, int nrow = 3,
                                           int ncol = 2)
{
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  std::shared_ptr<RsmMultiSection> r = std::make_shared<RsmMultiSection>(
      f.igc->number_line(), f.igc->number_sample(), nrow, ncol, rp);
  double hmin = f.rpc.height_offset - f.rpc.height_scale;
  double hmax = f.rpc.height_offset + f.rpc.height_scale;
  r->fit(*f.igc, *f.cconv, hmin, hmax, 0, f.igc->number_line() - 1, 0,
         f.igc->number_sample() - 1);
  return r;
}
}

BOOST_AUTO_TEST_CASE(sections)
{
  std::shared_ptr<RsmMultiSection> r = fit_multi(*this);
  BOOST_CHECK_EQUAL(r->number_row_section(), 3);
  BOOST_CHECK_EQUAL(r->number_col_section(), 2);
  BOOST_CHECK_CLOSE(r->number_line_per_section(), igc->number_line() / 3.0,
                    1e-8);
  BOOST_CHECK_CLOSE(r->number_sample_per_section(), igc->number_sample() / 2.0,
                    1e-8);
  // section_ls picks section by line/sample, clamping outside the image
  BOOST_CHECK(r->section_ls(0, 0) == r->section(0, 0));
  BOOST_CHECK(r->section_ls(-100, -100) == r->section(0, 0));
  BOOST_CHECK(r->section_ls(igc->number_line() - 1, igc->number_sample() - 1) ==
              r->section(2, 1));
  BOOST_CHECK(r->section_ls(1e7, 1e7) == r->section(2, 1));
  BOOST_CHECK(r->section_ls(igc->number_line() / 3.0 + 5, 5) ==
              r->section(1, 0));
  BOOST_CHECK(r->section_ls(5, igc->number_sample() / 2.0 + 5) ==
              r->section(0, 1));
  // Sections know their position
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j) {
      BOOST_CHECK_EQUAL(r->section(i, j)->row_section_number(), i + 1);
      BOOST_CHECK_EQUAL(r->section(i, j)->col_section_number(), j + 1);
    }
  BOOST_CHECK_THROW(r->section(3, 0), Exception);
  BOOST_CHECK_THROW(r->section(0, 2), Exception);
  BOOST_CHECK_THROW(r->section(-1, 0), Exception);
  BOOST_CHECK_THROW(r->section(0, -1), Exception);
  // Replace a section
  std::shared_ptr<RsmBase> orig = r->section(1, 1);
  r->section(1, 1, r->section(0, 0));
  BOOST_CHECK(r->section(1, 1) == r->section(0, 0));
  BOOST_CHECK_THROW(r->section(1, 2, orig), Exception);
}

BOOST_AUTO_TEST_CASE(accuracy_over_image)
{
  // Each section is accurate for points in its part of the image
  std::shared_ptr<RsmMultiSection> r = fit_multi(*this);
  for(double ln : {50.0, 1500.0, 2900.0, 5000.0})
    for(double smp : {100.0, 7000.0, 13000.0, 20000.0, 27000.0}) {
      std::shared_ptr<GroundCoordinate> g =
          igc->ground_coordinate_approx_height(ImageCoordinate(ln, smp), 1017);
      ImageCoordinate ic =
          r->image_coordinate(g->longitude(), g->latitude(), 1017);
      BOOST_CHECK_SMALL(ic.line - ln, 0.5);
      BOOST_CHECK_SMALL(ic.sample - smp, 5.0);
      double xg, yg;
      r->initial_guess(ln, smp, 1017, xg, yg);
      BOOST_CHECK(xg >= r->min_x() - 1 && xg <= r->max_x() + 1);
      BOOST_CHECK(yg >= r->min_y() - 1 && yg <= r->max_y() + 1);
      double zg = r->initial_guess_z(ln, smp);
      BOOST_CHECK(zg >= r->min_z() && zg <= r->max_z());
    }
  r->check_zero_crossing(); // result depends on the fit, just run it
  BOOST_CHECK(r->min_x() < r->max_x());
  BOOST_CHECK(r->min_y() < r->max_y());
  BOOST_CHECK(r->min_z() < r->max_z());
  BOOST_CHECK_EQUAL(r->min_line(), 0);
  BOOST_CHECK_EQUAL(r->max_line(), igc->number_line() - 1);
  // Jacobian agrees with finite differences
  double x = gp.longitude(), y = gp.latitude(), z = 1017;
  Array<double, 2> jac = r->image_coordinate_jacobian(x, y, z);
  double e = 1e-6;
  ImageCoordinate icp = r->image_coordinate(x + e, y, z);
  ImageCoordinate icm = r->image_coordinate(x - e, y, z);
  BOOST_CHECK_CLOSE(jac(0, 0), (icp.line - icm.line) / (2 * e), 1e-2);
  BOOST_CHECK_CLOSE(jac(1, 0), (icp.sample - icm.sample) / (2 * e), 1e-2);
}

BOOST_AUTO_TEST_CASE(array_image_coordinate)
{
  std::shared_ptr<RsmMultiSection> r = fit_multi(*this);
  Array<double, 1> x1(3), y1(3), z1(3);
  for(int i = 0; i < 3; ++i) {
    x1(i) = gp.longitude() + 0.03 * i;
    y1(i) = gp.latitude() - 0.01 * i;
    z1(i) = 900 + 100 * i;
  }
  Array<double, 2> a1 = r->image_coordinate(x1, y1, z1);
  Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + 0.005 * i;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j);
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) - 0.005 * k;
        z3(i, j, k) = z1(j) + 10 * i;
      }
    }
  Array<double, 3> a2 = r->image_coordinate(x2, y2, z2);
  Array<double, 4> a3 = r->image_coordinate(x3, y3, z3);
  for(int j = 0; j < 3; ++j) {
    ImageCoordinate ic = r->image_coordinate(x1(j), y1(j), z1(j));
    BOOST_CHECK_CLOSE(a1(0, j), ic.line, 1e-8);
    BOOST_CHECK_CLOSE(a1(1, j), ic.sample, 1e-8);
    for(int i = 0; i < 2; ++i) {
      ImageCoordinate ic2 = r->image_coordinate(x2(i, j), y2(i, j), z2(i, j));
      BOOST_CHECK_CLOSE(a2(0, i, j), ic2.line, 1e-8);
      BOOST_CHECK_CLOSE(a2(1, i, j), ic2.sample, 1e-8);
      for(int k = 0; k < 2; ++k) {
        ImageCoordinate ic3 =
            r->image_coordinate(x3(i, j, k), y3(i, j, k), z3(i, j, k));
        BOOST_CHECK_CLOSE(a3(0, i, j, k), ic3.line, 1e-8);
        BOOST_CHECK_CLOSE(a3(1, i, j, k), ic3.sample, 1e-8);
      }
    }
  }
  Array<double, 1> badz(2);
  badz = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x1, y1, badz), Exception);
  Array<double, 2> bad2(2, 2);
  bad2 = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x2, y2, bad2), Exception);
  Array<double, 3> bad3(2, 3, 3);
  bad3 = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x3, y3, bad3), Exception);
}

BOOST_AUTO_TEST_CASE(fit_from_data_and_by_section)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  // Data from the single section Rsm, fit by RsmMultiSection::fit_data
  Rsm rs(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
         cconv);
  Array<double, 2> data = rs.generate_data(*igc, hmin, hmax, 12, 12, 4, 6);
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  RsmMultiSection r(igc->number_line(), igc->number_sample(), 2, 2, rp);
  r.fit_data(data, 0, igc->number_line() - 1, 0, igc->number_sample() - 1);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(), 1017);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  BOOST_CHECK_SMALL(ic.line - ic_expect.line, 0.5);
  BOOST_CHECK_SMALL(ic.sample - ic_expect.sample, 0.5);
  // Igc version
  RsmMultiSection r3(igc->number_line(), igc->number_sample(), 2, 2, rp);
  r3.fit_start(*igc, *cconv, hmin, hmax);
  std::shared_ptr<RsmBase> s = r3.fit_section(1, 1, *igc, *cconv, hmin, hmax);
  BOOST_CHECK(s == r3.section(1, 1));
  BOOST_CHECK_THROW(r3.fit_section(-1, 1, *igc, *cconv, hmin, hmax), Exception);
  BOOST_CHECK_THROW(r3.fit_section(1, 5, *igc, *cconv, hmin, hmax), Exception);
}

// fit_start(Data) sets the line/sample range of the low order polynomial
// (it used to be left unset, so fit_section(Data) got an empty range and
// GSL aborted the process).
BOOST_AUTO_TEST_CASE(fit_by_section_from_data)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  Rsm rs(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
         cconv);
  Array<double, 2> data = rs.generate_data(*igc, hmin, hmax, 12, 12, 4, 6);
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  RsmMultiSection r2(igc->number_line(), igc->number_sample(), 2, 2, rp);
  // The same thing a piece at a time, as the python parallel fit does
  r2.fit_start(data);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j) {
      std::shared_ptr<RsmBase> s = r2.fit_section(i, j, data);
      BOOST_CHECK(s == r2.section(i, j));
    }
  ImageCoordinate ic2 =
      r2.image_coordinate(gp.longitude(), gp.latitude(), 1017);
  BOOST_CHECK_SMALL(ic2.line - ic_expect.line, 0.5);
  BOOST_CHECK_SMALL(ic2.sample - ic_expect.sample, 0.5);
  BOOST_CHECK_THROW(r2.fit_section(2, 0, data), Exception);
  BOOST_CHECK_THROW(r2.fit_section(0, 2, data), Exception);
}

BOOST_AUTO_TEST_CASE(identifiers_clone_print_tre)
{
  std::shared_ptr<RsmMultiSection> r = fit_multi(*this, 2, 2);
  r->image_identifier("multi_id");
  r->rsm_support_data_edition("ed_multi");
  BOOST_CHECK_EQUAL(r->image_identifier(), "multi_id");
  BOOST_CHECK_EQUAL(r->rsm_support_data_edition(), "ed_multi");
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j) {
      BOOST_CHECK_EQUAL(r->section(i, j)->image_identifier(), "multi_id");
      BOOST_CHECK_EQUAL(r->section(i, j)->rsm_support_data_edition(),
                        "ed_multi");
    }
  std::shared_ptr<RsmBase> c = r->clone();
  std::shared_ptr<RsmMultiSection> cm =
      std::dynamic_pointer_cast<RsmMultiSection>(c);
  BOOST_REQUIRE(cm);
  BOOST_CHECK_EQUAL(cm->number_row_section(), 2);
  BOOST_CHECK_EQUAL(cm->number_col_section(), 2);
  BOOST_CHECK_CLOSE(cm->number_line_per_section(), r->number_line_per_section(),
                    1e-6);
  std::ostringstream os;
  os << *r;
  BOOST_CHECK(os.str().contains("Number rows: 2"));
  std::string t = r->tre_string();
  std::shared_ptr<RsmMultiSection> r2 = RsmMultiSection::read_tre_string(t);
  BOOST_CHECK_EQUAL(r2->image_identifier(), "multi_id");
  BOOST_CHECK(!r2->section(0, 0));
  // Total section count that isn't nrow * ncol
  std::string bad = t;
  size_t pos = t.size() - size_t{21} * 2 - 3;
  bad.replace(pos, 3, "007");
  BOOST_CHECK_THROW(RsmMultiSection::read_tre_string(bad), Exception);
  BOOST_CHECK_THROW(RsmMultiSection::read_tre_string(t.substr(0, t.size() - 4)),
                    Exception);
}

// Finding 92: the section sizes (RSSIZ, CSSIZ) times the counts are an
// int; 4e+12 was undefined behaviour. No sections, a size that isn't
// positive or one too large is refused, naming the field.
BOOST_AUTO_TEST_CASE(tre_section_size_refused)
{
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3);
  RsmMultiSection r(256, 256, 2, 2, rp);
  const std::string t = r.tre_string();
  const std::size_t n = t.size();
  BOOST_REQUIRE_EQUAL(t.substr(n - 51),
                      "002002004+1.28000000000000E+02+1.28000000000000E+02");
  auto refused = [](const std::string& Tre, const std::string& Field) {
    try {
      RsmMultiSection::read_tre_string(Tre);
      BOOST_ERROR("Should have thrown for " + Field);
    } catch(const Exception& e) {
      std::string msg = e.what();
      BOOST_CHECK_MESSAGE(msg.find(Field) != std::string::npos, msg);
    }
  };
  auto with = [&](std::size_t From_end, const std::string& V) {
    std::string s = t;
    s.replace(n - From_end, V.size(), V);
    return s;
  };
  refused(with(42, "+4.00000000000000E+12"), "RSSIZ");
  refused(with(42, "+0.00000000000000E+00"), "RSSIZ");
  refused(with(21, "-1.28000000000000E+02"), "CSSIZ");
  refused(with(21, "+1.20000000000000E+09"), "CSSIZ");
  refused(with(51, "000002000"), "RNIS");
  std::shared_ptr<RsmMultiSection> r2 = RsmMultiSection::read_tre_string(t);
  BOOST_CHECK_EQUAL(r2->number_line(), 256);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
  std::shared_ptr<RsmMultiSection> r = std::make_shared<RsmMultiSection>(
      igc->number_line(), igc->number_sample(), 3, 2, rp);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  r->fit(*igc, *cconv, hmin, hmax, 0, igc->number_line() - 1, 0,
         igc->number_sample() - 1);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmMultiSection> rr =
      serialize_read_string<RsmMultiSection>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}
BOOST_AUTO_TEST_SUITE_END()
