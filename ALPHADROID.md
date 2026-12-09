# markw on AlphaDroid `alpha-13` — what was adapted

Target: AlphaDroid-Project `alpha-13` (LineageOS 20.0 base, Android 13, kernel 4.9).
Source of the extra work: `SonicBSV/android_device_xiaomi_markw-4.9` branch
`lineage-22.2` (Android 15 / crDroid 11 tree), ported selectively.

## Facts about alpha-13 that drive the decisions

* `default revision` of the manifest is `refs/heads/lineage-20.0`; `snippets/alpha.xml`
  adds `vendor/lineage` + `vendor/addons` from AlphaDroid `alpha-13`, and
  `snippets/lineage.xml` brings the CAF msm8953 repos (`lineage-20.0-caf-msm8953`).
* `snippets/crdroid.xml` **is** included, so `external/faceunlock` exists and
  `TARGET_FACE_UNLOCK_SUPPORTED := true` is buildable.
* There is **no** `vendor_alpha` on alpha-13 — do not inherit it and do not
  duplicate Alpha packages, `vendor/lineage/config/common.mk` already pulls
  `config/crdroid.mk`, `config/alpha.mk` and `vendor/addons/config.mk`.
* `hardware/qcom-caf/common/common.mk` is **not** in the alpha-13 manifest, so
  the 22.2 `inherit-product` of it must not be added.

## Changed in this tree

| File | Change |
| --- | --- |
| `lineage_markw.mk` | inherits `non_ab_device.mk`; Alpha flags block (`ALPHA_BUILD_TYPE=UNOFFICIAL`, `ALPHA_MAINTAINER`, `TARGET_FACE_UNLOCK_SUPPORTED`, `TARGET_SUPPORTS_QUICK_TAP`, `TARGET_ENABLE_BLUR=false`); compact `GAPPS_BUILD_TYPE=2` for the fixed 3 GiB system partition. |
| `BoardConfig.mk` | `RELAX_USES_LIBRARY_CHECK := true` (same as fog/mojito on alpha-13). |
| `device.mk` | dropped the forced `ro.adb.secure=0 / ro.debuggable=1 / persist.service.*` block (AlphaDroid `config/alpha.mk` owns it per build variant); `audio_policy_volumes.xml` now ships from `configs/audio/` like surya; added `fstab.zram` module; added `ro.oem_unlock_supported=1`; added GMS privapp permissions copy to `product/etc/permissions`. |
| `rootdir/Android.mk` | new `fstab.zram` prebuilt. |
| `rootdir/etc/fstab.qcom` | FBE flag removed from both `/data` entries as a compatibility workaround for the legacy eMMC/FBE boot failure; a real Format Data is required when switching to this layout. This trades away at-rest userdata encryption and should be revisited after bring-up. |
| `rootdir/etc/fstab.zram` | new: zram0 1.5 GiB, 4 streams via fs_mgr (`zramsize`, `max_comp_streams`) and Qualcomm priority 32758 — kernel 4.9 has no zram writeback, so no `zram_backingdev_size`. |
| `rootdir/etc/init.qcom.rc` | sets `lz4` and `vm.page-cluster=0` before `swapon_all /vendor/etc/fstab.zram`, then sets `vm.swappiness=100`, all in `on post-fs-data`. |
| `rootdir/etc/init.qcom.post_boot.sh` | Qualcomm's generic zram routine now detects an already-active zram0 and does not attempt a second `disksize`/`mkswap`/`swapon`; the original path remains as fallback if early fs_mgr setup fails. |
| `configs/audio/audio_policy_volumes.xml` | new (from 22.2), device-owned instead of `frameworks/av`. |
| `configs/privapp-permission/privapp-permissions-gms.xml` | new (from 22.2), only active on GApps builds. |
| `overlay/frameworks/base/core/res/res/values/config.xml` | Android 13 brightness floats fixed to the normalized 0.0–1.0 range; markw sensor debounce/warm-up values restored from 22.2; the pinner list and visible recents are capped for 3 GiB RAM. The existing markw panel calibration is retained. GMS is selected as the DeviceConfig provider and Camera Go as the lock-screen QR scanner for GApps builds. |
| `init/init_markw.cpp` | rewritten as in 22.2: PSI probe for LMKD with minfree fallback, dalvik heap 384m/192m and sf/skia props. Unused `vendor.zram.*` properties were removed; zram has a single real configuration path through init/fs_mgr. |
| `init/Android.bp` | `liblog` in `shared_libs` (the new source logs with `ALOGI`/`ALOGW`). |
| `camera/.../mm_camera_shim.h`, `mm_camera_interface.c` | `extern` declaration + single definition (`-fno-common` clang fix). |
| `camera/.../mm_camera.h` | `THREAD_NAME_SIZE 16`. |
| `gps/android/utils/battery_listener.cpp` | missing braces around the unregister/unlink block (real bug, `unlinkToDeath` ran unconditionally). |
| `gps/utils/LocUnorderedSetMap.h` | keep the key alive before `trimOrRemove()` erases it (use-after-free fix). |
| `gps/utils/LocIpc.cpp`, `gps/pla/*/loc_pla.h` | `std::move` and a dropped `cutils/threads.h` include. |
| `gps/etc/gnss_antenna_info.conf` | `ANTENNA_INFO_VECTOR_SIZE = 2` enabled. |
| `patches/kernel/0001-host-tools-support-openssl-3-without-engine.patch` | kernel 4.9 host-tool compatibility for OpenSSL 3 builds without legacy ENGINE symbols; mandatory module signing remains enabled. |
| `README.md` | AlphaDroid build instructions, including application of the kernel OpenSSL 3 compatibility patch. |

