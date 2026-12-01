#pragma once
#include "rsm.h"
#include "image_ground_connection.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a ImageGroundConnection where the connection is made by a
  Rsm.

  A parameter change notifies the observers (see
  ImageGroundConnection). A change of the Rsm in place, through rsm(),
  isn't seen: call notify_change() after it.

  number_line() and number_sample() are the image's. Without an image
  they come from the Rsm: the full image size of its RsmId (FULLR and
  FULLC in RSMIDA) if it has one, otherwise one past the last line and
  sample of its RsmBase's image range (as Rsm::fill_in_ground_domain_vertex
  sets FULLR and FULLC).
*******************************************************************/

class RsmImageGroundConnection : virtual public ImageGroundConnection,
                                 public WithParameterNested {
public:
  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RsmImageGroundConnection(
      const std::shared_ptr<Rsm>& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>())
    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            Title, Img_mask, Ground_mask),
      rsm_(R)
  {
    add_object(rsm_);
  }

  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RsmImageGroundConnection(
      const std::shared_ptr<Rsm>& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>())
    : ImageGroundConnection(D, std::shared_ptr<RasterImage>(), Img_mb, Title,
                            Img_mask, Ground_mask),
      rsm_(R)
  {
    add_object(rsm_);
  }

  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RsmImageGroundConnection(
      const std::shared_ptr<Rsm>& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>(),
      [[maybe_unused]] bool Fit_height_offset = false)
    : ImageGroundConnection(D, Img, Img_mb, Title, Img_mask, Ground_mask),
      rsm_(R)
  {
    add_object(rsm_);
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override;
  void image_coordinate_extended(const GroundCoordinate& Gc,
                                 ImageCoordinate& Res,
                                 bool& Success) const override;
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override;
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override;
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    return rsm_->image_coordinate_jac_parm(Gc);
  }

  void print(std::ostream& Os) const override;
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override;
  int number_line() const override;
  int number_sample() const override;

  //-----------------------------------------------------------------------
  /// RSM that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<Rsm>& rsm() const { return rsm_; }

  blitz::Array<double, 1> parameter() const override
  {
    return WithParameterNested::parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    WithParameterNested::parameter(Parm);
    notify_change();
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return WithParameterNested::parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    WithParameterNested::parameter_with_derivative(Parm);
    notify_change();
  }
protected:
  RsmImageGroundConnection() = default;
private:
  std::shared_ptr<Rsm> rsm_;
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};

}
GEOCAL_EXPORT_KEY(RsmImageGroundConnection);
