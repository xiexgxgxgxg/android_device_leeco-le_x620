# SPDX-License-Identifier: Apache-2.0
# Reuse the LineageOS app and its resources without editing the shared checkout.
x620_messaging_dir := $(call my-dir)
LOCAL_PATH := packages/apps/Messaging
include $(CLEAR_VARS)
LOCAL_PACKAGE_NAME := LeX620Messaging
LOCAL_OVERRIDES_PACKAGES := messaging
LOCAL_PRODUCT_MODULE := true
LOCAL_SDK_VERSION := current

x620_state_src := src/com/android/messaging/datamodel/MessageNotificationState.java
x620_state_out := $(call intermediates-dir-for,APPS,$(LOCAL_PACKAGE_NAME),,COMMON)/generated/MessageNotificationState.java
$(x620_state_out): $(LOCAL_PATH)/$(x620_state_src) $(x620_messaging_dir)/channel.py
	@mkdir -p $(dir $@)
	$(hide) python3 $(word 2,$^) $< $@

LOCAL_SRC_FILES := $(filter-out $(x620_state_src),$(call all-java-files-under,src))
LOCAL_GENERATED_SOURCES := $(x620_state_out)
LOCAL_RESOURCE_DIR := $(LOCAL_PATH)/res
LOCAL_USE_AAPT2 := true
LOCAL_STATIC_ANDROID_LIBRARIES := \
    androidx.core_core androidx.media_media androidx.legacy_legacy-support-core-utils \
    androidx.legacy_legacy-support-core-ui androidx.legacy_legacy-support-v13 \
    androidx.fragment_fragment androidx.appcompat_appcompat androidx.palette_palette \
    androidx.recyclerview_recyclerview colorpicker libchips libphotoviewer
LOCAL_STATIC_JAVA_LIBRARIES := androidx.annotation_annotation android-common \
    android-common-framesequence com.android.vcard guava libphonenumber
include $(LOCAL_PATH)/version.mk
LOCAL_AAPT_FLAGS += --version-name "$(version_name_package)" --version-code $(version_code_package)
LOCAL_REQUIRED_MODULES := libframesequence libgiftranscode com.android.messaging_whitelist.xml
LOCAL_PROGUARD_ENABLED := obfuscation optimization
LOCAL_PROGUARD_FLAG_FILES := proguard.flags $(if $(filter eng,$(TARGET_BUILD_VARIANT)),proguard-test.flags,proguard-release.flags)
include $(BUILD_PACKAGE)
