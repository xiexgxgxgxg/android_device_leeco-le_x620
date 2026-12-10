/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "x620-gatekeeper"

#include <algorithm>
#include <cerrno>
#include <unistd.h>

#include <android/hardware/gatekeeper/1.0/IGatekeeper.h>
#include <android/hardware/gatekeeper/1.0/types.h>
#include <dlfcn.h>
#include <hardware/gatekeeper.h>
#include <hardware/hw_auth_token.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>

using namespace android::hardware::gatekeeper::V1_0;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;

namespace {

class Gatekeeper : public IGatekeeper {
public:
    bool open() {
        // The stock module opens its throttling records relative to the working directory.
        if (chdir("/data/vendor/x620-gatekeeper") != 0) {
            ALOGE("Cannot enter Trustonic Gatekeeper data directory: %d", errno);
            return false;
        }

        mLibrary = dlopen("/system/lib64/hw/libMcGatekeeper.so", RTLD_NOW | RTLD_LOCAL);
        if (!mLibrary) {
            ALOGE("Cannot load Trustonic Gatekeeper: %s", dlerror());
            return false;
        }

        const auto* module = static_cast<const hw_module_t*>(
                dlsym(mLibrary, HAL_MODULE_INFO_SYM_AS_STR));
        if (!module || module->tag != HARDWARE_MODULE_TAG || !module->methods ||
            !module->methods->open) {
            ALOGE("Invalid Trustonic Gatekeeper module");
            return false;
        }

        const int result = gatekeeper_open(module, &mDevice);
        if (result != 0 || !mDevice) {
            ALOGE("Cannot open Trustonic Gatekeeper: %d", result);
            return false;
        }
        return true;
    }

    ~Gatekeeper() override {
        if (mDevice) gatekeeper_close(mDevice);
        if (mLibrary) dlclose(mLibrary);
    }

    Return<void> enroll(uint32_t uid, const hidl_vec<uint8_t>& currentHandle,
                        const hidl_vec<uint8_t>& currentPassword,
                        const hidl_vec<uint8_t>& desiredPassword, enroll_cb cb) override {
        uint8_t* handle = nullptr;
        uint32_t size = 0;
        const int result = mDevice->enroll(mDevice, uid, currentHandle.data(), currentHandle.size(),
                currentPassword.data(), currentPassword.size(), desiredPassword.data(),
                desiredPassword.size(), &handle, &size);
        auto response = status(result);
        if (result == 0 && handle && size) {
            response.data.setToExternal(handle, size, true);
        } else if (result == 0) {
            response.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
            delete[] handle;
        }
        cb(response);
        return Void();
    }

    Return<void> verify(uint32_t uid, uint64_t challenge, const hidl_vec<uint8_t>& handle,
                        const hidl_vec<uint8_t>& password, verify_cb cb) override {
        uint8_t* token = nullptr;
        uint32_t size = 0;
        bool reenroll = false;
        const int result = mDevice->verify(mDevice, uid, challenge, handle.data(), handle.size(),
                password.data(), password.size(), &token, &size, &reenroll);
        auto response = status(result);
        const auto* authToken = reinterpret_cast<const hw_auth_token_t*>(token);
        const bool signedToken = token && size == sizeof(hw_auth_token_t) &&
                std::any_of(std::begin(authToken->hmac), std::end(authToken->hmac),
                            [](uint8_t byte) { return byte != 0; });
        if (result == 0 && signedToken && authToken->challenge == challenge) {
            response.data.setToExternal(token, size, true);
            if (reenroll) response.code = GatekeeperStatusCode::STATUS_REENROLL;
        } else if (result == 0) {
            response.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
            delete[] token;
        }
        cb(response);
        return Void();
    }

    Return<void> deleteUser(uint32_t uid, deleteUser_cb cb) override {
        cb(mDevice->delete_user ? status(mDevice->delete_user(mDevice, uid)) : notImplemented());
        return Void();
    }

    Return<void> deleteAllUsers(deleteAllUsers_cb cb) override {
        cb(mDevice->delete_all_users ? status(mDevice->delete_all_users(mDevice)) : notImplemented());
        return Void();
    }

private:
    static GatekeeperResponse status(int result) {
        GatekeeperResponse response{};
        if (result < 0) {
            response.code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
        } else if (result > 0) {
            response.code = GatekeeperStatusCode::ERROR_RETRY_TIMEOUT;
            response.timeout = result;
        } else {
            response.code = GatekeeperStatusCode::STATUS_OK;
        }
        return response;
    }

    static GatekeeperResponse notImplemented() {
        GatekeeperResponse response{};
        response.code = GatekeeperStatusCode::ERROR_NOT_IMPLEMENTED;
        return response;
    }

    void* mLibrary = nullptr;
    gatekeeper_device_t* mDevice = nullptr;
};

} // namespace

int main() {
    android::hardware::configureRpcThreadpool(1, true);
    android::sp<Gatekeeper> service = new Gatekeeper();
    if (!service->open() || service->registerAsService() != android::OK) {
        return 1;
    }
    android::hardware::joinRpcThreadpool();
    return 1;
}
