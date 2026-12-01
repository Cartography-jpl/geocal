#include "iterative_morphological_dilation.h"
#include "unit_test_support.h"
#include <thread>
#include <vector>
#include "geocal_build_config.h"
#include "geocal_exception.h"
using namespace GeoCal;
using namespace blitz;

class MissingDataFixture : public GlobalFixture {
public:
  MissingDataFixture() : data(100, 110), mask(100, 110)
  {
    double s = 10.0 / (data.rows() - 1);
    for(int i = 0; i < data.rows(); ++i)
      for(int j = 0; j < data.cols(); ++j)
        data(i, j) = i * s + j * s;
    mask = false;
    for(int i = 10; i <= 15; ++i)
      for(int j = 20; j <= 30; ++j) {
        data(i, j) = -9999;
        mask(i, j) = true;
      }
  }
  blitz::Array<double, 2> data;
  blitz::Array<bool, 2> mask;
};

BOOST_FIXTURE_TEST_SUITE(iterative_morphological_dilation, MissingDataFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  IterativeMorphologicalDilation m(
      data, mask, 3, -1,
      IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::C_ORDER);
  // Check frontier_pixel_neighbor_count. Should only be nonzero in our data
  // hole, and should have a count of 5 neighbors at the corners, 3 at
  // the edges, and zero elsewhere.
  auto fp = m.frontier_pixel_find(1);
  for(auto p : fp) {
    if(p.i == 10 || p.i == 15) {
      if(p.j == 20 || p.j == 30)
        BOOST_CHECK_EQUAL(p.count, 5);
      else
        BOOST_CHECK_EQUAL(p.count, 3);
    } else if(p.j == 20 || p.j == 30)
      BOOST_CHECK_EQUAL(p.count, 3);
    else
      // Shouldn't happen
      BOOST_CHECK(false);
  }
  BOOST_CHECK_CLOSE(m.predicted_value(10, 20), 2.9337889, 1e-2);
  BOOST_CHECK(m.fill_iteration());
  BOOST_CHECK_CLOSE(m.filled_image()(10, 20), 2.9337889, 1e-2);
  BOOST_CHECK(m.filled_mask()(10, 20) == false);
  BOOST_CHECK_EQUAL(m.iteration_count(), 1);

  IterativeMorphologicalDilation m2(
      data, mask, 3, -1,
      IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::C_ORDER);
  m2.fill_missing_data();
  int nmask = count(m2.filled_mask() == true);
  BOOST_CHECK_EQUAL(nmask, 0);
  BOOST_CHECK_CLOSE(m2.filled_image()(10, 20), 2.9337889, 1e-2);
  BOOST_CHECK_EQUAL(m2.iteration_count(), 3);
}

