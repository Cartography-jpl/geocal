#pragma once
#include "image_to_image_match.h"
#include "image_coordinate.h"
#include "image_matcher.h"

namespace GeoCal {
/****************************************************************/ /**
   This is an ImageToImageMatch that takes two image ground
   connections along with a MapInfo to project to. The data is matched
   at the surface, although the results are reported in image
   coordinates.

   The MapInfo is used to get the resolution and map projection, the
   actual coverage isn't important (e.g., the ulc and lrc). We make
   sure that the coverage works over the full image.

   Depending on your application, we can do the map projection only
   where we need an image patch for matching, or you can supply the
   full surface image.

   If you are collecting tiepoints over a large image, you usually
   want to do the map projection on the fly as needed, since we
   typically only map project a small part of the image.

   In some cases, you may be doing lots of points or simply already
   have the data map projected. In those cases, you can pass the
   RasterImage in. These should be map projected, with a MapInfo
   (e.g., geotiff label or whatever in the data).

   Thread safety: marked thread safe (GEOCAL_THREAD_SAFE), so match()
   can be called from several threads at once if the connections, the
   surface images and the matcher can.
*******************************************************************/

class SurfaceImageToImageMatch : public ImageToImageMatch {
public:
  GEOCAL_THREAD_SAFE(SurfaceImageToImageMatch)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageToImageMatch::thread_safety_members(Res);
    thread_safety_add(Res, igc1);
    thread_safety_add(Res, igc2);
    thread_safety_add(Res, matcher_);
    thread_safety_add(Res, simg1);
    thread_safety_add(Res, simg2);
  }
  SurfaceImageToImageMatch(const std::shared_ptr<ImageGroundConnection>& Igc1,
                           const std::shared_ptr<ImageGroundConnection>& Igc2,
                           const MapInfo& Map_info,
                           const std::shared_ptr<ImageMatcher>& Matcher,
                           int Grid_spacing = 1);
  SurfaceImageToImageMatch(const std::shared_ptr<ImageGroundConnection>& Igc1,
                           const std::shared_ptr<RasterImage>& Surface_image1,
                           const std::shared_ptr<ImageGroundConnection>& Igc2,
                           const std::shared_ptr<RasterImage>& Surface_image2,
                           const std::shared_ptr<ImageMatcher>& Matcher);
  void match(const ImageCoordinate& Ic1, ImageCoordinate& Ic2,
             double& Line_sigma, double& Sample_sigma, bool& Success,
             int* Diagnostic = nullptr) const override;
  void print(std::ostream& Os) const override
  {
    Os << "SurfaceImageToImageMatch\n";
  }

  void match_surf(const GroundCoordinate& Gc, ImageCoordinate& Ic1,
                  ImageCoordinate& Ic2, double& Line_sigma,
                  double& Sample_sigma, bool& Success,
                  int* Diagnostic = nullptr) const;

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

  //-----------------------------------------------------------------------
  /// Indicate if we are doing the map projection on demand, or if we
  /// already have the data map projected.
  //-----------------------------------------------------------------------

  bool map_project_on_demand() const { return map_project_on_demand_; }

  //-----------------------------------------------------------------------
  /// Surface projected image 1.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RasterImage>& surface_image1() const { return simg1; }

  //-----------------------------------------------------------------------
  /// Surface projected image 2.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RasterImage>& surface_image2() const { return simg2; }

private:
  std::shared_ptr<ImageGroundConnection> igc1, igc2;
  std::shared_ptr<ImageMatcher> matcher_;
  bool map_project_on_demand_{};
  std::shared_ptr<RasterImage> simg1, simg2;
  // How many image pixels go into a surface pixel. Used to scale line
  // and sample sigma in image matcher.
  double pix_fact{};
  SurfaceImageToImageMatch() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(SurfaceImageToImageMatch);
