#include "geocal_fftw.h"
#include "geocal_exception.h"
#include <new>
#include "geocal_build_config.h"
#ifdef HAVE_FFTW
#include <fftw3.h>
#endif
using namespace GeoCal;
using namespace blitz;

#ifdef HAVE_FFTW
//-----------------------------------------------------------------------
/// An FFTW buffer of Nrow x Ncol T. fftw_malloc returns null when it
/// can't allocate: throw std::bad_alloc then, freeing Other (a buffer
/// already allocated by the same constructor) first.
//-----------------------------------------------------------------------

namespace {
template<class T> T* fftw_buffer(int Nrow, int Ncol, void* Other = nullptr)
{
  void* p = fftw_malloc(sizeof(T) * static_cast<std::size_t>(Nrow) *
                        static_cast<std::size_t>(Ncol));
  if(!p) {
    fftw_free(Other);
    throw std::bad_alloc();
  }
  return static_cast<T*>(p);
}
} // namespace
#endif

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

Fftw2dForward::Fftw2dForward(int Nrow, int Ncol)
{
#ifdef HAVE_FFTW
  range_min_check(Nrow, 1);
  range_min_check(Ncol, 1);
  // We use fftw_malloc because it makes sure we have any alignment
  // needed to get the best FFT performance. A real to complex transform
  // only has Ncol / 2 + 1 columns (the rest follow from Hermitian
  // symmetry), packed one row after another.
  double* din = fftw_buffer<double>(Nrow, Ncol);
  std::complex<double>* dout =
      fftw_buffer<std::complex<double>>(Nrow, Ncol / 2 + 1, din);
  data_in.reference(Array<double, 2>(din, shape(Nrow, Ncol), neverDeleteData));
  data_out.reference(Array<std::complex<double>, 2>(
      dout, shape(Nrow, Ncol / 2 + 1), neverDeleteData));
  // There is a long discussion in the FFTW documentation that says
  // fftw_complex and std::complex<double> are bitwise
  // compatible. They are both implemented as a pair of doubles, one
  // after the other.
  plan = reinterpret_cast<void*>(
      fftw_plan_dft_r2c_2d(Nrow, Ncol, data_in.data(),
                           reinterpret_cast<fftw_complex*>(data_out.data()),
                           FFTW_MEASURE | FFTW_DESTROY_INPUT));
  if(!plan) {
    fftw_free(din);
    fftw_free(dout);
    throw Exception("FFTW couldn't make a plan for Fftw2dForward");
  }
#else
  throw Exception("Need FFTW to use Fftw2dForward");
#endif
}

//-----------------------------------------------------------------------
/// Run the FFT on the data in data_in, with the results going to
/// data_out. Note that data_in may possibly be destroyed.
//-----------------------------------------------------------------------

void Fftw2dForward::run_fft()
{
#ifdef HAVE_FFTW
  fftw_execute(static_cast<fftw_plan>(plan));
#else
  throw Exception("Need FFTW to use Fftw2dForward");
#endif
}

//-----------------------------------------------------------------------
/// Destructor
//-----------------------------------------------------------------------

Fftw2dForward::~Fftw2dForward()
{
#ifdef HAVE_FFTW
  fftw_destroy_plan(static_cast<fftw_plan>(plan));
  fftw_free(data_in.data());
  fftw_free(data_out.data());
#endif
}

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

Fftw2dBackward::Fftw2dBackward(int Nrow, int Ncol)
{
#ifdef HAVE_FFTW
  range_min_check(Nrow, 1);
  range_min_check(Ncol, 1);
  // We use fftw_malloc because it makes sure we have any alignment
  // needed to get the best FFT performance. Complex input is Nrow x
  // (Ncol / 2 + 1), see Fftw2dForward.
  double* dout = fftw_buffer<double>(Nrow, Ncol);
  std::complex<double>* din =
      fftw_buffer<std::complex<double>>(Nrow, Ncol / 2 + 1, dout);
  data_out.reference(
      Array<double, 2>(dout, shape(Nrow, Ncol), neverDeleteData));
  data_in.reference(Array<std::complex<double>, 2>(
      din, shape(Nrow, Ncol / 2 + 1), neverDeleteData));
  // There is a long discussion in the FFTW documentation that says
  // fftw_complex and std::complex<double> are bitwise
  // compatible. They are both implemented as a pair of doubles, one
  // after the other.
  plan = reinterpret_cast<void*>(fftw_plan_dft_c2r_2d(
      Nrow, Ncol, reinterpret_cast<fftw_complex*>(data_in.data()),
      data_out.data(), FFTW_MEASURE | FFTW_DESTROY_INPUT));
  if(!plan) {
    fftw_free(din);
    fftw_free(dout);
    throw Exception("FFTW couldn't make a plan for Fftw2dBackward");
  }
#else
  throw Exception("Need FFTW to use Fftw2dBackward");
#endif
}

//-----------------------------------------------------------------------
/// Run the FFT on the data in data_in, with the results going to
/// data_out. Note that data_in may possibly be destroyed.
//-----------------------------------------------------------------------

void Fftw2dBackward::run_fft()
{
#ifdef HAVE_FFTW
  fftw_execute(static_cast<fftw_plan>(plan));
#else
  throw Exception("Need FFTW to use Fftw2dBackward");
#endif
}

//-----------------------------------------------------------------------
/// Destructor
//-----------------------------------------------------------------------

Fftw2dBackward::~Fftw2dBackward()
{
#ifdef HAVE_FFTW
  fftw_destroy_plan(static_cast<fftw_plan>(plan));
  fftw_free(data_in.data());
  fftw_free(data_out.data());
#endif
}
