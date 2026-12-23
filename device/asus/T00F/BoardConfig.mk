#
# Copyright 2013 The Android Open-Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

TARGET_ARCH := x86
# XXX(18.1-port): keep the atom variant for now; if the R-era clang rejects
# -march=atom, fall back to TARGET_ARCH_VARIANT := x86 (Bliss r-x86 uses x86).
TARGET_ARCH_VARIANT := atom
TARGET_CPU_ABI := x86
TARGET_CPU_ABI2 := armeabi-v7a
TARGET_CPU_ABI_LIST := x86,armeabi-v7a,armeabi
TARGET_CPU_ABI_LIST_32_BIT := x86,armeabi-v7a,armeabi
TARGET_NATIVE_BRIDGE_ARCH := arm
TARGET_NATIVE_BRIDGE_ARCH_VARIANT := armv7-a-neon
TARGET_NATIVE_BRIDGE_CPU_VARIANT := generic
TARGET_NATIVE_BRIDGE_ABI := armeabi-v7a armeabi
TARGET_BOARD_PLATFORM := clovertrail
TARGET_BOOTLOADER_BOARD_NAME := clovertrail
TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := true

# Keep the system, vendor, and boot image identities consistent with the
# stock firmware from which the proprietary components were taken.
BUILD_FINGERPRINT := asus/WW_a500cg/ASUS_T00F:5.0/LRX21V/WW_user_3.24.40.87_20151222_34:user/release-keys

# Some legacy recoveries return an empty product property.  Keep rejecting
# known non-T00F devices, but allow installation when recovery reports "".
TARGET_OTA_ASSERT_DEVICE := T00F,T00F1,T00G,T00J,T00J1,ASUS_T00J,ASUS_T00G,ASUS_T00F,a600cg,a500cg,a501cg,

# Compatibility shims for proprietary binaries and libraries.
# Oreo's linker consumes these at build time; LD_SHIM_LIBS exported by init
# is not parsed by this linker version.
TARGET_LD_SHIM_LIBS := \
    /system/bin/mmgr|libshim_mmgr.so \
    /system/bin/gpsd|libshim_gps.so \
    /system/lib/hw/gps.redhookbay.so|libshim_gps.so \
    /system/lib/hw/sensors.vendor.redhookbay.so|libshim_sensors.so \
    /system/lib/libtcs.so|libshim_tcs.so \
    /system/lib/libparameter.so|libshim_audio.so \
    /system/lib/parameter-framework-plugins/Audio/libroute-subsystem.so|libshim_audio.so \
    /system/lib/parameter-framework-plugins/Audio/libtinyalsa-subsystem.so|libshim_audio.so \
    /system/lib/libaudience-manager.so|libshim_audio.so \
    /system/lib/hw/camera.vendor.redhookbay.so|libshim_camera.so \
    /system/lib/libcamera_client.so|libshim_camera_parameters.so \
    /system/bin/customize_service|libstock_crypto.so \
    /system/lib/hw/keystore.vendor.clovertrail.so|libstock_crypto.so \
    /system/lib/libkeymaster.so|libstock_crypto.so

# Specific headers
TARGET_BOARD_KERNEL_HEADERS := device/asus/T00F/kernel-headers
TARGET_SPECIFIC_HEADER_PATH := device/asus/T00F/include
TARGET_SYSTEM_PROP += device/asus/T00F/system.prop
TARGET_DROIDBOOT_LIBS := libintel_droidboot

# OTA Packaging / Bootimg creation
TARGET_RELEASETOOLS_EXTENSIONS := device/asus/T00F/releasetools
BOARD_CUSTOM_BOOTIMG := true
BOARD_CUSTOM_MKBOOTIMG := device/asus/T00F/mkbootimg/mkbootimg-wrap
BOARD_CUSTOM_BOOTIMG_MK := device/asus/T00F/mkbootimg.mk
DEVICE_BASE_BOOT_IMAGE := device/asus/T00F/base_images/boot.img
DEVICE_BASE_RECOVERY_IMAGE := device/asus/T00F/base_images/recovery.img
BOARD_ROOT_EXTRA_SYMLINKS += /system/vendor/lib/modules:lib/modules
BOARD_ROOT_EXTRA_FOLDERS += factory
BOARD_RAMDISK_USE_XZ := true

# Inline kernel building
TARGET_KERNEL_SOURCE := kernel/asus/T00F
TARGET_KERNEL_ARCH := x86
BOARD_KERNEL_IMAGE_NAME := bzImage
TARGET_KERNEL_CONFIG := lineage_T00F_defconfig
BOARD_KERNEL_CMDLINE := init=/init pci=noearly loglevel=4 androidboot.bootmedia=sdcard androidboot.hardware=redhookbay watchdog.watchdog_thresh=60 androidboot.spid=xxxx:xxxx:xxxx:xxxx:xxxx:xxxx androidboot.serialno=01234567890123456789 ip=50.0.0.2:50.0.0.1::255.255.255.0::usb0:on vmalloc=172M panic=5

