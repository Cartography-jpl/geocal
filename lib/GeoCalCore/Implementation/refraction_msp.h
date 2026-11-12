#pragma once
#include "refraction.h"
#include "look_vector.h"
#include <gsl/gsl_integration.h>

namespace GeoCal {
/****************************************************************/ /**
  This calculates refraction. The algorithm used here is the one the
  MSP library uses.

  Thread safety: not thread safe, even through the const functions: the
  calculation keeps its intermediate values in mutable members without a
  lock.
*******************************************************************/
class RefractionMsp : public Refraction, public boost::noncopyable {
public:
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

  double f_r(double r) const;
private:
  double wavelength_, temperature_, pressure_;
  gsl_integration_glfixed_table* quad_table{nullptr};
  double r_calc(double lat, double h) const;
  double r_tropopause(const GroundCoordinate& Gc_target) const;
  double r_stratopause(const GroundCoordinate& Gc_target) const;
  double r_ellipsoid(const GroundCoordinate& Gc_target) const;
  double delta_temperature(double r_a, double r_b) const;
  double d_scale_factor_tropopause(double r_a, double r_b, double t_b) const;
  double d_scale_factor_stratopause(double r_a, double r_b, double t_b) const;
  double temperature_r(double r) const;
  double d_r(double r) const;
  double k_r(double r) const;

  // We use these in a few places, so as an optimization calculate
  // once and save
  mutable double rp{}, r1{}, r2{}, ro{}, s{};
  mutable double lat{}, lon{}, hrefsurf{}, t_rp{}, d_rp{}, t_r1{}, d_r1{};
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(RefractionMsp);
