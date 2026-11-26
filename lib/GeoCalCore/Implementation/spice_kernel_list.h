#pragma once
#include "printable.h"
#include "archive_path.h"
#include <vector>
#include <atomic>
#include <string>

namespace GeoCal {
/****************************************************************/ /**
  This maintains a list of spice kernels. This supports loading the
  kernels, and in particular it handles serializing this. This is
  useful in support of other Spice objects (e.g., SpicePlanetOrbit).

  Note that this maintains the list of kernels, to actually load them
  call load_kernel.

  This handles spiceinit style kernel names from ISIS, so things
  like $mro/kernels/fk/mro_v16.tf. We look for these first in
  the directory pointed to by environment ISISDATA, then in
  SPICECACHE (if defined) or ~/.spice_cache if not. If the kernel
  isn't found on the system, we attempt to download from the the
  ISIS data server (see
  https://github.com/USGS-Astrogeology/ISIS3#isis-spice-web-service).

  Thread safety: load_kernel can be called from several threads: the
  kernels are loaded under SpiceHelper::spice_lock(), and each one only
  once. Changing the kernel list isn't thread safe.
*******************************************************************/

class SpiceKernelList : public Printable<SpiceKernelList> {
public:
  explicit SpiceKernelList(const std::vector<std::string>& Kernel_list,
                           bool Skip_load = false)
  {
    kernel_list(Kernel_list);
    if(!Skip_load)
      load_kernel();
  }
  SpiceKernelList() = default;
  // Written out because std::atomic can't be copied or moved.
  SpiceKernelList(const SpiceKernelList& K)
    : GenericObject(K), Printable<SpiceKernelList>(K),
      kernel_list_(K.kernel_list_), loaded_(K.loaded_.load())
  {
  }
  SpiceKernelList& operator=(const SpiceKernelList& K)
  {
    if(this != &K) {
      kernel_list_ = K.kernel_list_;
      loaded_ = K.loaded_.load();
    }
    return *this;
  }
  ~SpiceKernelList() override = default;
  std::vector<std::string> kernel_list() const;
  std::vector<std::string> resolved_kernel_list() const;
  void load_kernel(bool Download_from_isis_web_if_needed = true) const;
  void kernel_list(const std::vector<std::string>& Klist);
  void print(std::ostream& Os) const;
private:
  std::vector<ArchivePath> kernel_list_;
  mutable std::atomic<bool> loaded_{false};
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(SpiceKernelList);
