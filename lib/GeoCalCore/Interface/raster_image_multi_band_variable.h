#pragma once
#include "raster_image_multi_band.h"
#include <memory>

namespace GeoCal {
/****************************************************************/ /**
  A common implementation of RasterImageMultiBand is to just store a
  vector of RasterImage. This class gives the common behavior.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class RasterImageMultiBandVariable : public RasterImageMultiBand {
public:
  GEOCAL_THREAD_SAFE(RasterImageMultiBandVariable)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    for(const auto& r : raster_image_)
      thread_safety_add(Res, r);
  }
  RasterImageMultiBandVariable() = default;
  explicit RasterImageMultiBandVariable(
      const std::vector<std::shared_ptr<RasterImage>>& Raster_image)
    : raster_image_(Raster_image)
  {
  }
  void add_raster_image(const std::shared_ptr<RasterImage>& Ri)
  {
    raster_image_.push_back(Ri);
  }
  int number_band() const override
  {
    return static_cast<int>(raster_image_.size());
  }
  const RasterImage& raster_image(int band) const override
  {
    range_check(band, 0, number_band());
    return *(raster_image_[static_cast<std::size_t>(band)]);
  }
  RasterImage& raster_image(int band) override
  {
    range_check(band, 0, number_band());
    return *(raster_image_[static_cast<std::size_t>(band)]);
  }
  std::shared_ptr<RasterImage> raster_image_ptr(int band) const override
  {
    range_check(band, 0, number_band());
    return raster_image_[static_cast<std::size_t>(band)];
  }
  void print(std::ostream& Os) const override
  {
    Os << "RasterImageMultiBandVariable";
  }
protected:
  std::vector<std::shared_ptr<RasterImage>> raster_image_;
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(RasterImageMultiBandVariable);
