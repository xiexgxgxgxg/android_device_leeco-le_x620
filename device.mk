# call the proprietary setup
$(call inherit-product, vendor/leeco/le_x620/le_x620-vendor.mk)

# The gps config appropriate for this device
$(call inherit-product, device/common/gps/gps_as_supl.mk)

LOCAL_PATH := device/leeco/le_x620

DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

# Screen density
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xxhdpi
PRODUCT_CHARACTERISTICS := nosdcard

# Audio policy & codec
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/audio/audio_policy_configuration.xml:system/etc/audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/a2dp_in_audio_policy_configuration.xml:system/etc/a2dp_in_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/bluetooth_audio_policy_configuration.xml:system/etc/bluetooth_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/msd_audio_policy_configuration.xml:system/etc/msd_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/surround_sound_configuration_5_0.xml:system/etc/surround_sound_configuration_5_0.xml \
    $(LOCAL_PATH)/configs/audio/audio_policy.conf:system/etc/audio_policy.conf \
    $(LOCAL_PATH)/configs/audio/audio_device.xml:system/etc/audio_device.xml \
    $(LOCAL_PATH)/configs/media_codecs.xml:system/etc/media_codecs.xml \
    $(LOCAL_PATH)/configs/media_codecs_performance.xml:system/etc/media_codecs_performance.xml \
    $(LOCAL_PATH)/configs/media_profiles.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml \
    $(LOCAL_PATH)/seccomp/mediacodec-seccomp.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/mediacodec.policy \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:system/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:system/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:system/etc/media_codecs_google_video_le.xml \
    frameworks/av/services/audiopolicy/config/a2dp_audio_policy_configuration.xml:/system/etc/a2dp_audio_policy_configuration.xml \
    $(LOCAL_PATH)/configs/audio/audio_policy_volumes.xml:/system/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:/system/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:/system/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:/system/etc/usb_audio_policy_configuration.xml

# HIDL adapters for the legacy MediaTek display modules.
PRODUCT_PACKAGES += \
    android.hardware.graphics.mapper@2.0-impl \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.composer@2.1-service \
    vndservicemanager

# LCD backlight and notification LEDs
PRODUCT_PACKAGES += \
    android.hardware.light@2.0-impl \
    android.hardware.light@2.0-service

# Battery and charger reporting
PRODUCT_PACKAGES += \
    android.hardware.health@2.1-impl \
    android.hardware.health@2.1-service

# Trustonic Keymaster adapter
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-impl \
    android.hardware.keymaster@3.0-service

# Keep the X620 serial login shell disabled on engineering builds.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/init.x620.console.rc:$(TARGET_COPY_OUT_SYSTEM)/etc/init/init.x620.console.rc

# Trustonic Gatekeeper adapter
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper@1.0-service.x620 \
    libgatekeeper_x620_legacy

# Goodix fingerprint adapter
PRODUCT_PACKAGES += android.hardware.biometrics.fingerprint@2.1-service.x620

# Report the Micro-USB port roles from the legacy MediaTek controller.
PRODUCT_PACKAGES += android.hardware.usb@1.0-service.x620

# MTK Helpers
PRODUCT_PACKAGES += libx620_logprint libx620_display_compat

PRODUCT_PACKAGES += \
    libgralloc_extra \
    libgui_ext \
    libion \
    libui_ext \
    audio.primary.mt6797 \
    libmtk_symbols \
    libril_x620_shim

# The MT6797 vibrator uses the timed_output driver.
PRODUCT_PACKAGES += \
    vibrator.default \
    android.hardware.vibrator@1.0-impl \
    android.hardware.vibrator@1.0-service

# Publish the EUI sensor module through the Android 11 sensors HAL.
PRODUCT_PACKAGES += \
    android.hardware.sensors@1.0-impl \
    android.hardware.sensors@1.0-service \
    sensors.mt6797

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/x620-sensors.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-sensors.rc

# GPS
PRODUCT_PACKAGES += \
    android.hardware.gnss@1.0-impl \
    gps.mt6797 \
    libcurl \
    libmtk_xlog \
    libx620_mnl_compat \
    YGPS

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/init.x620.gnss.rc:$(TARGET_COPY_OUT_SYSTEM)/etc/init/init.x620.gnss.rc

# Extra packages
PRODUCT_PACKAGES += \
    android.hardware.audio.service \
    android.hardware.audio@6.0-impl \
    android.hardware.audio.effect@6.0-impl \
    audio.a2dp.default \
    audio_policy.default \
    audio.r_submix.default \
    audio.usb.default \
    libaudio-resampler \
    libemoji \
    com.android.future.usb.accessory \
    libnl_2 \
    libtinyalsa \
    libtinycompress \
    libtinymix \
    libtinyxml

PRODUCT_TAGS += dalvik.gc.type-precise

