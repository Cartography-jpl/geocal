#pragma once
#include "geocal_datum.h"
#include "map_info.h"
#include "memory_map_array.h"
#include "archive_path.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a Datum used for the the DID.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class DidDatum : public Datum {
public:
  // The data is a read only memory map.
  GEOCAL_THREAD_SAFE(DidDatum)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    Datum::thread_safety_members(Res);
    Res.push_back(&mi_);
  }

  explicit DidDatum(const std::string& Fname);
  double undulation(const GroundCoordinate& Gc) const override;
  double undulation(const Geodetic& Gc) const override;
  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override { Os << "DID Datum\n"; }

  //-----------------------------------------------------------------------
  /// The file name as given (to the constructor, or in the archive this
  /// was read from), so it may be relative.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return fname_.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we opened (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname_.resolved(); }
protected:
  DidDatum() = default;
private:
  void initialize(const std::string& Fname);
  int nearest_row(double Y) const;
  int nearest_col(double X) const;
  ArchivePath fname_;
  MapInfo mi_; ///< MapInfo describing how data is
  ///stored.
  std::shared_ptr<MemoryMapArray<char, 3>> msl_;
  ///< Data. We read this as raw bytes
  ///so we don't have any endian problems.
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(DidDatum);
