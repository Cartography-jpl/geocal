#include "unit_test_support.h"
#include "geocal_thread_pool.h"
#include "geocal_exception.h"
#include <atomic>
#include <thread>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <array>

using namespace GeoCal;

namespace {
//-----------------------------------------------------------------------
/// Puts the ThreadPool's thread count back when it goes out of scope,
/// even if a check throws.
//-----------------------------------------------------------------------

class RestoreNumberThread {
public:
  explicit RestoreNumberThread(ThreadPool& Tp)
    : tp(Tp), nthread(Tp.number_thread())
  {
  }
  RestoreNumberThread(const RestoreNumberThread&) = delete;
  RestoreNumberThread& operator=(const RestoreNumberThread&) = delete;
  ~RestoreNumberThread() { tp.number_thread(nthread); }
private:
  ThreadPool& tp;
  int nthread;
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(geocal_thread_pool, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  ThreadPool& tpool = ThreadPool::thread_pool();
  BOOST_CHECK_EQUAL(tpool.number_thread(), ThreadPool::default_number_thread);
  tpool.number_thread(20);
  BOOST_CHECK_EQUAL(tpool.number_thread(), 20);
  tpool.number_thread(ThreadPool::default_number_thread);

  std::array<double, 3> res{};
  auto add_func = [&res](std::size_t ind, auto& i1, auto& i2) {
    res[ind] = i1 + i2;
  };
  tpool.add_task(add_func, std::size_t{0}, 1, 2);
  tpool.add_task(add_func, std::size_t{1}, 3.0, 4.0);
  tpool.add_task(add_func, std::size_t{2}, 5, 6.0);
  tpool.wait_tasks_finish();
  BOOST_CHECK_EQUAL(res[0], 1 + 2);
  BOOST_CHECK_EQUAL(res[1], 3.0 + 4.0);
  BOOST_CHECK_EQUAL(res[2], 5 + 6.0);
}

BOOST_AUTO_TEST_CASE(loop_args_test)
{
  // Pass the arguments from loop variables, the way
  // misc_array_function does. Do this twice, to check that the
  // ThreadPool can be used again after wait_tasks_finish.
  ThreadPool& tpool = ThreadPool::thread_pool();
  for(int pass = 0; pass < 2; ++pass) {
    std::vector<int> res(100, -1);
    auto set_func = [&res](int istart, int iend) {
      for(int i = istart; i < iend; ++i)
        res[static_cast<std::size_t>(i)] = i;
    };
    for(int istart = 0; istart < 100; istart += 10) {
      int iend = istart + 10;
      tpool.add_task(set_func, istart, iend);
    }
    tpool.wait_tasks_finish();
    for(int i = 0; i < 100; ++i)
      BOOST_CHECK_EQUAL(res[static_cast<std::size_t>(i)], i);
  }
}

BOOST_AUTO_TEST_CASE(task_exception)
{
  // An exception thrown by a task is rethrown by wait_tasks_finish,
  // and the pool can be used normally afterwards.
  ThreadPool& tpool = ThreadPool::thread_pool();
  auto throw_func = [](int i) {
    if(i == 3)
      throw Exception("Task failed");
  };
  for(int i = 0; i < 10; ++i)
    tpool.add_task(throw_func, i);
  try {
    tpool.wait_tasks_finish();
    BOOST_FAIL("wait_tasks_finish should have thrown an exception");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("Task failed"));
  }
  std::vector<int> res(10, -1);
  auto set_func = [&res](int i) { res[static_cast<std::size_t>(i)] = i; };
  for(int i = 0; i < 10; ++i)
    tpool.add_task(set_func, i);
  tpool.wait_tasks_finish();
  for(int i = 0; i < 10; ++i)
    BOOST_CHECK_EQUAL(res[static_cast<std::size_t>(i)], i);
}

BOOST_AUTO_TEST_CASE(nested_use)
{
  // Using the pool from inside a task isn't supported. We should get
  // an exception, rather than hanging or crashing.
  ThreadPool& tpool = ThreadPool::thread_pool();
  auto inner_func = []([[maybe_unused]] int i) {};
  auto outer_func = [&tpool, &inner_func](int i) {
    tpool.add_task(inner_func, i);
    tpool.wait_tasks_finish();
  };
  for(int i = 0; i < 4; ++i)
    tpool.add_task(outer_func, i);
  try {
    tpool.wait_tasks_finish();
    BOOST_FAIL("wait_tasks_finish should have thrown an exception");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("inside a ThreadPool task"));
  }
}

