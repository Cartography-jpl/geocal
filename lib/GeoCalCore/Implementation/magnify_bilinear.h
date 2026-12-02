#pragma once
#include "calc_raster.h"
#include "image_ground_connection.h"
#include <algorithm>
#include <cmath>
namespace GeoCal {
/****************************************************************/ /**
  This creates a magnified image of a RasterImage. We do a bilinear
  interpolation to get the values.

  Magnified pixel k is centered on the raw pixel it falls in: it is
  at raw position (k + 0.5) / Magfactor - 0.5, the same as the
  MapInfo, RPC and MagnifyBilinearImageGroundConnection (and
  Resampler). Past the outer raw pixel centers we extrapolate
  linearly. The magnified image is number_line * Magfactor x
  number_sample * Magfactor.

  Note that this changed in GeoCal 2.0. Before, magnified pixel k was
  at raw position k / Magfactor (corner aligned) and the image was
  (number_line - 1) * Magfactor x (number_sample - 1) * Magfactor.
*******************************************************************/
class MagnifyBilinear : public CalcRaster {
public:
  MagnifyBilinear(const std::shared_ptr<RasterImage>& Data, int Magfactor,
                  int Number_tile = 4);

  //-----------------------------------------------------------------------
  /// Bilinear interpolation cell for magnified index K, where N is the
  /// raw size and Nsub the magnification factor. K is at raw position
  /// (K + 0.5) / Nsub - 0.5. Cell is clamped to [0, N - 2], so we
  /// extrapolate linearly past the outer raw pixel centers. For N < 2
  /// Cell and Frac are 0 (no interpolation in that direction).
  //-----------------------------------------------------------------------

  static void centered_cell(int K, int N, int Nsub, int& Cell, double& Frac)
  {
    if(N < 2) {
      Cell = 0;
      Frac = 0;
      return;
    }
    double p = (K + 0.5) / Nsub - 0.5;
    Cell = std::min(std::max(static_cast<int>(std::floor(p)), 0), N - 2);
    Frac = p - Cell;
  }

  //-----------------------------------------------------------------------
  /// Bilinear interpolation of A in the cell (Iy, Ix) with fractions Ty
  /// and Tx (see centered_cell). A with 1 row or column isn't
  /// interpolated in that direction. Terms with zero weight are
  /// skipped, so a NaN neighbor doesn't affect a point that falls
  /// exactly on a good value.
  //-----------------------------------------------------------------------

  static double interpolate_cell(const blitz::Array<double, 2>& A, int Iy,
                                 int Ix, double Ty, double Tx)
  {
    int iy1 = (A.rows() < 2 ? Iy : Iy + 1);
    int ix1 = (A.cols() < 2 ? Ix : Ix + 1);
    double v = 0;
    double w = (1 - Ty) * (1 - Tx);
    if(w != 0)
      v = v + A(Iy, Ix) * w;
    w = (1 - Ty) * Tx;
    if(w != 0)
      v = v + A(Iy, ix1) * w;
    w = Ty * (1 - Tx);
    if(w != 0)
      v = v + A(iy1, Ix) * w;
    w = Ty * Tx;
    if(w != 0)
      v = v + A(iy1, ix1) * w;
    return v;
  }

