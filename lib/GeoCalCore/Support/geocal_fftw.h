#pragma once
#include "printable.h"
#include <blitz/array.h>
#include <boost/utility.hpp>
#include <complex>

namespace GeoCal {

/****************************************************************/ /**
  This is a light wrapper around the FFTW library. This maintains the
  lifetime of plans. This is for a 2D real transform, going forward to
  a complex results.
*******************************************************************/

class Fftw2dForward : public Printable<Fftw2dForward>,
                      public boost::noncopyable {
public:
  Fftw2dForward(int Nrow, int Ncol);
  Fftw2dForward(const Fftw2dForward&) = delete;
  Fftw2dForward& operator=(const Fftw2dForward&) = delete;
  ~Fftw2dForward() override;

  //-----------------------------------------------------------------------
  /// Input data. This array should not be resized, or the underlying
  /// FFTW library may core dump.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> data_in;

  //-----------------------------------------------------------------------
  /// Output data, Nrow x (Ncol / 2 + 1): a real transform only needs
  /// the first Ncol / 2 + 1 columns, the rest are complex conjugates
  /// (column Ncol - j of row i is the conjugate of column j of row
  /// (Nrow - i) % Nrow). This array should not be resized, or the
  /// underlying FFTW library may core dump.
  //-----------------------------------------------------------------------

  blitz::Array<std::complex<double>, 2> data_out;
  void run_fft();

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------
  virtual void print(std::ostream& Os) const
  {
    Os << "Fftw2dForward " << data_in.rows() << " x " << data_in.cols();
  }
private:
  // Use void *, just so we don't depend on having fftw available in
  // header file.
  //fftw_plan plan;
  void* plan;
};

/****************************************************************/ /**
  This is a light wrapper around the FFTW library. This maintains the
  lifetime of plans. This is for a 2D real transform, going backward from
  a complex value to real results.

  Note that the FFTW library calculates an unnormalized
  transform. This means that a forward calculation followed by a
  backward calculation will return a results Nrow * Ncol * original
  data. 
*******************************************************************/

class Fftw2dBackward : public Printable<Fftw2dBackward>,
                       public boost::noncopyable {
public:
  Fftw2dBackward(int Nrow, int Ncol);
  Fftw2dBackward(const Fftw2dBackward&) = delete;
  Fftw2dBackward& operator=(const Fftw2dBackward&) = delete;
  ~Fftw2dBackward() override;

  //-----------------------------------------------------------------------
  /// Input data, Nrow x (Ncol / 2 + 1) (the output of
  /// Fftw2dForward). This array should not be resized, or the
  /// underlying FFTW library may core dump.
  //-----------------------------------------------------------------------

  blitz::Array<std::complex<double>, 2> data_in;

  //-----------------------------------------------------------------------
  /// Output data. This array should not be resize, or the underlying
  /// FFTW library may core dump.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> data_out;
  void run_fft();

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------
  virtual void print(std::ostream& Os) const
  {
    Os << "Fftw2dBackward " << data_out.rows() << " x " << data_out.cols();
  }
private:
  // Use void *, just so we don't depend on having fftw available in
  // header file.
  //fftw_plan plan;
  void* plan;
};
}
