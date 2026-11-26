#pragma once
#include "per_thread.h"
#include "run_serially.h"
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <thread>
#include <utility>

namespace GeoCal {
namespace ThreadFrontsDetail {
//-----------------------------------------------------------------------
/// A value that differs between threads running at the same time (a
/// thread that has exited may share it with a later thread), and is
/// cheap to get: the thread pointer register on gcc and clang, one
/// instruction. Otherwise the address of a thread_local, which in a
/// shared library is a function call.
//-----------------------------------------------------------------------

inline const void* thread_key()
{
#if defined(__GNUC__) && (defined(__x86_64__) || defined(__aarch64__))
  return __builtin_thread_pointer();
#else
  static thread_local const char key = 0;
  return &key;
#endif
}
} // namespace ThreadFrontsDetail

/****************************************************************/ /**
  One F per thread (a "front": a thread's own cache in front of a
  shared store), for SharedTileCache and RasterMultifile.

  The first thread to use the object (the owner) keeps its F in the
  object, found by comparing a thread key, the thread pointer register;
  a PerThread lookup (a thread_local in a shared library, a function
  call) is a large part of a per pixel read. Other threads' F are in a
  PerThread. A ThreadPool task never becomes the owner: pool threads
  end with the parallel call, and the thread that made it (which reads
  serially afterwards) should own the object.

  Only the owner tries to claim the owner slot while there is no owner:
  a compare and exchange writes the cache line even when it fails, so
  other threads mustn't do it on every read.

  A later thread with the same key as an owner that has exited takes
  over the owner's F. glibc reuses the key (the thread's control block)
  only after the kernel has cleared the old thread's id at exit, so the
  old owner is done with it. C++ has no happens before edge there when
  the old owner was detached, and ThreadSanitizer can't see glibc's
  stack cache, so a TSan report on the owner's F involving a detached
  thread is this known, benign case. ThreadPool's threads are joined.
  If the owner exits and its key isn't reused, later threads use the
  PerThread path (only slower).

  The user's store keeps a lock (its "store lock"), under which it
  calls note_owner and number_front_locked; ThreadFronts doesn't lock
  anything itself except PerThread's own lock, which is always taken
  inside the store lock, never the other way round.

  Thread safety: get can be called from several threads at once. clear
  needs exclusive use.
*******************************************************************/

template<class F> class ThreadFronts {
public:
  using MakeFunc = std::function<std::unique_ptr<F>()>;

  //-----------------------------------------------------------------------
  /// Make is called for the owner's F (now, moved into the object, so
  /// F must be movable) and each other thread's. The ThreadFronts isn't
  /// copyable, so Make may use its owner.
  //-----------------------------------------------------------------------

  explicit ThreadFronts(const MakeFunc& Make)
    : make_(Make), owner_front_(std::move(*Make())), front_([this] {
        nfront_made_.fetch_add(1, std::memory_order_relaxed);
        return make_();
      })
  {
  }
  ThreadFronts(const ThreadFronts&) = delete;
  ThreadFronts& operator=(const ThreadFronts&) = delete;
  ~ThreadFronts() = default;

  //-----------------------------------------------------------------------
  /// The calling thread's F.
  //-----------------------------------------------------------------------

  F& get() const
  {
    const void* me = ThreadFrontsDetail::thread_key();
    const void* o = owner_.load(std::memory_order_relaxed);
    // Only this thread can store its own key while it runs, so seeing
    // it means this thread owns owner_front_.
    if(o == me)
      return owner_front_;
    if(o == nullptr && !inside_thread_pool_task() &&
       owner_.compare_exchange_strong(o, me, std::memory_order_acquire))
      return owner_front_;
    return front_.get();
  }

  //-----------------------------------------------------------------------
  /// With the store lock held, by the thread using Front: if it is the
  /// owner's, note the owner's "still running" flag. Call on a miss: the
  /// owner's first get always misses (its F is new), so the flag is
  /// known before number_front_locked needs it. (A later thread reusing
  /// a dead owner's key may hit the old owner's entries first; until its
  /// first miss the count is one short, which corrects itself.)
  //-----------------------------------------------------------------------

  void note_owner(const F& Front) const
  {
    if(&Front != &owner_front_)
      return;
    auto alive = PerThreadDetail::thread_alive_flag();
    if(owner_alive_ != alive)
      owner_alive_ = std::move(alive);
  }

  //-----------------------------------------------------------------------
  /// Number of threads using the object that are still running, with
  /// the store lock held. Takes PerThread's lock only once a thread
  /// other than the owner has used the object.
  //-----------------------------------------------------------------------

  std::size_t number_front_locked() const
  {
    const std::size_t owner =
        (owner_alive_ && owner_alive_->load(std::memory_order_acquire)) ? 1 : 0;
    if(nfront_made_.load(std::memory_order_relaxed) == 0)
      return owner;
    front_.trim();
    return front_.size() + owner;
  }

  //-----------------------------------------------------------------------
  /// True while no thread but the owner has used the object (so nothing
  /// but the owner's F can hold what the store hands out).
  //-----------------------------------------------------------------------

  bool only_owner() const
  {
    return nfront_made_.load(std::memory_order_relaxed) == 0;
  }

  //-----------------------------------------------------------------------
  /// True if a thread owns the object.
  //-----------------------------------------------------------------------

  bool owned() const
  {
    return owner_.load(std::memory_order_relaxed) != nullptr;
  }

  //-----------------------------------------------------------------------
  /// Drop every thread's F (new ones are made). Needs exclusive use.
  //-----------------------------------------------------------------------

  void clear() const
  {
    front_.clear();
    owner_front_ = std::move(*make_());
    owner_.store(nullptr, std::memory_order_relaxed);
    owner_alive_.reset();
  }

private:
  MakeFunc make_;
  mutable std::atomic<const void*> owner_{nullptr};
  // The owner's F, in the object (no pointer to follow on a hit).
  mutable F owner_front_;
  // Number of F front_ has made (threads other than the owner).
  mutable std::atomic<std::size_t> nfront_made_{0};
  PerThread<F> front_;
  /// The owner's "still running" flag, under the store lock.
  mutable std::shared_ptr<const std::atomic<bool>> owner_alive_;
};
} // namespace GeoCal
