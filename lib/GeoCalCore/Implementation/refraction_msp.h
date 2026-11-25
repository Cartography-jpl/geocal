#pragma once
#include "refraction.h"
#include "look_vector.h"

namespace GeoCal {
/****************************************************************/ /**
  This calculates refraction. The algorithm used here is the one the
  MSP library uses.

  Thread safety: the const functions can be called from several
  threads at once.
*******************************************************************/
class RefractionMsp : public Refraction {
public:
  GEOCAL_THREAD_SAFE(RefractionMsp)
  explicit RefractionMsp(double Wavelength_micrometer = 0.6,
                         double Temperature_kelvin = -1,
                         double Pressure_millibar = -1);
  RefractionMsp(const RefractionMsp&) = delete;
  RefractionMsp& operator=(const RefractionMsp&) = delete;
  ~RefractionMsp() override;

  CartesianFixedLookVector
  refraction_calc(const GroundCoordinate& Spacecraft_pos,
                  const GroundCoordinate& Gc_before_correction,
                  bool Forward_calc = true) const;
  CartesianFixedLookVector
  refraction_apply(const GroundCoordinate& Spacecraft_pos,
                   const GroundCoordinate& Gc_no_refraction) const override
  {
    return refraction_calc(Spacecraft_pos, Gc_no_refraction, true);
  }
  CartesianFixedLookVector
  refraction_reverse(const GroundCoordinate& Spacecraft_pos,
                     const GroundCoordinate& Gc_with_refraction) const override
  {
    return refraction_calc(Spacecraft_pos, Gc_with_refraction, false);
  }
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Wavelength, in micrometers.
  //-----------------------------------------------------------------------

  double wavelength() const { return wavelength_; }

  //-----------------------------------------------------------------------
  /// Temperature of ground point, in kelvin. If < 0, the algorithm
  /// calculates a default value.
  //-----------------------------------------------------------------------

  double temperature() const { return temperature_; }

  //-----------------------------------------------------------------------
  /// Pressure of ground point, in millibars. If < 0, the algorithm
  /// calculates a default value.
  //-----------------------------------------------------------------------

  double pressure() const { return pressure_; }
private:
  double wavelength_, temperature_, pressure_;
  double r_calc(double lat, double h) const;
  // The atmosphere along one path, worked out by refraction_calc for
  // each call (radii from the earth center in meters, the temperatures
  // and densities at rp and r1).
  struct Path {
    double rp, r1, r2, ro, s, t_rp, d_rp, t_r1, d_r1;
  };
  double r_tropopause(double Lat) const;
  double r_stratopause(double Lat) const;
  double r_ellipsoid(double Lat) const;
  double delta_temperature(double r_a, double r_b) const;
  double d_scale_factor_tropopause(double r_a, double r_b, double t_b) const;
  double d_scale_factor_stratopause(double r_a, double r_b, double t_b) const;
  double temperature_r(const Path& P, double r) const;
  double d_r(const Path& P, double r) const;
  double k_r(const Path& P, double r) const;
  double f_r(const Path& P, double r) const;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(RefractionMsp);
