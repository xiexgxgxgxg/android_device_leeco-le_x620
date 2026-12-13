// SPDX-License-Identifier: Apache-2.0
#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <android/hardware/thermal/2.0/IThermal.h>
#include <hidl/HidlTransportSupport.h>

#include <dirent.h>
#include <unistd.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

using android::sp;
using android::hardware::Return;
using android::hardware::Void;
using namespace android::hardware::thermal::V2_0;
namespace legacy = android::hardware::thermal::V1_0;
using legacy::ThermalStatus;
using Severity = ThrottlingSeverity;
using Callback = sp<IThermalChangedCallback>;

namespace {
const std::string root = "/sys/devices/virtual/thermal/";
const std::map<std::string, TemperatureType> sensors = {
    {"mtktscpu", TemperatureType::CPU},
    {"mtktsbattery", TemperatureType::BATTERY},
    {"mtktsAP", TemperatureType::SKIN},
    {"mtktspmic", TemperatureType::UNKNOWN},
};

std::string readText(const std::string& path) {
    std::string value;
    if (!android::base::ReadFileToString(path, &value)) return {};
    return android::base::Trim(value);
}

bool readNumber(const std::string& path, int* value) {
    return android::base::ParseInt(readText(path), value);
}

// MTK re-registers zones when thermal_manager applies a profile. Indices can change.
std::map<std::string, std::string> zones() {
    std::map<std::string, std::string> result;
    DIR* dir = opendir(root.c_str());
    if (!dir) return result;
    while (auto entry = readdir(dir)) {
        if (!android::base::StartsWith(entry->d_name, "thermal_zone")) continue;
        auto path = root + entry->d_name + "/";
        auto name = readText(path + "type");
        if (sensors.count(name)) result[name] = path;
    }
    closedir(dir);
    return result;
}

struct Sample {
    Temperature temp;
    TemperatureThreshold thresholds;
    std::vector<CoolingDevice> cooling;
};

// Translate actual cooler bindings. Do not infer shutdown from a high reading.
Severity severity(const std::string& name) {
    if (name.find("sysrst") != std::string::npos) return Severity::SHUTDOWN;
    if (name == "mtk-cl-cam00" || name == "mtk-cl-bcct02" || name == "cpu00")
        return Severity::SEVERE;
    if (name == "cpu_adaptive_0" || name == "mtk-cl-bcct01" ||
        name == "mtk-cl-adp-fps" || name == "cpu03") return Severity::MODERATE;
    return Severity::LIGHT;
}

CoolingType coolingType(const std::string& name) {
    if (android::base::StartsWith(name, "cpu")) return CoolingType::CPU;
    if (name.find("bcct") != std::string::npos) return CoolingType::BATTERY;
    return CoolingType::COMPONENT;
}

std::vector<Sample> sample() {
    std::vector<Sample> result;
    for (const auto& [name, path] : zones()) {
        int raw;
        if (!readNumber(path + "temp", &raw) || raw <= -127000 || raw > 200000) continue;
        Sample item{};
        item.temp = {sensors.at(name), name, raw / 1000.f, Severity::NONE};
        auto& limits = item.thresholds;
        limits.type = item.temp.type;
        limits.name = name;
        for (size_t i = 0; i <= static_cast<size_t>(Severity::SHUTDOWN); ++i) {
            limits.hotThrottlingThresholds[i] = NAN;
            limits.coldThrottlingThresholds[i] = NAN;
        }
        limits.vrThrottlingThreshold = NAN;
        for (int i = 0; i < 32; ++i) {
            auto device = path + "cdev" + std::to_string(i);
            int trip, state;
            if (!readNumber(device + "_trip_point", &trip)) break;
            auto cooler = readText(device + "/type");
            if (cooler.empty() || !readNumber(device + "/cur_state", &state) || state < 0) continue;
            auto level = severity(cooler);
            item.cooling.push_back({coolingType(cooler), cooler, static_cast<uint64_t>(state)});
            if (state > 0) item.temp.throttlingStatus = std::max(item.temp.throttlingStatus, level);
            int threshold;
            if (trip >= 0 && readNumber(path + "trip_point_" + std::to_string(trip) + "_temp", &threshold)) {
                auto& value = limits.hotThrottlingThresholds[static_cast<size_t>(level)];
                value = std::fmin(value, threshold / 1000.f);
            }
        }
        if (readText(path + "type") == name) result.push_back(std::move(item));
    }
    return result;
}

ThermalStatus failure(const char* message) {
    return {legacy::ThermalStatusCode::FAILURE, message};
}

struct Listener {
    Callback callback;
    bool filter;
    TemperatureType type;
};

class Thermal final : public IThermal {
    std::mutex mutex_;
    std::vector<Listener> listeners_;

