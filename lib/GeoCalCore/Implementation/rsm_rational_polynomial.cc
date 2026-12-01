#include "rsm_rational_polynomial.h"
#include <string_view>
#include "image_ground_connection.h"
#include "coordinate_converter.h"
#include "geocal_rpc.h"
#include "geocal_linear_algebra.h"
#include "geocal_serialize_support.h"
#include "tre_support.h"
#include "denominator_check.h"
#include "rational_fit.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmRationalPolynomial::serialize(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RsmBase) & GEOCAL_NVP_(line_offset) &
      GEOCAL_NVP_(line_scale) & GEOCAL_NVP_(sample_offset) &
      GEOCAL_NVP_(sample_scale) & GEOCAL_NVP_(x_offset) & GEOCAL_NVP_(x_scale) &
      GEOCAL_NVP_(y_offset) & GEOCAL_NVP_(y_scale) & GEOCAL_NVP_(z_offset) &
      GEOCAL_NVP_(z_scale) & GEOCAL_NVP_(line_num) & GEOCAL_NVP_(line_den) &
      GEOCAL_NVP_(sample_num) & GEOCAL_NVP_(sample_den) &
      GEOCAL_NVP_(nline_fit) & GEOCAL_NVP_(nsample_fit) &
      GEOCAL_NVP_(nheight_fit) & GEOCAL_NVP_(nsecond_pass_fit) &
      GEOCAL_NVP_(ignore_igc_error_in_fit) & GEOCAL_NVP_(line_fit_error) &
      GEOCAL_NVP_(sample_fit_error);
  // Older version didn't have row_section_number_ or col_section_number_.
  if(version > 0) {
    ar& GEOCAL_NVP_(row_section_number) & GEOCAL_NVP_(col_section_number);
  }
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void RsmRationalPolynomial::save(
    [[maybe_unused]] Archive& ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void RsmRationalPolynomial::load([[maybe_unused]] Archive& ar,
                                 const unsigned int version)
{
  // Older version didn't have row_section_number_ or col_section_number_.
  if(version == 0) {
    row_section_number_ = 1;
    col_section_number_ = 1;
  }
}

GEOCAL_IMPLEMENT(RsmRationalPolynomial);
#endif

//-----------------------------------------------------------------------
/// Constructor. You indicated the order of the polynomial in each
/// dimension for both the numerator and denominator. This particular
/// constructor uses the same dimensions for both the line and the
/// sample, there is no actual requirement in a Rsm that this be the
/// case (although it is pretty common).
///
/// You can limit the over all order of cross terms by supplying a
/// max_order for the numerator, denominator, or both. This holds all
/// cross terms with a total order > max to 0. The default is to not
/// restrict the cross terms.
///
/// You can give the number of points to generate in the fit function
/// by giving the grid dimensions Nline_fit x Nsample_fit x
/// Nheight_fit. For Geodetic like coordinate systems this usually
/// gives pretty good coverage, but for something like
/// LocalRectangularCoordinate this kind of a grid doesn't cover the
/// full space. You can give the value for second pass through where
/// we make a X, Y, Z grid of points. This is often slower, but can be
/// necessary. If you set Nsecond_pass_fit to 0, then we skip this step
/// in fit. In fit we always ignore ImageGroundConnectionFailed
/// exceptions, but you can optionally ignore other errors in the Igc
/// by setting Ignore_igc_error_in_fit to true.
//-----------------------------------------------------------------------

RsmRationalPolynomial::RsmRationalPolynomial(
    int Np_x, int Np_y, int Np_z, int Dp_x, int Dp_y, int Dp_z, int N_max_order,
    int D_max_order, int Nline_fit, int Nsample_fit, int Nheight_fit,
    int Nsecond_pass_fit, bool Ignore_igc_error_in_fit, int Row_section_number,
    int Col_section_number, const std::string& Image_identifier,
    const std::string& Rsm_support_data_edition)
  : RsmBase(Image_identifier, Rsm_support_data_edition),
    row_section_number_(Row_section_number),
    col_section_number_(Col_section_number), nline_fit_(Nline_fit),
    nsample_fit_(Nsample_fit), nheight_fit_(Nheight_fit),
    nsecond_pass_fit_(Nsecond_pass_fit),
    ignore_igc_error_in_fit_(Ignore_igc_error_in_fit),
    line_num_(Np_x, Np_y, Np_z, false, N_max_order),
    line_den_(Dp_x, Dp_y, Dp_z, true, D_max_order),
    sample_num_(Np_x, Np_y, Np_z, false, N_max_order),
    sample_den_(Dp_x, Dp_y, Dp_z, true, D_max_order)
{
}

//-----------------------------------------------------------------------
/// Apply the rational polynomial to the given X, Y, and Z value.
//-----------------------------------------------------------------------

ImageCoordinate RsmRationalPolynomial::image_coordinate(double X, double Y,
                                                        double Z) const
{
  double xs = (X - x_offset_) / x_scale_;
  double ys = (Y - y_offset_) / y_scale_;
  double zs = (Z - z_offset_) / z_scale_;
  double f1 = line_num_(xs, ys, zs);
  double f2 = line_den_(xs, ys, zs);
  double f3 = sample_num_(xs, ys, zs);
  double f4 = sample_den_(xs, ys, zs);
  return ImageCoordinate(f1 / f2 * line_scale_ + line_offset_,
                         f3 / f4 * sample_scale_ + sample_offset_);
}

//-----------------------------------------------------------------------
/// Apply the rational polynomial to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
RsmRationalPolynomial::image_coordinate(const blitz::Array<double, 1>& X,
                                        const blitz::Array<double, 1>& Y,
                                        const blitz::Array<double, 1>& Z) const
{
  Range ra = Range::all();
  Array<double, 1> xs(X.shape()), ys(Y.shape()), zs(Z.shape()), f1(X.shape()),
      f2(X.shape()), f3(X.shape()), f4(X.shape());
  xs = (X - x_offset_) / x_scale_;
  ys = (Y - y_offset_) / y_scale_;
  zs = (Z - z_offset_) / z_scale_;
  f1 = line_num_(xs, ys, zs);
  f2 = line_den_(xs, ys, zs);
  f3 = sample_num_(xs, ys, zs);
  f4 = sample_den_(xs, ys, zs);
  Array<double, 2> res(2, xs.rows());
  res(0, ra) = f1 / f2 * line_scale_ + line_offset_;
  res(1, ra) = f3 / f4 * sample_scale_ + sample_offset_;
  return res;
}

//-----------------------------------------------------------------------
/// Apply the rational polynomial to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 3>
RsmRationalPolynomial::image_coordinate(const blitz::Array<double, 2>& X,
                                        const blitz::Array<double, 2>& Y,
                                        const blitz::Array<double, 2>& Z) const
{
  Range ra = Range::all();
  Array<double, 2> xs(X.shape()), ys(Y.shape()), zs(Z.shape()), f1(X.shape()),
      f2(X.shape()), f3(X.shape()), f4(X.shape());
  xs = (X - x_offset_) / x_scale_;
  ys = (Y - y_offset_) / y_scale_;
  zs = (Z - z_offset_) / z_scale_;
  f1 = line_num_(xs, ys, zs);
  f2 = line_den_(xs, ys, zs);
  f3 = sample_num_(xs, ys, zs);
  f4 = sample_den_(xs, ys, zs);
  Array<double, 3> res(2, xs.rows(), xs.cols());
  res(0, ra, ra) = f1 / f2 * line_scale_ + line_offset_;
  res(1, ra, ra) = f3 / f4 * sample_scale_ + sample_offset_;
  return res;
}

//-----------------------------------------------------------------------
/// Apply the rational polynomial to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 4>
RsmRationalPolynomial::image_coordinate(const blitz::Array<double, 3>& X,
                                        const blitz::Array<double, 3>& Y,
                                        const blitz::Array<double, 3>& Z) const
{
  Range ra = Range::all();
  Array<double, 3> xs(X.shape()), ys(Y.shape()), zs(Z.shape()), f1(X.shape()),
      f2(X.shape()), f3(X.shape()), f4(X.shape());
  xs = (X - x_offset_) / x_scale_;
  ys = (Y - y_offset_) / y_scale_;
  zs = (Z - z_offset_) / z_scale_;
  f1 = line_num_(xs, ys, zs);
  f2 = line_den_(xs, ys, zs);
  f3 = sample_num_(xs, ys, zs);
  f4 = sample_den_(xs, ys, zs);
  Array<double, 4> res(2, xs.rows(), xs.cols(), xs.depth());
  res(0, ra, ra, ra) = f1 / f2 * line_scale_ + line_offset_;
  res(1, ra, ra, ra) = f3 / f4 * sample_scale_ + sample_offset_;
  return res;
}

//-----------------------------------------------------------------------
/// Set a RsmPolynomial to match from a Rpc.
/// This is really only useful for testing, comparing against our RPC code
//-----------------------------------------------------------------------

void RsmRationalPolynomial::set_rpc_coeff(const Rpc& R)
{
  Rpc rpc = R.rpc_type_b();
  z_offset_ = rpc.height_offset;
  z_scale_ = rpc.height_scale;
  y_offset_ = rpc.latitude_offset;
  y_scale_ = rpc.latitude_scale;
  x_offset_ = rpc.longitude_offset;
  x_scale_ = rpc.longitude_scale;
  line_offset_ = rpc.line_offset;
  line_scale_ = rpc.line_scale;
  sample_offset_ = rpc.sample_offset;
  sample_scale_ = rpc.sample_scale;

  line_num_.set_rpc_coeff(rpc.line_numerator);
  line_den_.set_rpc_coeff(rpc.line_denominator);
  sample_num_.set_rpc_coeff(rpc.sample_numerator);
  sample_den_.set_rpc_coeff(rpc.sample_denominator);
}

//-----------------------------------------------------------------------
/// Find the scale and offset values to cover the given range of data.
//-----------------------------------------------------------------------

void RsmRationalPolynomial::fit_offset_and_scale(
    double Min_line, double Max_line, double Min_sample, double Max_sample,
    double Min_x, double Max_x, double Min_y, double Max_y, double Min_z,
    double Max_z)
{
  line_offset_ = (Max_line + Min_line) / 2.0;
  line_scale_ = (Max_line - Min_line) / 2.0;
  sample_offset_ = (Max_sample + Min_sample) / 2.0;
  sample_scale_ = (Max_sample - Min_sample) / 2.0;
  x_offset_ = (Max_x + Min_x) / 2.0;
  x_scale_ = (Max_x - Min_x) / 2.0;
  y_offset_ = (Max_y + Min_y) / 2.0;
  y_scale_ = (Max_y - Min_y) / 2.0;
  z_offset_ = (Max_z + Min_z) / 2.0;
  z_scale_ = (Max_z - Min_z) / 2.0;
}

//-----------------------------------------------------------------------
/// Adjust the parameters of line and sample numerator and denominator
/// to fit the given data. Note that this uses the existing scale and
/// offset values, so you should make sure to set that first (e.g.,
/// call fit_offset_and_scale).
///
/// The fit is regularized on the denominator coefficients (decision
/// D5, see rational_fit.h for the method and its source, Tao and Hu
/// 2001, and claude_notes/d5_regularized_fit_experiment.md). There are
/// no validation points here apart from the data, so one point in 5 is
/// held out to choose the regularization (RationalFit::fit_hold_out),
/// with the denominators checked at the data points; the RMS error at
/// the held out points is recorded in line_fit_error and
/// sample_fit_error. This doesn't throw for a pole (fit and the other
/// fit_data do).
//-----------------------------------------------------------------------

void RsmRationalPolynomial::fit_data(const std::vector<double>& Line,
                                     const std::vector<double>& Sample,
                                     const std::vector<double>& X,
                                     const std::vector<double>& Y,
                                     const std::vector<double>& Z)
{
  std::vector<double> empty;
  fit_regularized(Line, Sample, X, Y, Z, blitz::Array<int, 3>(), empty, empty,
                  empty, empty, empty);
}

//-----------------------------------------------------------------------
/// The fit matrices of the line and sample fits: the linearized
/// equations v D = N (D's constant term 1) in normalized coordinates,
/// the numerator's fitted coefficients first, then the denominator's.
//-----------------------------------------------------------------------

void RsmRationalPolynomial::fit_matrix(
    const std::vector<double>& Line, const std::vector<double>& Sample,
    const std::vector<double>& X, const std::vector<double>& Y,
    const std::vector<double>& Z, blitz::Array<double, 2>& Ln_jac,
    blitz::Array<double, 2>& Smp_jac, blitz::Array<double, 1>& Ln_lhs,
    blitz::Array<double, 1>& Smp_lhs) const
{
  firstIndex i1;
  Range ra = Range::all();
  if(Line.size() != Sample.size() || Line.size() != X.size() ||
     Line.size() != Y.size() || Line.size() != Z.size())
    throw Exception("Line, Sample, X, Y and Z all need to be the same size");
  int n = static_cast<int>(Line.size());
  if(n == 0)
    throw Exception("The rational polynomial fit needs at least one point");
  Ln_lhs.resize(n);
  Smp_lhs.resize(n);
  Array<double, 1> xs(n), ys(n), zs(n);
  for(int i = 0; i < n; ++i) {
    auto ii = static_cast<std::size_t>(i);
    xs(i) = (X[ii] - x_offset_) / x_scale_;
    ys(i) = (Y[ii] - y_offset_) / y_scale_;
    zs(i) = (Z[ii] - z_offset_) / z_scale_;
    Ln_lhs(i) = (Line[ii] - line_offset_) / line_scale_;
    Smp_lhs(i) = (Sample[ii] - sample_offset_) / sample_scale_;
  }
  Array<double, 2> ln_den_jac =
      line_den_.jacobian_fitted_coefficent(xs, ys, zs);
  Array<double, 2> smp_den_jac =
      sample_den_.jacobian_fitted_coefficent(xs, ys, zs);
  Array<double, 2> ln_num_jac =
      line_num_.jacobian_fitted_coefficent(xs, ys, zs);
  Array<double, 2> smp_num_jac =
      sample_num_.jacobian_fitted_coefficent(xs, ys, zs);
  Ln_jac.resize(n, ln_den_jac.cols() + ln_num_jac.cols());
  Smp_jac.resize(n, smp_den_jac.cols() + smp_num_jac.cols());
  if(ln_num_jac.cols() > 0)
    Ln_jac(ra, Range(0, ln_num_jac.cols() - 1)) = ln_num_jac;
  if(ln_den_jac.cols() > 0)
    Ln_jac(ra, Range(ln_num_jac.cols(), toEnd)) = -Ln_lhs(i1) * ln_den_jac;
  if(smp_num_jac.cols() > 0)
    Smp_jac(ra, Range(0, smp_num_jac.cols() - 1)) = smp_num_jac;
  if(smp_den_jac.cols() > 0)
    Smp_jac(ra, Range(smp_num_jac.cols(), toEnd)) = -Smp_lhs(i1) * smp_den_jac;
}

namespace {
// Set the fitted coefficients of a numerator and denominator from the
// coefficients of a fit (the numerator's first).
void set_coefficient(RsmPolynomial& Num, RsmPolynomial& Den,
                     const blitz::Array<double, 1>& C)
{
  int nn = Num.fitted_coefficent().rows();
  blitz::Array<double, 1> empty_coeff;
  if(nn > 0)
    Num.fitted_coefficent(C(Range(0, nn - 1)));
  else
    Num.fitted_coefficent(empty_coeff);
  if(C.rows() > nn)
    Den.fitted_coefficent(C(Range(nn, toEnd)));
  else
    Den.fitted_coefficent(empty_coeff);
}
} // namespace

//-----------------------------------------------------------------------
/// The regularized fit of fit and fit_data (rational_fit.h). With a
/// Node_index (the first pass grid of fit) the denominators are
/// checked on a grid 4 times finer than it, otherwise at the data
/// points. With validation points (Vline etc., the true image
/// coordinates of ground points that are not fit points) they choose
/// the regularization, otherwise one point in 5 of the data is held
/// out. The RMS error at the validation (or held out) points is
/// recorded in line_fit_error and sample_fit_error. Returns the largest
/// absolute line and sample error at the validation points (0 with no
/// validation points).
//-----------------------------------------------------------------------

std::array<double, 2> RsmRationalPolynomial::fit_regularized(
    const std::vector<double>& Line, const std::vector<double>& Sample,
    const std::vector<double>& X, const std::vector<double>& Y,
    const std::vector<double>& Z, const blitz::Array<int, 3>& Node_index,
    const std::vector<double>& Vline, const std::vector<double>& Vsample,
    const std::vector<double>& Vx, const std::vector<double>& Vy,
    const std::vector<double>& Vz)
{
  Array<double, 2> ln_jac, smp_jac;
  Array<double, 1> ln_lhs, smp_lhs;
  fit_matrix(Line, Sample, X, Y, Z, ln_jac, smp_jac, ln_lhs, smp_lhs);
  // Normalized coordinates of the data and validation points
  auto normalize = [&](const std::vector<double>& V, double Off, double Sc) {
    Array<double, 1> res(static_cast<int>(V.size()));
    for(int i = 0; i < res.rows(); ++i)
      res(i) = (V[static_cast<std::size_t>(i)] - Off) / Sc;
    return res;
  };
  Array<double, 1> xs = normalize(X, x_offset_, x_scale_);
  Array<double, 1> ys = normalize(Y, y_offset_, y_scale_);
  Array<double, 1> zs = normalize(Z, z_offset_, z_scale_);
  Array<double, 1> vxs = normalize(Vx, x_offset_, x_scale_);
  Array<double, 1> vys = normalize(Vy, y_offset_, y_scale_);
  Array<double, 1> vzs = normalize(Vz, z_offset_, z_scale_);
  std::array<double, 2> vmax{0, 0};
  for(bool line_coord : {true, false}) {
    RsmPolynomial& num = (line_coord ? line_num_ : sample_num_);
    RsmPolynomial& den = (line_coord ? line_den_ : sample_den_);
    double scale = (line_coord ? line_scale_ : sample_scale_);
    double offset = (line_coord ? line_offset_ : sample_offset_);
    const std::vector<double>& vtrue = (line_coord ? Vline : Vsample);
    const std::vector<double>& dtrue = (line_coord ? Line : Sample);
    int nd = den.fitted_coefficent().rows();
    auto has_pole = [&](const Array<double, 1>& C) {
      if(nd == 0)
        return false;
      RsmPolynomial n2(num), d2(den);
      set_coefficient(n2, d2, C);
      DenominatorRange r;
      if(Node_index.size() > 0)
        for_each_refined_grid_point(
            Node_index, X, Y, Z, 4, [&](double Xv, double Yv, double Zv) {
              r.add(d2((Xv - x_offset_) / x_scale_, (Yv - y_offset_) / y_scale_,
                       (Zv - z_offset_) / z_scale_));
            });
      else
        for(double v : Array<double, 1>(d2(xs, ys, zs)))
          r.add(v);
      return r.has_pole(denominator_tolerance);
    };
    auto validation_error = [&](const Array<double, 1>& C) {
      RsmPolynomial n2(num), d2(den);
      set_coefficient(n2, d2, C);
      Array<double, 1> e(vxs.rows());
      e = n2(vxs, vys, vzs) / d2(vxs, vys, vzs) * scale + offset;
      for(int i = 0; i < e.rows(); ++i)
        e(i) -= vtrue[static_cast<std::size_t>(i)];
      return e;
    };
    auto row_error = [&](const Array<double, 1>& C,
                         const std::vector<int>& Rows) {
      RsmPolynomial n2(num), d2(den);
      set_coefficient(n2, d2, C);
      Array<double, 1> e(static_cast<int>(Rows.size()));
      for(int i = 0; i < e.rows(); ++i) {
        int k = Rows[static_cast<std::size_t>(i)];
        e(i) = n2(xs(k), ys(k), zs(k)) / d2(xs(k), ys(k), zs(k)) * scale +
               offset - dtrue[static_cast<std::size_t>(k)];
      }
      return e;
    };
    const Array<double, 2>& jac = (line_coord ? ln_jac : smp_jac);
    const Array<double, 1>& lhs = (line_coord ? ln_lhs : smp_lhs);
    double lam0 = RationalFit::lambda_start(scale);
    RationalFit::Result r =
        (vtrue.empty() ? RationalFit::fit_hold_out(jac, lhs, nd, lam0, has_pole,
                                                   row_error)
                       : RationalFit::fit(jac, lhs, nd, lam0, has_pole,
                                          validation_error));
    set_coefficient(num, den, r.coefficient);
    std::optional<double> ferr;
    if(r.error.rows() > 0)
      ferr = r.rms_error();
    if(line_coord)
      line_fit_error_ = ferr;
    else
      sample_fit_error_ = ferr;
    if(!vtrue.empty() && r.error.rows() > 0)
      vmax[line_coord ? 0 : 1] = r.max_abs_error();
  }
  return vmax;
}

//-----------------------------------------------------------------------
/// The conditioning of the line and sample fits for this data (see
/// FitConditioning), with this object's offsets and scales: a
/// diagnostic of how well the data determine the coefficients. With
/// Regularized true, the ridge rows of the starting regularization
/// (lambda_0, see rational_fit.h) are included. Returns the line's and
/// the sample's.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<FitConditioning>>
RsmRationalPolynomial::fit_conditioning(const std::vector<double>& Line,
                                        const std::vector<double>& Sample,
                                        const std::vector<double>& X,
                                        const std::vector<double>& Y,
                                        const std::vector<double>& Z,
                                        bool Regularized) const
{
  Array<double, 2> ln_jac, smp_jac;
  Array<double, 1> ln_lhs, smp_lhs;
  fit_matrix(Line, Sample, X, Y, Z, ln_jac, smp_jac, ln_lhs, smp_lhs);
  return {std::make_shared<FitConditioning>(
              ln_jac, line_den_.fitted_coefficent().rows(), line_scale_,
              (Regularized ? RationalFit::lambda_start(line_scale_) : 0.0)),
          std::make_shared<FitConditioning>(
              smp_jac, sample_den_.fitted_coefficent().rows(), sample_scale_,
              (Regularized ? RationalFit::lambda_start(sample_scale_) : 0.0))};
}

//-----------------------------------------------------------------------
/// Check the line and sample denominators over the image and height
/// range the fit was for (finding 205, decision D5). With a Node_index
/// (the first pass grid of fit, see for_each_refined_grid_point) on a
/// grid 4 times finer than the fit's; with an empty Node_index at the
/// given points (fit_data). If either denominator changes sign, or
/// comes closer to 0 than denominator_tolerance times its largest
/// absolute value, the rational polynomial has a pole (or nearly one)
/// there, and we throw an exception that says so: a model with a pole
/// isn't returned.
//-----------------------------------------------------------------------

void RsmRationalPolynomial::check_denominator(
    const blitz::Array<int, 3>& Node_index, const std::vector<double>& X,
    const std::vector<double>& Y, const std::vector<double>& Z) const
{
  DenominatorRange lden, sden;
  auto f = [&](double Xv, double Yv, double Zv) {
    double xs = (Xv - x_offset_) / x_scale_;
    double ys = (Yv - y_offset_) / y_scale_;
    double zs = (Zv - z_offset_) / z_scale_;
    lden.add(line_den_(xs, ys, zs));
    sden.add(sample_den_(xs, ys, zs));
  };
  if(Node_index.size() > 0)
    for_each_refined_grid_point(Node_index, X, Y, Z, 4, f);
  else
    for(std::size_t i = 0; i < X.size(); ++i)
      f(X[i], Y[i], Z[i]);
  std::string where =
      std::format("RsmRationalPolynomial fit (row section {}, column section "
                  "{})",
                  row_section_number_, col_section_number_);
  const std::string advice =
      "The fit is regularized (decision D5) and still has one: a rational "
      "polynomial can't represent this image well. Try more sections, a "
      "smaller height range, or an RsmGrid";
  lden.check(where, "line", denominator_tolerance, advice);
  sden.check(where, "sample", denominator_tolerance, advice);
}

//-----------------------------------------------------------------------
/// Generate a RsmRationalPolynomial that approximates the calculation
/// done by a ImageGroundConnection.  We determine that X, Y, and Z
/// range to use automatically to cover the range given by the
/// ImageGroundConnection.
///
/// To support sections, you can pass in a restricted number of
/// line/samples to fit over.
///
/// The fit is regularized on the denominator coefficients (decision
/// D5, see rational_fit.h for the method and its source, Tao and Hu
/// 2001, and claude_notes/d5_regularized_fit_experiment.md), chosen
/// with validation points that are not fit points: the centres of the
/// first pass grid's cells, with their true image coordinates from Igc
/// (about (Nline_fit - 1) (Nsample_fit - 1) (Nheight_fit - 1) more Igc
/// calls). The RMS error there is recorded in line_fit_error and
/// sample_fit_error. A fit whose denominator still has a pole over the
/// image and height range (see check_denominator) throws.
///
/// If the largest line or sample error at the validation points is
/// more than Max_error pixels (1 by default) the fit throws: a
/// rational polynomial can't represent Igc that well over this range
/// (for example a staring camera over a wide field). Pass std::nullopt
/// (None in python) to turn the check off and keep the fit, as
/// RsmRpPlusGrid does for its rational polynomial (its grid corrects
/// it). The fit is kept either way, so after an exception the object
/// holds the fit that was refused.
//-----------------------------------------------------------------------

void RsmRationalPolynomial::fit(const ImageGroundConnection& Igc,
                                const CoordinateConverter& Cconv,
                                double Min_height, double Max_height,
                                int Min_line, int Max_line, int Min_sample,
                                int Max_sample, std::optional<double> Max_error)
{
  std::vector<double> line, sample, x, y, z;
  // The first pass grid, kept to check the denominators after the fit
  blitz::Array<int, 3> node_index(nline_fit_, nsample_fit_, nheight_fit_);
  node_index = -1;
  for(int i = 0; i < nline_fit_; ++i)
    for(int j = 0; j < nsample_fit_; ++j)
      for(int k = 0; k < nheight_fit_; ++k) {
        try {
          double ln = Min_line + (Max_line - Min_line) / (nline_fit_ - 1.0) * i;
          double smp =
              Min_sample + (Max_sample - Min_sample) / (nsample_fit_ - 1.0) * j;
          double h =
              Min_height + (Max_height - Min_height) / (nheight_fit_ - 1.0) * k;
          std::shared_ptr<GroundCoordinate> gc =
              Igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h);
          node_index(i, j, k) = static_cast<int>(line.size());
          line.push_back(ln);
          sample.push_back(smp);
          double xv, yv, zv;
          Cconv.convert_to_coordinate(*gc, xv, yv, zv);
          x.push_back(xv);
          y.push_back(yv);
          z.push_back(zv);
        } catch(const ImageGroundConnectionFailed&) {
          // Ignore failures, just go to next point.
        } catch(...) {
          if(!ignore_igc_error_in_fit_)
            throw;
        }
      }
  if(line.empty())
    throw Exception("Did not get any points for RsmRationalPolynomial fit");
  double zmin = *std::ranges::min_element(z);
  double zmax = *std::ranges::max_element(z);
  // The z range is closed at both ends (decision D2, finding 109): when
  // z is the height, make sure Min_height and Max_height are in it
  // exactly (the approximate intersections above can be a little
  // inside).
  if(z_is_height(Cconv)) {
    zmin = std::min(zmin, Min_height);
    zmax = std::max(zmax, Max_height);
  }
  fit_offset_and_scale(
      Min_line, Max_line, Min_sample, Max_sample, *std::ranges::min_element(x),
      *std::ranges::max_element(x), *std::ranges::min_element(y),
      *std::ranges::max_element(y), zmin, zmax);
  // Go back through, and also make even spacing in x, y, and
  // z. Without this we can get a polynomial that acts badly at the
  // edge of the fitted range
  if(nsecond_pass_fit_ > 1) {
    for(int i = 0; i < nsecond_pass_fit_; ++i)
      for(int j = 0; j < nsecond_pass_fit_; ++j)
        for(int k = 0; k < nsecond_pass_fit_; ++k) {
          double xv =
              min_x() + (max_x() - min_x()) / (nsecond_pass_fit_ - 1) * i;
          double yv =
              min_y() + (max_y() - min_y()) / (nsecond_pass_fit_ - 1) * j;
          double zv =
              min_z() + (max_z() - min_z()) / (nsecond_pass_fit_ - 1) * k;
          std::shared_ptr<GroundCoordinate> gc =
              Cconv.convert_from_coordinate(xv, yv, zv);
          ImageCoordinate ic;
          bool success;
          try {
            Igc.image_coordinate_with_status(*gc, ic, success);
            // Only points in the line and sample range we are fitting
            // (a section), as Rsm::generate_data does.
            if(success && ic.line >= Min_line && ic.line <= Max_line &&
               ic.sample >= Min_sample && ic.sample <= Max_sample) {
              line.push_back(ic.line);
              sample.push_back(ic.sample);
              x.push_back(xv);
              y.push_back(yv);
              z.push_back(zv);
            }
          } catch(const ImageGroundConnectionFailed&) {
            // Ignore failures, just go to next point.
          } catch(...) {
            if(!ignore_igc_error_in_fit_)
              throw;
          }
        }
  }
  // The validation points: the centres of the first pass grid's cells,
  // with their true image coordinates (the second pass points are fit
  // points, so they can't stand in for these)
  std::vector<double> vline, vsample, vx, vy, vz;
  for(int i = 0; i < std::max(nline_fit_ - 1, 1); ++i)
    for(int j = 0; j < std::max(nsample_fit_ - 1, 1); ++j)
      for(int k = 0; k < std::max(nheight_fit_ - 1, 1); ++k) {
        auto mid = [](double Vmin, double Vmax, int N, int I) {
          return (N > 1 ? Vmin + (Vmax - Vmin) / (N - 1.0) * (I + 0.5) : Vmin);
        };
        try {
          double ln = mid(Min_line, Max_line, nline_fit_, i);
          double smp = mid(Min_sample, Max_sample, nsample_fit_, j);
          double h = mid(Min_height, Max_height, nheight_fit_, k);
          std::shared_ptr<GroundCoordinate> gc =
              Igc.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h);
          double xv, yv, zv;
          Cconv.convert_to_coordinate(*gc, xv, yv, zv);
          vline.push_back(ln);
          vsample.push_back(smp);
          vx.push_back(xv);
          vy.push_back(yv);
          vz.push_back(zv);
        } catch(const ImageGroundConnectionFailed&) {
          // Ignore failures, just go to next point.
        } catch(...) {
          if(!ignore_igc_error_in_fit_)
            throw;
        }
      }
  std::array<double, 2> vmax = fit_regularized(
      line, sample, x, y, z, node_index, vline, vsample, vx, vy, vz);
  check_denominator(node_index, x, y, z);
  if(Max_error && !(vmax[0] <= *Max_error && vmax[1] <= *Max_error))
    throw Exception(std::format(
        "RsmRationalPolynomial fit (row section {}, column section {}): the "
        "largest error at the validation points (the centres of the first "
        "pass grid's cells) is {} pixels in line and {} in sample, more "
        "than Max_error = {} pixels. A rational polynomial can't represent "
        "this image ground connection that well over this image and height "
        "range. Use more sections (RsmMultiSection), a smaller height "
        "range, or a grid (RsmGrid, RsmRpPlusGrid); or pass Max_error=None "
        "(std::nullopt in C++) to accept this fit",
        row_section_number_, col_section_number_, vmax[0], vmax[1],
        *Max_error));
}

