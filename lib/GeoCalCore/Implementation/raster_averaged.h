#pragma once
#include "calc_raster.h"
#include "calc_raster_multi_band.h"
#include "image_ground_connection.h"

namespace GeoCal {
/****************************************************************/ /**
  This averages a higher resolution RasterImage into a lower
  resolution one.

  The data is a straight average of a given number of pixels in the
  line and sample direction of the full resolution data.

  Typically the pixel averaging factor doesn't exactly divide the
  number of lines and samples of the full resolution data. We just
  trim the data to the largest low resolution pixel that completely
  fits in the higher resolution data.

  This class calculates the average on the fly. Sometimes this is what
  you want, but if you are going to be using the resulting data a few
  times, you may want to use a MemoryRasterImage to generate a copy
  once and keep it in memory.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class RasterAveraged : public CalcRaster {
public:
  // Thread safe when the image it averages is.
  GEOCAL_THREAD_SAFE(RasterAveraged)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    CalcRaster::thread_safety_members(Res);
    thread_safety_add(Res, raw_data_);
  }
  RasterAveraged(const std::shared_ptr<RasterImage>& Data,
                 int Number_line_per_pixel, int Number_sample_per_pixel,
                 bool Ignore_zero = false);

  //-----------------------------------------------------------------------
  /// High resolution image that this object is based on.
  //-----------------------------------------------------------------------

  const RasterImage& high_resolution_image() const { return *raw_data_; }

  //-----------------------------------------------------------------------
  /// Pointer to high resolution image that this object is based on.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RasterImage>& high_resolution_image_ptr() const
  {
    return raw_data_;
  }

  //-----------------------------------------------------------------------
  /// Number of lines of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_line_per_pixel() const { return number_line_per_pixel_; }

  //-----------------------------------------------------------------------
  /// Number of samples of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_sample_per_pixel() const { return number_sample_per_pixel_; }

  //-----------------------------------------------------------------------
  /// If true, we ignore zeros when calculating the average.
  //-----------------------------------------------------------------------

  bool ignore_zero() const { return ignore_zero_; }
  void print(std::ostream& Os) const override;
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
  RasterAveraged() = default;
private:
  std::shared_ptr<RasterImage> raw_data_;
  bool ignore_zero_{};
  int number_line_per_pixel_{};
  int number_sample_per_pixel_{};
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This averages a higher resolution RasterImageMultiBand into a lower
  resolution one.

  The data is a straight average of a given number of pixels in the
  line and sample direction of the full resolution data.

  Typically the pixel averaging factor doesn't exactly divide the
  number of lines and samples of the full resolution data. We just
  trim the data to the largest low resolution pixel that completely
  fits in the higher resolution data.

  This class calculates the average on the fly. Sometimes this is what
  you want, but if you are going to be using the resulting data a few
  times, you may want to use a MemoryRasterImage to generate a copy
  once and keep it in memory.
*******************************************************************/

class RasterAveragedMultiBand : public CalcRasterMultiBand {
public:
  RasterAveragedMultiBand(const std::shared_ptr<RasterImageMultiBand>& Data,
                          int Number_line_per_pixel,
                          int Number_sample_per_pixel,
                          bool Ignore_zero = false);

  //-----------------------------------------------------------------------
  /// High resolution image that this object is based on.
  //-----------------------------------------------------------------------

  const RasterImageMultiBand& high_resolution_image() const
  {
    return *raw_data_;
  }

  //-----------------------------------------------------------------------
  /// Pointer to high resolution image that this object is based on.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RasterImageMultiBand>& high_resolution_image_ptr() const
  {
    return raw_data_;
  }

  //-----------------------------------------------------------------------
  /// Number of lines of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_line_per_pixel() const { return number_line_per_pixel_; }

  //-----------------------------------------------------------------------
  /// Number of samples of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_sample_per_pixel() const { return number_sample_per_pixel_; }

  //-----------------------------------------------------------------------
  /// If true, we ignore zeros when calculating the average.
  //-----------------------------------------------------------------------