BOOST_AUTO_TEST_CASE(nested_parallel_row_blocks)
{
  // parallel_row_blocks inside a task runs serially in that task,
  // with a single call covering all its rows.
  std::vector<std::atomic<int>> cnt(std::size_t{40});
  std::vector<std::atomic<int>> inner_calls(4);
  std::atomic<bool> bad_call(false);
  parallel_row_blocks(4, 4, [&](int, int ostart, int oend) {
    for(int o = ostart; o < oend; ++o)
      parallel_row_blocks(10, 5, [&, o](int k, int istart, int iend) {
        // Boost.Test isn't thread safe, so we check these afterwards.
        if(!ThreadPool::inside_task() || k != 0)
          bad_call = true;
        inner_calls[static_cast<std::size_t>(o)] += 1;
        for(int i = istart; i < iend; ++i)
          cnt[(static_cast<std::size_t>(o) * 10) +
              static_cast<std::size_t>(i)] += 1;
      });
  });
  for(auto& v : cnt)
    BOOST_CHECK_EQUAL(v.load(), 1);
  for(auto& v : inner_calls)
    BOOST_CHECK_EQUAL(v.load(), 1);
  BOOST_CHECK(!bad_call);
  BOOST_CHECK(!ThreadPool::inside_task());
  // An exception from the nested call is passed on
  auto throw_block = [](int, int, int) {
    parallel_row_blocks(10, 2, [](int k, int, int) {
      if(k == 0)
        throw Exception("Inner failed");
    });
  };
  BOOST_CHECK_THROW(parallel_row_blocks(10, 4, throw_block), Exception);
}

BOOST_AUTO_TEST_CASE(concurrent_parallel_row_blocks)
{
  // Several threads using parallel_row_blocks at once each wait
  // their turn, and all get the right answer. Each task also checks
  // that no task of another thread's call is running with it.
  const int nthread = 4;
  const int nrow = 1000;
  std::vector<std::atomic<int>> running(nthread);
  std::atomic<bool> overlap(false);
  std::vector<std::vector<int>> res(nthread, std::vector<int>(nrow, -1));
  ThreadErrors errs;
  std::vector<std::thread> threads;
  threads.reserve(nthread);
  for(int t = 0; t < nthread; ++t)
    threads.emplace_back(errs.wrap([&, t]() {
      for(int pass = 0; pass < 5; ++pass)
        parallel_row_blocks(nrow, 8, [&, t](int, int istart, int iend) {
          running[static_cast<std::size_t>(t)] += 1;
          for(int u = 0; u < nthread; ++u)
            if(u != t && running[static_cast<std::size_t>(u)] != 0)
              overlap = true;
          for(int i = istart; i < iend; ++i)
            res[static_cast<std::size_t>(t)][static_cast<std::size_t>(i)] =
                i * (t + 1);
          std::this_thread::yield();
          running[static_cast<std::size_t>(t)] -= 1;
        });
    }));
  for(auto& th : threads)
    th.join();
  errs.rethrow();
  BOOST_CHECK(!overlap);
  for(int t = 0; t < nthread; ++t)
    for(int i = 0; i < nrow; ++i)
      BOOST_CHECK_EQUAL(
          res[static_cast<std::size_t>(t)][static_cast<std::size_t>(i)],
          i * (t + 1));
}

