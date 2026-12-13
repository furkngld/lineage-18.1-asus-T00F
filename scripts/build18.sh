#!/usr/bin/env bash
# Portable LineageOS 18.1 (Android 11) incremental build wrapper for ASUS Zenfone 5 (T00F / T00J).
# Usage:
#   LINEAGE_DIR=/path/to/lineage-18.1 bash scripts/build18.sh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LINEAGE_DIR="${LINEAGE_DIR:-$(pwd)}"
BUILD_TYPE="${BUILD_TYPE:-userdebug}"
JOBS="${JOBS:-$(nproc)}"

if [ ! -f "$LINEAGE_DIR/build/envsetup.sh" ]; then
    echo "ERROR: $LINEAGE_DIR does not look like a LineageOS 18.1 source tree." >&2
    echo "Set LINEAGE_DIR=/path/to/lineage-18.1 or run from the LineageOS root." >&2
    exit 1
fi

cd "$LINEAGE_DIR"

if [ -f "$SCRIPT_DIR/env.sh" ]; then
    # shellcheck source=/dev/null
    . "$SCRIPT_DIR/env.sh"
fi

# LineageOS 18.1 uses its own prebuilt JDK 11; do not override JAVA_HOME.
unset JAVA_HOME

# shellcheck source=/dev/null
# Keep nounset disabled across Android envsetup/lunch/mka (envsetup.sh references unset $TOP)
set +u
source build/envsetup.sh
export LANG=C
export BUILD_USERNAME="${BUILD_USERNAME:-furkngld}"
export BUILD_HOSTNAME="${BUILD_HOSTNAME:-zenfone5}"
export BUILD_NUMBER="${BUILD_NUMBER:-eng.${BUILD_USERNAME}.$(date +%Y%m%d.%H%M%S)}"
export KBUILD_BUILD_USER="${KBUILD_BUILD_USER:-$BUILD_USERNAME}"
export KBUILD_BUILD_HOST="${KBUILD_BUILD_HOST:-$BUILD_HOSTNAME}"
export WITH_ADB_INSECURE="${WITH_ADB_INSECURE:-true}"
export GOGC="${GOGC:-50}"

lunch "lineage_T00F-${BUILD_TYPE}"

if [ ! -x prebuilts/gcc/linux-x86/x86/x86_64-linux-android-4.9/bin/x86_64-linux-android-gcc ]; then
    echo "WARNING: prebuilt x86 kernel cross toolchain missing (kernel build may fail)." >&2
fi

ionice -c 2 -n 6 -p $$ 2>/dev/null || true
renice -n 5 -p $$ >/dev/null 2>&1 || true

mka bacon -j"$JOBS"
