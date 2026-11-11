#ifndef RSM_RP_PLUS_GRID_H
#define RSM_RP_PLUS_GRID_H
#include "rsm_grid.h"
#include "rsm_rational_polynomial.h"

namespace GeoCal {
class ImageGroundConnection;
class CoordinateConverter;

/****************************************************************/ /**
  This uses a RsmRationalPolynomial plus a RsmGrid for correcting it.
*******************************************************************/

class RsmRpPlusGrid : public RsmBase {
public:
  RsmRpPlusGrid(const boost::shared_ptr<RsmBase>& Rp,
                const boost::shared_ptr<RsmGrid>& Rgrid)
    : rp(Rp), rgrid(Rgrid)
  {
  }
  ~RsmRpPlusGrid() override = default;
  void print(std::ostream& Os) const override;
  boost::shared_ptr<RsmBase> clone() const override
  {
    return boost::shared_ptr<RsmBase>(new RsmRpPlusGrid(
        rp->clone(), boost::dynamic_pointer_cast<RsmGrid>(rgrid->clone())));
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
           int Min_sample, int Max_sample) override;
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

  const boost::shared_ptr<RsmBase>& rational_polynomial() const { return rp; }

  //-----------------------------------------------------------------------
  /// RsmGrid we are using to correction rational_polynomial.
  //-----------------------------------------------------------------------

  const boost::shared_ptr<RsmGrid>& correction_grid() const { return rgrid; }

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
  boost::shared_ptr<RsmBase> rp;
  boost::shared_ptr<RsmGrid> rgrid;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(RsmRpPlusGrid);
#endif