BOOST_AUTO_TEST_CASE(constructor_errors)
{
  using IMD = IterativeMorphologicalDilation;
  Array<bool, 2> bad_mask(10, 10);
  bad_mask = false;
  BOOST_CHECK_THROW(
      IMD(data, bad_mask, 3, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER),
      Exception);
  BOOST_CHECK_THROW(
      IMD(data, mask, 4, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER),
      Exception);
  BOOST_CHECK_THROW(IMD(data, mask, 3, -1, static_cast<IMD::PredictionType>(10),
                        IMD::C_ORDER),
                    Exception);
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  using IMD = IterativeMorphologicalDilation;
  IMD m(data, mask, 5, -1, IMD::GAUSSIAN_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK_EQUAL(m.window_size(), 5);
  BOOST_CHECK_CLOSE(m.sigma(), 5 / 6.4, 1e-8);
  BOOST_CHECK_EQUAL(m.prediction_type(), IMD::GAUSSIAN_WEIGHTED_AVERAGE);
  BOOST_CHECK_EQUAL(m.frontier_fill_order(), IMD::C_ORDER);
  BOOST_CHECK_EQUAL(m.kernel().rows(), 5);
  // Gaussian kernel, center is 1, value at offset (1, 2) is exp(-5/(2 s^2))
  BOOST_CHECK_CLOSE(m.kernel()(2, 2), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(m.kernel()(3, 4), exp(-5.0 / (2 * m.sigma() * m.sigma())),
                    1e-8);
  IMD m2(data, mask, 5, 2.0, IMD::GAUSSIAN_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK_CLOSE(m2.sigma(), 2.0, 1e-8);
  IMD m3(data, mask, 5, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK(blitz::all(m3.kernel() == 1.0));
  std::string out = m.print_to_string();
  BOOST_CHECK(out.contains("IterativeMorphologicalDilation"));
  BOOST_CHECK(out.contains("C_ORDER"));
  BOOST_CHECK(m.iteration_count() == 0);
  // Input is not modified
  BOOST_CHECK_EQUAL(data(10, 20), -9999);
}

BOOST_AUTO_TEST_CASE(prediction_types)
{
  using IMD = IterativeMorphologicalDilation;
  // Data is a plane, s * (i + j). For corner pixel (10, 20) of the hole
  // the valid neighbors in the 3x3 window are (9,19), (9,20), (9,21),
  // (10,19), (11,19), whose i + j values are 28, 29, 30, 29, 30.
  double s = 10.0 / (data.rows() - 1);
  IMD flat(data, mask, 3, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK_CLOSE(flat.predicted_value(10, 20),
                    s * (28 + 29 + 30 + 29 + 30) / 5.0, 1e-8);
  IMD med(data, mask, 3, -1, IMD::NEIGBORHOOD_MEDIAN, IMD::C_ORDER);
  BOOST_CHECK_CLOSE(med.predicted_value(10, 20), s * 29, 1e-8);
  // Even number of valid neighbors: median is the mean of the middle two.
  // A single missing pixel has 8 neighbors.
  Array<double, 2> d2(data.copy());
  Array<bool, 2> m2(mask.shape());
  m2 = false;
  m2(50, 50) = true;
  IMD med2(d2, m2, 3, -1, IMD::NEIGBORHOOD_MEDIAN, IMD::C_ORDER);
  BOOST_CHECK_CLOSE(med2.predicted_value(50, 50), s * 100, 1e-8);
  IMD flat2(d2, m2, 3, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK_CLOSE(flat2.predicted_value(50, 50), s * 100, 1e-8);
  // Nothing valid in the neighborhood is an error
  IMD flat3(data, mask, 3, -1, IMD::FLAT_WEIGHTED_AVERAGE, IMD::C_ORDER);
  BOOST_CHECK_THROW(flat3.predicted_value(12, 25), Exception);
}

BOOST_AUTO_TEST_CASE(fill_orders_and_types)
{
  using IMD = IterativeMorphologicalDilation;
  // Filling a plane with an average gives something close to the plane,
  // whatever the order, and all the mask is removed.
  double s = 10.0 / (data.rows() - 1);
  for(auto order : {IMD::C_ORDER, IMD::RANDOM_ORDER, IMD::MOST_NEIGHBORS_FIRST})
    for(auto ptype :
        {IMD::FLAT_WEIGHTED_AVERAGE, IMD::GAUSSIAN_WEIGHTED_AVERAGE,
         IMD::NEIGBORHOOD_MEDIAN}) {
      IMD m(data, mask, 3, -1, ptype, order);
      m.fill_missing_data();
      BOOST_CHECK_EQUAL(count(m.filled_mask() == true), 0);
      BOOST_CHECK(m.iteration_count() >= 3);
      for(int i = 10; i <= 15; ++i)
        for(int j = 20; j <= 30; ++j)
          BOOST_CHECK_SMALL(m.filled_image()(i, j) - s * (i + j), 0.7);
      // Data that was not missing is untouched
      BOOST_CHECK_EQUAL(m.filled_image()(0, 0), data(0, 0));
      BOOST_CHECK_EQUAL(m.filled_image()(50, 50), data(50, 50));
      // Nothing left to do
      BOOST_CHECK(!m.fill_iteration());
    }
}

BOOST_AUTO_TEST_CASE(most_neighbors_first)
{
  IterativeMorphologicalDilation m(
      data, mask, 3, -1,
      IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::MOST_NEIGHBORS_FIRST);
  m.fill_missing_data();
  int nmask = count(m.filled_mask() == true);
  BOOST_CHECK_EQUAL(nmask, 0);
  BOOST_CHECK_CLOSE(m.filled_image()(10, 20), 2.933788931224139, 1e-2);
  BOOST_CHECK_EQUAL(m.iteration_count(), 3);
}

BOOST_AUTO_TEST_CASE(flat_average)
{
  IterativeMorphologicalDilation m(
      data, mask, 3, -1, IterativeMorphologicalDilation::FLAT_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::C_ORDER);
  BOOST_CHECK_CLOSE(m.predicted_value(10, 20), 2.949494, 1e-2);
  BOOST_CHECK(m.fill_iteration());
  BOOST_CHECK_CLOSE(m.filled_image()(10, 20), 2.949494, 1e-2);
  BOOST_CHECK(m.filled_mask()(10, 20) == false);
  BOOST_CHECK_EQUAL(m.iteration_count(), 1);

  IterativeMorphologicalDilation m2(
      data, mask, 3, -1, IterativeMorphologicalDilation::FLAT_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::C_ORDER);
  m2.fill_missing_data();
  int nmask = count(m2.filled_mask() == true);
  BOOST_CHECK_EQUAL(nmask, 0);
  BOOST_CHECK_CLOSE(m2.filled_image()(10, 20), 2.949494, 1e-2);
  BOOST_CHECK_EQUAL(m2.iteration_count(), 3);
}

BOOST_AUTO_TEST_CASE(median)
{
  IterativeMorphologicalDilation m(
      data, mask, 3, -1, IterativeMorphologicalDilation::NEIGBORHOOD_MEDIAN,
      IterativeMorphologicalDilation::C_ORDER);
  BOOST_CHECK_CLOSE(m.predicted_value(10, 20), 2.92929, 1e-2);
  BOOST_CHECK(m.fill_iteration());
  BOOST_CHECK_CLOSE(m.filled_image()(10, 20), 2.92929, 1e-2);
  BOOST_CHECK(m.filled_mask()(10, 20) == false);
  BOOST_CHECK_EQUAL(m.iteration_count(), 1);

  IterativeMorphologicalDilation m2(
      data, mask, 3, -1, IterativeMorphologicalDilation::NEIGBORHOOD_MEDIAN,
      IterativeMorphologicalDilation::C_ORDER);
  m2.fill_missing_data();
  int nmask = count(m2.filled_mask() == true);
  BOOST_CHECK_EQUAL(nmask, 0);
  BOOST_CHECK_CLOSE(m2.filled_image()(10, 20), 2.92929, 1e-2);
  BOOST_CHECK_EQUAL(m2.iteration_count(), 3);
}

BOOST_AUTO_TEST_CASE(random)
{
  IterativeMorphologicalDilation m(
      data, mask, 3, -1,
      IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
      IterativeMorphologicalDilation::RANDOM_ORDER);
  m.random_seed(100u);
  m.fill_missing_data();
  int nmask = count(m.filled_mask() == true);
  BOOST_CHECK_EQUAL(nmask, 0);
  // Check with loose tolerance. boost::random::mt19937 is suppose to return
  // the same sequence for a given seed, but I've seen differences. Not really
  // worth tracking down, we just want to make sure the results is "reasonable"
  BOOST_CHECK_CLOSE(m.filled_image()(10, 20), 2.988751, 5.0);
  BOOST_CHECK_EQUAL(m.iteration_count(), 3);
}

BOOST_AUTO_TEST_CASE(random_per_object)
{
  // Each object has its own generator, seeded from set_random_seed when
  // it is created. So objects made with the same seed give the same
  // answer, whatever else ran before, and separate objects can be
  // filled in different threads (run under TSan by
  // script/tsan_check.sh; the generator used to be one static).
  IterativeMorphologicalDilation::set_random_seed(42u);
  auto make = [this]() {
    return std::make_shared<IterativeMorphologicalDilation>(
        data, mask, 3, -1,
        IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
        IterativeMorphologicalDilation::RANDOM_ORDER);
  };
  auto expect = make();
  expect->fill_missing_data();
  std::vector<std::shared_ptr<IterativeMorphologicalDilation>> m;
  m.reserve(4);
  for(int i = 0; i < 4; ++i)
    m.push_back(make());
  IterativeMorphologicalDilation::set_random_seed(std::mt19937::default_seed);
  ThreadErrors errs;
  std::vector<std::thread> threads;
  threads.reserve(m.size());
  for(auto& mi : m)
    threads.emplace_back(errs.wrap([mi]() { mi->fill_missing_data(); }));
  for(auto& th : threads)
    th.join();
  errs.rethrow();
  for(auto& mi : m)
    BOOST_CHECK(all(mi->filled_image() == expect->filled_image()));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<IterativeMorphologicalDilation> m =
      std::make_shared<IterativeMorphologicalDilation>(data, mask);
  std::string d = serialize_write_string(m);
  if(false)
    std::cerr << d;
  std::shared_ptr<IterativeMorphologicalDilation> mr =
      serialize_read_string<IterativeMorphologicalDilation>(d);
}

BOOST_AUTO_TEST_SUITE_END()
