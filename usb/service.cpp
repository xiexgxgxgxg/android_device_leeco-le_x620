#define LOG_TAG "UsbPortX620"

#include <android-base/file.h>
#include <android-base/strings.h>
#include <android-base/unique_fd.h>
#include <android/hardware/usb/1.0/IUsb.h>
#include <android/hardware/usb/1.0/IUsbCallback.h>
#include <cutils/uevent.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>

#include <cerrno>
#include <cstring>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace {
using android::sp;
using android::base::ReadFileToString;
using android::base::Trim;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using android::hardware::Return;
using namespace android::hardware::usb::V1_0;

std::string readState(const char* path) {
    std::string value;
    ReadFileToString(path, &value);
    return Trim(value);
}

PortMode currentMode() {
    if (readState("/sys/devices/virtual/switch/otg_state/state") == "1") {
        return PortMode::DFP;
    }
    const auto gadgetState = readState("/sys/devices/virtual/android_usb/android0/state");
    if (gadgetState == "CONNECTED" || gadgetState == "CONFIGURED" ||
        readState("/sys/devices/platform/battery/power_supply/usb/online") == "1") {
        return PortMode::UFP;
    }
    return PortMode::NONE;
}

bool isUsbEvent(const char* event, size_t size) {
    for (size_t offset = 0; offset < size;) {
        const std::string_view field(event + offset);
        if (field == "DEVPATH=/devices/virtual/android_usb/android0" ||
            field == "DEVPATH=/devices/virtual/switch/otg_state" ||
            field == "DEVPATH=/devices/platform/battery/power_supply/usb") {
            return true;
        }
        offset += field.size() + 1;
    }
    return false;
}

class UsbPort final : public IUsb {
  public:
    Return<void> switchRole(const hidl_string& name, const PortRole& role) override {
        std::lock_guard lock(mMutex);
        if (mCallback) {
            // Micro-USB chooses its role from the cable's ID pin.
            mCallback->notifyRoleSwitchStatus(name, role, Status::ERROR).isOk();
        }
        return {};
    }

    Return<void> setCallback(const sp<IUsbCallback>& callback) override {
        std::lock_guard lock(mMutex);
        mCallback = callback;
        reportLocked(true);
        return {};
    }

    Return<void> queryPortStatus() override {
        std::lock_guard lock(mMutex);
        reportLocked(true);
        return {};
    }

    void monitor(int socket) {
        char event[4097];
        while (true) {
            const auto length = uevent_kernel_multicast_recv(socket, event, sizeof(event) - 1);
            if (length < 0) {
                if (errno == EINTR || errno == EIO) continue;
                // A receive overflow can drop the notification, so read the current state.
                if (errno != ENOBUFS) {
                    ALOGE("USB uevent receive failed: %s", strerror(errno));
                    return;
                }
            } else {
                event[length] = '\0';
                if (!isUsbEvent(event, length)) continue;
            }
            std::lock_guard lock(mMutex);
            reportLocked(false);
        }
    }

  private:
    void reportLocked(bool force) {
        if (!mCallback) return;
        const auto mode = currentMode();
        if (!force && mode == mLastMode) return;

        hidl_vec<PortStatus> ports;
        ports.resize(1);
        auto& port = ports[0];
        port = {};
        port.portName = "micro_usb";
        port.supportedModes = PortMode::DRP;
        port.currentMode = mode;
        if (mode == PortMode::DFP) {
            port.currentDataRole = PortDataRole::HOST;
            port.currentPowerRole = PortPowerRole::SOURCE;
        } else if (mode == PortMode::UFP) {
            port.currentDataRole = PortDataRole::DEVICE;
            port.currentPowerRole = PortPowerRole::SINK;
        }
        if (mCallback->notifyPortStatusChange(ports, Status::SUCCESS).isOk()) {
            mLastMode = mode;
        }
    }

    std::mutex mMutex;
    sp<IUsbCallback> mCallback;
    PortMode mLastMode = PortMode::NONE;
};
}  // namespace

int main() {
    android::base::unique_fd socket(uevent_open_socket(64 * 1024, true));
    if (!socket.ok()) {
        ALOGE("Cannot open USB uevent socket: %s", strerror(errno));
        return 1;
    }
    sp<UsbPort> service = new UsbPort();
    android::hardware::configureRpcThreadpool(1, true);
    if (service->registerAsService() != android::OK) {
        ALOGE("Cannot register USB port HAL");
        return 1;
    }
    std::thread monitor([&] { service->monitor(socket.get()); });
    monitor.detach();
    android::hardware::joinRpcThreadpool();
    return 1;
}
