# Building LineageOS 18.1 for the X620

Start with a LineageOS `lineage-18.1` checkout. Place the four X620 repositories at the paths listed in the [device README](README.md) and check out their `lineage-18.1` branches.

Use a dedicated X620 checkout. The [platform patch helper](patches/apply-x620-fixes.sh) applies the compatibility patches to the shared Android projects. Start with clean project files. If you applied an older version of the Snap or recording patches, save your changes and use clean files before applying the combined patches. The Snap patch now includes preview startup, lens and mode switching, and panorama cleanup. Do not stack the older switch patch on top.

The tested build uses the standard LineageOS camera session and converter sources, the X620 camera provider patch and the stock software AVC encoder source. Keep device-specific camera conversions and watch overlays from other products out of this checkout. The archived telephony and netd diffs are optional and were not applied in this build. The IMS helper is gated by `ro.mtk_volte_support`.

Run the following from the Android source root.

```bash
bash device/leeco/le_x620/patches/apply-x620-fixes.sh
source build/envsetup.sh
lunch lineage_le_x620-user
m bacon
```

The device kernel builds from `kernel/leeco/mt6797` with `S2pro_defconfig`. Use the Android 11 source tree's toolchains and build environment. Recent development used targeted component builds and verified the resulting components on the phone.

The recovery device-name alias can be `x620` or `le_x620`, depending on the installed TWRP image. This handset may relock its bootloader if rebooted with the fastboot command. Reboot from TWRP or use the physical controls after a fastboot write.