    ThermalStatus update(const Callback& cb, bool add, bool filter, TemperatureType type) {
        if (!cb) return failure("Null callback");
        std::lock_guard<std::mutex> lock(mutex_);
        auto pos = std::find_if(listeners_.begin(), listeners_.end(), [&](const auto& listener) {
            return android::hardware::interfacesEqual(listener.callback, cb);
        });
        if (add) {
            if (pos != listeners_.end()) return failure("Already registered");
            listeners_.push_back({cb, filter, type});
        } else {
            if (pos == listeners_.end()) return failure("Not registered");
            listeners_.erase(pos);
        }
        return {};
    }

public:
    void monitor() {
        std::map<std::string, Severity> last;
        for (;;) {
            std::vector<Listener> listeners;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                listeners = listeners_;
            }
            if (!listeners.empty()) {
                for (const auto& item : sample()) {
                    const auto& t = item.temp;
                    const std::string name = t.name;
                    if (last.count(name) && last[name] == t.throttlingStatus) continue;
                    last[name] = t.throttlingStatus;
                    LOG(INFO) << name << " " << t.value << " C, severity " << static_cast<int>(t.throttlingStatus);
                    for (const auto& listener : listeners) {
                        if (listener.filter && listener.type != t.type) continue;
                        if (!listener.callback->notifyThrottling(t).isOk()) {
                            update(listener.callback, false, false, t.type);
                        }
                    }
                }
            }
            sleep(2);
        }
    }

    Return<void> getCurrentTemperatures(bool filter, TemperatureType type, getCurrentTemperatures_cb cb) override {
        std::vector<Temperature> values;
        auto data = sample();
        for (const auto& item : data)
            if (!filter || item.temp.type == type) values.push_back(item.temp);
        cb(data.empty() ? failure("No readable thermal zones") : ThermalStatus{}, values);
        return Void();
    }

    Return<void> getTemperatureThresholds(bool filter, TemperatureType type, getTemperatureThresholds_cb cb) override {
        std::vector<TemperatureThreshold> values;
        for (const auto& item : sample())
            if (!filter || item.temp.type == type) values.push_back(item.thresholds);
        cb({}, values);
        return Void();
    }

    Return<void> getCurrentCoolingDevices(bool filter, CoolingType type, getCurrentCoolingDevices_cb cb) override {
        std::vector<CoolingDevice> devices;
        for (const auto& item : sample())
            for (const auto& device : item.cooling)
                if (!filter || device.type == type) devices.push_back(device);
        cb({}, devices);
        return Void();
    }

    Return<void> registerThermalChangedCallback(const Callback& listener, bool filter,
            TemperatureType type, registerThermalChangedCallback_cb cb) override {
        cb(update(listener, true, filter, type));
        return Void();
    }

    Return<void> unregisterThermalChangedCallback(const Callback& listener, unregisterThermalChangedCallback_cb cb) override {
        cb(update(listener, false, false, TemperatureType::UNKNOWN));
        return Void();
    }

    Return<void> getTemperatures(getTemperatures_cb cb) override {
        std::vector<legacy::Temperature> values;
        for (const auto& item : sample()) {
            const auto& hot = item.thresholds.hotThrottlingThresholds;
            float first = NAN;
            for (size_t i = 1; i < static_cast<size_t>(Severity::SHUTDOWN); ++i)
                first = std::fmin(first, hot[i]);
            values.push_back({static_cast<legacy::TemperatureType>(item.temp.type), item.temp.name,
                              item.temp.value, first, hot[static_cast<size_t>(Severity::SHUTDOWN)], NAN});
        }
        cb(values.empty() ? failure("No readable thermal zones") : ThermalStatus{}, values);
        return Void();
    }

    Return<void> getCpuUsages(getCpuUsages_cb cb) override {
        std::vector<legacy::CpuUsage> usages;
        std::istringstream stat(readText("/proc/stat"));
        std::string line;
        const long ticks = sysconf(_SC_CLK_TCK);
        while (std::getline(stat, line)) {
            std::istringstream fields(line);
            std::string cpu;
            uint64_t user, nice, system, idle;
            if (!(fields >> cpu >> user >> nice >> system >> idle) || cpu.size() <= 3 ||
                !android::base::StartsWith(cpu, "cpu")) continue;
            auto active = user + nice + system;
            auto online = readText("/sys/devices/system/cpu/" + cpu + "/online");
            usages.push_back({cpu, active * 1000 / ticks, (active + idle) * 1000 / ticks, online != "0"});
        }
        cb(usages.empty() ? failure("Cannot read CPU usage") : ThermalStatus{}, usages);
        return Void();
    }

    Return<void> getCoolingDevices(getCoolingDevices_cb cb) override {
        // The 1.0 interface describes fans only. X620 is passively cooled.
        cb({}, {});
        return Void();
    }
};
}  // namespace

int main() {
    android::hardware::configureRpcThreadpool(2, true);
    sp<Thermal> service = new Thermal();
    if (service->registerAsService() != android::OK) return 1;
    std::thread([service] { service->monitor(); }).detach();
    android::hardware::joinRpcThreadpool();
    return 1;
}
