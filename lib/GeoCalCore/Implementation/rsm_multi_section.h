#pragma once
#include "rsm_base.h"
#include "rsm_low_order_polynomial.h"
#include <cmath>

namespace GeoCal {
/****************************************************************/ /**
  This is the base for some of the Rsm support classes. This allows
  us to use a RsmRationalPolynomial, RsmMultiSection, as RsmGrid 
  together.

  The section of a point is floor(line / section size) (and the same
  for samples), and the line range a section is fitted on is truncated
  to whole lines. A point exactly on a section edge can so go to the
  neighbouring section; each section is fitted with a border of
  extra lines and samples around it (Border), so the result there is
  the same to within the fit's error.
*******************************************************************/

class RsmMultiSection : public RsmBase {
public:
  RsmMultiSection(int Nline, int Nsamp, int Nrow_section, int Ncol_section,
                  const RsmBase& Rsm_prototype, int Border = 5,
                  const std::string& Image_identifier = "",
                  const std::string& Rsm_support_data_edition = "fake-1");
  void print(std::ostream& Os) const override;
  std::shared_ptr<RsmBase> clone() const override
  {
    return std::shared_ptr<RsmBase>(
        new RsmMultiSection(number_line(), number_sample(), sec.rows(),
                            sec.cols(), *sec(0, 0), border_));
  }
  ImageCoordinate image_coordinate(double X, double Y, double Z) const override
  {
    return section_xyz(X, Y, Z)->image_coordinate(X, Y, Z);
  }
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

  blitz::Array<double, 2> image_coordinate_jacobian(double X, double Y,
                                                    double Z) const override
  {
    return section_xyz(X, Y, Z)->image_coordinate_jacobian(X, Y, Z);
  }

  //-----------------------------------------------------------------------
  /// Initial guess to use when inverting the ground to image
  /// function.
  //-----------------------------------------------------------------------

  void initial_guess(double Line, double Sample, double Z, double& X_guess,
                     double& Y_guess) const override
  {
    section_ls(Line, Sample)->initial_guess(Line, Sample, Z, X_guess, Y_guess);
  }

  //-----------------------------------------------------------------------
  /// Initial guess at Z, if we need to find that also.
  //-----------------------------------------------------------------------

  double initial_guess_z(double Line, double Sample) const override
  {
    return section_ls(Line, Sample)->initial_guess_z(Line, Sample);
  }

  //-----------------------------------------------------------------------
  /// Fit that approximates the calculation done by a ImageGroundConnection.
  ///
  /// This routine always ignores ImageGroundConnectionFailed
  /// exceptions, and just skips to the next point. But if we are using
  /// python code for the ImageGroundConnection we can't translate
  /// errors to ImageGroundConnectionFailed (this is a limitation of
  /// SWIG). So you can optionally specify Ignore_error as true, in
  /// which case we ignore *all* exceptions and just skip to the next
  /// point.
  ///
  /// We normally look at all image points when generating the
  /// RsmRationalPolynomial. You can optionally specify
  /// Skip_masked_point to skip all image points that are masked.
  ///
  /// To support sections, you can pass in a restricted number of
  /// line/samples to fit over.
  ///
  /// The number lines, samples, heights, and second_pass only applies to a
  /// RsmRationalPolynomial. For a grid, we need to calculate the points
  /// to fill the grid. But we give a common interface here, the values
  /// are just ignored by RsmGrid.
  //-----------------------------------------------------------------------

  void fit(const ImageGroundConnection& Igc, const CoordinateConverter& Cconv,
           double Min_height, double Max_height, int Min_line, int Max_line,
           int Min_sample, int Max_sample,
           std::optional<double> Max_error = 1.0) override;
  void fit_data(const blitz::Array<double, 2>& Data, int Min_line, int Max_line,
                int Min_sample, int Max_sample) override;
  void fit_start(const ImageGroundConnection& Igc,
                 const CoordinateConverter& Cconv, double Min_height,
                 double Max_height);
  void fit_start(const blitz::Array<double, 2>& Data);
  const std::shared_ptr<RsmBase>&
  fit_section(int i, int j, const ImageGroundConnection& Igc,
              const CoordinateConverter& Cconv, double Min_height,
              double Max_height, std::optional<double> Max_error = 1.0);
  const std::shared_ptr<RsmBase>&
  fit_section(int i, int j, const blitz::Array<double, 2>& Data);
  int min_line() const override { return lp.min_line(); }
  int max_line() const override { return lp.max_line(); }
  int min_sample() const override { return lp.min_sample(); }
  int max_sample() const override { return lp.max_sample(); }
  double min_x() const override;
  double max_x() const override;
  double min_y() const override;
  double max_y() const override;
  double min_z() const override;
  double max_z() const override;
  std::string tre_string() const;
  static std::shared_ptr<RsmMultiSection>
  read_tre_string(const std::string& Tre_in);

  double number_line_per_section() const { return nline_sec; }

  //-----------------------------------------------------------------------
  /// Number of lines and samples of the image the sections cover. The
  /// section size is a real number, so this is rounded (finding 106:
  /// it was truncated, one short for many sizes).
  //-----------------------------------------------------------------------

  int number_line() const
  {
    return static_cast<int>(std::lround(nline_sec * sec.rows()));
  }
  int number_sample() const
  {
    return static_cast<int>(std::lround(nsamp_sec * sec.cols()));
  }
  double number_sample_per_section() const { return nsamp_sec; }
  int number_row_section() const { return sec.rows(); }
  int number_col_section() const { return sec.cols(); }
  //-----------------------------------------------------------------------
  /// Access a single section. This isn't something you normally want to
  /// do, but is needed by the python Rsm TRE code because the
  /// individual sections are separate TREs.
  //-----------------------------------------------------------------------
  std::shared_ptr<RsmBase> section(int i, int j) const
  {
    range_check(i, 0, sec.rows());
    range_check(j, 0, sec.cols());
    return sec(i, j);
  }
  void section(int i, int j, const std::shared_ptr<RsmBase>& V)
  {
    range_check(i, 0, sec.rows());
    range_check(j, 0, sec.cols());
    sec(i, j) = V;
  }

  const std::string& image_identifier() const override
  {
    return image_identifier_;
  }
  void image_identifier(const std::string& V) override
  {
    image_identifier_ = V;
    for(int i = 0; i < sec.rows(); ++i)
      for(int j = 0; j < sec.cols(); ++j)
        sec(i, j)->image_identifier(V);
  }
  const std::string& rsm_support_data_edition() const override
  {
    return rsm_support_data_edition_;
  }
  void rsm_support_data_edition(const std::string& V) override
  {
    rsm_support_data_edition_ = V;
    for(int i = 0; i < sec.rows(); ++i)
      for(int j = 0; j < sec.cols(); ++j)
        sec(i, j)->rsm_support_data_edition(V);
  }
  bool check_zero_crossing(double Grid_spacing = 0.01) const override
  {
    for(int i = 0; i < sec.rows(); ++i)
      for(int j = 0; j < sec.cols(); ++j)
        if(sec(i, j)->check_zero_crossing(Grid_spacing))
          return true;
    return false;
  }
  const std::shared_ptr<RsmBase>& section_ls(double Line, double Sample) const;
  const std::shared_ptr<RsmBase>& section_xyz(double X, double Y,
                                              double Z) const;
protected:
  RsmMultiSection() = default;
private:
  int border_{};
  double nline_sec{}, nsamp_sec{};
  blitz::Array<std::shared_ptr<RsmBase>, 2> sec;
  RsmLowOrderPolynomial lp;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(RsmMultiSection);
