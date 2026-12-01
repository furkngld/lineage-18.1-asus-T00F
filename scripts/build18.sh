#!/bin/bash
# T00F LineageOS 18.1 (Android 11) port build.
# Logs: /tmp/t00f-build18.log
set -x
cd /home/furkan/android/t00f/lineage-18.1 || exit 1

. /home/furkan/android/t00f/env.sh
# 18.1 uses its own prebuilt JDK 11; do NOT force JAVA_HOME 8 here.
unset JAVA_HOME

source build/envsetup.sh
export LANG=C
export WITH_ADB_INSECURE=true
lunch lineage_T00F-userdebug || exit 1

# Kernel 3.10 build sanity: x86 kernel cross toolchain (LOS manifest ships it
# under prebuilts/gcc/linux-x86/x86/, which BoardConfigKernel.mk expects).
ls prebuilts/gcc/linux-x86/x86/x86_64-linux-android-4.9/bin/x86_64-linux-android-gcc >/dev/null 2>&1 \
   || echo "WARNING: x86 kernel cross toolchain missing (kernel build will fail)"

# CPU/IO allowance: nice 5 keeps the desktop ahead, but the build otherwise
# runs hard (user-approved ~70%+ CPU). Best-effort I/O class 6 for the HDD.
# Applied to THIS shell's PID; every child (mka→kati→ninja→cc1) inherits.
ionice -c 2 -n 6 -p $$ 2>/dev/null
renice -n 5 -p $$ >/dev/null 2>&1
# soong_build is a Go program with a multi-GB heap; a tighter GC keeps the
# live set smaller, which cuts swap thrash on RAM-limited hosts.
export GOGC=50
mka bacon -j4
ret=$?
echo "BUILD18 EXIT: $ret"
echo "BUILD18 WRAPPER EXIT: $ret"
exit "$ret"
