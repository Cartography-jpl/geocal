#include "unit_test_support.h"
#include "with_parameter.h"

using namespace GeoCal;
using namespace blitz;

namespace {
// Simple class with parameters, which has a mask and keeps its derivative.
class ToyParm : public virtual WithParameter {
public:
  ToyParm(const Array<double, 1>& P, const Array<bool, 1>& Mask)
    : p_(P.copy()), mask_(Mask.copy())
  {
  }
  ArrayAd<double, 1> parameter_with_derivative() const override { return p_; }
  void parameter_with_derivative(const ArrayAd<double, 1>& P) override
  {
    if(P.rows() != p_.rows())
      throw Exception("Wrong size");
    p_.reference(P.copy());
  }
  Array<bool, 1> parameter_mask() const override { return mask_; }
  void parameter_mask(const Array<bool, 1>& M) override
  {
    mask_.reference(M.copy());
  }
  std::vector<std::string> parameter_name() const override
  {
    std::vector<std::string> res;
    res.reserve(static_cast<std::size_t>(p_.rows()));
    for(int i = 0; i < p_.rows(); ++i)
      res.push_back("toy " + std::to_string(i));
    return res;
  }
  ArrayAd<double, 1> p_;
  Array<bool, 1> mask_;
};

// No parameters at all
class NoParm : public virtual WithParameter {};

std::shared_ptr<ToyParm> toy(double a, double b, double c, bool m0, bool m1,
                             bool m2)
{
  Array<double, 1> p(3);
  p = a, b, c;
  Array<bool, 1> m(3);
  m = m0, m1, m2;
  return std::make_shared<ToyParm>(p, m);
}
}

BOOST_FIXTURE_TEST_SUITE(with_parameter, GlobalFixture)

BOOST_AUTO_TEST_CASE(defaults)
{
  NoParm np;
  BOOST_CHECK_EQUAL(np.parameter().rows(), 0);
  BOOST_CHECK_EQUAL(np.parameter_with_derivative().rows(), 0);
  BOOST_CHECK_EQUAL(np.parameter_name().size(), 0u);
  BOOST_CHECK_EQUAL(np.parameter_mask().rows(), 0);
  BOOST_CHECK_EQUAL(np.parameter_subset().rows(), 0);
  // Setting a parameter on a class with no parameters is ignored here
  np.parameter(Array<double, 1>(0));
}

BOOST_AUTO_TEST_CASE(subset)
{
  auto t = toy(1.0, 2.0, 3.0, true, false, true);
  Array<double, 1> p = t->parameter();
  BOOST_CHECK_EQUAL(p.rows(), 3);
  BOOST_CHECK_EQUAL(p(1), 2.0);
  Array<double, 1> ps = t->parameter_subset();
  BOOST_CHECK_EQUAL(ps.rows(), 2);
  BOOST_CHECK_EQUAL(ps(0), 1.0);
  BOOST_CHECK_EQUAL(ps(1), 3.0);
  std::vector<std::string> n = t->parameter_name_subset();
  BOOST_CHECK_EQUAL(n.size(), 2u);
  BOOST_CHECK_EQUAL(n[0], "toy 0");
  BOOST_CHECK_EQUAL(n[1], "toy 2");
  Array<double, 1> newp(2);
  newp = 10.0, 30.0;
  t->parameter_subset(newp);
  p.reference(t->parameter());
  BOOST_CHECK_EQUAL(p(0), 10.0);
  BOOST_CHECK_EQUAL(p(1), 2.0); // masked out, unchanged
  BOOST_CHECK_EQUAL(p(2), 30.0);
  // Wrong size
  BOOST_CHECK_THROW(t->parameter_subset(Array<double, 1>(3)), Exception);
  // Mask of wrong size
  Array<double, 1> pp(3);
  pp = 1, 2, 3;
  Array<bool, 1> bm(2);
  bm = true, true;
  ToyParm bad(pp, bm);
  BOOST_CHECK_THROW(bad.parameter_subset(), Exception);
  BOOST_CHECK_THROW(bad.parameter_name_subset(), Exception);
  BOOST_CHECK_THROW(bad.parameter_with_derivative_subset(), Exception);
}