# Ramdisk
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/factory_init.project.rc:root/factory_init.project.rc \
    $(LOCAL_PATH)/rootdir/factory_init.rc:root/factory_init.rc \
    $(LOCAL_PATH)/rootdir/fstab.mt6797.first_stage:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt6797 \
    $(LOCAL_PATH)/rootdir/fstab.mt6797:root/fstab.mt6797 \
    $(LOCAL_PATH)/rootdir/init.modem.rc:root/init.modem.rc \
    $(LOCAL_PATH)/rootdir/init.mt6797.rc:root/init.mt6797.rc \
    $(LOCAL_PATH)/rootdir/init.mt6797.usb.rc:root/init.mt6797.usb.rc \
    $(LOCAL_PATH)/rootdir/init.recovery.mt6797.rc:root/init.recovery.mt6797.rc \
    $(LOCAL_PATH)/rootdir/init.trustonic.rc:root/init.trustonic.rc \
    $(LOCAL_PATH)/rootdir/meta_init.modem.rc:root/meta_init.modem.rc \
    $(LOCAL_PATH)/rootdir/meta_init.project.rc:root/meta_init.project.rc \
    $(LOCAL_PATH)/rootdir/meta_init.rc:root/meta_init.rc \
    $(LOCAL_PATH)/rootdir/ueventd.mt6797.rc:root/ueventd.mt6797.rc \
    $(LOCAL_PATH)/rootdir/init.project.rc:root/init.project.rc

# The EUI modem needs the IMS network client and radio event reader on all builds.
PRODUCT_PACKAGES += libx620_volte_compat
PRODUCT_PACKAGES += x620-ims-test
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/x620-rild.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-rild.rc \
    $(LOCAL_PATH)/rootdir/x620-volte.rc:system/etc/init/x620-volte.rc \
    hardware/leeco/ril/x620_volte/diagnostics/x620-ims-test.rc:system/etc/init/x620-ims-test.rc

PRODUCT_PROPERTY_OVERRIDES += \
    ro.kernel.android.checkjni=0 \
    ro.telephony.ril_class=MediaTekRIL \
    ro.telephony.ril.config=fakeiccid \
    ro.com.android.mobiledata=false
	
SIM_COUNT := 2
PRODUCT_PROPERTY_OVERRIDES += ro.telephony.sim.count=$(SIM_COUNT)

# Wi-Fi and Bluetooth
PRODUCT_PACKAGES += \
    android.hardware.bluetooth@1.0-service.le_x620 \
    android.hardware.wifi@1.0-service \
    LeX620WifiOverlay \
    LeX620TetheringOverlay \
    lib_driver_cmd_mt66xx \
    hostapd \
    libwpa_client \
    wpa_supplicant

PRODUCT_COPY_FILES += \
    vendor/leeco/le_x620/system/etc/firmware/WIFI_RAM_CODE_6797:$(TARGET_COPY_OUT_VENDOR)/firmware/WIFI_RAM_CODE_6797

# Match the service identity and capabilities used on the test handset.
PRODUCT_COPY_FILES += $(LOCAL_PATH)/rootdir/x620-wifi.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-wifi.rc

# build.prop
PRODUCT_PROPERTY_OVERRIDES += \
    media.stagefright.legacyencoder=true \
    media.stagefright.less-secure=true

# extra log controls prop
PRODUCT_PROPERTY_OVERRIDES += \
    persist.ril.log=0 \
    ro.disable.xlog=0

# This FunctionFS driver rejects asynchronous USB reads from adbd.
PRODUCT_SYSTEM_DEFAULT_PROPERTIES += \
    ro.adb.nonblocking_ffs=false \
    sys.usb.ffs.aio_compat=true

# Keep a bounded boot log on data for recovery when USB ADB is unavailable.
ifeq ($(TARGET_BUILD_VARIANT),eng)
PRODUCT_SYSTEM_DEFAULT_PROPERTIES += \
    persist.logd.logpersistd=logcatd \
    logd.logpersistd.rotate_kbytes=1024 \
    logd.logpersistd.size=3
endif

# Recovery allowed devices
TARGET_OTA_ASSERT_DEVICE := le_x6,le_x620,Le_X620,x620

# BLOCK_BASED_OTA
BLOCK_BASED_OTA := false

# Permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.audio.low_latency.xml:system/etc/permissions/android.hardware.audio.low_latency.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:system/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:system/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.faketouch.xml:system/etc/permissions/android.hardware.faketouch.xml \
    frameworks/native/data/etc/android.hardware.fingerprint.xml:system/etc/permissions/android.hardware.fingerprint.xml \
    frameworks/native/data/etc/android.hardware.location.gps.xml:system/etc/permissions/android.hardware.location.gps.xml \
    frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:system/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/native/data/etc/android.hardware.sensor.compass.xml:system/etc/permissions/android.hardware.sensor.compass.xml \
    frameworks/native/data/etc/android.hardware.sensor.gyroscope.xml:system/etc/permissions/android.hardware.sensor.gyroscope.xml \
    frameworks/native/data/etc/android.hardware.sensor.light.xml:system/etc/permissions/android.hardware.sensor.light.xml \
    frameworks/native/data/etc/android.hardware.sensor.proximity.xml:system/etc/permissions/android.hardware.sensor.proximity.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepcounter.xml:system/etc/permissions/android.hardware.sensor.stepcounter.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepdetector.xml:system/etc/permissions/android.hardware.sensor.stepdetector.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.telephony.cdma.xml:system/etc/permissions/android.hardware.telephony.cdma.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.distinct.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.distinct.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.xml:system/etc/permissions/android.hardware.touchscreen.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:system/etc/permissions/android.hardware.usb.host.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:system/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/handheld_core_hardware.xml:system/etc/permissions/handheld_core_hardware.xml

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/permissions/android.hardware.camera.xml:system/etc/permissions/android.hardware.camera.xml \
    $(LOCAL_PATH)/configs/permissions/android.hardware.consumerir.xml:system/etc/permissions/android.hardware.consumerir.xml

PRODUCT_COPY_FILES += $(LOCAL_PATH)/rootdir/x620-drm.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-drm.rc

# Legacy 32-bit Widevine plug-in and platform ClearKey service
PRODUCT_PACKAGES += \
    android.hardware.drm@1.0-impl.x620 \
    android.hardware.drm@1.0-service \
    android.hardware.drm@1.3-service.clearkey

# RGB battery and notification indicator
PRODUCT_PACKAGES += LeX620LedOverlay

# Consumer infrared
PRODUCT_PACKAGES += consumerir.x620
PRODUCT_PACKAGES += \
    android.hardware.ir@1.0-impl \
    android.hardware.ir@1.0-service

# Doze
PRODUCT_PACKAGES += \
    LeDoze \
    LeX620BrightnessOverlay

# Use the X620 Messaging build with a channel for failed messages.
PRODUCT_PACKAGES += LeX620Messaging

# Camera
PRODUCT_COPY_FILES += $(LOCAL_PATH)/rootdir/x620-audio.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-audio.rc
PRODUCT_COPY_FILES += $(LOCAL_PATH)/rootdir/x620-camera.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/x620-camera.rc
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-service \
    android.hardware.camera.provider@2.4-impl \
    android.hardware.camera.provider@2.4-legacy
PRODUCT_PACKAGES += \
    Snap

PRODUCT_PACKAGES += \
        fs_config_files


# Power
PRODUCT_PACKAGES += \
    power.default \
    power.mt6797


# Filesystem management tools
PRODUCT_PACKAGES += \
	e2fsck \
	fibmap.f2fs \
	fsck.f2fs \
	mkfs.f2fs \
	make_ext4fs \
	resize2fs \
	setup_fs \
	ext4_resize \
	libext2_blkid \
	libext2_uuid_static \
	superumount

# exFAT
PRODUCT_PACKAGES += \
	mount.exfat \
	fsck.exfat \
	mkfs.exfat

# NTFS
PRODUCT_PACKAGES += \
	fsck.ntfs \
	mkfs.ntfs \
	mount.ntfs


# Thermal
PRODUCT_PACKAGES += android.hardware.thermal@2.0-service.x620
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/thermal/.ht120.mtc:system/etc/.tp/.ht120.mtc \
    $(LOCAL_PATH)/configs/thermal/thermal.conf:system/etc/.tp/thermal.conf \
    $(LOCAL_PATH)/configs/thermal/thermal.off.conf:system/etc/.tp/thermal.off.conf \
    $(LOCAL_PATH)/configs/thermal/.thermal_policy_00:system/etc/.tp/.thermal_policy_00 \
    $(LOCAL_PATH)/configs/thermal/.thermal_policy_01:system/etc/.tp/.thermal_policy_01 \
    $(LOCAL_PATH)/configs/thermal/.thermal_policy_02:system/etc/.tp/.thermal_policy_02 \
    $(LOCAL_PATH)/configs/thermal/.thermal_policy_03:system/etc/.tp/.thermal_policy_03 \

# Dalvik/HWUI
$(call inherit-product, frameworks/native/build/phone-xhdpi-2048-dalvik-heap.mk)

# Call hwui memory config
$(call inherit-product-if-exists, frameworks/native/build/phone-xxhdpi-3072-hwui-memory.mk)

# Allow the setup wizard and LineageParts to switch the capacitive keys.
PRODUCT_PACKAGES += vendor.lineage.touch@1.0-service.x620

# The MT6797 port disables JIT. Compile the settings UI ahead of time.
PRODUCT_DEXPREOPT_SPEED_APPS += Settings
