#pragma once
#include "quaternion_camera.h"
#include <utility>

namespace GeoCal {
/****************************************************************/ /**
  This is a QuaternionCamera where the nonlinearity of the camera is
  described by a radial model 
  
  r^2 = x^2 + y^2
  dr/r = k0 + r^2*(k1 + r^2*k2)
  x_corrected = x - (dr/r)*x
  y_corrected = y - (dr/r)*y

  Note this is similar to but not identical to the Brown-Conrady
  distortion model, see
  https://en.wikipedia.org/wiki/Distortion_(optics). 
  This is a common used by SPICE camera models, among other uses.

  We currently hardcode this to maximum 3rd order in k, we could easily
  generalize this if that ends up being useful.

  Thread safety: the const functions can be called from several
  threads at once. Changing a parameter isn't thread safe.
*******************************************************************/
class CameraRadialDistortion : public QuaternionCamera {
public:
  GEOCAL_THREAD_SAFE(CameraRadialDistortion)
  //-----------------------------------------------------------------------
  /// Create a QuaternionCamera with a radial distortion model given
  /// by kdistort, 1 to 4 coefficients (k0 to k3; the ones not given
  /// are 0). We currently limit kdistort.rows() <= 4, although we
  /// could relax that if it ends up being useful.
  //-----------------------------------------------------------------------

  CameraRadialDistortion(const boost::math::quaternion<double>& Frame_to_sc_q,
                         const blitz::Array<double, 1>& K_distort,
                         double Number_line, double Number_sample,
                         double Line_pitch, double Sample_pitch,
                         double Focal_length,
                         const FrameCoordinate& Principal_point,
                         QuaternionCamera::FrameConvention Frame_convention =
                             QuaternionCamera::LINE_IS_X,
                         QuaternionCamera::FrameDirection Line_direction =
                             QuaternionCamera::INCREASE_IS_POSITIVE,
                         QuaternionCamera::FrameDirection Sample_direction =
                             QuaternionCamera::INCREASE_IS_POSITIVE)
    : QuaternionCamera(Frame_to_sc_q, Number_line, Number_sample, Line_pitch,
                       Sample_pitch, Focal_length, Principal_point,
                       Frame_convention, Line_direction, Sample_direction),
      k_distort_(K_distort.copy())
  {
    check_k_distort();
  }
  CameraRadialDistortion(const boost::math::quaternion<double>& Frame_to_sc_q,
                         const blitz::Array<double, 1>& K_distort,
                         double Number_line, double Number_sample,
                         double Line_pitch, double Sample_pitch,
                         double Focal_length,
                         const FrameCoordinate& Principal_point,
                         QuaternionCamera::FrameConvention Frame_convention,
                         QuaternionCamera::FrameDirection Line_direction,
                         QuaternionCamera::FrameDirection Sample_direction,
                         const blitz::Array<bool, 1>& Parameter_mask)
    : QuaternionCamera(Frame_to_sc_q, Number_line, Number_sample, Line_pitch,
                       Sample_pitch, Focal_length, Principal_point,
                       Frame_convention, Line_direction, Sample_direction,
                       Parameter_mask),
      k_distort_(K_distort.copy())
  {
    check_k_distort();
  }
  void print(std::ostream& Os) const override;
  void dcs_to_focal_plane(int Band, const boost::math::quaternion<double>& Dcs,
                          double& Xfp, double& Yfp) const override;
  void dcs_to_focal_plane(
      int Band, const boost::math::quaternion<AutoDerivative<double>>& Dcs,
      AutoDerivative<double>& Xfp, AutoDerivative<double>& Yfp) const override;
  boost::math::quaternion<double> focal_plane_to_dcs(int Band, double Xfp,
                                                     double Yfp) const override;
  boost::math::quaternion<AutoDerivative<double>>
  focal_plane_to_dcs(int Band, const AutoDerivative<double>& Xfp,
                     const AutoDerivative<double>& Yfp) const override;

  //-----------------------------------------------------------------------
  /// K_distort, used to describe nonlinearity.
  //-----------------------------------------------------------------------

  const blitz::Array<double, 1>& k_distort() const { return k_distort_; }

protected:
  CameraRadialDistortion() = default;
private:
  blitz::Array<double, 1> k_distort_;
  // 1 to 4 coefficients. Bug hunt finding 160: 0, 1 and 2 were accepted
  // here and refused at every use.
  void check_k_distort() const
  {
    if(k_distort_.rows() < 1 || k_distort_.rows() > 4) {
      Exception e;
      e << "CameraRadialDistortion needs 1 to 4 k_distort coefficients, got "
        << k_distort_.rows();
      throw e;
    }
  }
  // The distortion polynomial, for double or AutoDerivative<double> r2
  template<class T> T dr_over_r_calc(const T& r2) const
  {
    if(k_distort_.rows() == 1)
      return T(k_distort_(0));
    if(k_distort_.rows() == 2)
      return k_distort_(0) + r2 * k_distort_(1);
    if(k_distort_.rows() == 3)
      return k_distort_(0) + r2 * (k_distort_(1) + r2 * k_distort_(2));
    if(k_distort_.rows() == 4)
      return k_distort_(0) +
             r2 * (k_distort_(1) + r2 * (k_distort_(2) + r2 * k_distort_(3)));
    throw Exception("Unsupported k_distort_ size");
  }
  // d dr_over_r / d r2
  double dr_over_r_calc_deriv(double r2) const
  {
    if(k_distort_.rows() == 1)
      return 0;
    if(k_distort_.rows() == 2)
      return k_distort_(1);
    if(k_distort_.rows() == 3)
      return k_distort_(1) + 2 * r2 * k_distort_(2);
    if(k_distort_.rows() == 4)
      return k_distort_(1) + r2 * (2 * k_distort_(2) + 3 * r2 * k_distort_(3));
    throw Exception("Unsupported k_distort_ size");
  }
  double dr_over_r_calc_from_x_y(double x, double y) const;
  // The maximum distortion radius, see max_distortion.
  struct MaxDistortion {
    double rp2;       // Undistorted radius squared
    double r2;        // Distorted radius squared
    double dr_over_r; // Distortion there
  };
  MaxDistortion max_distortion() const;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(CameraRadialDistortion);
