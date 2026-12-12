LOCAL_PATH := $(call my-dir)

# Audio

include $(CLEAR_VARS)

LOCAL_SRC_FILES := icu53.c
LOCAL_SHARED_LIBRARIES := libandroidicu
LOCAL_C_INCLUDES := external/icu/libandroidicu/include
LOCAL_CFLAGS := -DANDROID_LINK_SHARED_ICU4C
LOCAL_MODULE := libshim_audio
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)

# Camera

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
    gui/SensorManager.cpp \
    gui/SurfaceComposerClient.cpp \
    ui/GraphicBufferAllocator.cpp \
    ui/GraphicBuffer.cpp \
    ui/GraphicBufferMapper.cpp \
    atomic.cpp

LOCAL_SHARED_LIBRARIES := liblog libcutils libhardware libui libgui libbinder libsensor libutils libsync
LOCAL_MODULE := libshim_camera
LOCAL_MODULE_CLASS := SHARED_LIBRARIES

include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
    CameraParameters.cpp

LOCAL_MODULE := libshim_camera_parameters
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_TAGS := optional

LOCAL_32_BIT_ONLY := true
include $(BUILD_SHARED_LIBRARY)

# hwcomposer

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
    graphicbuffer.cpp

LOCAL_SHARED_LIBRARIES := libui libbinder
LOCAL_MODULE := libgbf
LOCAL_MODULE_CLASS := SHARED_LIBRARIES

include $(BUILD_SHARED_LIBRARY)

# GPSD

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
    gui/SensorManager.cpp \
    crypto_malloc.c \
    gps_compat.c \
    icu53.c \
    ssl_lib.c

LOCAL_SHARED_LIBRARIES := liblog libcutils libgui libbinder libsensor libutils libandroidicu libcrypto libssl
LOCAL_C_INCLUDES := external/icu/libandroidicu/include
LOCAL_CFLAGS := -DANDROID_LINK_SHARED_ICU4C
LOCAL_MODULE := libshim_gps
LOCAL_MODULE_CLASS := SHARED_LIBRARIES

include $(BUILD_SHARED_LIBRARY)

# MMGR

include $(CLEAR_VARS)

LOCAL_SRC_FILES := icu53.c
LOCAL_SHARED_LIBRARIES := libandroidicu
LOCAL_C_INCLUDES := external/icu/libandroidicu/include
LOCAL_CFLAGS := -DANDROID_LINK_SHARED_ICU4C
LOCAL_MODULE := libshim_mmgr
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)

# sensors

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
     icu53.c

LOCAL_SHARED_LIBRARIES := libandroidicu
LOCAL_C_INCLUDES := external/icu/libandroidicu/include
LOCAL_CFLAGS := -DANDROID_LINK_SHARED_ICU4C
LOCAL_MODULE := libshim_sensors
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)

# tcs

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
     icu53.c

LOCAL_SHARED_LIBRARIES := libandroidicu
LOCAL_C_INCLUDES := external/icu/libandroidicu/include
LOCAL_CFLAGS := -DANDROID_LINK_SHARED_ICU4C
LOCAL_MODULE := libshim_tcs
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)
