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

Building for AlphaDroid (alpha-13, Android 13)
------------------------------------------------

This tree targets the `alpha-13` branch of
[AlphaDroid-Project](https://github.com/AlphaDroid-Project/manifest), which is
LineageOS 20.0 plus Alpha/crDroid additions. There is no `vendor_alpha`
repository on alpha-13, the Alpha parts come from `vendor/lineage` and
`vendor/addons`, which are pulled automatically by the product inheritance.

1. Sync the AlphaDroid `alpha-13` manifest.
2. Clone this tree into `device/xiaomi/markw` (branch with the alpha-13
   adaptation).
3. Clone the markw 4.9 kernel into `kernel/xiaomi/markw`. On hosts using
   OpenSSL 3 without the legacy ENGINE symbols (including current CachyOS),
   apply the supplied compatibility patch. It preserves mandatory module
   signing and only disables the unused PKCS#11 ENGINE path:

```
git -C kernel/xiaomi/markw apply \
    ../../../device/xiaomi/markw/patches/kernel/0001-host-tools-support-openssl-3-without-engine.patch
```

4. Extract the vendor blobs: `./extract-files.sh <path to a MIUI dump>` (the
   script drives `tools/extract-utils` and writes `vendor/xiaomi/markw`).
5. Build:

```
source build/envsetup.sh
lunch lineage_markw-userdebug
mka bacon
```

Product-level Alpha flags live at the bottom of `lineage_markw.mk`
(`ALPHA_BUILD_TYPE`, `ALPHA_MAINTAINER`, `TARGET_ENABLE_BLUR`,
`TARGET_FACE_UNLOCK_SUPPORTED`, `TARGET_SUPPORTS_QUICK_TAP`). GApps are
opt-in: build with `WITH_GAPPS=true mka bacon` (or export `WITH_GAPPS := true`
in `lineage_markw.mk`) when a Google build is wanted; the GMS privapp
permissions file is already copied to `product/etc/permissions` but is inert
without GMS.

Notes on what was ported from `lineage-22.2` and what was intentionally left
out are documented in [ALPHADROID.md](ALPHADROID.md).
