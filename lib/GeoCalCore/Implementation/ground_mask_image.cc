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
  int nl = img->number_line();
  int ns = img->number_sample();
  // The pixel convention of RasterImage: the image covers -0.5 to n -
  // 0.5, and the outer half of an edge pixel is the edge pixel's.
  if(!pixel_area_contains(ic.line, ic.sample, nl, ns))
    return outside_is_masked_;
  // Masked if any pixel a bilinear interpolation at the point uses is.
  int i = static_cast<int>(floor(clamp_to_centres(ic.line, nl)));
  int j = static_cast<int>(floor(clamp_to_centres(ic.sample, ns)));
  int i2 = std::min(i + 1, nl - 1);
  int j2 = std::min(j + 1, ns - 1);
  return ((*img)(i, j) == maskv || (*img)(i, j2) == maskv ||
          (*img)(i2, j) == maskv || (*img)(i2, j2) == maskv);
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
  int nl = img->number_line();
  int ns = img->number_sample();
  double lmin = std::min(ic1.line, ic2.line);
  double lmax = std::max(ic1.line, ic2.line);
  double smin = std::min(ic1.sample, ic2.sample);
  double smax = std::max(ic1.sample, ic2.sample);
  // The image covers -0.5 to n - 0.5 (RasterImage's pixel convention).
  // A region all outside is masked if outside is; a region partly outside
  // counts as masked (GroundMask's rule, P16 S15).
  bool all_outside =
      lmax < -0.5 || lmin >= nl - 0.5 || smax < -0.5 || smin >= ns - 0.5;
  if(all_outside)
    return outside_is_masked_;
  if(!pixel_area_contains(lmin, smin, nl, ns) ||
     !pixel_area_contains(lmax, smax, nl, ns))
    return true;
  int i1 = static_cast<int>(floor(clamp_to_centres(lmin, nl)));
  int j1 = static_cast<int>(floor(clamp_to_centres(smin, ns)));
  int i2 = static_cast<int>(ceil(clamp_to_centres(lmax, nl)));
  int j2 = static_cast<int>(ceil(clamp_to_centres(smax, ns)));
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
