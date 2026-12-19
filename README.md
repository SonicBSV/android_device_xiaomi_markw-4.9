Device configuration for Xiaomi Redmi (Hongmi) 4 (Prime/Pro/Premium) (Markw/wt88553)
========================================================================================

Basic   | Spec Sheet
-------:|:-------------------------
CPU     | Octa-core 2.0 GHz Cortex-A53
Chipset | Qualcomm MSM8953 Snapdragon 625
GPU     | Adreno 506
Memory  | 3 GB
Shipped Android Version | Android 6.0.1 with MIUI 8/9/10
Storage | 32 GB (Samsung RX1BMB/Hynix HBG4a2/Toshiba 032G32)
MicroSD | Up to 256 GB (uses SIM 2 slot)
Battery | 4000 mAh (non-removable Li-Po) (Coslight/Feimaotui)
Dimensions | 141.3 x 69.6 x 8.9 mm (5.56 x 2.74 x 0.35 in)
Weight | 156 g (5.50 oz)
Build | Front glass, aluminum body
SIM | Hybrid Dual SIM
Display | 1080 x 1920 pixels,16:9 ratio (~441 ppi density), 5.0" IPS (Tianma r63350/EBBG nt35521s/EBBG nt35596)
Touchscreen | FOCALTECH FT5346 (for Tianma)/ATMEL A308U (for EBBG)
Rear Camera  | 13.0 MP, PDAF, f/2.2, Dual LED flash (Samsung S5K3L8(qtech/ofilm/sunny)/OmniVision OV13853)
Front Camera | 5.0 MP, f/2.2 (OmniVision OV5670)
FingerPrint | Yes (FPC 1020/Goodix GF3208)
Accelerometer | Yes (Bosch BMI160)
Magnetometer | Yes (Yamaha YAS537)
Network Technology | GSM / CDMA / HSPA / EVDO / LTE
Alert types | Vibration, MP3, WAV ringtones
Loudspeaker | Yes 
3.5mm jack | Yes
NFC | No
QC Support | No
Bluetooth | 4.2, A2DP, LE
WLAN | Wi-Fi 802.11 a/b/g/n, dual-band, Wi-Fi Direct, hotspot
GPS | Yes, with A-GPS, GLONASS, BDS
Infrared port |	Yes
Radio |	FM radio
USB | microUSB 2.0, USB On-The-Go
Als/ps | Yes (Liteon LTR55X)
LED | Yes (Awinic AW2013)
Release Date | November 2016

![Xiaomi Redmi 4 Prime](https://ixbt.online/live/images/original/00/00/07/2016/12/23/ed26fbbef4.jpg "Xiaomi Redmi 4 Prime")

Kernel
======

The device tree builds against one of two kernel variants, selected at
build time with the `MARKW_KERNEL_VERSION` environment variable:

| Variant | Kernel | Repository | Path in tree |
| --- | --- | --- | --- |
| `4.19` (default) | unified Xiaomi msm8953 kernel with SUSFS/KernelSU for lineage-20 | `SonicBSV/android_kernel_xiaomi_msm8953-4.19` | `kernel/xiaomi/msm8953` |
| `4.9` | legacy markw kernel | `SonicBSV/android_kernel_xiaomi_markw-4.9` | `kernel/xiaomi/markw` |

Default (unified 4.19 kernel):

    mka bacon

Legacy 4.9 kernel:

    export MARKW_KERNEL_VERSION=4.9
    mka bacon

(`MARKW_KERNEL_VERSION` can also be passed as a make variable:
`m MARKW_KERNEL_VERSION=4.9 bacon`. Unset or any value other than `4.9`
selects the unified 4.19 variant.)

Place the selected kernel in your Android tree, e.g. in
`.repo/local_manifests/xml`:

    <!-- unified 4.19 kernel (default) -->
    <project path="kernel/xiaomi/msm8953"
             name="SonicBSV/android_kernel_xiaomi_msm8953-4.19"
             revision="arena/a132e9a2-android-kernel-xiaomi-msm8953" />

    <!-- legacy 4.9 kernel -->
    <project path="kernel/xiaomi/markw"
             name="SonicBSV/android_kernel_xiaomi_markw-4.9"
             revision="master" />

Per-variant kernel configuration (BoardConfig.mk):

    # 4.19: base defconfig + fragments, same merge as build.sh
    TARGET_KERNEL_CONFIG := \
        vendor/msm8953-perf_defconfig \
        vendor/mi8953.config \
        vendor/ksu.config

    # 4.9: legacy markw defconfig
    TARGET_KERNEL_CONFIG := vendor/markw_defconfig

HAL synchronization: audio (`qcom-caf/audio`), display
(`qcom-caf/display`), media (`qcom-caf/media`) and camera
(`camera/QCamera2`) HALs are all built from source in this tree.
`BoardConfig.mk` sets `TARGET_KERNEL_HEADERS := $(TARGET_KERNEL_SOURCE)/include`,
so the HALs always compile against the UAPI headers of the kernel
variant that was selected - each build stays fully synchronized with its
kernel, with complete backward compatibility between variants (same
blobs, same boot image layout, same partitions, same fstab). Kernel
extras such as KernelSU/SUSFS fragments (`vendor/ksu.config`,
`vendor/mi8953.config`) apply only to the 4.19 variant; the 4.9 variant
uses its own `vendor/markw_defconfig` unchanged.

The resulting `Image.gz-dtb` embeds the DTBs of every enabled device,
including `markw-titanium.dtb` (qcom,board-id <0x1000b 1>), so the
bootloader picks the right one by board id. The same image name is used
for both kernel variants.

Either kernel can also be built standalone with `./build.sh` (see the
kernel repos) and used as `TARGET_PREBUILT_KERNEL` if you prefer not to
build it inline.
