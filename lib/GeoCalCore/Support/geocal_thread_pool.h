#pragma once
#include "printable.h"
#include "run_serially.h"
#include <boost/asio/thread_pool.hpp>
#include <boost/asio/post.hpp>
#include <memory>
#include <atomic>
#include <cstdint>
#include <exception>
#include <initializer_list>
#include <mutex>
#include <thread>
#include <tuple>

namespace GeoCal {
/****************************************************************/ /**
  A pool of threads for running tasks in parallel, on top of the boost
  thread pool class. (The C++17 parallel algorithms would do some of
  this, but with libstdc++ they need Intel TBB, which we don't want to
  depend on.)

  There is one global pool, and wait_tasks_finish waits for all the
  tasks in it. So the pool is used by one thread at a time (calls that
  run serially, see parallel_row_blocks, don't use it).

  Most code should use parallel_row_blocks rather than calling
  add_task and wait_tasks_finish directly. It makes sure we always
  wait for the tasks, even if an exception is thrown, and it handles
  the two cases add_task can't:

  - Called from a second thread while another thread is using the
    pool through parallel_row_blocks, it waits for that call to
    finish, and then uses the whole pool. Waiting threads go in no
    particular order (std::mutex), not first come, first served.
  - Called from inside a task (nested use), it runs serially in that
    task. The same inside a RunSerially (code that holds something
    pool tasks may wait for, such as a tile being read).

  Calling add_task or wait_tasks_finish directly from a second thread
  while the pool has tasks that haven't been waited for, or from
  inside a task, isn't supported. We detect it and throw an Exception
  rather than hanging or crashing. An exception thrown by a task is
  caught, and rethrown by wait_tasks_finish.

  Calling add_task directly and then parallel_row_blocks in the same
  thread works, but parallel_row_blocks then waits for the earlier
  tasks too, and rethrows an exception one of them threw.

  A thread waiting for the pool can't make the thread using it wait,
  as long as the tasks never wait for anything the waiting thread
  holds. Two rules make sure of that for the GIL, each enough on its
  own:

  - The tasks never call python (a python subclass of a geocal
    class). Algorithms run serially when given an object that isn't
    marked thread safe, which a python subclass never is.
  - Every python binding that can reach parallel_row_blocks releases
    the GIL (nb::call_guard<nb::gil_scoped_release>), so a waiting
    thread doesn't hold it. This also lets other python threads run
    while it waits.

  Each task has its own number, task_serial() (0 outside a task).
  Per thread state that should last only one task records it, so a
  task's results don't depend on which tasks its worker ran before
  (Ipi's previous time does this, so parallel runs are repeatable). A
  parallel loop written with std::thread directly gets 0 in every
  thread, so that state lasts for the thread's life there.

  See claude_notes/phase8_threading_plan.md.

  Thread safety: parallel_row_blocks can be called from several
  threads at once, and from inside a task, as described above.
  add_task and wait_tasks_finish are for one thread at a time and not
  from inside a task (detected, an Exception rather than a hang). The
  tasks themselves run concurrently, so what they share must be safe
  for that.
*******************************************************************/

class ThreadPool : public Printable<ThreadPool> {
public:
  inline static const int default_number_thread = 10;
  static ThreadPool& thread_pool();

  //-----------------------------------------------------------------------
  /// Return the number of workers in the thread pool.
  //-----------------------------------------------------------------------

  int number_thread() const { return number_thread_; }
  void number_thread(int V);
  virtual void print(std::ostream& Os) const;

  //-----------------------------------------------------------------------
  /// Add a task to the pools of jobs for the workers to work through.
  /// Note you can add as many as you like, there is no requirement that
  /// you keep to the number_thread() tasks - more or less is
  /// fine. number_thread() is the maximum number of tasks that will be
  /// processed at one time, but the list of tasks to be done can be
  /// larger than that.
  //-----------------------------------------------------------------------

