#include "unit_test_support.h"
#include "tiled_file.h"
#include "geocal_thread_pool.h"
#include <atomic>
#include <cmath>
#include <chrono>
#include <latch>
#include <random>
#include <thread>
#include <vector>

using namespace GeoCal;

namespace {
using arr2 = std::array<std::ptrdiff_t, 2>;

// A file with known values, 100 * line + sample, counting its tile reads.
// Reads can be slowed down, and made to throw.
class CountingFile : public TiledFile<int, 2> {
public:
  CountingFile(const arr2& File_size, const arr2& Tile_size,
               unsigned int Number_tile, bool Shared)
    : TiledFile<int, 2>(File_size, Tile_size, Number_tile, Shared)
  {
  }
  void read_tile(const arr2& Min_index, const arr2& Max_index,
                 int* Res) const override
  {
    ++nread;
    if(Min_index[0] == 0 && Min_index[1] == 0)
      ++nread_first;
    if(serial_check) {
      // A read runs parallel code serially.
      int ntask = 0;
      parallel_row_blocks(10, 4, [&](int, int, int) { ++ntask; });
      if(ntask != 1)
        parallel_in_read = true;
    }
    std::this_thread::sleep_for(read_delay);
    if(nthrow > 0 && Min_index[0] == 0 && Min_index[1] == 0) {
      --nthrow;
      throw Exception("Read failed");
    }
    for(auto i = Min_index[0]; i < Max_index[0]; ++i)
      for(auto j = Min_index[1]; j < Max_index[1]; ++j, ++Res)
        *Res = static_cast<int>(100 * i + j);
  }
  void write_tile(const arr2& Min_index, const arr2& Max_index,
                  const int* V) const override
  {
    for(auto i = Min_index[0]; i < Max_index[0]; ++i)
      for(auto j = Min_index[1]; j < Max_index[1]; ++j, ++V)
        written.push_back(*V);
  }
  void clear() const { clear_tile(); }
  std::size_t number_tile_in_store() const
  {
    return shared_cache().number_tile_in_store();
  }
  bool owned() const { return shared_cache().owned(); }
  mutable std::atomic<int> nread{0};
  mutable std::atomic<int> nread_first{0};
  mutable std::atomic<int> nthrow{0};
  mutable std::atomic<bool> parallel_in_read{false};
  bool serial_check = false;
  std::chrono::milliseconds read_delay{0};
  mutable std::vector<int> written;
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(shared_tile_cache, GlobalFixture)

BOOST_AUTO_TEST_CASE(serial_same_as_unshared)
{
  // One thread reads the same tiles, in the same order, as the default
  // tiles: same values, number_swap and reads.
  for(unsigned int ntile : {1U, 2U, 4U}) {
    CountingFile a({57, 63}, {10, 8}, ntile, false);
    CountingFile b({57, 63}, {10, 8}, ntile, true);
    BOOST_CHECK(!a.shared_tiles());
    BOOST_CHECK(b.shared_tiles());
    BOOST_CHECK_EQUAL(b.number_tile(), static_cast<int>(ntile));
    std::mt19937 gen(ntile);
    std::uniform_int_distribution<int> line(0, 56);
    std::uniform_int_distribution<int> samp(0, 62);
    const CountingFile& ac = a;
    const CountingFile& bc = b;
    for(int k = 0; k < 5000; ++k) {
      // Runs of nearby pixels, then a jump, so there are hits and misses.
      int i = line(gen);
      int j = samp(gen);
      for(int m = 0; m < 5; ++m) {
        const int ii = std::min(i + m, 56);
        BOOST_REQUIRE_EQUAL(bc(ii, j), ac(ii, j));
        BOOST_REQUIRE_EQUAL(bc(ii, j), 100 * ii + j);
      }
    }
    BOOST_CHECK_EQUAL(b.number_swap(), a.number_swap());
    BOOST_CHECK_EQUAL(b.nread.load(), a.nread.load());
    // Area reads go to the file, and don't change the tiles.
    blitz::Array<int, 2> r = bc.read({3, 4}, {20, 30});
    BOOST_CHECK_EQUAL(r(5, 6), 100 * 8 + 10);
    // clear_tile drops them, so they are read again.
    (void)bc(0, 0);
    const int n = b.nread.load();
    (void)bc(0, 0);
    BOOST_CHECK_EQUAL(b.nread.load(), n);
    b.clear();
    (void)bc(0, 0);
    BOOST_CHECK_EQUAL(b.nread.load(), n + 1);
  }
}

BOOST_AUTO_TEST_CASE(no_writes)
{
  CountingFile b({20, 20}, {5, 5}, 2, true);
  // Reading through a non const object works; writing throws.
  BOOST_CHECK_EQUAL(static_cast<int>(b(1, 2)), 102);
  BOOST_CHECK_THROW(b(1, 2) = 5, Exception);
  BOOST_CHECK_THROW(b(1, 2) += 5, Exception);
  BOOST_CHECK_THROW(++b(1, 2), Exception);
  BOOST_CHECK_EQUAL(static_cast<int>(b(1, 2)), 102);
  blitz::Array<int, 2> v(2, 2);
  v = 1;
  BOOST_CHECK_THROW(b.write({0, 0}, v), Exception);
  BOOST_CHECK(b.written.empty());
  b.flush();
  BOOST_CHECK(b.written.empty());
  // The default tiles still write.
  CountingFile a({20, 20}, {5, 5}, 2, false);
  a(1, 2) = 5;
  BOOST_CHECK_EQUAL(static_cast<const CountingFile&>(a)(1, 2), 5);
  a.flush();
  BOOST_CHECK_EQUAL(a.written.size(), 25U);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // 16 tiles; with 4 per thread and 8 threads the store holds 4 + 7 = 11,
  // so tiles get dropped and read again. With 16 per thread they all
  // fit, and each tile is read once.
  for(unsigned int ntile : {4U, 16U}) {
    CountingFile f({40, 40}, {10, 10}, ntile, true);
    f.read_delay = std::chrono::milliseconds(1);
    const CountingFile& fc = f;
    std::atomic<int> nbad{0};
    ThreadErrors errs;
    std::vector<std::thread> th;
    th.reserve(8);
    for(int t = 0; t < 8; ++t)
      th.emplace_back(errs.wrap([&, t] {
        std::mt19937 gen(static_cast<unsigned>(t));
        std::uniform_int_distribution<int> d(0, 39);
        for(int k = 0; k < 3000; ++k) {
          const int i = d(gen);
          const int j = d(gen);
          if(fc(i, j) != 100 * i + j)
            ++nbad;
        }
      }));
    for(auto& t : th)
      t.join();
    errs.rethrow();
    BOOST_CHECK_EQUAL(nbad.load(), 0);
    if(ntile == 16) {
      BOOST_CHECK_EQUAL(f.nread.load(), 16);
      BOOST_CHECK_EQUAL(f.number_swap(), 16U);
    } else
      BOOST_CHECK(f.nread.load() > 16);
  }
}

BOOST_AUTO_TEST_CASE(store_shrinks_back)
{
  // After a call with several threads the store holds a tile per extra
  // thread; once only one thread reads again, it shrinks back to
  // Number_tile.
  CountingFile f({80, 80}, {10, 10}, 4, true);
  const CountingFile& fc = f;
  {
    // The threads wait at the end until we have looked at the store
    // (they count only while they run).
    std::latch read_done(8);
    std::latch may_exit(1);
    ThreadErrors errs;
    std::vector<std::thread> th;
    th.reserve(8);
    for(int t = 0; t < 8; ++t)
      th.emplace_back(errs.wrap([&, t] {
        try {
          for(int k = 0; k < 64; ++k) {
            const int i = 10 * ((k + t) % 8) + 5;
            const int j = 10 * (k / 8) + 5;
            (void)fc(i, j);
          }
        } catch(...) {
          // Don't leave the main thread waiting for this one.
          read_done.count_down();
          throw;
        }
        read_done.count_down();
        may_exit.wait();
      }));
    read_done.wait();
    BOOST_CHECK(f.number_tile_in_store() > 4U);
    may_exit.count_down();
    for(auto& t : th)
      t.join();
    errs.rethrow();
  }
  for(int k = 0; k < 64; ++k)
    BOOST_CHECK_EQUAL(fc(10 * (k % 8) + 1, 10 * (k / 8) + 2),
                      100 * (10 * (k % 8) + 1) + 10 * (k / 8) + 2);
  BOOST_CHECK_EQUAL(f.number_tile_in_store(), 4U);
}

BOOST_AUTO_TEST_CASE(pool_task_isnt_owner)
{
  // First read inside a parallel call: the pool thread doesn't become
  // the owner, so the calling thread does when it reads afterwards.
  ThreadPool& tp = ThreadPool::thread_pool();
  const int nthread_save = tp.number_thread();
  tp.number_thread(4);
  CountingFile f({40, 40}, {10, 10}, 4, true);
  const CountingFile& fc = f;
  std::atomic<int> nbad{0};
  parallel_row_blocks(40, 4, [&](int, int Istart, int Iend) {
    for(int i = Istart; i < Iend; ++i)
      for(int j = 0; j < 40; ++j)
        if(fc(i, j) != 100 * i + j)
          ++nbad;
  });
  BOOST_CHECK_EQUAL(nbad.load(), 0);
  BOOST_CHECK(!f.owned());
  BOOST_CHECK_EQUAL(fc(1, 1), 101);
  BOOST_CHECK(f.owned());
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_CASE(read_throws_with_waiters)
{
  // The first read of tile (0, 0) throws, slowly, while other threads
  // wait for it. One thread gets the exception; a waiter then reads the
  // tile itself.
  CountingFile f({40, 40}, {10, 10}, 4, true);
  f.read_delay = std::chrono::milliseconds(50);
  f.nthrow = 1;
  const CountingFile& fc = f;
  std::atomic<int> nexcept{0};
  std::atomic<int> nok{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(6);
  for(int t = 0; t < 6; ++t)
    th.emplace_back(errs.wrap([&] {
      try {
        if(fc(3, 4) == 304)
          ++nok;
      } catch(const Exception&) {
        ++nexcept;
      }
    }));
  for(auto& t : th)
    t.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nexcept.load(), 1);
  BOOST_CHECK_EQUAL(nok.load(), 5);
  BOOST_CHECK_EQUAL(f.nread_first.load(), 2);
  BOOST_CHECK_EQUAL(f.number_swap(), 1U);
  // Single thread: the failed read leaves nothing behind.
  CountingFile g({40, 40}, {10, 10}, 1, true);
  g.nthrow = 1;
  const CountingFile& gc = g;
  BOOST_CHECK_THROW((void)gc(1, 1), Exception);
  BOOST_CHECK_EQUAL(gc(1, 1), 101);
  BOOST_CHECK_EQUAL(gc(25, 25), 2525);
  BOOST_CHECK_EQUAL(gc(1, 1), 101);
}

BOOST_AUTO_TEST_CASE(other_tiles_dont_wait)
{
  // While one thread reads a slow tile, another reads a tile already in
  // the store without waiting.
  CountingFile f({40, 40}, {10, 10}, 4, true);
  const CountingFile& fc = f;
  BOOST_CHECK_EQUAL(fc(15, 15), 1515);
  f.read_delay = std::chrono::milliseconds(500);
  ThreadErrors errs;
  std::thread slow(errs.wrap([&] { (void)fc(35, 35); }));
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  auto t0 = std::chrono::steady_clock::now();
  int v = 0;
  std::thread fast(errs.wrap([&] { v = fc(16, 17); }));
  fast.join();
  auto t1 = std::chrono::steady_clock::now();
  slow.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(v, 1617);
  BOOST_CHECK(t1 - t0 < std::chrono::milliseconds(300));
}

BOOST_AUTO_TEST_CASE(read_runs_serially)
{
  ThreadPool& tp = ThreadPool::thread_pool();
  const int nthread_save = tp.number_thread();
  tp.number_thread(4);
  BOOST_CHECK(!ThreadPool::run_serially());
  {
    const RunSerially s;
    BOOST_CHECK(ThreadPool::run_serially());
  }
  BOOST_CHECK(!ThreadPool::run_serially());
  CountingFile f({40, 40}, {10, 10}, 4, true);
  f.serial_check = true;
  BOOST_CHECK_EQUAL(static_cast<const CountingFile&>(f)(5, 5), 505);
  BOOST_CHECK(!f.parallel_in_read.load());
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_CASE(reader)
{
  // TiledFileBase::Reader: the same values as get_double, and the same
  // number_swap as the same reads through the file (the reader uses the
  // thread's own tiles), shared tiles or not; interpolate is the
  // bilinear formula on the values.
  for(bool shared : {false, true}) {
    CountingFile a({57, 63}, {10, 8}, 4, shared);
    CountingFile b({57, 63}, {10, 8}, 4, shared);
    const CountingFile& ac = a;
    auto rd = b.reader();
    int nbad = 0;
    for(int i = 0; i < 57; ++i)
      for(int j = 0; j < 63; ++j)
        if(rd->get_double(arr2{i, j}) != ac.get_double(arr2{i, j}))
          ++nbad;
    BOOST_CHECK_EQUAL(nbad, 0);
    BOOST_CHECK_EQUAL(a.number_swap(), b.number_swap());
    for(int i = 0; i < 56; ++i)
      for(int j = 0; j < 62; ++j) {
        const double l = i + 0.25, smp = j + 0.75;
        // 100 * line + sample is linear, so interpolation is exact.
        if(std::abs(rd->interpolate(l, smp) - (100 * l + smp)) > 1e-9)
          ++nbad;
      }
    BOOST_CHECK_EQUAL(nbad, 0);
  }
  // A 1 dimensional file has no interpolate.
  class File1d : public TiledFile<int, 1> {
  public:
    File1d() : TiledFile<int, 1>({{20}}, {{5}}, 2, true) {}
    void read_tile(const std::array<std::ptrdiff_t, 1>& Min_index,
                   const std::array<std::ptrdiff_t, 1>& Max_index,
                   int* Res) const override
    {
      for(auto i = Min_index[0]; i < Max_index[0]; ++i, ++Res)
        *Res = static_cast<int>(i);
    }
    void write_tile(const std::array<std::ptrdiff_t, 1>&,
                    const std::array<std::ptrdiff_t, 1>&,
                    const int*) const override
    {
    }
  };
  File1d f1;
  auto r1 = f1.reader();
  BOOST_CHECK_EQUAL(r1->get_double({{7}}), 7.0);
  BOOST_CHECK_THROW(r1->interpolate(1.5, 0), Exception);
}

BOOST_AUTO_TEST_CASE(reader_threads)
{
  // Each thread its own reader (one per row, as an algorithm uses
  // them), all on one shared file, the main thread the owner: right
  // values, and with every tile fitting each tile is read once.
  CountingFile f({40, 40}, {10, 10}, 16, true);
  const CountingFile& fc = f;
  (void)fc(0, 0);
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(8);
  for(int t = 0; t < 8; ++t)
    th.emplace_back(errs.wrap([&, t] {
      for(int i = 0; i < 39; ++i) {
        auto rd = fc.reader();
        for(int j = 0; j < 39; ++j) {
          const double l = (i + t) % 39 + 0.5, smp = j + 0.25;
          if(std::abs(rd->interpolate(l, smp) - (100 * l + smp)) > 1e-9)
            ++nbad;
        }
      }
    }));
  for(auto& t : th)
    t.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
  BOOST_CHECK_EQUAL(f.nread.load(), 16);
}

BOOST_AUTO_TEST_SUITE_END()