  void print(std::ostream& Os) const override
  {
    Os << "MagnifyBilinear\n"
       << "  magfactor: " << magfactor << "\n"
       << "  underlying raster: \n"
       << *raw_data << "\n";
  }
  const std::shared_ptr<RasterImage>& underlying_data() const
  {
    return raw_data;
  }
  int magnification_factor() const { return magfactor; }
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
private:
  std::shared_ptr<RasterImage> raw_data;
  int magfactor;
};

/****************************************************************/ /**
  This create an ImageGroundConnection that is magnified the same
  way MagnifyBilinear does.

  It observes the original connection, and passes its changes on.

  The DEM: a wrapper takes the DEM of the connection it wraps when it is
  made, and keeps its own after that (finding 31). Set a new DEM on the
  wrapper (its dem setter), not on the connection inside, which the
  wrapper's ground_coordinate doesn't use. The other changes of the
  wrapped connection (orbit, camera, parameters) are passed on.
*******************************************************************/

class MagnifyBilinearImageGroundConnection
  : public ImageGroundConnection,
    public Observer<ImageGroundConnection> {
public:
  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------
  MagnifyBilinearImageGroundConnection(
      const std::shared_ptr<ImageGroundConnection>& Ig_original, int Magfactor)
    : ig_(Ig_original), magfactor_(Magfactor)
  {
    dem_ = Ig_original->dem_ptr();
    // No raster image or title
    ig_->add_observer(*this);
  }

  //-----------------------------------------------------------------------
  /// The original connection changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update(
      [[maybe_unused]] const ImageGroundConnection& Observed_object) override
  {
    notify_change();
  }

  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) / magfactor_ - 0.5,
                        (Ic.sample + 0.5) / magfactor_ - 0.5);
    return ig_->cf_look_vector(ic2, Lv, P);
  }

  //-----------------------------------------------------------------------
  /// Return ground coordinate that goes with a particular image coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) / magfactor_ - 0.5,
                        (Ic.sample + 0.5) / magfactor_ - 0.5);
    return ig_->ground_coordinate_dem(ic2, D);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) / magfactor_ - 0.5,
                        (Ic.sample + 0.5) / magfactor_ - 0.5);
    return ig_->ground_coordinate_approx_height(ic2, H);
  }
  //-----------------------------------------------------------------------
  /// The time of the original image at the position of our (magnified)
  /// pixel.
  //-----------------------------------------------------------------------

  bool has_time() const override { return ig_->has_time(); }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) / magfactor_ - 0.5,
                        (Ic.sample + 0.5) / magfactor_ - 0.5);
    return ig_->pixel_time(ic2);
  }
  int number_line() const override { return ig_->number_line() * magfactor_; }
  int number_sample() const override
  {
    return ig_->number_sample() * magfactor_;
  }

  //-----------------------------------------------------------------------
  /// Return image coordinate that goes with a particular GroundCoordinate.
  //-----------------------------------------------------------------------

  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    ImageCoordinate ic = ig_->image_coordinate(Gc);
    ic.line = (ic.line + 0.5) * magfactor_ - 0.5;
    ic.sample = (ic.sample + 0.5) * magfactor_ - 0.5;
    return ic;
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ig_->image_coordinate_with_status(Gc, Res, Success);
    if(Success) {
      Res.line = (Res.line + 0.5) * magfactor_ - 0.5;
      Res.sample = (Res.sample + 0.5) * magfactor_ - 0.5;
    }
  }

  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override
  {
    blitz::Array<double, 2> res = ig_->image_coordinate_jac_cf(Gc);
    res *= magfactor_;
    return res;
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    blitz::Array<double, 2> res = ig_->image_coordinate_jac_parm(Gc);
    res *= magfactor_;
    return res;
  }

  blitz::Array<double, 1> parameter() const override
  {
    return ig_->parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    ig_->parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return ig_->parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    return ig_->parameter_with_derivative(Parm);
  }
  std::vector<std::string> parameter_name() const override
  {
    return ig_->parameter_name();
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    return ig_->parameter_mask();
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "MagnifyBilinearImageGroundConnection\n"
       << "  Magnification factor: " << magfactor_ << "\n"
       << "  Original ImageGroundConnection:\n"
       << *ig_ << "\n";
  }

  //-----------------------------------------------------------------------
  /// Underlying ImageGroundConnection.
  //-----------------------------------------------------------------------

  std::shared_ptr<ImageGroundConnection>
  original_image_ground_connection() const
  {
    return ig_;
  }

  //-----------------------------------------------------------------------
  /// Return magnification factor
  //-----------------------------------------------------------------------

  int magnification_factor() const { return magfactor_; }

protected:
  MagnifyBilinearImageGroundConnection() = default;

private:
  std::shared_ptr<ImageGroundConnection> ig_;
  int magfactor_{};
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(MagnifyBilinearImageGroundConnection);
