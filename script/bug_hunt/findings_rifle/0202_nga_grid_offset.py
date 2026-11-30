"""Finding 202: NGA's multi-section grid samples i_6130d and i_6130e can't be
read by geocal. Their RSMGGA has initial x offsets of -001 (allowed by
STDI-0002); RsmGrid::read_tre_string refuses any nonzero offset
(rsm_grid.cc:833), pynitf then keeps the TRE as TreUnknown, and
geocal_nitf_rsm.py:203 (i.edition) raises a bare AttributeError with no message.
MSP reads i_6130e (fails on i_6130d: 'Model needs to be a RasterGM model')."""
import traceback, pynitf, geocal
for x in "de":
    try:
        pynitf.NitfFile(f"/bigdata/smyth/SampleRsm/i_6130{x}.ntf").image_segment[0].rsm
        print(x, "read")
    except Exception as e:
        print(x, type(e).__name__, repr(str(e)))
