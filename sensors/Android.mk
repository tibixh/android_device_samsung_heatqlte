LOCAL_PATH := $(call my-dir)

# Selected through ro.hardware.sensors. The msm8916-common wrapper needs a
# version 1.x HAL, the heatqlte one is version 0.
include $(CLEAR_VARS)

LOCAL_SRC_FILES := sensors.c
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_SHARED_LIBRARIES := liblog libhardware
LOCAL_MODULE := sensors.heatqlte
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)
