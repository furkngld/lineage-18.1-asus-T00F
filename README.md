# LineageOS 18.1 (Android 11) for ASUS Zenfone 5 (T00F / T00J)

![Android 11](https://img.shields.io/badge/Android-11%20(R)-3DDC84?style=flat-square&logo=android&logoColor=white)
![LineageOS 18.1](https://img.shields.io/badge/LineageOS-18.1-167C80?style=flat-square)
![SELinux Enforcing](https://img.shields.io/badge/SELinux-Enforcing-brightgreen?style=flat-square)
![Kernel 3.10.107](https://img.shields.io/badge/Kernel-3.10.107-blue?style=flat-square&logo=linux&logoColor=white)
![Devices](https://img.shields.io/badge/Devices-T00F%20%7C%20T00J-orange?style=flat-square)
![Maintainer](https://img.shields.io/badge/Maintainer-furkngld-purple?style=flat-square)

Unified **LineageOS 18.1 (Android 11)** device tree, Linux `3.10.107` Clovertrail+ kernel, proprietary vendor blobs, Intel Houdini ARMv7 translation layer, and AOSP/LineageOS source patches for the **ASUS Zenfone 5 (`T00F` / `A500CG` & `T00J` / `A501CG`)**.

---

## Supported Variants (Unified Build)

Both `T00F` (`A500CG`) and `T00J` (`A501CG`) share the same Intel Clovertrail+ (`redhookbay`) mainboard, kernel, modem, display, audio codec, and wireless hardware, and use a **single unified flashable ZIP**. At early boot, `libinit_ctp` reads the hardware SFI `project_id` (`/sys/module/intel_mid_sfi/parameters/project_id`) and sets the accurate model name automatically:

| Model | ASUS Code | SFI `PROJ_ID` | Reported Model | Status |
| --- | --- | --- | --- | --- |
| **ASUS Zenfone 5 (`T00F`)** | `A500CG` | `0x0`, `0x1` | `ASUS Zenfone 5 (T00F)` | Supported |
| **ASUS Zenfone 5 (`T00J`)** | `A501CG` | `0x2`, `0x3`, `0x4` | `ASUS Zenfone 5 (T00J)` | Supported & Hardware-Verified |

> TWRP OTA asserts accept `T00F`, `T00F1`, `T00J`, `T00J1`, `ASUS_T00F`, `ASUS_T00J`, `a500cg`, and `a501cg` out of the box.

---

## Device Specifications

| Component | Details |
| --- | --- |
| **SoC** | Intel Atom Z2560 / Z2580 (Clovertrail+, Saltwell, 2 cores / 4 SMT threads, x86 `SSSE3`) |
| **GPU** | PowerVR SGX544MP2 (DDK `1.12@3197934`, OpenGL ES 2.0) |
| **Memory** | 2 GB LPDDR2 + 1 GB LZ4 ZRAM (4 parallel compression streams) |
| **Display** | 5.0" 720 x 1280 IPS LCD (`hx8394` MIPI-DSI), 60 Hz |
| **Touchscreen** | Synaptics DSX (`synaptics_dsx`) with Double-Tap-to-Wake (DT2W) |
| **Audio** | Intel SST + Realtek RT5647 (`cloverview_audio`) |
| **Connectivity** | Broadcom BCM43362 Wi-Fi (2.4 GHz) + BCM2076B1 Bluetooth / FM Radio / GPS |
| **Kernel** | Linux `3.10.107` (`i686` SMP PREEMPT, `CONFIG_HZ_100=y`, Intel OSIP boot image) |
| **Security** | **SELinux Enforcing** |

---

## What Works

- **SELinux Enforcing:** Full enforcing SELinux policy with clean device-specific contexts for watchdog, backlight, GPU, Bluetooth/FM/GPS HCI sockets, Wi-Fi, touchscreen, and storage.
- **Display, UI & PowerVR SGX544MP2 Graphics:** Hardware-accelerated OpenGL ES 2.0 composition via `hwcomposer.clovertrail` (`HWC2On1Adapter`), tuned `/system/etc/powervr.ini`, optimized SurfaceFlinger VSync phase offsets, fixed video overlay color/flicker issues, and tuned `libhwui` for smooth scrolling and first-frame responsiveness.
- **Hardware-Accelerated WebView (GLES 2.0):** In-tree `patch_webview_gles2.py` patches AOSP WebView for PowerVR SGX544MP2 GLES 2.0 compatibility so browsers and in-app webviews render smoothly without falling back to software rasterization.
- **Touchscreen & DT2W:** Full Synaptics DSX touch support plus Double-Tap-to-Wake integrated with PowerHAL.
- **Audio & Wired Headset:** Speaker, earpiece, microphone, Bluetooth audio, and RT5647 headset jack detection.
- **FM Radio (No Bluetooth Toggle Required):** Custom on-demand Broadcom BCM2076B1 FM HCI multiplexer (`FmHciServer`) inside the binderized Bluetooth HAL (`hwbinder`), working independently of Bluetooth with live notification frequency updates.
- **GPS & A-GPS:** Broadcom BCM2076B1 `GpsHciServer` + `gpsd` + Broadcom LTO2 PSDS servers (`gllto.glpals.com`) + Google SUPL (`supl.google.com:7276`) configured in `/etc/gps_debug.conf` & `/etc/gps.xml`.
- **Wi-Fi, Bluetooth, RIL, Sensors & Camera:** Broadcom `bcmdhd` with Android 11 `SETSUSPENDMODE` RX filtering and DTIM skip, binderized `android.hardware.bluetooth@1.0-service`, telephony/mobile data, sensors, and Snap camera.
- **Hardware & Modern Video Decode:** Intel `VXD392` VA-API/OMX hardware decoding (`H.264/AVC`, `MPEG-4`, `H.263`, `VC-1`) plus Codec2 multi-threaded `SSSE3` `VP9` & `AV1` decoding with GPU YUV composition.
- **ARMv7 App Compatibility (Intel Houdini 6.1.2):** Full Android 11 `libnativebridge` v2->v6 adapter (`binfmt_misc`, uncompressed APK `.so` extraction, automatic `LIBC_N..R` symbol-version patching, dynamic `esolib` library path resolution, Houdini-safe `dlopen` flag sanitization, and Bionic `dso_handle` thread-local destructor compatibility).
- **SIM-less Automatic Time Zone & 2026 Timezone Data:** Network IP geolocation timezone fallback (works without a SIM card when connected to Wi-Fi) + updated IANA **`tzdata2026f`**.
- **Clean `S5` Power-Off & `S0i3` Deep Standby:** Secondary CPU offline (`mwait_play_dead`), Clovertrail+ PMU `S5` + C6 `MWAIT`, SCU watchdog `COLD_OFF` coordination, and native `menu` `cpuidle` governor preserving deep `S0i3` sleep.

---

## Known Issues & Hardware Limitations

- **VoLTE / IMS:** Not supported by the Intel Clovertrail+ modem/RIL stack.
- **5 GHz Wi-Fi:** Hardware limitation — the Broadcom `BCM43362` chip supports 2.4 GHz (`802.11b/g/n`) only.
- **GPU Clock (400 MHz):** `gburst` 533 MHz boost is not fused on Atom Z2560 silicon (`PWRGT_STS_BURST_SUPPORT_PRESENT_BIT` absent).
- **VP9 / AV1 Decode:** Atom Z2560 `VXD392` hardware video decoder supports `H.264/AVC`, `MPEG-4`, `H.263`, and `VC-1`; `VP9` and `AV1` run via tuned multi-threaded `SSSE3` software decoders.
- **ARMv7 Translation Scope:** Intel Houdini `6.1.2` translates 32-bit `armeabi-v7a` binaries on a Marshmallow-era guest runtime; apps requiring 64-bit-only (`arm64-v8a`) binaries or newer Android 12+ NDK-only symbols may not be compatible.

---

## Flashing Instructions

> **Important:** The ASUS Zenfone 5 uses an **Intel OSIP** `boot.img`. Always flash the full ROM ZIP through **TWRP** — never flash a raw `boot.img` with `dd`.

### Clean Install (Recommended for First Flash)
1. Boot into **TWRP Recovery** (unlocked bootloader required).
2. Create a full backup of your current ROM (optional but recommended).
3. Go to **Wipe -> Advanced Wipe** and wipe **Dalvik / ART Cache, Cache, System, Data**.
4. Flash **`lineage-18.1-*-UNOFFICIAL-T00F.zip`** from internal storage, SD card, or `adb sideload`.
5. *(Optional)* Flash your preferred **x86** GApps / microG package.
6. Reboot to System (first boot takes ~2–3 minutes).

### Dirty Flash (Updating from a Previous Build of This ROM)
1. Boot into **TWRP Recovery**.
2. Flash the new **`lineage-18.1-*-UNOFFICIAL-T00F.zip`**.
3. Wipe **Dalvik / ART Cache** and **Cache**.
4. Reboot to System.

---

## Key Technical Highlights

- **Graphics & Compositor:** Custom `/system/etc/powervr.ini` (`ParamBufferSize=8MB`, `MaxParamBufferSize=32MB`, `PDSFragBufferSize=200KB`), `SYS_SGX_ACTIVE_POWER_LATENCY_MS=25ms`, tuned SurfaceFlinger phase offsets, `IMapper@2.x`/`IAllocator@2.x` fast paths, `libhwui` PowerVR DDK 1.12 fixes, `mallopt(M_DECAY_TIME, 1)` in compositor/media daemons, and GLES 2.0 WebView patching.
- **CPU, Scheduler & Memory:** `CONFIG_CPUSETS=y` with SMT-aware cpusets (`0-3` foreground/top-app, `0-1` system-background, `0` background), 4-OPP `interactive` governor tuning (`800/933/1333/1600 MHz`), 4-stream parallel LZ4 ZRAM (`swappiness=100`, `page-cluster=0`), `deadline` I/O scheduler, and `westwood` TCP congestion control.
- **Power Management & Clean Shutdown:** `intel_scu_watchdog` `shutdown_ongoing` SELinux labeling + `reset_on_release` protection + `COLD_OFF` coordination, `disable_nonboot_cpus()` before `pm_power_off_prepare()`, `wbinvd()` + `MWAIT(C6, ECX=0)` S5 entry, `bcmdhd` Android 11 `SETSUSPENDMODE`, `intel_mid_vibra` PCI `D0i3`, and reduced `ug31xx` fuel-gauge wakelock hold time.
- **Native Bridge & Bionic Compatibility:** ART `libnativebridge` v2->v6 shim with dynamic `esolib` path tracking, automatic `LIBC_<API>` symbol-version rewriting, Houdini-safe `RTLD_GLOBAL` flag filtering, and safe `dso_handle` handling in `bionic/linker` for ARMv7 C++11 `thread_local` destructors.

---

## Repository Layout

```text
.
├── .github/workflows/
│   └── release.yml         # Automated LineageOS 18.1 ROM ZIP build & GitHub Release workflow
├── device/asus/T00F/       # Unified T00F/T00J device tree, overlays, init, PowerHAL, sepolicy, WebView GLES2 patcher
├── kernel/asus/T00F/       # Linux 3.10.107 Clovertrail+ kernel source (lineage_T00F_defconfig)
├── vendor/asus/T00F/       # Proprietary ASUS/Intel blobs & shims
├── vendor/intel/houdini/   # Intel Houdini 6.1.2 ARMv7 translation blobs & patched libhoudini.so
├── patches/                # Patches for AOSP / LineageOS 18.1 core repositories
└── scripts/
    ├── apply-patches.sh    # Applies patches/*.patch cleanly to a LineageOS 18.1 source tree
    ├── build18.sh          # Portable incremental build wrapper (mka bacon)
    └── env.sh              # Portable build environment helper (ccache)
```

---

## Building From Source

1. **Initialize and sync LineageOS 18.1:**
   ```bash
   mkdir -p lineage-18.1 && cd lineage-18.1
   repo init --depth=1 -u https://github.com/LineageOS/android.git -b lineage-18.1
   repo sync -c --no-tags --no-clone-bundle -j$(nproc)
   ```

2. **Clone this repository and copy trees into place:**
   ```bash
   git clone https://github.com/furkngld/lineage-18.1-asus-T00F.git
   mkdir -p lineage-18.1/device/asus lineage-18.1/kernel/asus lineage-18.1/vendor/asus lineage-18.1/vendor/intel
   cp -a lineage-18.1-asus-T00F/device/asus/T00F lineage-18.1/device/asus/
   cp -a lineage-18.1-asus-T00F/kernel/asus/T00F lineage-18.1/kernel/asus/
   cp -a lineage-18.1-asus-T00F/vendor/asus/T00F lineage-18.1/vendor/asus/
   cp -a lineage-18.1-asus-T00F/vendor/intel/houdini lineage-18.1/vendor/intel/
   ```

3. **Apply AOSP / LineageOS patches:**
   ```bash
   bash lineage-18.1-asus-T00F/scripts/apply-patches.sh lineage-18.1
   ```
   *(Optional: to regenerate `tzdata2026f` binaries, place `tzdata2026f.tar.gz` in `system/timezone/input_data/iana/original/` and run `LC_ALL=C python3 system/timezone/update-tzdata.py` after `lunch lineage_T00F-userdebug`.)*

4. **Build the flashable ROM ZIP:**
   ```bash
   LINEAGE_DIR="$PWD/lineage-18.1" bash lineage-18.1-asus-T00F/scripts/build18.sh
   ```
   The flashable ZIP will be generated at:
   `lineage-18.1/out/target/product/T00F/lineage-18.1-*-UNOFFICIAL-T00F.zip`

---

## Automated GitHub Releases

This repository includes [`.github/workflows/release.yml`](.github/workflows/release.yml) to automatically build and publish a GitHub Release with the flashable ROM ZIP, SHA-256 checksum, and `boot.img`:

- **Automatic trigger:** Push any version tag matching `v*` (e.g. `git tag v18.1-20261213 && git push origin v18.1-20261213`).
- **Manual trigger:** Go to **Actions -> Build & Auto-Release LineageOS 18.1 ROM ZIP (T00F / T00J) -> Run workflow**.
- **Runner Note:** Building LineageOS 18.1 from source requires ~120+ GB disk space and substantial CPU/RAM, which exceeds standard free GitHub-hosted runner limits (72 GB disk / 6 h timeout). A **`self-hosted` Linux runner** (default in the workflow, with persistent source + `ccache` reuse) is recommended for automated releases.

---

## Build Safety Invariants

- **`/system` Partition Budget:** Keep `WITH_DEXPREOPT=false` (default in `BoardConfig.mk`) so `system.img` fits inside the `322,304` 4K-block (`~1.23 GiB`) `/system` partition.
- **3.10 Kernel Boot Safety:** Keep `CONFIG_HZ_100=y`, `CONFIG_FRAME_POINTER=y`, `CONFIG_PROFILING=y`, `CONFIG_OPROFILE=y`, `CONFIG_KPROBES=y`, and `CONFIG_DEFAULT_IOSCHED="noop"` in `lineage_T00F_defconfig` for reliable Clovertrail+ early boot.

---

## Credits & Acknowledgements

- **LineageOS Team & AOSP** for the Android 11 / LineageOS 18.1 base
- **ASUS Zenfone 5 (T00F / T00J) Community** (`dgadelha`, `tank0412`, `knone`, `VTEK-TEAM`, MontanaRom) for foundational Clovertrail+ kernel, device, and GPS/FM bringup work
- **rINanDO (`galaxys2-patches`)** for legacy-device SurfaceFlinger/SystemUI memory and UI smoothness inspirations
- **Maintainer:** [@furkngld](https://github.com/furkngld)
