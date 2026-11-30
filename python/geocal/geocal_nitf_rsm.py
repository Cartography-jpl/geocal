from __future__ import annotations

import re
from typing import IO, Any

from geocal_cxx import (
    Rsm,
    RsmAdjustableParameterA,
    RsmAdjustableParameterB,
    RsmDirectCovarianceA,
    RsmGrid,
    RsmId,
    RsmIndirectCovarianceB,
    RsmMultiSection,
    RsmRationalPolynomial,
    RsmRpPlusGrid,
)

try:
    from pynitf import (
        NitfSegmentHook,
        NitfSegmentHookSet,
        TreRSMAPA,
        TreRSMAPB,
        TreRSMDCA,
        TreRSMECB,
        TreRSMGGA,
        TreRSMGIA,
        TreRSMIDA,
        TreRSMPCA,
        TreRSMPIA,
        TreUnknown,
        read_tre_data,
    )

    have_pynitf = True
except ImportError:
    # Ok if we don't have pynitf, we just can't execute this code
    have_pynitf = False

# Backdoor to suppress putting Rsm in place. Useful mostly for testing.
suppress_rsm = False

# ****************************************************************************
# Note the RSM is a bit complicated, because it spans multiple TREs.
# We handle the RSM as a special field, you can access it as iseg.rsm, or
# write to it by setting iseg.rsm to the Rsm. The lower level TREs are also
# available as any other TRE, but you wouldn't normally read or write these
# directly, instead go through self.rsm.  We have iseg.rsm set to None if the
# NitfImageSegment doesn't have an RSM.
#
# This code is a good example of extending the nitf module to support
# specialized objects.
# ****************************************************************************

# ---------------------------------------------------------
# Override various TREs to use the geocal objects instead
# ---------------------------------------------------------
if have_pynitf and not suppress_rsm:
    TreRSMGGA.tre_implementation_field = "rsm_grid"
    TreRSMGGA.tre_implementation_class = RsmGrid
    TreRSMPCA.tre_implementation_field = "rsm_rational_polynomial"
    TreRSMPCA.tre_implementation_class = RsmRationalPolynomial
    TreRSMGIA.tre_implementation_field = "rsm_multi_section"
    TreRSMGIA.tre_implementation_class = RsmMultiSection
    TreRSMPIA.tre_implementation_field = "rsm_multi_section"
    TreRSMPIA.tre_implementation_class = RsmMultiSection
    TreRSMIDA.tre_implementation_field = "rsm_id"
    TreRSMIDA.tre_implementation_class = RsmId
    TreRSMAPA.tre_implementation_field = "rsm_adjustable_parameter"
    TreRSMAPA.tre_implementation_class = RsmAdjustableParameterA
    TreRSMAPB.tre_implementation_field = "rsm_adjustable_parameter"
    TreRSMAPB.tre_implementation_class = RsmAdjustableParameterB
    TreRSMDCA.tre_implementation_field = "rsm_direct_covariance"
    TreRSMDCA.tre_implementation_class = RsmDirectCovarianceA
    TreRSMECB.tre_implementation_field = "rsm_indirect_covariance"
    TreRSMECB.tre_implementation_class = RsmIndirectCovarianceB


# The geocal class of each RSM TRE, to say why a TRE couldn't be parsed
_rsm_tre_class: dict[str, Any] = {
    "RSMGGA": RsmGrid,
    "RSMPCA": RsmRationalPolynomial,
    "RSMGIA": RsmMultiSection,
    "RSMPIA": RsmMultiSection,
    "RSMIDA": RsmId,
    "RSMAPA": RsmAdjustableParameterA,
    "RSMAPB": RsmAdjustableParameterB,
    "RSMDCA": RsmDirectCovarianceA,
    "RSMECB": RsmIndirectCovarianceB,
}

# ---------------------------------------------------------
# This provides a higher level interface to the RSM TREs,
# using a C++ Rsm object
# to read and write the full set of TREs.
# ---------------------------------------------------------

