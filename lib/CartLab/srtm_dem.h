#pragma once
#include "dem_map_info.h"
#include "datum_geoid96.h"
#include "cart_lab_multifile.h"
#include "ostream_pad.h"
namespace GeoCal {
/****************************************************************/ /**
  This is used the read the SRTM data. This gets used by SrtmDem. 
  Although you can use this class directly, generally uou'll use this
  through SrtmDem class.

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/

class SrtmDemData : public VicarCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(SrtmDemData)
  explicit SrtmDemData(const std::string& Dir, bool No_coverage_is_error = true,
                       int Number_line_per_tile = -1,
                       int Number_sample_per_tile = -1,
                       int Number_tile_each_file = 4, int Number_file = 4,
                       bool Favor_memory_mapped = true,
                       bool Force_area_pixel = true);
protected:
  SrtmDemData() = default;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is used the read the SRTM LWM data.

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/

class SrtmLwmData : public VicarCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(SrtmLwmData)
  explicit SrtmLwmData(const std::string& Dir, bool No_coverage_is_error = true,
                       int Number_line_per_tile = -1,
                       int Number_sample_per_tile = -1,
                       int Number_tile_each_file = 4, int Number_file = 4,
                       bool Favor_memory_mapped = true,
                       bool Force_area_pixel = true);
protected:
  SrtmLwmData() = default;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class provides access to the SRTM.

  Note comment from Tom about this data:
  
  The srtm_filled data were prepared back in 2003. The goal was to
  create a quick and dirty global data set, which means the data came
  from a variety of sources, scales, datums, and accuracy. At that
  time, a half pixel error was well below the threshold of concern
  (15-30 was high resolution back then). So, point and area data were
  often mixed in the void filling process, and some regional areas
  (not covered by srtm) were carved into quadrangles and retained
  their individual pixel types. I know its a mess, but the bottom line
  is that the data are not accurate to half a pixel, which makes the
  'point vs. area' discuss not really relevant.

  The SRTM VICAR files incorrectly label the data as "pixel is point",
  when really this is "pixel is area". This matters, because it is a
  1/2 pixel shift.  The code overrides what the VICAR files says, and
  treats it as "area" rather than "pixel".

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class SrtmDem : public DemMapInfo {
public:
  // Thread safe when its data is (see GEOCAL_MULTIFILE_THREAD_SAFE).
  GEOCAL_THREAD_SAFE(SrtmDem)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    DemMapInfo::thread_safety_members(Res);
    thread_safety_add(Res, f);
  }
  explicit SrtmDem(const std::string& Dirbase = "",
                   bool Outside_dem_is_error = true,
                   const std::shared_ptr<Datum>& D =
                       std::shared_ptr<Datum>(new DatumGeoid96()));

  // Only used by serialization, this creates an empty object that
  // is then filled in. (The constructor above with its default
  // arguments reads ELEV_ROOT and the SRTM data, which we don't want
  // when reading an archive.) Hidden from Doxygen, so the python
  // docstring is the one for the constructor above.
  /// @cond
  struct SerializationTag {};
  explicit SrtmDem(SerializationTag) {}
  /// @endcond

  void change_to_geodetic360() override
  {
    f->change_to_geodetic360();
    map_info_ = f->map_info();
  }

  void change_to_geodetic() override
  {
    f->change_to_geodetic();
    map_info_ = f->map_info();
  }

  //-----------------------------------------------------------------------
  /// Directory base that we read SRTM data from.
  //-----------------------------------------------------------------------

  const std::string& directory_base() const { return f->directory_base(); }

  //-----------------------------------------------------------------------
  /// Return height in meters relative to datum().
  //-----------------------------------------------------------------------

  double elevation(int Y_index, int X_index) const override
  {
    // Real values: a Float32 tile's fractions (Phase 10 finding 136).
    range_check(Y_index, 0, f->number_line());
    range_check(X_index, 0, f->number_sample());
    return f->unchecked_read_double(Y_index, X_index);
  }

  //-----------------------------------------------------------------------
  /// Write to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "SRTM DEM:\n"
       << "  Datum:\n";
    opad << datum();
    opad.strict_sync();
    Os << "  Data:\n";
    opad << *f;
    opad.strict_sync();
    Os << "  Outside Dem is error: " << outside_dem_is_error() << "\n";
  }
private:
  std::shared_ptr<SrtmDemData> f;
  std::string dbname, dirbase;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(SrtmDemData);
GEOCAL_EXPORT_KEY(SrtmLwmData);
GEOCAL_EXPORT_KEY(SrtmDem);

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
namespace boost::serialization {
// Construct an empty SrtmDem when reading an archive, see
// SrtmDem::SerializationTag.
template<class Archive>
inline void load_construct_data([[maybe_unused]] Archive& ar,
                                GeoCal::SrtmDem* t,
                                [[maybe_unused]] const unsigned int version)
{
  ::new(t) GeoCal::SrtmDem(GeoCal::SrtmDem::SerializationTag{});
}
}
#endif
