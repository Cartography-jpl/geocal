#include "unit_test_support.h"
#include "raster_multifile.h"
#include "memory_raster_image.h"
#include "coordinate_converter.h"
#include <memory>
#include <sstream>
#include <array>
#include <atomic>
#include <chrono>
#include <random>
#include <thread>
#include <vector>

using namespace GeoCal;

namespace {
// A memory image that isn't thread safe: it counts its reads in a plain
// int, a data race unless its reads are serialized (TSan reports it).
class CountingImage : public MemoryRasterImage {
public:
  using MemoryRasterImage::MemoryRasterImage;
  ThreadSafety thread_safety_self() const override
  {
    return ThreadSafety::NOT_THREAD_SAFE;
  }
  int unchecked_read(int Line, int Sample) const override
  {
    ++nread;
    return MemoryRasterImage::unchecked_read(Line, Sample);
  }
  mutable int nread = 0;
};

// 64 x 64 of 8 x 8 files; the file at (tl, ts) is missing when
// (tl + 2 * ts) % 5 == 4. Values 1000 * id + 10 * line + sample within
// the file. It says which file covers a pixel (file_cell), counts its
// opens per file, and can make the file at (0, 0) not thread safe.
class KeyedMultifile : public RasterMultifile {
public:
  explicit KeyedMultifile(int Number_tile = 4, bool Unsafe_first = false)
    : RasterMultifile(
          MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                  10, 20, 18, 12, 64, 64),
          Number_tile, false, -7),
      unsafe_first(Unsafe_first), nopen(64)
  {
  }
  ThreadSafety thread_safety_self() const override
  {
    return typeid(*this) == typeid(KeyedMultifile)
               ? ThreadSafety::THREAD_SAFE
               : ThreadSafety::NOT_THREAD_SAFE;
  }
  static bool missing(int Tl, int Ts) { return (Tl + 2 * Ts) % 5 == 4; }
  static int expect(int Line, int Sample)
  {
    const int tl = Line / 8;
    const int ts = Sample / 8;
    if(missing(tl, ts))
      return -7;
    return 1000 * (1 + ts + 8 * tl) + 10 * (Line % 8) + Sample % 8;
  }
  bool unsafe_first;
  std::chrono::milliseconds open_delay{0};
  mutable std::vector<std::atomic<int>> nopen;
  std::shared_ptr<CountingImage> first;
protected:
  bool file_cell(int Line, int Sample, RasterMultifileCell& C) const override
  {
    const int tl = Line / 8;
    const int ts = Sample / 8;
    C = RasterMultifileCell{.key = tl * 8 + ts,
                            .line_offset = tl * 8,
                            .sample_offset = ts * 8,
                            .number_line = 8,
                            .number_sample = 8,
                            .has_file = !missing(tl, ts)};
    return true;
  }
  RasterMultifileTile get_file(int Line, int Sample) const override
  {
    const int tl = Line / 8;
    const int ts = Sample / 8;
    if(missing(tl, ts))
      return RasterMultifileTile();
    ++nopen[static_cast<std::size_t>(tl) * 8 + static_cast<std::size_t>(ts)];
    std::this_thread::sleep_for(open_delay);
    std::shared_ptr<MemoryRasterImage> t;
    if(unsafe_first && tl == 0 && ts == 0) {
      auto c = std::make_shared<CountingImage>(8, 8, 0);
      const_cast<KeyedMultifile*>(this)->first = c;
      t = c;
    } else
      t = std::make_shared<MemoryRasterImage>(8, 8, 0);
    for(int i = 0; i < 8; ++i)
      for(int j = 0; j < 8; ++j)
        t->write(i, j, expect(tl * 8 + i, ts * 8 + j));
    return RasterMultifileTile(t, tl * 8, ts * 8);
  }
};