BOOST_AUTO_TEST_CASE(subset_with_derivative)
{
  auto t = toy(1.0, 2.0, 3.0, true, false, true);
  t->add_identity_gradient();
  // The subset has 2 elements, so identity is 2 x 2 for the 3 element
  // parameter: only masked elements get a gradient.
  ArrayAd<double, 1> pfull = t->parameter_with_derivative();
  BOOST_CHECK_EQUAL(pfull.number_variable(), 2);
  BOOST_CHECK_EQUAL(pfull.jacobian()(0, 0), 1.0);
  BOOST_CHECK_EQUAL(pfull.jacobian()(0, 1), 0.0);
  BOOST_CHECK_EQUAL(pfull.jacobian()(2, 1), 1.0);
  BOOST_CHECK_EQUAL(pfull.jacobian()(2, 0), 0.0);
  BOOST_CHECK_EQUAL(pfull.jacobian()(1, 0), 0.0);
  BOOST_CHECK_EQUAL(pfull.jacobian()(1, 1), 0.0);
  ArrayAd<double, 1> ps = t->parameter_with_derivative_subset();
  BOOST_CHECK_EQUAL(ps.rows(), 2);
  BOOST_CHECK_EQUAL(ps.value()(1), 3.0);
  BOOST_CHECK_EQUAL(ps.jacobian()(1, 1), 1.0);
  BOOST_CHECK_THROW(
      t->parameter_with_derivative_subset(ArrayAd<double, 1>(3, 0)), Exception);
}

BOOST_AUTO_TEST_CASE(nested)
{
  WithParameterNested n;
  BOOST_CHECK_EQUAL(n.parameter().rows(), 0);
  auto t1 = toy(1.0, 2.0, 3.0, true, true, false);
  auto t2 = toy(4.0, 5.0, 6.0, false, true, true);
  std::shared_ptr<WithParameter> np = std::make_shared<NoParm>();
  n.add_object(t1);
  n.add_object(np);
  n.add_object(t2);
  Array<double, 1> p = n.parameter();
  BOOST_CHECK_EQUAL(p.rows(), 6);
  for(int i = 0; i < 6; ++i)
    BOOST_CHECK_EQUAL(p(i), i + 1.0);
  std::vector<std::string> nm = n.parameter_name();
  BOOST_CHECK_EQUAL(nm.size(), 6u);
  BOOST_CHECK_EQUAL(nm[3], "toy 0");
  Array<bool, 1> m = n.parameter_mask();
  BOOST_CHECK_EQUAL(m.rows(), 6);
  BOOST_CHECK(m(0) && m(1) && !m(2) && !m(3) && m(4) && m(5));
  BOOST_CHECK_EQUAL(n.parameter_subset().rows(), 4);
  Array<double, 1> pn(6);
  pn = 10, 20, 30, 40, 50, 60;
  n.parameter(pn);
  BOOST_CHECK_EQUAL(t1->parameter()(2), 30.0);
  BOOST_CHECK_EQUAL(t2->parameter()(0), 40.0);
  BOOST_CHECK_THROW(n.parameter(Array<double, 1>(5)), Exception);
  // Derivatives. Objects with differing numbers of variables
  t1->add_identity_gradient(); // 2 variables
  t2->add_identity_gradient(); // 2 variables
  ArrayAd<double, 1> pd = n.parameter_with_derivative();
  BOOST_CHECK_EQUAL(pd.rows(), 6);
  BOOST_CHECK_EQUAL(pd.number_variable(), 2);
  BOOST_CHECK_EQUAL(pd.jacobian()(1, 1), 1.0);
  BOOST_CHECK_EQUAL(pd.jacobian()(5, 1), 1.0);
  ArrayAd<double, 1> pdn(6, 2);
  pdn.value() = 1, 2, 3, 4, 5, 6;
  pdn.jacobian() = 0;
  pdn.jacobian()(0, 0) = 7.0;
  pdn.jacobian()(5, 1) = 9.0;
  n.parameter_with_derivative(pdn);
  BOOST_CHECK_EQUAL(t1->parameter_with_derivative().jacobian()(0, 0), 7.0);
  BOOST_CHECK_EQUAL(t2->parameter_with_derivative().jacobian()(2, 1), 9.0);
  BOOST_CHECK_EQUAL(t2->parameter()(2), 6.0);
  BOOST_CHECK_THROW(n.parameter_with_derivative(ArrayAd<double, 1>(5, 0)),
                    Exception);
  n.clear_object();
  BOOST_CHECK_EQUAL(n.parameter().rows(), 0);
}

