#pragma once
#include "printable.h"
#include <blitz/array.h>
#include <functional>
#include <vector>

namespace GeoCal {
//-----------------------------------------------------------------------
/// The regularized fit of a rational polynomial (an RPC, or an RSM
/// rational polynomial section): decision D5 of the Phase 11 fix plan,
/// see claude_notes/d5_regularized_fit_experiment.md for the
/// experiment, its review and the choices made here.
///
/// The fit is the usual linearized one: v D = N, with D's constant term
/// 1, solved by linear least squares for the numerator and denominator
/// coefficients together, in normalized coordinates (image and ground
/// coordinates scaled to about [-1, 1]). On an image that is close to
/// a polynomial (push brooms, chips, the sections of a multi-section
/// RSM) the data don't constrain the denominator: the fit matrix has
/// many flat directions, the solution picks a near common factor of N
/// and D, and that has a pole inside the image or is far worse between
/// the fit points than at them. The remedy is ridge (Tikhonov)
/// regularization, as in
///
///   Tao, C. V. and Hu, Y., 2001, "A comprehensive study of the
///   rational function model for photogrammetric processing",
///   Photogrammetric Engineering & Remote Sensing 67(12), 1347-1357.
///
/// Tao and Hu regularize all the coefficients ((A^T A + h^2 I)^-1).
/// Here only the denominator coefficients are regularized, which is a
/// deliberate departure: regularizing the numerator too costs the
/// exactly rational cases (a frame camera) accuracy and gains nothing,
/// since the minimum norm solution already keeps the numerator
/// coefficients of order 1 (item 9 of the note). We minimize
///
///   mean((A c - v)^2) + lambda^2 |c_den|^2
///
/// by appending one row per denominator coefficient, sqrt(n) lambda in
/// its column and 0 on the right hand side (n the number of fit
/// points; without the sqrt(n) lambda would depend on the number of
/// points), to the fit matrix before linear_least_squares, whose
/// column scaling then covers them.
///
/// The regularization starts at lambda_0 = tau / s, with s the image
/// half size in pixels of the coordinate being fitted (the line or
/// sample scale) and tau = 0.01 pixel: a direction of the column scaled
/// fit matrix is flat (its singular value times s is below tau) when
/// its singular value is below lambda_0, and a ridge of lambda damps
/// just the directions whose singular value is below lambda. If the fit
/// has a pole (the existing denominator check), lambda is multiplied by
/// 10 until it doesn't, up to lambda = 10 (where the denominator is 1
/// to within 1e-2, so the fit is a polynomial and has no pole). The
/// search goes on for 3 decades past the first pole free lambda, and
/// keeps the pole free lambda with the smallest maximum error at
/// validation points that are not fit points.
//-----------------------------------------------------------------------

namespace RationalFit {
/// Pixel tolerance tau of the regularized fit.
constexpr double tolerance_pixel = 0.01;
/// Largest lambda tried.
constexpr double max_lambda = 10.0;
/// Number of decades of lambda tried past the first pole free one.
constexpr int number_decade_past_pole_free = 3;

//-----------------------------------------------------------------------
/// The starting lambda, tau / s, for an image coordinate with the
/// given scale (half size) in pixels.
//-----------------------------------------------------------------------

inline double lambda_start(double Image_scale,
                           double Tolerance_pixel = tolerance_pixel)
{
  return (Image_scale > 0 ? Tolerance_pixel / Image_scale : Tolerance_pixel);
}

blitz::Array<double, 1> ridge_least_squares(const blitz::Array<double, 2>& Jac,
                                            const blitz::Array<double, 1>& Lhs,
                                            int Number_denominator,
                                            double Lambda);

//-----------------------------------------------------------------------
/// The result of a regularized fit: the coefficients (as
/// ridge_least_squares gives them), the lambda chosen, whether the fit
/// is pole free, and the errors (fitted minus true, in pixels) at the
/// validation points.
//-----------------------------------------------------------------------

struct Result {
  Result() = default;
  Result(const Result& R) = default;
  Result(Result&& R) noexcept = default;
  ~Result() = default;
  Result& operator=(Result&& R) noexcept
  {
    return *this = static_cast<const Result&>(R);
  }
  // blitz::Array's assignment copies the elements (and needs the same
  // size); a Result takes the arrays of the one assigned
  Result& operator=(const Result& R)
  {
    coefficient.reference(R.coefficient);
    lambda = R.lambda;
    pole_free = R.pole_free;
    error.reference(R.error);
    return *this;
  }
  blitz::Array<double, 1> coefficient;
  double lambda = 0;
  bool pole_free = false;
  /// The validation errors in pixels (fitted minus true). Empty if
  /// there were no validation points.
  blitz::Array<double, 1> error;
  double max_abs_error() const;
  double rms_error() const;
  double mean_error() const;
};

/// Return true if the fit with these coefficients has a pole.
using PoleCheck = std::function<bool(const blitz::Array<double, 1>&)>;
/// Errors in pixels at the validation points for the coefficients.
using ValidationError =
    std::function<blitz::Array<double, 1>(const blitz::Array<double, 1>&)>;
/// Errors in pixels at the given rows of the fit data for the
/// coefficients.
using RowError = std::function<blitz::Array<double, 1>(
    const blitz::Array<double, 1>&, const std::vector<int>&)>;

Result fit(const blitz::Array<double, 2>& Jac,
           const blitz::Array<double, 1>& Lhs, int Number_denominator,
           double Lambda_start, const PoleCheck& Has_pole,
           const ValidationError& Validation_error);
Result fit_hold_out(const blitz::Array<double, 2>& Jac,
                    const blitz::Array<double, 1>& Lhs, int Number_denominator,
                    double Lambda_start, const PoleCheck& Has_pole,
                    const RowError& Row_error);
} // namespace RationalFit

/****************************************************************/ /**
  The conditioning of a rational polynomial fit (decision D5, see
  rational_fit.h and claude_notes/d5_regularized_fit_experiment.md):
  the singular values of the fit matrix with its columns scaled to an
  RMS of 1, divided by the square root of the number of points and
  multiplied by the image scale (half size) in pixels. Each is then the
  RMS change in pixels of the fitted image coordinate for a unit RMS
  move of the scaled coefficients along that singular direction. A
  direction is flat when that is below the tolerance (0.01 pixel):
  many solutions then fit the data equally well, which for the
  denominator is what makes a pole.

  This is a diagnostic: nothing raises because of it. With a lambda
  (the ridge regularization of the fit) the ridge rows are included,
  so with lambda_0 no denominator direction is flat; flat directions
  that are left are in the numerator (e.g., an over-ordered numerator
  for a small section), which don't make poles.
*******************************************************************/

class FitConditioning : public Printable<FitConditioning> {
public:
  FitConditioning(const blitz::Array<double, 2>& Jac, int Number_denominator,
                  double Image_scale, double Lambda = 0,
                  double Tolerance_pixel = RationalFit::tolerance_pixel);

