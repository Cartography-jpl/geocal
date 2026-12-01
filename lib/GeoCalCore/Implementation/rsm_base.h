#pragma once
#include "image_coordinate.h"
#include "geocal_exception.h"
#include <blitz/array.h>
#include <source_location>
#include <memory>
#include <optional>
#include <utility>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Throw an Exception unless Data is the fit data the RSM classes take,
/// an array with a row per point and the five columns line, sample, x, y
/// and z.
//-----------------------------------------------------------------------

inline void
rsm_fit_data_check(const blitz::Array<double, 2>& Data,
                   std::source_location Loc = std::source_location::current())
{
  if(Data.cols() == 5)
    return;
  Exception e("", Loc);
  e << "Data needs to have 5 columns (line, sample, x, y, z) in "
    << Loc.function_name() << ", it has " << Data.cols();
  throw e;
}

class ImageGroundConnection;
class CoordinateConverter;

/****************************************************************/ /**
  This is the base for some of the Rsm support classes. This allows
  us to use a RsmRationalPolynomial, RsmMultiSection, as RsmGrid 
  together.
*******************************************************************/

class RsmBase : public Printable<RsmBase> {
public:
  explicit RsmBase(std::string Image_identifier = "",
                   std::string Rsm_support_data_edition = "fake-1")
    : image_identifier_(std::move(Image_identifier)),
      rsm_support_data_edition_(std::move(Rsm_support_data_edition))
  {
  }

  //-----------------------------------------------------------------------
  /// Check for zero crossing in the denominator, i.e., do we have poles
  /// in our fit.
  //-----------------------------------------------------------------------

  virtual bool check_zero_crossing(double Grid_spacing = 0.01) const = 0;

  virtual void print(std::ostream& Os) const { Os << "RsmBase\n"; }
  virtual std::shared_ptr<RsmBase> clone() const = 0;
  virtual ImageCoordinate image_coordinate(double X, double Y,
                                           double Z) const = 0;
  virtual blitz::Array<double, 2>
  image_coordinate(const blitz::Array<double, 1>& X,
                   const blitz::Array<double, 1>& Y,
                   const blitz::Array<double, 1>& Z) const = 0;
  virtual blitz::Array<double, 3>
  image_coordinate(const blitz::Array<double, 2>& X,
                   const blitz::Array<double, 2>& Y,
                   const blitz::Array<double, 2>& Z) const = 0;
  virtual blitz::Array<double, 4>
  image_coordinate(const blitz::Array<double, 3>& X,
                   const blitz::Array<double, 3>& Y,
                   const blitz::Array<double, 3>& Z) const = 0;

  virtual blitz::Array<double, 2> image_coordinate_jacobian(double X, double Y,
                                                            double Z) const = 0;

  //-----------------------------------------------------------------------
  /// Row section number. This only makes sense for
  /// RsmRationalPolynomial and RsmGrid, but we want to be able to set
  /// this through a general RsmBase. The default returns 1 and throws
  /// an error if you try to set it, but derived classes override this.
  //-----------------------------------------------------------------------
  virtual int row_section_number() const { return 1; }
  virtual void row_section_number(int UNUSED(V))
  {
    throw Exception("Not Implemented");
  }

  //-----------------------------------------------------------------------
  /// Col section number. This only makes sense for
  /// RsmRationalPolynomial and RsmGrid, but we want to be able to set
  /// this through a general RsmBase. The default returns 1 and throws
  /// an error if you try to set it, but derived classes override this.
  //-----------------------------------------------------------------------
  virtual int col_section_number() const { return 1; }
  virtual void col_section_number(int UNUSED(V))
  {
    throw Exception("Not Implemented");
  }

  //-----------------------------------------------------------------------
  /// Image identification.
  //-----------------------------------------------------------------------
  virtual const std::string& image_identifier() const
  {
    return image_identifier_;
  }
  virtual void image_identifier(const std::string& V) { image_identifier_ = V; }

