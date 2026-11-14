#include "observer.h"
#include "unit_test_support.h"
#include <type_traits>

using namespace GeoCal;

class ObservableTest : public Observable<ObservableTest> {
public:
  ObservableTest() = default;
  int v() const { return v_; }
  void v(int newv)
  {
    v_ = newv;
    notify_update_do(*this);
  }
  void add_observer(Observer<ObservableTest>& Obs) override
  {
    add_observer_do(Obs, *this);
  }
  void remove_observer(Observer<ObservableTest>& Obs) override
  {
    remove_observer_do(Obs, *this);
  }
private:
  int v_{0};
};

class ObserverTest : public Observer<ObservableTest> {
public:
  ObserverTest() = default;
  int myv() const { return myv_; }
  void notify_update(const ObservableTest& T) override { myv_ = T.v(); }
private:
  int myv_{-1};
};

// Copying an observer copied its this_obj, so registering the copy
// registered the original; copying an Observable copied its observer
// list. Copying (and moving) is now a compile error.
static_assert(!std::is_copy_constructible<ObserverTest>::value &&
                  !std::is_move_constructible<ObserverTest>::value &&
                  !std::is_copy_assignable<ObserverTest>::value,
              "Observer can't be copied");
static_assert(!std::is_copy_constructible<ObservableTest>::value &&
                  !std::is_move_constructible<ObservableTest>::value &&
                  !std::is_copy_assignable<ObservableTest>::value,
              "Observable can't be copied");

BOOST_FIXTURE_TEST_SUITE(observer, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  ObservableTest t;
  ObserverTest t2;
  t.add_observer(t2);
  BOOST_CHECK_EQUAL(t2.myv(), -1);
  t.v(10);
  BOOST_CHECK_EQUAL(t2.myv(), 10);
}

BOOST_AUTO_TEST_CASE(proper_cleanup)
{
  ObservableTest t;
  boost::shared_ptr<ObserverTest> t2(new ObserverTest);
  t.add_observer(*t2);
  BOOST_CHECK_EQUAL(t2->myv(), -1);
  t.v(10);
  BOOST_CHECK_EQUAL(t2->myv(), 10);
  t2.reset();
  t.v(10);
}

// Observer that records the add and remove hooks.
//
// noinline: gcc 16 speculatively devirtualizes the hook calls made on
// every ObserverTest in this file to these overrides, inlines them in
// the guarded branch, and then warns that the counters lie past the end
// of an ObserverTest (a false -Warray-bounds, which fails the -Werror
// build). Not inlining them leaves nothing to warn about.
class ObserverHooks : public ObserverTest {
public:
  ObserverHooks() = default;
  [[gnu::noinline]] void notify_add(ObservableTest&) override { ++nadd_obj; }
  [[gnu::noinline]] void notify_add() override { ++nadd; }
  [[gnu::noinline]] void notify_remove(ObservableTest&) override
  {
    ++nremove_obj;
  }
  [[gnu::noinline]] void notify_remove() override { ++nremove; }
  int nadd{0}, nremove{0}, nadd_obj{0}, nremove_obj{0};
};

BOOST_AUTO_TEST_CASE(remove_observer)
{
  ObservableTest t;
  ObserverHooks o;
  t.add_observer(o);
  BOOST_CHECK_EQUAL(o.nadd, 1);
  BOOST_CHECK_EQUAL(o.nadd_obj, 1);
  t.v(5);
  BOOST_CHECK_EQUAL(o.myv(), 5);
  t.remove_observer(o);
  BOOST_CHECK_EQUAL(o.nremove, 1);
  BOOST_CHECK_EQUAL(o.nremove_obj, 1);
  // No longer notified
  t.v(6);
  BOOST_CHECK_EQUAL(o.myv(), 5);
}

BOOST_AUTO_TEST_CASE(multiple_observers)
{
  ObservableTest t;
  ObserverTest a, b, c;
  t.add_observer(a);
  t.add_observer(b);
  t.add_observer(c);
  t.v(3);
  BOOST_CHECK_EQUAL(a.myv(), 3);
  BOOST_CHECK_EQUAL(b.myv(), 3);
  BOOST_CHECK_EQUAL(c.myv(), 3);
  // Removing one leaves the others alone
  t.remove_observer(b);
  t.v(4);
  BOOST_CHECK_EQUAL(a.myv(), 4);
  BOOST_CHECK_EQUAL(b.myv(), 3);
  BOOST_CHECK_EQUAL(c.myv(), 4);
}

BOOST_AUTO_TEST_CASE(keep_reference)
{
  // With add_observer_and_keep_reference, the observable holds a
  // reference so the observer stays alive after our pointer goes away.
  ObservableTest t;
  boost::shared_ptr<ObserverTest> o(new ObserverTest);
  boost::shared_ptr<Observer<ObservableTest>> oref = o;
  t.add_observer_and_keep_reference(oref);
  oref.reset();
  boost::weak_ptr<ObserverTest> w = o;
  o.reset();
  BOOST_CHECK(!w.expired());
  t.v(8);
  BOOST_CHECK_EQUAL(w.lock()->myv(), 8);
}

BOOST_AUTO_TEST_SUITE_END()
