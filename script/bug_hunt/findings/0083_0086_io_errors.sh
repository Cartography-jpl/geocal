#!/bin/bash
# Findings 83 to 86: one system call on one file fails (strace does it, no
# change to the code), as a full disk or a bad block would make it.
#
#   ./py.sh bash $PWD/findings/0083_0086_io_errors.sh
#
# 83  a VICAR or IBIS file whose close fails: the error is raised, then the
#     destructor closes the file again and the VICAR library crashes
# 84  a GeoTIFF written through GdalRasterImage with the disk full: no
#     error at all, the file reads back as zeros
# 85  a read error in an MSPI configuration file: the values are 0
# 86  a read error in a SPICE binary kernel: the position is NaN, no error
U=$BH_REPO/unit_test_data
d=$BH_WORK/work/f83
mkdir -p "$d"
cd "$d" || exit 1
run() { # FILE CALL ERROR WHEN, the python program on stdin
    f=$1
    cat > prog.py
    command rm -f f83.img f83.tif
    /usr/bin/strace -f -o trace.txt -P "$f" -P "$(realpath -m "$f")" -e trace=read,pread64,write,close,ftruncate,openat \
        -e "inject=$2:error=$3:when=$4" python prog.py 2>&1 | grep -v RDRND | cut -c1-200
    echo "   exit status ${PIPESTATUS[0]}, $(grep -c INJECTED trace.txt) call made to fail"
}
echo "== 83: VicarRasterImage, the first write to the file fails with ENOSPC"
run f83.img write ENOSPC 1 <<'PY'
import geocal
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 15, 15, 10, 10)
f = geocal.VicarRasterImage("f83.img", mi, "BYTE")
try:
    f.write(0, 0, 5)
    f.close()
except RuntimeError as e:
    print("   close raised:", " ".join(str(e).split()), flush=True)
print("   dropping the object", flush=True)
del f
print("   still alive", flush=True)
PY
echo "== 83: IbisFile, the second write to the file fails with ENOSPC"
run f83.img write ENOSPC 2 <<'PY'
import geocal
f = geocal.IbisFile("f83.img", 10, ["FULL", "DOUB"])
try:
    f.close()
except RuntimeError as e:
    print("   close raised:", " ".join(str(e).split()), flush=True)
print("   dropping the object", flush=True)
del f
print("   still alive", flush=True)
PY
echo "== 84: GdalRasterImage, every write to the file fails with ENOSPC"
run f83.tif write ENOSPC 1+ <<'PY'
import geocal, numpy as np
f = geocal.GdalRasterImage("f83.tif", "GTiff", 50, 50, 1, geocal.GdalRasterImage.Byte)
f.write(0, 0, np.full((50, 50), 7, dtype=np.int32))
f.flush()
f.close()
del f
print("   written and closed with no error", flush=True)
try:
    print("   pixels that are 7 when read back:",
          int((geocal.GdalRasterImage("f83.tif").read(0, 0, 50, 50) == 7).sum()), "of 2500")
except RuntimeError as e:
    print("   reading it back:", " ".join(str(e).split())[:150])
PY
echo "== 85: MspiGimbal, the first read of its configuration file fails with EIO"
run "$U/AIRMSPI_CONFIG_CAMERA_MODEL_0003.config" read EIO 1 <<PY
import geocal
g = geocal.MspiGimbal("$U/AIRMSPI_CONFIG_CAMERA_MODEL_0003.config")
print("   epsilon, psi, theta:", g.epsilon, g.psi, g.theta, "(the file says 1.25, 0, 0.059)")
PY
echo "== 86: SpiceOrbit, the tenth read of the ISS kernel fails with EIO"
run "$U/iss_kernel/spk/iss_2015.bsp" read EIO 10 <<PY
import geocal
orb = geocal.SpiceOrbit(geocal.SpiceOrbit.ISS_ID, "$U/iss_kernel/iss.ker")
t = geocal.Time.parse_time("2015-10-27T00:05:09Z")
p = geocal.Geodetic(-51.7997916717, 19.9585630358, 425544.77021)
print("   distance from the right position (m):", geocal.distance(orb.position_cf(t), p))
PY
