#!/usr/bin/env bash
set -euo pipefail

if [ $# -lt 1 ]; then
    echo "Usage: $0 <path-to-lineage-18.1-root>"
    exit 1
fi

TREE="$(realpath "$1")"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

declare -A PATCH_MAP=(
    ["art"]="art.patch"
    ["bionic"]="bionic.patch"
    ["build/make"]="build-make.patch"
    ["build/soong"]="build-soong.patch"
    ["external/conscrypt"]="external-conscrypt.patch"
    ["external/e2fsprogs"]="external-e2fsprogs.patch"
    ["external/libavc"]="external-libavc.patch"
    ["external/libhevc"]="external-libhevc.patch"
    ["external/skia"]="external-skia.patch"
    ["external/tinyalsa"]="external-tinyalsa.patch"
    ["frameworks/av"]="frameworks-av.patch"
    ["frameworks/base"]="frameworks-base.patch"
    ["frameworks/libs/systemui"]="frameworks-libs-systemui.patch"
    ["frameworks/native"]="frameworks-native.patch"
    ["hardware/broadcom/wlan"]="hardware-broadcom-wlan.patch"
    ["hardware/interfaces"]="hardware-interfaces.patch"
    ["hardware/ril"]="hardware-ril.patch"
    ["packages/apps/FMRadio"]="packages-apps-FMRadio.patch"
    ["packages/apps/Gallery2"]="packages-apps-Gallery2.patch"
    ["packages/apps/Settings"]="packages-apps-Settings.patch"
    ["packages/apps/Snap"]="packages-apps-Snap.patch"
    ["packages/modules/NetworkStack"]="packages-modules-NetworkStack.patch"
    ["system/core"]="system-core.patch"
    ["system/libhidl"]="system-libhidl.patch"
    ["system/libhwbinder"]="system-libhwbinder.patch"
    ["system/timezone"]="system-timezone-2026f.patch"
    ["vendor/lineage"]="vendor-lineage.patch"
)

FAILED=0
for rel in "${!PATCH_MAP[@]}"; do
    patch_file="$REPO_ROOT/patches/${PATCH_MAP[$rel]}"
    target="$TREE/$rel"
    if [ ! -d "$target" ]; then
        echo "SKIP: $target not found"
        continue
    fi
    if git -C "$target" apply --check "$patch_file" 2>/dev/null; then
        echo "APPLY: $rel <- ${PATCH_MAP[$rel]}"
        git -C "$target" apply "$patch_file"
    elif git -C "$target" apply --reverse --check "$patch_file" 2>/dev/null; then
        echo "SKIP (already applied): $rel <- ${PATCH_MAP[$rel]}"
    else
        echo "ERROR: ${PATCH_MAP[$rel]} failed to apply in $rel:" >&2
        git -C "$target" apply --check "$patch_file" || true
        FAILED=1
    fi
done

if [ "$FAILED" -ne 0 ]; then
    echo "ERROR: One or more patches failed to apply cleanly." >&2
    exit 1
fi

echo "Done. For tzdata2026f, download tzdata2026f.tar.gz into system/timezone/input_data/iana/original/ and run system/timezone/update-tzdata.py (with LC_ALL=C)."
