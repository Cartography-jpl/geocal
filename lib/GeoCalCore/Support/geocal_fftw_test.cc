#include "unit_test_support.h"
#include "geocal_fftw.h"
#include "geocal_build_config.h"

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
  // Spot check a couple of values
  BOOST_CHECK_CLOSE(real(fft.data_out(0, 0)), 15, 1e-6);
  BOOST_CHECK_CLOSE(imag(fft.data_out(0, 0)), 0, 1e-6);
  BOOST_CHECK_CLOSE(real(fft.data_out(10, 5)), -1.8765187905225584, 1e-6);
  BOOST_CHECK_CLOSE(imag(fft.data_out(10, 5)), 4.3250076491242302, 1e-6);

  // Check that going backwards gives the original data. Note that the
  // FFTW is unnormalized, so going forwards and then backwards gives
  // Nrow * Ncol * original data.
  Fftw2dBackward fftback(256, 256);
  fftback.data_in = fft.data_out;
  fftback.run_fft();
  BOOST_CHECK_MATRIX_CLOSE(fftback.data_out / (256 * 256), data_in_copy);
}

BOOST_AUTO_TEST_CASE(analytic_delta)
{
#ifndef HAVE_FFTW
  return;
#endif
  // A single row transform of a delta function at column c0 is the
  // complex exponential exp(-2 pi i k c0 / N). Only the first N/2+1
  // columns are filled by a real to complex transform.
  const int n = 16, c0 = 3;
  Fftw2dForward fft(1, n);
  fft.data_in = 0;
  fft.data_in(0, c0) = 1.0;
  fft.run_fft();
  for(int k = 0; k <= n / 2; k++) {
    BOOST_CHECK_SMALL(real(fft.data_out(0, k)) - cos(2 * M_PI * k * c0 / n),
                      1e-12);
    BOOST_CHECK_SMALL(imag(fft.data_out(0, k)) + sin(2 * M_PI * k * c0 / n),
                      1e-12);
  }
  // Constant input has all of its energy in the zero frequency.
  Fftw2dForward fft2(8, 8);
  fft2.data_in = 2.0;
  fft2.run_fft();
  BOOST_CHECK_CLOSE(real(fft2.data_out(0, 0)), 2.0 * 64, 1e-10);
  BOOST_CHECK_SMALL(imag(fft2.data_out(0, 0)), 1e-10);
  // The rest of the (Nrow x (Ncol/2+1)) output is zero. FFTW packs
  // these contiguously, so look at the flat storage.
  const std::complex<double>* p = fft2.data_out.data();
  for(int i = 1; i < 8 * (8 / 2 + 1); i++)
    BOOST_CHECK_SMALL(std::abs(p[i]), 1e-10);
}

BOOST_AUTO_TEST_CASE(non_square_round_trip)
{
#ifndef HAVE_FFTW
  return;
#endif
  const int nr = 12, nc = 20;
  Fftw2dForward fft(nr, nc);
  for(int i = 0; i < nr; i++)
    for(int j = 0; j < nc; j++)
      fft.data_in(i, j) = sin(0.7 * i) + cos(0.3 * j + 0.1 * i) + 0.01 * i * j;
  Array<double, 2> orig(fft.data_in.copy());
  fft.run_fft();
  Fftw2dBackward back(nr, nc);
  // Contiguous packed (nr x (nc/2+1)) storage copied as is.
  std::copy(fft.data_out.data(),
            fft.data_out.data() +
                static_cast<std::ptrdiff_t>(nr) * (nc / 2 + 1),
            back.data_in.data());
  back.run_fft();
  Array<double, 2> rt(back.data_out / (nr * nc));
  BOOST_CHECK_MATRIX_CLOSE_TOL(rt, orig, 1e-10);
  // Printing
  std::ostringstream os;
  os << fft << " " << back;
  BOOST_CHECK_EQUAL(os.str(), "Fftw2dForward 12 x 20 Fftw2dBackward 12 x 20");
}

BOOST_AUTO_TEST_SUITE_END()
