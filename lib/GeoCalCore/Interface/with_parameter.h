#pragma once
#include "array_ad.h"
#include <vector>
#include <memory>

namespace GeoCal {
/****************************************************************/ /**
  It is common for a class to have some set of parameters that 
  control behavior, which we may then fit with something like the
  SBA. It can also be useful for only a subset of those parameter to
  be active. This mixin class supplies this functionality.
*******************************************************************/
// Copy without move on purpose, as GenericObject: this is a virtual base,
// where a move assignment can run more than once (gcc's
// -Wvirtual-move-assign), so a move copies.
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class WithParameter : public virtual GenericObject {
public:
  WithParameter() = default;
  WithParameter(const WithParameter&) = default;
  WithParameter& operator=(const WithParameter&) = default;
  ~WithParameter() override = default;

  //-----------------------------------------------------------------------
  /// Return the parameters.
  //-----------------------------------------------------------------------

  virtual blitz::Array<double, 1> parameter() const
  { // Default is to return parameter_with_derivative and strip off
    // the jacobian.
    return parameter_with_derivative().value();
  }

  //-----------------------------------------------------------------------
  /// Set the value of the parameters.
  //-----------------------------------------------------------------------

  virtual void parameter(const blitz::Array<double, 1>& Parm)
  {
    // Default is to call parameter_with_derivative and set an
    // empty Jacobian.
    parameter_with_derivative(Parm);
  }

  //-----------------------------------------------------------------------
  /// Return parameters, including derivatives. The derivatives can be
  /// with respect to whatever variables you like, this class just
  /// handles propagating the derivatives.
  //-----------------------------------------------------------------------

  virtual ArrayAd<double, 1> parameter_with_derivative() const
  { // Default is no parameters.
    return blitz::Array<double, 1>(0);
  }

  //-----------------------------------------------------------------------
  /// Set the value of the parameters, including derivatives of the
  /// parameter. Useful for doing Jacobian calculations.
  //-----------------------------------------------------------------------

  virtual void parameter_with_derivative(const ArrayAd<double, 1>& UNUSED(Parm))
  {
    // Default is do nothing
  }

  //-----------------------------------------------------------------------
  /// Descriptive name of each parameter.
  //-----------------------------------------------------------------------

  virtual std::vector<std::string> parameter_name() const
  {
    std::vector<std::string> res;
    for(int i = 0; i < parameter().rows(); ++i)
      res.push_back("Parameter " + std::to_string(i));
    return res;
  }

  //-----------------------------------------------------------------------
  /// Return the parameter subset mask, where "true" means include the
  /// parameter and "false" means don't.
  //-----------------------------------------------------------------------

  virtual blitz::Array<bool, 1> parameter_mask() const
  {
    // Default is to just return all Trues. Derived classes can
    // override this.
    blitz::Array<bool, 1> res(parameter().rows());
    res = true;
    return res;
  }

  //-----------------------------------------------------------------------
  /// Set the parameter mask. Not every class can: the default raises.
  /// (WithParameterShare sets the mask of each of its objects through
  /// this.)
  //-----------------------------------------------------------------------

  virtual void parameter_mask(const blitz::Array<bool, 1>& UNUSED(M))
  {
    throw Exception("This object's parameter mask can't be set directly");
  }
  virtual blitz::Array<double, 1> parameter_subset() const;
  virtual void parameter_subset(const blitz::Array<double, 1>& P);
  virtual ArrayAd<double, 1> parameter_with_derivative_subset() const;
  virtual void parameter_with_derivative_subset(const ArrayAd<double, 1>& P);
  virtual std::vector<std::string> parameter_name_subset() const;
  virtual void add_identity_gradient();
private:
  GEOCAL_SERIALIZABLE();
};

//-----------------------------------------------------------------------
/// Put back parameters saved before a change: P_subset from
/// parameter_subset(), P_full from parameter_with_derivative(). The
/// values go back through parameter_subset; if the object has
/// parameters with gradients, those go back too (a set of plain values
/// drops them). Used by the finite difference jacobians.
//-----------------------------------------------------------------------

inline void restore_parameter(WithParameter& Obj,
                              const blitz::Array<double, 1>& P_subset,
                              const ArrayAd<double, 1>& P_full)
{
  Obj.parameter_subset(P_subset);
  if(!P_full.is_constant() && P_full.number_variable() > 0 &&
     P_full.rows() == Obj.parameter().rows())
    Obj.parameter_with_derivative(P_full);
}

/****************************************************************/ /**
  It is common for a class WithParameter to be made up of subobjects
  an just string them together (e.g., a OrbitDataImageGroundConnection 
  where the orbit and camera each have parameters). This handles this 
  simple case.
*******************************************************************/

class WithParameterNested : public virtual WithParameter {
public:
  WithParameterNested() = default;
  void add_object(const std::shared_ptr<WithParameter>& Obj)
  {
    obj_list.push_back(Obj);
  }
  void clear_object() { obj_list.resize(0); }
  blitz::Array<double, 1> parameter() const override;
  void parameter(const blitz::Array<double, 1>& Parm) override;
  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override;
protected:
  //-----------------------------------------------------------------------
  /// Append the objects added with add_object, for the
  /// thread_safety_members of a subclass marked thread safe (see
  /// GenericObject). This class doesn't override thread_safety_members
  /// itself: a class that also derives from another base that does (an
  /// ImageGroundConnection) would then have to override it, marked or
  /// not.
  //-----------------------------------------------------------------------

  void thread_safety_add_objects(std::vector<const GenericObject*>& Res) const
  {
    for(const auto& o : obj_list)
      thread_safety_add(Res, o);
  }
private:
  std::vector<std::shared_ptr<WithParameter>> obj_list;
  int total_size() const;
  int max_num_var() const;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Another issues that arises (in particular when having IgcCollection
  across multiple orbits, e.g. camera calibration for
  EcostressIgcCollection) is to have multiple objects that should all
  have the same parameter set. This handles that case.
*******************************************************************/

class WithParameterShare : public virtual WithParameter {
public:
  WithParameterShare() = default;
  void add_object(const std::shared_ptr<WithParameter>& Obj);
  void clear_object() { obj_list.resize(0); }
  blitz::Array<double, 1> parameter() const override;
  void parameter(const blitz::Array<double, 1>& Parm) override;
  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override;
  void parameter_mask(const blitz::Array<bool, 1>& M) override;
protected:
  //-----------------------------------------------------------------------
  /// Append the objects added with add_object, for the
  /// thread_safety_members of a subclass marked thread safe (see
  /// GenericObject). This class doesn't override thread_safety_members
  /// itself: a class that also derives from another base that does (an
  /// ImageGroundConnection) would then have to override it, marked or
  /// not.
  //-----------------------------------------------------------------------

  void thread_safety_add_objects(std::vector<const GenericObject*>& Res) const
  {
    for(const auto& o : obj_list)
      thread_safety_add(Res, o);
  }
private:
  std::vector<std::shared_ptr<WithParameter>> obj_list;
  // Not used: kept so archives from before decision D9 load (the mask
  // is read from the objects, see parameter_mask()).
  blitz::Array<bool, 1> parameter_mask_;
  GEOCAL_SERIALIZABLE();
};

}
GEOCAL_EXPORT_KEY(WithParameter);
GEOCAL_EXPORT_KEY(WithParameterNested);
GEOCAL_EXPORT_KEY(WithParameterShare);
