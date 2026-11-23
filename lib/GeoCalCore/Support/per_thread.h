#pragma once
#include <array>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>

namespace GeoCal {
namespace PerThreadDetail {
//-----------------------------------------------------------------------
/// A new id for a PerThread object, never used before in this process.
//-----------------------------------------------------------------------

inline std::uint64_t next_id()
{
  static std::atomic<std::uint64_t> id{1};
  return id.fetch_add(1, std::memory_order_relaxed);
}

//-----------------------------------------------------------------------
/// A flag that is true while the calling thread runs. It is set false
/// (a release store) when the thread exits, so a thread that sees it
/// false (an acquire load) also sees everything the exited thread
/// wrote, and can delete its values. (weak_ptr::expired isn't enough:
/// it is a relaxed load.)
//-----------------------------------------------------------------------

struct ThreadAlive {
  ThreadAlive() = default;
  ThreadAlive(const ThreadAlive&) = delete;
  ThreadAlive& operator=(const ThreadAlive&) = delete;
  ~ThreadAlive() { flag->store(false, std::memory_order_release); }
  std::shared_ptr<std::atomic<bool>> flag =
      std::make_shared<std::atomic<bool>>(true);
};

inline std::shared_ptr<const std::atomic<bool>> thread_alive_flag()
{
  thread_local const ThreadAlive alive;
  return alive.flag;
}
} // namespace PerThreadDetail

/****************************************************************/ /**
  Holds one value of type T per thread, made the first time a thread
  calls get(). Use it for caches and scratch space in an object that
  several threads read at once: each thread gets its own copy, so
  nothing in it is shared.

  The values are made by a function given to the constructor (by
  default T's default constructor), for example a copy or a clone of a
  prototype. That function is called without any lock held, from the
  thread the value is for. It must not capture the object that holds
  the PerThread (a copy of the PerThread gets the same function, see
  below); capture the prototype itself instead. It must not call get()
  on the same PerThread (that recurses without end).

  get() is cheap after the first call in a thread (about 0.5 ns): it
  checks a small thread_local list of the last few PerThread<T> objects
  this thread used (each by a unique id, so a new object at the address
  of a deleted one can't match), and only takes the object's lock when
  the object isn't in it. Code that goes through more objects of the
  same T than that list holds (cache_size) takes the lock on every
  call, and threads doing that all wait for the same lock. So call
  get() once per block or row and keep the reference, rather than once
  per pixel through several objects.

  ThreadPool makes new threads for each parallel call, so a pool
  worker's value lasts for one parallel call: the next call makes new
  values. The values of threads that have exited are deleted when a
  thread adds a value, or by trim(). For a large T, the owner can call
  trim() or clear() when an algorithm finishes.

  A value may be deleted by a thread other than the one that used it,
  holding the object's lock. So T's destructor must not need the thread
  the value was made in, and must not use the same PerThread. get()
  isn't supported during thread exit or static destruction (from the
  destructor of a thread_local or static object).

  Thread safety: get() can be called from several threads at once.
  clear(), the copy assignment and the destructor can't be called while
  another thread uses the object, or still uses a reference get()
  returned. A reference from get() stays valid until then.

  Copying a PerThread gives an empty one with the same function: the
  values are caches, made again when needed.
*******************************************************************/

template<class T> class PerThread {
public:
  using MakeFunc = std::function<std::unique_ptr<T>()>;

  //-----------------------------------------------------------------------
  /// Values made with T's default constructor.
  //-----------------------------------------------------------------------

  PerThread()
    requires std::default_initializable<T>
    : make_([] { return std::make_unique<T>(); })
  {
  }

  //-----------------------------------------------------------------------
  /// Values made by calling Make.
  //-----------------------------------------------------------------------

  explicit PerThread(MakeFunc Make) : make_(std::move(Make)) {}
  PerThread(const PerThread& P) : make_(P.make_) {}
  PerThread& operator=(const PerThread& P)
  {
    if(this != &P) {
      clear();
      make_ = P.make_;
    }
    return *this;
  }
  ~PerThread() = default;

  //-----------------------------------------------------------------------
  /// The calling thread's value, made if this is the thread's first
  /// call.
  //-----------------------------------------------------------------------

  T& get() const
  {
    const std::uint64_t id = id_.load(std::memory_order_relaxed);
    for(std::size_t i = 0; i < cache_size; ++i)
      if(cache_id_[i] == id)
        return *cache_value_[i];
    T* v = get_locked();
    cache_id_[cache_next_] = id;
    cache_value_[cache_next_] = v;
    cache_next_ = (cache_next_ + 1) % cache_size;
    return *v;
  }

  //-----------------------------------------------------------------------
  /// Delete all the values, so the next get() in each thread makes a
  /// new one. No other thread may use the object at the same time.
  //-----------------------------------------------------------------------

  void clear() const
  {
    std::scoped_lock lck(m_);
    values_.clear();
    // A new id, so no thread's cache_ points at a deleted value.
    id_.store(PerThreadDetail::next_id(), std::memory_order_relaxed);
  }

  //-----------------------------------------------------------------------
  /// Delete the values of threads that have exited.
  //-----------------------------------------------------------------------

  void trim() const
  {
    std::scoped_lock lck(m_);
    trim_locked();
  }

  //-----------------------------------------------------------------------
  /// Number of values held (including those of exited threads not
  /// deleted yet).
  //-----------------------------------------------------------------------

  std::size_t size() const
  {
    std::scoped_lock lck(m_);
    return values_.size();
  }

private:
  struct Value {
    std::shared_ptr<const std::atomic<bool>> thread_alive;
    bool exited() const
    {
      return !thread_alive->load(std::memory_order_acquire);
    }
    std::unique_ptr<T> value;
  };
  static constexpr std::size_t cache_size = 8;
  // This thread's last few (object id, value) pairs, shared by all the
  // PerThread<T> objects with the same T. The ids are in their own
  // array, so the search reads one cache line. 0 is never an object id.
  static inline thread_local std::array<std::uint64_t, cache_size> cache_id_{};
  static inline thread_local std::array<T*, cache_size> cache_value_{};
  static inline thread_local std::size_t cache_next_ = 0;

  MakeFunc make_;
  mutable std::atomic<std::uint64_t> id_{PerThreadDetail::next_id()};
  mutable std::mutex m_;
  mutable std::unordered_map<std::thread::id, Value> values_;

  T* get_locked() const
  {
    const auto tid = std::this_thread::get_id();
    {
      std::scoped_lock lck(m_);
      auto i = values_.find(tid);
      // An entry whose thread has exited belongs to an earlier thread
      // with the same id: make a new value.
      if(i != values_.end() && !i->second.exited())
        return i->second.value.get();
    }
    // Make the value without the lock: making it can be slow, or use
    // another PerThread. Only this thread adds an entry for tid.
    std::unique_ptr<T> v = make_();
    T* res = v.get();
    std::scoped_lock lck(m_);
    // Inserts are rare (once per thread per object), so trimming here
    // keeps only the values of threads that exited since the last one.
    trim_locked();
    values_.insert_or_assign(
        tid, Value{PerThreadDetail::thread_alive_flag(), std::move(v)});
    return res;
  }
  void trim_locked() const
  {
    std::erase_if(values_, [](const auto& E) { return E.second.exited(); });
  }
};
} // namespace GeoCal