// Read Mf from N threads, random pixels; the number of wrong values.
int hammer(const RasterImage& Mf, int Nthread, int Nread)
{
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(static_cast<std::size_t>(Nthread));
  for(int t = 0; t < Nthread; ++t)
    th.emplace_back(errs.wrap([&, t] {
      std::mt19937 gen(static_cast<unsigned>(t));
      std::uniform_int_distribution<int> d(0, 63);
      for(int k = 0; k < Nread; ++k) {
        const int i = d(gen);
        const int j = d(gen);
        if(Mf(i, j) != KeyedMultifile::expect(i, j))
          ++bad;
      }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  return bad.load();
}
} // namespace

// 8x8 image made of 4 tiles of 4x4, in a 2x2 grid. Tile ids are
// 1 (upper left), 2 (upper right), 3 (lower left); the lower right
// tile is missing. Pixel value is 1000 * id + 10 * line + sample, where
// line and sample are relative to the tile.
class TestMultifile : public RasterMultifile {
public:
  explicit TestMultifile(bool No_coverage_is_error = true, int Fill = -1,
                         int Number_tile = 4)
    : RasterMultifile(
          MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                  10, 20, 18, 12, 8, 8),
          Number_tile, No_coverage_is_error, Fill)
  {
  }
protected:
  RasterMultifileTile get_file(int Line, int Sample) const override
  {
    int tl = Line / 4, ts = Sample / 4;
    if(tl == 1 && ts == 1)
      return RasterMultifileTile();
    int id = 1 + ts + 2 * tl;
    std::shared_ptr<MemoryRasterImage> t =
        std::make_shared<MemoryRasterImage>(4, 4, 0);
    for(int i = 0; i < 4; ++i)
      for(int j = 0; j < 4; ++j)
        t->write(i, j, 1000 * id + 10 * i + j);
    return RasterMultifileTile(t, tl * 4, ts * 4);
  }
};

BOOST_FIXTURE_TEST_SUITE(raster_multifile, GlobalFixture)

BOOST_AUTO_TEST_CASE(tile_in_tile)
{
  std::shared_ptr<RasterImage> t(new MemoryRasterImage(4, 4, 5));
  RasterMultifileTile mt(t, 8, 12);
  BOOST_CHECK(mt.in_tile(8, 12));
  BOOST_CHECK(mt.in_tile(11, 15));
  BOOST_CHECK(!mt.in_tile(7, 12));
  BOOST_CHECK(!mt.in_tile(8, 11));
  BOOST_CHECK(!mt.in_tile(12, 12));
  BOOST_CHECK(!mt.in_tile(8, 16));
  BOOST_CHECK_EQUAL(mt.unchecked_read(9, 13), 5);
  mt.unchecked_write(9, 13, 77);
  BOOST_CHECK_EQUAL(mt.unchecked_read(9, 13), 77);
  mt.unchecked_write(9, 13, 2.0);
  BOOST_CHECK_CLOSE(mt.unchecked_read_double(9, 13), 2.0, 1e-10);
  // Empty tile contains nothing
  RasterMultifileTile e;
  BOOST_CHECK(!e.in_tile(0, 0));
  BOOST_CHECK(!e.data);
}

BOOST_AUTO_TEST_CASE(read)
{
  TestMultifile mf;
  BOOST_CHECK_EQUAL(mf.number_line(), 8);
  BOOST_CHECK_EQUAL(mf.number_sample(), 8);
  BOOST_CHECK_EQUAL(mf.number_tile(), 4);
  BOOST_CHECK(mf.no_coverage_is_error());
  BOOST_CHECK_EQUAL(mf.number_file_read(), 0);
  BOOST_CHECK_EQUAL(mf(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf(1, 2), 1012);
  BOOST_CHECK_EQUAL(mf(0, 5), 2001);
  BOOST_CHECK_EQUAL(mf(6, 3), 3023);
  BOOST_CHECK_CLOSE(mf.unchecked_read_double(6, 3), 3023.0, 1e-10);
  BOOST_CHECK_EQUAL(mf.number_file_read(), 3);
  // Already cached, no more reads
  BOOST_CHECK_EQUAL(mf(3, 3), 1033);
  BOOST_CHECK_EQUAL(mf.number_file_read(), 3);
  mf.reset_number_file_read();
  BOOST_CHECK_EQUAL(mf.number_file_read(), 0);
  std::ostringstream os;
  os << mf;
  BOOST_CHECK(os.str().contains("RasterMultifile 8 x 8"));
}

BOOST_AUTO_TEST_CASE(read_ptr)
{
  TestMultifile mf;
  // Within a single tile
  std::array<int, 6> buf{};
  mf.read_ptr(1, 1, 2, 3, buf.data());
  BOOST_CHECK_EQUAL(buf[0], 1011);
  BOOST_CHECK_EQUAL(buf[2], 1013);
  BOOST_CHECK_EQUAL(buf[3], 1021);
  BOOST_CHECK_EQUAL(buf[5], 1023);
  // Crossing tile boundaries, falls back to pixel by pixel
  std::array<int, 8> buf2{};
  mf.read_ptr(2, 2, 4, 2, buf2.data());
  std::array<int, 8> expect = {1022, 1023, 1032, 1033, 3002, 3003, 3012, 3013};
  for(std::size_t i = 0; i < 8; ++i)
    BOOST_CHECK_EQUAL(buf2[i], expect[i]);
  mf.read_ptr(1, 2, 1, 4, buf2.data());
  BOOST_CHECK_EQUAL(buf2[0], 1012);
  BOOST_CHECK_EQUAL(buf2[1], 1013);
  BOOST_CHECK_EQUAL(buf2[2], 2010);
  BOOST_CHECK_EQUAL(buf2[3], 2011);
  // Tile eviction: fewer cached tiles than files used
  TestMultifile mf2(true, -1, 1);
  BOOST_CHECK_EQUAL(mf2(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf2(0, 4), 2000);
  BOOST_CHECK_EQUAL(mf2(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf2.number_file_read(), 3);
}

BOOST_AUTO_TEST_CASE(write)
{
  TestMultifile mf;
  static_cast<RasterImage&>(mf).write(5, 1, 42);
  BOOST_CHECK_EQUAL(mf(5, 1), 42);
  static_cast<RasterImage&>(mf).write(5, 1, 4.0);
  BOOST_CHECK_CLOSE(mf.unchecked_read_double(5, 1), 4.0, 1e-10);
  // Write to a location with no file is an error
  BOOST_CHECK_THROW(static_cast<RasterImage&>(mf).write(6, 6, 1), NoCoverage);
  BOOST_CHECK_THROW(static_cast<RasterImage&>(mf).write(6, 6, 1.0), NoCoverage);
}

BOOST_AUTO_TEST_CASE(no_coverage)
{
  TestMultifile mf;
  BOOST_CHECK_THROW(mf(5, 5), NoCoverage);
  BOOST_CHECK_THROW(mf.unchecked_read_double(5, 5), NoCoverage);
  // Out of range is a different error
  BOOST_CHECK_THROW(mf(8, 0), Exception);
  BOOST_CHECK_THROW(mf(0, -1), Exception);
  // Not an error: return fill value
  TestMultifile mf2(false, -999);
  BOOST_CHECK(!mf2.no_coverage_is_error());
  BOOST_CHECK_EQUAL(mf2.no_coverage_fill_value(), -999);
  BOOST_CHECK_EQUAL(mf2(5, 5), -999);
  BOOST_CHECK_CLOSE(mf2.unchecked_read_double(7, 7), -999.0, 1e-10);
  BOOST_CHECK_EQUAL(mf2(1, 1), 1011);
}

BOOST_AUTO_TEST_CASE(keyed_serial)
{
  KeyedMultifile mf;
  for(int i = 0; i < 64; ++i)
    for(int j = 0; j < 64; ++j)
      BOOST_REQUIRE_EQUAL(mf(i, j), KeyedMultifile::expect(i, j));
  // A cell with no file is remembered: reading it again opens nothing
  // (and get_file isn't asked).
  const int n = mf.number_file_read();
  for(int k = 0; k < 100; ++k)
    BOOST_CHECK_EQUAL(mf(4 * 8 + 1, 0 * 8 + 2), -7); // Cell (4, 0)
  BOOST_CHECK_EQUAL(mf.number_file_read(), n);
  // Area reads within one file and across files.
  blitz::Array<int, 2> a = mf.read(3, 5, 10, 12);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 12; ++j)
      BOOST_CHECK_EQUAL(a(i, j), KeyedMultifile::expect(3 + i, 5 + j));
}

BOOST_AUTO_TEST_CASE(keyed_threads)
{
  // With room for every file, each is opened once, however many threads
  // ask for it at the same time.
  KeyedMultifile mf(64);
  mf.open_delay = std::chrono::milliseconds(2);
  BOOST_CHECK(mf.thread_safety() == ThreadSafety::THREAD_SAFE);
  BOOST_CHECK_EQUAL(hammer(mf, 8, 5000), 0);
  for(int k = 0; k < 64; ++k)
    BOOST_CHECK(mf.nopen[static_cast<std::size_t>(k)].load() <= 1);
  // With 4 files per thread, they are opened again as needed, and the
  // store shrinks back once one thread reads.
  KeyedMultifile mf2(4);
  BOOST_CHECK_EQUAL(hammer(mf2, 8, 5000), 0);
  for(int i = 0; i < 64; i += 8)
    BOOST_CHECK_EQUAL(mf2(i, 1), KeyedMultifile::expect(i, 1));
  BOOST_CHECK(mf2.number_file_in_store() <= 4U);
}

BOOST_AUTO_TEST_CASE(unsafe_file_serialized)
{
  // The file at (0, 0) isn't thread safe; its reads are serialized
  // (TSan reports the count's race if they aren't).
  KeyedMultifile mf(64, true);
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(8);
  for(int t = 0; t < 8; ++t)
    th.emplace_back(errs.wrap([&, t] {
      for(int k = 0; k < 2000; ++k) {
        const int i = (k + t) % 8;
        const int j = (3 * k + t) % 8;
        if(mf(i, j) != KeyedMultifile::expect(i, j))
          ++bad;
      }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
  BOOST_REQUIRE(mf.first);
  BOOST_CHECK_EQUAL(mf.first->nread, 8 * 2000);
}

BOOST_AUTO_TEST_CASE(unkeyed_threads)
{
  // TestMultifile can't say which file covers a pixel: opens are made
  // one at a time, and reads from threads are still right.
  TestMultifile mf(false, -999, 4);
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(4);
  for(int t = 0; t < 4; ++t)
    th.emplace_back(errs.wrap([&, t] {
      for(int k = 0; k < 4000; ++k) {
        const int i = (k * 7 + t) % 8;
        const int j = (k * 3 + 2 * t) % 8;
        const int tl = i / 4;
        const int ts = j / 4;
        const int e = (tl == 1 && ts == 1)
                          ? -999
                          : 1000 * (1 + ts + 2 * tl) + 10 * (i % 4) + j % 4;
        if(mf(i, j) != e)
          ++bad;
      }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
