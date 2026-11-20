#include "geocal_fft.h"
#include "geocal_exception.h"
#include "geocal_pocketfft.h"
using namespace GeoCal;
using namespace blitz;

namespace {
//-----------------------------------------------------------------------
/// pocketfft's shape of a 2D array.
//-----------------------------------------------------------------------

template<class T> pocketfft::shape_t fft_shape(const Array<T, 2>& A)
{
  return {static_cast<std::size_t>(A.rows()),
          static_cast<std::size_t>(A.cols())};
}

//-----------------------------------------------------------------------
/// pocketfft's strides (in bytes) of a 2D array.
//-----------------------------------------------------------------------

template<class T> pocketfft::stride_t fft_stride(const Array<T, 2>& A)
{
  return {static_cast<std::ptrdiff_t>(sizeof(T)) * A.stride(0),
          static_cast<std::ptrdiff_t>(sizeof(T)) * A.stride(1)};
}

//-----------------------------------------------------------------------
/// Check that a C++ caller didn't resize the real data (Nrow x Ncol)
/// or the complex data (Nrow x (Ncol / 2 + 1)).
//-----------------------------------------------------------------------

void fft_shape_check(const Array<double, 2>& R,
                     const Array<std::complex<double>, 2>& C)
{
  if(C.rows() != R.rows() || C.cols() != R.cols() / 2 + 1) {
    Exception e;
    e << "FFT arrays have the wrong shape: real " << R.rows() << " x "
      << R.cols() << ", complex " << C.rows() << " x " << C.cols();
    throw e;
  }
}
} // namespace

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

Fft2dForward::Fft2dForward(int Nrow, int Ncol)
{
  range_min_check(Nrow, 1);
  range_min_check(Ncol, 1);
  data_in.resize(Nrow, Ncol);
  data_out.resize(Nrow, Ncol / 2 + 1);
}

//-----------------------------------------------------------------------
/// Run the FFT on the data in data_in, with the results going to
/// data_out. data_in is unchanged.
//-----------------------------------------------------------------------

void Fft2dForward::run_fft()
{
  fft_shape_check(data_in, data_out);
  pocketfft::r2c(fft_shape(data_in), fft_stride(data_in), fft_stride(data_out),
                 {0, 1}, pocketfft::FORWARD, data_in.data(), data_out.data(),
                 1.0);
}

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

Fft2dBackward::Fft2dBackward(int Nrow, int Ncol)
{
  range_min_check(Nrow, 1);
  range_min_check(Ncol, 1);
  data_in.resize(Nrow, Ncol / 2 + 1);
  data_out.resize(Nrow, Ncol);
}

//-----------------------------------------------------------------------
/// Run the FFT on the data in data_in, with the results going to
/// data_out. data_in is unchanged.
//-----------------------------------------------------------------------

void Fft2dBackward::run_fft()
{
  fft_shape_check(data_out, data_in);
  pocketfft::c2r(fft_shape(data_out), fft_stride(data_in), fft_stride(data_out),
                 {0, 1}, pocketfft::BACKWARD, data_in.data(), data_out.data(),
                 1.0);
}