if have_pynitf and not suppress_rsm:

    class RsmImageSegmentHook(NitfSegmentHook):
        """Write the RSM TREs of an image segment from seg.rsm, and read
        them back into seg.rsm.

        Note that when writing, all the RSM TREs are removed and written
        again from the Rsm object (which TREs are needed depends on the
        Rsm), with the TRE fields coming from the Rsm (e.g., RSMIDA from
        rsm.rsm_id). So edits to the RSM TREs themselves are lost, even
        in a segment hook that runs after this one. To change what is
        written, change the Rsm (this is a known limitation, see
        test_modify_rsm_tre)."""

        def __init__(self) -> None:
            # Temporarily take out the direct and indirect error covariances
            # self.rsm_tre_tag_list =  ['RSMIDA', 'RSMPIA','RSMPCA', 'RSMDCA',
            #                          'RSMDCB',
            #                          'RSMAPA', 'RSMAPB', 'RSMECA', 'RSMECB',
            #                          'RSMGIA', 'RSMGGA']
            self.rsm_tre_tag_list = [
                "RSMIDA",
                "RSMPIA",
                "RSMPCA",
                "RSMDCA",
                "RSMECB",
                "RSMAPA",
                "RSMAPB",
                "RSMGIA",
                "RSMGGA",
            ]

        def after_init_hook(self, seg: Any, nitf_file: Any) -> None:
            seg.rsm = None

        def after_append_hook(self, seg: Any, nitf_file: Any) -> None:
            if not hasattr(seg, "rsm"):
                seg.rsm = None

        def _rsm_add_rec(self, seg: Any, v: Any) -> None:
            if isinstance(v, RsmRpPlusGrid):
                self._rsm_add_rec(seg, v.rational_polynomial)
                self._rsm_add_rec(seg, v.correction_grid)
            elif isinstance(v, RsmRationalPolynomial):
                t = TreRSMPCA()
                t.rsm_rational_polynomial = v
                t.update_raw_field()
                seg.tre_list.append(t)
            elif isinstance(v, RsmGrid):
                t = TreRSMGGA()
                t.rsm_grid = v
                t.update_raw_field()
                seg.tre_list.append(t)
            elif isinstance(v, RsmMultiSection):
                if isinstance(v.section(0, 0), RsmRationalPolynomial):
                    t = TreRSMPIA()
                    t.rsm_multi_section = v
                    t.update_raw_field()
                    seg.tre_list.append(t)
                elif isinstance(v.section(0, 0), RsmGrid):
                    t = TreRSMGIA()
                    t.rsm_multi_section = v
                    t.update_raw_field()
                    seg.tre_list.append(t)
                else:
                    raise TypeError(
                        "Unknown section in RsmMultiSection " + str(v.section(0, 0))
                    )
                for i in range(v.number_row_section):
                    for j in range(v.number_col_section):
                        self._rsm_add_rec(seg, v.section(i, j))
            else:
                raise TypeError("Unknown Rsm element " + str(v))

        def before_write_hook(self, seg: Any, nitf_file: Any) -> None:
            """Remove all the existing RSM TREs (if any), and add the TREs
            to store seg.rsm"""
            # Remove any existing RSM Tres
            seg.tre_list = [
                t for t in seg.tre_list if t.tre_tag not in self.rsm_tre_tag_list
            ]
            # Currently only handle one RSM TRE set. We could extend this if needed.
            if seg.rsm:
                t = TreRSMIDA()
                t.rsm_id = seg.rsm.rsm_id
                seg.tre_list.append(t)
                if seg.rsm.rsm_adjustable_parameter:
                    if isinstance(
                        seg.rsm.rsm_adjustable_parameter, RsmAdjustableParameterA
                    ):
                        t = TreRSMAPA()
                    else:
                        t = TreRSMAPB()
                    t.rsm_adjustable_parameter = seg.rsm.rsm_adjustable_parameter
                    seg.tre_list.append(t)
                if seg.rsm.rsm_direct_covariance:
                    t = TreRSMDCA()
                    t.rsm_direct_covariance = seg.rsm.rsm_direct_covariance
                    seg.tre_list.append(t)
                if seg.rsm.rsm_indirect_covariance:
                    t = TreRSMECB()
                    t.rsm_indirect_covariance = seg.rsm.rsm_indirect_covariance
                    seg.tre_list.append(t)
                self._rsm_add_rec(seg, seg.rsm.rsm_base)

        def _rsm_find_tre_list(
            self,
            seg: Any,
            tre_tag: str,
            edition: str | None,
            sec_row: int | None = None,
            sec_col: int | None = None,
        ) -> list[Any]:
            if sec_row is None:
                return [
                    i
                    for i in seg.tre_list
                    if i.tre_tag == tre_tag
                    and (edition is None or i.edition == edition)
                ]
            return [
                i
                for i in seg.tre_list
                if i.tre_tag == tre_tag
                and (edition is None or i.edition == edition)
                and i.row_section_number == sec_row
                and i.col_section_number == sec_col
            ]

        def _rsm_find_tre(
            self,
            seg: Any,
            tre_tag: str,
            edition: str | None = None,
            sec_row: int | None = None,
            sec_col: int | None = None,
        ) -> Any:
            t = self._rsm_find_tre_list(seg, tre_tag, edition, sec_row, sec_col)
            if len(t) > 1:
                raise RuntimeError(
                    f"Found multiple TRE {tre_tag} where only one expected"
                )
            return t[0] if len(t) == 1 else None

        def _rsm_check_parsed(self, seg: Any) -> None:
            """Raise a RuntimeError that says why, if one of the RSM TREs
            couldn't be parsed. pynitf keeps a TRE it can't parse as a
            TreUnknown (with a warning), which used to give a bare
            AttributeError here (finding 202)."""
            for t in seg.tre_list:
                if isinstance(t, TreUnknown) and t.tre_tag in self.rsm_tre_tag_list:
                    cls = _rsm_tre_class[t.tre_tag]
                    # pynitf reads the TRE, then writes it again to check
                    # it: either can fail
                    try:
                        obj = cls.read_tre_string(t.tre_bytes.decode("utf-8"))
                        obj.tre_string()
                        reason = "pynitf couldn't parse it"
                    except Exception as e:  # noqa: BLE001
                        reason = str(e).strip()
                    raise RuntimeError(
                        f"Can't read the RSM of this image segment: its {t.tre_tag}"
                        f" TRE can't be read. {cls.__name__} says: {reason}"
                    )

        def after_read_hook(self, seg: Any, nitf_file: Any) -> None:
            """Read all the RSM TREs to fill in seg.rsm. If there are no RSM TREs,
            then set seg.rsm to None. If an RSM TRE couldn't be parsed, raise a
            RuntimeError that says which and why."""
            self._rsm_check_parsed(seg)
            # Currently only handle one RSM TRE set. We could extend this if needed.
            if self._rsm_find_tre(seg, "RSMIDA") is None:
                return
            t = self._rsm_find_tre(seg, "RSMIDA")
            r = Rsm(t.rsm_id)
            edition = t.edition
            t = self._rsm_find_tre(seg, "RSMAPA")
            if t is not None:
                r.rsm_adjustable_parameter = t.rsm_adjustable_parameter
            t = self._rsm_find_tre(seg, "RSMAPB")
            if t is not None:
                r.rsm_adjustable_parameter = t.rsm_adjustable_parameter
            t = self._rsm_find_tre(seg, "RSMDCA")
            if t is not None:
                r.rsm_direct_covariance = t.rsm_direct_covariance
            t = self._rsm_find_tre(seg, "RSMECB")
            if t is not None:
                r.rsm_indirect_covariance = t.rsm_indirect_covariance
            rsm_rp = None
            rsm_g = None
            if self._rsm_find_tre(seg, "RSMPIA", edition) is not None:
                rsm_rp = self._rsm_find_tre(seg, "RSMPIA", edition).rsm_multi_section
                for i in range(rsm_rp.number_row_section):
                    for j in range(rsm_rp.number_col_section):
                        t = self._rsm_find_tre(
                            seg, "RSMPCA", edition, sec_row=i + 1, sec_col=j + 1
                        )
                        if t is None:
                            raise RuntimeError(
                                f"Could find RSMPCA for ({i + 1:d}, {j + 1:d})"
                            )
                        rsm_rp.section(i, j, t.rsm_rational_polynomial)
            if self._rsm_find_tre(seg, "RSMGIA", edition) is not None:
                rsm_g = self._rsm_find_tre(seg, "RSMGIA", edition).rsm_multi_section
                for i in range(rsm_g.number_row_section):
                    for j in range(rsm_g.number_col_section):
                        t = self._rsm_find_tre(
                            seg, "RSMGGA", edition, sec_row=i + 1, sec_col=j + 1
                        )
                        if t is None:
                            raise RuntimeError(
                                f"Could find RSMGGA for ({i + 1:d}, {j + 1:d})"
                            )
                        rsm_g.section(i, j, t.rsm_grid)
            if (
                rsm_rp is None
                and self._rsm_find_tre(seg, "RSMPCA", edition) is not None
            ):
                rsm_rp = self._rsm_find_tre(
                    seg, "RSMPCA", edition
                ).rsm_rational_polynomial
            if rsm_g is None and self._rsm_find_tre(seg, "RSMGGA", edition) is not None:
                rsm_g = self._rsm_find_tre(seg, "RSMGGA", edition).rsm_grid
            if rsm_rp is None and rsm_g is None:
                raise RuntimeError("Can't find either a RSMPCA or RSMGGA in TRE list")
            if rsm_rp is not None:
                if rsm_g is not None:
                    r.rsm_base = RsmRpPlusGrid(rsm_rp, rsm_g)
                else:
                    r.rsm_base = rsm_rp
            else:
                # Not both None, checked above
                assert rsm_g is not None
                r.rsm_base = rsm_g
            seg.rsm = r

        def before_str_hook(self, seg: Any, nitf_file: Any, fh: IO[str]) -> None:
            """Called at the start of NitfSegment.__str__"""
            if seg.rsm:
                print(seg.rsm, file=fh)
            else:
                print("Rsm: None", file=fh)

        def before_str_tre_hook(
            self, seg: Any, tre: Any, nitf_file: Any, fh: IO[str]
        ) -> bool:
            """Called before printing a TRE. If this returns true we assume
            that this class has handled the TRE printing. Otherwise, we
            call print on the tre"""
            if tre.tre_tag in self.rsm_tre_tag_list:
                print(f"{tre.tre_tag}: See RSM above", file=fh)
                return True
            return False

    NitfSegmentHookSet.add_default_hook(RsmImageSegmentHook())

    def tre_str_to_rsm(t: str) -> Rsm | None:
        """MSP dumps a RSM it generates out as a string that is a set of TREs.
        This function interprets this string."""

        # Wrap up as an image segment, just to reuse code we already have. This
        # just provides a tre_list and a place to stick rsm.
        class FakeSeg:
            tre_list: list[Any]
            rsm: Rsm | None = None

        fseg = FakeSeg()
        fseg.tre_list = read_tre_data(re.sub(r"\n", "", t).encode("utf8"))
        isegh = RsmImageSegmentHook()
        isegh.after_read_hook(fseg, None)
        return fseg.rsm


if have_pynitf and not suppress_rsm:
    __all__ = [
        "tre_str_to_rsm",
    ]
else:
    __all__ = []
