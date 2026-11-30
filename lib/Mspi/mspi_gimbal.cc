#include "mspi_gimbal.h"
#include "mspi_config_file.h"
#include "constant.h"
#include "geocal_serialize_support.h"
#include "geocal_quaternion.h"
#include "geocal_autoderivative_quaternion.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void MspiGimbal::serialize(Archive& ar,
                           [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(WithParameter);
  GEOCAL_BASE(MspiGimbal, WithParameter);
  ar& GEOCAL_NVP_(epsilon) & GEOCAL_NVP_(psi) & GEOCAL_NVP_(theta) &
      GEOCAL_NVP_(parameter_mask);
  if constexpr(Archive::is_loading::value)
    calc_rotation();
}

GEOCAL_IMPLEMENT(MspiGimbal);
#endif

//-----------------------------------------------------------------------
/// Read in the given configuration file.
//-----------------------------------------------------------------------

void MspiGimbal::read_config_file(const std::string& File_name,
                                  const std::string& Extra_config_file)
{
  MspiConfigFile c(File_name);
  if(!Extra_config_file.empty())
    c.add_file(Extra_config_file);
  // The three angles are required (bug hunt finding 85: a file without
  // them, or one whose read failed, gave 0 with no error). A missing
  // key raises, naming the key and the files.
  // All three are read before any is set, so a failure leaves the
  // object as it was.
  AutoDerivative<double> epsilon = c.value<double>("gimbal_epsilon");
  AutoDerivative<double> psi = c.value<double>("gimbal_psi");
  AutoDerivative<double> theta = c.value<double>("gimbal_theta");
  epsilon_ = epsilon;
  psi_ = psi;
  theta_ = theta;
  calc_rotation();
  notify_update();
}

//-----------------------------------------------------------------------
/// Return the station to spacecraft transformation. The gimbal
/// position should be in *radians*. This is inconsistent with the
/// other angles used by this class that are in degrees, but this
/// matches what AirMSPI navigation data is stored as.
//-----------------------------------------------------------------------

boost::math::quaternion<AutoDerivative<double>>
MspiGimbal::station_to_sc_with_derivative(
    const AutoDerivative<double>& Gimbal_pos) const
{
  return m_with_der * quat_rot("y", Gimbal_pos);
}

boost::math::quaternion<double>
MspiGimbal::station_to_sc(double Gimbal_pos) const
{
  return m * quat_rot("y", Gimbal_pos);
}

//-----------------------------------------------------------------------
/// Calculate the portion of the quaternion that is constant, from the
/// angles.
//-----------------------------------------------------------------------

void MspiGimbal::calc_rotation()
{
  // Negative sign is because these are passive rotations
  // (the quaternion definition is active)
  m_with_der =
      quat_rot("zyx", -epsilon_ * Constant::deg_to_rad,
               -psi_ * Constant::deg_to_rad, -theta_ * Constant::deg_to_rad);
  normalize(m_with_der);
  m = value(m_with_der);
  normalize(m);
}

// See base class for description
ArrayAd<double, 1> MspiGimbal::parameter_with_derivative() const
{
  Array<AutoDerivative<double>, 1> res(3);
  res = epsilon_, psi_, theta_;
  return ArrayAd<double, 1>(res);
}

// See base class for description
void MspiGimbal::parameter_with_derivative(const ArrayAd<double, 1>& Parm)
{
  if(Parm.rows() != 3)
    throw Exception("Parameter must have a size of exactly 3");
  epsilon_ = Parm(0);
  psi_ = Parm(1);
  theta_ = Parm(2);
  calc_rotation();
  notify_update();
}

// See base class for description
std::vector<std::string> MspiGimbal::parameter_name() const
{
  std::vector<std::string> res;
  res.emplace_back("Gimbal epsilon (degrees)");
  res.emplace_back("Gimbal psi (degrees)");
  res.emplace_back("Gimbal theta (degrees)");
  return res;
}

// See base class for description
void MspiGimbal::parameter_mask(const blitz::Array<bool, 1>& Pm)
{
  if(Pm.rows() != parameter_mask_.rows())
    throw Exception("Parameter mask must have a size of exactly 3");
  parameter_mask_ = Pm;
}

// See base class for description
void MspiGimbal::print(std::ostream& Os) const
{
  Os << "MspiGimbal:\n"
     << "  Gimbal Epsilon: " << epsilon() << " degrees\n"
     << "  Gimbal Psi:     " << psi() << " degrees\n"
     << "  Gimbal Theta:   " << theta() << " degrees\n";
}
