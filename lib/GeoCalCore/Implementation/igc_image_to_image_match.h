#pragma once
#include "image_to_image_match.h"
#include "image_coordinate.h"
#include "image_matcher.h"
#include "printable.h"

namespace GeoCal {
/****************************************************************/ /**
  ImageToImageMatch where the images and prediction comes from
  ImageGroundConnection objects.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE), so match()
  can be called from several threads at once if the connections and the
  matcher can.
*******************************************************************/

class IgcImageToImageMatch : public ImageToImageMatch {
public:
  GEOCAL_THREAD_SAFE(IgcImageToImageMatch)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageToImageMatch::thread_safety_members(Res);
    thread_safety_add(Res, igc1);
    thread_safety_add(Res, igc2);
    thread_safety_add(Res, matcher_);
  }
  IgcImageToImageMatch(const std::shared_ptr<ImageGroundConnection>& Igc1,
                       const std::shared_ptr<ImageGroundConnection>& Igc2,
                       const std::shared_ptr<ImageMatcher>& Matcher)
    : igc1(Igc1), igc2(Igc2), matcher_(Matcher)
  {
  }
  enum Diagnostic { IMAGE_MASKED = 1, IMAGE_COOR_FAILED = 11 };
  void match(const ImageCoordinate& Ic1, ImageCoordinate& Ic2,
             double& Line_sigma, double& Sample_sigma, bool& Success,
             int* Diagnostic_code = nullptr) const override;
  void print(std::ostream& Os) const override
  {
    Os << "IgcImageToImageMatcher";
  }

  //-----------------------------------------------------------------------
  /// ImageGroundConnection for image 1.
  //-----------------------------------------------------------------------

  const std::shared_ptr<ImageGroundConnection>& image_ground_connection1() const
  {
    return igc1;
  }

  //-----------------------------------------------------------------------
  /// ImageGroundConnection for image 2.
  //-----------------------------------------------------------------------

  const std::shared_ptr<ImageGroundConnection>& image_ground_connection2() const
  {
    return igc2;
  }

  //-----------------------------------------------------------------------
  /// Matcher we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<ImageMatcher>& matcher() const { return matcher_; }
private:
  std::shared_ptr<ImageGroundConnection> igc1, igc2;
  std::shared_ptr<ImageMatcher> matcher_;
};
}
