#pragma once
#include <memory>

namespace GeoCal {
/****************************************************************/ /**
  This is a class that can be used to create a shared_ptr to a
  value that does not actually claim ownership of the object. This
  won't delete anything when the pointer goes out of scope.

  Use to_ptr and const_pointer below rather than
  std::shared_ptr<T>(p, null_deleter()). They make the pointer with
  the aliasing constructor from a shared_ptr<void>. A shared_ptr<T>
  made from a raw pointer sets the weak_this of a class with
  std::enable_shared_from_this (when it isn't owned yet, e.g., a
  stack or member object), so shared_from_this() would then return
  this non-owning pointer, which dangles once the object is gone. A
  shared_ptr<void> leaves weak_this alone. Observer::this_obj is made
  by to_ptr, so this covers it too.
*******************************************************************/

struct null_deleter {
  void operator()(void const*) const {}
};

//-----------------------------------------------------------------------
/// Helper routine to get a shared_ptr from a reference. The reference
/// is not deleted when the shared_ptr is.
//-----------------------------------------------------------------------

template<class T> std::shared_ptr<T> const_pointer(const T& t)
{
  T* p = const_cast<T*>(&t);
  return std::shared_ptr<T>(
      std::shared_ptr<void>(static_cast<void*>(p), null_deleter()), p);
}

//-----------------------------------------------------------------------
/// Helper routine to get a shared_ptr from a reference. The reference
/// is not deleted when the shared_ptr is.
//-----------------------------------------------------------------------

template<class T> std::shared_ptr<T> to_ptr(T& t)
{
  return std::shared_ptr<T>(
      std::shared_ptr<void>(const_cast<void*>(static_cast<const void*>(&t)),
                            null_deleter()),
      &t);
}

}
