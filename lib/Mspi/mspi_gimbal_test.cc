#include "unit_test_support.h"
#include "mspi_gimbal.h"

#include "constant.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <array>
#include <atomic>
#include <latch>
#include <thread>
#include <vector>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(mspi_gimbal, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  MspiGimbal gim(test_data_dir() + "AIRMSPI_CONFIG_CAMERA_MODEL_0003.config");
  BOOST_CHECK_CLOSE(gim.epsilon(), 1.250, 1e-8);
  BOOST_CHECK_CLOSE(gim.psi(), 0.000, 1e-8);
  BOOST_CHECK_CLOSE(gim.theta(), 0.059, 1e-8);
  // Bug hunt finding 85: each angle is required, not taken as 0.
  {
    std::ofstream f("test_out/gimbal_missing.config");
    f << "1.25 : gimbal_epsilon\n0.0 : gimbal_psi\n";
  }
  BOOST_CHECK_THROW(MspiGimbal("test_out/gimbal_missing.config"), Exception);
}

namespace {
class GimbalObserver : public Observer<MspiGimbal> {
public:
  GimbalObserver() = default;
  void notify_update(const MspiGimbal&) override { ++count; }
  int count{0};
};
}

BOOST_AUTO_TEST_CASE(station_to_sc_hand_calc)
{
  // With no gimbal misalignment, the station to spacecraft rotation is
  // just a rotation about y by the gimbal position.
  MspiGimbal gim(0, 0, 0);
  double g = 0.3;
  boost::math::quaternion<double> q = gim.station_to_sc(g);
  BOOST_CHECK_CLOSE(q.R_component_1(), cos(g / 2), 1e-8);
  BOOST_CHECK_SMALL(q.R_component_2(), 1e-12);
  BOOST_CHECK_CLOSE(q.R_component_3(), sin(g / 2), 1e-8);
  BOOST_CHECK_SMALL(q.R_component_4(), 1e-12);
  // With only epsilon, the constant part is a rotation of magnitude
  // epsilon about one axis, so the scalar part for gimbal position 0
  // is cos(epsilon / 2) and the norm of the vector part sin(epsilon / 2).
  MspiGimbal gim2(1.25, 0, 0);
  boost::math::quaternion<double> q2 = gim2.station_to_sc(0);
  double eps = 1.25 * Constant::deg_to_rad;
  BOOST_CHECK_CLOSE(q2.R_component_1(), cos(eps / 2), 1e-8);
  BOOST_CHECK_CLOSE(sqrt(q2.R_component_2() * q2.R_component_2() +
                         q2.R_component_3() * q2.R_component_3() +
                         q2.R_component_4() * q2.R_component_4()),
                    sin(eps / 2), 1e-8);
  // Always a unit quaternion
  MspiGimbal gim3(1.25, -0.4, 0.059);
  boost::math::quaternion<double> q3 = gim3.station_to_sc(-1.1);
  BOOST_CHECK_CLOSE(norm(q3), 1.0, 1e-8);
  // Derivative version has the same value
  boost::math::quaternion<AutoDerivative<double>> q3d =
      gim3.station_to_sc_with_derivative(AutoDerivative<double>(-1.1));
  BOOST_CHECK_CLOSE(q3d.R_component_1().value(), q3.R_component_1(), 1e-8);
  BOOST_CHECK_CLOSE(q3d.R_component_2().value(), q3.R_component_2(), 1e-8);
  BOOST_CHECK_CLOSE(q3d.R_component_3().value(), q3.R_component_3(), 1e-8);
  BOOST_CHECK_CLOSE(q3d.R_component_4().value(), q3.R_component_4(), 1e-8);
}

