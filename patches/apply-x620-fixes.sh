#!/usr/bin/env bash
set -euo pipefail

patch_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
top="$(cd "$patch_dir/../../../.." && pwd)"

apply_patch() {
    local project="$1" patch="$patch_dir/$2"
    local commit
    read -r _ commit _ < "$patch"
    if git -C "$top/$project" merge-base --is-ancestor "$commit" HEAD 2>/dev/null ||
        git -C "$top/$project" apply --reverse --check "$patch" 2>/dev/null; then
        return
    fi
    git -C "$top/$project" apply "$patch"
}

apply_patch hardware/interfaces hardware_interfaces-x620-camera-probe.patch
apply_patch hardware/interfaces hardware_interfaces-x620-sensors.patch
apply_patch hardware/interfaces hardware_interfaces-x620-bluetooth.patch
apply_patch hardware/interfaces hardware_interfaces-x620-legacy-audio.patch
# Apply the three overlapping fence changes as one reversible diff.
apply_patch hardware/interfaces hardware_interfaces-x620-composer.patch
apply_patch hardware/ril hardware_ril-x620.patch
apply_patch system/bt system_bt-x620.patch
apply_patch packages/apps/Bluetooth packages_apps_Bluetooth-x620.patch
apply_patch packages/apps/Settings packages_apps_Settings-x620.patch
apply_patch packages/apps/Snap packages_apps_Snap-x620.patch
apply_patch frameworks/av frameworks_av-x620-recording.patch
apply_patch frameworks/av frameworks_av-x620-audio.patch
apply_patch frameworks/base frameworks_base-x620-volume-slider.patch
apply_patch frameworks/base frameworks_base-x620-wired-volume.patch
apply_patch system/libhidl system_libhidl-x620-service-waits.patch
apply_patch system/core system_core-x620-refbase.patch
apply_patch frameworks/native frameworks_native-x620-wallpaper.patch
apply_patch frameworks/native frameworks_native-x620-fence-abi.patch
apply_patch packages/apps/Trebuchet packages_apps_Trebuchet-x620-launch-animation.patch
apply_patch packages/apps/Bluetooth packages_apps_Bluetooth-apk.patch
apply_patch packages/apps/Settings packages_apps_Settings-dumpstate.patch
apply_patch frameworks/native frameworks_native-x620-mali-uniform.patch
