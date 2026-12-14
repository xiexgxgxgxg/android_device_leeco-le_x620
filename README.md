# LeEco Le 2 / Le 2 Pro (X620) — LineageOS 18.1

Unofficial Android 11 port for the LeEco X620 with the MediaTek MT6797 (Helio X20). The Android product is `lineage_le_x620`, the device identifier is `le_x620`, and the source-built kernel is Linux 3.18.140 with the `S2pro_defconfig` and `S7_3g` device tree.

## Repositories

Use the `lineage-18.1` branch of each project in an Android 11 LineageOS source checkout.

| Project | Checkout path |
| --- | --- |
| [Device tree](https://github.com/xiexgxgxgxg/android_device_leeco-le_x620/tree/lineage-18.1) | `device/leeco/le_x620` |
| [Kernel](https://github.com/xiexgxgxgxg/android_kernel_le_x620/tree/lineage-18.1) | `kernel/leeco/mt6797` |
| [Vendor files](https://github.com/xiexgxgxgxg/android_vendor_leeco-le_x620/tree/lineage-18.1) | `vendor/leeco/le_x620` |
| [MediaTek HALs and compatibility libraries](https://github.com/xiexgxgxgxg/android_hardware_leeco-le_x620/tree/lineage-18.1) | `hardware/leeco` |

## Hardware status

| Area | Current verification |
| --- | --- |
| Display and fingerprint | Android boots and the display and Goodix stack initialize. |
| Sensors | Ambient light drives automatic brightness. In a live earpiece call, covering the proximity sensor turned the display off and uncovering it restored the display. |
| Cameras and codecs | Snap was tested with both cameras, video and panorama. Regular AVC, VP8 and VP9 playback uses software decoding to avoid green frames. The MediaTek AVC encoder remains enabled. |
| USB | The original USB settings page can switch modes. MTP passed a file write and read-back comparison. USB tethering passed a computer-side HTTPS request routed through the phone. |
| Wi-Fi hotspot | Hotspot starts on `ap0` and a client connected on hardware. The service applied name and password changes after restarting the hotspot. |
| Offline charging | The battery animation renders on computer USB power, the backlight times out, and a short power-key press wakes it. Wall-charger and cable-removal behavior still need physical testing. |
| GNSS | The receiver reports satellite status. Weak acquisition and lack of a position fix were reproduced indoors with both this build and a crDroid Android 7 reference. Open-sky testing is pending. |
| Cellular | The IMS helper follows the installed SIM or the selected data SIM for LTE and IMS. Calls and SMS were tested on the primary SIM. Simultaneous dual VoLTE has not been verified. |
| DRM | ClearKey sessions work. Widevine reports L1, but provisioning returns HTTP 403 and protected playback remains unverified. |
| Vendor patch date | Settings uses the first read-only system patch date from EUI 6.0.030S (2017-01-05). Android 6 did not report a separate vendor patch level. The date is a reference for the legacy blobs. |

## Tested user build

The 2026-12-13 build uses 1 GiB of LZ4 zram. Check the ZRAM line in `adb shell dumpsys meminfo` after running several apps. Usage can be zero on a freshly booted phone. The X620 libhidl patch removes repeated waits for absent optional power and graphics interfaces during app startup.

On the test X620, a Xiaomi analog Type-C headset played music and handled the center button in both orientations. Local VoIP tests used simultaneous mono playback and headset capture. Reversed insertion needs extra input gain and filtering during playback and can have a higher noise floor. The phone microphone is never substituted by this workaround. The original LeEco pair also played music in both orientations, but its connector was intermittent.

The X620 audio patch inverts the right channel for music and VoIP on a single analog headset or headphone output. This reduced audible distortion at high volume on the test pair. It can change stereo imaging on other headphones. Speaker, Bluetooth, USB DAC and mixed notification playback bypass this processing. To disable it on a rooted device, run `adb shell su -c 'setprop persist.audio.x620.wired_phase 0'` and restart Android. Set the value to `1` and restart to restore the default.

## Build

Read the [Android 11 build notes](manual.md) for checkout paths, patch handling and the build entry point. This branch targets a development build. The device in testing has also received individual partition and package updates, so a fresh full build needs its own validation.

## Credits

- **graineeg** maintained the LineageOS 14.1 device, vendor and HAL trees used for the port. Their original device README credits **Verevka, DeckerSU, AdrianoMartins, divis1969, xen0n and SamarV-121**. [Device](https://github.com/graineeg/android_device_leeco-le_x620/tree/cm-14.1) · [Vendor](https://github.com/graineeg/android_vendor_leeco-le_x620/tree/cm-14.1) · [Hardware](https://github.com/graineeg/android_hardware_leeco-le_x620/tree/cm-14.1)
- **isix101** published the MT6797 kernel sources used as the vendor baseline. **graineeg** also maintained the X620 test kernel used as a reference. [Kernel baseline](https://github.com/isix101/android_kernel_le_x620_mt6797) · [Test kernel](https://github.com/graineeg/android_kernel_le_x620-test_mt6797)
- Thanks to **LeEco and MediaTek** for the original firmware, **the Linux kernel community and stable maintainers** for the kernel base, and **the Android Open Source Project, CyanogenMod and LineageOS contributors** for the Android platform and apps. **crDroid contributors** and the maintainers of the earlier X620 builds provided a reference for compatibility testing.
