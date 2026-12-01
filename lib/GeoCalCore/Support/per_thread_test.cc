#include "unit_test_support.h"
#include "per_thread.h"
#include <atomic>
#include <latch>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(per_thread, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  PerThread<int> p;
  BOOST_CHECK_EQUAL(p.size(), 0U);
  int& v = p.get();
  BOOST_CHECK_EQUAL(v, 0);
  v = 5;
  BOOST_CHECK_EQUAL(&p.get(), &v);
  BOOST_CHECK_EQUAL(p.get(), 5);
  BOOST_CHECK_EQUAL(p.size(), 1U);
  p.clear();
  BOOST_CHECK_EQUAL(p.size(), 0U);
  BOOST_CHECK_EQUAL(p.get(), 0);
}

BOOST_AUTO_TEST_CASE(make_function)
{
  auto nmade = std::make_shared<int>(0);
  PerThread<int> p([nmade] { return std::make_unique<int>(10 + (*nmade)++); });
  BOOST_CHECK_EQUAL(p.get(), 10);
  BOOST_CHECK_EQUAL(p.get(), 10);
  BOOST_CHECK_EQUAL(*nmade, 1);
  // A copy is empty, with the same function.
  auto copy = [](const PerThread<int>& P) { return PerThread<int>(P); };
  PerThread<int> p2 = copy(p);
  BOOST_CHECK_EQUAL(p2.size(), 0U);
  BOOST_CHECK_EQUAL(p2.get(), 11);
  BOOST_CHECK_EQUAL(p.get(), 10);
  PerThread<int> p3;
  p3.get() = 3;
  p3 = p;
  BOOST_CHECK_EQUAL(p3.size(), 0U);
  BOOST_CHECK_EQUAL(p3.get(), 12);
  BOOST_CHECK_EQUAL(*nmade, 3);
}

BOOST_AUTO_TEST_CASE(many_objects_one_thread)
{
  // More objects than the thread_local cache holds, used in turn.
  const int nobj = 20;
  std::vector<std::unique_ptr<PerThread<int>>> p;
  p.reserve(nobj);
  for(int i = 0; i < nobj; ++i)
    p.push_back(std::make_unique<PerThread<int>>(
        [i] { return std::make_unique<int>(i); }));
  for(int rep = 0; rep < 3; ++rep)
    for(int i = 0; i < nobj; ++i) {
      const PerThread<int>& pt = *p[static_cast<std::size_t>(i)];
      BOOST_CHECK_EQUAL(pt.get(), i + rep * 100);
      pt.get() += 100;
    }
  for(const auto& pt : p)
    BOOST_CHECK_EQUAL(pt->size(), 1U);
}

BOOST_AUTO_TEST_CASE(new_object_same_address)
{
  // A new object, likely at the address of the deleted one, doesn't see
  // the old value through the thread_local cache.
  std::optional<PerThread<int>> p;
  for(int i = 0; i < 20; ++i) {
    p.emplace([i] { return std::make_unique<int>(i); });
    BOOST_CHECK_EQUAL(p->get(), i);
    p.reset();
  }
}

BOOST_AUTO_TEST_CASE(make_uses_another)
{
  // Making a value can use another PerThread (no lock is held).
  PerThread<int> inner([] { return std::make_unique<int>(7); });
  PerThread<int> outer(
      [&inner] { return std::make_unique<int>(inner.get() * 2); });
  BOOST_CHECK_EQUAL(outer.get(), 14);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Each thread gets its own value, made once, and updates it with no
  // lock (TSan reports it if two threads share one). Boost.Test isn't
  // thread safe, so the threads count what is wrong and we check here.
  std::atomic<int> nmade{0};
  PerThread<std::vector<int>> p([&nmade] {
    ++nmade;
    return std::make_unique<std::vector<int>>();
  });
  PerThread<int> p2;
  const std::size_t nthread = 8;
  const int nrep = 1000;
  std::atomic<int> nbad{0};
  std::vector<const void*> addr(nthread);
  // No thread exits before all have made their values (an exited
  // thread's value is deleted when another thread adds one).
  std::latch all_made(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t t = 0; t < nthread; ++t)
    workers.emplace_back(errs.wrap([&, t] {
      try {
        addr[t] = &p.get();
      } catch(...) {
        // Don't leave the others waiting for this thread.
        all_made.count_down();
        throw;
      }
      all_made.arrive_and_wait();
      for(int i = 0; i < nrep; ++i) {
        p.get().push_back(i);
        // Alternate between two objects.
        p2.get() += 1;
      }
      if(p.get().size() != static_cast<std::size_t>(nrep) || p2.get() != nrep)
        ++nbad;
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
  BOOST_CHECK_EQUAL(nmade.load(), static_cast<int>(nthread));
  for(std::size_t i = 0; i < nthread; ++i)
    for(std::size_t j = i + 1; j < nthread; ++j)
      BOOST_CHECK(addr[i] != addr[j]);
  BOOST_CHECK_EQUAL(p.size(), nthread);
  // All those threads have exited.
  p.trim();
  BOOST_CHECK_EQUAL(p.size(), 0U);
  p.get().push_back(1);
  p.trim();
  BOOST_CHECK_EQUAL(p.size(), 1U);
  BOOST_CHECK_EQUAL(p.get().size(), 1U);
}

BOOST_AUTO_TEST_CASE(exited_threads)
{
  // Threads made one after another, as ThreadPool does for each parallel
  // call. Each gets a new value, even when it has the id of an exited
  // thread, and the values of exited threads don't pile up.
  std::atomic<int> nmade{0};
  PerThread<int> p([&nmade] { return std::make_unique<int>(++nmade); });
  const int nthread = 50;
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  for(int t = 0; t < nthread; ++t) {
    std::thread th(errs.wrap([&] {
      int& v = p.get();
      if(v != nmade.load() || &p.get() != &v)
        ++nbad;
    }));
    th.join();
  }
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
  BOOST_CHECK_EQUAL(nmade.load(), nthread);
  // Each thread's value is deleted when the next thread adds its own.
  BOOST_CHECK_EQUAL(p.size(), 1U);
}

BOOST_AUTO_TEST_SUITE_END()
