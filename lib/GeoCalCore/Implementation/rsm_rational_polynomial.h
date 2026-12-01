#pragma once
#include "rsm_polynomial.h"
#include "rsm_base.h"
#include "image_coordinate.h"
#include <array>
#include <optional>
#include <vector>

namespace GeoCal {
class Rpc;
class ImageGroundConnection;
class CoordinateConverter;
class FitConditioning;

/****************************************************************/ /**
  This is a RsmRationalPolynomial.
*******************************************************************/

class RsmRationalPolynomial : public RsmBase {
public:
  RsmRationalPolynomial(int Np_x, int Np_y, int Np_z, int Dp_x, int Dp_y,
                        int Dp_z, int N_max_order = -1, int D_max_order = -1,
                        int Nline_fit = 20, int Nsample_fit = 20,
                        int Nheight_fit = 20, int Nsecond_pass_fit = 20,
                        bool Ignore_igc_error_in_fit = false,
                        int Row_section_number = 1, int Col_section_number = 1,
                        const std::string& Image_identifier = "",
                        const std::string& Rsm_support_data_edition = "fake-1");
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Check for zero crossing in the denominator, i.e., do we have poles
  /// in our fit.
  //-----------------------------------------------------------------------

  bool check_zero_crossing(double Grid_spacing = 0.01) const override
  {
    return line_den_.check_zero_crossing(Grid_spacing) ||
           sample_den_.check_zero_crossing(Grid_spacing);
  }

  //-----------------------------------------------------------------------
  /// The fits refuse a denominator that comes closer to 0, over the
  /// image and height range of the fit, than this times its largest
  /// absolute value there (or changes sign).
  //-----------------------------------------------------------------------

  static constexpr double denominator_tolerance = 0.05;
  std::shared_ptr<RsmBase> clone() const override
  {
    return std::shared_ptr<RsmBase>(new RsmRationalPolynomial(*this));
  }
  ImageCoordinate image_coordinate(double X, double Y, double Z) const override;
  blitz::Array<double, 2>
  image_coordinate(const blitz::Array<double, 1>& X,
                   const blitz::Array<double, 1>& Y,
                   const blitz::Array<double, 1>& Z) const override;
  blitz::Array<double, 3>
  image_coordinate(const blitz::Array<double, 2>& X,
                   const blitz::Array<double, 2>& Y,
                   const blitz::Array<double, 2>& Z) const override;
  blitz::Array<double, 4>
  image_coordinate(const blitz::Array<double, 3>& X,
                   const blitz::Array<double, 3>& Y,
                   const blitz::Array<double, 3>& Z) const override;
  void set_rpc_coeff(const Rpc& R);
  void fit_offset_and_scale(double Min_line, double Max_line, double Min_sample,
                            double Max_sample, double Min_x, double Max_x,
                            double Min_y, double Max_y, double Min_z,
                            double Max_z);
  void fit_data(const blitz::Array<double, 2>& Data, int Min_line, int Max_line,
                int Min_sample, int Max_sample) override;
  void fit_data(const std::vector<double>& Line,
                const std::vector<double>& Sample, const std::vector<double>& X,
                const std::vector<double>& Y, const std::vector<double>& Z);
  void fit(const ImageGroundConnection& Igc, const CoordinateConverter& Cconv,
           double Min_height, double Max_height, int Min_line, int Max_line,
           int Min_sample, int Max_sample,
           std::optional<double> Max_error = 1.0) override;
  std::vector<std::shared_ptr<FitConditioning>> fit_conditioning(
      const std::vector<double>& Line, const std::vector<double>& Sample,
      const std::vector<double>& X, const std::vector<double>& Y,
      const std::vector<double>& Z, bool Regularized = false) const;

  //-----------------------------------------------------------------------
  /// Line fit error. This is a std::optional, it may or may not be
  /// available
  //-----------------------------------------------------------------------

  const std::optional<double>& line_fit_error() const
  {
    return line_fit_error_;
  }
  void line_fit_error(const std::optional<double>& V) { line_fit_error_ = V; }

  //-----------------------------------------------------------------------
  /// Sample fit error. This is a std::optional, it may or may not be
  /// available
  //-----------------------------------------------------------------------

  const std::optional<double>& sample_fit_error() const
  {
    return sample_fit_error_;
  }
  void sample_fit_error(const std::optional<double>& V)
  {
    sample_fit_error_ = V;
  }

  //-----------------------------------------------------------------------
  /// Initial guess to use when inverting the ground to image
  /// function. Not sure if this belongs here or not, but for now we'll
  /// try having this here.  Currently our initial guess is just the
  /// middle of our X,Y range, but we can do something more intelligent
  /// in the future if needed (e.g., a linear approximation to the
  /// rational polynomial, or something like that.
  //-----------------------------------------------------------------------

  void initial_guess([[maybe_unused]] double Line,
                     [[maybe_unused]] double Sample, [[maybe_unused]] double Z,
                     double& X_guess, double& Y_guess) const override
  {
    X_guess = x_offset_;
    Y_guess = y_offset_;
  }

  //-----------------------------------------------------------------------
  /// Initial guess at Z, if we need to find that also. This is just the
  /// middle Z value.
  //-----------------------------------------------------------------------

  double initial_guess_z([[maybe_unused]] double Line,
                         [[maybe_unused]] double Sample) const override
  {
    return z_offset_;
  }

  //-----------------------------------------------------------------------
  /// Number of lines in the grid we fit for.
  //-----------------------------------------------------------------------

  int number_line_fit() const { return nline_fit_; }

  //-----------------------------------------------------------------------
  /// Number of lines in the grid we fit for.
  //-----------------------------------------------------------------------

  void number_line_fit(int V) { nline_fit_ = V; }

