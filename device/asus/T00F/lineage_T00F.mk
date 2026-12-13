# Boot animation (half-res cuts bootanimation RAM from ~148MB to ~37MB on 720p)
TARGET_SCREEN_HEIGHT := 1280
TARGET_SCREEN_WIDTH := 720
TARGET_BOOTANIMATION_HALF_RES := true

# Build a reduced system image for the constrained T00F system partition.
T00F_OMIT_OPTIONAL_APPS := true

# 18.1 port: native bridge adapted from Houdini v2 (6.1.2d_x) to Android 11 v6 via libnativebridge.
PRODUCT_SYSTEM_DEFAULT_PROPERTIES += \
    ro.dalvik.vm.native.bridge=libhoudini.so \
    ro.enable.native.bridge.exec=1

# Inherit some common CM stuff.
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

$(call inherit-product, vendor/lineage/config/common_mini_phone.mk)

# Inherit device configuration
$(call inherit-product, device/asus/T00F/device.mk)

PRODUCT_RUNTIMES := runtime_libart_default

## Device identifier. This must come after all inclusions
PRODUCT_NAME := lineage_T00F
PRODUCT_BRAND := asus
PRODUCT_MODEL := ASUS Zenfone 5
PRODUCT_MANUFACTURER := asus
PRODUCT_DEVICE := T00F

PRODUCT_BUILD_PROP_OVERRIDES += \
    PRODUCT_NAME=WW_T00F \
    PRIVATE_BUILD_DESC="a500cg-user 5.0 LRX21V WW_user_3.24.40.87_20151222_34 release-keys"

# Exclude broken AOSP Camera2 (Camera HALv1 incompatible); Snap is used instead
PRODUCT_PACKAGES := $(filter-out Camera2,$(PRODUCT_PACKAGES))