BOOST_AUTO_TEST_CASE(parameters)
{
  MspiGimbal gim(1.25, 0.1, 0.059);
  BOOST_CHECK_EQUAL(gim.parameter().rows(), 3);
  BOOST_CHECK_CLOSE(gim.parameter()(0), 1.25, 1e-8);
  BOOST_CHECK_CLOSE(gim.parameter()(1), 0.1, 1e-8);
  BOOST_CHECK_CLOSE(gim.parameter()(2), 0.059, 1e-8);
  BOOST_CHECK_EQUAL(gim.parameter_name().size(), 3u);
  BOOST_CHECK(gim.parameter_mask()(0));
  BOOST_CHECK(gim.parameter_mask()(2));
  blitz::Array<bool, 1> mask(3);
  mask = true, false, true;
  gim.parameter_mask(mask);
  BOOST_CHECK(!gim.parameter_mask()(1));
  blitz::Array<bool, 1> badmask(2);
  badmask = true;
  BOOST_CHECK_THROW(gim.parameter_mask(badmask), Exception);

  // Setting parameters updates values and notifies observers, and the
  // cached rotation is recomputed.
  GimbalObserver obs;
  gim.add_observer(obs);
  boost::math::quaternion<double> qold = gim.station_to_sc(0.2);
  blitz::Array<double, 1> p(3);
  p = 0.5, -0.25, 0.75;
  gim.parameter(p);
  BOOST_CHECK_EQUAL(obs.count, 1);
  BOOST_CHECK_CLOSE(gim.epsilon(), 0.5, 1e-8);
  BOOST_CHECK_CLOSE(gim.psi(), -0.25, 1e-8);
  BOOST_CHECK_CLOSE(gim.theta(), 0.75, 1e-8);
  boost::math::quaternion<double> qnew = gim.station_to_sc(0.2);
  BOOST_CHECK(fabs(qold.R_component_2() - qnew.R_component_2()) > 1e-6);
  MspiGimbal expect(0.5, -0.25, 0.75);
  boost::math::quaternion<double> qexp = expect.station_to_sc(0.2);
  BOOST_CHECK_CLOSE(qnew.R_component_1(), qexp.R_component_1(), 1e-8);
  BOOST_CHECK_CLOSE(qnew.R_component_3(), qexp.R_component_3(), 1e-8);
  blitz::Array<double, 1> bad(2);
  bad = 1, 2;
  BOOST_CHECK_THROW(gim.parameter(bad), Exception);
  gim.remove_observer(obs);
  gim.parameter(p);
  BOOST_CHECK_EQUAL(obs.count, 1);
}

BOOST_AUTO_TEST_CASE(derivative_finite_difference)
{
  // Derivative of the quaternion with respect to the parameters, checked
  // against finite differences.
  double e = 1.25, ps = -0.4, th = 0.059, gp = 0.7;
  MspiGimbal gim(e, ps, th);
  ArrayAd<double, 1> pad = gim.parameter_with_derivative();
  blitz::Array<AutoDerivative<double>, 1> t(3);
  t = AutoDerivative<double>(e, 0, 3), AutoDerivative<double>(ps, 1, 3),
  AutoDerivative<double>(th, 2, 3);
  gim.parameter_with_derivative(ArrayAd<double, 1>(t));
  boost::math::quaternion<AutoDerivative<double>> q =
      gim.station_to_sc_with_derivative(AutoDerivative<double>(gp));
  double delta = 1e-5;
  for(int k = 0; k < 3; ++k) {
    std::array<double, 3> pv = {e, ps, th};
    pv[static_cast<std::size_t>(k)] += delta;
    MspiGimbal gp1(pv[0], pv[1], pv[2]);
    boost::math::quaternion<double> q1 = gp1.station_to_sc(gp);
    pv[static_cast<std::size_t>(k)] -= 2 * delta;
    MspiGimbal gm1(pv[0], pv[1], pv[2]);
    boost::math::quaternion<double> q2 = gm1.station_to_sc(gp);
    BOOST_CHECK_SMALL(q.R_component_1().gradient()(k) -
                          (q1.R_component_1() - q2.R_component_1()) /
                              (2 * delta),
                      1e-6);
    BOOST_CHECK_SMALL(q.R_component_2().gradient()(k) -
                          (q1.R_component_2() - q2.R_component_2()) /
                              (2 * delta),
                      1e-6);
    BOOST_CHECK_SMALL(q.R_component_3().gradient()(k) -
                          (q1.R_component_3() - q2.R_component_3()) /
                              (2 * delta),
                      1e-6);
    BOOST_CHECK_SMALL(q.R_component_4().gradient()(k) -
                          (q1.R_component_4() - q2.R_component_4()) /
                              (2 * delta),
                      1e-6);
  }
}

