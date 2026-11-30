#pragma once
#include "with_parameter.h"
#include "auto_derivative_quaternion.h"
#include "observer.h"

namespace GeoCal {
/****************************************************************/ /**
  This handles the AirMSPI gimbal calculations.

  Thread safety: the const functions can be called from several threads
  at once. The constant part of the gimbal rotation is calculated when
  the angles change (constructor, read_config_file, parameter change,
  archive load), and those need exclusive use.
*******************************************************************/

class MspiGimbal : public Printable<MspiGimbal>,
                   public WithParameter,
                   public Observable<MspiGimbal> {
public:
  //-----------------------------------------------------------------------
  /// Constructor. The angles should be in degrees.
  //-----------------------------------------------------------------------

  MspiGimbal(double Epsilon, double Psi, double Theta)
    : epsilon_(Epsilon), psi_(Psi), theta_(Theta), parameter_mask_(3)
  {
    parameter_mask_ = true;
    calc_rotation();
  }

  //-----------------------------------------------------------------------
  /// Constructor, which creates a MspiGimbal from the given
  /// configuration file.
  //-----------------------------------------------------------------------

  explicit MspiGimbal(const std::string& File_name,
                      const std::string& Extra_config_file = "")
    : parameter_mask_(3)
  {
    parameter_mask_ = true;
    read_config_file(File_name, Extra_config_file);
  }

  void add_observer(Observer<MspiGimbal>& Obs) override
  {
    add_observer_do(Obs, *this);
  }
  void remove_observer(Observer<MspiGimbal>& Obs) override
  {
    remove_observer_do(Obs, *this);
  }

  void read_config_file(const std::string& File_name,
                        const std::string& Extra_config_file = "");

  //-----------------------------------------------------------------------
  /// Gimbal epsilon in degrees.
  //-----------------------------------------------------------------------

  double epsilon() const { return epsilon_.value(); }
  AutoDerivative<double> epsilon_with_derivative() const { return epsilon_; }

  //-----------------------------------------------------------------------
  /// Gimbal psi in degrees. We don't actually include the gimbal
  /// angles in the camera model, instead this is handled by
  /// AirMspiOrbit. However the gimbal parameters are recorded in the
  /// camera configuration file, so it make sense to read and report
  /// them here.
  //-----------------------------------------------------------------------

  double psi() const { return psi_.value(); }
  AutoDerivative<double> psi_with_derivative() const { return psi_; }

  //-----------------------------------------------------------------------
  /// Gimbal theta in degrees. We don't actually include the gimbal
  /// angles in the camera model, instead this is handled by
  /// AirMspiOrbit. However the gimbal parameters are recorded in the
  /// camera configuration file, so it make sense to read and report
  /// them here.
  //-----------------------------------------------------------------------

  double theta() const { return theta_.value(); }
  AutoDerivative<double> theta_with_derivative() const { return theta_; }

  boost::math::quaternion<AutoDerivative<double>>
  station_to_sc_with_derivative(const AutoDerivative<double>& Gimbal_pos) const;

  boost::math::quaternion<double> station_to_sc(double Gimbal_pos) const;

  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override
  {
    return parameter_mask_;
  }
  void parameter_mask(const blitz::Array<bool, 1>& Pm) override;
  virtual void print(std::ostream& Os) const;
protected:
  virtual void notify_update() { notify_update_do(*this); }
private:
  AutoDerivative<double> epsilon_, psi_, theta_;
  blitz::Array<bool, 1> parameter_mask_;
  // The constant part of the rotation, from the angles; calc_rotation
  // sets them whenever the angles change.
  boost::math::quaternion<AutoDerivative<double>> m_with_der;
  boost::math::quaternion<double> m;
  void calc_rotation();
  MspiGimbal() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(MspiGimbal);
