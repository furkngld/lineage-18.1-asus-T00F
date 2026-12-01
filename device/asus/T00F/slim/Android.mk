LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := t00f_omit_optional_apps
LOCAL_MODULE_CLASS := ETC
LOCAL_VENDOR_MODULE := true
LOCAL_SRC_FILES := t00f_omit_optional_apps
LOCAL_OVERRIDES_MODULES := \
    Backgrounds \
    BasicDreams \
    EasterEgg \
    LiveWallpapersPicker \
    ManagedProvisioning \
    NotoSansCuneiform-Regular.ttf \
    NotoSansEgyptianHieroglyphs-Regular.ttf \
    NotoSerifCJK-Regular.ttc \
    PhotoTable \
    Seedvault \
    ThemePicker \
    Traceur \
    Updater
include $(BUILD_PREBUILT)
