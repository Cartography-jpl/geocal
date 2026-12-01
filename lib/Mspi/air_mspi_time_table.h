#pragma once
#include "air_mspi_l1b1.h"
#include "time_table.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a time table based on AirMSPI L1B data.
*******************************************************************/

class AirMspiTimeTable : public MeasuredTimeTable {
public:
  explicit AirMspiTimeTable(const std::string& L1b1_file_name,
                            const std::string& Swath_to_use = "660-I",
                            int Min_l1b1_line = 0, int Max_l1b1_line = -1);
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The file name we are using.
  //-----------------------------------------------------------------------

  std::string l1b1_file_name() const { return l1b1_file_->file_name(); }

  //-----------------------------------------------------------------------
  /// The file granule id we are using.
  //-----------------------------------------------------------------------

  std::string l1b1_granule_id() const { return l1b1_file_->granule_id(); }

  //-----------------------------------------------------------------------
  /// Underlying L1b1File.
  //-----------------------------------------------------------------------

  const std::shared_ptr<AirMspiL1b1File>& l1b1_file() const
  {
    return l1b1_file_;
  }

  //-----------------------------------------------------------------------
  /// Change the L1B1 row we use (see AirMspiL1b1File::row_index_to_use),
  /// and read that row's times. Use this rather than changing the row on
  /// l1b1_file() directly, which leaves the times of the old row here.
  //-----------------------------------------------------------------------

  void row_index_to_use(int Row_index)
  {
    l1b1_file_->row_index_to_use(Row_index);
    read_data();
  }
private:
  std::shared_ptr<AirMspiL1b1File> l1b1_file_;
  void read_data();
  AirMspiTimeTable() = default;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(AirMspiTimeTable);
