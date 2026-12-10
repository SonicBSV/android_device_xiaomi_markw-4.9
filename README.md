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

### Arch Linux / CachyOS host setup

Arch and CachyOS are rolling-release distributions; Android 13 host builds are
primarily tested on Ubuntu. Native builds usually work, but a system upgrade can
change host tools underneath the build. Use the source tree's prebuilts where
available, and do not run the build as root.

Install the common host tools:

```bash
sudo pacman -Syu --needed \
  base-devel bc bison ccache curl flex git git-lfs gnupg gperf \
  imagemagick libelf libxml2 lz4 lzop ncurses openssl python rsync \
  squashfs-tools unzip zip zlib
```

If a prebuilt host tool reports a missing 32-bit library, enable the `[multilib]`
repository in `/etc/pacman.conf`, run `sudo pacman -Syu`, and install the
specific missing `lib32-*` package. Do not install a large set of compatibility
packages pre-emptively. Prefer the JDK bundled by the Android tree; if the
build requires the host JDK, use the version required by this Android 13 branch
(LineageOS 20 is based on JDK 11), rather than automatically selecting CachyOS'
newest system JDK. The kernel host-tools OpenSSL 3 compatibility patch described
above is included for the kernel build.

Install `repo` from the configured Arch repositories if available:

```bash
sudo pacman -S --needed repo
```

If the distro package is unavailable, install the official launcher in your
user path instead of modifying `/usr/bin/repo`:

```bash
mkdir -p "$HOME/.local/bin"
curl -fL https://storage.googleapis.com/git-repo-downloads/repo \
  -o "$HOME/.local/bin/repo"
chmod 755 "$HOME/.local/bin/repo"
export PATH="$HOME/.local/bin:$PATH"
```

### Initial sync and faster downloads

Run `repo` from the **top-level Android source directory**, not from `.repo`.
For an 8-core machine, start with 8 concurrent project fetches while keeping
the selected branch's full Git history:

```bash
mkdir -p "$HOME/Android/AlphaDroid-T"
cd "$HOME/Android/AlphaDroid-T"
repo init -u git@github.com:SonicBSV/manifest.git -b alpha-13 \
  -g default,platform-linux,pdk-cw-fs,pdk-fs
repo sync -c -j8
```

`-j8` is a sensible starting point for 8 cores; reduce it to `-j4` if RAM or
disk I/O is tight. `-c` fetches only each project's manifest-selected branch,
without fetching every other branch. This saves transfer and storage while
preserving history on the selected branch. If sync is interrupted, rerun the
same command; do not add `--force-sync` just to resume. Keep several hundred
GiB free for the checked-out source tree and build output.

For a build-only checkout where minimizing Git history matters more than
history-based development, a shallow clone can save additional storage. Start
with this instead of the full-history `repo init` above:

```bash
repo init --depth=1 -u git@github.com:SonicBSV/manifest.git -b alpha-13 \
  -g default,platform-linux,pdk-cw-fs,pdk-fs
repo sync -c -j8 --no-tags
```

`--depth=1` limits downloaded commit history and `--no-tags` skips tag refs;
the checked-out source files still take substantial space. Avoid shallow mode
if you need older commits for `git log`, rebasing, cherry-picking, or scripts
that depend on repository history.

A local repo mirror can avoid downloading objects again for repeated builds or
multiple worktrees, but it requires extra disk space and does not speed up the
first download. Skip it for a single checkout on a disk-limited machine. If you
have the space and need a mirror, use a local SSD/NVMe:

```bash
mkdir -p /mnt/storage/android-mirror
cd /mnt/storage/android-mirror
repo init --mirror -u git@github.com:SonicBSV/manifest.git -b alpha-13
repo sync -j8
```

Then initialize a working tree that reuses the mirror:

```bash
mkdir -p "$HOME/Android/AlphaDroid-T"
cd "$HOME/Android/AlphaDroid-T"
repo init -u git@github.com:SonicBSV/manifest.git -b alpha-13 \
  --reference=/mnt/storage/android-mirror
repo sync -c -j8 --no-tags
```

Use an SSD/NVMe rather than a network-mounted source tree. `ccache` speeds up
rebuilds, not repo downloads; cap it to fit your disk budget:

```bash
export USE_CCACHE=1
export CCACHE_DIR="$HOME/.cache/ccache"
ccache -M 20G
```

### Sync troubleshooting

- The `repo sync -ccd /path/to/tree` form is not a way to select the workspace;
  `-ccd` is parsed as options and the path may be treated as a project name.
  `cd` to the workspace root first, then run `repo sync -c -j8`.
- A notice that a newer `repo` launcher is available is informational. Update a
  distro-managed launcher through `pacman`; do not try to overwrite
  `/usr/bin/repo` manually.
- For `hooks is different` or `unsupported checkout state`, inspect the affected
  project with `git -C <path> status --short` and preserve/backup any local
  changes first. `repo sync --force-sync` can replace project Git metadata;
  never run it across the whole tree blindly, and do not force-sync the device,
  kernel, or vendor worktrees while they contain local work.
- If a project reports that `refs/heads/alpha-13-extended` is missing, verify
  the corresponding SonicBSV fork and branch, then sync again after the manifest
  points to the correct repository name.
