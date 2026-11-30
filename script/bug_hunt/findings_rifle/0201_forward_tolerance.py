"""Finding 201: Rsm::ground_coordinate_z stops at 0.1 pixel (rsm.cc:373,
root(eq, xint, 0.1)); its comment says 0.01. On NGA's RSM samples MSP matches
NGA's expected ground points to ~1e-5 m, geocal is off by up to ~3 cm.
Run: py.sh python rsm_samples_compare.py  (SUMMARY lines, "max geocal-MSP" fwd)."""
import subprocess, sys, os
here = os.path.dirname(os.path.abspath(__file__))
subprocess.run([sys.executable, os.path.join(here, "..", "rsm_samples_compare.py"), "1", "3"])
