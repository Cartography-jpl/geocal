#include "unit_test_support.h"
#include "time_table.h"
#include "derivative_test_support.h"
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(time_table, GlobalFixture)

BOOST_AUTO_TEST_CASE(constant_spacing_time_table)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time t2 = t + 100.4 * 40.8e-3;
  ConstantSpacingTimeTable tt(t, t2);
  BOOST_CHECK(fabs(tt.min_time() - (t - 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(tt.max_time() - (t + 101 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_EQUAL(tt.min_line(), 0);
  BOOST_CHECK_EQUAL(tt.max_line(), 100);
  Time t_expect = t + 40.5 * 40.8e-3;
  FrameCoordinate f_expect(0, 35);
  ImageCoordinate ic_expect(40.5, 35);
  ImageCoordinate ic = tt.image_coordinate(t_expect, f_expect);
  BOOST_CHECK_CLOSE(ic.line, ic_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(ic.sample, ic_expect.sample, 1e-4);
  Time tres;
  FrameCoordinate fres;
  tt.time(ic, tres, fres);
  BOOST_CHECK(fabs(tres - t_expect) < 1e-4);
  BOOST_CHECK_CLOSE(fres.line, f_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(fres.sample, f_expect.sample, 1e-4);
  Time t3, t4;
  tt.time_acquisition(t + 40.5 * 40.8e-3, FrameCoordinate(0, 10), t3, t4);
  BOOST_CHECK(fabs(t3 - (t + 40 * 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(t4 - (t + 41 * 40.8e-3)) < 1e-4);
}

BOOST_AUTO_TEST_CASE(framelet_time_table)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time t2 = t + 100.4 * 40.8e-3;
  int framelet_size = 10;
  ConstantSpacingFrameletTimeTable tt(t, t2, framelet_size, 40.8e-3);
  BOOST_CHECK(fabs(tt.min_time() - (t - 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(tt.max_time() - (t + 100 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_EQUAL(tt.min_line(), 0);
  BOOST_CHECK_EQUAL(tt.max_line(), 100 * framelet_size - 1);
  Time t_expect = t + 40.5 * 40.8e-3;
  FrameCoordinate f_expect(0, 35);
  ImageCoordinate ic_expect(405, 35);
  ImageCoordinate ic = tt.image_coordinate(t_expect, f_expect);
  BOOST_CHECK_CLOSE(ic.line, ic_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(ic.sample, ic_expect.sample, 1e-4);
  Time tres;
  FrameCoordinate fres;
  tt.time(ic, tres, fres);
  BOOST_CHECK(fabs(tres - (t + 40 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_CLOSE(fres.line, 5, 1e-4);
  BOOST_CHECK_CLOSE(fres.sample, f_expect.sample, 1e-4);
  Time t3, t4;
  tt.time_acquisition(t + 40.5 * 40.8e-3, FrameCoordinate(0, 10), t3, t4);
  BOOST_CHECK(fabs(t3 - (t + 40 * 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(t4 - (t + 41 * 40.8e-3)) < 1e-4);
}

BOOST_AUTO_TEST_CASE(measured_time_table)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time t2 = t + 100.4 * 40.8e-3;
  std::vector<Time> tlist;
  for(int i = 10; i <= 100; ++i)
    tlist.push_back(t + 40.8e-3 * i);
  MeasuredTimeTable tt(tlist, 10);
  BOOST_CHECK(fabs(tt.min_time() - (t + 9 * 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(tt.max_time() - (t + 101 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_EQUAL(tt.min_line(), 10);
  BOOST_CHECK_EQUAL(tt.max_line(), 100);
  Time t_expect = t + 40.5 * 40.8e-3;
  FrameCoordinate f_expect(0, 35);
  ImageCoordinate ic_expect(40.5, 35);
  ImageCoordinate ic = tt.image_coordinate(t_expect, f_expect);
  BOOST_CHECK_CLOSE(ic.line, ic_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(ic.sample, ic_expect.sample, 1e-4);
  Time tres;
  FrameCoordinate fres;
  tt.time(ic, tres, fres);
  BOOST_CHECK(fabs(tres - t_expect) < 1e-4);
  BOOST_CHECK_CLOSE(fres.line, f_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(fres.sample, f_expect.sample, 1e-4);
}

namespace {
typedef AutoDerivative<double> AD;
typedef std::vector<AD> ADV;
const double dt = 40.8e-3;
// Note that Time has a resolution of about 1e-7 seconds (a double
// holding seconds since 1993), so finite difference steps in time need to
// be much larger than that, and exact comparisons are limited to this.
const double tm_tol = 1e-5;

// Time with derivative that is t0 + offset, where offset is a variable
TimeWithDerivative tw(const Time& T0, const AD& Offset)
{
  return TimeWithDerivative(T0) + Offset;
}
}

BOOST_AUTO_TEST_CASE(constant_spacing_negative_spacing)
{
  // Negative time spacing means time decreases with line (e.g., an
  // instrument scanning backwards).
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time tmax_line = t - 100 * dt;
  ConstantSpacingTimeTable tt(t, tmax_line, -dt);
  BOOST_CHECK_EQUAL(tt.min_line(), 0);
  BOOST_CHECK_EQUAL(tt.max_line(), 100);
  BOOST_CHECK(fabs(tt.min_time() - (t - 100 * dt - dt)) < 1e-6);
  BOOST_CHECK(fabs(tt.max_time() - (t + dt)) < 1e-6);
  // Line 10 is 10 * dt before line 0
  ImageCoordinate ic = tt.image_coordinate(t - 10 * dt, FrameCoordinate(0, 3));
  BOOST_CHECK_SMALL(ic.line - 10.0, 1e-5);
  BOOST_CHECK_CLOSE(ic.sample, 3.0, 1e-8);
  Time tres;
  FrameCoordinate fres;
  tt.time(ImageCoordinate(20, 7), tres, fres);
  BOOST_CHECK(fabs(tres - (t - 20 * dt)) < 1e-6);
  BOOST_CHECK_EQUAL(fres.line, 0.0);
  BOOST_CHECK_EQUAL(fres.sample, 7.0);
  // time spacing sign must match order of times
  BOOST_CHECK_THROW(ConstantSpacingTimeTable(t, tmax_line, dt), Exception);
  BOOST_CHECK_THROW(ConstantSpacingTimeTable(tmax_line, t, -dt), Exception);
}

BOOST_AUTO_TEST_CASE(time_table_range_and_print)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  ConstantSpacingTimeTable tt(t, t + 100 * dt, dt);
  // Time outside of the table is an error, as is a line
  BOOST_CHECK_THROW(tt.image_coordinate(t - 5 * dt, FrameCoordinate(0, 1)),
                    Exception);
  BOOST_CHECK_THROW(tt.image_coordinate(t + 200 * dt, FrameCoordinate(0, 1)),
                    Exception);
  Time tres;
  FrameCoordinate fres;
  BOOST_CHECK_THROW(tt.time(ImageCoordinate(-5, 0), tres, fres), Exception);
  BOOST_CHECK_THROW(tt.time(ImageCoordinate(110, 0), tres, fres), Exception);
  // Edges, including the padding of one line, are allowed
  tt.time(ImageCoordinate(-1, 0), tres, fres);
  BOOST_CHECK(fabs(tres - (t - dt)) < 1e-6);
  tt.time(ImageCoordinate(101, 0), tres, fres);
  BOOST_CHECK(fabs(tres - (t + 101 * dt)) < 1e-6);
  TimeWithDerivative tresd;
  FrameCoordinateWithDerivative fresd;
  BOOST_CHECK_THROW(tt.time_with_derivative(
                        ImageCoordinateWithDerivative(-5, 0), tresd, fresd),
                    Exception);
  BOOST_CHECK_THROW(tt.image_coordinate_with_derivative(
                        TimeWithDerivative(t + 200 * dt),
                        FrameCoordinateWithDerivative(FrameCoordinate(0, 0))),
                    Exception);
  std::ostringstream os;
  os << tt;
  BOOST_CHECK(os.str().find("Constant spacing Time Table") !=
              std::string::npos);
  BOOST_CHECK(os.str().find("Max line:     100") != std::string::npos);
  ConstantSpacingFrameletTimeTable ft(t, t + 10 * dt, 5, dt);
  std::ostringstream os2;
  os2 << ft;
  BOOST_CHECK(os2.str().find("Constant spacing framelet Time Table") !=
              std::string::npos);
  BOOST_CHECK(os2.str().find("Framelet size: 5") != std::string::npos);
  MeasuredTimeTable mt(std::vector<Time>({t, t + dt, t + 3 * dt}), 0);
  std::ostringstream os3;
  os3 << mt;
  BOOST_CHECK(os3.str().find("Measured Time Table") != std::string::npos);
  BOOST_CHECK_THROW(ft.image_coordinate(t + 100 * dt, FrameCoordinate(0, 0)),
                    Exception);
  BOOST_CHECK_THROW(mt.image_coordinate(t + 100 * dt, FrameCoordinate(0, 0)),
                    Exception);
  BOOST_CHECK_THROW(mt.time(ImageCoordinate(50, 0), tres, fres), Exception);
  BOOST_CHECK_THROW(ft.time(ImageCoordinate(500, 0), tres, fres), Exception);
}

BOOST_AUTO_TEST_CASE(constant_spacing_derivative)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  ConstantSpacingTimeTable tt(t, t + 100 * dt, dt);
  // image_coordinate(T, F) with respect to time offset, frame line and
  // frame sample. Line = offset / dt + frame line, so d line / d offset =
  // 1 / dt exactly.
  std::vector<double> p;
  p.push_back(40.3 * dt);
  p.push_back(0.4);
  p.push_back(35.0);
  auto fline = [&](const ADV& v) {
    return tt
        .image_coordinate_with_derivative(
            tw(t, v[0]), FrameCoordinateWithDerivative(v[1], v[2]))
        .line;
  };
  auto fsamp = [&](const ADV& v) {
    return tt
        .image_coordinate_with_derivative(
            tw(t, v[0]), FrameCoordinateWithDerivative(v[1], v[2]))
        .sample;
  };
  BOOST_CHECK(check_derivative(fline, p, 1e-5, 1e-2, "line") > 1);
  BOOST_CHECK(check_derivative(fsamp, p, 1e-5, 1e-2, "sample") > 0.5);
  ADV pv;
  for(int i = 0; i < 3; ++i)
    pv.push_back(AD(p[i], i, 3));
  ImageCoordinateWithDerivative icd = tt.image_coordinate_with_derivative(
      tw(t, pv[0]), FrameCoordinateWithDerivative(pv[1], pv[2]));
  BOOST_CHECK_SMALL(icd.line.value() - (40.3 + 0.4), tm_tol);
  BOOST_CHECK_CLOSE(icd.line.gradient()(0), 1.0 / dt, 1e-6);
  BOOST_CHECK_CLOSE(icd.line.gradient()(1), 1.0, 1e-8);
  // The inverse, time and frame coordinate with respect to line and
  // sample
  std::vector<double> q;
  q.push_back(40.3);
  q.push_back(35.0);
  auto ftime = [&](const ADV& v) {
    TimeWithDerivative tres;
    FrameCoordinateWithDerivative fres;
    tt.time_with_derivative(ImageCoordinateWithDerivative(v[0], v[1]), tres,
                            fres);
    return tres - t;
  };
  auto fsample2 = [&](const ADV& v) {
    TimeWithDerivative tres;
    FrameCoordinateWithDerivative fres;
    tt.time_with_derivative(ImageCoordinateWithDerivative(v[0], v[1]), tres,
                            fres);
    return fres.sample;
  };
  BOOST_CHECK(check_derivative(ftime, q, 1e-5, 1e-2, "time") > 0.01);
  BOOST_CHECK(check_derivative(fsample2, q, 1e-5, 1e-2, "sample") > 0.5);
}

BOOST_AUTO_TEST_CASE(framelet_derivative)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  ConstantSpacingFrameletTimeTable tt(t, t + 100.4 * dt, 10, dt);
  BOOST_CHECK_EQUAL(tt.framelet_size(), 10);
  std::vector<double> p;
  p.push_back(40.3 * dt);
  p.push_back(3.5);
  p.push_back(35.0);
  auto fline = [&](const ADV& v) {
    return tt
        .image_coordinate_with_derivative(
            tw(t, v[0]), FrameCoordinateWithDerivative(v[1], v[2]))
        .line;
  };
  // line = offset / dt * 10 + frame line
  BOOST_CHECK(check_derivative(fline, p, 1e-5, 1e-2, "line") > 1);
  ADV pv;
  for(int i = 0; i < 3; ++i)
    pv.push_back(AD(p[i], i, 3));
  ImageCoordinateWithDerivative icd = tt.image_coordinate_with_derivative(
      tw(t, pv[0]), FrameCoordinateWithDerivative(pv[1], pv[2]));
  BOOST_CHECK_SMALL(icd.line.value() - (403.0 + 3.5), tm_tol * 10);
  BOOST_CHECK_CLOSE(icd.line.gradient()(0), 10.0 / dt, 1e-6);
  // time(ic): time is that of the framelet, so doesn't change with line
  // within a framelet, and the frame line goes 1 to 1 with line.
  std::vector<double> q;
  q.push_back(405.0);
  q.push_back(35.0);
  auto ftime = [&](const ADV& v) {
    TimeWithDerivative tres;
    FrameCoordinateWithDerivative fres;
    tt.time_with_derivative(ImageCoordinateWithDerivative(v[0], v[1]), tres,
                            fres);
    return tres - t;
  };
  auto fframe = [&](const ADV& v) {
    TimeWithDerivative tres;
    FrameCoordinateWithDerivative fres;
    tt.time_with_derivative(ImageCoordinateWithDerivative(v[0], v[1]), tres,
                            fres);
    return fres.line;
  };
  BOOST_CHECK_SMALL(check_derivative(ftime, q, 1e-6, 1e-3, "time"), 1e-8);
  BOOST_CHECK_CLOSE(check_derivative(fframe, q, 1e-6, 1e-3, "frame line"), 1.0,
                    1e-6);
  ADV qv;
  qv.push_back(AD(405.0, 0, 2));
  qv.push_back(AD(35.0, 1, 2));
  TimeWithDerivative tres;
  FrameCoordinateWithDerivative fres;
  tt.time_with_derivative(ImageCoordinateWithDerivative(qv[0], qv[1]), tres,
                          fres);
  BOOST_CHECK(fabs(tres.value() - (t + 40 * dt)) < 1e-6);
  BOOST_CHECK_CLOSE(fres.line.value(), 5.0, 1e-8);
  BOOST_CHECK_CLOSE(fres.sample.value(), 35.0, 1e-8);
  // Acquisition times of the framelet containing the time
  Time t1, t2;
  tt.time_acquisition(t + 40.5 * dt, FrameCoordinate(2, 10), t1, t2);
  BOOST_CHECK(fabs(t1 - (t + 40 * dt)) < 1e-6);
  BOOST_CHECK(fabs(t2 - (t + 41 * dt)) < 1e-6);
  // Negative spacing
  ConstantSpacingFrameletTimeTable ntt(t, t - 50.4 * dt, 10, -dt);
  BOOST_CHECK_EQUAL(ntt.max_line(), 500 - 1);
  BOOST_CHECK(ntt.min_time() < ntt.max_time());
  ImageCoordinate ic = ntt.image_coordinate(t - 3 * dt, FrameCoordinate(4, 0));
  BOOST_CHECK_SMALL(ic.line - 34.0, tm_tol);
  BOOST_CHECK_THROW(ConstantSpacingFrameletTimeTable(t, t - 50.4 * dt, 10, dt),
                    Exception);
}

BOOST_AUTO_TEST_CASE(measured_derivative)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  // Irregular spacing, with lines starting at 5
  std::vector<double> off = {0.0, 1.0, 2.5, 3.0, 5.0, 5.5, 8.0};
  std::vector<Time> tlist;
  for(double o : off)
    tlist.push_back(t + o);
  MeasuredTimeTable tt(tlist, 5);
  BOOST_CHECK_EQUAL(tt.min_line(), 5);
  BOOST_CHECK_EQUAL(tt.max_line(), 5 + 6);
  // padded by the spacing of the first and last interval
  BOOST_CHECK(fabs(tt.min_time() - (t - 1.0)) < 1e-6);
  BOOST_CHECK(fabs(tt.max_time() - (t + 8.0 + 2.5)) < 1e-6);
  // Hand calculation: time 2.75 is in the interval (2.5, 3.0) which
  // goes from line 7 to line 8, half way.
  ImageCoordinate ic = tt.image_coordinate(t + 2.75, FrameCoordinate(0, 4));
  BOOST_CHECK_CLOSE(ic.line, 7.5, 1e-6);
  BOOST_CHECK_CLOSE(ic.sample, 4.0, 1e-8);
  // Nodes
  ic = tt.image_coordinate(t + 5.0, FrameCoordinate(0, 4));
  BOOST_CHECK_CLOSE(ic.line, 9.0, 1e-6);
  // time from line: inverse of above
  Time tres;
  FrameCoordinate fres;
  tt.time(ImageCoordinate(7.5, 4), tres, fres);
  BOOST_CHECK(fabs(tres - (t + 2.75)) < 1e-6);
  // line 10.25 is a quarter of the way from line 10 (5.5) to line 11 (8.0)
  tt.time(ImageCoordinate(10.25, 4), tres, fres);
  BOOST_CHECK(fabs(tres - (t + 5.5 + 0.25 * 2.5)) < 1e-6);
  // Before the first time is the padding, the first interval is
  // extended, so line min_line - 1 is at t - 1
  ic = tt.image_coordinate(t - 0.5, FrameCoordinate(0, 4));
  BOOST_CHECK_CLOSE(ic.line, 4.5, 1e-6);
  // Derivative, in the middle of intervals
  for(double o : {0.4, 1.7, 2.8, 4.0, 5.2, 6.5}) {
    std::vector<double> p(1, o);
    auto fl = [&](const ADV& v) {
      return tt
          .image_coordinate_with_derivative(
              tw(t, v[0]),
              FrameCoordinateWithDerivative(FrameCoordinate(0, 2.0)))
          .line;
    };
    BOOST_CHECK(check_derivative(fl, p, 1e-5, 1e-2, "line vs time") > 0.1);
  }
  // line / time is 1 / interval length, for example
  ImageCoordinateWithDerivative icd = tt.image_coordinate_with_derivative(
      tw(t, AD(1.7, 0, 1)),
      FrameCoordinateWithDerivative(FrameCoordinate(0, 2.0)));
  BOOST_CHECK_CLOSE(icd.line.gradient()(0), 1.0 / 1.5, 1e-6);
  BOOST_CHECK_SMALL(icd.line.value() - (5 + 1 + (0.7 / 1.5)), tm_tol);
  // time_with_derivative
  for(double l : {5.3, 6.7, 8.5, 9.4, 10.9}) {
    std::vector<double> p;
    p.push_back(l);
    p.push_back(2.0);
    auto ft = [&](const ADV& v) {
      TimeWithDerivative tr;
      FrameCoordinateWithDerivative fr;
      tt.time_with_derivative(ImageCoordinateWithDerivative(v[0], v[1]), tr,
                              fr);
      return tr - t;
    };
    BOOST_CHECK(check_derivative(ft, p, 1e-5, 1e-3, "time vs line") > 0.1);
  }
  // time before the first line where the padding applies
  TimeWithDerivative trd;
  FrameCoordinateWithDerivative frd;
  tt.time_with_derivative(ImageCoordinateWithDerivative(AD(4.5, 0, 1), AD(2.0)),
                          trd, frd);
  // line 4 is the padding, at t - 1, line 5 is at t
  BOOST_CHECK(fabs(trd.value() - (t - 0.5)) < 1e-6);
  // Order of time list must be increasing
  std::vector<Time> bad = {t, t + 2.0, t + 1.0};
  BOOST_CHECK_THROW(MeasuredTimeTable(bad, 0), Exception);
  std::vector<Time> equal = {t, t + 2.0, t + 2.0};
  BOOST_CHECK_THROW(MeasuredTimeTable(equal, 0), Exception);
  // Default time_acquisition from the base class: the times of the line
  // before and after
  Time t1, t2;
  tt.time_acquisition(t + 2.75, FrameCoordinate(0, 4), t1, t2);
  BOOST_CHECK(fabs(t1 - (t + 2.5)) < 1e-6);
  BOOST_CHECK(fabs(t2 - (t + 3.0)) < 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization_constant_time_table)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time t2 = t + 100.4 * 40.8e-3;
  boost::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(t, t2));
  std::string d = serialize_write_string(tt);
  if(false)
    std::cerr << d;
  boost::shared_ptr<ConstantSpacingTimeTable> ttr =
      serialize_read_string<ConstantSpacingTimeTable>(d);

  BOOST_CHECK(fabs(ttr->min_time() - (t - 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(ttr->max_time() - (t + 101 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_EQUAL(ttr->min_line(), 0);
  BOOST_CHECK_EQUAL(ttr->max_line(), 100);
}

// time() at the ends of the allowed range, min_line() - 1 and
// max_line() + 1, which are the padding times. max_line() + 1 used to read
// one past the end of the time list (OrbitListCache asks for exactly this
// line); that aborts in -O0 builds (_GLIBCXX_ASSERTIONS).
BOOST_AUTO_TEST_CASE(measured_time_table_range_ends)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  std::vector<Time> tlist;
  for(int i = 0; i < 5; ++i)
    tlist.push_back(t + 2.0 * i);
  MeasuredTimeTable tt(tlist, 3);
  Time tres;
  FrameCoordinate fres;
  tt.time(ImageCoordinate(tt.max_line() + 1, 4), tres, fres);
  BOOST_CHECK(fabs(tres - tt.max_time()) < 1e-6);
  BOOST_CHECK(fabs(tres - (t + 10.0)) < 1e-6);
  BOOST_CHECK_CLOSE(fres.sample, 4.0, 1e-8);
  tt.time(ImageCoordinate(tt.min_line() - 1, 4), tres, fres);
  BOOST_CHECK(fabs(tres - (t - 2.0)) < 1e-6);
  // Half way into the last padding interval
  tt.time(ImageCoordinate(tt.max_line() + 0.5, 4), tres, fres);
  BOOST_CHECK(fabs(tres - (t + 9.0)) < 1e-6);
  TimeWithDerivative tdres;
  FrameCoordinateWithDerivative fdres;
  tt.time_with_derivative(
      ImageCoordinateWithDerivative(AutoDerivative<double>(tt.max_line() + 1),
                                    AutoDerivative<double>(4)),
      tdres, fdres);
  BOOST_CHECK(fabs(tdres.value() - (t + 10.0)) < 1e-6);
  BOOST_CHECK_THROW(
      tt.time(ImageCoordinate(tt.max_line() + 1.5, 4), tres, fres), Exception);
}

BOOST_AUTO_TEST_CASE(serialization_measured_time_table)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Time t2 = t + 100.4 * 40.8e-3;
  std::vector<Time> tlist;
  for(int i = 10; i <= 100; ++i)
    tlist.push_back(t + 40.8e-3 * i);
  boost::shared_ptr<TimeTable> tt(new MeasuredTimeTable(tlist, 10));
  std::string d = serialize_write_string(tt);
  if(false)
    std::cerr << d;
  boost::shared_ptr<MeasuredTimeTable> ttr =
      serialize_read_string<MeasuredTimeTable>(d);
  BOOST_CHECK(fabs(ttr->min_time() - (t + 9 * 40.8e-3)) < 1e-4);
  BOOST_CHECK(fabs(ttr->max_time() - (t + 101 * 40.8e-3)) < 1e-4);
  BOOST_CHECK_EQUAL(ttr->min_line(), 10);
  BOOST_CHECK_EQUAL(ttr->max_line(), 100);
}

BOOST_AUTO_TEST_SUITE_END()
