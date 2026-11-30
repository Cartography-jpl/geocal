#pragma once
#include "image_ground_connection.h"
#include "geocal_rpc.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a ImageGroundConnection where the connection is made by a
  Rpc.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE). The const
  functions only read the Rpc, so they can be called from several
  threads at once if the DEM, image and masks can. The non-const ones
  (the parameter setters, rpc() for writing) need exclusive use.

  A parameter change notifies the observers (see
  ImageGroundConnection). A change of the Rpc in place, through rpc()
  or rpc_ptr(), isn't seen: call notify_change() after it.
*******************************************************************/

class RpcImageGroundConnection : virtual public ImageGroundConnection {
public:
  GEOCAL_THREAD_SAFE(RpcImageGroundConnection)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageGroundConnection::thread_safety_members(Res);
    thread_safety_add(Res, rpc_);
  }
  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RpcImageGroundConnection(
      const Rpc& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>(),
      bool Fit_height_offset = false)

    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            Title, Img_mask, Ground_mask),
      rpc_(new Rpc(R)), fit_height_offset_(Fit_height_offset)
  {
  }

  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RpcImageGroundConnection(
      const Rpc& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>(),
      bool Fit_height_offset = false)
    : ImageGroundConnection(D, std::shared_ptr<RasterImage>(), Img_mb, Title,
                            Img_mask, Ground_mask),
      rpc_(new Rpc(R)), fit_height_offset_(Fit_height_offset)
  {
  }

  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  RpcImageGroundConnection(
      const Rpc& R, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title = "Image",
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>(),
      bool Fit_height_offset = false)
    : ImageGroundConnection(D, Img, Img_mb, Title, Img_mask, Ground_mask),
      rpc_(new Rpc(R)), fit_height_offset_(Fit_height_offset)
  {
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    return rpc_->ground_coordinate(Ic, D);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    return rpc_->ground_coordinate(Ic, H);
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    return rpc_->image_coordinate(Gc);
  }
  void print(std::ostream& Os) const override
  {
    Os << "RpcImageGroundConnection" << "\n"
       << "  Rpc: \n"
       << *rpc_ << "\n";
  }

  blitz::Array<double, 1> parameter() const override;
  void parameter(const blitz::Array<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override;
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override;
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override;

  //-----------------------------------------------------------------------
  /// In addition to the RPC parameters marked as being fitted for, add
  /// the RPC height_offset to the list of parameters. This allows for
  /// errors is the height to be corrected for, e.g. WV-2 has the wrong
  /// altitude. Note that in general the height_offset won't be an
  /// integer. It is the convention of NITF that the height_offset is
  /// always an exact integer. If you fit for this, you should either
  /// not store this as a NITF, or regenerate the RPC to match this by
  /// for example a call to Rpc::generate_rpc.
  //-----------------------------------------------------------------------

  void fit_height_offset(bool Fit_height_offset)
  {
    fit_height_offset_ = Fit_height_offset;
  }

  //-----------------------------------------------------------------------
  /// If true, we are fitting for the height offset. See the note in
  /// setting fit_height_offset on issues with storing the RPC in NITF
  /// if you fit for height offset.
  //-----------------------------------------------------------------------

  bool fit_height_offset() const { return fit_height_offset_; }

  //-----------------------------------------------------------------------
  /// RPC that we are using
  //-----------------------------------------------------------------------
  const Rpc& rpc() const { return *rpc_; }

  //-----------------------------------------------------------------------
  /// RPC that we are using
  //-----------------------------------------------------------------------
  Rpc& rpc() { return *rpc_; }

  std::shared_ptr<Rpc> rpc_ptr() const { return rpc_; }
protected:
  RpcImageGroundConnection() = default;
private:
  std::shared_ptr<Rpc> rpc_;
  bool fit_height_offset_{};
  GEOCAL_SERIALIZABLE();
};

}
GEOCAL_EXPORT_KEY(RpcImageGroundConnection);
