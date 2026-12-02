#pragma once
#include "calc_raster.h"
#include "geometric_model.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a simple adapter that applies a geometric model to an
  underlying image.

  This purpose of this kind of a class is to resample an image in
  such a way that it matches a first image (so for sample image 2 is
  image 1 rotated a bit and scaled - we apply the opposite to have
  image 2 match image 1).

  A GeometricModel isn't observable, so this doesn't follow a change
  of the model (a fit with new tie points, say): the values computed
  before stay in the cache. Call clear_cache() after changing the
  model, or make a new GeometricModelImage (the same rule as the
  connection wrappers, see OffsetImageGroundConnection).
*******************************************************************/

class GeometricModelImage : public CalcRaster {
public:
  enum interpolation_type { BILINEAR, NEAREST_NEIGHBOR };

  //-----------------------------------------------------------------------
  /// Constructor. This takes underlying data, and a geometric model to
  /// use to resample it.
  ///
  /// Because we fill in data outside of the original image with O's
  /// this image can be any size. So the size desired needs to be passed
  /// in.
  //-----------------------------------------------------------------------

  GeometricModelImage(const std::shared_ptr<RasterImage>& Data,
                      const std::shared_ptr<GeometricModel>& Geom_model,
                      int Number_line, int Number_sample,
                      double Fill_value = 0.0,
                      interpolation_type Interpolation_type = BILINEAR)
    : CalcRaster(Number_line, Number_sample), fill_value_(Fill_value),
      itype_(Interpolation_type), raw_data_(Data), model(Geom_model)
  {
  }
  void print(std::ostream& Os) const override;
  interpolation_type itype() const { return itype_; }
  double fill_value() const { return fill_value_; }
  const std::shared_ptr<RasterImage>& raw_data() const { return raw_data_; }
  const std::shared_ptr<GeometricModel>& geometric_model() const
  {
    return model;
  }
  blitz::Array<double, 2> interpolate(double Line, double Sample,
                                      int Number_line, int Number_sample,
                                      double Fill_value = 0.0) const override;
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
  GeometricModelImage() = default;
private:
  double fill_value_{};
  interpolation_type itype_ = BILINEAR;
  std::shared_ptr<RasterImage> raw_data_;
  std::shared_ptr<GeometricModel> model;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(GeometricModelImage);
