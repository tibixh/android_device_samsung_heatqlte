#
# SPDX-License-Identifier: Apache-2.0
#
LOCAL_PATH := device/samsung/heatqlte

# Overlays, ours first
DEVICE_PACKAGE_OVERLAYS += \
	$(LOCAL_PATH)/overlay \
	device/samsung/gprimelte-common/overlay

# System properties
include $(LOCAL_PATH)/system_prop.mk

# Audio
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/configs/audio/mixer_paths.xml:$(TARGET_COPY_OUT_VENDOR)/etc/mixer_paths.xml

# Init
PRODUCT_PACKAGES += \
	init.target.rc

# Media
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/configs/media/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml

# NFC configs
PRODUCT_COPY_FILES += \
	$(LOCAL_PATH)/configs/nfc/nfcee_access.xml:system/etc/nfcee_access.xml \
	$(LOCAL_PATH)/configs/nfc/libnfc-sec-hal.conf:system/etc/libnfc-sec-hal.conf \
	$(LOCAL_PATH)/configs/nfc/libnfc-sec.conf:system/etc/libnfc-brcm.conf

# Sensors
PRODUCT_PACKAGES += \
	sensors.heatqlte

# From gprimelte-common. radio.mk, sensors.mk and system_prop.mk describe
# hardware that heatqlte lacks, so device-common.mk is not inherited.
LOCAL_PATH := device/samsung/gprimelte-common
include $(LOCAL_PATH)/product/audio.mk
include $(LOCAL_PATH)/product/camera.mk
include $(LOCAL_PATH)/product/qcom-media.mk
include $(LOCAL_PATH)/product/ril.mk

LOCAL_PATH := device/samsung/heatqlte

# Inherit from vendor
$(call inherit-product, vendor/samsung/heatqlte/heatqlte-vendor.mk)

# Inherit from common
$(call inherit-product, device/samsung/msm8916-common/msm8916.mk)

# Dalvik heap values from aosp
$(call inherit-product, frameworks/native/build/phone-xhdpi-1024-dalvik-heap.mk)