BOOST_AUTO_TEST_CASE(concurrent_use)
{
  // Using the pool from a second thread while the first thread has
  // tasks that it hasn't waited for isn't supported, and should throw.
  ThreadPool& tpool = ThreadPool::thread_pool();
  std::atomic<bool> go(false);
  auto wait_func = [&go]([[maybe_unused]] int i) {
    while(!go)
      std::this_thread::yield();
  };
  tpool.add_task(wait_func, 0);
  bool other_thread_threw = false;
  ThreadErrors errs;
  std::thread t2(errs.wrap([&tpool, &other_thread_threw]() {
    auto f = []([[maybe_unused]] int i) {};
    try {
      tpool.add_task(f, 1);
      tpool.wait_tasks_finish();
    } catch(const Exception& e) {
      other_thread_threw = (std::string(e.what()).contains("another thread"));
    }
  }));
  t2.join();
  // Changing the number of threads with tasks pending also isn't
  // allowed.
  BOOST_CHECK_THROW(tpool.number_thread(5), Exception);
  go = true;
  tpool.wait_tasks_finish();
  errs.rethrow();
  BOOST_CHECK(other_thread_threw);
  BOOST_CHECK_EQUAL(tpool.number_thread(), ThreadPool::default_number_thread);
  // Once we have waited, another thread can use the pool.
  bool other_thread_ok = false;
  std::thread t3(errs.wrap([&other_thread_ok]() {
    std::vector<int> res(10, -1);
    parallel_row_blocks(10, 5, [&res](int, int istart, int iend) {
      for(int i = istart; i < iend; ++i)
        res[static_cast<std::size_t>(i)] = i;
    });
    other_thread_ok = (res[9] == 9);
  }));
  t3.join();
  errs.rethrow();
  BOOST_CHECK(other_thread_ok);
}

BOOST_AUTO_TEST_CASE(parallel_row_blocks_test)
{
  // Check that we cover all the rows exactly once, for various
  // numbers of tasks (including more tasks than rows), and the
  // single threaded case.
  ThreadPool& tpool = ThreadPool::thread_pool();
  for(int nthread : {1, ThreadPool::default_number_thread}) {
    tpool.number_thread(nthread);
    for(int ntask : {1, 3, 7, 100, 1000}) {
      std::vector<int> cnt(100, 0);
      std::vector<int> task_seen(static_cast<std::size_t>(std::min(ntask, 100)),
                                 0);
      parallel_row_blocks(100, ntask,
                          [&cnt, &task_seen](int k, int istart, int iend) {
                            task_seen[static_cast<std::size_t>(k)] += 1;
                            for(int i = istart; i < iend; ++i)
                              cnt[static_cast<std::size_t>(i)] += 1;
                          });
      for(std::size_t i = 0; i < 100; ++i)
        BOOST_CHECK_EQUAL(cnt[i], 1);
      // Each task index is used once, unless we did this serially
      // in which case we have one call for everything.
      if(nthread == 1 || ntask == 1)
        BOOST_CHECK_EQUAL(task_seen[0], 1);
      else
        for(int v : task_seen)
          BOOST_CHECK_EQUAL(v, 1);
    }
  }
  tpool.number_thread(ThreadPool::default_number_thread);
  // Zero rows does nothing
  bool called = false;
  parallel_row_blocks(0, 10, [&called](int, int, int) { called = true; });
  BOOST_CHECK(!called);
}

BOOST_AUTO_TEST_CASE(helper_cleanup)
{
  // An exception from a task in parallel_row_blocks is passed on,
  // and leaves the pool usable, including from another thread.
  auto throw_func = [](int k, int, int) {
    if(k == 2)
      throw Exception("Block failed");
  };
  BOOST_CHECK_THROW(parallel_row_blocks(100, 10, throw_func), Exception);
  bool other_thread_ok = false;
  ThreadErrors errs;
  std::thread t2(errs.wrap([&other_thread_ok]() {
    std::vector<int> res(100, -1);
    parallel_row_blocks(100, 10, [&res](int, int istart, int iend) {
      for(int i = istart; i < iend; ++i)
        res[static_cast<std::size_t>(i)] = i;
    });
    other_thread_ok = (res[99] == 99);
  }));
  t2.join();
  errs.rethrow();
  BOOST_CHECK(other_thread_ok);
}

