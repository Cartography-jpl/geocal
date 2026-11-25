#pragma once
#include "orbit_correction.h"
#include "piecewise_linear.h"

namespace GeoCal {
/****************************************************************/ /**
  This class gives an orbit that tries to correct errors in another
  underlying orbit. 

  The correction is a piecewise correction to the position, in local
  ENU coordinate system.

  The underlying orbit should return a QuaternionOrbitData orbit data, 
  since this is currently the only type supported.

  Thread safety: the const functions can be called from several threads
  at once if the uncorrected orbit allows it (see OrbitCorrection).
  Changing the parameters isn't thread safe.
*******************************************************************/
class OrbitPiecewiseCorrection : public OrbitCorrection {
public:
  GEOCAL_THREAD_SAFE(OrbitPiecewiseCorrection)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    OrbitCorrection::thread_safety_members(Res);
    thread_safety_add(Res, e_corr_);
    thread_safety_add(Res, n_corr_);
    thread_safety_add(Res, u_corr_);
  }
  OrbitPiecewiseCorrection(const std::shared_ptr<Orbit>& Orb_uncorr,
                           const std::shared_ptr<PiecewiseLinear>& E_corr,
                           const std::shared_ptr<PiecewiseLinear>& N_corr,
                           const std::shared_ptr<PiecewiseLinear>& U_corr)
    : OrbitCorrection(Orb_uncorr), e_corr_(E_corr), n_corr_(N_corr),
      u_corr_(U_corr)
  {
  }
  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Correction in local east direction.
  //-----------------------------------------------------------------------

  const std::shared_ptr<PiecewiseLinear>& e_corr() const { return e_corr_; }

  //-----------------------------------------------------------------------
  /// Correction in local north direction.
  //-----------------------------------------------------------------------

  const std::shared_ptr<PiecewiseLinear>& n_corr() const { return n_corr_; }

  //-----------------------------------------------------------------------
  /// Correction in local up direction.
  //-----------------------------------------------------------------------

  const std::shared_ptr<PiecewiseLinear>& u_corr() const { return u_corr_; }

  std::array<AutoDerivative<double>, 3>
  pcorr_with_derivative(const TimeWithDerivative& Tm,
                        const CartesianFixed& Pos_uncorr) const override;
  std::array<double, 3> pcorr(const Time& Tm,
                              const CartesianFixed& Pos_uncorr) const override;
  boost::math::quaternion<AutoDerivative<double>> acorr_with_derivative(
      [[maybe_unused]] const TimeWithDerivative& T) const override
  {
    return boost::math::quaternion<AutoDerivative<double>>(1, 0, 0, 0);
  }
  boost::math::quaternion<double>
  acorr([[maybe_unused]] const Time& T) const override
  {
    return boost::math::quaternion<double>(1, 0, 0, 0);
  }
  OrbitPiecewiseCorrection() = default;
protected:
  void notify_update() override { notify_update_do(*this); }
private:
  std::shared_ptr<PiecewiseLinear> e_corr_, n_corr_, u_corr_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(OrbitPiecewiseCorrection);
