LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := android.hardware.bluetooth@1.0-service.le_x620
LOCAL_VENDOR_MODULE := true
LOCAL_MULTILIB := 32
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_SRC_FILES := service.cpp
LOCAL_SHARED_LIBRARIES := libhidlbase android.hardware.bluetooth@1.0
LOCAL_REQUIRED_MODULES := android.hardware.bluetooth@1.0-impl_32
LOCAL_INIT_RC := android.hardware.bluetooth@1.0-service.le_x620.rc
include $(BUILD_EXECUTABLE)
