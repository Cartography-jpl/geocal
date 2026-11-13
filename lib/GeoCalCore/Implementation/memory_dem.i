%include "geocal_common.i"

%{
#include "memory_dem.h"
%}
%base_import(dem_map_info)
%geocal_shared_ptr(GeoCal::MemoryDem);
namespace GeoCal {
class MemoryDem : public DemMapInfo {
public:
  MemoryDem(const boost::shared_ptr<Datum>& D, const MapInfo& M, 
	    bool Outside_dem_is_error = false);
  virtual double elevation(int Y_index, int X_index) const;
  // elevation_data is a boost::multi_array, which python can't use
  // directly (it came through as an opaque pointer, and using it
  // corrupted the heap). Instead it is a numpy array: reading gives a
  // (read only) copy, and assigning sets the values (it needs to be the
  // same size).
  blitz::Array<double, 2> elevation_data_copy() const;
  void set_elevation_data(const blitz::Array<double, 2>& V);
  %pythoncode {
@property
def elevation_data(self):
    return self.elevation_data_copy()

@elevation_data.setter
def elevation_data(self, value):
    self.set_elevation_data(value)
  }
};
}
// List of things "import *" will include
%python_export("MemoryDem")