BOOST_AUTO_TEST_CASE(direct_owner_and_parallel_row_blocks)
{
  // A thread owning the pool through a direct add_task makes another
  // thread's parallel_row_blocks throw rather than hang, and that
  // call gives up its turn, so it works once the owner has waited.
  ThreadPool& tpool = ThreadPool::thread_pool();
  std::atomic<bool> go(false);
  // add_task keeps a reference to the function, so it must outlive
  // the wait.
  auto wait_func = [&go](int) {
    while(!go)
      std::this_thread::yield();
  };
  tpool.add_task(wait_func, 0);
  bool first_threw = false;
  bool second_ok = false;
  std::atomic<bool> first_call_done(false);
  std::atomic<bool> owner_waited(false);
  ThreadErrors errs;
  std::thread t2(errs.wrap([&]() {
    try {
      parallel_row_blocks(10, 5, [](int, int, int) {});
    } catch(const Exception& e) {
      first_threw = std::string(e.what()).contains("another thread");
    } catch(...) {
      // Don't leave the main thread waiting for this one.
      first_call_done = true;
      throw;
    }
    first_call_done = true;
    while(!owner_waited)
      std::this_thread::yield();
    std::vector<int> res(10, -1);
    parallel_row_blocks(10, 5, [&res](int, int istart, int iend) {
      for(int i = istart; i < iend; ++i)
        res[static_cast<std::size_t>(i)] = i;
    });
    second_ok = (res[9] == 9);
  }));
  // Let t2 make its first call while we still own the pool.
  while(!first_call_done)
    std::this_thread::yield();
  go = true;
  tpool.wait_tasks_finish();
  owner_waited = true;
  t2.join();
  errs.rethrow();
  BOOST_CHECK(first_threw);
  BOOST_CHECK(second_ok);
}

BOOST_AUTO_TEST_CASE(direct_tasks_then_parallel_row_blocks)
{
  // In the same thread, parallel_row_blocks after a direct add_task
  // also waits for the earlier task, and rethrows its exception.
  ThreadPool& tpool = ThreadPool::thread_pool();
  auto throw_func = [](int) { throw Exception("Direct task failed"); };
  tpool.add_task(throw_func, 0);
  std::vector<int> res(10, -1);
  try {
    parallel_row_blocks(10, 5, [&res](int, int istart, int iend) {
      for(int i = istart; i < iend; ++i)
        res[static_cast<std::size_t>(i)] = i;
    });
    BOOST_FAIL("parallel_row_blocks should have thrown an exception");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("Direct task failed"));
  }
  // Its own tasks still ran, and the pool is usable afterwards
  BOOST_CHECK_EQUAL(res[9], 9);
  res.assign(10, -1);
  parallel_row_blocks(10, 5, [&res](int, int istart, int iend) {
    for(int i = istart; i < iend; ++i)
      res[static_cast<std::size_t>(i)] = i;
  });
  BOOST_CHECK_EQUAL(res[9], 9);
}

BOOST_AUTO_TEST_CASE(task_serial)
{
  // 0 outside a task; each task gets its own nonzero number, also
  // across parallel_row_blocks calls.
  BOOST_CHECK_EQUAL(ThreadPool::task_serial(), 0U);
  ThreadPool& tpool = ThreadPool::thread_pool();
  const RestoreNumberThread restore(tpool);
  tpool.number_thread(4);
  const int ntask = 20;
  const auto ntask_s = static_cast<std::size_t>(ntask);
  std::vector<std::uint64_t> serial(2 * ntask_s, 0);
  for(int rep = 0; rep < 2; ++rep)
    parallel_row_blocks(ntask, ntask, [&](int k, int, int) {
      serial[(static_cast<std::size_t>(rep) * ntask_s) +
             static_cast<std::size_t>(k)] = ThreadPool::task_serial();
    });
  BOOST_CHECK_EQUAL(ThreadPool::task_serial(), 0U);
  BOOST_CHECK(std::ranges::find(serial, 0U) == serial.end());
  std::ranges::sort(serial);
  BOOST_CHECK(std::ranges::adjacent_find(serial) == serial.end());
}

BOOST_AUTO_TEST_SUITE_END()
