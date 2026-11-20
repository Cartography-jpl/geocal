#include "unit_test_support.h"
#include <numbers>
#include "geocal_fft.h"
#include "geocal_exception.h"
#include "geocal_thread_pool.h"
#include <complex>
#include <vector>

using namespace GeoCal;
using namespace blitz;
BOOST_FIXTURE_TEST_SUITE(geocal_fft, GlobalFixture)

BOOST_AUTO_TEST_CASE(set_of_point)
{
  // Create a simple lattice and then take the FFT of it
  Fft2dForward fft(256, 256);
  fft.data_in = 0;
  fft.data_in(128, 128) = 1.0;
  fft.data_in(128, 148) = 1.0;
  fft.data_in(128, 158) = 1.0;
  fft.data_in(128 + 10, 128 + 3) = 1.0;
  fft.data_in(128 + 10, 148 + 3) = 1.0;
  fft.data_in(128 + 10, 158 + 3) = 1.0;
  fft.data_in(128 + 2 * 10, 128 + 2 * 3) = 1.0;
  fft.data_in(128 + 2 * 10, 148 + 2 * 3) = 1.0;
  fft.data_in(128 + 2 * 10, 158 + 2 * 3) = 1.0;
  fft.data_in(128 + 3 * 10, 128 + 3 * 3) = 1.0;
  fft.data_in(128 + 3 * 10, 148 + 3 * 3) = 1.0;
  fft.data_in(128 + 3 * 10, 158 + 3 * 3) = 1.0;
  fft.data_in(128 + 4 * 10, 128 + 4 * 3) = 1.0;
  fft.data_in(128 + 4 * 10, 148 + 4 * 3) = 1.0;
  fft.data_in(128 + 4 * 10, 158 + 4 * 3) = 1.0;
  // Keep a copy, to check that run_fft leaves data_in unchanged.
  Array<double, 2> data_in_copy(fft.data_in.copy());
  fft.run_fft();
  // Output is 256 x 129 (Ncol / 2 + 1)
  BOOST_CHECK_EQUAL(fft.data_out.rows(), 256);
  BOOST_CHECK_EQUAL(fft.data_out.cols(), 129);
  // Compare with the DFT sum directly, including rows past the first
  // (data_out used to be a 256 x 256 view of the packed 256 x 129 output,
  // so only row 0 was right).
  std::vector<std::pair<int, int>> pts;
  for(int i = 0; i < 256; ++i)
    for(int j = 0; j < 256; ++j)
      if(data_in_copy(i, j) != 0)
        pts.emplace_back(i, j);
  for(auto [k, l] : std::vector<std::pair<int, int>>{
          {0, 0}, {10, 5}, {1, 128}, {255, 0}, {100, 77}, {200, 3}}) {
    std::complex<double> v = 0;
    for(auto [i, j] : pts)
      v += std::polar(1.0, -2 * std::numbers::pi *
                               (static_cast<double>(k) * i / 256.0 +
                                static_cast<double>(l) * j / 256.0));
    BOOST_CHECK_SMALL(std::abs(fft.data_out(k, l) - v), 1e-9);
  }

  BOOST_CHECK_MATRIX_CLOSE(fft.data_in, data_in_copy);
  // Check that going backwards gives the original data. Note that the
  // transform is unnormalized, so going forwards and then backwards gives
  // Nrow * Ncol * original data.
  Fft2dBackward fftback(256, 256);
  fftback.data_in = fft.data_out;
  fftback.run_fft();
  BOOST_CHECK_MATRIX_CLOSE(fftback.data_out / (256 * 256), data_in_copy);
}

BOOST_AUTO_TEST_CASE(analytic_delta)
{
  // A single row transform of a delta function at column c0 is the
  // complex exponential exp(-2 pi i k c0 / N). Only the first N/2+1
  // columns are filled by a real to complex transform.
  const int n = 16, c0 = 3;
  Fft2dForward fft(1, n);
  fft.data_in = 0;
  fft.data_in(0, c0) = 1.0;
  fft.run_fft();
  for(int k = 0; k <= n / 2; k++) {
    BOOST_CHECK_SMALL(real(fft.data_out(0, k)) -
                          cos(2 * std::numbers::pi * k * c0 / n),
                      1e-12);
    BOOST_CHECK_SMALL(imag(fft.data_out(0, k)) +
                          sin(2 * std::numbers::pi * k * c0 / n),
                      1e-12);
  }
  // Constant input has all of its energy in the zero frequency.
  Fft2dForward fft2(8, 8);
  fft2.data_in = 2.0;
  fft2.run_fft();
  BOOST_CHECK_CLOSE(real(fft2.data_out(0, 0)), 2.0 * 64, 1e-10);
  BOOST_CHECK_SMALL(imag(fft2.data_out(0, 0)), 1e-10);
  // The rest of the (Nrow x (Ncol/2+1)) output is zero. The output is
  // contiguous, so look at the flat storage.
  const std::complex<double>* p = fft2.data_out.data();
  for(int i = 1; i < 8 * (8 / 2 + 1); i++)
    BOOST_CHECK_SMALL(std::abs(p[i]), 1e-10);
}

