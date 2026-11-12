#ifndef DID_DATUM_H
#define DID_DATUM_H
#include "geocal_datum.h"
#include "map_info.h"
#include "memory_map_array.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a Datum used for the the DID.
*******************************************************************/

class DidDatum : public Datum {
public:
  explicit DidDatum(const std::string& Fname);
  double undulation(const GroundCoordinate& Gc) const override;
  double undulation(const Geodetic& Gc) const override;

  //-----------------------------------------------------------------------
  /// Destructor
  //-----------------------------------------------------------------------

  ~DidDatum() override = default;
  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override { Os << "DID Datum\n"; }

  const std::string& file_name() const { return msl_->file_name(); }
protected:
  DidDatum() = default;
private:
  void initialize(const std::string& Fname);
  MapInfo mi_; ///< MapInfo describing how data is
  ///stored.
  boost::shared_ptr<MemoryMapArray<char, 3>> msl_;
  ///< Data. We read this as raw bytes
  ///so we don't have any endian problems.
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(DidDatum);
#endif