## Deliberately **not** ported from 22.2

| Item | Why |
| --- | --- |
| `.string()` → `.c_str()` and `.isEmpty()` → `.empty()` on `String8` (all `camera/QCamera2/**`) | Android 14 libutils API; `String8::c_str()`/`empty()` do not exist in Android 13. |
| AIDL power (`power-service.markw-libperfmgr`, `powerhint.json`), AIDL thermal, `light` V1→V2, DRM AIDL, `usb@1.3`, `wifi-service` | Android 14 HAL generations; alpha-13 expects the HIDL set already present. |
| `hardware/qcom-caf/common/common.mk` inherit, `OVERRIDE_ENABLE_UFFD_GC` | Repo not in the alpha-13 manifest / Android 14+ only. |
| `configs/media_codecs*.xml` 4K limits | 22.2 raised limits to 3840×2160 / 100 Mbps / 972000 blocks on a 1080p device — wrong, keep the 20.0 1080p tables. |
| `configs/cgroups.json` / `task_profiles.json` from 22.2 | No alpha-13 reference tree uses them; `cgroups_28.json`/`task_profiles_28.json` from `system/core` stay. |
| `init.qcom.post_boot.sh` rewrite | crDroid 11 / Android 15 scheduler tuning (EAS/WALT); not validated for this 4.9 kernel + Android 13 userspace. |
| `rootdir/etc/init.sysfs_permissions.rc` | Needs the 22.2 sysfs labels/sepolicy; kept out so we do not add unlabelled sysfs writes. |
| `fstab.qcom` `/dev/block/by-name/*` + `first_stage_mount` | 22.2 dropped `oem`/`metadata` and relies on first-stage mount; markw is non-A/B with a physical `cust`/`oem` layout — keep the 20.0 fstab. |
| Service renames in `init.qcom.rc` (`vendor.qcom-post-boot` → `qcom-post-boot`, `vendor.powerhal.init`, `vendor.camera.provider`) | Android 14 naming; alpha-13 sepolicy/init expect the current names. |
| `doze/` split into `DeviceDoze`, Dirac/Doze removal from `XiaomiParts` | Depends on `org.lineageos.settings.resources` and the 22.2 settings UX; `XiaomiParts` keeps Dirac + Doze for now. |
| `product.prop`: `ro.sf.lcd_density=420`, `qemu.hw.mainkeys=1`, `ro.config.low_ram`, LMKD values | DPI/low-RAM change the whole UX (and low-RAM fights the AlphaDroid UI); `init_markw.cpp` already applies the LMKD/zram tuning with PSI detection. |
| `system.prop` HWUI/dexopt block, `vendor.prop` audio flag flips (speaker protection off, incall music on), `config.fs` `vendor/dsp` move | Audio/partition behaviour changes that need on-device validation; unrelated to the AlphaDroid bring-up. |
| `proprietary-files.txt` / `extract-files.py` | 22.2 blob list is for the Android 15 HAL set; re-extract with the local `extract-files.sh` for alpha-13. |

## Build notes / open items

* `lunch lineage_markw-userdebug`, then `mka bacon`.
* GApps: `WITH_GAPPS=true` (the privapp permission file is already wired up).
* If the build complains about a missing `non_ab_device.mk`, it comes from
  `build/make` on alpha-13 (AlphaDroid ships it).
* Untested on hardware in this environment; first boot should be watched for
  zram (`dmesg | grep zram`) and for `vendor_load_properties` in the init log.