  bool ignore_zero() const { return ignore_zero_; }
  void print(std::ostream& Os) const override;
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 3>& Res) const override;
  RasterAveragedMultiBand() = default;
private:
  std::shared_ptr<RasterImageMultiBand> raw_data_;
  bool ignore_zero_{};
  int number_line_per_pixel_{};
  int number_sample_per_pixel_{};
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Take an existing image mask, and averages it like RasterAveraged.
  We mask a point if any of the points that make it up are masked.
  This does the calculation on fly.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class ImageMaskAveraged : public ImageMask {
public:
  GEOCAL_THREAD_SAFE(ImageMaskAveraged)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageMask::thread_safety_members(Res);
    thread_safety_add(Res, data_);
  }
  ImageMaskAveraged(const std::shared_ptr<ImageMask>& Data,
                    int Number_line_per_pixel, int Number_sample_per_pixel)
    : data_(Data), number_line_per_pixel_(Number_line_per_pixel),
      number_sample_per_pixel_(Number_sample_per_pixel)
  {
  }

  //-----------------------------------------------------------------------
  /// High resolution image mask that this object is based on.
  //-----------------------------------------------------------------------

  const ImageMask& high_resolution_image_mask() const { return *data_; }

  //-----------------------------------------------------------------------
  /// Pointer to high resolution image mask that this object is based on.
  //-----------------------------------------------------------------------

  const std::shared_ptr<ImageMask>& high_resolution_image_mask_ptr() const
  {
    return data_;
  }

  //-----------------------------------------------------------------------
  /// Number of lines of high resolution data per pixel of this lower
  /// resolution ImageMatch
  //-----------------------------------------------------------------------

  int number_line_per_pixel() const { return number_line_per_pixel_; }

  //-----------------------------------------------------------------------
  /// Number of samples of high resolution data per pixel of this lower
  /// resolution ImageMask
  //-----------------------------------------------------------------------

  int number_sample_per_pixel() const { return number_sample_per_pixel_; }

  bool mask(int Line, int Sample) const override;
  bool area_any_masked(int Line, int Sample, int Number_line,
                       int Number_sample) const override;
  void print(std::ostream& Os) const override;
protected:
  ImageMaskAveraged() = default;
private:
  std::shared_ptr<ImageMask> data_;
  int number_line_per_pixel_{};
  int number_sample_per_pixel_{};
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This takes an existing ImageGroundConnection and it averages the
  raster image, accounting for this in the ground/image
  calculation. You can either have the image averaged on the fly, or
  have it done once and kept in memory.

  It observes the connection it averages, and passes its changes on.
  Our DEM, image and masks are set up from that connection's when we
  are made; a change of its DEM or image later doesn't change ours.

  The DEM: a wrapper takes the DEM of the connection it wraps when it is
  made, and keeps its own after that (finding 31). Set a new DEM on the
  wrapper (its dem setter), not on the connection inside, which the
  wrapper's ground_coordinate doesn't use. The other changes of the
  wrapped connection (orbit, camera, parameters) are passed on.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class AveragedImageGroundConnection : public virtual ImageGroundConnection,
                                      public Observer<ImageGroundConnection> {
public:
  // Forwards to the image ground connection it averages, whose image
  // and mask it reads through RasterAveraged and ImageMaskAveraged.
  GEOCAL_THREAD_SAFE(AveragedImageGroundConnection)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageGroundConnection::thread_safety_members(Res);
    thread_safety_add(Res, ig_);
  }
  AveragedImageGroundConnection(
      const std::shared_ptr<ImageGroundConnection>& Igc,
      int Number_line_per_pixel, int Number_sample_per_pixel,
      bool In_memory = false, bool Ignore_zero = false);

  //-----------------------------------------------------------------------
  /// Number of lines of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_line_per_pixel() const { return number_line_per_pixel_; }

  //-----------------------------------------------------------------------
  /// Number of samples of high resolution data per pixel of this lower
  /// resolution RasterImage.
  //-----------------------------------------------------------------------

