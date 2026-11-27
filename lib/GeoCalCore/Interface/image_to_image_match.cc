#include "image_to_image_match.h"
#include "geocal_serialize_support.h"
#include "geocal_thread_pool.h"
#include <algorithm>
#include <stdexcept>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void ImageToImageMatch::serialize(Archive& ar,
                                  const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(ImageToImageMatch);
  // Dummy placeholder, just so we can have derived classes call
  // serialization of this. We use to have derived classes "know"
  // that the base class doesn't have anything. But seems better to
  // *always* have base classes do something, so we can add stuff in
  // the future w/o breaking a bunch of code.
  std::string p = "empty";
  ar& GEOCAL_NVP2("placeholder", p);
}

GEOCAL_IMPLEMENT(ImageToImageMatch);
#endif

//-----------------------------------------------------------------------
/// Match every point of Ic1 with every ImageToImageMatch of Itoim
/// (Itoim[k].match(Ic1[i], ...)). Entry (i, k, ...) of the result is the
/// line and sample of the match, its line and sample sigma, and 1 if it
/// succeeded, 0 if it didn't (the other values are then those match
/// left, and shouldn't be used), or -1 if match threw a geocal
/// Exception or std::runtime_error (what python sees as a RuntimeError;
/// a python caller looping over match would have caught it and skipped
/// the point). Diagnostic(i, k) is match's diagnostic code (0 if it
/// threw).
///
/// The points are split over Number_task tasks in the ThreadPool (-1
/// means 4 x the number of threads) if every ImageToImageMatch is marked
/// thread safe; otherwise this runs serially (counted in
/// ThreadPool::serial_run_count). The results don't depend on the number
/// of tasks. Other exceptions from match are passed on, including a
/// python error raised by a python ImageToImageMatch (which a python
/// loop catching RuntimeError would have skipped).
//-----------------------------------------------------------------------

blitz::Array<double, 3> GeoCal::image_to_image_match_all(
    const std::vector<std::shared_ptr<ImageToImageMatch>>& Itoim,
    const std::vector<ImageCoordinate>& Ic1, blitz::Array<int, 2>& Diagnostic,
    int Number_task)
{
  for(const auto& m : Itoim)
    if(!m)
      throw Exception("Itoim can't have a null entry");
  int nic = static_cast<int>(Ic1.size());
  int nmatch = static_cast<int>(Itoim.size());
  blitz::Array<double, 3> res(nic, nmatch, 5);
  res = 0;
  Diagnostic.resize(nic, nmatch);
  Diagnostic = 0;
  ThreadPool& tpool = ThreadPool::thread_pool();
  int ntask =
      (Number_task >= 0 ? std::max(Number_task, 1) : 4 * tpool.number_thread());
  if(ntask > 1 && nic > 1 && tpool.number_thread() > 1 &&
     !ThreadPool::run_serially()) {
    // The tasks call only match (const) on the ImageToImageMatches.
    bool safe = true;
    for(const auto& m : Itoim)
      safe = safe && m->thread_safety() == ThreadSafety::THREAD_SAFE;
    if(!safe) {
      ThreadPool::count_serial_run();
      ntask = 1;
    }
  }
  parallel_row_blocks(nic, ntask, [&](int, int istart, int iend) {
    for(int i = istart; i < iend; ++i)
      for(int k = 0; k < nmatch; ++k) {
        ImageCoordinate ic2;
        double lsigma = 0, ssigma = 0;
        bool success = false;
        int diag = 0;
        try {
          Itoim[static_cast<std::size_t>(k)]->match(
              Ic1[static_cast<std::size_t>(i)], ic2, lsigma, ssigma, success,
              &diag);
        } catch(const Exception&) {
          res(i, k, 4) = -1;
          continue;
        } catch(const std::runtime_error&) {
          res(i, k, 4) = -1;
          continue;
        }
        res(i, k, 0) = ic2.line;
        res(i, k, 1) = ic2.sample;
        res(i, k, 2) = lsigma;
        res(i, k, 3) = ssigma;
        res(i, k, 4) = (success ? 1 : 0);
        Diagnostic(i, k) = diag;
      }
  });
  return res;
}