  template<typename ExecutionContext, class... Types>
  void add_task(ExecutionContext& ctx, Types... args)
  {
    check_caller();
    // The task runs after add_task returns, so we need to copy the
    // arguments into the task rather than refer to them.
    boost::asio::post(
        pool(), [this, &ctx, targs = std::make_tuple(args...)]() mutable {
          in_task = true;
          current_task_serial =
              next_task_serial.fetch_add(1, std::memory_order_relaxed) + 1;
          try {
            std::apply(ctx, targs);
          } catch(...) {
            save_exception(std::current_exception());
          }
          current_task_serial = 0;
          in_task = false;
        });
  }

  void wait_tasks_finish();

  //-----------------------------------------------------------------------
  /// True if this thread is running a ThreadPool task.
  //-----------------------------------------------------------------------

  static bool inside_task() { return in_task; }

  //-----------------------------------------------------------------------
  /// True if parallel functions called in this thread run serially:
  /// inside a task, or inside a RunSerially.
  //-----------------------------------------------------------------------

  static bool run_serially() { return in_task || RunSerially::active(); }

  //-----------------------------------------------------------------------
  /// A number for the ThreadPool task this thread is running, different
  /// for every task in the process, or 0 outside a task. Per thread
  /// state that should last only for one task (so the results of a
  /// task don't depend on which tasks the same worker ran before it)
  /// can record it and ignore state set in another task.
  //-----------------------------------------------------------------------

  static std::uint64_t task_serial() { return current_task_serial; }

  //-----------------------------------------------------------------------
  /// Wait until no other thread is using the pool through
  /// parallel_row_blocks, and keep it until the returned lock is
  /// released. Used by parallel_row_blocks, which holds it for the
  /// whole call.
  //-----------------------------------------------------------------------

  [[nodiscard]] std::unique_lock<std::mutex> wait_turn()
  {
    return std::unique_lock<std::mutex>(turn_mutex);
  }

  //-----------------------------------------------------------------------
  /// The number of parallel_row_blocks_if_safe calls that ran serially
  /// because an object wasn't thread safe, since the program started.
  /// Lets you see that a call you expected to use threads didn't
  /// (thread_unsafe_reason on the objects you passed says why).
  //-----------------------------------------------------------------------

  static std::uint64_t serial_run_count() { return serial_run_count_; }

  //-----------------------------------------------------------------------
  /// Add one to serial_run_count, used by parallel_row_blocks_if_safe.
  //-----------------------------------------------------------------------

