#include "spice_kernel_list.h"
#include "geocal_serialize_support.h"
#include "spice_helper.h"
#include "boost_pcall.h"
#include <filesystem>
#include <memory>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void SpiceKernelList::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(SpiceKernelList);
  ar& GEOCAL_NVP_(kernel_list);
}

GEOCAL_IMPLEMENT(SpiceKernelList);
#endif

void SpiceKernelList::load_kernel(bool Download_from_isis_web_if_needed) const
{
  if(loaded_.load(std::memory_order_acquire))
    // Skip if have already been loaded
    return;
  // Check to see if all the kernels are already on the system
  bool need_kernel = false;
  std::vector<std::string> missing_kernel;
  for(const auto& f : kernel_list_)
    if(!std::filesystem::exists(f)) {
      need_kernel = true;
      missing_kernel.push_back(f);
    }
  if(need_kernel) {
    if(!Download_from_isis_web_if_needed) {
      Exception e("We have kernels not found on the system, but aren't "
                  "downloading from isis web.");
      e << "Need the kernel(s):\n";
      for(const auto& f : missing_kernel)
        e << "   " << f << "\n";
      throw e;
    }
    std::shared_ptr<SpiceKernelList> klist2 =
        boost_pcall<SpiceKernelList, SpiceKernelList>(
            "boost_spice_kernel_list",
            std::make_shared<SpiceKernelList>(*this));
    klist2->load_kernel(false);
    loaded_.store(true, std::memory_order_release);
    return;
  }
  // Hold the lock for the check and the load, so two threads don't
  // both load a kernel.
  {
    auto lck = SpiceHelper::spice_lock();
    for(const auto& f : kernel_list_)
      if(!SpiceHelper::kernel_loaded(f))
        SpiceHelper::add_kernel(f);
  }
  loaded_.store(true, std::memory_order_release);
}

void SpiceKernelList::print(std::ostream& Os) const
{
  Os << "SpiceKernelList:\n";
  for(const auto& f : kernel_list_)
    Os << "   " << f << "\n";
}
