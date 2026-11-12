#ifndef RASTER_IMAGE_MULTI_BAND_VARIABLE_H
#define RASTER_IMAGE_MULTI_BAND_VARIABLE_H
#include "raster_image_multi_band.h"
#include <boost/shared_ptr.hpp>

namespace GeoCal {
/****************************************************************/ /**
  A common implementation of RasterImageMultiBand is to just store a
  vector of RasterImage. This class gives the common behavior.
*******************************************************************/

class RasterImageMultiBandVariable : public RasterImageMultiBand {
public:
  RasterImageMultiBandVariable() = default;
  explicit RasterImageMultiBandVariable(
      const std::vector<boost::shared_ptr<RasterImage>>& Raster_image)
    : raster_image_(Raster_image)
  {
  }
  void add_raster_image(const boost::shared_ptr<RasterImage>& Ri)
  {
    raster_image_.push_back(Ri);
  }
  ~RasterImageMultiBandVariable() override = default;
  int number_band() const override
  {
    return static_cast<int>(raster_image_.size());
  }
  const RasterImage& raster_image(int band) const override
  {
    range_check(band, 0, number_band());
    return *(raster_image_[band]);
  }
  RasterImage& raster_image(int band) override
  {
    range_check(band, 0, number_band());
    return *(raster_image_[band]);
  }
  boost::shared_ptr<RasterImage> raster_image_ptr(int band) const override
  {
    range_check(band, 0, number_band());
    return raster_image_[band];
  }
  void print(std::ostream& Os) const override
  {
    Os << "RasterImageMultiBandVariable";
  }
protected:
  std::vector<boost::shared_ptr<RasterImage>> raster_image_;
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(RasterImageMultiBandVariable);

#endif
