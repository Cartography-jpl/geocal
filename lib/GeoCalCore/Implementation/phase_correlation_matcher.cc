#include "phase_correlation_matcher.h"
#include <vector>
#include "geocal_serialize_support.h"
#include "geocal_build_config.h"
#include <blitz/array.h>
#ifdef HAVE_FFTW
#include <fftw3.h>
#include <array>
#endif
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void PhaseCorrelationMatcher::save(
    Archive& ar, [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(ImageMatcher);
  GEOCAL_BASE(PhaseCorrelationMatcher, ImageMatcher);
  ar& GEOCAL_NVP(fftsize) & GEOCAL_NVP(search) & GEOCAL_NVP(nohpf) &
      GEOCAL_NVP(subpix);
}

template<class Archive>
void PhaseCorrelationMatcher::load(Archive& ar,
                                   [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(ImageMatcher);
  GEOCAL_BASE(PhaseCorrelationMatcher, ImageMatcher);
  ar& GEOCAL_NVP(fftsize) & GEOCAL_NVP(search) & GEOCAL_NVP(nohpf) &
      GEOCAL_NVP(subpix);
#ifdef HAVE_FFTW
  // Default constructor stet this up, presumably the wrong size. Free
  // and then recreate
  fftw_free(afftin);
  fftw_free(afftout);
  fftw_free(bfftin);
  fftw_free(bfftout);
  afftin = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  afftout = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  bfftin = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  bfftout = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
#endif
}

GEOCAL_SPLIT_IMPLEMENT(PhaseCorrelationMatcher);
#endif

//-----------------------------------------------------------------------
/// Constructor.
/// \param Template_size Size of the area that we do use in the first
///        image. This was called FFTSIZE in Al Zobrist's picmtch4
///        program. Note that this must be even.
/// \param Search_size Size to search in the second image. This should
///        be > Template_size, and even.
//-----------------------------------------------------------------------

PhaseCorrelationMatcher::PhaseCorrelationMatcher(int Template_size,
                                                 int Search_size)
  : fftsize(Template_size), search(Search_size)
{
  range_min_check(Template_size, 0);
  range_min_check(Search_size, Template_size);
  if(Template_size % 2 != 0 || Search_size % 2 != 0)
    throw Exception("Template and search size need to be even");
#ifdef HAVE_FFTW
  afftin = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  afftout = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  bfftin = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
  bfftout = static_cast<std::complex<double>*>(fftw_malloc(
      sizeof(std::complex<double>) * static_cast<std::size_t>(search) *
      static_cast<std::size_t>(search)));
#else
  throw Exception("Require FFTW library to use PhaseCorrelationMatcher");
#endif
}

PhaseCorrelationMatcher::~PhaseCorrelationMatcher()
{
#ifdef HAVE_FFTW
  fftw_free(afftin);
  fftw_free(afftout);
  fftw_free(bfftin);
  fftw_free(bfftout);
#endif
}

// See base class for description

void PhaseCorrelationMatcher::match_mask(
    const RasterImage& Ref, const ImageMask& Ref_mask, const RasterImage& New,
    const ImageMask& New_mask, const ImageCoordinate& Ref_loc,
    const ImageCoordinate& New_guess, ImageCoordinate& New_res,
    double& Line_sigma, double& Sample_sigma, bool& Success,
    int* Diagnostic_code) const
{
  FailedMatchGuard guard(New_res, Line_sigma, Sample_sigma, Success);
  Success = false; // We'll change this once we succeed.
  int ref_line = static_cast<int>(Ref_loc.line) - template_size() / 2;
  int ref_sample = static_cast<int>(Ref_loc.sample) - template_size() / 2;
  int new_line = static_cast<int>(New_guess.line) - search_size() / 2;
  int new_sample = static_cast<int>(New_guess.sample) - search_size() / 2;

  //-----------------------------------------------------------------------
  /// Check if we have enough data in the images, if not we indicate
  /// that we are too close to the edge and fail.
  ///
  /// TODO Al's code allows some amount of the image to be over the edge
  ///      We may want to look into that, but for now just fail.
  //-----------------------------------------------------------------------

  if(ref_line < 0 || ref_line + template_size() > Ref.number_line() ||
     ref_sample < 0 || ref_sample + template_size() > Ref.number_sample() ||
     new_line < 0 || new_line + search_size() > New.number_line() ||
     new_sample < 0 || new_sample + search_size() > New.number_sample()) {
    if(Diagnostic_code)
      *Diagnostic_code = TOO_CLOSE_TO_IMAGE_EDGE;
    return;
  }

  //-----------------------------------------------------------------------
  // Check if any of the date we want to use is masked.
  //-----------------------------------------------------------------------

  if(Ref_mask.area_any_masked(ref_line, ref_sample, template_size(),
                              template_size()) ||
     New_mask.area_any_masked(new_line, new_sample, search_size(),
                              search_size())) {
    if(Diagnostic_code)
      *Diagnostic_code = IMAGE_MASKED;
    return;
  }
  Array<double, 2> chip1 =
      Ref.read_double(ref_line, ref_sample, template_size(), template_size());
  Array<double, 2> asrch =
      New.read_double(new_line, new_sample, search_size(), search_size());
  double vloff = 0, vsoff = 0;
  Matrix<double, 3> corr{};
  rfit(&vloff, &vsoff, corr, chip1, asrch);
  int referr = 0;
  if(subpix)
    refine(corr, &vloff, &vsoff, &referr);
  // Add threshold test here
  if(!referr) {
    New_res.line = new_line + search_size() / 2 + vloff;
    New_res.sample = new_sample + search_size() / 2 + vsoff;
    Success = true;
    if(Diagnostic_code)
      *Diagnostic_code = NO_FAIL;
    if(subpix) {
      Line_sigma = 0.1;
      Sample_sigma = 0.1;
    } else {
      Line_sigma = 0.5;
      Sample_sigma = 0.5;
    }
  } else {
    if(Diagnostic_code)
      *Diagnostic_code = REFINE_FAILED;
  }
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void PhaseCorrelationMatcher::print(std::ostream& Os) const
{
  Os << "Phase correlation matcher:\n"
     << "  Template size: " << template_size() << "\n"
     << "  Search size:   " << search_size() << "\n";
}

//-----------------------------------------------------------------------
/// rfit
///
/// uses fft to compute correlation function on two images stored in
/// chip1 and asrch.  Chip1 is a fixed fftsize x fftsize array and
/// asrch is a possibly larger array for correlation matching.  the
/// method is fftinverse(fft(a) * conj(fft(b))
///
/// \param vloff: output, double *vloff;
///	the line offset of the peak match relative to the
///	center of chip1 (16.0,16.0)
/// \param vsoff: output, double *vsoff;
///	the sample offset of the peak match relative to the
///	center of chip1 (16.0,16.0)
/// \param corr: output, 3x3 matrix
///	the 3 x 3 part of the correlation centered at the
///	peak, for use in subpixel refinement
/// \param chip1: input
///     The first chip
/// \param asrch: input
//-----------------------------------------------------------------------

void PhaseCorrelationMatcher::rfit(double* vloff, double* vsoff,
                                   Matrix<double, 3>& corr,
                                   const blitz::Array<double, 2>& chip1,
                                   const blitz::Array<double, 2>& asrch) const
{
#ifdef HAVE_FFTW
  int srchdim = asrch.rows();
  int quadmark = srchdim / 2;
  int mincor = fftsize / 6 - 1;
  int maxcor = srchdim - mincor;

  double avg = sum(chip1) / (fftsize * fftsize);

  for(int i = 0; i < srchdim; i++)
    for(int j = 0; j < srchdim; j++) {
      bfftin[j * srchdim + i] = std::complex<double>(asrch(j, i), 0);
      afftin[j * srchdim + i] = std::complex<double>(avg, 0);
    }
  int koff = (srchdim - fftsize) / 2;
  for(int i = 0; i < fftsize; i++)
    for(int j = 0; j < fftsize; j++)
      afftin[(j + koff) * srchdim + i + koff].real(chip1(j, i));

  fftw_plan p = fftw_plan_dft_2d(
      srchdim, srchdim, reinterpret_cast<fftw_complex*>(afftin),
      reinterpret_cast<fftw_complex*>(afftout), FFTW_FORWARD, FFTW_ESTIMATE);
  fftw_execute(p);
  fftw_destroy_plan(p);

  p = fftw_plan_dft_2d(
      srchdim, srchdim, reinterpret_cast<fftw_complex*>(bfftin),
      reinterpret_cast<fftw_complex*>(bfftout), FFTW_FORWARD, FFTW_ESTIMATE);
  fftw_execute(p);
  fftw_destroy_plan(p);

  afftout[0] = std::complex<double>(0, 0);
  if(!nohpf)
    for(int i = 1; i < srchdim; i++) {
      afftout[i] = std::complex<double>(0, 0);
      afftout[static_cast<std::ptrdiff_t>(i) * srchdim] =
          std::complex<double>(0, 0);
    }

  for(int i = 0; i < srchdim; i++)
    for(int j = 0; j < srchdim; j++) {
      double bij =
          afftout[j * srchdim + i].real() * bfftout[j * srchdim + i].real() +
          afftout[j * srchdim + i].imag() * bfftout[j * srchdim + i].imag();
      double bij1 =
          afftout[j * srchdim + i].real() * bfftout[j * srchdim + i].imag() -
          afftout[j * srchdim + i].imag() * bfftout[j * srchdim + i].real();
      double v = sqrt(bij * bij + bij1 * bij1);
      if(v < 1.e-6)
        v = 1.e-6;
      bfftin[j * srchdim + i] = std::complex<double>(bij / v, bij1 / v);
    }
  p = fftw_plan_dft_2d(
      srchdim, srchdim, reinterpret_cast<fftw_complex*>(bfftin),
      reinterpret_cast<fftw_complex*>(bfftout), FFTW_BACKWARD, FFTW_ESTIMATE);
  fftw_execute(p);
  fftw_destroy_plan(p);

  /* quadrant swap */

  for(int i = 0; i < quadmark; i++)
    for(int j = 0; j < quadmark; j++) {
      double t = bfftout[i * srchdim + j].real();
      bfftout[i * srchdim + j].real(
          bfftout[(i + quadmark) * srchdim + j + quadmark].real());
      bfftout[(i + quadmark) * srchdim + j + quadmark].real(t);
      t = bfftout[(i + quadmark) * srchdim + j].real();
      bfftout[(i + quadmark) * srchdim + j].real(
          bfftout[i * srchdim + j + quadmark].real());
      bfftout[i * srchdim + j + quadmark].real(t);
    }

  double tvmax = -1.e20;
  int ixmax = mincor;
  int jxmax = mincor;
  for(int i = mincor; i < maxcor; i++)
    for(int j = mincor; j < maxcor; j++) {
      double rv = bfftout[j * srchdim + i].real();
      if(rv > tvmax) {
        tvmax = rv;
        ixmax = i;
        jxmax = j;
      }
    }
  if(tvmax < 0.0)
    tvmax = 0.0;

  /* normalized for varying footprints by three lines below */

  double ttemp = log10(static_cast<double>(srchdim)) / log10(2.0);
  ttemp = ttemp * ttemp;
  vmax = tvmax * 10.0 / (srchdim * ttemp * ttemp);
  *vloff = jxmax - quadmark;
  *vsoff = ixmax - quadmark;
  for(int i = 0; i < 3; i++)
    for(int j = 0; j < 3; j++)
      corr[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] =
          bfftout[(jxmax + j - 1) * srchdim + ixmax + i - 1].real();
#else
  throw Exception("Need FFTW library to use PhaseCorrelationMatcher");
#endif
}

//-----------------------------------------------------------------------
/// refine
///
/// refines the match produced by routine rfit
///
/// uses the 3 x 3 center of the fft correlation matrix and fits
/// a general quadratic (least squares), then sets the partial
/// derivatives in x and y to zero to find the max.  The max
/// must be within 0.7 pixels of the center to qualify (otherwise
/// the center itself is returned).
///
/// \param corr: input, 3x3 matrix
///	center of the correlation matrix as
///	returned by rfit
/// \param vloff: input,output, double *vloff;
///	the match produced by routine rfit at
///	the exact center of the 3 x 3, output
///	is the refined value
/// \param vsoff: input,output, double *vsoff;
///	the match produced by routine rfit at
///	the exact center of the 3 x 3, output
///	is the refined value
/// \param ireferr: input,output, int *ireferr;
///	error return, 0 if OK, 1 if error
//-----------------------------------------------------------------------

void PhaseCorrelationMatcher::refine(const Matrix<double, 3>& corr,
                                     double* vloff, double* vsoff,
                                     int* ireferr) const
{
  // 9 equations, 6 unknowns
  std::array<double, std::size_t{9} * 6> a{};
  std::array<double, 9> b{};
  std::array<double, 6> s{};
  const double eps = 1e-7;

  *ireferr = 0;
  for(std::size_t i = 0; i < 3; i++) {
    double ivar = static_cast<double>(i) - 1.0;
    for(std::size_t j = 0; j < 3; j++) {
      double jvar = static_cast<double>(j) - 1.0;
      std::size_t iq = i * 3 + j;
      a[iq] = jvar * jvar;
      a[iq + 9] = jvar * ivar;
      a[iq + 18] = ivar * ivar;
      a[iq + 27] = jvar;
      a[iq + 36] = ivar;
      a[iq + 45] = 1.;
      b[iq] = corr[i][j];
    }
  }
  int ierror;
  lsqfit(a.data(), b.data(), 9, 6, s.data(), eps, &ierror);
  if(ierror != 0 || s[0] == 0 || (4.0 * s[2] * s[0] == s[1] * s[1])) {
    printf("sing rfit");
    *ireferr = 1;
    return;
  }
  double imx =
      (s[1] * s[3] - 2.0 * s[4] * s[0]) / (4.0 * s[2] * s[0] - s[1] * s[1]);
  double jmx = -(s[1] * imx + s[3]) / (2.0 * s[0]);
  if(imx * imx + jmx * jmx >= 2.0) {
    *ireferr = 1;
    return;
  }
  *vloff = *vloff + imx;
  *vsoff = *vsoff + jmx;
}

//-----------------------------------------------------------------------
/// lsqfit
///
/// lsqfit solves for the minimum least squares fit (for ax=r, the minimum
/// over all x of L2 norm of r-ax)
///
/// The matrix a is stored by column order
/// \param a: input and output, double *a;
///	m by n coefficient matrix, destroyed.
/// \param  r: input and output, double *r;
///	input right hand m-vector.
/// \param  m: input, int m;
///	number of linear equations.
/// \param  n: input, int n;
///	number of independent coords; dimension of x.
/// \param x: output, double *x;
///	solution vector.
/// \param eps: input double eps;
///	gaussian pivot tolerance (usually set to 1.e-14)
/// \param ierror: output int *ierror;
///	result 0=OK; K=singular at kth column
///	-1=zero matrix a; -2=m<n
//-----------------------------------------------------------------------

void PhaseCorrelationMatcher::lsqfit(double* a, double* r, int m, int n,
                                     double* x, double eps, int* ierror) const
{
  int i, j, k, il, iu, kpiv = 0, id, jl, ii, kl;
  double piv, h, sig, tol, beta, alzmax;

  // Vectors, so every return path frees them (alznorm used to leak)
  std::vector<double> buf_v(static_cast<size_t>(2) *
                            static_cast<std::size_t>(n)),
      alznorm_v(static_cast<std::size_t>(n));
  std::vector<int> ipiv_v(static_cast<std::size_t>(n));
  double* buf = buf_v.data();
  double* alznorm = alznorm_v.data();
  int* ipiv = ipiv_v.data();

  /* normalize the columns, then fix solution at end */

  for(i = 0; i < n; i++) {
    alzmax = fabs(a[static_cast<std::ptrdiff_t>(i) * m]);
    for(j = 1; j < m; j++)
      if(fabs(a[i * m + j]) > alzmax)
        alzmax = fabs(a[i * m + j]);
    if(alzmax > 0.0)
      for(j = 0; j < m; j++)
        a[i * m + j] /= alzmax;
    alznorm[i] = alzmax;
  }

  /* end of normalize the columns */

  if(m < n) {
    *ierror = -2;
    goto done;
  }
  piv = 0.;
  iu = 0;
  for(k = 1; k <= n; k++) {
    ipiv[k - 1] = k;
    h = 0.;
    il = iu + 1;
    iu = iu + m;
    for(i = il; i <= iu; i++)
      h = h + a[i - 1] * a[i - 1];
    buf[k - 1] = h;
    if(h <= piv)
      continue;
    piv = h;
    kpiv = k;
  }
  if(piv <= 0.) {
    *ierror = -1;
    goto done;
  }
  sig = sqrt(piv);
  tol = sig * fabs(eps);

  il = -m;
  for(k = 1; k <= n; k++) {
    il = il + m + 1;
    iu = il + m - k;
    i = kpiv - k;
    if(i > 0) {
      h = buf[k - 1];
      buf[k - 1] = buf[kpiv - 1];
      buf[kpiv - 1] = h;
      id = i * m;
      for(i = il; i <= iu; i++) {
        j = i + id;
        h = a[i - 1];
        a[i - 1] = a[j - 1];
        a[j - 1] = h;
      }
    }
    if(k > 1) {
      sig = 0.;
      for(i = il; i <= iu; i++)
        sig = sig + a[i - 1] * a[i - 1];
      sig = sqrt(sig);
      if(sig < tol) {
        *ierror = k - 1;
        goto done;
      }
    }
    h = a[il - 1];
    if(h < 0.)
      sig = -sig;
    ipiv[kpiv - 1] = ipiv[k - 1];
    ipiv[k - 1] = kpiv;
    beta = h + sig;
    a[il - 1] = beta;
    beta = 1. / (sig * beta);
    j = n + k;
    buf[j - 1] = -sig;
    if(k < n) {
      piv = 0.;
      id = 0;
      jl = k + 1;
      kpiv = jl;
      for(j = jl; j <= n; j++) {
        id = id + m;
        h = 0.;
        for(i = il; i <= iu; i++) {
          ii = i + id;
          h = h + a[i - 1] * a[ii - 1];
        }
        h = beta * h;
        for(i = il; i <= iu; i++) {
          ii = i + id;
          a[ii - 1] = a[ii - 1] - a[i - 1] * h;
        }
        ii = il + id;
        h = buf[j - 1] - a[ii - 1] * a[ii - 1];
        buf[j - 1] = h;
        if(h <= piv)
          continue;
        piv = h;
        kpiv = j;
      }
    }
    h = 0.;
    ii = il;
    for(i = k; i <= m; i++) {
      h = h + a[ii - 1] * r[i - 1];
      ii = ii + 1;
    }
    h = beta * h;
    ii = il;
    for(i = k; i <= m; i++) {
      r[i - 1] = r[i - 1] - a[ii - 1] * h;
      ii = ii + 1;
    }
  }

  *ierror = 0;
  piv = 1. / buf[2 * n - 1];
  x[n - 1] = piv * r[n - 1];
  if(n > 1) {
    jl = (n - 1) * m + n;
    for(j = 2; j <= n; j++) {
      jl = jl - m - 1;
      k = n + n + 1 - j;
      piv = 1. / buf[k - 1];
      kl = k - n;
      id = ipiv[kl - 1] - kl;
      il = 2 - j;
      h = r[kl - 1];
      il = il + n;
      iu = il + j - 2;
      ii = jl;
      for(i = il; i <= iu; i++) {
        ii = ii + m;
        h = h - a[ii - 1] * x[i - 1];
      }
      i = il - 1;
      ii = i + id;
      x[i - 1] = x[ii - 1];
      x[ii - 1] = piv * h;
    }
  }

done:
  for(i = 0; i < n; i++)
    if(x[i] != 0.0) {
      for(j = 0; j < n; j++)
        x[j] /= alznorm[j];
      return;
    }
  *ierror = -1;
}

//-----------------------------------------------------------------------
/// getzvl
///
/// gets a z value from a matrix by averaging over a window
/// and uses bilinear interpolation for fractional pixel
/// location
///
/// \param a: input, double *a;
///	two dimensional square array stored as
///	one dimensional (as in fortran)
/// \param n: input, int n;
///	array a is n x n
/// \param coord: input, double coord[2];
///	the pixel location to obtain z value
/// \param nw: input, int nw;
///	the window size to average over (must be odd)
/// \param nr: input, int nr;
///	the allowable number of zero values in the
///	window; if exceeded -9999.0 is returned
//-----------------------------------------------------------------------

double PhaseCorrelationMatcher::getzvl(const std::vector<double>& a, int n,
                                       const ImageCoordinate& coord, int nw,
                                       int nr) const
{
  // Not sure if coord is ImageCoordinate or VicarImageCoordinate
  int iline = static_cast<int>(coord.line - .5);
  int isamp = static_cast<int>(coord.sample - .5);
  int ill = iline - nw / 2;
  int jsl = isamp - nw / 2;
  double flu = coord.line - iline - .5;
  double fsu = coord.sample - isamp - .5;
  double fll = 1.0 - flu;
  double fsl = 1.0 - fsu;
  int ilu = ill + nw;
  int jsu = jsl + nw;
  if(ill < 0 || ilu > n)
    return 0.;
  if(jsl < 0 || jsu > n)
    return 0.;

  int ire = 0;
  double sum = 0.;
  for(int i = ill; i < ilu; i++)
    for(int j = jsl; j < jsu; j++) {
      double val = a[static_cast<std::size_t>(i) * static_cast<std::size_t>(n) +
                     static_cast<std::size_t>(j)];
      if(val < 0.5)
        ire++;
      if(i == ill)
        val *= fll;
      if(i == (ilu - 1))
        val *= flu;
      if(j == jsl)
        val *= fsl;
      if(j == (jsu - 1))
        val *= fsu;
      sum += val;
    }
  if(ire <= nr)
    return (sum / ((nw - 1) * (nw - 1)));
  else
    return (-9999.0);
}

double PhaseCorrelationMatcher::getzvl(const blitz::Array<double, 2>& a,
                                       const ImageCoordinate& coord, int nw,
                                       int nr) const
{
  // Not sure if coord is ImageCoordinate or VicarImageCoordinate
  int iline = static_cast<int>(coord.line - .5);
  int isamp = static_cast<int>(coord.sample - .5);
  int ill = iline - nw / 2;
  int jsl = isamp - nw / 2;
  double flu = coord.line - iline - .5;
  double fsu = coord.sample - isamp - .5;
  double fll = 1.0 - flu;
  double fsl = 1.0 - fsu;
  int ilu = ill + nw;
  int jsu = jsl + nw;
  if(ill < 0 || ilu >= a.rows())
    return 0.;
  if(jsl < 0 || jsu >= a.cols())
    return 0.;

  int ire = 0;
  double sum = 0.;
  for(int i = ill; i < ilu; i++)
    for(int j = jsl; j < jsu; j++) {
      double val = a(i, j);
      if(val < 0.5)
        ire++;
      if(i == ill)
        val *= fll;
      if(i == (ilu - 1))
        val *= flu;
      if(j == jsl)
        val *= fsl;
      if(j == (jsu - 1))
        val *= fsu;
      sum += val;
    }
  if(ire <= nr)
    return (sum / ((nw - 1) * (nw - 1)));
  else
    return (-9999.0);
}