  int number_sample_per_pixel() const { return number_sample_per_pixel_; }

  //-----------------------------------------------------------------------
  /// If true, we ignore zeros when calculating the average.
  //-----------------------------------------------------------------------

  bool ignore_zero() const { return ignore_zero_; }

  //-----------------------------------------------------------------------
  /// If true, calculation done once and is in memory.
  //-----------------------------------------------------------------------

  bool in_memory() const { return in_memory_; }

  //-----------------------------------------------------------------------
  /// Underlying ImageGroundConnection.
  //-----------------------------------------------------------------------

  std::shared_ptr<ImageGroundConnection>
  original_image_ground_connection() const
  {
    return ig_;
  }
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The connection we average changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update(
      [[maybe_unused]] const ImageGroundConnection& Observed_object) override
  {
    notify_change();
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
  /// The size of our (averaged) image, or with no image the size of the
  /// original connection averaged, as RasterAveraged sizes it.
  //-----------------------------------------------------------------------

  int number_line() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_line();
    return ig_->number_line() / number_line_per_pixel_;
  }
  int number_sample() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_sample();
    return ig_->number_sample() / number_sample_per_pixel_;
  }

  //-----------------------------------------------------------------------
  /// The time of the original image at the center of our (averaged)
  /// pixel.
  //-----------------------------------------------------------------------

  bool has_time() const override { return ig_->has_time(); }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) * number_line_per_pixel_ - 0.5,
                        (Ic.sample + 0.5) * number_sample_per_pixel_ - 0.5);
    return ig_->pixel_time(ic2);
  }

  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) * number_line_per_pixel_ - 0.5,
                        (Ic.sample + 0.5) * number_sample_per_pixel_ - 0.5);
    return ig_->cf_look_vector(ic2, Lv, P);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) * number_line_per_pixel_ - 0.5,
                        (Ic.sample + 0.5) * number_sample_per_pixel_ - 0.5);
    return ig_->ground_coordinate_dem(ic2, D);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    ImageCoordinate ic2((Ic.line + 0.5) * number_line_per_pixel_ - 0.5,
                        (Ic.sample + 0.5) * number_sample_per_pixel_ - 0.5);
    return ig_->ground_coordinate_approx_height(ic2, H);
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    ImageCoordinate ic = ig_->image_coordinate(Gc);
    ic.line = (ic.line + 0.5) / number_line_per_pixel_ - 0.5;
    ic.sample = (ic.sample + 0.5) / number_sample_per_pixel_ - 0.5;
    return ic;
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ig_->image_coordinate_with_status(Gc, Res, Success);
    if(Success) {
      Res.line = (Res.line + 0.5) / number_line_per_pixel_ - 0.5;
      Res.sample = (Res.sample + 0.5) / number_sample_per_pixel_ - 0.5;
    }
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override
  {
    blitz::Array<double, 2> res = ig_->image_coordinate_jac_cf(Gc);
    res(0, blitz::Range::all()) /= number_line_per_pixel_;
    res(1, blitz::Range::all()) /= number_sample_per_pixel_;
    return res;
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    blitz::Array<double, 2> res = ig_->image_coordinate_jac_parm(Gc);
    res(0, blitz::Range::all()) /= number_line_per_pixel_;
    res(1, blitz::Range::all()) /= number_sample_per_pixel_;
    return res;
  }
protected:
  AveragedImageGroundConnection() = default;
private:
  void init();
  std::shared_ptr<ImageGroundConnection> ig_;
  int number_line_per_pixel_{};
  int number_sample_per_pixel_{};
  bool in_memory_{};
  bool ignore_zero_{};
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(RasterAveraged);
GEOCAL_EXPORT_KEY(RasterAveragedMultiBand);
GEOCAL_EXPORT_KEY(ImageMaskAveraged);
GEOCAL_EXPORT_KEY(AveragedImageGroundConnection);
GEOCAL_CLASS_VERSION(AveragedImageGroundConnection, 1);
