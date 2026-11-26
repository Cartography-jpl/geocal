#pragma once
#include "tile.h"
#include "per_thread.h"
#include "run_serially.h"
#include "geocal_exception.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace GeoCal {
namespace SharedTileCacheDetail {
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
} // namespace SharedTileCacheDetail

/****************************************************************/ /**
  The tiles of a read only TiledFile, shared by the threads that read
  it.

  There are two levels:
  - The store: the tiles read from the file, shared by all threads,
    under a mutex. Each tile is read once (while it stays in the
    store). A tile being read has a loading entry: another thread that
    wants the same tile waits for it, while threads that want other
    tiles go on (the file is read without the store's lock held). If
    the read throws, the entry is removed and each waiting thread tries
    the read itself (getting the exception if it throws again).
  - A front per thread: the thread's last Number_tile tiles, with
    their bounds and data pointer, so a pixel that is in one of them is
    found without a lock. The first thread to use the object keeps its
    front in the object, found by comparing a thread key (the thread
    pointer register); other threads' fronts are in a PerThread. So
    used from one thread, a pixel read costs one comparison more than
    TiledFile's own tiles (a few percent of a per pixel read, measured
    in Phase 8.8; see claude_notes/phase8_threading_plan.md).

  The store holds Number_tile tiles plus one more per extra thread
  using it, and drops the tile read longest ago (first in, first out,
  as TiledFile does with its own tiles). A dropped tile stays in memory
  while a front still has it. The thread that drops a tile also drops
  it from its own front, so used from one thread the store and the
  front hold the same Number_tile tiles, and the number of reads is
  the same as TiledFile's own tiles. While only one thread has used the
  object, a dropped tile's memory is reused for the next read.

  While a thread reads a tile it runs parallel code serially
  (RunSerially), so a read can't wait for the thread pool while
  holding a loading entry that a pool task waits for.

  Thread safety: get can be called from several threads at once.
  clear needs exclusive use. A reference get returns stays valid until
  the same thread's next get on this object (or clear).
*******************************************************************/

