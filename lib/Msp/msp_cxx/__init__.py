"""The MSP (Mensuration Service Program) python module. Only built when
configure finds MSP, see lib/Msp/msp.am."""

from ._msp_cxx import Msp

__all__ = ["Msp"]
