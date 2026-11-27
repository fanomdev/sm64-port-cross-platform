LOCAL_PATH := $(call my-dir)

# Prebuilt SDL2 runtime shipped with the Android platform layer.
include $(CLEAR_VARS)
LOCAL_MODULE := SDL2
LOCAL_SRC_FILES := ../../skeleton/lib/$(TARGET_ARCH_ABI)/libSDL2.so
include $(PREBUILT_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := hidapi
LOCAL_SRC_FILES := ../../skeleton/lib/$(TARGET_ARCH_ABI)/libhidapi.so
include $(PREBUILT_SHARED_LIBRARY)

GAME_ROOT := $(LOCAL_PATH)/../../game
include $(GAME_ROOT)/Android.mk
