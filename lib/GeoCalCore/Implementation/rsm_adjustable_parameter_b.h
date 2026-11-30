#pragma once
#include "rsm_adjustable_parameter.h"
#include "local_rectangular_coordinate.h"
#include <memory>

namespace GeoCal {
class RsmId; // Forward declaration.

/****************************************************************/ /**
  It turns out the block of data that described the parameter B
  structure (e.g. which parameters are used) is used in several
  places (RSMAPB, RSMECB, RSMDCA). We pull this piece out so it
  can get reused.
*******************************************************************/

class RsmBParameterDesc : public virtual WithParameter,
                          public Printable<RsmBParameterDesc> {
  // Could make copyable, we just haven't bothered. But put this in
  // place so we don't accidentally try to copy
public:
  RsmBParameterDesc(const RsmBParameterDesc&) = delete;
  RsmBParameterDesc& operator=(const RsmBParameterDesc&) = delete;
  ~RsmBParameterDesc() override = default;
  RsmBParameterDesc() : normalization_scale_(3), normalization_offset_(3) {}
  RsmBParameterDesc(const ImageGroundConnection& Igc, double H_min,
                    double H_max);
  const std::shared_ptr<LocalRcConverter>& coordinate_converter() const
  {
    return cconv;
  }
  void coordinate_converter(const std::shared_ptr<LocalRcConverter>& V)
  {
    cconv = V;
  }
  virtual bool has_ground_coordinate_parameter() const;
  virtual void print(std::ostream& Os) const;
  virtual int naif_code() const
  {
    if(!cconv)
      throw Exception("No coordinate converter (default constructed)");
    return cconv->naif_code();
  }
  virtual void naif_code(int Naif_code);
  int number_parameter() const
  {
    if(using_basis())
      return 1;
    if(has_ground_coordinate_parameter())
      return 1;
    else
      return row_power_.rows() + col_power_.rows();
  }

  const blitz::Array<double, 1>& normalization_scale() const
  {
    return normalization_scale_;
  }
  blitz::Array<double, 1> normalization_offset() const
  {
    return normalization_offset_;
  }
  bool using_basis() const { return false; }
  const blitz::Array<int, 2>& row_power() const { return row_power_; }
  const blitz::Array<int, 2>& col_power() const { return col_power_; }
  void row_power(const blitz::Array<int, 2>& V)
  {
    check_power(V, "row_power");
    row_power_.reference(V.copy());
  }
  void col_power(const blitz::Array<int, 2>& V)
  {
    check_power(V, "col_power");
    col_power_.reference(V.copy());
  }
  std::string rsm_b_parm_tre_string() const;
  void rsm_b_parm_read_tre_string(std::istream& In);
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return parameter_;
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    parameter_.reference(Parm.copy());
  }
  // Isn't a natural name here, so for now just use the default
  // name. Perhaps we will figure out a better one.
  // virtual std::vector<std::string> parameter_name() const;

protected:
  static void check_power(const blitz::Array<int, 2>& V, const char* Name);
  void check_parameter_size() const;
  void delta_x(double x, double y, double z, double& xdelta, double& ydelta,
               double& zdelta) const;
  void delta_x(double x, double y, double z, AutoDerivative<double>& xdelta,
               AutoDerivative<double>& ydelta,
               AutoDerivative<double>& zdelta) const;
  void delta_ls(double x, double y, double z, double& lndelta,
                double& smpdelta) const;
  void delta_ls(double x, double y, double z, AutoDerivative<double>& lndelta,
                AutoDerivative<double>& smpdelta) const;
  std::shared_ptr<GroundCoordinate> convert_from_coordinate(double X, double Y,
                                                            double Z = 0) const;
  void convert_to_coordinate(const GroundCoordinate& Gc, double& X, double& Y,
                             double& Z) const;
  ArrayAd<double, 1> convert_to_cf(const AutoDerivative<double>& X,
                                   const AutoDerivative<double>& Y,
                                   const AutoDerivative<double>& Z) const;
  std::shared_ptr<LocalRcConverter> cconv;
  blitz::Array<double, 1> normalization_scale_;
  blitz::Array<double, 1> normalization_offset_;
  blitz::Array<int, 2> row_power_;
  blitz::Array<int, 2> col_power_;
  ArrayAd<double, 1> parameter_;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is used to handle the RSM adjustable parameters. This
  supports RSMAPB.

  Known limitation (accepted): only the image space adjustable
  parameters are implemented. With ground space parameters (G type in
  the TRE), calculating the correction throws an exception.
*******************************************************************/

class RsmAdjustableParameterB : public virtual RsmBParameterDesc,
                                public RsmAdjustableParameter {
public:
  explicit RsmAdjustableParameterB(
      const std::string& Image_identifier = "",
      const std::string& Rsm_support_data_edition = "fake-1",
      const std::string& Triangulation_id = "")
    : RsmAdjustableParameter(Image_identifier, Rsm_support_data_edition,
                             Triangulation_id)
  {
  }
  RsmAdjustableParameterB(const ImageGroundConnection& Igc, double H_min,
                          double H_max, const RsmId& Rsm_id,
                          const std::string& Triangulation_id = "");

  void adjustment(const GroundCoordinate& Gc,
                  std::shared_ptr<GroundCoordinate>& Gc_adjusted,
                  double& Lndelta, double& Smpdelta) const override;
  void
  adjustment_with_derivative(const GroundCoordinate& Gc,
                             ArrayAd<double, 1>& Cf_adjusted,
                             AutoDerivative<double>& Lndelta,
                             AutoDerivative<double>& Smpdelta) const override;
  std::string tre_string() const;
  static std::shared_ptr<RsmAdjustableParameterB>
  read_tre_string(const std::string& Tre_in);
  void print(std::ostream& Os) const override;

  // RsmAdjustableParameterB has two Printable bases (RsmAdjustableParameter's and RsmBParameterDesc's), which
  // made <<, print_to_string and std::format ambiguous. Use RsmAdjustableParameter's;
  // both call the same virtual print.
  using RsmAdjustableParameter::desc;
  using RsmAdjustableParameter::print_to_string;
  using RsmAdjustableParameter::print_wrapper;
  friend std::ostream& operator<<(std::ostream& Os,
                                  const RsmAdjustableParameterB& V)
  {
    V.print_wrapper(Os);
    return Os;
  }
  bool has_ground_coordinate_parameter() const override
  {
    return RsmBParameterDesc::has_ground_coordinate_parameter();
  }
  int naif_code() const override { return RsmBParameterDesc::naif_code(); }
  void naif_code(int Naif_code) override
  {
    RsmBParameterDesc::naif_code(Naif_code);
  }
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(RsmAdjustableParameterB);
GEOCAL_EXPORT_KEY(RsmBParameterDesc);