# Adb
BOARD_FUNCTIONFS_HAS_SS_COUNT := true

# Audio
BOARD_USES_ALSA_AUDIO := true
BOARD_USES_TINY_ALSA_AUDIO := true
TARGET_TINY_ALSA_IGNORE_SILENCE_SIZE := true

# Binder API version
TARGET_USES_64_BIT_BINDER := true

# Bluetooth
BOARD_HAVE_BLUETOOTH := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := device/asus/T00F/bluetooth

# Camera
INTEL_USE_CAMERA_UVC := true
INTEL_VIDEO_XPROC_SHARING := true
BOARD_GLOBAL_CFLAGS += -DCAMERA_VENDOR_L_COMPAT
TARGET_PROVIDES_CAMERA_HAL := true
TARGET_HAS_LEGACY_CAMERA_HAL1 := true

# Charger
WITH_CM_CHARGER := false
BOARD_CHARGER_ENABLE_SUSPEND := true
BOARD_HEALTHD_CUSTOM_CHARGER_RES := device/asus/T00F/charger/images

# Dex-preoptimization
# The 1.23 GiB system partition needs the space for the Google Apps package.
# Keep this conditional so a build can opt back in with WITH_DEXPREOPT=true.
ifeq ($(WITH_DEXPREOPT),)
  WITH_DEXPREOPT := false
endif

# Android 11 (R) legacy-device build flags.
# Flattened APEXes are the legacy default; never build the updatable APEX
# images, and keep the dex2oat preoptimization scope minimal if enabled.
DEXPREOPT_GENERATE_APEX_IMAGE := false
DEXPREOPT_USE_APEX_IMAGE := false
WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY := true
WITH_DEXPREOPT_DEBUG_INFO := false
DONT_UNCOMPRESS_PRIV_APPS_DEXS := true

# Saltwell Atom Z2560 has no SSE4.2 (supports up to SSSE3).
# MALLOC_SVELTE := false enables jemalloc5 tcache (2 arenas) for fast allocations,
# while MALLOC_SVELTE_FOR_LIBC32 := true keeps Scudo (which hardcodes -msse4.2/popcnt) disabled on 32-bit libc.
MALLOC_SVELTE := false
MALLOC_SVELTE_FOR_LIBC32 := true

# Old x86 blobs link against symbols the R build system flags; allow them
# until each blob has been re-evaluated, and tolerate duplicate rules from
# the O-era .mk files until the tree is fully modernized.
BUILD_BROKEN_PREBUILT_ELF_FILES := true
BUILD_BROKEN_DUP_RULES := true
# Legacy build macros the 15.1-era tree still uses; the smdk4412/i9300
# 18.1 trees ship with exactly this escape hatch set.
BUILD_BROKEN_USES_BUILD_COPY_HEADERS := true
BUILD_BROKEN_USES_BUILD_HOST_EXECUTABLE := true
BUILD_BROKEN_USES_BUILD_HOST_STATIC_LIBRARY := true

# Intel SGX gralloc0 allocates buffers with vendor-specific usage bits the
# stricter R validation would reject (same value as RAZR i / smi port).
TARGET_ADDITIONAL_GRALLOC_10_USAGE_BITS := 0x200000U

# Porting phase: ignore neverallow violations while the legacy policy is
# upgraded 26 -> 30.  Remove once enforcing boot is verified.
SELINUX_IGNORE_NEVERALLOWS := true

# Hardware: the LineageSDK CMHW class was dropped in LineageOS 16.0, so the
# T00F cmhw performance hooks are no longer wired into the framework.

# Health: BOARD_HAL_STATIC_LIBRARIES is obsolete on R (healthd static-lib
# mechanism removed).  libhealthd.clovertrail gets wired into the
# health@2.1-impl during the Kapı F port; nothing to declare here for now.

# IMG graphics
BOARD_USES_PRE_ION_X86 := true
ENABLE_IMG_GRAPHICS := true
HWUI_IMG_FBO_CACHE_OPTIM := true
TARGET_INTEL_HWCOMPOSER_FORCE_ONLY_ONE_RGB_LAYER := true

# IMG Graphics: System's VSYNC phase offsets in nanoseconds
# Standalone android.hardware.graphics.allocator@2.0-service already registers IAllocator/default.
SF_START_GRAPHICS_ALLOCATOR_SERVICE := false
NUM_FRAMEBUFFER_SURFACE_BUFFERS := 3
VSYNC_EVENT_PHASE_OFFSET_NS := 0
SF_VSYNC_EVENT_PHASE_OFFSET_NS := 6000000

INTEL_VA := true
BUILD_WITH_FULL_STAGEFRIGHT := true
BOARD_USES_VIDEO := true

# enabled to carry out all drawing operations performed on a View's canvas with GPU for 2D rendering pipeline.
USE_OPENGL_RENDERER := true

