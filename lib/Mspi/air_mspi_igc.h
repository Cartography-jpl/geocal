#pragma once
#include "ipi_image_ground_connection.h"
// Definition of
// IpiImageGroundConnection
#include "air_mspi_orbit.h"      // Definition of AirMspiOrbit.
#include "air_mspi_time_table.h" // Definition of AirMspiTimeTable.
#include "mspi_camera.h"         // Definition of MspiCamera.

namespace GeoCal {
/****************************************************************/ /**
  This is an ImageGroundConnection for AirMspi.
*******************************************************************/
class AirMspiIgc : public virtual IpiImageGroundConnection,
                   public virtual WithParameterNested {
public:
  AirMspiIgc(const std::string& Master_config_file,
             const std::string& Orbit_file_name,
             const std::string& L1b1_file_name,
             const std::string& Swath_to_use = "660-I",
             const std::string& Base_directory = ".",
             const std::string& Title = "Image", int Tile_number_line = -1,
             int Tile_number_sample = -1, unsigned int Number_tile = 4);
  AirMspiIgc(const std::shared_ptr<Orbit>& Orb,
             const std::shared_ptr<MspiCamera>& Cam,
             const std::shared_ptr<MspiGimbal>& Gim,
             const std::shared_ptr<Dem>& Dem, const std::string& L1b1_file_name,
             int Min_l1b1_line, int Max_l1b1_line,
             const std::string& Swath_to_use = "660-I",
             const std::string& Title = "Image", int Dem_resolution = 10,
             int Tile_number_line = -1, int Tile_number_sample = -1,
             unsigned int Number_tile = 4);

  //-----------------------------------------------------------------------
  /// Return band number. Setting it changes the L1B1 row to the
  /// band's, with that row's time table, number of lines, image and
  /// time range (finding 139: only the camera band and the image row
  /// changed).
  //-----------------------------------------------------------------------

  int band() const { return ipi()->band(); }
  void band(int B);

  //-----------------------------------------------------------------------
  /// Camera we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<MspiCamera> camera() const
  {
    return std::dynamic_pointer_cast<MspiCamera>(ipi()->camera());
  }

  //-----------------------------------------------------------------------
  /// Gimbal we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<MspiGimbal> gimbal() const
  {
    return std::dynamic_pointer_cast<MspiGimbal>(gimbal_);
  }

  //-----------------------------------------------------------------------
  /// Orbit we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<Orbit> orbit() const { return ipi()->orbit(); }

  //-----------------------------------------------------------------------
  /// TimeTable we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<AirMspiTimeTable> time_table() const
  {
    return std::dynamic_pointer_cast<AirMspiTimeTable>(ipi()->time_table());
  }

  //-----------------------------------------------------------------------
  /// The name of the l1b1 file, as given (the time table's; finding
  /// 139: this was the literal "fake_name").
  //-----------------------------------------------------------------------

  std::string l1b1_file_name() const
  {
    std::shared_ptr<AirMspiTimeTable> tt = time_table();
    if(!tt)
      throw Exception("AirMspiIgc's time table isn't an AirMspiTimeTable");
    return tt->l1b1_file_name();
  }

  void print(std::ostream& Os) const override;
  blitz::Array<double, 1> parameter() const override
  {
    return WithParameterNested::parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    WithParameterNested::parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return WithParameterNested::parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    WithParameterNested::parameter_with_derivative(Parm);
  }
private:
  std::shared_ptr<MspiGimbal> gimbal_;
  AirMspiIgc() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(AirMspiIgc);
