#pragma once
#include "igc_collection.h"
#include "igc_rolling_shutter.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a IgcCollection that is a collection of IgcRollingShutter.
  These all share the same Orbit and Camera.

  Thread safety: the const functions (except subset()) can be called
  from several threads at once, if the orbit, camera, DEM, images (and time tables) can. The
  ImageGroundConnection for each image is made when the image is added
  (and remade when the orbit or camera changes or the collection is
  loaded), not on first use, so image_ground_connection() and the
  other const functions change nothing, including the observer list of
  the shared orbit. The exception is subset(): it makes a new
  collection on the same orbit, whose connections register with it.
  So subset() and the non-const functions (constructors, add_image,
  orbit, camera, the parameter setters) need exclusive use, of the
  orbit too. Marked thread safe (GEOCAL_THREAD_SAFE), with subset() the
  documented exception.

  Making a connection evaluates the orbit at the image's time, so the
  constructor, add_image, orbit and camera throw if it can't be made
  for an image (a time outside the orbit, say), and then change
  nothing. Loading a collection doesn't throw for this: the image's
  connection is left out and image_ground_connection() for it throws
  the error, so a collection can still be loaded, and repaired by
  setting an orbit that covers all its images (set the orbit before
  the camera: until then setting the camera throws too). A null orbit
  or camera throws.
*******************************************************************/

class IgcCollectionRollingShutter : public virtual IgcCollection,
                                    public virtual WithParameterNested {
public:
  GEOCAL_THREAD_SAFE(IgcCollectionRollingShutter)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add_objects(Res);
    thread_safety_add(Res, orb);
    thread_safety_add(Res, cam);
    thread_safety_add(Res, dem_);
    for(const auto& i : img_list)
      thread_safety_add(Res, i);
    for(const auto& t : tt_list)
      thread_safety_add(Res, t);
    for(const auto& i : igc_cache)
      thread_safety_add(Res, i);
  }
  IgcCollectionRollingShutter(
      const std::vector<std::shared_ptr<RasterImage>>& Img_list,
      const std::vector<std::shared_ptr<TimeTable>>& Tt_list,
      const std::vector<std::string>& Title_list,
      const std::shared_ptr<Orbit>& Orb, const std::shared_ptr<Camera>& Cam,
      const std::shared_ptr<Dem>& D)
    : orb(Orb), cam(Cam), dem_(D), img_list(Img_list), tt_list(Tt_list),
      title_list(Title_list)
  {
    add_object(Orb);
    add_object(Cam);
    if(img_list.size() != tt_list.size() ||
       img_list.size() != title_list.size())
      throw Exception("All the lists need to be the same size.");
    igc_cache = make_cache(orb, cam);
    igc_error.assign(igc_cache.size(), std::string());
  }
  IgcCollectionRollingShutter(const std::shared_ptr<Orbit>& Orb,
                              const std::shared_ptr<Camera>& Cam,
                              const std::shared_ptr<Dem>& D)
    : orb(Orb), cam(Cam), dem_(D)
  {
    add_object(Orb);
    add_object(Cam);
  }
  int number_image() const override { return static_cast<int>(tt_list.size()); }

  std::shared_ptr<ImageGroundConnection>
  image_ground_connection(int Image_index) const override;
  void print(std::ostream& Os) const override;
  std::shared_ptr<IgcCollection>
  subset(const std::vector<int>& Index_set) const override;

  //-----------------------------------------------------------------------
  /// Add a image and time table to create a ImageGroundConnection to
  /// the end of our collection.
  //-----------------------------------------------------------------------

  void add_image(const std::shared_ptr<RasterImage>& Img,
                 const std::shared_ptr<TimeTable>& Tt, const std::string& Title)
  {
    // Made first, so nothing changes if it throws.
    std::shared_ptr<ImageGroundConnection> igc =
        make_igc(orb, cam, Img, Tt, Title);
    img_list.push_back(Img);
    tt_list.push_back(Tt);
    title_list.push_back(Title);
    igc_cache.push_back(igc);
    igc_error.emplace_back();
  }

  //-----------------------------------------------------------------------
  /// Orbit we are using.
  //-----------------------------------------------------------------------

  std::shared_ptr<Orbit> orbit() const { return orb; }
  void orbit(const std::shared_ptr<Orbit>& Orb)
  {
    // Made first, so nothing changes if it throws.
    std::vector<std::shared_ptr<ImageGroundConnection>> c =
        make_cache(Orb, cam);
    clear_object();
    orb = Orb;
    add_object(orb);
    add_object(cam);
    igc_cache.swap(c);
    igc_error.assign(igc_cache.size(), std::string());
  }

  //-----------------------------------------------------------------------
  /// Camera we are using.
  //-----------------------------------------------------------------------
  std::shared_ptr<Camera> camera() const { return cam; }
  void camera(const std::shared_ptr<Camera>& Cam)
  {
    // Made first, so nothing changes if it throws.
    std::vector<std::shared_ptr<ImageGroundConnection>> c =
        make_cache(orb, Cam);
    clear_object();
    cam = Cam;
    add_object(orb);
    add_object(cam);
    igc_cache.swap(c);
    igc_error.assign(igc_cache.size(), std::string());
  }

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
protected:
  IgcCollectionRollingShutter() = default;
private:
  std::shared_ptr<Orbit> orb;
  std::shared_ptr<Camera> cam;
  std::shared_ptr<Dem> dem_;
  std::vector<std::shared_ptr<RasterImage>> img_list;
  std::vector<std::shared_ptr<TimeTable>> tt_list;
  std::vector<std::string> title_list;
  // One per image. An entry is null only after a load that couldn't
  // make it; igc_error then has the reason.
  std::vector<std::shared_ptr<ImageGroundConnection>> igc_cache;
  std::vector<std::string> igc_error;
  std::shared_ptr<ImageGroundConnection>
  make_igc(const std::shared_ptr<Orbit>& O, const std::shared_ptr<Camera>& C,
           const std::shared_ptr<RasterImage>& Img,
           const std::shared_ptr<TimeTable>& Tt,
           const std::string& Title) const;
  std::vector<std::shared_ptr<ImageGroundConnection>>
  make_cache(const std::shared_ptr<Orbit>& O,
             const std::shared_ptr<Camera>& C) const;
  void fill_cache_on_load();

  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(IgcCollectionRollingShutter);
