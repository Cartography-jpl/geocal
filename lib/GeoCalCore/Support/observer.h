#pragma once
#include "null_deleter.h"
#include "generic_object.h"
#include <memory>
#include <list>
#include <vector>
#include <iostream>
namespace GeoCal {
template<class T> class Observable;
/****************************************************************/ /**
  Simple Mixin to be and Observer of another object of class T. We get
  notified when the other object is updated.

  A note on lifetime of objects. When an Observer is destroyed, 
  nothing special needs to be done. The Observable is automatically
  notified that the Object no longer exists, and shouldn't receive 
  notify_update messages anymore. Likewise, nothing special happens
  when the Observable is destroyed, this Observe simple receives no
  more messages from that Observable since it never changes after
  it is dead.

  The relationship between Observer and Observable is m to n, a 
  Observer can be attached to any number of Observables, and likewise
  an Observable can have any number of Observers attached.

  Thread safety: not thread safe. Registering, removing and notifying
  change the Observable's list of observers without a lock; do them from
  one thread.
*******************************************************************/
template<class T> class Observer : public virtual GenericObject {
public:
  Observer() { this_obj = to_ptr(*this); }
  ~Observer() override = default;

  //-----------------------------------------------------------------------
  /// Not copyable or movable. this_obj points at this object, and the
  /// Observables we are registered with hold weak_ptrs made from it. A
  /// copy of this_obj would point at the original, so registering the
  /// copy would register the original (and the copy would never be
  /// notified). A derived class that needs copies writes its own copy
  /// constructor, calling our default constructor, and decides there
  /// whether the copy registers. (Deleting the copy also removes the
  /// implicit move, which would have the same problem.)
  //-----------------------------------------------------------------------

  Observer(const Observer&) = delete;
  Observer& operator=(const Observer&) = delete;

  //-----------------------------------------------------------------------
  /// Called when the Observed object is updated.
  //-----------------------------------------------------------------------

  virtual void notify_update(const T& UNUSED(Observed_object)) {};

  //-----------------------------------------------------------------------
  /// Called when an object is added to an Observable. Default is to
  /// do nothing.
  //-----------------------------------------------------------------------

  virtual void notify_add(T& UNUSED(Observed_object)) {}
  virtual void notify_add() {}

  //-----------------------------------------------------------------------
  /// Called when an object is removed from an Observable. Default is to
  /// do nothing.
  //-----------------------------------------------------------------------

  virtual void notify_remove(T& UNUSED(Observed_object)) {}
  virtual void notify_remove() {}

private:
  // Shared ptr that we can use to get weak_ptr to. This object has
  // exactly the same lifetime as the containing object.
  std::shared_ptr<Observer> this_obj;
  friend class Observable<T>;
};

/****************************************************************/ /**
  Mixin for a class that allows other classes to observe it
  state. When the object state has been updated, the class should
  call notify_update.

  A note on lifetime of objects. When an Observer is destroyed, 
  nothing special needs to be done. The Observable is automatically
  notified that the Object no longer exists, and shouldn't receive 
  notify_update messages anymore. Likewise, nothing special happens
  when the Observable is destroyed, this Observe simple receives no
  more messages from that Observable since it never changes after
  it is dead.

  In some cases, you might actually want the lifetime of the Observer
  to be controlled by the Observable. This would be for a class that
  has no other purpose than to observe another class, say something
  that writes out diagnostic messages whenever a StateVector is
  updated or something like that. In those cases, you can use the
  add_observer_and_keep_reference instead of just add_observer. This
  stashes a copy of the RefPtr so that as long as the Observable
  exists the registered Observer will also.

  The relationship between Observer and Observable is m to n, a 
  Observer can be attached to any number of Observables, and likewise
  an Observable can have any number of Observers attached.

  Thread safety: not thread safe, see Observer.
*******************************************************************/
template<class T> class Observable : public virtual GenericObject {
  // Only T, which derives from Observable<T>, can construct one.
  Observable() = default;
  friend T;
public:
  ~Observable() override = default;
  //-----------------------------------------------------------------------
  /// Not copyable or movable. A copy would notify the observers of the
  /// original, which never registered with it and got no notify_add,
  /// and would keep the original's add_observer_and_keep_reference
  /// observers alive too.
  //-----------------------------------------------------------------------

  Observable(const Observable&) = delete;
  Observable& operator=(const Observable&) = delete;

  //-----------------------------------------------------------------------
  /// Add an observer
  //-----------------------------------------------------------------------

  virtual void add_observer(Observer<T>& Obs) = 0;

  //-----------------------------------------------------------------------
  /// Add an observer and keep a reference to it. See the discussion in
  /// the Observer class description for details.
  //-----------------------------------------------------------------------

  void add_observer_and_keep_reference(std::shared_ptr<Observer<T>>& Obs)
  {
    ref_list.push_back(Obs);
    add_observer(*Obs);
  }

  //-----------------------------------------------------------------------
  /// Remove an observer
  //-----------------------------------------------------------------------

  virtual void remove_observer(Observer<T>& Obs) = 0;
protected:
  //-----------------------------------------------------------------------
  /// Function to call to notify Observers of a state change. The object
  /// should pass itself to this function, so it can be passed to the
  /// Observers.
  //-----------------------------------------------------------------------
  void notify_update_do(const T& Self)
  {
    clean_dead_ptr();
    for(std::weak_ptr<Observer<T>>& t : olist) {
      std::shared_ptr<Observer<T>> t2 = t.lock();
      if(t2)
        t2->notify_update(Self);
    }
  }

  //-----------------------------------------------------------------------
  /// Add an observer
  //-----------------------------------------------------------------------

  void add_observer_do(Observer<T>& Obs, T& t)
  {
    olist.push_back(std::weak_ptr<Observer<T>>(Obs.this_obj));
    Obs.notify_add(t);
    Obs.notify_add();
  }

  void add_observer_do(Observer<T>& Obs)
  {
    olist.push_back(std::weak_ptr<Observer<T>>(Obs.this_obj));
    Obs.notify_add();
  }

  class PointerEqual {
  public:
    explicit PointerEqual(Observer<T>* t) : t_(t) {}
    bool operator()(const std::weak_ptr<Observer<T>>& w)
    {
      return w.lock().get() == t_;
    }
    Observer<T>* t_;
  };

  //-----------------------------------------------------------------------
  /// Remove an observer
  //-----------------------------------------------------------------------

  void remove_observer_do(Observer<T>& Obs, T& t)
  {
    PointerEqual p(Obs.this_obj.get());
    olist.remove_if(p);
    Obs.notify_remove(t);
    Obs.notify_remove();
  }

  void remove_observer_do(Observer<T>& Obs)
  {
    PointerEqual p(Obs.this_obj.get());
    olist.remove_if(p);
    Obs.notify_remove();
  }

  class PointerDead {
  public:
    bool operator()(const std::weak_ptr<Observer<T>>& w) { return w.expired(); }
  };
  //-----------------------------------------------------------------------
  /// Remove any dead pointers.
  //-----------------------------------------------------------------------
  void clean_dead_ptr()
  {
    PointerDead p;
    olist.remove_if(p);
  }
  std::list<std::weak_ptr<Observer<T>>> olist;
  std::vector<std::shared_ptr<Observer<T>>> ref_list;
};

//-----------------------------------------------------------------------
/// Observe New, which replaces the object Observed remembers: stop
/// observing the old one (if it is still alive and isn't New) and
/// observe New (if it isn't null and isn't the old one). Observed is a
/// weak pointer, so it doesn't keep the old object alive. For a class
/// that observes an object a setter can replace.
//-----------------------------------------------------------------------

template<class T>
void observe_replace(Observer<T>& Obs, std::weak_ptr<T>& Observed,
                     const std::shared_ptr<T>& New)
{
  std::shared_ptr<T> old = Observed.lock();
  if(old == New)
    return;
  if(old)
    old->remove_observer(Obs);
  if(New)
    New->add_observer(Obs);
  Observed = New;
}
}
