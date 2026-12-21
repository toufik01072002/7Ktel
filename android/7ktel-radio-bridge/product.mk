# Include this makefile from the SM-A205W Android 11 product configuration.
PRODUCT_PACKAGES += 7KtelRadioBridge
 
# Pre-grant READ_PHONE_STATE so the boot-started bridge can observe SIM state
# without an interactive permission prompt.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/default-permissions-7ktel.xml:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/default-permissions/7ktel-radio-bridge.xml
