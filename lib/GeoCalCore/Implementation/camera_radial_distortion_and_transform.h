#pragma once
#include "camera_radial_distortion.h"
#include "blitz_shape_check.h"
#include <utility>

namespace GeoCal {
/****************************************************************/ /**
  This is a CameraRadialDistortion, with the addition of a supplied 
  transform. This is the form of the HiRISE camera. I'm not sure how
  general this is, perhaps this should just be called HiRISE.
*******************************************************************/
class CameraRadialDistortionAndTransform : public CameraRadialDistortion {
public:
  CameraRadialDistortionAndTransform(
      const boost::math::quaternion<double>& Frame_to_sc_q,
      const blitz::Array<double, 1>& K_distort, double Number_line,
      double Number_sample, double Line_pitch, double Sample_pitch,
      double Focal_length, int Bin_mode, const blitz::Array<double, 1>& Ccd_off,
      const blitz::Array<double, 1>& Ccd_cen,
      const blitz::Array<double, 1>& T_off, const blitz::Array<double, 2>& T_m,
      const blitz::Array<double, 1>& Tinv_off,
      const blitz::Array<double, 2>& Tinv_m)
    : CameraRadialDistortion(
          Frame_to_sc_q, K_distort, Number_line, Number_sample, Line_pitch,
          Sample_pitch, Focal_length,
          FrameCoordinate(Number_line / 2, Number_sample / 2)),
      bin_mode_(Bin_mode), ccd_off_(Ccd_off.copy()), ccd_cen_(Ccd_cen.copy()),
      t_off_(T_off.copy()), tinv_off_(Tinv_off.copy()), t_m_(T_m.copy()),
      tinv_m_(Tinv_m.copy())
  {
    check_shape(Ccd_off, "Ccd_off");
    check_shape(Ccd_cen, "Ccd_cen");
    check_shape(T_off, "T_off");
    check_shape(Tinv_off, "Tinv_off");
    check_shape(T_m, "T_m");
    check_shape(Tinv_m, "Tinv_m");
    check_bin_mode(Bin_mode);
  }

  int bin_mode() const { return bin_mode_; }
  void bin_mode(int V)
  {
    check_bin_mode(V);
    bin_mode_ = V;
  }

  const blitz::Array<double, 1>& ccd_off() const { return ccd_off_; }
  void ccd_off(const blitz::Array<double, 1>& V)
  {
    same_shape_check(ccd_off_, V);
    ccd_off_ = V;
  }

  void ccd_cen(const blitz::Array<double, 1>& V)
  {
    same_shape_check(ccd_cen_, V);
    ccd_cen_ = V;
  }
  const blitz::Array<double, 1>& ccd_cen() const { return ccd_cen_; }

  const blitz::Array<double, 1>& t_off() const { return t_off_; }
  void t_off(const blitz::Array<double, 1>& V)
  {
    same_shape_check(t_off_, V);
    t_off_ = V;
  }

  const blitz::Array<double, 2>& t_m() const { return t_m_; }
  void t_m(const blitz::Array<double, 2>& V)
  {
    same_shape_check(t_m_, V);
    t_m_ = V;
  }

  const blitz::Array<double, 1>& tinv_off() const { return tinv_off_; }
  void tinv_off(const blitz::Array<double, 1>& V)
  {
    same_shape_check(tinv_off_, V);
    tinv_off_ = V;
  }

  const blitz::Array<double, 2>& tinv_m() const { return tinv_m_; }
  void tinv_m(const blitz::Array<double, 2>& V)
  {
    same_shape_check(tinv_m_, V);
    tinv_m_ = V;
  }

  void print(std::ostream& Os) const override;
  FrameCoordinate focal_plane_to_fc(int Band, double Xfp,
                                    double Yfp) const override;
  FrameCoordinateWithDerivative
  focal_plane_to_fc(int Band, const AutoDerivative<double>& Xfp,
                    const AutoDerivative<double>& Yfp) const override;
  void fc_to_focal_plane(const FrameCoordinate& Fc, int Band, double& Xfp,
                         double& Yfp) const override;
  void fc_to_focal_plane(const FrameCoordinateWithDerivative& Fc, int Band,
                         AutoDerivative<double>& Xfp,
                         AutoDerivative<double>& Yfp) const override;
protected:
  CameraRadialDistortionAndTransform() = default;
private:
  // The offsets are (sample, line) and the transforms 2 x 2: anything
  // else is read past its end.
  static void check_shape(const blitz::Array<double, 1>& V, const char* Name)
  {
    if(V.rows() != 2) {
      Exception e;
      e << "CameraRadialDistortionAndTransform: " << Name
        << " must have 2 elements, not " << V.rows();
      throw e;
    }
  }
  static void check_shape(const blitz::Array<double, 2>& V, const char* Name)
  {
    if(V.rows() != 2 || V.cols() != 2) {
      Exception e;
      e << "CameraRadialDistortionAndTransform: " << Name
        << " must be 2 x 2, not " << V.rows() << " x " << V.cols();
      throw e;
    }
  }
  // The sample is divided by the bin mode.
  static void check_bin_mode(int V)
  {
    if(V < 1) {
      Exception e;
      e << "CameraRadialDistortionAndTransform: Bin_mode must be >= 1, not "
        << V;
      throw e;
    }
  }
  int bin_mode_{};
  blitz::Array<double, 1> ccd_off_, ccd_cen_, t_off_, tinv_off_;
  blitz::Array<double, 2> t_m_, tinv_m_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(CameraRadialDistortionAndTransform);
