#pragma once
#include "ground_coordinate.h"
#include "dem.h"
#include "image_coordinate.h"
#include "printable.h"
#include "raster_image.h"
#include "raster_image_multi_band.h"
#include "sub_raster_image.h"
#include "sub_raster_image_multi_band.h"
#include "raster_image_multi_band_variable.h"
#include "ground_mask.h"
#include "image_mask.h"
#include "with_parameter.h"
#include "observer.h"
#include <memory>
#include <mutex>
#include <blitz/array.h>

namespace GeoCal {
class RasterImage;

/****************************************************************/ /**
   Exception thrown if ImageGroundConnection fails to calculate a
   image coordinate.
*******************************************************************/

class ImageGroundConnectionFailed : public Exception {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Can give an optional string describing
  /// the error.
  //-----------------------------------------------------------------------

  explicit ImageGroundConnectionFailed(
      const std::string& W = "ImageGroundConnectionFailed")
    : Exception(W)
  {
  }
};

/****************************************************************/ /**
  Depending on the the data we are using, we may connect a location in
  an image to a ground location in one of several ways. For example, we
  might have a rigorous camera model and orbit data allowing us to use
  an Ipi. Or we might have a RPC (Rational Polynomial Coefficients)
  that connect an image to the ground. Or we might be working with
  data that has already been map projected, so a MapInfo gives us a
  direct connection.

  For many purposes, we don't care exactly how the connection is done,
  we just use the fact that there is a connection.

  This class gives a generic interface that can be used for any kind
  of a connection between the ground and an image.

  An important implementation issue, because of the way the templates
  work in the boost serialization library if you derive from this
  class and want to use boost serialize on it, make sure to derive
  virtual, e.g 

  class Foo : public virtual ImageGroundConnection {
    blah blah
  };

  This doesn't hurt anything, for other code and because of how boost
  deals with multiple inheritance is required.

  The connection is an Observable: the observers are told when it
  changes in a way that can change its results. The setters here (the
  DEM, the image, the masks) notify, as do the derived classes' setters
  and parameter changes, and a connection passes on the changes of the
  objects it observes (an IpiImageGroundConnection its Ipi, orbit and
  camera, a wrapper like AveragedImageGroundConnection the connection it
  wraps, ...; see each class). A change the class can't see (an object
  changed in place through a reference, a file changed on disk, a python
  subclass's own state) isn't passed on: call notify_change() after it.
  Observers aren't saved; a loaded connection observes what it held
  again. The igc based CalcRasters (IgcMapProjected, IgcSimulated, ...)
  use this to drop their calculated tiles.

  Thread safety: depends on the derived class and the objects it uses
  (orbit, camera, DEM, image). image_coordinate_jac_parm_fd changes the
  parameters while it runs (it isn't const), so nothing else may use the
  object then. A python subclass is never thread safe. Adding and
  removing observers can be done from several threads at once (under a
  lock); a setter (and so the notification) needs exclusive use of the
  object, as before.
*******************************************************************/

class ImageGroundConnection : public Printable<ImageGroundConnection>,
                              public virtual WithParameter,
                              public Observable<ImageGroundConnection> {
public:
  void add_observer(Observer<ImageGroundConnection>& Obs) override
  {
    const std::scoped_lock lk(observer_mutex_);
    add_observer_do(Obs, *this);
  }
  void remove_observer(Observer<ImageGroundConnection>& Obs) override
  {
    const std::scoped_lock lk(observer_mutex_);
    remove_observer_do(Obs, *this);
  }

  //-----------------------------------------------------------------------
  /// Tell the observers that this connection changed. The setters call
  /// this. Call it yourself after a change the connection can't see: an
  /// object it holds changed in place (an Rpc changed through rpc(), a
  /// Refraction's settings), or the state of a python subclass.
  //-----------------------------------------------------------------------

  void notify_change()
  {
    const std::scoped_lock lk(observer_mutex_);
    notify_update_do(*this);
  }
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add(Res, dem_);
    thread_safety_add(Res, image_);
    thread_safety_add(Res, image_mb_);
    thread_safety_add(Res, image_mask_);
    thread_safety_add(Res, ground_mask_);
  }
  MapInfo cover(const MapInfo& Mi, int boundary = 0) const;

