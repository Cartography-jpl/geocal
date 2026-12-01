#pragma once
#include "rsm_grid.h"
#include "rsm_multi_section.h"
#include "rsm_rational_polynomial.h"

namespace GeoCal {
class ImageGroundConnection;
class CoordinateConverter;

/****************************************************************/ /**
  This uses a RsmRationalPolynomial plus a RsmGrid for correcting it.

  The correction grid is either a RsmGrid, or a RsmMultiSection of
  RsmGrid sections (STDI-0002 allows a multi-section grid with a
  rational polynomial, NGA's sample i_6130e has one). fit is only
  implemented for a single RsmGrid.
*******************************************************************/

class RsmRpPlusGrid : public RsmBase {
public:
  RsmRpPlusGrid(const std::shared_ptr<RsmBase>& Rp,
                const std::shared_ptr<RsmBase>& Rgrid)
    : rp(Rp), rgrid(Rgrid)
  {
    if(!std::dynamic_pointer_cast<RsmGrid>(rgrid) &&
       !std::dynamic_pointer_cast<RsmMultiSection>(rgrid))
      throw TypeError("RsmRpPlusGrid correction grid needs to be a RsmGrid "
                      "or a RsmMultiSection of RsmGrid");
  }
  void print(std::ostream& Os) const override;
  std::shared_ptr<RsmBase> clone() const override
  {
    return std::shared_ptr<RsmBase>(
        new RsmRpPlusGrid(rp->clone(), rgrid->clone()));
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

  blitz::Array<double, 2> image_coordinate_jacobian(double X, double Y,
                                                    double Z) const override;
  void initial_guess(double Line, double Sample, double Z, double& X_guess,
                     double& Y_guess) const override
  {
    rp->initial_guess(Line, Sample, Z, X_guess, Y_guess);
  }
  double initial_guess_z(double Line, double Sample) const override
  {
    return rp->initial_guess_z(Line, Sample);
  }
  void fit(const ImageGroundConnection& Igc, const CoordinateConverter& Cconv,
           double Min_height, double Max_height, int Min_line, int Max_line,
           int Min_sample, int Max_sample,
           std::optional<double> Max_error = 1.0) override;
  void fit_data([[maybe_unused]] const blitz::Array<double, 2>& Data,
                [[maybe_unused]] int Min_line, [[maybe_unused]] int Max_line,
                [[maybe_unused]] int Min_sample,
                [[maybe_unused]] int Max_sample) override
  {
    throw Exception("Not implemented");
  }

  //-----------------------------------------------------------------------
  /// RsmRationalPolynomial we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<RsmBase>& rational_polynomial() const { return rp; }

  //-----------------------------------------------------------------------
  /// RsmGrid we are using to correction rational_polynomial.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RsmBase>& correction_grid() const { return rgrid; }

  const std::string& image_identifier() const override
  {
    return image_identifier_;
  }
  void image_identifier(const std::string& V) override
  {
    image_identifier_ = V;
    rp->image_identifier(V);
    rgrid->image_identifier(V);
  }
  const std::string& rsm_support_data_edition() const override
  {
    return rsm_support_data_edition_;
  }
  void rsm_support_data_edition(const std::string& V) override
  {
    rsm_support_data_edition_ = V;
    rp->rsm_support_data_edition(V);
    rgrid->rsm_support_data_edition(V);
  }
  bool check_zero_crossing(double Grid_spacing = 0.01) const override
  {
    return rp->check_zero_crossing(Grid_spacing) ||
           rgrid->check_zero_crossing(Grid_spacing);
  }
  int min_line() const override { return rp->min_line(); }
  int max_line() const override { return rp->max_line(); }
  int min_sample() const override { return rp->min_sample(); }
  int max_sample() const override { return rp->max_sample(); }
  double min_x() const override { return rp->min_x(); }
  double max_x() const override { return rp->max_x(); }
  double min_y() const override { return rp->min_y(); }
  double max_y() const override { return rp->max_y(); }
  double min_z() const override { return rp->min_z(); }
  double max_z() const override { return rp->max_z(); }
protected:
  RsmRpPlusGrid() = default;
private:
  const RsmGrid& grid_at(double X, double Y, double Z) const;
  std::shared_ptr<RsmBase> rp;
  std::shared_ptr<RsmBase> rgrid;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(RsmRpPlusGrid);
GEOCAL_CLASS_VERSION(RsmRpPlusGrid, 1);
