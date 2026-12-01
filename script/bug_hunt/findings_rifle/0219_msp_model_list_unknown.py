"""Finding 186 recheck: Msp.msp_model_list with a plugin name findPlugin doesn't know should raise, not crash.
Msp.msp_model_list (lib/Msp/msp.cc) does csm::Plugin::findPlugin(Plugin) and then t->getNumModels() with no null check.
Usage: BH_PAM=YES py.sh python 0219_msp_model_list_unknown.py NoSuchPlugin   (SIGSEGV = bug; prints RAISED when fixed)"""
import sys
from msp_cxx import Msp
try:
    print(Msp.msp_model_list(sys.argv[1] if len(sys.argv) > 1 else "NoSuchPlugin"), flush=True)
except Exception as e:  # noqa: BLE001
    print("RAISED", type(e).__name__, str(e)[:200])
