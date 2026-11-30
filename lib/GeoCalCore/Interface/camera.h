#pragma once
#include "constant.h"
#include "frame_coordinate.h"
#include "look_vector.h"
#include "observer.h"
#include "array_ad.h"
#include "with_parameter.h"
#include "geocal_quaternion.h"
#include <blitz/array.h>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  This class models a frame camera. It is used to convert ScLookVector
  to FrameCoordinate and vice versa.

  Other objects may depend on the Camera, and should be updated
  when the Camera is updated. To facilitate that, this class in
  an Oberverable, and objects can add themselves as Observers to be
  notified when the Camera is updated.

  Thread safety: depends on the derived class (see its comment). A
  python subclass is never thread safe.
*******************************************************************/

class Camera : public Printable<Camera>,
               public Observable<Camera>,
               public WithParameter {
public:
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Camera() = default;

  void add_observer(Observer<Camera>& Obs) override
  {
    add_observer_do(Obs, *this);
  }
  void remove_observer(Observer<Camera>& Obs) override
  {
    remove_observer_do(Obs, *this);
  }
  ~Camera() override = default;
protected:
  //-----------------------------------------------------------------------
  /// A copy starts with no observers: Observable can't be copied (its
  /// observers registered with the original, not the copy). This lets
  /// derived cameras be copied (QuaternionCamera's %copyctor, for
  /// python's QuaternionCamera(other)).
  //-----------------------------------------------------------------------

  Camera(const Camera& C)
    : GenericObject(C), Printable<Camera>(C), Observable<Camera>(),
      WithParameter(C)
  {
  }
  Camera& operator=(const Camera&) = delete;

public:
  //-----------------------------------------------------------------------
  /// This is the integration time in seconds.
  ///
  /// The integration time is how long it takes the camera to collect
  /// data. It is important to model this, so that we can include
  /// movement of the spacecraft while the camera is in the middle of
  /// collecting data. If the integration time is very short, or if a
  /// particular derived class doesn't wish to model this, then the
  /// integration time can be set to 0 seconds.
  ///
  /// The default version returns 0.0.
  //-----------------------------------------------------------------------

  virtual double integration_time(int UNUSED(Band)) const { return 0.0; }

  //-----------------------------------------------------------------------
  /// Number of bands in camera.
  //-----------------------------------------------------------------------

  virtual int number_band() const { return 1; };

  //-----------------------------------------------------------------------
  /// Number of lines in camera for given band.
  //-----------------------------------------------------------------------

  virtual int number_line(int Band) const = 0;

  //-----------------------------------------------------------------------
  /// Number of samples in camera for given band.
  //-----------------------------------------------------------------------

  virtual int number_sample(int Band) const = 0;

  //-----------------------------------------------------------------------
  /// This converts from ScLookVector to FrameCoordinate for a given
  /// band. Note that the FrameCoordinate may be outside of the range
  /// (0, number_line(band) - 1), (0, number_sample(band) - 1), this
  /// just means the look vector is not with the active portion of the
  /// camera (i.e., it is not seen).
  //-----------------------------------------------------------------------

  virtual FrameCoordinate frame_coordinate(const ScLookVector& Sl,
                                           int Band) const = 0;

  //-----------------------------------------------------------------------
  /// Variation of frame_coordinate that both propagate derivative
  /// information in the ScLookVector and adds in any derivatives from
  /// the parameters.
  //-----------------------------------------------------------------------

  virtual FrameCoordinateWithDerivative
  frame_coordinate_with_derivative(const ScLookVectorWithDerivative& Sl,
                                   int Band) const = 0;

  //-----------------------------------------------------------------------
  /// This is similar to frame_coordinate, except it only calculates the
  /// line coordinate. For some camera models, it is more expensive to
  /// calculate the sample number than the line (e.g., MISR camera needs
  /// to use the pixel-theta measurements). For functions that only need
  /// the line information, it is wasteful to do the full calculation.
  ///
  /// The default version of this function just calls frame_coordinate
  /// and returns the line portion, but a derived class can override
  /// this default with a faster way of calculation the line
  /// information.
  //-----------------------------------------------------------------------

  virtual double frame_line_coordinate(const ScLookVector& Sl, int Band) const
  {
    return frame_coordinate(Sl, Band).line;
  }

  //-----------------------------------------------------------------------
  /// Convert from FrameCoordinate to ScLookVector. It is perfectly
  /// allowable for F.line to be outside the range (0, number_line(band)
  /// - 1) or for F.sample to be outside the range (0,
  /// number_sample(band) - 1). The conversion will just act as if the
  /// camera has infinite extent.
  //-----------------------------------------------------------------------

  virtual ScLookVector sc_look_vector(const FrameCoordinate& F,
                                      int Band) const = 0;

  //-----------------------------------------------------------------------
  /// Variation of sc_look_vector that both propagate derivative
  /// information in the FrameCoordinate and adds in any derivatives from
  /// the parameters.
  //-----------------------------------------------------------------------

  virtual ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const FrameCoordinateWithDerivative& F,
                                 int Band) const = 0;

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const { Os << "Camera"; }

private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is an adapter of a Camera, that presents a subset of the
  full camera as a smaller camera.

  We observe the full camera, and pass its changes on to our own
  observers.
*******************************************************************/

