#include "geometric_model_image.h"
#include "ostream_pad.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GeometricModelImage::serialize(Archive& ar,
                                    [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRaster) & GEOCAL_NVP_(fill_value) &
      GEOCAL_NVP_(itype) & GEOCAL_NVP_(raw_data) & GEOCAL_NVP(model);
}

GEOCAL_IMPLEMENT(GeometricModelImage);
#endif

// Print to stream.
void GeometricModelImage::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "GeometricModelImage\n"
     << "  number line: " << number_line() << "\n"
     << "  number sample: " << number_sample() << "\n"
     << "  geometric model:\n";
  opad << *model << "\n";
  opad.strict_sync();
  Os << "  underlying raster: \n";
  opad << *raw_data_ << "\n";
  opad.strict_sync();
}

blitz::Array<double, 2>
GeometricModelImage::interpolate(double Line, double Sample, int Number_line,
                                 int Number_sample, double Fill_value) const
{
  blitz::Array<double, 2> res(Number_line, Number_sample);
  // The data's reads for this call, in this thread (RasterImage::Reader).
  const std::unique_ptr<RasterImage::Reader> rd = raw_data_->reader();
  for(int i = 0; i < res.rows(); ++i)
    for(int j = 0; j < res.cols(); ++j) {
      // This is 1 based. We need to sort this out, but temporarily
      // just convert.
      ImageCoordinate ic = model->original_image_coordinate(
          ImageCoordinate(i + Line + 1, j + Sample + 1));
      ic.line -= 1;
      ic.sample -= 1;
      if(itype_ == BILINEAR) {
        if(!pixel_area_contains(ic.line, ic.sample, raw_data_->number_line(),
                                raw_data_->number_sample()))
          res(i, j) = Fill_value;
        else
          res(i, j) = rd->unchecked_interpolate(
              clamp_to_centres(ic.line, raw_data_->number_line()),
              clamp_to_centres(ic.sample, raw_data_->number_sample()));
      } else if(itype_ == NEAREST_NEIGHBOR) {
        int ln = static_cast<int>(floor(ic.line + 0.5));
        int smp = static_cast<int>(floor(ic.sample + 0.5));
        if(ln < 0 || ln >= raw_data_->number_line() || smp < 0 ||
           smp >= raw_data_->number_sample())
          res(i, j) = Fill_value;
        else
          res(i, j) = rd->unchecked_read_double(ln, smp);
      } else
        throw Exception("Unknown itype_");
    }
  return res;
}

// See base class for description
void GeometricModelImage::calc(int Lstart, int Sstart,
                               blitz::Array<double, 2>& Res) const
{
  // The data's reads for this call, in this thread (RasterImage::Reader).
  const std::unique_ptr<RasterImage::Reader> rd = raw_data_->reader();
  for(int i = 0; i < Res.rows(); ++i)
    for(int j = 0; j < Res.cols(); ++j) {
      ImageCoordinate ic = model->original_image_coordinate(
          ImageCoordinate(i + Lstart, j + Sstart));
      if(itype_ == BILINEAR) {
        if(!pixel_area_contains(ic.line, ic.sample, raw_data_->number_line(),
                                raw_data_->number_sample()))
          Res(i, j) = fill_value_;
        else
          Res(i, j) = rd->unchecked_interpolate(
              clamp_to_centres(ic.line, raw_data_->number_line()),
              clamp_to_centres(ic.sample, raw_data_->number_sample()));
      } else if(itype_ == NEAREST_NEIGHBOR) {
        int ln = static_cast<int>(floor(ic.line + 0.5));
        int smp = static_cast<int>(floor(ic.sample + 0.5));
        if(ln < 0 || ln >= raw_data_->number_line() || smp < 0 ||
           smp >= raw_data_->number_sample())
          Res(i, j) = fill_value_;
        else
          Res(i, j) = rd->unchecked_read_double(ln, smp);
      } else
        throw Exception("Unknown itype_");
    }
}