  //-----------------------------------------------------------------------
  /// Return an array of look vector information. This is really
  /// intended for use with ray casting or with python, where calling
  /// cf_look_vector repeatedly is costly.
  /// This is nline x nsamp x x nsub_line x nsub_sample x
  /// nintegration_step x 2 x 3 in size, where we give the position first
  /// followed by the look vector.
  ///
  /// In general, the number of integration steps doesn't have any
  /// meaning and we just repeat the data if the number of integration
  /// steps is something other than 1. But for certain
  /// ImageGroundConnection, this may have meaning (e.g., anything where
  /// we have a camera and orbit data).
  ///
  /// The default implementation just calls cf_look_vector repeatedly,
  /// but a derived class can make any kind of optimization that is
  /// appropriate.
  ///
  /// Note a subtle difference between this and ground_coordinate. A
  /// camera may have a footprint that overlaps from one line to the
  /// next. For example, MISR has a pixel spacing of 275 meter, but the
  /// footprint may be as much as 700 meter on the ground (for D camera
  /// in line direction). The cf_look_vector_arr with the subpixels
  /// refer to the actual camera, i.e., the 750 meter footprint. This
  /// means that in general the results of calling ground_coordinate
  /// (which corresponds to the 275 meter pixel spacing) won't match the
  /// location you get from cf_look_vector_arr. This is intended, not a
  /// bug, and simple reflects that we are talking about 2 different
  /// things here.
  ///
  /// The look vectors follow the same convention as cf_look_vector
  /// (below): from the sensor toward the ground, with the connection's
  /// velocity aberration and refraction.
  //-----------------------------------------------------------------------

  virtual blitz::Array<double, 7>
  cf_look_vector_arr(int ln_start, int smp_start, int nline, int nsamp,
                     int nsubpixel_line = 1, int nsubpixel_sample = 1,
                     int nintegration_step = 1) const;

  //-----------------------------------------------------------------------
  /// Return look vector for given coordinate, along with a position
  /// that lies along the direction of the look vector (the position of
  /// the satellite, or a point above the ground).
  ///
  /// The look vector points from the position toward the ground, so a
  /// walk along it from the position (Dem::intersect, the ray casters)
  /// meets the surface, and the ray meets the ground point that
  /// ground_coordinate gives: an ImageGroundConnection with a velocity
  /// aberration or refraction model applies it. Refraction bends the
  /// ray, which a straight line can't follow: the ray goes through the
  /// refracted point at the reference surface (height 0), and is off at
  /// other heights by the bend, a small fraction of the refraction. A
  /// connection with no sensor (an RPC or RSM) gives a point at the top
  /// of its height range and the direction down through its range.
  //-----------------------------------------------------------------------

  virtual void cf_look_vector(const ImageCoordinate& Ic,
                              CartesianFixedLookVector& Lv,
                              std::shared_ptr<CartesianFixed>& P) const
  {
    Lv = *cf_look_vector_lv(Ic);
    P = cf_look_vector_pos(Ic);
  }

  //-----------------------------------------------------------------------
  /// SWIG/python doesn't like returning 2 items through a director, so
  /// we implement cf_look_vector in 2 parts. In general, C++ should
  /// override cf_look_vector rather than these 2 functions (although it
  /// could do these 2 if useful for some reason.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianFixedLookVector>
  cf_look_vector_lv(const ImageCoordinate& Ic) const
  {
    CartesianFixedLookVector lv;
    std::shared_ptr<CartesianFixed> p;
    cf_look_vector(Ic, lv, p);
    return std::make_shared<CartesianFixedLookVector>(lv);
  }
  virtual std::shared_ptr<CartesianFixed>
  cf_look_vector_pos(const ImageCoordinate& Ic) const
  {
    CartesianFixedLookVector lv;
    std::shared_ptr<CartesianFixed> p;
    cf_look_vector(Ic, lv, p);
    return p;
  }
  virtual blitz::Array<double, 1>
  collinearity_residual(const GroundCoordinate& Gc,
                        const ImageCoordinate& Ic_actual) const;
  virtual blitz::Array<double, 2>
  collinearity_residual_jacobian(const GroundCoordinate& Gc,
                                 const ImageCoordinate& Ic_actual) const;
  void compare_igc(const ImageGroundConnection& Igc_true,
                   int Number_line_spacing, int Number_sample_spacing,
                   double Height, blitz::Array<double, 2>& True_line,
                   blitz::Array<double, 2>& True_sample,
                   blitz::Array<double, 2>& Calc_line,
                   blitz::Array<double, 2>& Calc_sample,
                   blitz::Array<double, 2>& Distance_true_vs_calc) const;