class SubCamera : public Camera, public Observer<Camera> {
public:
  SubCamera(const std::shared_ptr<Camera>& Cam, int Start_line,
            int Start_sample, int Number_line, int Number_sample)
    : cam_(Cam), start_line_(Start_line), start_sample_(Start_sample),
      number_line_(Number_line), number_sample_(Number_sample)
  {
    cam_->add_observer(*this);
  }

  //-----------------------------------------------------------------------
  /// The full camera changed: tell our observers.
  //-----------------------------------------------------------------------

  void notify_update(const Camera& UNUSED(Cam)) override
  {
    notify_update_do(*this);
  }
  double integration_time(int Band) const override
  {
    return cam_->integration_time(Band);
  }
  int number_band() const override { return cam_->number_band(); }
  int number_line(int UNUSED(Band)) const override { return number_line_; }
  int number_sample(int UNUSED(Band)) const override { return number_sample_; }
  FrameCoordinate frame_coordinate(const ScLookVector& Sl,
                                   int Band) const override
  {
    FrameCoordinate fc = cam_->frame_coordinate(Sl, Band);
    fc.line -= start_line_;
    fc.sample -= start_sample_;
    return fc;
  }
  FrameCoordinateWithDerivative
  frame_coordinate_with_derivative(const ScLookVectorWithDerivative& Sl,
                                   int Band) const override
  {
    FrameCoordinateWithDerivative fc =
        cam_->frame_coordinate_with_derivative(Sl, Band);
    fc.line -= start_line_;
    fc.sample -= start_sample_;
    return fc;
  }
  double frame_line_coordinate(const ScLookVector& Sl, int Band) const override
  {
    return cam_->frame_coordinate(Sl, Band).line - start_line_;
  }
  ScLookVector sc_look_vector(const FrameCoordinate& F, int Band) const override
  {
    FrameCoordinate fc = F;
    fc.line += start_line_;
    fc.sample += start_sample_;
    return cam_->sc_look_vector(fc, Band);
  }
  ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const FrameCoordinateWithDerivative& F,
                                 int Band) const override
  {
    FrameCoordinateWithDerivative fc = F;
    fc.line += start_line_;
    fc.sample += start_sample_;
    return cam_->sc_look_vector_with_derivative(fc, Band);
  }

  //-----------------------------------------------------------------------
  /// The parameters are those of the full camera (finding 175: there
  /// were none, so a fit through a SubCamera fitted nothing). Setting
  /// them sets the full camera's, whose notification we pass on to our
  /// observers.
  //-----------------------------------------------------------------------

  blitz::Array<double, 1> parameter() const override
  {
    return cam_->parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    cam_->parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return cam_->parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    cam_->parameter_with_derivative(Parm);
  }
  std::vector<std::string> parameter_name() const override
  {
    return cam_->parameter_name();
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    return cam_->parameter_mask();
  }
  void print(std::ostream& Os) const override;
  const std::shared_ptr<Camera>& full_camera() const { return cam_; }
  int start_line() const { return start_line_; }
  int start_sample() const { return start_sample_; }
private:
  std::shared_ptr<Camera> cam_;
  int start_line_{}, start_sample_{}, number_line_{}, number_sample_{};
  SubCamera() = default;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a simple Camera. It is not intended as a realistic
  camera model, but rather as supplying a simple class to use for
  testing. The defaults are for the nominal MISR DF camera, red band.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class SimpleCamera : public Camera {
public:
  GEOCAL_THREAD_SAFE(SimpleCamera)
  explicit SimpleCamera(double Beta = 58 * Constant::deg_to_rad,
                        double Delta = -2.7 * Constant::deg_to_rad,
                        double Epsilon = 0, double Focal = 123.8e-3,
                        double line_pitch = 18e-6, double sample_pitch = 21e-6,
                        int Number_line = 1, int Number_sample = 1504);

  //-----------------------------------------------------------------------
  /// Number of bands in camera.
  //-----------------------------------------------------------------------

  int number_band() const override { return 1; }

  //-----------------------------------------------------------------------
  /// Number of lines in camera for given band.
  //-----------------------------------------------------------------------

  int number_line(int UNUSED(Band)) const override { return nline; }

  //-----------------------------------------------------------------------
  /// Number of samples in camera for given band.
  //-----------------------------------------------------------------------

  int number_sample(int UNUSED(Band)) const override { return nsample; }
  FrameCoordinate frame_coordinate(const ScLookVector& Sl,
                                   int Band) const override;
  FrameCoordinateWithDerivative
  frame_coordinate_with_derivative(const ScLookVectorWithDerivative& Sl,
                                   int Band) const override;
  ScLookVector sc_look_vector(const FrameCoordinate& F,
                              int Band) const override;
  ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const FrameCoordinateWithDerivative& F,
                                 int Band) const override;
  void print(std::ostream& Os) const override;
  double beta() const { return beta_; }
  double delta() const { return delta_; }
  double epsilon() const { return epsilon_; }
  double focal_length() const { return focal_; }
  double line_pitch() const { return line_pitch_; }
  double sample_pitch() const { return sample_pitch_; }
private:
  double beta_, delta_, epsilon_, focal_, line_pitch_, sample_pitch_;
  int nline, nsample;
  boost::math::quaternion<double> frame_to_sc;

  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(Camera);
GEOCAL_EXPORT_KEY(SubCamera);
GEOCAL_EXPORT_KEY(SimpleCamera);
