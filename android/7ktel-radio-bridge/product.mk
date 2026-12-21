# Include this makefile from the SM-A205W Android 11 product configuration.
7KTEL_RADIO_BRIDGE_PATH := $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))

PRODUCT_PACKAGES += 7KtelRadioBridge

# Pre-grant READ_PHONE_STATE so the boot-started bridge can observe SIM state
# without an interactive permission prompt.
PRODUCT_COPY_FILES += \
    $(7KTEL_RADIO_BRIDGE_PATH)/default-permissions-7ktel.xml:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/default-permissions/7ktel-radio-bridge.xml
