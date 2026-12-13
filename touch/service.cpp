// SPDX-License-Identifier: Apache-2.0
#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <hidl/HidlTransportSupport.h>
#include <vendor/lineage/touch/1.0/IKeyDisabler.h>

using android::hardware::Return;
using vendor::lineage::touch::V1_0::IKeyDisabler;
namespace {
// Synaptics exposes the capacitive button interrupt independently of touch.
constexpr char kButtons[] = "/sys/devices/virtual/input/input10/0dbutton";
class KeyDisabler final : public IKeyDisabler {
  public:
    Return<bool> isEnabled() override {
        std::string state;
        return android::base::ReadFileToString(kButtons, &state) &&
               android::base::Trim(state) == "0";
    }
    Return<bool> setEnabled(bool disabled) override {
        if (!android::base::WriteStringToFile(disabled ? "0" : "1", kButtons)) {
            PLOG(ERROR) << "Cannot change the capacitive keys";
            return false;
        }
        return static_cast<bool>(isEnabled()) == disabled;
    }
};
}
int main() {
    android::hardware::configureRpcThreadpool(1, true);
    android::sp<KeyDisabler> service = new KeyDisabler();
    if (service->registerAsService() != android::OK) return 1;
    android::hardware::joinRpcThreadpool();
    return 1;
}
