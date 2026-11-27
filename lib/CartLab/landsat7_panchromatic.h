#pragma once
#include "cart_lab_multifile.h"
namespace GeoCal {
/****************************************************************/ /**
  This is used to read the global Landsat 7 panchromatic band. This
  data has 15 meter resolution. The geolocation accuracy was estimated
  by Tom Logan at 1/3 pixel or so (so 5m). Not sure how accurate this
  estimate is, perhaps Tom has a better estimate.

  Note that this is very similar to Landsat7Global. The
  difference is that this was used for MSPI, where the data was
  supplied as geotiff rather that the VICAR format we use in the
  cartlab. Could probably combine these into one class with some
  extra options, but doesn't seem to be much point in doing that.

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/
class Landsat7Panchromatic : public GdalCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(Landsat7Panchromatic)
  explicit Landsat7Panchromatic(const std::string& Dir);
  void print(std::ostream& Os) const override { Os << "Landsat7Panchromatic"; }
protected:
  Landsat7Panchromatic() = default;
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(Landsat7Panchromatic);
