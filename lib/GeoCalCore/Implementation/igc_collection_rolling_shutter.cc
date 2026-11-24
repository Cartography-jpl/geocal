#include "igc_collection_rolling_shutter.h"
#include <memory>
#include "geocal_serialize_support.h"

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcCollectionRollingShutter::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(IgcCollection);
  GEOCAL_GENERIC_BASE(WithParameter);
  GEOCAL_BASE(IgcCollection, WithParameter);
  GEOCAL_BASE(IgcCollectionRollingShutter, IgcCollection);
  ar& GEOCAL_BASE_OBJECT_NVP(WithParameterNested);
  ar& GEOCAL_NVP(orb) & GEOCAL_NVP(cam) & GEOCAL_NVP_(dem) &
      GEOCAL_NVP(img_list) & GEOCAL_NVP(tt_list) & GEOCAL_NVP(title_list);
  if constexpr(Archive::is_loading::value)
    fill_cache_on_load();
}

GEOCAL_IMPLEMENT(IgcCollectionRollingShutter);
#endif

std::shared_ptr<ImageGroundConnection>
IgcCollectionRollingShutter::image_ground_connection(int Image_index) const
{
  range_check(Image_index, 0, number_image());
  auto i = static_cast<std::size_t>(Image_index);
  if(!igc_cache[i])
    throw Exception("The ImageGroundConnection for image {} couldn't be made "
                    "when the collection was loaded: {}",
                    Image_index, igc_error[i]);
  return igc_cache[i];
}

std::shared_ptr<ImageGroundConnection> IgcCollectionRollingShutter::make_igc(
    const std::shared_ptr<Orbit>& O, const std::shared_ptr<Camera>& C,
    const std::shared_ptr<RasterImage>& Img,
    const std::shared_ptr<TimeTable>& Tt, const std::string& Title) const
{
  if(!O)
    throw Exception("The orbit is null");
  if(!C)
    throw Exception("The camera is null");
  return std::make_shared<IgcRollingShutter>(
      O, Tt, C, dem_, Img, IgcRollingShutter::ROLL_LINE_DIRECTION, Title);
}

//-----------------------------------------------------------------------
/// The connections for all the images, with orbit O and camera C.
/// Throws if one can't be made.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<ImageGroundConnection>>
IgcCollectionRollingShutter::make_cache(const std::shared_ptr<Orbit>& O,
                                        const std::shared_ptr<Camera>& C) const
{
  std::vector<std::shared_ptr<ImageGroundConnection>> res;
  res.reserve(img_list.size());
  for(std::size_t i = 0; i < img_list.size(); ++i)
    res.push_back(make_igc(O, C, img_list[i], tt_list[i], title_list[i]));
  return res;
}

//-----------------------------------------------------------------------
/// After a load: an image whose connection can't be made gets a null
/// entry and the error, thrown by image_ground_connection.
//-----------------------------------------------------------------------

void IgcCollectionRollingShutter::fill_cache_on_load()
{
  if(img_list.size() != tt_list.size() || img_list.size() != title_list.size())
    throw Exception("All the lists need to be the same size.");
  igc_cache.assign(img_list.size(), nullptr);
  igc_error.assign(img_list.size(), std::string());
  for(std::size_t i = 0; i < img_list.size(); ++i) {
    try {
      igc_cache[i] = make_igc(orb, cam, img_list[i], tt_list[i], title_list[i]);
    } catch(const std::exception& e) {
      igc_error[i] = e.what();
    }
  }
}

void IgcCollectionRollingShutter::print(std::ostream& Os) const
{
  Os << "IgcCollectionRollingShutter:\n"
     << "  Number of images: " << number_image() << "\n"
     << "  Images:\n";
  for(int i = 0; i < number_image(); ++i)
    Os << "    " << title(i) << "\n";
  Os << "  Parameter:\n";
  blitz::Array<double, 1> p = parameter_subset();
  std::vector<std::string> pname = parameter_name_subset();
  for(int i = 0; i < p.rows(); ++i)
    Os << "    " << pname[static_cast<std::size_t>(i)] << ": " << p(i) << "\n";
}

std::shared_ptr<IgcCollection>
IgcCollectionRollingShutter::subset(const std::vector<int>& Index_set) const
{
  std::vector<std::shared_ptr<RasterImage>> ilist;
  std::vector<std::shared_ptr<TimeTable>> tlist;
  std::vector<std::string> tllist;
  for(int i : Index_set) {
    range_check(i, 0, number_image());
    ilist.push_back(img_list[static_cast<std::size_t>(i)]);
    tlist.push_back(tt_list[static_cast<std::size_t>(i)]);
    tllist.push_back(title_list[static_cast<std::size_t>(i)]);
  }
  return std::shared_ptr<IgcCollection>(
      new IgcCollectionRollingShutter(ilist, tlist, tllist, orb, cam, dem_));
}
