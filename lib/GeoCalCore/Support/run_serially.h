#pragma once

namespace GeoCal {
//-----------------------------------------------------------------------
/// True if this thread is running a ThreadPool task (the same as
/// ThreadPool::inside_task, without including the thread pool).
//-----------------------------------------------------------------------

bool inside_thread_pool_task();

/****************************************************************/ /**
  While an object of this class exists, the parallel functions
  (parallel_row_blocks and the ones built on it) run serially in this
  thread, as they do inside a ThreadPool task.

  Code that holds something other threads may wait for (a lock, a tile
  being read) sets it around the code it calls, so that code can't
  wait for the thread pool while pool tasks wait for it. Nests.
*******************************************************************/

class RunSerially {
public:
  RunSerially() { ++depth; }
  RunSerially(const RunSerially&) = delete;
  RunSerially& operator=(const RunSerially&) = delete;
  ~RunSerially() { --depth; }

  //-----------------------------------------------------------------------
  /// True if this thread is inside a RunSerially.
  //-----------------------------------------------------------------------

  static bool active() { return depth > 0; }
private:
  static inline thread_local int depth = 0;
};
} // namespace GeoCal
