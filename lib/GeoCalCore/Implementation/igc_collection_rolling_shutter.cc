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
}

GEOCAL_IMPLEMENT(IgcCollectionRollingShutter);
#endif

std::shared_ptr<ImageGroundConnection>
IgcCollectionRollingShutter::image_ground_connection(int Image_index) const
{
  range_check(Image_index, 0, number_image());
  igc_cache.resize(static_cast<std::size_t>(number_image()));
  if(!igc_cache[static_cast<std::size_t>(Image_index)])
    igc_cache[static_cast<std::size_t>(Image_index)] =
        std::make_shared<IgcRollingShutter>(
            orb, tt_list[static_cast<std::size_t>(Image_index)], cam, dem_,
            img_list[static_cast<std::size_t>(Image_index)],
            IgcRollingShutter::ROLL_LINE_DIRECTION,
            title_list[static_cast<std::size_t>(Image_index)]);
  return igc_cache[static_cast<std::size_t>(Image_index)];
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
