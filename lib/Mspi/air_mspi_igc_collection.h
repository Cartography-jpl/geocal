#pragma once
#include "igc_collection.h"
#include "air_mspi_igc.h"
#include "air_mspi_file.h"
#include "mspi_config_file.h"
#include <mutex>

namespace GeoCal {
/****************************************************************/ /**
  This is an IgcCollection for AirMspi.

  Thread safety: the ImageGroundConnection for an image is created the
  first time it's asked for and kept, under a lock, so getting them from
  several threads is safe. The AirMspiIgc objects themselves read their
  images through TiledFile, which isn't thread safe. The functions that
  change the collection (set_orbit and the like, parameter changes,
  archive load) need exclusive use.
*******************************************************************/

class AirMspiIgcCollection : public virtual IgcCollection,
                             public virtual WithParameterNested {
public:
  AirMspiIgcCollection(const std::string& Master_config_file,
                       const std::string& Orbit_file_name,
                       const std::string& L1b1_table,
                       std::string Swath_to_use = "660-I",
                       std::string Base_directory = ".");
  AirMspiIgcCollection(const std::shared_ptr<Orbit>& Orb,
                       const std::shared_ptr<MspiCamera>& Cam,
                       const std::shared_ptr<MspiGimbal>& Gim,
                       const std::shared_ptr<Dem>& D,
                       const std::vector<std::string>& L1b1_file_name,
                       std::string Swath_to_use = "660-I",
                       int Dem_resolution = 10,
                       std::string Base_directory = ".");
  AirMspiIgcCollection(const std::shared_ptr<Orbit>& Orb,
                       const std::shared_ptr<MspiCamera>& Cam,
                       const std::shared_ptr<MspiGimbal>& Gim,
                       const std::shared_ptr<Dem>& D,
                       const std::string& Master_config_file,
                       const std::vector<std::string>& L1b1_file_name,
                       std::string Swath_to_use = "660-I",
                       int Dem_resolution = 10,
                       std::string Base_directory = ".");
  void replace_view_config(const std::string& Master_config_file,
                           const std::string& L1b1_table);
  void print(std::ostream& Os) const override;
  int number_image() const override
  {
    return static_cast<int>(view_config_.size());
  }
  std::shared_ptr<ImageGroundConnection>
  image_ground_connection(int Image_index) const override
  {
    return air_mspi_igc(Image_index);
  }
  std::shared_ptr<IgcCollection>
  subset(const std::vector<int>& Index_set) const override;

  //-----------------------------------------------------------------------
  /// Return specific orbit we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<Orbit> orbit(int Index) const
  {
    return air_mspi_igc(Index)->orbit();
  }

  //-----------------------------------------------------------------------
  /// Return specific camera we are using, needed for some routines that
  /// depend on the details of MspiCamera.
  //-----------------------------------------------------------------------

  std::shared_ptr<MspiCamera> camera(int Index) const
  {
    return air_mspi_igc(Index)->camera();
  }

  //-----------------------------------------------------------------------
  /// Change the orbit we are using.
  //-----------------------------------------------------------------------

  void set_orbit(const std::shared_ptr<Orbit>& Orb)
  {
    igc.clear();
    orbit_ = Orb;
    clear_object();
    add_object(camera_);
    add_object(gimbal_);
    add_object(orbit_);
  }

  //-----------------------------------------------------------------------
  /// Change the camera we are using.
  //-----------------------------------------------------------------------

  void set_camera(const std::shared_ptr<MspiCamera>& Cam)
  {
    igc.clear();
    camera_ = Cam;
    clear_object();
    add_object(camera_);
    add_object(gimbal_);
    add_object(orbit_);
  }

  //-----------------------------------------------------------------------
  /// Change the gimbal we are using. An AirMspiOrbit orbit uses it too
  /// (finding 139: the orbit kept the gimbal it was made with); the
  /// AirMspiIgc made for each image set it on the orbit.
  //-----------------------------------------------------------------------

  void set_gimbal(const std::shared_ptr<MspiGimbal>& Gim)
  {
    igc.clear();
    gimbal_ = Gim;
    std::shared_ptr<AirMspiOrbit> aorb =
        std::dynamic_pointer_cast<AirMspiOrbit>(orbit_);
    if(aorb && gimbal_)
      aorb->gimbal(gimbal_);
    clear_object();
    add_object(camera_);
    add_object(gimbal_);
    add_object(orbit_);
  }

  //-----------------------------------------------------------------------
  /// Return specific gimbal we are using, needed for some routines that
  /// depend on the details of MspiGimbal.
  //-----------------------------------------------------------------------

  std::shared_ptr<MspiGimbal> gimbal(int Index) const
  {
    return air_mspi_igc(Index)->gimbal();
  }

  //-----------------------------------------------------------------------
  /// Return specific time table we are using, needed for some routines that
  /// depend on the details of the time table.
  //-----------------------------------------------------------------------

  std::shared_ptr<TimeTable> time_table(int Index) const
  {
    return air_mspi_igc(Index)->time_table();
  }

  //-----------------------------------------------------------------------
  /// Return number of bands.
  //-----------------------------------------------------------------------

  int number_band(int Index) const { return camera(Index)->number_band(); }

  //-----------------------------------------------------------------------
  /// Return band number.
  //-----------------------------------------------------------------------

  int band(int Index) const { return air_mspi_igc(Index)->band(); }

  //-----------------------------------------------------------------------
  /// Set band that we are using.
  //-----------------------------------------------------------------------

  void band(int Index, int B) { air_mspi_igc(Index)->band(B); }

  //-----------------------------------------------------------------------
  /// Do we have keyword in configuration value given view number?
  //-----------------------------------------------------------------------

  bool have_config(int Index, const std::string& Keyword) const
  {
    range_check(Index, 0, number_image());
    return view_config_[static_cast<std::size_t>(Index)].have_key(Keyword);
  }

  //-----------------------------------------------------------------------
  /// Configuration value for given view number.
  //-----------------------------------------------------------------------

  template<class T> T config_value(int Index, const std::string& Keyword) const
  {
    range_check(Index, 0, number_image());
    return view_config_[static_cast<std::size_t>(Index)].value<T>(Keyword);
  }

  //-----------------------------------------------------------------------
  /// Set Configuration value for given view number.
  //-----------------------------------------------------------------------

  void set_config_value(int Index, const std::string& Keyword,
                        const std::string& Value)
  {
    range_check(Index, 0, number_image());
    view_config_[static_cast<std::size_t>(Index)].add(Keyword, Value);
  }

  //-----------------------------------------------------------------------
  /// Return L1B1 file name.
  //-----------------------------------------------------------------------

  std::string l1b1_file_name(int Index) const
  {
    range_check(Index, 0, number_image());
    return file_name(config_value<std::string>(Index, "l1b1_file"));
  }

  //-----------------------------------------------------------------------
  /// Return the minimum line in the l1b1 file that we have all the data
  /// to process. This looks at the both the l1b1 file itself and also
  /// the coverage of the navigation file. It can also be shrunk by the
  /// user supplying the range in the configuration files.
  ///
  /// Note that the images etc returned by this class have *already*
  /// been subsetted, you don't need to use min_l1b1_line or
  /// max_l1b1_line directly. This is provided just as metadata.
  //-----------------------------------------------------------------------

  int min_l1b1_line(int Index) const
  {
    range_check(Index, 0, number_image());
    return min_l1b1_line_[static_cast<std::size_t>(Index)];
  }

  //-----------------------------------------------------------------------
  /// Return the maximum line in the l1b1 file that we have all the data
  /// to process. This looks at the both the l1b1 file itself and also
  /// the coverage of the navigation file. It can also be shrunk by the
  /// user supplying the range in the configuration files.
  ///
  /// Note that the images etc. returned by this class have *already*
  /// been subsetted, you don't need to use min_l1b1_line or
  /// max_l1b1_line directly. This is provided just as metadata.
  //-----------------------------------------------------------------------

  int max_l1b1_line(int Index) const
  {
    range_check(Index, 0, number_image());
    return max_l1b1_line_[static_cast<std::size_t>(Index)];
  }
  int view_number_to_image_index(int View_number) const;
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
  std::shared_ptr<Dem> dem;
  double dem_resolution{};
  std::shared_ptr<MspiCamera> camera_;
  std::shared_ptr<MspiGimbal> gimbal_;
  std::shared_ptr<Orbit> orbit_;
  std::vector<MspiConfigFile> view_config_;
  std::string base_directory;
  std::string base_directory_canonical;
  std::string swath_to_use;
  std::vector<int> min_l1b1_line_, max_l1b1_line_;

  // We do lazy evaluation, so allow this to be changed by
  // image_ground_connection const function, under igc_mutex.
  mutable std::vector<std::shared_ptr<AirMspiIgc>> igc;
  mutable std::mutex igc_mutex;
  std::shared_ptr<AirMspiIgc> air_mspi_igc(int Index) const;

  void calc_min_max_l1b1_line();

  AirMspiIgcCollection(const AirMspiIgcCollection& Original,
                       const std::vector<int>& Index_set);

  //-----------------------------------------------------------------------
  /// Get a file name, possibly adding the base_directory if it is a
  /// relative path.
  //-----------------------------------------------------------------------

  std::string file_name(const std::string& F) const
  {
    std::string res = F;
    if(res[0] != '/')
      res = base_directory_canonical + "/" + res;
    return res;
  }

  AirMspiIgcCollection() = default;
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(AirMspiIgcCollection);
