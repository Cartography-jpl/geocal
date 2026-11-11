#ifndef SDP_HELPER_H
#define SDP_HELPER_H
#include "toolkit_time_interface.h"
#include "toolkit_coordinate_interface.h"
#include "geocal_time.h"

namespace GeoCal {
class CartesianFixed;
class CartesianInertial;
/****************************************************************/ /**
  This class centralizes all of the SDP library calls. This is the
  toolkit used by the EOS missions. This class provides one place to
  modify if we ever need to replace the dependency on this library.
  The library is available from
  http://newsroom.gsfc.nasa.gov/sdptoolkit/toolkit.html.

  To use the SDP toolkit, you need to supply a Process Control File
  (PCF) and set the environment variable PGS_PC_INFO_FILE. See the
  toolkit documentation for details, available at
  http://edhs1.gsfc.nasa.gov/waisdata/toc/cd33360503toc.html.
******************************************************************/
class SdpHelper {
public:
  static Time parse_time(const std::string& Time_string);
  static std::string to_string(const Time& T);
  static void convert_to_eci(const Time& T, const CartesianFixed& From,
                             CartesianInertial& To);
  static void convert_to_ecr(const Time& T, double Ci_to_cf[3][3]);
  static void convert_to_ecr(const Time& T, const CartesianInertial& From,
                             CartesianFixed& To);
  static bool sdp_available();
};

class SdpToolkitTimeInterface : public ToolkitTimeInterface {
public:
  ~SdpToolkitTimeInterface() override = default;
  Time parse_time(const std::string Time_string) const override;
  std::string to_string(const Time& T) const override;
};

class SdpToolkitCoordinateInterface : public ToolkitCoordinateInterface {
public:
  ~SdpToolkitCoordinateInterface() override = default;
  void to_inertial(int Body_id, const Time& T, const CartesianFixed& From,
                   CartesianInertial& To) override;
  void to_inertial(int Body_id, const Time& T, const CartesianFixed& From,
                   const boost::array<double, 3>& Vel_cf, CartesianInertial& To,
                   boost::array<double, 3>& Vel_ci) override;
  void to_fixed(int Body_id, const Time& T, double Ci_to_cf[3][3]) override;
  void to_fixed_with_vel(int Body_id, const Time& T,
                         double Ci_to_cf[6][6]) override;
  void to_inertial_with_vel(int Body_id, const Time& T,
                            double Cf_to_ci[6][6]) override;
  void to_fixed(int Body_id, const Time& T, const CartesianInertial& From,
                CartesianFixed& To) override;
  void to_fixed(int Body_id, const Time& T, const CartesianInertial& From,
                const boost::array<double, 3>& Vel_ci, CartesianFixed& To,
                boost::array<double, 3>& Vel_cf) override;
  void sub_solar_point(int Body_id, const Time& T, CartesianFixed& P) override;
  double solar_distance(int Body_id, const Time& T) override;
  void sub_body_point([[maybe_unused]] int Body_id,
                      [[maybe_unused]] int Body2_id,
                      [[maybe_unused]] const Time& T,
                      [[maybe_unused]] CartesianFixed& P) override
  {
    throw Exception("Not implemented");
  }
  double body_distance([[maybe_unused]] int Body_id,
                       [[maybe_unused]] int Body2_id,
                       [[maybe_unused]] const Time& T) override
  {
    throw Exception("Not implemented");
  }
};

}
#endif