  //-----------------------------------------------------------------------
  /// RSM Support Data Edition.
  //-----------------------------------------------------------------------
  virtual const std::string& rsm_support_data_edition() const
  {
    return rsm_support_data_edition_;
  }
  virtual void rsm_support_data_edition(const std::string& V)
  {
    rsm_support_data_edition_ = V;
  }

  //-----------------------------------------------------------------------
  /// Initial guess to use when inverting the ground to image
  /// function.
  //-----------------------------------------------------------------------

  virtual void initial_guess(double Line, double Sample, double Z,
                             double& X_guess, double& Y_guess) const = 0;

  //-----------------------------------------------------------------------
  /// Initial guess at Z, if we need to find that also.
  //-----------------------------------------------------------------------

  virtual double initial_guess_z(double Line, double Sample) const = 0;

  //-----------------------------------------------------------------------
  /// Fit that approximates the calculation done by a ImageGroundConnection.
  ///
  /// To support sections, you can pass in a restricted number of
  /// line/samples to fit over.
  ///
  /// Max_error (pixels) is for a rational polynomial fitted as the
  /// whole model (RsmRationalPolynomial, and each section of a
  /// RsmMultiSection of them): the fit throws if its largest line or
  /// sample error at the validation points is larger (1 pixel by
  /// default; std::nullopt, None in python, turns the check off, see
  /// RsmRationalPolynomial::fit). The other classes ignore it
  /// (RsmRpPlusGrid's rational polynomial is corrected by its grid, so
  /// it is fitted without the check). Every override has the same
  /// default.
  //-----------------------------------------------------------------------

  virtual void fit(const ImageGroundConnection& Igc,
                   const CoordinateConverter& Cconv, double Min_height,
                   double Max_height, int Min_line, int Max_line,
                   int Min_sample, int Max_sample,
                   std::optional<double> Max_error = 1.0) = 0;

  //-----------------------------------------------------------------------
  /// Variation of fit that takes data generated by generate_data. This
  /// is intended for use with adaptive strategies such as varying the
  /// number of sections to meet a certain tolerance. Note that this
  /// does *not* call fill_in_ground_domain_vertex (since we don't have
  /// the Igc in this call). You should call
  /// fill_in_ground_domain_vertex separately once you are happy with
  /// the fit.
  //-----------------------------------------------------------------------

  virtual void fit_data(const blitz::Array<double, 2>& Data, int Min_line,
                        int Max_line, int Min_sample, int Max_sample) = 0;

  // Doesn't really belong here, but stick here for now
  static blitz::Array<double, 4> generate_data(const ImageGroundConnection& Igc,
                                               const CoordinateConverter& Cconv,
                                               double Min_x, double Max_x,
                                               double Min_y, double Max_y,
                                               double Min_z, double Max_z,
                                               int Numx, int Numy, int Numz);
  // Note unlike a lot of ranges, the valid line is min_line() <= line
  // <= max_line(). This is just the convention the RSM uses. Same
  // with all the other ranges, they are inclusive on both ends.
  virtual int min_line() const = 0;
  virtual int max_line() const = 0;
  virtual int min_sample() const = 0;
  virtual int max_sample() const = 0;
  virtual double min_x() const = 0;
  virtual double max_x() const = 0;
  virtual double min_y() const = 0;
  virtual double max_y() const = 0;
  virtual double min_z() const = 0;
  virtual double max_z() const = 0;
  std::string base_tre_string() const;
  void base_read_tre_string(std::istream& In);

  //-----------------------------------------------------------------------
  /// Based on examples, the MSP library seems to prefer that all
  /// sections have the same z start and delta. This isn't actually
  /// required from the RSM standard, but seems to be one of the those
  /// "unstated" requirements. This gives access  for RsmMultiSection to
  /// pass the z values to use, rather than computing this in fit.
  //-----------------------------------------------------------------------

  virtual void set_z_range([[maybe_unused]] double Z_min,
                           [[maybe_unused]] double Z_max)
  {
  }
protected:
  static bool z_is_height(const CoordinateConverter& Cconv);
  std::string image_identifier_, rsm_support_data_edition_;
private:
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(RsmBase);
GEOCAL_CLASS_VERSION(RsmBase, 1);
