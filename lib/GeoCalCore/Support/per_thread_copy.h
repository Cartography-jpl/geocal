#pragma once
#include "generic_object.h"
#include "geocal_exception.h"
#include "geocal_thread_pool.h"
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GeoCal {
std::string per_thread_copy_write(const std::shared_ptr<GenericObject>& Obj);
std::shared_ptr<GenericObject> per_thread_copy_read(std::string_view Data);

//-----------------------------------------------------------------------
/// Number copies of Obj and everything it holds (a deep copy, through
/// boost serialization), for example one per task of a parallel loop
/// over an object that isn't thread safe but can be used by one thread
/// per copy (a matcher's scratch space, a tile cache).
///
/// Obj is written once and read back Number times. Sharing inside Obj
/// is kept within each copy (one DEM under several image ground
/// connections stays one DEM per copy), and nothing is shared between
/// copies or with Obj. Files are opened again by each copy; file names
/// are copied as absolute paths (the archive write directory is cleared
/// for the write, even when called inside a file write), so a copy
/// opens the same files whatever the current directory. Memory backed
/// data (a MemoryDem, a MemoryRasterImage) is copied in memory.
///
/// Call it before the parallel region, from one thread: the copies are
/// made serially. Obj must not change while it is written. A null Obj
/// gives Number null pointers. A python subclass is copied through its
/// pickle, which needs the GIL. Throws if Obj (or something it holds)
/// can't be serialized, or if the library was built without boost
/// serialization.
//-----------------------------------------------------------------------

template<class T>
  requires std::derived_from<T, GenericObject>
[[nodiscard]] std::vector<std::shared_ptr<T>>
per_thread_copy(const std::shared_ptr<T>& Obj, int Number)
{
  if(Number < 0)
    throw Exception("per_thread_copy: Number must be >= 0");
  std::vector<std::shared_ptr<T>> res;
  res.reserve(static_cast<std::size_t>(Number));
  if(!Obj) {
    res.resize(static_cast<std::size_t>(Number));
    return res;
  }
  if(Number == 0)
    return res;
  const std::string data = per_thread_copy_write(Obj);
  for(int i = 0; i < Number; ++i) {
    auto p = std::dynamic_pointer_cast<T>(per_thread_copy_read(data));
    if(!p)
      throw Exception("per_thread_copy: the copy isn't the type of the "
                      "original");
    res.push_back(std::move(p));
  }
  return res;
}

//-----------------------------------------------------------------------
/// Like parallel_row_blocks, for work that uses one object (and
/// everything it holds): f(Obj_for_task, Task, Istart, Iend), where
/// Obj_for_task is a const T& to use in that task only.
///
/// What each task gets depends on Obj->thread_safety():
/// - THREAD_SAFE: Obj itself, in every task.
/// - COPYABLE: its own copy (per_thread_copy), made in this thread
///   before the tasks start, and only if the call uses more than one
///   task. The copies are deleted when we return.
/// - NOT_THREAD_SAFE: Obj, with one task (so serially, in this thread),
///   counted in ThreadPool::serial_run_count (thread_unsafe_reason says
///   why).
/// A call that wouldn't use threads anyway (one task or row, one pool
/// thread, or called from inside a task) runs as one task with Obj,
/// without checking it.
///
/// The caller promises what parallel_row_blocks_if_safe asks for: f
/// uses only Obj_for_task (and what it holds) of the geocal objects,
/// only its const functions (apart from any its class documents as
/// needing exclusive use), and nothing changes Obj until we return.
/// Several objects that the work uses together go in one object that
/// holds them, so they are copied together (and what they share stays
/// shared in each copy). Obj must not be null.
//-----------------------------------------------------------------------

template<class T, class F>
  requires std::derived_from<T, GenericObject>
void parallel_row_blocks_copied(const std::shared_ptr<T>& Obj, int Number_row,
                                int Number_task, F f)
{
  if(!Obj)
    throw Exception("parallel_row_blocks_copied: Obj must not be null");
  const int ntask = std::max(std::min(Number_task, Number_row), 1);
  if(ntask == 1 || ThreadPool::thread_pool().number_thread() == 1 ||
     ThreadPool::inside_task()) {
    parallel_row_blocks(Number_row, 1, [&](int Task, int Istart, int Iend) {
      f(std::as_const(*Obj), Task, Istart, Iend);
    });
    return;
  }
  switch(Obj->thread_safety()) {
  case ThreadSafety::THREAD_SAFE:
    parallel_row_blocks(Number_row, ntask, [&](int Task, int Istart, int Iend) {
      f(std::as_const(*Obj), Task, Istart, Iend);
    });
    return;
  case ThreadSafety::COPYABLE: {
    const std::vector<std::shared_ptr<T>> copies = per_thread_copy(Obj, ntask);
    parallel_row_blocks(Number_row, ntask, [&](int Task, int Istart, int Iend) {
      f(std::as_const(*copies[static_cast<std::size_t>(Task)]), Task, Istart,
        Iend);
    });
    return;
  }
  case ThreadSafety::NOT_THREAD_SAFE:
    break;
  }
  ThreadPool::count_serial_run();
  parallel_row_blocks(Number_row, 1, [&](int Task, int Istart, int Iend) {
    f(std::as_const(*Obj), Task, Istart, Iend);
  });
}
}