  //-----------------------------------------------------------------------
  /// Number of samples in the grid we fit for.
  //-----------------------------------------------------------------------

  int number_sample_fit() const { return nsample_fit_; }

  //-----------------------------------------------------------------------
  /// Number of samples in the grid we fit for.
  //-----------------------------------------------------------------------

  void number_sample_fit(int V) { nsample_fit_ = V; }

  //-----------------------------------------------------------------------
  /// Number of heights in the grid we fit for.
  //-----------------------------------------------------------------------

  int number_height_fit() const { return nheight_fit_; }

  //-----------------------------------------------------------------------
  /// Number of heights in the grid we fit for.
  //-----------------------------------------------------------------------

  void number_height_fit(int V) { nheight_fit_ = V; }

  //-----------------------------------------------------------------------
  /// Number of rows/col/depth in x,y,z grid we fit for in the second
  /// pass of generating fit data.
  //-----------------------------------------------------------------------

  int number_second_pass_fit() const { return nsecond_pass_fit_; }

  //-----------------------------------------------------------------------
  /// Number of rows/col/depth in x,y,z grid we fit for in the second
  /// pass of generating fit data.
  //-----------------------------------------------------------------------

  void number_second_pass_fit(int V) { nsecond_pass_fit_ = V; }

  //-----------------------------------------------------------------------
  /// If true, ignore igc errors in fit.
  //-----------------------------------------------------------------------

  bool ignore_igc_error_in_fit() const { return ignore_igc_error_in_fit_; }

  //-----------------------------------------------------------------------
  /// If true, ignore igc errors in fit.
  //-----------------------------------------------------------------------

  void ignore_igc_error_in_fit(bool V) { ignore_igc_error_in_fit_ = V; }

  blitz::Array<double, 2> image_coordinate_jacobian(double X, double Y,
                                                    double Z) const override;
  double line_offset() const { return line_offset_; }
  double line_scale() const { return line_scale_; }
  double sample_offset() const { return sample_offset_; }
  double sample_scale() const { return sample_scale_; }
  double x_offset() const { return x_offset_; }
  double x_scale() const { return x_scale_; }
  double y_offset() const { return y_offset_; }
  double y_scale() const { return y_scale_; }
  double z_offset() const { return z_offset_; }
  double z_scale() const { return z_scale_; }
  int min_line() const override
  {
    return static_cast<int>(line_offset_ - line_scale_);
  }
  int max_line() const override
  {
    return static_cast<int>(line_offset_ + line_scale_);
  }
  int min_sample() const override
  {
    return static_cast<int>(sample_offset_ - sample_scale_);
  }
  int max_sample() const override
  {
    return static_cast<int>(sample_offset_ + sample_scale_);
  }
  double min_x() const override { return x_offset_ - x_scale_; }
  double max_x() const override { return x_offset_ + x_scale_; }
  double min_y() const override { return y_offset_ - y_scale_; }
  double max_y() const override { return y_offset_ + y_scale_; }
  double min_z() const override { return z_offset_ - z_scale_; }
  double max_z() const override { return z_offset_ + z_scale_; }
  const RsmPolynomial& line_numerator() const { return line_num_; }
  const RsmPolynomial& line_denominator() const { return line_den_; }
  const RsmPolynomial& sample_numerator() const { return sample_num_; }
  const RsmPolynomial& sample_denominator() const { return sample_den_; }
  std::string tre_string() const;
  static std::shared_ptr<RsmRationalPolynomial>
  read_tre_string(const std::string& Tre_in);
  //-----------------------------------------------------------------------
  /// Row section number.
  //-----------------------------------------------------------------------
  int row_section_number() const override { return row_section_number_; }
  void row_section_number(int V) override { row_section_number_ = V; }

  //-----------------------------------------------------------------------
  /// Column section number.
  //-----------------------------------------------------------------------
  int col_section_number() const override { return col_section_number_; }
  void col_section_number(int V) override { col_section_number_ = V; }

protected:
  RsmRationalPolynomial() = default;
private:
  void fit_matrix(const std::vector<double>& Line,
                  const std::vector<double>& Sample,
                  const std::vector<double>& X, const std::vector<double>& Y,
                  const std::vector<double>& Z, blitz::Array<double, 2>& Ln_jac,
                  blitz::Array<double, 2>& Smp_jac,
                  blitz::Array<double, 1>& Ln_lhs,
                  blitz::Array<double, 1>& Smp_lhs) const;
  std::array<double, 2> fit_regularized(
      const std::vector<double>& Line, const std::vector<double>& Sample,
      const std::vector<double>& X, const std::vector<double>& Y,
      const std::vector<double>& Z, const blitz::Array<int, 3>& Node_index,
      const std::vector<double>& Vline, const std::vector<double>& Vsample,
      const std::vector<double>& Vx, const std::vector<double>& Vy,
      const std::vector<double>& Vz);
  void check_denominator(const blitz::Array<int, 3>& Node_index,
                         const std::vector<double>& X,
                         const std::vector<double>& Y,
                         const std::vector<double>& Z) const;
  int row_section_number_{}, col_section_number_{};
  double line_offset_{}, line_scale_{}, sample_offset_{}, sample_scale_{},
      x_offset_{}, x_scale_{}, y_offset_{}, y_scale_{}, z_offset_{}, z_scale_{};
  int nline_fit_{}, nsample_fit_{}, nheight_fit_{}, nsecond_pass_fit_{};
  bool ignore_igc_error_in_fit_{};
  std::optional<double> line_fit_error_, sample_fit_error_;
  RsmPolynomial line_num_, line_den_, sample_num_, sample_den_;
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(RsmRationalPolynomial);
GEOCAL_CLASS_VERSION(RsmRationalPolynomial, 1);
