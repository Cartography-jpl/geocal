#include "ground_mask_image.h"
#include "ostream_pad.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GroundMaskImage::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(GroundMask);
  GEOCAL_BASE(GroundMaskImage, GroundMask);
  ar& GEOCAL_NVP(img) & GEOCAL_NVP(maskv) & GEOCAL_NVP_(outside_is_masked);
}

GEOCAL_IMPLEMENT(GroundMaskImage);
#endif

//-----------------------------------------------------------------------
/// Indicate if a particular point is masked. If true, the point is
/// masked and should not be used in processing (e.g., don't do image
/// matching)
//-----------------------------------------------------------------------

bool GroundMaskImage::mask(const GroundCoordinate& Gc) const
{
  ImageCoordinate ic = img->coordinate(Gc);
  int i = static_cast<int>(floor(ic.line));
  int j = static_cast<int>(floor(ic.sample));
  if(i < 0 || i + 1 >= img->number_line() || j < 0 ||
     j + 1 >= img->number_sample())
    return outside_is_masked_;
  return ((*img)(i, j) == maskv || (*img)(i, j + 1) == maskv ||
          (*img)(i + 1, j) == maskv || (*img)(i + 1, j + 1) == maskv);
}

//-----------------------------------------------------------------------
/// Indicated if a region is all masked or not. See the discussion in
/// the comments of GroundMask for detailed discussion of the check.
//-----------------------------------------------------------------------

bool GroundMaskImage::region_masked(const GroundCoordinate& Ulc,
                                    const GroundCoordinate& Lrc) const
{
  ImageCoordinate ic1 = img->coordinate(Ulc);
  ImageCoordinate ic2 = img->coordinate(Lrc);
  int i1 = static_cast<int>(floor(std::min(ic1.line, ic2.line)));
  int j1 = static_cast<int>(floor(std::min(ic1.sample, ic2.sample)));
  int i2 = static_cast<int>(ceil(std::max(ic1.line, ic2.line)));
  int j2 = static_cast<int>(ceil(std::max(ic1.sample, ic2.sample)));

  if(i1 < 0 || i2 >= img->number_line() || j1 < 0 || j2 >= img->number_sample())
    return outside_is_masked_;
  return blitz::any((*img).read(i1, j1, (i2 - i1) + 1, (j2 - j1) + 1) == maskv);
}

//-----------------------------------------------------------------------
/// Print to given stream.
//-----------------------------------------------------------------------

void GroundMaskImage::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "Ground Mask image:\n"
     << "  Mask value:        " << maskv << "\n"
     << "  Outside is masked: " << (outside_is_masked_ ? "true" : "false")
     << "\n"
     << "  Map projected image:\n";
  opad << *img << "\n";
  opad.strict_sync();
}
