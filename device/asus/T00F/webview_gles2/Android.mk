#
# Copyright (C) 2026 The LineageOS Project
#
# Build-time patched Chromium SystemWebView for PowerVR SGX544MP2 (GLES 2.0 only).
# Replaces the prebuilt `webview` package without modifying external/chromium-webview.
#

ifeq ($(TARGET_ARCH),x86)

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := webview_t00f
LOCAL_MODULE_CLASS := APPS
LOCAL_PRODUCT_MODULE := true
LOCAL_MULTILIB := both
LOCAL_OVERRIDES_PACKAGES := webview
LOCAL_CERTIFICATE := $(DEFAULT_SYSTEM_DEV_CERTIFICATE)
LOCAL_REQUIRED_MODULES := \
    libwebviewchromium_loader \
    libwebviewchromium_plat_support

WEBVIEW_GLES2_SRC := external/chromium-webview/prebuilt/x86/webview.apk
WEBVIEW_GLES2_PATCHER := $(LOCAL_PATH)/patch_webview_gles2.py
WEBVIEW_GLES2_OUT := $(call intermediates-dir-for,APPS,webview_t00f)/webview_gles2.apk

$(WEBVIEW_GLES2_OUT): $(WEBVIEW_GLES2_SRC) $(WEBVIEW_GLES2_PATCHER)
	@mkdir -p $(dir $@)
	python3 $(WEBVIEW_GLES2_PATCHER) $< $@

LOCAL_PREBUILT_MODULE_FILE := $(WEBVIEW_GLES2_OUT)
LOCAL_PREBUILT_JNI_LIBS_x86 := @lib/x86/libwebviewchromium.so

include $(BUILD_PREBUILT)

endif
