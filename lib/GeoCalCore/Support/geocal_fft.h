#pragma once
#include "printable.h"
#include <blitz/array.h>
#include <complex>

namespace GeoCal {

/****************************************************************/ /**
  A 2D FFT of real data, going forward to complex results. Fill in
  data_in, call run_fft(), and read data_out.

  The transform is unnormalized (as FFTW's, which this used to call):
  a forward transform followed by Fft2dBackward gives Nrow * Ncol times
  the original data.

  Thread safety: run_fft() changes data_out, so use one object per
  thread. Different objects can run in several threads at once.
*******************************************************************/

class Fft2dForward : public Printable<Fft2dForward> {
public:
  Fft2dForward(int Nrow, int Ncol);
  Fft2dForward(const Fft2dForward&) = delete;
  Fft2dForward& operator=(const Fft2dForward&) = delete;
  ~Fft2dForward() override = default;

  //-----------------------------------------------------------------------
  /// Input data, Nrow x Ncol. Assign to it (or to its elements); don't
  /// resize it.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> data_in;

  //-----------------------------------------------------------------------
  /// Output data, Nrow x (Ncol / 2 + 1): a real transform only needs
  /// the first Ncol / 2 + 1 columns, the rest are complex conjugates
  /// (column Ncol - j of row i is the conjugate of column j of row
  /// (Nrow - i) % Nrow). Don't resize it.
  //-----------------------------------------------------------------------

  blitz::Array<std::complex<double>, 2> data_out;
  void run_fft();

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------
  virtual void print(std::ostream& Os) const
  {
    Os << "Fft2dForward " << data_in.rows() << " x " << data_in.cols();
  }
};

/****************************************************************/ /**
  A 2D FFT going backward from complex values to real results, the
  inverse of Fft2dForward.

  The transform is unnormalized: a forward calculation followed by a
  backward calculation gives Nrow * Ncol times the original data.

  Thread safety: run_fft() changes data_out, so use one object per
  thread. Different objects can run in several threads at once.
*******************************************************************/

class Fft2dBackward : public Printable<Fft2dBackward> {
public:
  Fft2dBackward(int Nrow, int Ncol);
  Fft2dBackward(const Fft2dBackward&) = delete;
  Fft2dBackward& operator=(const Fft2dBackward&) = delete;
  ~Fft2dBackward() override = default;

  //-----------------------------------------------------------------------
  /// Input data, Nrow x (Ncol / 2 + 1) (the output of
  /// Fft2dForward). Don't resize it.
  //-----------------------------------------------------------------------

  blitz::Array<std::complex<double>, 2> data_in;

  //-----------------------------------------------------------------------
  /// Output data, Nrow x Ncol. Don't resize it.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> data_out;
  void run_fft();

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------
  virtual void print(std::ostream& Os) const
  {
    Os << "Fft2dBackward " << data_out.rows() << " x " << data_out.cols();
  }
};
}