BOOST_AUTO_TEST_CASE(share)
{
  WithParameterShare s;
  BOOST_CHECK_THROW(s.parameter(), Exception);
  BOOST_CHECK_THROW(s.parameter(Array<double, 1>(0)), Exception);
  BOOST_CHECK_THROW(s.parameter_with_derivative(), Exception);
  BOOST_CHECK_THROW(s.parameter_with_derivative(ArrayAd<double, 1>(0, 0)),
                    Exception);
  BOOST_CHECK_THROW(s.parameter_name(), Exception);
  auto t1 = toy(1.0, 2.0, 3.0, true, false, true);
  auto t2 = toy(1.0, 2.0, 3.0, true, false, true);
  s.add_object(t1);
  s.add_object(t2);
  BOOST_CHECK_EQUAL(s.parameter().rows(), 3);
  BOOST_CHECK_EQUAL(s.parameter_name().size(), 3u);
  // Mask comes from the first object
  Array<bool, 1> m = s.parameter_mask();
  BOOST_CHECK(m(0) && !m(1) && m(2));
  // Read live (decision D9, finding 154: a copy taken when the first
  // object was added)
  t1->mask_(0) = false;
  BOOST_CHECK(!s.parameter_mask()(0));
  t1->mask_(0) = true;
  // Setting the share's mask sets every object's
  Array<bool, 1> m2(3);
  m2 = true, true, false;
  s.parameter_mask(m2);
  BOOST_CHECK(s.parameter_mask()(1));
  BOOST_CHECK(t1->parameter_mask()(1) && !t1->parameter_mask()(2));
  BOOST_CHECK(t2->parameter_mask()(1) && !t2->parameter_mask()(2));
  BOOST_CHECK_THROW(s.parameter_mask(Array<bool, 1>(2)), Exception);
  // Setting the shared parameter sets every object
  Array<double, 1> p(3);
  p = 7, 8, 9;
  s.parameter(p);
  BOOST_CHECK_EQUAL(t1->parameter()(1), 8.0);
  BOOST_CHECK_EQUAL(t2->parameter()(1), 8.0);
  ArrayAd<double, 1> pd(3, 1);
  pd.value() = 1, 2, 3;
  pd.jacobian() = 4, 5, 6;
  s.parameter_with_derivative(pd);
  BOOST_CHECK_EQUAL(t1->parameter_with_derivative().jacobian()(2, 0), 6.0);
  BOOST_CHECK_EQUAL(t2->parameter_with_derivative().jacobian()(2, 0), 6.0);
  BOOST_CHECK_EQUAL(s.parameter_with_derivative().jacobian()(1, 0), 5.0);
  s.clear_object();
  BOOST_CHECK_THROW(s.parameter(), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<WithParameterNested> n =
      std::make_shared<WithParameterNested>();
  n->add_object(std::make_shared<WithParameter>());
  std::string d = serialize_write_string(n);
  std::shared_ptr<WithParameterNested> nr =
      serialize_read_string<WithParameterNested>(d);
  BOOST_CHECK_EQUAL(nr->parameter().rows(), 0);
  std::shared_ptr<WithParameterShare> s =
      std::make_shared<WithParameterShare>();
  s->add_object(std::make_shared<WithParameter>());
  std::string d2 = serialize_write_string(s);
  std::shared_ptr<WithParameterShare> sr =
      serialize_read_string<WithParameterShare>(d2);
  BOOST_CHECK_EQUAL(sr->parameter().rows(), 0);
  BOOST_CHECK_EQUAL(sr->parameter_mask().rows(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