  //-----------------------------------------------------------------------
  /// Return ground coordinate that goes with a particular image
  /// coordinate.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<GroundCoordinate>
  ground_coordinate(const ImageCoordinate& Ic) const
  {
    return ground_coordinate_dem(Ic, dem());
  }

  //-----------------------------------------------------------------------
  /// Return ground coordinate that goes with a particular image
  /// coordinate. This version supplies a Dem to use.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const = 0;

  virtual std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic, double H) const;

  //-----------------------------------------------------------------------
  /// Naif code for ImageGroundConnection (e.g., what planet is this for)
  //-----------------------------------------------------------------------
  virtual int naif_code() const
  {
    return ground_coordinate_approx_height(ImageCoordinate(0, 0), 0)
        ->naif_code();
  }

  //-----------------------------------------------------------------------
  /// CartesianFixed for ImageGroundConnection (e.g., depends on what
  /// planet this is this for).
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianFixed> cartesian_fixed() const
  {
    return ground_coordinate_approx_height(ImageCoordinate(0, 0), 0)
        ->convert_to_cf();
  }

  //-----------------------------------------------------------------------
  /// Underlying image (if present)
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<RasterImage> image() const { return image_; }
  virtual void image(const std::shared_ptr<RasterImage>& Img)
  {
    image_ = Img;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Underlying RasterImageMultiBand (if present)
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<RasterImageMultiBand> image_multi_band() const
  {
    return image_mb_;
  }
  virtual void
  image_multi_band(const std::shared_ptr<RasterImageMultiBand>& Img_mb)
  {
    image_mb_ = Img_mb;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Mask to apply to image. Setting a null pointer (None in python)
  /// sets an empty CombinedImageMask, i.e., no mask.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<ImageMask> image_mask() const { return image_mask_; }
  virtual void image_mask(const std::shared_ptr<ImageMask>& Image_mask);

  //-----------------------------------------------------------------------
  /// Mask to apply to ground. Setting a null pointer (None in python)
  /// sets an empty CombinedGroundMask, i.e., no mask.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<GroundMask> ground_mask() const
  {
    return ground_mask_;
  }
  virtual void ground_mask(const std::shared_ptr<GroundMask>& Ground_mask);

  //-----------------------------------------------------------------------
  /// Not all ImageGroundConnection has a time associated with each
  /// pixel (for example, one based on an underlying existing map). This
  /// indicates if we have the functionality.
  //-----------------------------------------------------------------------

  virtual bool has_time() const { return false; }

  //-----------------------------------------------------------------------
  /// Time associated with the given pixel. This will throw an exception
  /// if has_time is false.
  //-----------------------------------------------------------------------

  virtual Time pixel_time(const ImageCoordinate& UNUSED(Ic)) const
  {
    throw Exception("pixel_time is not implemented");
  }

  //-----------------------------------------------------------------------
  /// Title that we can use to describe the image. This can be any
  /// string that is useful as a label.
  //-----------------------------------------------------------------------

  virtual std::string title() const { return title_; }

  //-----------------------------------------------------------------------
  /// Set image title
  //-----------------------------------------------------------------------

  virtual void title(const std::string& Title) { title_ = Title; }

  //-----------------------------------------------------------------------
  /// Platform, payload and sensor ids of the image, as in the CSEXRB TRE
  /// of a GLAS/GFM NITF file (e.g., "MRO", "MRO" and "CTX"). Empty if not
  /// known. GlasGfm.create writes these, and GlasGfm.igc sets them. These
  /// are saved with the object (they were python attributes, which
  /// pickling, a shelve and a C++ holder lost).
  //-----------------------------------------------------------------------

  const std::string& platform_id() const { return platform_id_; }
  void platform_id(const std::string& V) { platform_id_ = V; }

  //-----------------------------------------------------------------------
  /// Payload id, see platform_id.
  //-----------------------------------------------------------------------

  const std::string& payload_id() const { return payload_id_; }
  void payload_id(const std::string& V) { payload_id_ = V; }

  //-----------------------------------------------------------------------
  /// Sensor id, see platform_id.
  //-----------------------------------------------------------------------

  const std::string& sensor_id() const { return sensor_id_; }
  void sensor_id(const std::string& V) { sensor_id_ = V; }

  //-----------------------------------------------------------------------
  /// Dynamic range of the image, as in the CSEXRB TRE of a GLAS/GFM
  /// NITF file. -1 if not known (python None). GlasGfm.igc sets this,
  /// and it is saved with the object (it was a python attribute).
  //-----------------------------------------------------------------------

  int dynamic_range() const { return dynamic_range_; }
  void dynamic_range(int V) { dynamic_range_ = V; }

  //-----------------------------------------------------------------------
  /// The GLAS/GFM covariance of the image, as the data of its CSCSDB
  /// DES (the NITF fields, ASCII), empty if there is none. Python reads
  /// and sets it as a GlasGfmCovariance (the glas_gfm_covariance
  /// property); GlasGfm.igc sets it and GlasGfm.create writes it. It is
  /// saved with the object (it was a python attribute).
  //-----------------------------------------------------------------------

  const std::string& glas_gfm_covariance_des() const
  {
    return glas_gfm_covariance_des_;
  }
  void glas_gfm_covariance_des(const std::string& V)
  {
    glas_gfm_covariance_des_ = V;
  }

  //-----------------------------------------------------------------------
  /// Return image coordinate that goes with a particular
  /// GroundCoordinate.
  ///
  /// For some types of ImageGroundConnection, we might not be able to
  /// calculate image_coordinate for all values (e.g., Ipi might fail).
  /// In those cases, we will throw a ImageGroundConnectionFailed
  /// exception. This means that nothing is wrong, other than that we
  /// can't calculate the image_coordinate. Callers can catch this
  /// exception if they have some way of handling no image coordinate
  /// data.
  //-----------------------------------------------------------------------

  virtual ImageCoordinate
  image_coordinate(const GroundCoordinate& Gc) const = 0;

  //-----------------------------------------------------------------------
  /// Variation of image_coordinate that returns a status instead of
  /// throwing an exception. If there are many points calls that might
  /// throw an exception (e.g., looking at area near the edge of the
  /// image footprint on the ground) the cost of setting up and catching
  /// the exceptions can be expensive.
  ///
  /// The default implementation just catches any
  /// ImageGroundConnectionFailed exceptions and set the status
  /// accordingly. But derived classes can give a more efficient
  /// implementation.
  //-----------------------------------------------------------------------

  virtual void image_coordinate_with_status(const GroundCoordinate& Gc,
                                            ImageCoordinate& Res,
                                            bool& Success) const
  {
    try {
      Res = image_coordinate(Gc);
      Success = true;
    } catch(const ImageGroundConnectionFailed& E) {
      Success = false;
    }
  }

  //-----------------------------------------------------------------------
  /// Variation of image_coordinate, but we try to handle points out of
  /// the time and sample range of the data (so this returns line and
  /// samples outside of the range of the TimeTable and Camera). In some
  /// cases this is more useful than having image_coordinate fail. Note
  /// that we still might have Success false, if for example the point
  /// is outside the range of the Orbit.
  ///
  /// The default implementation just calls image_coordinate_with_status
  /// (so no actual extension), but derived classes can supply a
  /// function if it makes sense (e.g., IpiImageGroundConnection).
  //-----------------------------------------------------------------------

  virtual void image_coordinate_extended(const GroundCoordinate& Gc,
                                         ImageCoordinate& Res,
                                         bool& Success) const
  {
    image_coordinate_with_status(Gc, Res, Success);
  }

  virtual blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const;

  virtual blitz::Array<double, 2>
  image_coordinate_jac_cf_fd(const CartesianFixed& Gc, double Step_size) const;

  //-----------------------------------------------------------------------
  /// Return the Jacobian of the image coordinates with respect to the
  /// parameters.
  //-----------------------------------------------------------------------

  virtual blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& UNUSED(Gc)) const
  { // Default is no parameters
    return blitz::Array<double, 2>(2, 0);
  }

  virtual blitz::Array<double, 2>
  image_coordinate_jac_parm_fd(const GroundCoordinate& Gc,
                               const blitz::Array<double, 1>& Eps);

  //-----------------------------------------------------------------------
  /// Return number of lines in underlying image.
  //-----------------------------------------------------------------------

  virtual int number_line() const
  {
    // One copy of each shared_ptr (an atomic count each).
    if(const std::shared_ptr<RasterImage> img = image())
      return img->number_line();
    if(const std::shared_ptr<RasterImageMultiBand> mb = image_multi_band())
      return mb->raster_image(0).number_line();
    return 0;
  }

  //-----------------------------------------------------------------------
  /// Return number of samples in underlying image.
  //-----------------------------------------------------------------------

  virtual int number_sample() const
  {
    // One copy of each shared_ptr (an atomic count each).
    if(const std::shared_ptr<RasterImage> img = image())
      return img->number_sample();
    if(const std::shared_ptr<RasterImageMultiBand> mb = image_multi_band())
      return mb->raster_image(0).number_sample();
    return 0;
  }

  //-----------------------------------------------------------------------
  /// Return number of bands.
  //-----------------------------------------------------------------------

  virtual int number_band() const
  {
    if(image())
      return 1;
    if(image_multi_band())
      return image_multi_band()->number_band();
    return 0;
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const { Os << "ImageGroundConnection"; }

  virtual double resolution_meter(const ImageCoordinate& Ic) const;
  virtual double resolution_meter() const;

  virtual void footprint_resolution(int Line, int Sample,
                                    double& Line_resolution_meter,
                                    double& Sample_resolution_meter) const;

  //-----------------------------------------------------------------------
  /// SWIG/python doesn't like returning 2 items through a director, so
  /// we implement cf_look_vector in 2 parts. In general, C++ should
  /// override footprint_resolution rather than these 2 functions (although it
  /// could do these 2 if useful for some reason.
  //-----------------------------------------------------------------------

  virtual double footprint_resolution_line(int Line, int Sample) const
  {
    double lres, sres;
    footprint_resolution(Line, Sample, lres, sres);
    return lres;
  }

  virtual double footprint_resolution_sample(int Line, int Sample) const
  {
    double lres, sres;
    footprint_resolution(Line, Sample, lres, sres);
    return sres;
  }

  //-----------------------------------------------------------------------
  /// DEM used by ground_coordinate.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Dem>& dem_ptr() const { return dem_; }

  //-----------------------------------------------------------------------
  /// Set the DEM to use in ground_coordinate.
  //-----------------------------------------------------------------------

  void dem(const std::shared_ptr<Dem>& D)
  {
    dem_ = D;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Dem used by ground_coordinate
  //-----------------------------------------------------------------------

  const Dem& dem() const { return *dem_; }

  //-----------------------------------------------------------------------
  /// Default is that ImageGroundConnection ignores AutoDerivative
  /// information in the parameters. Derived classes can override this
  /// if they support this. This should mostly be an internal matter,
  /// the derived class can use the AutoDerivative in its implementation
  /// of image_coordinate_jac_parm, but it can also do this calculation
  /// in another manner if desired.
  //-----------------------------------------------------------------------

  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return ArrayAd<double, 1>(parameter());
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& P) override
  {
    parameter(P.value());
  }

  //-----------------------------------------------------------------------
  /// Default is no parameters.
  //-----------------------------------------------------------------------
  blitz::Array<double, 1> parameter() const override
  {
    return blitz::Array<double, 1>();
  }
  void parameter(const blitz::Array<double, 1>& P) override
  {
    if(P.rows() != 0)
      throw Exception("No parameters supported");
  }
protected:
  //-----------------------------------------------------------------------
  /// Constructor. As a convenience, if Img_mask or Ground_mask are null
  /// pointer, we replace them with an empty CombinedImageMask or
  /// CombinedGroundMask.
  //-----------------------------------------------------------------------

  ImageGroundConnection(
      const std::shared_ptr<Dem>& d, const std::shared_ptr<RasterImage>& Img,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title,
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>())
  {
    initialize(d, Img, Img_mb, Title, Img_mask, Ground_mask);
  }
  ImageGroundConnection() = default;
  void initialize(
      const std::shared_ptr<Dem>& d, const std::shared_ptr<RasterImage>& Img,
      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
      const std::string& Title,
      const std::shared_ptr<ImageMask>& Img_mask = std::shared_ptr<ImageMask>(),
      const std::shared_ptr<GroundMask>& Ground_mask =
          std::shared_ptr<GroundMask>());
  /// DEM to use, should be set by constructor.
  std::shared_ptr<Dem> dem_;
  /// Raster image to use, should be set by constructor. This might be
  /// null, indicating we have no image.
  std::shared_ptr<RasterImage> image_;
  /// Raster image multiband to use, should be set by constructor.
  /// This might be null, indicating we have no image.
  std::shared_ptr<RasterImageMultiBand> image_mb_;
  /// Title of image to use, should be set by constructor.
  std::string title_;
  /// Image mask to use, should be set by constructor (can set to
  /// empty CombinedImageMask if there is no mask).
  std::shared_ptr<ImageMask> image_mask_;
  /// Ground mask to use, should be set by constructor (can set to
  /// empty CombinedGroundMask if there is no mask).
  std::shared_ptr<GroundMask> ground_mask_;
  /// GLAS/GFM ids (see platform_id), empty if not known.
  std::string platform_id_, payload_id_, sensor_id_;
  /// GLAS/GFM dynamic range, -1 if not known.
  int dynamic_range_ = -1;
  /// GLAS/GFM covariance as CSCSDB DES data, empty if none.
  std::string glas_gfm_covariance_des_;
private:
  // Guards the observer list (Observable isn't thread safe). Recursive:
  // an observer may add or remove observers here while it is notified
  // (IgcMapProjected makes a new wrapper of us).
  std::recursive_mutex observer_mutex_;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class creates an ImageGroundConnection that that is an offset
  of a given one. This would be used for example when a image is
  subsetted to create a ImageGroundConnection to go with that
  subsetted image.

  It observes the original connection, and passes its changes on.

  The DEM: a wrapper takes the DEM of the connection it wraps when it is
  made, and keeps its own after that (finding 31). Set a new DEM on the
  wrapper (its dem setter), not on the connection inside, which the
  wrapper's ground_coordinate doesn't use. The other changes of the
  wrapped connection (orbit, camera, parameters) are passed on.
*******************************************************************/

class OffsetImageGroundConnection : public virtual ImageGroundConnection,
                                    public Observer<ImageGroundConnection> {
public:
  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  OffsetImageGroundConnection(
      const std::shared_ptr<ImageGroundConnection>& Ig_original,
      double Line_offset, double Sample_offset)
    : ImageGroundConnection(Ig_original->dem_ptr(), Ig_original->image(),
                            Ig_original->image_multi_band(),
                            Ig_original->title(), Ig_original->image_mask(),
                            Ig_original->ground_mask()),
      ig_(Ig_original), line_offset_(Line_offset), sample_offset_(Sample_offset)
  {
    ig_->add_observer(*this);
    if(image_mask_)
      image_mask_ = std::make_shared<OffsetImageMask>(
          image_mask_, line_offset_.value(), sample_offset_.value());
  }

  //-----------------------------------------------------------------------
  /// Constructor that subsets an existing Igc.
  //-----------------------------------------------------------------------

  OffsetImageGroundConnection(
      const std::shared_ptr<ImageGroundConnection>& Ig_original, int Lstart,
      int Sstart, int Number_line, int Number_sample)
    : ImageGroundConnection(Ig_original->dem_ptr(), Ig_original->image(),
                            Ig_original->image_multi_band(),
                            Ig_original->title(), Ig_original->image_mask(),
                            Ig_original->ground_mask()),
      ig_(Ig_original), line_offset_(-Lstart), sample_offset_(-Sstart),
      number_line_(Number_line), number_sample_(Number_sample)
  {
    ig_->add_observer(*this);
    if(image_mask_)
      image_mask_ = std::make_shared<OffsetImageMask>(
          image_mask_, line_offset_.value(), sample_offset_.value());
    if(image_)
      image_ = std::make_shared<SubRasterImage>(image_, Lstart, Sstart,
                                                Number_line, Number_sample);
    if(image_mb_)
      image_mb_ = std::make_shared<SubRasterImageMultiBand>(
          image_mb_, Lstart, Sstart, Number_line, Number_sample);
  }

  //-----------------------------------------------------------------------
  /// The original connection changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update(
      [[maybe_unused]] const ImageGroundConnection& Observed_object) override
  {
    notify_change();
  }

  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    ImageCoordinate ic2(Ic.line - line_offset_.value(),
                        Ic.sample - sample_offset_.value());
    ig_->cf_look_vector(ic2, Lv, P);
  }

  //-----------------------------------------------------------------------
  /// Return ground coordinate that goes with a particular image coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    ImageCoordinate ic2(Ic.line - line_offset_.value(),
                        Ic.sample - sample_offset_.value());
    return ig_->ground_coordinate_dem(ic2, D);
  }

  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    ImageCoordinate ic2(Ic.line - line_offset_.value(),
                        Ic.sample - sample_offset_.value());
    return ig_->ground_coordinate_approx_height(ic2, H);
  }

  //-----------------------------------------------------------------------
  /// Return image coordinate that goes with a particular GroundCoordinate.
  //-----------------------------------------------------------------------

  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    ImageCoordinate ic = ig_->image_coordinate(Gc);
    ic.line += line_offset_.value();
    ic.sample += sample_offset_.value();
    return ic;
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ig_->image_coordinate_with_status(Gc, Res, Success);
    if(Success) {
      Res.line += line_offset_.value();
      Res.sample += sample_offset_.value();
    }
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override
  {
    return ig_->image_coordinate_jac_cf(Gc);
  }

  //-----------------------------------------------------------------------
  /// The size of our image. With no image, the size given to the
  /// subsetting constructor, or (the offset constructor) the size of
  /// the original connection (which may have one from its camera, an
  /// Ipi for example).
  //-----------------------------------------------------------------------

  int number_line() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_line();
    if(number_line_ >= 0)
      return number_line_;
    return ig_->number_line();
  }
  int number_sample() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_sample();
    if(number_sample_ >= 0)
      return number_sample_;
    return ig_->number_sample();
  }
  int number_band() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_band();
    return ig_->number_band();
  }
  bool has_time() const override { return ig_->has_time(); }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    ImageCoordinate ic2(Ic.line - line_offset_.value(),
                        Ic.sample - sample_offset_.value());
    return ig_->pixel_time(ic2);
  }

  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override;
  blitz::Array<double, 1> parameter() const override;
  ArrayAd<double, 1> parameter_with_derivative() const override;
  void parameter(const blitz::Array<double, 1>& Parm) override;
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override;
  std::vector<std::string> parameter_name() const override;
  blitz::Array<bool, 1> parameter_mask() const override;

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "OffsetImageGroundConnection\n"
       << "  Line offset:   " << line_offset_.value() << "\n"
       << "  Sample offset: " << sample_offset_.value() << "\n"
       << "  Original ImageGroundConnection:\n"
       << *ig_ << "\n";
  }

  //-----------------------------------------------------------------------
  /// Underlying ImageGroundConnection.
  //-----------------------------------------------------------------------

  std::shared_ptr<ImageGroundConnection>
  original_image_ground_connection() const
  {
    return ig_;
  }

  //-----------------------------------------------------------------------
  /// Return line offset.
  //-----------------------------------------------------------------------

  double line_offset() const { return line_offset_.value(); }

  //-----------------------------------------------------------------------
  /// Return sample offset.
  //-----------------------------------------------------------------------

  double sample_offset() const { return sample_offset_.value(); }