# Disable an optimization that causes rendering issues for us
TARGET_REQUIRES_SYNCHRONOUS_SETSURFACE := true

# Init
TARGET_INIT_VENDOR_LIB := libinit_ctp
TARGET_LIBINIT_DEFINES_FILE := device/asus/T00F/init/init_ctp.cpp
TARGET_INIT_UMOUNT_AND_FSCK_IS_UNSAFE := true

# Lights
TARGET_PROVIDES_LIBLIGHT := true

# Media
TARGET_NUPLAYER_CANNOT_SET_SURFACE_WITHOUT_A_FLUSH := true
BOARD_USES_WRS_OMXIL_CORE := true
BOARD_USES_MRST_OMX := true

# Media: DRM Protected Video
BOARD_WIDEVINE_OEMCRYPTO_LEVEL := 1
#USE_INTEL_SECURE_AVC := true

BOARD_GLOBAL_CFLAGS += -DGFX_BUF_EXT

# Partitions
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_USE_F2FS := true
# T00F OSIP recovery slots hold 32,000 sectors.  Omit the optional recovery
# backup client so the LineageOS 15.1 recovery image stays within that limit.
TARGET_RECOVERY_NO_BU := true
BOARD_BOOTIMAGE_PARTITION_SIZE := 16777216
# OSIP recovery slots are exactly 32,000 * 512 bytes, not the nominal 16 MiB
# Android partition size.  Fail the build rather than generating an image the
# Intel OSIP writer cannot install.
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 16384000
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_USERDATAIMAGE_PARTITION_SIZE := 5277466624 ##5277483008 - 16384 // 5033MB
BOARD_CACHEIMAGE_PARTITION_SIZE := 519045120 # // 495MB
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1320157184 # // 1259MB
# Ship /system as a read-only LZ4 squashfs: the tree is larger than the 1259 MB
# partition when ext4, and 3.10.107 has CONFIG_SQUASHFS_LZ4=y (with the
# squashfs metadata NULL-deref fix in fs/squashfs/block.c). fstab.redhookbay
# mounts /system as squashfs to match.
BOARD_SYSTEMIMAGE_FILE_SYSTEM_TYPE := squashfs
BOARD_SYSTEMIMAGE_SQUASHFS_COMPRESSOR := lz4
BOARD_SYSTEMIMAGE_SQUASHFS_COMPRESSOR_OPT := -Xhc
BOARD_SYSTEMIMAGE_SQUASHFS_BLOCK_SIZE := 131072
BOARD_FLASH_BLOCK_SIZE := 131072

# PowerHAL
TARGET_POWERHAL_VARIANT := redhookbay

# Radio
#BOARD_PROVIDES_LIBRIL := true

# Recovery
TARGET_NO_TWO_STEP_RECOVERY := true
TARGET_RECOVERY_PIXEL_FORMAT := "BGRA_8888"
BOARD_GLOBAL_CFLAGS += -DNO_SECURE_DISCARD
TARGET_RECOVERY_FSTAB := device/asus/T00F/rootdir/etc/fstab.redhookbay
TARGET_RECOVERY_DEVICE_MODULES := libinit_ctp librecovery_updater_ctp intel_prop thermald upi_ug31xx
TARGET_RECOVERY_UPDATER_LIBS += libosip_updater
TARGET_RECOVERY_UPDATER_EXTRA_LIBS += libintel_updater liboempartitioning_static

# SELinux
BOARD_SEPOLICY_DIRS += device/asus/T00F/sepolicy

# Vendor Interface Manifest
DEVICE_MANIFEST_FILE := device/asus/T00F/manifest.xml
DEVICE_MATRIX_FILE := device/asus/T00F/compatibility_matrix.xml

# DT2W
TARGET_TAP_TO_WAKE_NODE := "/sys/devices/pci0000:00/0000:00:00.3/i2c-0/0-0020/input/input1/dclick_mode"

# Wifi
BOARD_WLAN_DEVICE           := bcmdhd
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
BOARD_HOSTAPD_PRIVATE_LIB   := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
# XXX(18.1-port): VER_0_8_X no longer exists on R; the bcmdhd driver-cmd lib
# must build against VER_2_1_DEVEL (same as all 18.1 legacy devices).
WPA_SUPPLICANT_VERSION      := VER_2_1_DEVEL
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_HOSTAPD_DRIVER        := NL80211
CONFIG_HS20                 := true
WIFI_DRIVER_FW_PATH_PARAM := "/sys/module/bcm43362/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_AP    := "/system/etc/firmware/fw_bcmdhd_43362_apsta.bin"
WIFI_DRIVER_FW_PATH_STA   := "/system/etc/firmware/fw_bcmdhd_43362.bin"
WIFI_DRIVER_MODULE_ARG := "iface_name=wlan0 firmware_path=/system/etc/firmware/fw_bcmdhd_43362.bin"

# Use the non-open-source parts
include vendor/asus/T00F/BoardConfigVendor.mk