  //-----------------------------------------------------------------------
  /// The singular values in pixels, largest first.
  //-----------------------------------------------------------------------

  const blitz::Array<double, 1>& singular_value_pixel() const { return sv_; }

  //-----------------------------------------------------------------------
  /// Number of directions flatter than the tolerance.
  //-----------------------------------------------------------------------

  int number_flat() const { return nflat_; }

  //-----------------------------------------------------------------------
  /// Number of flat directions that involve the denominator
  /// coefficients (more than 1% of their squared norm, in the scaled
  /// coefficients, is in the denominator's). A near common factor of N
  /// and D is such a direction; a flat direction of the numerator
  /// alone (an over-ordered numerator) isn't.
  //-----------------------------------------------------------------------

  int number_flat_denominator() const { return nflat_den_; }

  //-----------------------------------------------------------------------
  /// The smallest singular value in pixels.
  //-----------------------------------------------------------------------

  double smallest_pixel() const
  {
    return (sv_.rows() > 0 ? sv_(sv_.rows() - 1) : 0.0);
  }

  //-----------------------------------------------------------------------
  /// The ratio of the largest to the smallest singular value.
  //-----------------------------------------------------------------------

  double condition_number() const;

  //-----------------------------------------------------------------------
  /// The tolerance in pixels.
  //-----------------------------------------------------------------------

  double tolerance_pixel() const { return tol_; }

  //-----------------------------------------------------------------------
  /// The lambda of the ridge rows included (0 for none).
  //-----------------------------------------------------------------------

  double ridge_lambda() const { return lambda_; }

  void print(std::ostream& Os) const;
private:
  blitz::Array<double, 1> sv_;
  int nflat_ = 0, nflat_den_ = 0;
  double tol_, lambda_;
};
} // namespace GeoCal