  static void count_serial_run() { ++serial_run_count_; }
private:
  explicit ThreadPool(int Number_thread = default_number_thread);
  boost::asio::thread_pool& pool();
  void check_caller();
  void save_exception(const std::exception_ptr& E);
  static ThreadPool the_thread_pool;
  // True in the worker threads while they are running a task, used
  // to detect nested use of the pool.
  static thread_local bool in_task;
  static thread_local std::uint64_t current_task_serial;
  static std::atomic<std::uint64_t> next_task_serial;
  static std::atomic<std::uint64_t> serial_run_count_;
  // Created when first needed, so we don't start threads unless we
  // use them (e.g., this matters if python later forks the process).
  // Don't fork while another thread is in parallel_row_blocks: the
  // child gets turn_mutex locked, and its first parallel use of the
  // pool hangs (python 3.14 uses forkserver on Linux by default, so
  // this needs an explicit "fork" start method or os.fork).
  // A boost::asio::thread_pool can't be reused after join, so
  // wait_tasks_finish releases it and we create a new one as needed.
  std::shared_ptr<boost::asio::thread_pool> tpool;
  // First exception thrown by a task, rethrown by wait_tasks_finish.
  std::exception_ptr task_exception;
  // Thread that added the tasks we are waiting for, or the default id
  // if we aren't being used.
  std::thread::id owner;
  std::mutex tpool_mutex;
  // Held by parallel_row_blocks for the whole call, so a second
  // thread waits for its turn.
  std::mutex turn_mutex;
  // Read without a lock by parallel_row_blocks.
  std::atomic<int> number_thread_;
};

//-----------------------------------------------------------------------
/// Divide the rows [0, Number_row) into Number_task nearly equal
/// blocks, and call F(Task_index, Row_start, Row_end) for each block
/// using the ThreadPool. We wait for all the tasks to finish before
/// returning, and rethrow the first exception a task threw.
///
/// If Number_task is 1 or the ThreadPool has only 1 thread, we just
/// call F(0, 0, Number_row) directly in this thread. We do the same
/// when called from inside a ThreadPool task (nested use), since the
/// workers are already busy, or inside a RunSerially. If another thread is using the pool
/// through parallel_row_blocks, we wait for it to finish first (see
/// ThreadPool); the serial calls don't wait. Number_task is limited to
/// Number_row, so all the blocks have at least one row. If
/// Number_row is 0 we don't call F at all.
///
/// So F may be called with fewer tasks than asked for: storage per
/// task index needs neutral initial values, and callers must not
/// assume every task index is used.
///
/// Note that the number of tasks selected is just how we
/// divide up the work, the actual number of threads used is
/// controlled by ThreadPool (e.g., you could have 10 threads working
/// through 100 tasks).
//-----------------------------------------------------------------------

template<class F> void parallel_row_blocks(int Number_row, int Number_task, F f)
{
  if(Number_row <= 0)
    return;
  ThreadPool& tpool = ThreadPool::thread_pool();
  int ntask = std::max(std::min(Number_task, Number_row), 1);
  if(ntask == 1 || tpool.number_thread() == 1 || ThreadPool::run_serially()) {
    f(0, 0, Number_row);
    return;
  }
  // Declared before the WaitGuard, so we keep our turn until the
  // tasks are done.
  auto turn = tpool.wait_turn();
  // Make sure we wait for the tasks we have already added, even if
  // add_task throws partway through (e.g., another thread used
  // add_task directly). Otherwise the tasks could run after f goes out of
  // scope, and the pool would stay owned by this thread.
  struct WaitGuard {
    ThreadPool& tpool;
    bool active = true;
    explicit WaitGuard(ThreadPool& T) : tpool(T) {}
    WaitGuard(const WaitGuard&) = delete;
    WaitGuard& operator=(const WaitGuard&) = delete;
    ~WaitGuard()
    {
      if(active) {
        try {
          tpool.wait_tasks_finish();
        } catch(...) {
          // Already have an exception propagating, so we can't throw
          // a second one.
        }
      }
    }
  } guard{tpool};
  int tsize = Number_row / ntask;
  int overflow_num = Number_row % ntask;
  int istart = 0;
  for(int i = 0; i < ntask; ++i) {
    int iend = istart + tsize;
    // Add a overflow of 1 if needed.
    if(overflow_num > 0) {
      ++iend;
      --overflow_num;
    }
    tpool.add_task(f, i, istart, iend);
    istart = iend;
  }
  guard.active = false;
  tpool.wait_tasks_finish();
}

//-----------------------------------------------------------------------
/// Like parallel_row_blocks, but with one task (so serially, in this
/// thread) unless every object in Objs is THREAD_SAFE (see
/// GenericObject::thread_safety; a null pointer counts as safe; a
/// COPYABLE object runs serially here, parallel_row_blocks_copied in
/// per_thread_copy.h gives each task a copy instead). A
/// call that runs serially for that reason is counted,
/// ThreadPool::serial_run_count. The objects are checked before
/// waiting for the pool, and only if the call would use it.
///
/// The caller promises that:
/// - Objs lists every geocal object F uses (directly; what those
///   objects hold is checked through them);
/// - F calls only their const functions, apart from any their class
///   documents as needing exclusive use;
/// - nothing changes them until we return.
/// F writes its results to its own storage (an array per task, or
/// separate parts of one array), not to a geocal object.
//-----------------------------------------------------------------------

template<class F>
void parallel_row_blocks_if_safe(
    std::initializer_list<const GenericObject*> Objs, int Number_row,
    int Number_task, F f)
{
  if(Number_task > 1 && Number_row > 1 &&
     ThreadPool::thread_pool().number_thread() > 1 &&
     !ThreadPool::run_serially()) {
    for(const GenericObject* obj : Objs)
      if(obj && obj->thread_safety() != ThreadSafety::THREAD_SAFE) {
        ThreadPool::count_serial_run();
        Number_task = 1;
        break;
      }
  }
  parallel_row_blocks(Number_row, Number_task, f);
}
}
