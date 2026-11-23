#pragma once
#include "toolkit_time_interface.h"
#include "toolkit_coordinate_interface.h"
#include "ground_coordinate.h"
#include <string>
#include <regex>
#include <array>
#include <boost/math/quaternion.hpp>
#include <sys/types.h>
#include <filesystem>
#include <mutex>

namespace GeoCal {
class Time; // Forward declaration.

/****************************************************************/ /**
   Exception thrown if Spice call fails.
*******************************************************************/

class SpiceException : public Exception {
public:
  SpiceException();

  //-----------------------------------------------------------------------
  /// SPICE error short message.
  //-----------------------------------------------------------------------

  std::string short_message;

  //-----------------------------------------------------------------------
  /// SPICE error long message.
  //-----------------------------------------------------------------------

  std::string long_message;

  //-----------------------------------------------------------------------
  /// SPICE explanation of short message.
  //-----------------------------------------------------------------------

  std::string explain;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~SpiceException() noexcept override = default;
};

/****************************************************************/ /**
  This class centralizes all of the CSPICE calls from the CSPICE
  library (available from NAIF at
  http://naif.jpl.nasa.gov/naif/pds.html). This class handles
  initializing CSPICE, and provides one place to modify if we ever
  need to replace the dependency on this library.

  SPICE depends on various kernels. We load the file found at 
  $SPICEDATA/geocal.ker. This file in turn loads a number of other
  kernels, you can edit this file to change which kernels are used.

  Thread safety: thread safe, by serializing. CSPICE isn't thread safe
  (it keeps its state, the kernel pool and the error status, in
  globals), so every CSPICE call goes through one process wide
  recursive mutex, spice_lock(). Each function here holds it for its
  CSPICE calls and the spice_error_check() after them, and code outside
  this class that calls CSPICE (or the f2c'd SPICE routine ev2lin_,
  which keeps SAVEd state) must do the same:

  \code
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  foo_c(...);
  SpiceHelper::spice_error_check();
  \endcode

  The mutex is recursive, so a function holding it can call the others.
  Code holding it must not wait for a lock whose holder may wait for
  the SPICE lock (PlanetConstant reads SPICE without holding its own
  lock for this reason). Nothing run under it may need the python GIL:
  a python thread can wait for the SPICE lock while holding the GIL
  (the SPICE bindings don't release it), so code holding the lock must
  not call python (e.g., a python derived class). Time::et() goes
  straight to SpiceHelper, not through Time::toolkit_time_interface,
  for example. The SPICE calls of several threads run one at a time,
  correct but not in parallel.

  The lock also covers our own state: the kernels to reload after a
  fork (see spice_setup), and the temporary directory and links for
  long kernel paths. add_kernel doesn't change the current directory
  (a process wide setting): a meta-kernel whose file names are relative
  is loaded through a copy with absolute names.

  A fork (e.g., python multiprocessing) while another thread holds the
  lock waits for it to be released (a pthread_atfork handler), and the
  child starts with a new, unlocked mutex.
*******************************************************************/
class SpiceHelper {
public:
  static bool have_spice();
  static int name_to_body(const std::string& Name);
  static std::string body_name(int Body_id);
  static int kernel_data_int(const std::string& Dname);
  static double kernel_data_double(const std::string& Dname);
  static blitz::Array<double, 1>
  kernel_data_array_double(const std::string& Dname);
  static std::shared_ptr<GroundCoordinate>
  latsrf(int Body_id, const Time& Tm, double Lat_deg, double Lon_deg);
  static std::string fixed_frame_name(int Body_id);
  static Matrix<double, 3> cartesian_inertial_to_cartesian_fixed(int Body_id,
                                                                 const Time& T);
  static Matrix<double, 6>
  cartesian_inertial_to_cartesian_fixed2(int Body_id, const Time& T);
  static Matrix<double, 6>
  cartesian_fixed_to_cartesian_inertial2(int Body_id, const Time& T);
  static Time parse_time(const std::string& Time_string);
  static double geocal_to_et(const Time& T);
  static Time et_to_geocal(double Et);
  static std::string to_string(const Time& T);
  static bool spice_available();
  static void spice_setup(const std::string& Kernel = "geocal.ker",
                          bool Force_kernel_pool_reset = false);
  static void add_kernel(const std::string& Kernel, bool Skip_save = false);
  static bool kernel_loaded(const std::string& Kernel);
  static void spice_error_check();
  static std::unique_lock<std::recursive_mutex> spice_lock();
  static boost::math::quaternion<double>
  conversion_quaternion(const std::string& From, const std::string& To,
                        const Time& T);
  static Matrix<double, 3> conversion_matrix(const std::string& From,
                                             const std::string& To,
                                             const Time& T);
  static Matrix<double, 6> conversion_matrix2(const std::string& From,
                                              const std::string& To,
                                              const Time& T);
  static void conversion(const std::string& From, const std::string& To,
                         const Time& T, const std::array<double, 3>& pin,
                         std::array<double, 3>& pout);
  static void conversion(const std::string& From, const std::string& To,
                         const Time& T, const std::array<double, 6>& pin,
                         std::array<double, 6>& pout);
  static void sub_solar_point_calc(const std::string& Body,
                                   const std::string& Ref_frame, const Time& T,
                                   std::array<double, 3>& pout,
                                   std::array<double, 3>& pout2);
  static void sub_body_point_calc(const std::string& Body,
                                  const std::string& Body2,
                                  const std::string& Ref_frame, const Time& T,
                                  std::array<double, 3>& pout,
                                  std::array<double, 3>& pout2);
  static void state_vector(int Body_id, const std::string& Target_name,
                           const Time& T, std::array<double, 3>& Pos,
                           std::array<double, 3>& Vel,
                           const std::string& Abcorr = "NONE");
  static std::vector<std::shared_ptr<GroundCoordinate>> boresight_and_footprint(
      const Time& T, int Body_id, const std::string& Satellite_name,
      const std::string& Camera_name, const std::string& Corr_type = "CN+S");
  static void surface_intersect(const Time& T, int Body_id,
                                const std::string& Satellite_name,
                                const std::string& Camera_name,
                                const ScLookVector& Slv,
                                std::shared_ptr<GroundCoordinate>& Gc,
                                double& Light_time,
                                const std::string& Corr_type = "CN+S",
                                const std::string& Method = "Ellipsoid");
private:
  static std::string max_version_find(const std::string& D,
                                      const std::regex& F_reg);
  static pid_t pid;
  static std::vector<std::filesystem::path> kernel_list;
};

class SpiceToolkitTimeInterface : public ToolkitTimeInterface {
public:
  Time parse_time(const std::string Time_string) const override;
  std::string to_string(const Time& T) const override;
};

class SpiceToolkitCoordinateInterface : public ToolkitCoordinateInterface {
public:
  void to_inertial(int Body_id, const Time& T, const CartesianFixed& From,
                   CartesianInertial& To) override;
  void to_inertial(int Body_id, const Time& T, const CartesianFixed& From,
                   const std::array<double, 3>& Vel_cf, CartesianInertial& To,
                   std::array<double, 3>& Vel_ci) override;
  Matrix<double, 3> to_fixed(int Body_id, const Time& T) override;
  Matrix<double, 6> to_fixed_with_vel(int Body_id, const Time& T) override;
  Matrix<double, 6> to_inertial_with_vel(int Body_id, const Time& T) override;
  void to_fixed(int Body_id, const Time& T, const CartesianInertial& From,
                CartesianFixed& To) override;
  void to_fixed(int Body_id, const Time& T, const CartesianInertial& From,
                const std::array<double, 3>& Vel_ci, CartesianFixed& To,
                std::array<double, 3>& Vel_cf) override;
  void sub_solar_point(int Body_id, const Time& T, CartesianFixed& P) override;
  double solar_distance(int Body_id, const Time& T) override;
  void sub_body_point(int Body_id, int Body2_id, const Time& T,
                      CartesianFixed& P) override;
  double body_distance(int Body_id, int Body2_id, const Time& T) override;
};

/****************************************************************/ /**
  Constants for the planet. Note that if the planet is actually
  described as triaxial we average the 2 equatorial radius. We don't
  curently support triaxial models. We could extend the code for this if 
  needed.

  The constants are read from SPICE by the constructor.

  Thread safety: thread safe: it doesn't change after construction.
*******************************************************************/

class SpicePlanetConstant {
public:
  explicit SpicePlanetConstant(int Naif_code);

  //-----------------------------------------------------------------------
  /// Planet equatorial radius, in meters
  //-----------------------------------------------------------------------

  double planet_a() const { return a; }

  //-----------------------------------------------------------------------
  /// Planet polar radius, in meters
  //-----------------------------------------------------------------------

  double planet_b() const { return b; }

  //-----------------------------------------------------------------------
  /// Planet eccentricity squared
  //-----------------------------------------------------------------------

  double planet_esq() const { return esq; }

  //-----------------------------------------------------------------------
  /// Planet name.
  //-----------------------------------------------------------------------
  std::string planet_name() const { return name; }
private:
  int naif_code;
  double a{0.0}, b{0.0}, esq{0.0};
  std::string name;
};
}
