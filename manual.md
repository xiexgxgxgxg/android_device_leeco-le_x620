# Building LineageOS 18.1 for the X620

Start with a LineageOS `lineage-18.1` checkout. Place the four X620 repositories at the paths listed in the [device README](README.md) and check out their `lineage-18.1` branches.

The device tree contains [the existing platform compatibility patch helper](patches/apply-x620-fixes.sh). The device tree also archives the current X620 Snap changes, the netd init compatibility change, and the experimental telephony change under `patches/`. Those three files are raw Git diffs. Check them with `git apply --check` in the relevant project before selectively applying them to a build checkout. The telephony change predates the SIM investigation and still needs hardware validation.

Build from the Android source root:

```bash
source build/envsetup.sh
lunch lineage_le_x620-userdebug
m bacon
```

The device kernel builds from `kernel/leeco/mt6797` with `S2pro_defconfig`. Use the Android 11 source tree's toolchains and build environment. Recent development used targeted component builds and verified the resulting components on the phone.

The recovery device-name alias can be `x620` or `le_x620`, depending on the installed TWRP image. This handset may relock its bootloader if rebooted with the fastboot command. Reboot from TWRP or use the physical controls after a fastboot write.
