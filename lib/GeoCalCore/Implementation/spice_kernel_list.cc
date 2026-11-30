#include "spice_kernel_list.h"
#include "geocal_serialize_support.h"
#include "spice_helper.h"
#include "boost_pcall.h"
#include <filesystem>
#include <memory>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void SpiceKernelList::save(Archive& ar,
                           [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(SpiceKernelList);
  // The names to write for this archive (ArchivePath::save_name).
  std::vector<std::string> kernel_list;
  kernel_list.reserve(kernel_list_.size());
  for(const ArchivePath& f : kernel_list_)
    kernel_list.push_back(f.save_name());
  ar& GEOCAL_NVP(kernel_list);
}

template<class Archive>
void SpiceKernelList::load(Archive& ar,
                           [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(SpiceKernelList);
  std::vector<std::string> kernel_list;
  ar& GEOCAL_NVP(kernel_list);
  // Relative to the archive's directory (ArchivePath).
  this->kernel_list(kernel_list);
}

GEOCAL_SPLIT_IMPLEMENT(SpiceKernelList);
#endif

void SpiceKernelList::load_kernel(bool Download_from_isis_web_if_needed) const
{
  if(loaded_.load(std::memory_order_acquire))
    // Skip if have already been loaded
    return;
  // Check to see if all the kernels are already on the system
  bool need_kernel = false;
  std::vector<std::string> missing_kernel;
  for(const ArchivePath& f : kernel_list_)
    if(!std::filesystem::exists(f.resolved())) {
      need_kernel = true;
      missing_kernel.push_back(f.description());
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
    for(const ArchivePath& f : kernel_list_)
      if(!SpiceHelper::kernel_loaded(f.resolved()))
        SpiceHelper::add_kernel(f.resolved());
  }
  loaded_.store(true, std::memory_order_release);
}

void SpiceKernelList::print(std::ostream& Os) const
{
  Os << "SpiceKernelList:\n";
  for(const ArchivePath& f : kernel_list_)
    Os << "   " << f.written() << "\n";
}

//-----------------------------------------------------------------------
/// The kernel names, as given (to the constructor, or in the archive
/// this was read from), so they may be relative.
//-----------------------------------------------------------------------

std::vector<std::string> SpiceKernelList::kernel_list() const
{
  std::vector<std::string> res;
  res.reserve(kernel_list_.size());
  for(const ArchivePath& f : kernel_list_)
    res.push_back(f.written());
  return res;
}

//-----------------------------------------------------------------------
/// The kernels load_kernel loads: absolute paths (see ArchivePath),
/// except ISIS style names starting with '$', which are kept as they
/// are.
//-----------------------------------------------------------------------

std::vector<std::string> SpiceKernelList::resolved_kernel_list() const
{
  std::vector<std::string> res;
  res.reserve(kernel_list_.size());
  for(const ArchivePath& f : kernel_list_)
    res.push_back(f.resolved());
  return res;
}

//-----------------------------------------------------------------------
/// Set the kernel names. Relative names are relative to the current
/// directory, or the directory of the archive being read (ArchivePath).
//-----------------------------------------------------------------------

void SpiceKernelList::kernel_list(const std::vector<std::string>& Klist)
{
  std::vector<ArchivePath> k;
  k.reserve(Klist.size());
  for(const std::string& f : Klist)
    k.emplace_back(f, true);
  kernel_list_ = std::move(k);
  // A new list isn't loaded yet (finding 66: a list set after a load was
  // never loaded)
  loaded_.store(false, std::memory_order_release);
}
