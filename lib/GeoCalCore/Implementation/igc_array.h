#pragma once
#include "igc_collection.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a IgcCollection that is just an array of independent
  ImageGroundConnection.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE), so the const
  functions can be called from several threads at once if the
  ImageGroundConnections can. subset() only makes a new array of the
  same connections (it registers no observers). The non-const
  functions (add_igc, add_identity_gradient, the parameter setters)
  need exclusive use.
*******************************************************************/

class IgcArray : public virtual IgcCollection,
                 public virtual WithParameterNested {
public:
  GEOCAL_THREAD_SAFE(IgcArray)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add_objects(Res);
    for(const auto& i : igc_list)
      thread_safety_add(Res, i);
  }
  explicit IgcArray(
      const std::vector<std::shared_ptr<ImageGroundConnection>>& Igc_list,
      bool Assume_igc_independent = true);
  int number_image() const override
  {
    return static_cast<int>(igc_list.size());
  }
  std::shared_ptr<ImageGroundConnection>
  image_ground_connection(int Image_index) const override
  {
    range_check(Image_index, 0, number_image());
    return igc_list[static_cast<std::size_t>(Image_index)];
  }
  void print(std::ostream& Os) const override;
  std::shared_ptr<IgcCollection>
  subset(const std::vector<int>& Index_set) const override;

  blitz::Array<double, 1> parameter() const override
  {
    return WithParameterNested::parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    WithParameterNested::parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return WithParameterNested::parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    WithParameterNested::parameter_with_derivative(Parm);
  }
  void add_identity_gradient() override;
  blitz::Array<double, 2>
  image_coordinate_jac_parm(int Image_index,
                            const CartesianFixed& Gc) const override;
  blitz::Array<double, 2> collinearity_residual_jacobian(
      int Image_index, const GroundCoordinate& Gc,
      const ImageCoordinate& Ic_actual) const override;

  //-----------------------------------------------------------------------
  /// Add a igc. Sometimes it is easier to build IgcArray up
  //-----------------------------------------------------------------------

  virtual void add_igc(const std::shared_ptr<ImageGroundConnection>& Igc)
  {
    igc_list.push_back(Igc);
    add_object(Igc);
  }

  //-----------------------------------------------------------------------
  /// Return assumption about ImageGroundConnection being
  /// independent. If they are, then we can get a optimization in the
  /// jacobian calculation to speed it up. If they aren't (e.g., they
  /// share a common Orbit that has been added to the
  /// WithParameterNested), that is fine. We just take longer to do the
  /// calculation. But we need to know this to avoid making an incorrect
  /// optimization.
  //-----------------------------------------------------------------------
  bool assume_igc_independent() const { return assume_igc_independent_; }
  void assume_igc_independent(bool v) { assume_igc_independent_ = v; }
protected:
  std::vector<std::shared_ptr<ImageGroundConnection>> igc_list;
  bool assume_igc_independent_{};
  IgcArray() = default;
private:
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(IgcArray);
GEOCAL_CLASS_VERSION(IgcArray, 1);
