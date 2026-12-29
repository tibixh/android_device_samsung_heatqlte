# CABL
PRODUCT_PROPERTY_OVERRIDES += \
	ro.qualcomm.cabl=0

# Radio
PRODUCT_PROPERTY_OVERRIDES += \
	ro.telephony.default_network=9 \
	telephony.lteOnCdmaDevice=0 \
	telephony.lteOnGsmDevice=1

# RAM
PRODUCT_PROPERTY_OVERRIDES += \
	ro.config.low_ram=false \
	ro.config.zram=false

# Screen
PRODUCT_PROPERTY_OVERRIDES += \
	ro.sf.lcd_density=240

# Sensors. Selects sensors.heatqlte.so.
PRODUCT_PROPERTY_OVERRIDES += \
	ro.hardware.sensors=heatqlte