BOOST_AUTO_TEST_CASE(non_square_round_trip)
{
  const int nr = 12, nc = 20;
  Fft2dForward fft(nr, nc);
  for(int i = 0; i < nr; i++)
    for(int j = 0; j < nc; j++)
      fft.data_in(i, j) = sin(0.7 * i) + cos(0.3 * j + 0.1 * i) + 0.01 * i * j;
  Array<double, 2> orig(fft.data_in.copy());
  fft.run_fft();
  Fft2dBackward back(nr, nc);
  // Both are nr x (nc / 2 + 1)
  BOOST_CHECK_EQUAL(back.data_in.cols(), nc / 2 + 1);
  back.data_in = fft.data_out;
  back.run_fft();
  Array<double, 2> rt(back.data_out / (nr * nc));
  BOOST_CHECK_MATRIX_CLOSE_TOL(rt, orig, 1e-10);
  // Printing
  std::ostringstream os;
  os << fft << " " << back;
  BOOST_CHECK_EQUAL(os.str(), "Fft2dForward 12 x 20 Fft2dBackward 12 x 20");
}

BOOST_AUTO_TEST_CASE(odd_size_round_trip)
{
  // An odd number of columns (the complex data has (Ncol - 1) / 2 + 1
  // columns, so the backward transform has to be told Ncol), and a single
  // row and column.
  for(auto [nr, nc] :
      std::vector<std::pair<int, int>>{{7, 15}, {1, 1}, {5, 1}}) {
    Fft2dForward fft(nr, nc);
    for(int i = 0; i < nr; i++)
      for(int j = 0; j < nc; j++)
        fft.data_in(i, j) = cos(0.4 * i + 0.9 * j) + 0.1 * j;
    Array<double, 2> orig(fft.data_in.copy());
    fft.run_fft();
    BOOST_CHECK_EQUAL(fft.data_out.cols(), nc / 2 + 1);
    Fft2dBackward back(nr, nc);
    back.data_in = fft.data_out;
    back.run_fft();
    Array<double, 2> rt(back.data_out / (nr * nc));
    BOOST_CHECK_MATRIX_CLOSE_TOL(rt, orig, 1e-12);
  }
}

BOOST_AUTO_TEST_CASE(bad_size)
{
  BOOST_CHECK_THROW(Fft2dForward(0, 4), Exception);
  BOOST_CHECK_THROW(Fft2dBackward(4, -1), Exception);
  // A C++ caller that resizes the arrays gets an exception, not a write
  // past the end.
  Fft2dForward fft(4, 4);
  fft.data_out.resize(4, 4);
  BOOST_CHECK_THROW(fft.run_fft(), Exception);
}

// Different objects in several threads at once give the same results as
// in one thread (pocketfft's plan cache is shared between them).
BOOST_AUTO_TEST_CASE(parallel_transforms)
{
  const int ntask = 24;
  auto run = [](int Task) {
    int nr = 16 + 4 * (Task % 5), nc = 20 + 2 * (Task % 3);
    Fft2dForward fft(nr, nc);
    for(int i = 0; i < nr; i++)
      for(int j = 0; j < nc; j++)
        fft.data_in(i, j) = sin(0.3 * i * (Task + 1)) + cos(0.2 * j);
    fft.run_fft();
    Array<std::complex<double>, 2> res(fft.data_out.copy());
    return res;
  };
  std::vector<Array<std::complex<double>, 2>> serial, parallel(ntask);
  for(int t = 0; t < ntask; ++t)
    serial.push_back(run(t));
  ThreadPool& tp = ThreadPool::thread_pool();
  int nthread_save = tp.number_thread();
  tp.number_thread(4);
  parallel_row_blocks(ntask, ntask, [&](int, int Start, int End) {
    for(int t = Start; t < End; ++t)
      parallel[static_cast<std::size_t>(t)].reference(run(t));
  });
  tp.number_thread(nthread_save);
  for(std::size_t t = 0; t < serial.size(); ++t)
    BOOST_CHECK(all(parallel[t] == serial[t]));
}

BOOST_AUTO_TEST_SUITE_END()