template<class T, std::size_t D> class SharedTileCache {
public:
  using index = std::ptrdiff_t;
  using Tl = Tile<T, D>;

  //-----------------------------------------------------------------------
  /// Number_tile tiles per thread. Each tile read adds one to
  /// *Number_swap (under the store's lock), if it isn't null.
  //-----------------------------------------------------------------------

  SharedTileCache(const std::array<index, D>& Size,
                  const std::array<index, D>& Tile_size, int Number_tile,
                  std::atomic<unsigned int>* Number_swap = nullptr)
    : size_(Size), tile_size_(Tile_size),
      number_tile_(static_cast<std::size_t>(std::max(Number_tile, 1))),
      number_swap_(Number_swap),
      // Not copied (SharedTileCache isn't copyable), so it can use this.
      front_([this] {
        nfront_made_.fetch_add(1, std::memory_order_relaxed);
        return std::make_unique<Front>(number_tile_);
      })
  {
  }
  SharedTileCache(const SharedTileCache&) = delete;
  SharedTileCache& operator=(const SharedTileCache&) = delete;
  ~SharedTileCache() = default;

  //-----------------------------------------------------------------------
  /// The value at Index. Load(Min_index, Max_index, Res) reads the
  /// tile [Min_index, Max_index) into Res (C order); it is called
  /// without the store's lock held.
  //-----------------------------------------------------------------------

  template<class Load>
  const T& get(const std::array<index, D>& Index, Load&& L) const
  {
    Front& f = front();
    for(const FrontEntry& e : f.entry)
      if(e.contains(Index))
        return e.data[e.offset(Index)];
    return miss(f, Index, L);
  }

  //-----------------------------------------------------------------------
  /// Drop all the tiles, so they are read again. Needs exclusive use.
  //-----------------------------------------------------------------------

  void clear() const
  {
    {
      const std::scoped_lock lk(m_);
      slot_.clear();
    }
    front_.clear();
    owner_front_ = Front(number_tile_);
    owner_.store(nullptr, std::memory_order_relaxed);
    owner_alive_.reset();
  }

  //-----------------------------------------------------------------------
  /// True if a thread owns the object (keeps its front in it).
  //-----------------------------------------------------------------------

  bool owned() const
  {
    return owner_.load(std::memory_order_relaxed) != nullptr;
  }

  //-----------------------------------------------------------------------
  /// Number of tiles in the store (not counting ones only a front
  /// still holds).
  //-----------------------------------------------------------------------

  std::size_t number_tile_in_store() const
  {
    const std::scoped_lock lk(m_);
    return static_cast<std::size_t>(std::ranges::count_if(
        slot_, [](const Slot& S) { return S.tile != nullptr; }));
  }

private:
  struct FrontEntry {
    std::array<index, D> min{};
    std::array<index, D> extent{}; // 0: empty
    std::array<index, D> stride{};
    const T* data = nullptr;
    std::shared_ptr<const Tl> tile;
    bool contains(const std::array<index, D>& Index) const
    {
      // One unsigned compare per dimension: below min wraps to a large
      // value.
      using U = std::make_unsigned_t<index>;
      for(std::size_t i = 0; i < D; ++i)
        if(static_cast<U>(Index[i] - min[i]) >= static_cast<U>(extent[i]))
          return false;
      return true;
    }
    index offset(const std::array<index, D>& Index) const
    {
      index res = 0;
      for(std::size_t i = 0; i < D; ++i)
        res += (Index[i] - min[i]) * stride[i];
      return res;
    }
  };
  struct Front {
    explicit Front(std::size_t N) : entry(N) {}
    std::vector<FrontEntry> entry;
    std::size_t next = 0;
    // The entry to fill: an empty one if there is one (as the front
    // fills, or after a read threw), else the next round robin.
    std::size_t free_slot()
    {
      for(std::size_t j = 0; j < entry.size(); ++j)
        if(!entry[j].tile)
          return j;
      const std::size_t k = next;
      next = (next + 1) % entry.size();
      return k;
    }
  };
  struct Slot {
    std::array<index, D> min{};
    std::shared_ptr<const Tl> tile; // Null while it is being read.
    std::uint64_t seq{};
  };
  std::array<index, D> size_;
  std::array<index, D> tile_size_;
  std::size_t number_tile_;
  std::atomic<unsigned int>* number_swap_;
  // The first thread to use the object has its front here, found by
  // comparing thread keys (a register read; PerThread's thread_local
  // lookup is a function call in a shared library, and
  // std::this_thread::get_id is one too, which is a large part of a
  // pixel read). Other threads use front_. A later thread with the same
  // key as an owner that has exited takes over owner_front_; the
  // owner's exit happens before that thread starts (glibc reuses the
  // key, the thread's control block, only after the kernel has cleared
  // the old thread's id at exit). C++ itself has no happens before edge
  // there when the old owner was detached, and ThreadSanitizer can't see
  // glibc's stack cache, so a TSan report on owner_front_ involving a
  // detached thread is this known, benign case. ThreadPool's threads
  // are joined, so geocal's own use is ordered.
  mutable std::atomic<const void*> owner_{nullptr};
  mutable Front owner_front_{number_tile_};
  // Number of fronts front_ has made (other threads than the owner).
  mutable std::atomic<std::size_t> nfront_made_{0};
  PerThread<Front> front_;
  mutable std::mutex m_;
  mutable std::condition_variable cv_;
  mutable std::vector<Slot> slot_;
  mutable std::uint64_t seq_ = 0;
  mutable std::size_t nwait_ = 0; ///< Threads waiting for a tile read.
  /// The owner's "still running" flag, under m_.
  mutable std::shared_ptr<const std::atomic<bool>> owner_alive_;

  Front& front() const
  {
    const void* me = SharedTileCacheDetail::thread_key();
    const void* o = owner_.load(std::memory_order_relaxed);
    // Only this thread can store its own key while it runs, so seeing
    // it means this thread owns owner_front_.
    if(o == me)
      return owner_front_;
    // Only try to become the owner while there is none (a compare and
    // exchange writes the cache line even when it fails, so other
    // threads mustn't do it on every read). A ThreadPool task never
    // becomes the owner: pool threads end with the parallel call, and
    // the thread that called it (which reads serially afterwards) should
    // own the object.
    if(o == nullptr && !inside_thread_pool_task() &&
       owner_.compare_exchange_strong(o, me, std::memory_order_acquire))
      return owner_front_;
    return front_.get();
  }

  // Number of fronts in use, with m_ held (PerThread's lock is taken
  // inside m_, never the other way round). The owner counts while it
  // runs. Only takes PerThread's lock once a thread other than the
  // owner has used the object.
  std::size_t number_front_locked() const
  {
    const std::size_t owner =
        (owner_alive_ && owner_alive_->load(std::memory_order_acquire)) ? 1 : 0;
    if(nfront_made_.load(std::memory_order_relaxed) == 0)
      return owner;
    front_.trim();
    return front_.size() + owner;
  }

  template<class Load>
  const T& miss(Front& F, const std::array<index, D>& Index, Load& L) const
  {
    std::array<index, D> min_index{};
    std::array<index, D> max_index{};
    for(std::size_t i = 0; i < D; ++i) {
      range_check(Index[i], static_cast<index>(0), size_[i]);
      min_index[i] = (Index[i] / tile_size_[i]) * tile_size_[i];
      max_index[i] = std::min(min_index[i] + tile_size_[i], size_[i]);
    }
    auto find = [&] {
      return std::ranges::find_if(
          slot_, [&](const Slot& S) { return S.min == min_index; });
    };
    std::unique_lock lk(m_);
    // The owner's first read always misses (its front is empty): note
    // the flag that says whether it still runs. A later thread with the
    // same key (see owner_) notes its own.
    if(&F == &owner_front_) {
      auto alive = PerThreadDetail::thread_alive_flag();
      if(owner_alive_ != alive)
        owner_alive_ = std::move(alive);
    }
    for(;;) {
      auto it = find();
      if(it == slot_.end())
        break;
      if(it->tile) {
        std::shared_ptr<const Tl> t = it->tile;
        lk.unlock();
        return put_in_front(F, F.free_slot(), std::move(t), Index);
      }
      // Another thread is reading it. If its read throws, the entry is
      // gone when we wake, and we read it ourselves.
      ++nwait_;
      cv_.wait(lk);
      --nwait_;
    }
    // One tile per thread past the first (threads that have exited
    // aren't counted).
    const std::size_t capacity =
        number_tile_ + std::max<std::size_t>(number_front_locked(), 1) - 1;
    // Drop the tiles read longest ago, until there is room. More than
    // one when fewer threads use the object than before, so the store
    // shrinks back (the last one dropped is the one this front may
    // have).
    std::shared_ptr<const Tl> evicted;
    while(slot_.size() >= capacity) {
      auto old = slot_.end();
      for(auto it = slot_.begin(); it != slot_.end(); ++it)
        if(it->tile && (old == slot_.end() || it->seq < old->seq))
          old = it;
      if(old == slot_.end())
        break; // Only loading entries left.
      evicted = std::move(old->tile);
      slot_.erase(old);
    }
    slot_.push_back(Slot{min_index, nullptr, ++seq_});
    // Only one thread has ever used the object, so nothing else can hold
    // the dropped tile once our front lets go of it: read into it, as
    // TiledFile does with its own tiles, rather than allocating.
    const bool single = nfront_made_.load(std::memory_order_relaxed) == 0;
    lk.unlock();
    // The front entry for the new tile: where the dropped tile was, if
    // this front has it, so one thread's front matches the store.
    std::size_t k = F.entry.size();
    if(evicted)
      for(std::size_t j = 0; j < F.entry.size(); ++j)
        if(F.entry[j].tile == evicted) {
          k = j;
          F.entry[j] = FrontEntry();
          break;
        }
    if(k == F.entry.size())
      k = F.free_slot();
    std::shared_ptr<Tl> t;
    if(single && evicted && evicted.use_count() == 1)
      t = std::const_pointer_cast<Tl>(std::move(evicted));
    else
      t = std::make_shared<Tl>();
    try {
      const RunSerially serial;
      t->swap(min_index, max_index);
      L(min_index, max_index, t->data_ptr());
    } catch(...) {
      lk.lock();
      std::erase_if(
          slot_, [&](const Slot& S) { return S.min == min_index && !S.tile; });
      const bool notify = nwait_ > 0;
      lk.unlock();
      if(notify)
        cv_.notify_all();
      throw;
    }
    lk.lock();
    // Only this thread removes or fills its loading entry, and the
    // store never drops a loading entry, so it is still there.
    find()->tile = t;
    if(number_swap_)
      number_swap_->fetch_add(1, std::memory_order_relaxed);
    const bool notify = nwait_ > 0;
    lk.unlock();
    if(notify)
      cv_.notify_all();
    return put_in_front(F, k, std::move(t), Index);
  }

  const T& put_in_front(Front& F, std::size_t K, std::shared_ptr<const Tl> Tile,
                        const std::array<index, D>& Index) const
  {
    FrontEntry& e = F.entry[K];
    e.min = Tile->min_index();
    const std::array<index, D> max = Tile->max_index();
    index s = 1;
    for(std::size_t i = D; i-- > 0;) {
      e.extent[i] = max[i] - e.min[i];
      e.stride[i] = s;
      s *= e.extent[i];
    }
    e.data = Tile->data.data();
    e.tile = std::move(Tile);
    return e.data[e.offset(Index)];
  }
};
} // namespace GeoCal
