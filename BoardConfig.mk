#
# SPDX-License-Identifier: Apache-2.0
#
# The msm8916-common mixer is for the Grand Prime family. device.mk installs ours.
USE_CUSTOM_MIXER_PATHS := true

# Inherit from common
include device/samsung/gprimelte-common/BoardConfigCommon.mk

LOCAL_PATH := device/samsung/heatqlte

# Assert
TARGET_OTA_ASSERT_DEVICE := heatqlte,heatqltexx,g357fz,sm-g357fz

# Bluetooth
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := $(LOCAL_PATH)/bluetooth

# Boot image. lineage-16.0 does not pass the ramdisk offset to mkbootimg by
# itself. cm-14.1 used the default tags offset on this bootloader.
BOARD_MKBOOTIMG_ARGS := --ramdisk_offset $(BOARD_RAMDISK_OFFSET)

# Camera. Built from this tree.
TARGET_PROVIDES_CAMERA_HAL := false

# Display, 480x800
PRODUCT_AAPT_CONFIG := normal hdpi
PRODUCT_AAPT_PREF_CONFIG := hdpi

# Init. Single model, so keep the build.prop identity instead of the
# SM-G530 bootloader table.
TARGET_LIBINIT_MSM8916_DEFINES_FILE :=

# Kernel
TARGET_KERNEL_VARIANT_CONFIG := msm8916_sec_heatqlte_defconfig

# Kernel - Toolchain
# msm8916-common tests $(BUILD_TOP), which is only set after BoardConfig is
# read, and then silently falls back to GCC 4.9.
KERNEL_TOOLCHAIN := $(shell pwd)/prebuilts/gcc/linux-x86/arm/arm-eabi-7.2/bin
KERNEL_TOOLCHAIN_PREFIX := arm-eabi-

# Lights. Built from this tree.
TARGET_PROVIDES_LIBLIGHT := true

# Partition sizes
BOARD_CACHEIMAGE_PARTITION_SIZE    := 524288000
BOARD_SYSTEMIMAGE_PARTITION_SIZE   := 1572864000
BOARD_USERDATAIMAGE_PARTITION_SIZE := 5509201920

# Radio. The SM-G357FZ has no CDMA modem.
PRODUCT_COPY_FILES := $(filter-out %/android.hardware.telephony.cdma.xml,$(PRODUCT_COPY_FILES))