protected:
  OffsetImageGroundConnection() = default;
private:
  std::shared_ptr<ImageGroundConnection> ig_;
  AutoDerivative<double> line_offset_;
  AutoDerivative<double> sample_offset_;
  // The size given to the subsetting constructor, or -1 (the original's)
  int number_line_{-1};
  int number_sample_{-1};
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Simple ImageGroundConnection where we use the mapping from an 
  underlying ImageGroundConnection, but allow the raster image, 
  dem, title, image mask, or ground mask to be different. You can
  create a copy, and then modify the image etc. without changing the
  underlying ImageGroundConnection.

  It observes the connection it copies, and passes its changes on (a
  change of that connection's DEM or image doesn't change ours, but it
  is passed on all the same).

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class ImageGroundConnectionCopy : public virtual ImageGroundConnection,
                                  public Observer<ImageGroundConnection> {
public:
  GEOCAL_THREAD_SAFE(ImageGroundConnectionCopy)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageGroundConnection::thread_safety_members(Res);
    thread_safety_add(Res, igc);
  }
  explicit ImageGroundConnectionCopy(
      const std::shared_ptr<ImageGroundConnection>& Igc)
    : igc(Igc)
  {
    initialize(Igc->dem_ptr(), Igc->image(), Igc->image_multi_band(),
               Igc->title(), Igc->image_mask(), Igc->ground_mask());
    igc->add_observer(*this);
  }
  ImageGroundConnectionCopy(const std::shared_ptr<ImageGroundConnection>& Igc,
                            const std::shared_ptr<Dem>& d,
                            const std::shared_ptr<RasterImage>& Img,
                            const std::shared_ptr<RasterImageMultiBand>& Img_mb,
                            const std::string& Title,
                            const std::shared_ptr<ImageMask>& Img_mask,
                            const std::shared_ptr<GroundMask>& Ground_mask)
    : igc(Igc)
  {
    initialize(d, Img, Img_mb, Title, Img_mask, Ground_mask);
    igc->add_observer(*this);
  }

  //-----------------------------------------------------------------------
  /// The connection we copy changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update(
      [[maybe_unused]] const ImageGroundConnection& Observed_object) override
  {
    notify_change();
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    igc->cf_look_vector(Ic, Lv, P);
  }
  std::shared_ptr<CartesianFixedLookVector>
  cf_look_vector_lv(const ImageCoordinate& Ic) const override
  {
    return igc->cf_look_vector_lv(Ic);
  }
  std::shared_ptr<CartesianFixed>
  cf_look_vector_pos(const ImageCoordinate& Ic) const override
  {
    return igc->cf_look_vector_pos(Ic);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    return igc->ground_coordinate_dem(Ic, D);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    return igc->ground_coordinate_approx_height(Ic, H);
  }
  const std::shared_ptr<ImageGroundConnection>& igc_original() const
  {
    return igc;
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    return igc->image_coordinate(Gc);
  }
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    igc->image_coordinate_with_status(Gc, Res, Success);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override
  {
    return igc->image_coordinate_jac_cf(Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    return igc->image_coordinate_jac_parm(Gc);
  }
  blitz::Array<double, 1> parameter() const override
  {
    return igc->parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    igc->parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return igc->parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    return igc->parameter_with_derivative(Parm);
  }
  std::vector<std::string> parameter_name() const override
  {
    return igc->parameter_name();
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    return igc->parameter_mask();
  }
  bool has_time() const override { return igc->has_time(); }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    return igc->pixel_time(Ic);
  }

  //-----------------------------------------------------------------------
  /// The size of our image, or with no image the size of the connection
  /// we copy (which may have one from its camera, an Ipi for example).
  //-----------------------------------------------------------------------

  int number_line() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_line();
    return igc->number_line();
  }
  int number_sample() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_sample();
    return igc->number_sample();
  }
  int number_band() const override
  {
    if(image() || image_multi_band())
      return ImageGroundConnection::number_band();
    return igc->number_band();
  }
  void print(std::ostream& Os) const override;
protected:
  ImageGroundConnectionCopy() = default;
  std::shared_ptr<ImageGroundConnection> igc;
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(ImageGroundConnection);
GEOCAL_CLASS_VERSION(ImageGroundConnection, 2);
GEOCAL_CLASS_VERSION(OffsetImageGroundConnection, 1);
GEOCAL_EXPORT_KEY(OffsetImageGroundConnection);
GEOCAL_EXPORT_KEY(ImageGroundConnectionCopy);
