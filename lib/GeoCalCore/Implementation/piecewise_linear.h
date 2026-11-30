#pragma once
#include "with_parameter.h"
#include "geocal_time.h"
#include <blitz/array.h>

namespace GeoCal {
/****************************************************************/ /**
  This is a piecewise linear/constant function.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/
class PiecewiseLinear : public WithParameter,
                        public Printable<PiecewiseLinear> {
public:
  GEOCAL_THREAD_SAFE(PiecewiseLinear)
  enum FunctionType { LINEAR, CONSTANT, LINEAR_TO_ZERO };
  PiecewiseLinear(const blitz::Array<Time, 1>& X, const ArrayAd<double, 1>& Y,
                  const blitz::Array<int, 1>& T);
  PiecewiseLinear(const std::vector<Time>& X, const blitz::Array<int, 1>& T);

  ~PiecewiseLinear() override = default;
  PiecewiseLinear(const PiecewiseLinear& P)
    : GenericObject(P), WithParameter(P), Printable<PiecewiseLinear>(P),
      x_(P.x_.copy()), y_(P.y_.copy()), t_(P.t_.copy()), pm_(P.pm_.copy()),
      parameter_size_(P.parameter_size_)
  {
  }
  PiecewiseLinear() = default;
  PiecewiseLinear& operator=(const PiecewiseLinear&) = delete;
  double value(const Time& x) const;
  AutoDerivative<double>
  value_with_derivative(const TimeWithDerivative& X) const;
  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  virtual void print(std::ostream& Os) const;
  blitz::Array<bool, 1> parameter_mask() const override { return pm_; }
  void parameter_mask(const blitz::Array<bool, 1>& Pm) override;
private:
  int first_not_less(const Time& x) const;
  blitz::Array<Time, 1> x_;
  ArrayAd<double, 1> y_;
  blitz::Array<int, 1> t_;
  blitz::Array<bool, 1> pm_;
  int parameter_size_{};
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(PiecewiseLinear);
GEOCAL_CLASS_VERSION(PiecewiseLinear, 1);
