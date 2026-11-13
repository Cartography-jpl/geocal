#include "unit_test_support.h"
#include "geocal_fftw.h"
#include "geocal_config.h"
#include <complex>
#include <vector>
#include <cmath>

using namespace GeoCal;
using namespace blitz;
BOOST_FIXTURE_TEST_SUITE(geocal_fftw, GlobalFixture)

BOOST_AUTO_TEST_CASE(set_of_point)
{
#ifndef HAVE_FFTW
  return;
#endif  
// Create a simple lattice and then take the FFT of it
  Fftw2dForward fft(256, 256);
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
  // Keep a copy around, because run_fft may destroy data_in.
  Array<double, 2> data_in_copy(fft.data_in.copy());
  fft.run_fft();
  // Output is 256 x 129 (Ncol / 2 + 1)
  BOOST_CHECK_EQUAL(fft.data_out.rows(), 256);
  BOOST_CHECK_EQUAL(fft.data_out.cols(), 129);
  // Compare with the DFT sum directly, including rows past the first
  // (data_out used to be a 256 x 256 view of the packed 256 x 129 output,
  // so only row 0 was right).
  std::vector<std::pair<int, int> > pts;
  for(int i = 0; i < 256; ++i)
    for(int j = 0; j < 256; ++j)
      if(data_in_copy(i, j) != 0)
        pts.push_back(std::make_pair(i, j));
  int kl[][2] = {{0, 0}, {10, 5}, {1, 128}, {255, 0}, {100, 77}, {200, 3}};
  for(auto& p : kl) {
    std::complex<double> v = 0;
    for(auto& ij : pts)
      v += std::polar(1.0, -2 * M_PI * (double(p[0]) * ij.first / 256.0 +
                                        double(p[1]) * ij.second / 256.0));
    BOOST_CHECK_SMALL(std::abs(fft.data_out(p[0], p[1]) - v), 1e-9);
  }

  // Check that going backwards gives the original data. Note that the
  // FFTW is unnormalized, so going forwards and then backwards gives
  // Nrow * Ncol * original data.
  Fftw2dBackward fftback(256, 256);
  fftback.data_in = fft.data_out;
  fftback.run_fft();
  BOOST_CHECK_MATRIX_CLOSE(fftback.data_out / (256 * 256), data_in_copy);
}

BOOST_AUTO_TEST_SUITE_END()