BOOST_AUTO_TEST_CASE(config_file_and_print)
{
  std::filesystem::create_directories("test_out");
  // Config file without gimbal keywords raises (bug hunt finding 85: it
  // gave zero angles)
  {
    std::ofstream out("test_out/gimbal_nokeys.config");
    out << "1.0 : something_else\n";
  }
  BOOST_CHECK_THROW(MspiGimbal("test_out/gimbal_nokeys.config"), Exception);
  // The extra config file overrides the first
  {
    std::ofstream out("test_out/gimbal_extra.config");
    out << "2.5 : gimbal_epsilon\n-1.5 : gimbal_psi\n0.25 : gimbal_theta\n";
  }
  MspiGimbal g2(test_data_dir() + "AIRMSPI_CONFIG_CAMERA_MODEL_0003.config",
                "test_out/gimbal_extra.config");
  BOOST_CHECK_CLOSE(g2.epsilon(), 2.5, 1e-8);
  BOOST_CHECK_CLOSE(g2.psi(), -1.5, 1e-8);
  BOOST_CHECK_CLOSE(g2.theta(), 0.25, 1e-8);
  BOOST_CHECK_CLOSE(g2.epsilon_with_derivative().value(), 2.5, 1e-8);
  BOOST_CHECK_CLOSE(g2.psi_with_derivative().value(), -1.5, 1e-8);
  BOOST_CHECK_CLOSE(g2.theta_with_derivative().value(), 0.25, 1e-8);
  std::ostringstream os;
  os << g2;
  BOOST_CHECK(os.str().contains("MspiGimbal"));
  BOOST_CHECK(os.str().contains("Gimbal Epsilon: 2.5"));
  BOOST_CHECK_THROW(MspiGimbal("test_out/no_such_gimbal.config"), Exception);
  // read_config_file on an existing gimbal updates the rotation (it kept
  // the one already calculated before) and notifies the observers.
  MspiGimbal g3(0, 0, 0);
  GimbalObserver obs;
  g3.add_observer(obs);
  boost::math::quaternion<double> q0 = g3.station_to_sc(0.2);
  g3.read_config_file("test_out/gimbal_extra.config");
  BOOST_CHECK_EQUAL(obs.count, 1);
  boost::math::quaternion<double> q3 = g3.station_to_sc(0.2);
  boost::math::quaternion<double> qexp =
      MspiGimbal(2.5, -1.5, 0.25).station_to_sc(0.2);
  BOOST_CHECK(fabs(q0.R_component_2() - q3.R_component_2()) > 1e-6);
  BOOST_CHECK_CLOSE(q3.R_component_1(), qexp.R_component_1(), 1e-8);
  BOOST_CHECK_CLOSE(q3.R_component_2(), qexp.R_component_2(), 1e-8);
  BOOST_CHECK_CLOSE(q3.R_component_3(), qexp.R_component_3(), 1e-8);
  BOOST_CHECK_CLOSE(q3.R_component_4(), qexp.R_component_4(), 1e-8);
  g3.remove_observer(obs);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<MspiGimbal> gim(new MspiGimbal(
      test_data_dir() + "AIRMSPI_CONFIG_CAMERA_MODEL_0003.config"));
  std::string d = serialize_write_string(gim);
  if(false)
    std::cerr << d;
  std::shared_ptr<MspiGimbal> gimr = serialize_read_string<MspiGimbal>(d);
  BOOST_CHECK_CLOSE(gimr->epsilon(), 1.250, 1e-8);
  BOOST_CHECK_CLOSE(gimr->psi(), 0.000, 1e-8);
  BOOST_CHECK_CLOSE(gimr->theta(), 0.059, 1e-8);
  // The rotation is calculated on load.
  boost::math::quaternion<double> q = gim->station_to_sc(0.3);
  boost::math::quaternion<double> qr = gimr->station_to_sc(0.3);
  BOOST_CHECK_CLOSE(qr.R_component_1(), q.R_component_1(), 1e-8);
  BOOST_CHECK_CLOSE(qr.R_component_2(), q.R_component_2(), 1e-8);
  BOOST_CHECK_CLOSE(qr.R_component_3(), q.R_component_3(), 1e-8);
  BOOST_CHECK_CLOSE(qr.R_component_4(), q.R_component_4(), 1e-8);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads share one gimbal; each answer equals the serial one
  // exactly. The threads count what is wrong and we check here
  // (Boost.Test isn't thread safe).
  MspiGimbal gim(1.25, -0.4, 0.059);
  const std::size_t npos = 50;
  auto pos = [](std::size_t I) { return -1.0 + 0.04 * static_cast<double>(I); };
  auto der_value = [&](const MspiGimbal& G, std::size_t I) {
    return G.station_to_sc_with_derivative(AutoDerivative<double>(pos(I)))
        .R_component_1()
        .value();
  };
  std::vector<boost::math::quaternion<double>> expect;
  std::vector<double> expect_der;
  expect.reserve(npos);
  expect_der.reserve(npos);
  {
    MspiGimbal gim_serial(1.25, -0.4, 0.059);
    for(std::size_t i = 0; i < npos; ++i) {
      expect.push_back(gim_serial.station_to_sc(pos(i)));
      expect_der.push_back(der_value(gim_serial, i));
    }
  }
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&] {
      start.arrive_and_wait();
      for(std::size_t i = 0; i < npos; ++i) {
        if(gim.station_to_sc(pos(i)) != expect[i])
          ++nbad;
        if(der_value(gim, i) != expect_der[i])
          ++nbad;
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
