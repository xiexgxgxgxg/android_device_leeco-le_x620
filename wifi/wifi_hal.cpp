#include <cutils/properties.h>
#include <hardware_legacy/wifi_hal.h>
#include <net/if.h>

#include <condition_variable>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>

namespace {

struct WifiState {
    char name[IFNAMSIZ] = {};
    wifi_interface_handle iface = reinterpret_cast<wifi_interface_handle>(this);
    std::mutex mutex;
    std::condition_variable stopped;
    wifi_cleaned_up_handler cleanup = nullptr;
};

wifi_error initialize(wifi_handle* handle) {
    auto state = std::unique_ptr<WifiState>(new (std::nothrow) WifiState);
    if (!state) return WIFI_ERROR_OUT_OF_MEMORY;

    char name[PROPERTY_VALUE_MAX];
    property_get("wifi.interface", name, "wlan0");
    if (strlen(name) >= sizeof(state->name) || if_nametoindex(name) == 0)
        return WIFI_ERROR_NOT_AVAILABLE;

    strcpy(state->name, name);
    *handle = reinterpret_cast<wifi_handle>(state.release());
    return WIFI_SUCCESS;
}

// Association and scanning use nl80211 through supplicant and wificond.
void eventLoop(wifi_handle handle) {
    std::unique_ptr<WifiState> state(reinterpret_cast<WifiState*>(handle));
    std::unique_lock<std::mutex> lock(state->mutex);
    state->stopped.wait(lock, [&state] { return state->cleanup != nullptr; });
    auto callback = state->cleanup;
    lock.unlock();
    callback(handle);
}

void cleanup(wifi_handle handle, wifi_cleaned_up_handler callback) {
    auto state = reinterpret_cast<WifiState*>(handle);
    std::lock_guard<std::mutex> lock(state->mutex);
    state->cleanup = callback;
    state->stopped.notify_one();
}

wifi_error getInterfaces(wifi_handle handle, int* count, wifi_interface_handle** interfaces) {
    auto state = reinterpret_cast<WifiState*>(handle);
    *count = 1;
    *interfaces = &state->iface;
    return WIFI_SUCCESS;
}

wifi_error getInterfaceName(wifi_interface_handle iface, char* name, size_t size) {
    auto state = reinterpret_cast<WifiState*>(iface);
    if (strlcpy(name, state->name, size) >= size) return WIFI_ERROR_INVALID_ARGS;
    return WIFI_SUCCESS;
}

wifi_error getFeatures(wifi_interface_handle, feature_set* features) {
    *features = WIFI_FEATURE_INFRA | WIFI_FEATURE_INFRA_5G;
    return WIFI_SUCCESS;
}

}  // namespace

wifi_error init_wifi_vendor_hal_func_table(wifi_hal_fn* functions) {
    if (functions == nullptr) return WIFI_ERROR_INVALID_ARGS;
    functions->wifi_initialize = initialize;
    functions->wifi_event_loop = eventLoop;
    functions->wifi_cleanup = cleanup;
    functions->wifi_get_ifaces = getInterfaces;
    functions->wifi_get_iface_name = getInterfaceName;
    functions->wifi_get_supported_feature_set = getFeatures;
    return WIFI_SUCCESS;
}
