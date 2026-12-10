/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define LOG_TAG "android.hardware.biometrics.fingerprint@2.1-service"
#define LOG_VERBOSE "android.hardware.biometrics.fingerprint@2.1-service"

#include <hardware/hw_auth_token.h>

#include <hardware/fingerprint.h>
#include "BiometricsFingerprint.h"

#include <array>
#include <dlfcn.h>
#include <unistd.h>

namespace android {
namespace hardware {
namespace biometrics {
namespace fingerprint {
namespace V2_1 {
namespace implementation {

// The X620 has one fixed fingerprint sensor.
constexpr uint64_t kDeviceId = 1;
constexpr size_t kMaxTemplates = 10;

BiometricsFingerprint* BiometricsFingerprint::sInstance = nullptr;

BiometricsFingerprint::BiometricsFingerprint() = default;

BiometricsFingerprint::~BiometricsFingerprint() {
    if (mReady) {
        mApi.exit(&mDevice);
    }
    if (mLibrary) {
        dlclose(mLibrary);
    }
    sInstance = nullptr;
}

template <typename T>
bool loadSymbol(void* library, const char* name, T* symbol) {
    *symbol = reinterpret_cast<T>(dlsym(library, name));
    if (!*symbol) {
        ALOGE("Missing Goodix symbol %s: %s", name, dlerror());
        return false;
    }
    return true;
}

bool BiometricsFingerprint::loadGoodixApi() {
    mLibrary = dlopen("libgf_hal.so", RTLD_NOW | RTLD_LOCAL);
    if (!mLibrary) {
        ALOGE("Cannot load Goodix HAL: %s", dlerror());
        return false;
    }

    return loadSymbol(mLibrary, "gf_hal_init", &mApi.init) &&
           loadSymbol(mLibrary, "gf_hal_exit", &mApi.exit) &&
           loadSymbol(mLibrary, "gf_hal_pre_enroll", &mApi.preEnroll) &&
           loadSymbol(mLibrary, "gf_hal_enroll", &mApi.enroll) &&
           loadSymbol(mLibrary, "gf_hal_post_enroll", &mApi.postEnroll) &&
           loadSymbol(mLibrary, "gf_hal_get_auth_id", &mApi.getAuthId) &&
           loadSymbol(mLibrary, "gf_hal_cancel", &mApi.cancel) &&
           loadSymbol(mLibrary, "gf_hal_enumerate", &mApi.enumerate) &&
           loadSymbol(mLibrary, "gf_hal_remove", &mApi.remove) &&
           loadSymbol(mLibrary, "gf_hal_set_active_group", &mApi.setActiveGroup) &&
           loadSymbol(mLibrary, "gf_hal_authenticate", &mApi.authenticate);
}

bool BiometricsFingerprint::open() {
    if (!loadGoodixApi()) {
        return false;
    }
    sInstance = this;
    const int result = mApi.init(&mDevice);
    if (result != 0) {
        ALOGE("Goodix sensor initialization failed: %d", result);
        return false;
    }
    mReady = true;
    return true;
}

Return<RequestStatus> BiometricsFingerprint::ErrorFilter(int32_t error) {
    switch(error) {
        case 0: return RequestStatus::SYS_OK;
        case -2: return RequestStatus::SYS_ENOENT;
        case -4: return RequestStatus::SYS_EINTR;
        case -5: return RequestStatus::SYS_EIO;
        case -11: return RequestStatus::SYS_EAGAIN;
        case -12: return RequestStatus::SYS_ENOMEM;
        case -13: return RequestStatus::SYS_EACCES;
        case -14: return RequestStatus::SYS_EFAULT;
        case -16: return RequestStatus::SYS_EBUSY;
        case -22: return RequestStatus::SYS_EINVAL;
        case -28: return RequestStatus::SYS_ENOSPC;
        case -110: return RequestStatus::SYS_ETIMEDOUT;
        default:
            ALOGE("An unknown error returned from fingerprint vendor library: %d", error);
            return RequestStatus::SYS_EIO;
    }
}

// Translate from errors returned by traditional HAL (see fingerprint.h) to
// HIDL-compliant FingerprintError.
FingerprintError BiometricsFingerprint::VendorErrorFilter(int32_t error,
            int32_t* vendorCode) {
    *vendorCode = 0;
    switch(error) {
        case FINGERPRINT_ERROR_HW_UNAVAILABLE:
            return FingerprintError::ERROR_HW_UNAVAILABLE;
        case FINGERPRINT_ERROR_UNABLE_TO_PROCESS:
            return FingerprintError::ERROR_UNABLE_TO_PROCESS;
        case FINGERPRINT_ERROR_TIMEOUT:
            return FingerprintError::ERROR_TIMEOUT;
        case FINGERPRINT_ERROR_NO_SPACE:
            return FingerprintError::ERROR_NO_SPACE;
        case FINGERPRINT_ERROR_CANCELED:
            return FingerprintError::ERROR_CANCELED;
        case FINGERPRINT_ERROR_UNABLE_TO_REMOVE:
            return FingerprintError::ERROR_UNABLE_TO_REMOVE;
        case FINGERPRINT_ERROR_LOCKOUT:
            return FingerprintError::ERROR_LOCKOUT;
        default:
            if (error >= FINGERPRINT_ERROR_VENDOR_BASE) {
                // vendor specific code.
                *vendorCode = error - FINGERPRINT_ERROR_VENDOR_BASE;
                return FingerprintError::ERROR_VENDOR;
            }
    }
    ALOGE("Unknown error from fingerprint vendor library: %d", error);
    return FingerprintError::ERROR_UNABLE_TO_PROCESS;
}

// Translate acquired messages returned by traditional HAL (see fingerprint.h)
// to HIDL-compliant FingerprintAcquiredInfo.
FingerprintAcquiredInfo BiometricsFingerprint::VendorAcquiredFilter(
        int32_t info, int32_t* vendorCode) {
    *vendorCode = 0;
    switch(info) {
        case FINGERPRINT_ACQUIRED_GOOD:
            return FingerprintAcquiredInfo::ACQUIRED_GOOD;
        case FINGERPRINT_ACQUIRED_PARTIAL:
            return FingerprintAcquiredInfo::ACQUIRED_PARTIAL;
        case FINGERPRINT_ACQUIRED_INSUFFICIENT:
            return FingerprintAcquiredInfo::ACQUIRED_INSUFFICIENT;
        case FINGERPRINT_ACQUIRED_IMAGER_DIRTY:
            return FingerprintAcquiredInfo::ACQUIRED_IMAGER_DIRTY;
        case FINGERPRINT_ACQUIRED_TOO_SLOW:
            return FingerprintAcquiredInfo::ACQUIRED_TOO_SLOW;
        case FINGERPRINT_ACQUIRED_TOO_FAST:
            return FingerprintAcquiredInfo::ACQUIRED_TOO_FAST;
        default:
            if (info >= FINGERPRINT_ACQUIRED_VENDOR_BASE) {
                // vendor specific code.
                *vendorCode = info - FINGERPRINT_ACQUIRED_VENDOR_BASE;
                return FingerprintAcquiredInfo::ACQUIRED_VENDOR;
            }
    }
    ALOGE("Unknown acquiredmsg from fingerprint vendor library: %d", info);
    return FingerprintAcquiredInfo::ACQUIRED_INSUFFICIENT;
}

Return<uint64_t> BiometricsFingerprint::setNotify(
        const sp<IBiometricsFingerprintClientCallback>& clientCallback) {
    std::lock_guard<std::mutex> lock(mClientCallbackMutex);
    mClientCallback = clientCallback;
    return kDeviceId;
}

Return<uint64_t> BiometricsFingerprint::preEnroll() {
    return mApi.preEnroll(&mDevice);
}

Return<RequestStatus> BiometricsFingerprint::enroll(const hidl_array<uint8_t, 69>& hat,
        uint32_t gid, uint32_t timeoutSec) {
    const auto* authToken = reinterpret_cast<const hw_auth_token_t*>(hat.data());
    return ErrorFilter(mApi.enroll(&mDevice, authToken, gid, timeoutSec));
}

Return<RequestStatus> BiometricsFingerprint::postEnroll() {
    return ErrorFilter(mApi.postEnroll(&mDevice));
}

Return<uint64_t> BiometricsFingerprint::getAuthenticatorId() {
    return mApi.getAuthId(&mDevice);
}

Return<RequestStatus> BiometricsFingerprint::cancel() {
    {
        std::lock_guard<std::mutex> lock(mClientCallbackMutex);
        mCancelReported = false;
    }

    const int result = mApi.cancel(&mDevice);
    if (result == 0) {
        // Goodix can complete the cancel synchronously without a legacy error callback.
        const fingerprint_msg_t canceled = {
            .type = FINGERPRINT_ERROR,
            .data = {.error = FINGERPRINT_ERROR_CANCELED},
        };
        notify(&canceled);
    }
    return ErrorFilter(result);
}

Return<RequestStatus> BiometricsFingerprint::enumerate() {
    std::array<fingerprint_finger_id_t, kMaxTemplates> fingers{};
    uint32_t count = fingers.size();
    const int result = mApi.enumerate(&mDevice, fingers.data(), &count);
    if (result != 0) {
        return ErrorFilter(result);
    }
    if (count > fingers.size()) {
        return RequestStatus::SYS_EIO;
    }

    std::lock_guard<std::mutex> lock(mClientCallbackMutex);
    if (mClientCallback == nullptr) {
        return RequestStatus::SYS_EINVAL;
    }
    if (count == 0) {
        if (!mClientCallback->onEnumerate(kDeviceId, 0, mGroupId, 0).isOk()) {
            ALOGE("Failed to report empty Goodix template list");
        }
    }
    for (uint32_t i = 0; i < count; ++i) {
        if (!mClientCallback->onEnumerate(kDeviceId, fingers[i].fid, fingers[i].gid,
                                         count - i - 1).isOk()) {
            ALOGE("Failed to report Goodix template");
        }
    }
    return RequestStatus::SYS_OK;
}

Return<RequestStatus> BiometricsFingerprint::remove(uint32_t gid, uint32_t fid) {
    // Goodix emits each removal synchronously, with no remaining count.
    const int result = mApi.remove(&mDevice, gid, fid);
    std::lock_guard<std::mutex> lock(mClientCallbackMutex);
    if (result == 0 && mClientCallback != nullptr) {
        if (mRemoved.empty() && fid == 0 &&
            !mClientCallback->onRemoved(kDeviceId, 0, gid, 0).isOk()) {
            ALOGE("Failed to report empty Goodix removal");
        }
        for (size_t i = 0; i < mRemoved.size(); ++i) {
            if (!mClientCallback->onRemoved(kDeviceId, mRemoved[i].fid, mRemoved[i].gid,
                                           mRemoved.size() - i - 1).isOk()) {
                ALOGE("Failed to report Goodix removal");
            }
        }
    }
    const bool singleTemplateMissing = fid != 0 && mRemoved.empty();
    mRemoved.clear();
    return ErrorFilter(result == 0 && singleTemplateMissing ? -ENOENT : result);
}

Return<RequestStatus> BiometricsFingerprint::setActiveGroup(uint32_t gid,
        const hidl_string& storePath) {
    if (storePath.size() == 0 || storePath.size() >= PATH_MAX || access(storePath.c_str(), W_OK)) {
        return RequestStatus::SYS_EINVAL;
    }

    // Goodix selects template storage in Trustonic by group ID.
    const int result = mApi.setActiveGroup(&mDevice, gid);
    if (result == 0) {
        mGroupId = gid;
    }
    return ErrorFilter(result);
}

Return<RequestStatus> BiometricsFingerprint::authenticate(uint64_t operationId, uint32_t gid) {
    return ErrorFilter(mApi.authenticate(&mDevice, operationId, gid));
}

void BiometricsFingerprint::notify(const fingerprint_msg_t* msg) {
    BiometricsFingerprint* thisPtr = sInstance;
    std::lock_guard<std::mutex> lock(thisPtr->mClientCallbackMutex);
    if (msg->type == FINGERPRINT_TEMPLATE_REMOVED) {
        thisPtr->mRemoved.push_back(msg->data.removed.finger);
        return;
    }
    if (thisPtr->mClientCallback == nullptr) {
        return;
    }
    switch (msg->type) {
        case FINGERPRINT_ERROR: {
                if (msg->data.error == FINGERPRINT_ERROR_CANCELED) {
                    if (thisPtr->mCancelReported) {
                        return;
                    }
                    thisPtr->mCancelReported = true;
                }
                int32_t vendorCode = 0;
                FingerprintError result = VendorErrorFilter(msg->data.error, &vendorCode);
                ALOGD("onError(%d)", result);
                if (!thisPtr->mClientCallback->onError(kDeviceId, result, vendorCode).isOk()) {
                    ALOGE("failed to invoke fingerprint onError callback");
                }
            }
            break;
        case FINGERPRINT_ACQUIRED: {
                int32_t vendorCode = 0;
                FingerprintAcquiredInfo result =
                    VendorAcquiredFilter(msg->data.acquired.acquired_info, &vendorCode);
                ALOGD("onAcquired(%d)", result);
                if (!thisPtr->mClientCallback->onAcquired(kDeviceId, result, vendorCode).isOk()) {
                    ALOGE("failed to invoke fingerprint onAcquired callback");
                }
            }
            break;
        case FINGERPRINT_TEMPLATE_ENROLLING:
            ALOGD("onEnrollResult(fid=%d, gid=%d, rem=%d)",
                msg->data.enroll.finger.fid,
                msg->data.enroll.finger.gid,
                msg->data.enroll.samples_remaining);
            if (!thisPtr->mClientCallback->onEnrollResult(kDeviceId,
                    msg->data.enroll.finger.fid,
                    msg->data.enroll.finger.gid,
                    msg->data.enroll.samples_remaining).isOk()) {
                ALOGE("failed to invoke fingerprint onEnrollResult callback");
            }
            break;
        case FINGERPRINT_AUTHENTICATED:
            if (msg->data.authenticated.finger.fid != 0) {
                ALOGD("onAuthenticated(fid=%d, gid=%d)",
                    msg->data.authenticated.finger.fid,
                    msg->data.authenticated.finger.gid);
                const uint8_t* hat =
                    reinterpret_cast<const uint8_t *>(&msg->data.authenticated.hat);
                const hidl_vec<uint8_t> token(
                    std::vector<uint8_t>(hat, hat + sizeof(msg->data.authenticated.hat)));
                if (!thisPtr->mClientCallback->onAuthenticated(kDeviceId,
                        msg->data.authenticated.finger.fid,
                        msg->data.authenticated.finger.gid,
                        token).isOk()) {
                    ALOGE("failed to invoke fingerprint onAuthenticated callback");
                }
            } else {
                // Not a recognized fingerprint
                if (!thisPtr->mClientCallback->onAuthenticated(kDeviceId,
                        msg->data.authenticated.finger.fid,
                        msg->data.authenticated.finger.gid,
                        hidl_vec<uint8_t>()).isOk()) {
                    ALOGE("failed to invoke fingerprint onAuthenticated callback");
                }
            }
            break;
        default:
            break;
    }
}

} // namespace implementation
}  // namespace V2_1
}  // namespace fingerprint
}  // namespace biometrics
}  // namespace hardware
}  // namespace android
