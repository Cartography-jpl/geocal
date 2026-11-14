#pragma once
#include "generic_object.h"
#include <string>

namespace GeoCal {
/****************************************************************/ /**
  Simple class for creating a temporary file. The constructor creates
  an empty file with a unique name in the temporary directory
  (std::filesystem::temp_directory_path, so TMPDIR if set), and the
  file gets automatically removed when this class goes out of scope.
*******************************************************************/

class GeoCalTempFile : public GenericObject {
public:
  GeoCalTempFile();
  GeoCalTempFile(const GeoCalTempFile&) = delete;
  GeoCalTempFile& operator=(const GeoCalTempFile&) = delete;
  ~GeoCalTempFile() override;
  const std::string& temp_fname() const { return temp_f; }
private:
  std::string temp_f;
};
}
