#include "ypr_orbit_data.h"
#include "geocal_serialize_support.h"
#include "geocal_matrix.h"
#include "ground_coordinate.h"
#include "geocal_exception.h"
#include <array>

using namespace GeoCal;

namespace {
//-----------------------------------------------------------------------
/// Axis index (0 = x, 1 = y, 2 = z) of an Euler order character.
//-----------------------------------------------------------------------

int euler_axis(char C)
{
  switch(C) {
  case 'X':
  case 'x':
  case '1':
    return 0;
  case 'Y':
  case 'y':
  case '2':
    return 1;
  case 'Z':
  case 'z':
  case '3':
    return 2;
  default:
    Exception e;
    e << "Invalid euler order character: " << C;
    throw e;
  }
}

//-----------------------------------------------------------------------
/// Inverse of quat_rot(Order, E1, E2, E3) for an Order of three different
/// axes (e.g. "ZYX", "XYZ", "312").
///
/// quat_to_euler does this for "ZYX". For another order we relabel the
/// axes so the order becomes ZYX, which maps the rotation about axis a to
/// one about the relabeled axis. If the relabeling is a reflection (an odd
/// permutation of x, y, z) the vector part of the quaternion changes sign,
/// so the angles do too.
//-----------------------------------------------------------------------

void quat_to_euler_order(const boost::math::quaternion<double>& Q,
                         const std::string& Order, double& E1, double& E2,
                         double& E3)
{
  if(Order.size() != 3)
    throw Exception("Euler order needs to be 3 characters long");
  std::array<int, 3> ax = {euler_axis(Order[0]), euler_axis(Order[1]),
                           euler_axis(Order[2])};
  if(ax[0] == ax[1] || ax[1] == ax[2] || ax[0] == ax[2]) {
    Exception e;
    e << "Euler order needs three different axes, got " << Order;
    throw e;
  }
  // perm[a] is where axis a goes: Order[0] -> z, Order[1] -> y,
  // Order[2] -> x.
  std::array<std::size_t, 3> perm{};
  perm[static_cast<std::size_t>(ax[0])] = 2;
  perm[static_cast<std::size_t>(ax[1])] = 1;
  perm[static_cast<std::size_t>(ax[2])] = 0;
  int inversions = 0;
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = i + 1; j < 3; ++j)
      if(perm[i] > perm[j])
        ++inversions;
  double sign = (inversions % 2 == 0 ? 1.0 : -1.0);
  std::array<double, 3> v = {Q.R_component_2(), Q.R_component_3(),
                             Q.R_component_4()};
  std::array<double, 3> vp{};
  for(std::size_t a = 0; a < 3; ++a)
    vp[perm[a]] = sign * v[a];
  boost::math::quaternion<double> qp(Q.R_component_1(), vp[0], vp[1], vp[2]);
  quat_to_euler(qp, E1, E2, E3);
  E1 *= sign;
  E2 *= sign;
  E3 *= sign;
}
} // namespace

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void YprOrbitData::serialize(Archive& ar,
                             [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(QuaternionOrbitData) & GEOCAL_NVP_(yaw) &
      GEOCAL_NVP_(pitch) & GEOCAL_NVP_(roll) & GEOCAL_NVP_(euler_order);
}

GEOCAL_IMPLEMENT(YprOrbitData);
#endif

//-----------------------------------------------------------------------
/// Calculate orbital frame to CartesianInertial transformation from position and velocity
/// This follows the DprepOrbit convention (dprep_file.py lines 268-275):
///   z = -position / ||position||  (nadir, toward Earth center)
///   x = velocity orthogonalized to z (along-track)
///   y = cross(z, x) (cross-track)
//-----------------------------------------------------------------------

boost::math::quaternion<double>
YprOrbitData::calc_orbital_to_ci(const boost::array<double, 3>& pos_ci,
                                 const boost::array<double, 3>& vel_ci)
{
  // Calculate z-axis (nadir)
  double pos_norm = std::sqrt(pos_ci[0] * pos_ci[0] + pos_ci[1] * pos_ci[1] +
                              pos_ci[2] * pos_ci[2]);
  boost::array<double, 3> z = {
      {-pos_ci[0] / pos_norm, -pos_ci[1] / pos_norm, -pos_ci[2] / pos_norm}};

  // Calculate x-axis (velocity direction, orthogonalized to z)
  double v_dot_z = vel_ci[0] * z[0] + vel_ci[1] * z[1] + vel_ci[2] * z[2];
  boost::array<double, 3> x = {{vel_ci[0] - z[0] * v_dot_z,
                                vel_ci[1] - z[1] * v_dot_z,
                                vel_ci[2] - z[2] * v_dot_z}};
  double x_norm = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
  x[0] /= x_norm;
  x[1] /= x_norm;
  x[2] /= x_norm;

  // Calculate y-axis (cross product: y = cross(z, x))
  boost::array<double, 3> y = {{z[1] * x[2] - z[2] * x[1],
                                z[2] * x[0] - z[0] * x[2],
                                z[0] * x[1] - z[1] * x[0]}};

  // Create rotation matrix with orbital frame axes as columns
  double m[3][3];
  m[0][0] = x[0];
  m[0][1] = y[0];
  m[0][2] = z[0];
  m[1][0] = x[1];
  m[1][1] = y[1];
  m[1][2] = z[1];
  m[2][0] = x[2];
  m[2][1] = y[2];
  m[2][2] = z[2];

  return matrix_to_quaternion(m);
}

//-----------------------------------------------------------------------
/// Constructor from QuaternionOrbitData
/// Extracts Euler angles from quaternion relative to local orbital frame
//-----------------------------------------------------------------------

YprOrbitData::YprOrbitData(const QuaternionOrbitData& Od,
                           const std::string& Euler_order)
  : euler_order_(Euler_order)
{
  // Get position and velocity in CI frame (always use CI for orbital frame calc)
  boost::array<double, 3> pci = {{Od.position_ci()->position[0],
                                  Od.position_ci()->position[1],
                                  Od.position_ci()->position[2]}};
  boost::array<double, 3> vci = Od.velocity_ci();

  // Calculate orbital-to-ci transformation
  boost::math::quaternion<double> orbital_to_ci = calc_orbital_to_ci(pci, vci);

  // Get spacecraft-to-ci quaternion
  boost::math::quaternion<double> sc_to_ci = Od.sc_to_ci();

  // Extract spacecraft-to-orbital quaternion
  // sc_to_ci = orbital_to_ci * sc_to_orbital
  // => sc_to_orbital = conj(orbital_to_ci) * sc_to_ci
  boost::math::quaternion<double> sc_to_orbital =
      conj(orbital_to_ci) * sc_to_ci;

  // Convert quaternion to Euler angles, so that
  // quat_rot(Euler_order, e1, e2, e3) = sc_to_orbital
  double e1, e2, e3;
  quat_to_euler_order(sc_to_orbital, Euler_order, e1, e2, e3);

  // Map euler angles to yaw (Z), pitch (Y) and roll (X)
  // For "ZYX": e1=yaw(Z), e2=pitch(Y), e3=roll(X)
  // For "XYZ": e1=roll(X), e2=pitch(Y), e3=yaw(Z)
  for(std::size_t i = 0; i < 3; ++i) {
    double angle_deg =
        (i == 0 ? e1 : (i == 1 ? e2 : e3)) * Constant::rad_to_deg;
    int axis = euler_axis(Euler_order[i]);
    if(axis == 2)
      yaw_ = angle_deg;
    else if(axis == 1)
      pitch_ = angle_deg;
    else
      roll_ = angle_deg;
  }

  // Initialize parent with same state as Od
  // Use the original sc_to_ci quaternion to preserve exact transformation
  if(Od.prefer_cf()) {
    QuaternionOrbitData::initialize(Od.time(), Od.position_cf(),
                                    Od.velocity_cf(), Od.sc_to_cf());
  } else {
    QuaternionOrbitData::initialize(Od.time(), Od.position_ci(),
                                    Od.velocity_ci(), sc_to_ci);
  }
}

//-----------------------------------------------------------------------
/// Constructor with yaw, pitch, roll and CartesianFixed position
//-----------------------------------------------------------------------

YprOrbitData::YprOrbitData(const Time& Tm,
                           const boost::shared_ptr<CartesianFixed>& pos_cf,
                           const boost::array<double, 3>& vel_fixed, double Yaw,
                           double Pitch, double Roll,
                           const std::string& Euler_order)
{
  initialize_from_ypr(Tm, pos_cf, vel_fixed, Yaw, Pitch, Roll, Euler_order);
}

//-----------------------------------------------------------------------
/// Constructor with yaw, pitch, roll and CartesianInertial position
//-----------------------------------------------------------------------

YprOrbitData::YprOrbitData(const Time& Tm,
                           const boost::shared_ptr<CartesianInertial>& Pos_ci,
                           const boost::array<double, 3>& vel_inertial,
                           double Yaw, double Pitch, double Roll,
                           const std::string& Euler_order)
{
  initialize_from_ypr(Tm, Pos_ci, vel_inertial, Yaw, Pitch, Roll, Euler_order);
}

//-----------------------------------------------------------------------
/// Initialize from yaw, pitch, roll (degrees) with CartesianFixed
//-----------------------------------------------------------------------

void YprOrbitData::initialize_from_ypr(
    const Time& Tm, const boost::shared_ptr<CartesianFixed>& pos_cf,
    const boost::array<double, 3>& vel_fixed, double Yaw, double Pitch,
    double Roll, const std::string& Euler_order)
{
  yaw_ = Yaw;
  pitch_ = Pitch;
  roll_ = Roll;
  euler_order_ = Euler_order;

  // Convert position and velocity to CI for orbital frame calculation
  boost::shared_ptr<CartesianInertial> pci;
  boost::array<double, 3> vci{};
  convert_position_and_velocity(Tm, *pos_cf, vel_fixed, pci, vci);

  boost::array<double, 3> pos_ci_arr = {
      {pci->position[0], pci->position[1], pci->position[2]}};

  // Calculate orbital-to-ci transformation
  boost::math::quaternion<double> orbital_to_ci =
      calc_orbital_to_ci(pos_ci_arr, vci);

  // Map yaw/pitch/roll to euler angles based on order
  double e1, e2, e3;
  for(int i = 0; i < 3; ++i) {
    char axis = Euler_order[static_cast<std::size_t>(i)];
    double angle_deg;
    if(axis == 'Z' || axis == 'z' || axis == '3') {
      angle_deg = Yaw;
    } else if(axis == 'Y' || axis == 'y' || axis == '2') {
      angle_deg = Pitch;
    } else if(axis == 'X' || axis == 'x' || axis == '1') {
      angle_deg = Roll;
    } else {
      Exception e;
      e << "Invalid euler order character: " << axis;
      throw e;
    }
    if(i == 0)
      e1 = angle_deg * Constant::deg_to_rad;
    else if(i == 1)
      e2 = angle_deg * Constant::deg_to_rad;
    else
      e3 = angle_deg * Constant::deg_to_rad;
  }

  // Create sc_to_orbital quaternion
  boost::math::quaternion<double> sc_to_orbital =
      quat_rot(Euler_order, e1, e2, e3);

  // Combine to get sc_to_ci quaternion
  // sc_to_ci = orbital_to_ci * sc_to_orbital
  boost::math::quaternion<double> sc_to_ci = orbital_to_ci * sc_to_orbital;

  // Convert back to CF frame for the final quaternion
  boost::shared_ptr<CartesianFixed> pos_cf_result;
  boost::array<double, 3> vel_cf_result{};
  boost::math::quaternion<double> ci_to_cf_q;
  convert_position_and_velocity(Tm, *pci, vci, pos_cf_result, vel_cf_result,
                                ci_to_cf_q);

  // Transform quaternion to CF frame: sc_to_cf = ci_to_cf_q * sc_to_ci
  boost::math::quaternion<double> sc_to_cf = ci_to_cf_q * sc_to_ci;

  // Initialize parent QuaternionOrbitData
  QuaternionOrbitData::initialize(Tm, pos_cf, vel_fixed, sc_to_cf);
}

//-----------------------------------------------------------------------
/// Initialize from yaw, pitch, roll (degrees) with CartesianInertial
//-----------------------------------------------------------------------

void YprOrbitData::initialize_from_ypr(
    const Time& Tm, const boost::shared_ptr<CartesianInertial>& Pos_ci,
    const boost::array<double, 3>& vel_inertial, double Yaw, double Pitch,
    double Roll, const std::string& Euler_order)
{
  yaw_ = Yaw;
  pitch_ = Pitch;
  roll_ = Roll;
  euler_order_ = Euler_order;

  // Get position and velocity arrays
  boost::array<double, 3> pos_ci_arr = {
      {Pos_ci->position[0], Pos_ci->position[1], Pos_ci->position[2]}};

  // Calculate orbital-to-ci transformation
  boost::math::quaternion<double> orbital_to_ci =
      calc_orbital_to_ci(pos_ci_arr, vel_inertial);

  // Map yaw/pitch/roll to euler angles based on order
  double e1, e2, e3;
  for(int i = 0; i < 3; ++i) {
    char axis = Euler_order[static_cast<std::size_t>(i)];
    double angle_deg;
    if(axis == 'Z' || axis == 'z' || axis == '3') {
      angle_deg = Yaw;
    } else if(axis == 'Y' || axis == 'y' || axis == '2') {
      angle_deg = Pitch;
    } else if(axis == 'X' || axis == 'x' || axis == '1') {
      angle_deg = Roll;
    } else {
      Exception e;
      e << "Invalid euler order character: " << axis;
      throw e;
    }
    if(i == 0)
      e1 = angle_deg * Constant::deg_to_rad;
    else if(i == 1)
      e2 = angle_deg * Constant::deg_to_rad;
    else
      e3 = angle_deg * Constant::deg_to_rad;
  }

  // Create sc_to_orbital quaternion
  boost::math::quaternion<double> sc_to_orbital =
      quat_rot(Euler_order, e1, e2, e3);

  // Combine to get sc_to_ci quaternion
  // sc_to_ci = orbital_to_ci * sc_to_orbital
  boost::math::quaternion<double> sc_to_ci = orbital_to_ci * sc_to_orbital;

  // Initialize parent QuaternionOrbitData
  QuaternionOrbitData::initialize(Tm, Pos_ci, vel_inertial, sc_to_ci);
}

//-----------------------------------------------------------------------
/// Calculate the orbital-to-ci transformation for current state
//-----------------------------------------------------------------------

boost::math::quaternion<double> YprOrbitData::orbital_to_ci() const
{
  boost::array<double, 3> pci = {{position_ci()->position[0],
                                  position_ci()->position[1],
                                  position_ci()->position[2]}};
  boost::array<double, 3> vci = velocity_ci();
  return calc_orbital_to_ci(pci, vci);
}

//-----------------------------------------------------------------------
/// Helper functions to map yaw/pitch/roll to euler angle positions
//-----------------------------------------------------------------------

double YprOrbitData::euler_angle1() const
{
  char axis = euler_order_[0];
  if(axis == 'Z' || axis == 'z' || axis == '3')
    return yaw_;
  if(axis == 'Y' || axis == 'y' || axis == '2')
    return pitch_;
  if(axis == 'X' || axis == 'x' || axis == '1')
    return roll_;
  Exception e;
  e << "Invalid euler order character: " << axis;
  throw e;
}

double YprOrbitData::euler_angle2() const
{
  char axis = euler_order_[1];
  if(axis == 'Z' || axis == 'z' || axis == '3')
    return yaw_;
  if(axis == 'Y' || axis == 'y' || axis == '2')
    return pitch_;
  if(axis == 'X' || axis == 'x' || axis == '1')
    return roll_;
  Exception e;
  e << "Invalid euler order character: " << axis;
  throw e;
}

double YprOrbitData::euler_angle3() const
{
  char axis = euler_order_[2];
  if(axis == 'Z' || axis == 'z' || axis == '3')
    return yaw_;
  if(axis == 'Y' || axis == 'y' || axis == '2')
    return pitch_;
  if(axis == 'X' || axis == 'x' || axis == '1')
    return roll_;
  Exception e;
  e << "Invalid euler order character: " << axis;
  throw e;
}

//-----------------------------------------------------------------------
/// Print to stream
//-----------------------------------------------------------------------

void YprOrbitData::print(std::ostream& Os) const
{
  Os << "YprOrbitData:\n"
     << "  Time:          " << time() << "\n"
     << "  Position:      " << *position_ci() << "\n"
     << "  Euler Order:   " << euler_order() << "\n"
     << "  Yaw:           " << yaw() << " deg\n"
     << "  Pitch:         " << pitch() << " deg\n"
     << "  Roll:          " << roll() << " deg\n";
}
