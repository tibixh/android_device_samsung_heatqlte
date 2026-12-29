#
# Copyright (C) 2017-2018 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#
PRODUCT_RELEASE_NAME := Samsung Galaxy Ace 4 LTE

# Boot animation
TARGET_SCREEN_WIDTH := 480
TARGET_SCREEN_HEIGHT := 800

# Inherit some common Lineage stuff.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

$(call inherit-product, device/samsung/heatqlte/device.mk)

## Device identifier. This must come after all inclusions
PRODUCT_DEVICE := heatqlte
PRODUCT_NAME := lineage_heatqlte
PRODUCT_BRAND := samsung
PRODUCT_MODEL := SM-G357FZ
PRODUCT_MANUFACTURER := samsung
PRODUCT_CHARACTERISTICS := phone

PRODUCT_GMS_CLIENTID_BASE := android-samsung
