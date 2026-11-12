#ifndef SIMPLE_DEM_H
#define SIMPLE_DEM_H
#include "dem.h"
#include "geodetic.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a simple implementation of a Dem, intended primarily for use
  during testing. It find the height of a given point above the reference
  ellipsoid + fixed height, in the given coordinates.
*******************************************************************/

template<class G> class SimpleDemT : public Dem {
public:
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  explicit SimpleDemT(double H = 0) : h_(H) {}

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~SimpleDemT() override = default;

  //-----------------------------------------------------------------------
  /// Return height of surface above/below the reference surface (e.g.,
  /// WGS-84 for the earth). Positive means above, negative below. This is
  /// in meters.
  //-----------------------------------------------------------------------

  double
  height_reference_surface(const GroundCoordinate& UNUSED(Gp)) const override
  {
    return h_;
  }

  //-----------------------------------------------------------------------
  /// Return distance to surface directly above/below the given point.
  /// Distance is in meters. Positive means Gp is above the surface,
  /// negative means below.
  //-----------------------------------------------------------------------

  double distance_to_surface(const GroundCoordinate& Gp) const override
  {
    return Gp.height_reference_surface() - h_;
  }

  void height_range([[maybe_unused]] const GroundCoordinate& Ulc,
                    [[maybe_unused]] const GroundCoordinate& Lrc, double& Min_h,
                    double& Max_h, double H_pad = 10.0) const override
  {
    Min_h = h_ - H_pad;
    Max_h = h_ + H_pad;
  }
  boost::shared_ptr<GroundCoordinate>
  surface_point(const GroundCoordinate& Gp) const override
  {
    G g(Gp);
    return boost::shared_ptr<GroundCoordinate>(
        new G(g.latitude(), g.longitude(), h_));
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "Simple Dem, height " << h_ << "m \n";
  }

  //-----------------------------------------------------------------------
  /// Return height value used by this object.
  //-----------------------------------------------------------------------

  double h() const { return h_; }

  //-----------------------------------------------------------------------
  /// Set height value used by this object.
  //-----------------------------------------------------------------------

  void h(double Hnew) { h_ = Hnew; }
private:
  double h_;
  GEOCAL_SERIALIZABLE();
};

//-----------------------------------------------------------------------
/// SimpleDem for WGS84. Note that we should probably call this
/// "SimpleDemWgs84", and the template SimpleDem. But historically we
/// only had SimpleDem based on WGS84, and there is a lot of code that uses
/// this name. So we settle on leaving this in place.
//-----------------------------------------------------------------------
using SimpleDem = SimpleDemT<Geodetic>;
}

GEOCAL_EXPORT_KEY(SimpleDem);
#endif