void RsmRationalPolynomial::fit_data(const blitz::Array<double, 2>& Data,
                                     int Min_line, int Max_line, int Min_sample,
                                     int Max_sample)
{
  rsm_fit_data_check(Data);
  std::vector<double> line, sample, x, y, z;
  for(int i = 0; i < Data.rows(); ++i) {
    double ln = Data(i, 0);
    double smp = Data(i, 1);
    if(ln >= Min_line && ln <= Max_line && smp >= Min_sample &&
       smp <= Max_sample) {
      line.push_back(ln);
      sample.push_back(smp);
      x.push_back(Data(i, 2));
      y.push_back(Data(i, 3));
      z.push_back(Data(i, 4));
    }
  }
  if(line.empty())
    throw Exception("Did not get any points for RsmRationalPolynomial fit");
  fit_offset_and_scale(
      Min_line, Max_line, Min_sample, Max_sample, *std::ranges::min_element(x),
      *std::ranges::max_element(x), *std::ranges::min_element(y),
      *std::ranges::max_element(y), *std::ranges::min_element(z),
      *std::ranges::max_element(z));
  fit_data(line, sample, x, y, z);
  // We don't know the structure of the data, so check at the points
  check_denominator(blitz::Array<int, 3>(), x, y, z);
}

//-----------------------------------------------------------------------
/// This the jacobian of the line, sample with respect to X, Y, Z.
/// This is a 2x3 matrix.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
RsmRationalPolynomial::image_coordinate_jacobian(double X, double Y,
                                                 double Z) const
{
  Range ra = Range::all();
  Array<double, 2> res(2, 3);
  double xs = (X - x_offset_) / x_scale_;
  double ys = (Y - y_offset_) / y_scale_;
  double zs = (Z - z_offset_) / z_scale_;
  double f1 = line_num_(xs, ys, zs);
  double f2 = line_den_(xs, ys, zs);
  double f3 = sample_num_(xs, ys, zs);
  double f4 = sample_den_(xs, ys, zs);
  Array<double, 1> f1_dv = line_num_.jacobian(xs, ys, zs);
  Array<double, 1> f2_dv = line_den_.jacobian(xs, ys, zs);
  Array<double, 1> f3_dv = sample_num_.jacobian(xs, ys, zs);
  Array<double, 1> f4_dv = sample_den_.jacobian(xs, ys, zs);
  Array<double, 1> v_scale(3);
  v_scale = 1 / x_scale_, 1 / y_scale_, 1 / z_scale_;
  res(0, ra) = (f1_dv * f2 - f1 * f2_dv) / (f2 * f2) * line_scale_ * v_scale;
  res(1, ra) = (f3_dv * f4 - f3 * f4_dv) / (f4 * f4) * sample_scale_ * v_scale;
  return res;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void RsmRationalPolynomial::print(std::ostream& Os) const
{
  Os << "RsmRationalPolynomial:\n"
     << "  Line offset:   " << line_offset_ << "\n"
     << "  Line scale:    " << line_scale_ << "\n"
     << "  Sample offset: " << sample_offset_ << "\n"
     << "  Sample scale:  " << sample_scale_ << "\n"
     << "  X offset:      " << x_offset_ << "\n"
     << "  X scale:       " << x_scale_ << "\n"
     << "  Y offset:      " << y_offset_ << "\n"
     << "  Y scale:       " << y_scale_ << "\n"
     << "  Z offset:      " << z_offset_ << "\n"
     << "  Z scale:       " << z_scale_ << "\n"
     << "  Np x:          " << line_num_.coefficient().rows() - 1 << "\n"
     << "  Np y:          " << line_num_.coefficient().cols() - 1 << "\n"
     << "  Np z:          " << line_num_.coefficient().depth() - 1 << "\n"
     << "  NMax order:    " << line_num_.max_order() << "\n"
     << "  Dp x:          " << line_den_.coefficient().rows() - 1 << "\n"
     << "  Dp y:          " << line_den_.coefficient().cols() - 1 << "\n"
     << "  Dp z:          " << line_den_.coefficient().depth() - 1 << "\n"
     << "  DMax order:    " << line_den_.max_order() << "\n"
     << "  Nline fit:     " << nline_fit_ << "\n"
     << "  Nsample fit:   " << nsample_fit_ << "\n"
     << "  Nheight fit:   " << nheight_fit_ << "\n"
     << "  Nsecond pass fit: " << nsecond_pass_fit_ << "\n";
}

namespace {
constexpr std::string_view secformat = "{:03d}{:03d}";
constexpr std::string_view scaleformat =
    "{:+21.14E}{:+21.14E}{:+21.14E}{:+21.14E}{:+21.14E}";
constexpr std::string_view numformat = "{:+21.14E}";
} // namespace

//-----------------------------------------------------------------------
/// Write to TRE string.
///
/// Note also that the TRE has a fixed precision which is less than
/// the machine precision. Writing a RsmRationalPolynomial and then
/// reading it from a TRE does *not* in general give the exact same
/// RsmRationalPolynomial, rather just one that is close.
///
/// Note that this is all the fields *except* the CETAG and CEL (the
/// front two). It is convenient to treat those special. (We can
/// revisit this in the future if we need to).
//-----------------------------------------------------------------------

std::string RsmRationalPolynomial::tre_string() const
{
  std::string res = base_tre_string();
  res += str_check_size(
      std::format(secformat, row_section_number_, col_section_number_), 3 + 3);
  res += write_optional(numformat, line_fit_error_, 21);
  res += write_optional(numformat, sample_fit_error_, 21);
  res += str_check_size(std::format(scaleformat, line_offset_, sample_offset_,
                                    x_offset_, y_offset_, z_offset_),
                        5 * 21);
  res += str_check_size(std::format(scaleformat, line_scale_, sample_scale_,
                                    x_scale_, y_scale_, z_scale_),
                        5 * 21);
  res += line_num_.tre_string();
  res += line_den_.tre_string();
  res += sample_num_.tre_string();
  res += sample_den_.tre_string();
  return res;
}

//-----------------------------------------------------------------------
/// Read a TRE string. Note that the TRE does not contain all the
/// fields we have in a RsmRationalPolynomial. However the fields that
/// aren't contained are ones used for fitting the RSM, so in practice
/// this doesn't matter. We just set the various fields to the default
/// values found in the constructor.
///
/// This should have all the TRE *except* for the front CETAG and CEL.
/// It is convenient to treat these fields as special. (We can
/// revisit this in the future if we need to).
//-----------------------------------------------------------------------

std::shared_ptr<RsmRationalPolynomial>
RsmRationalPolynomial::read_tre_string(const std::string& Tre_in)
{
  std::shared_ptr<RsmRationalPolynomial> res(new RsmRationalPolynomial);
  res->nline_fit_ = 20;
  res->nsample_fit_ = 20;
  res->nheight_fit_ = 20;
  res->nsecond_pass_fit_ = 20;
  res->ignore_igc_error_in_fit_ = false;
  std::stringstream in(Tre_in);
  res->base_read_tre_string(in);
  res->row_section_number_ = read_size<int>(in, 3);
  res->col_section_number_ = read_size<int>(in, 3);
  res->line_fit_error_ = read_size<std::optional<double>>(in, 21);
  res->sample_fit_error_ = read_size<std::optional<double>>(in, 21);
  res->line_offset_ = read_size<double>(in, 21);
  res->sample_offset_ = read_size<double>(in, 21);
  res->x_offset_ = read_size<double>(in, 21);
  res->y_offset_ = read_size<double>(in, 21);
  res->z_offset_ = read_size<double>(in, 21);
  res->line_scale_ = read_size<double>(in, 21);
  res->sample_scale_ = read_size<double>(in, 21);
  res->x_scale_ = read_size<double>(in, 21);
  res->y_scale_ = read_size<double>(in, 21);
  res->z_scale_ = read_size<double>(in, 21);
  res->line_num_.read_tre_string(in);
  res->line_den_.read_tre_string(in);
  res->sample_num_.read_tre_string(in);
  res->sample_den_.read_tre_string(in);
  check_end_of_stream(in);
  return res;
}
