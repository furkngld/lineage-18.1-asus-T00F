# LineageOS 18.1 (Android 11) for ASUS Zenfone 5 (T00F / A500CG)

Unified device tree, Linux 3.10 Clovertrail kernel, proprietary vendor blobs, and AOSP/LineageOS source patches for bringing up **LineageOS 18.1 (Android 11)** on the **ASUS Zenfone 5 (`T00F` / `A500CG` / `redhookbay`)**.

---

## Device Specifications

| Component | Details |
| --- | --- |
| **SoC** | Intel Atom Z2560 @ 1.60 GHz (Clovertrail+, Saltwell, 2 cores / 4 SMT threads, x86 SSSE3) |
| **GPU** | PowerVR SGX544MP2 (DDK `1.12@3197934`, OpenGL ES 2.0) |
| **Memory** | 2 GB LPDDR2 + 1 GB LZ4 ZRAM (4 compression streams) |
| **Display** | 720 x 1280 IPS LCD (`hx8394` MIPI-DSI), 60 Hz |
| **Touchscreen** | Synaptics DSX (`synaptics_dsx`) |
| **Audio** | Intel SST + Realtek RT5647 (`cloverview_audio`) |
| **Wi-Fi / BT / FM** | Broadcom BCM43362 (`bcmdhd`) / BCM2076B1 |
| **Kernel** | Linux `3.10.107` (`i686` SMP PREEMPT, `CONFIG_HZ_100=y`, Intel OSIP boot image) |

---

## What Works

- **Display & Graphics:** Hardware-accelerated OpenGL ES 2.0 UI composition via `hwcomposer.clovertrail` (`HWC2On1Adapter`) + tuned SurfaceFlinger phase offsets and PowerVR `/etc/powervr.ini` buffers
- **Touchscreen & DT2W:** Synaptics DSX touch + Double-Tap-to-Wake (`screen_interactive` sysfs integration via PowerHAL)
- **Audio & Wired Headset:** Speaker, earpiece, mic, Bluetooth audio, and RT5647 codec jack detection (`CTP_BTN_GPIO` / `CODEC_INT_N`)
- **FM Radio (No Bluetooth Toggle Required):** Broadcom BCM2076B1 on-demand FM HCI multiplexer (`fm_hci_server`) in Bluetooth HAL, working independently without turning on Bluetooth, with live notification frequency updates
- **Wi-Fi, RIL, GPS, Sensors, Camera & Video Decode/Encode:** Intel VA-API / OMX IL (`H.264/AVC`, `MPEG-4`, `H.263`, `VC-1`) via `msvdx` / `topaz` with `libshim_wrs` (`0x100` hardware rank), plus Codec2 (`debug.stagefright.ccodec=4`, `0x200` software rank) SSSE3 multi-threaded `libaom` AV1 (`AV1D_SET_ROW_MT`) and `libvpx` VP9 (`VP9D_SET_ROW_MT`, `VP9D_SET_LOOP_FILTER_OPT`) with GPU/HWC YUV composition
- **ARMv7 App Translation (Intel Houdini):** ART `libnativebridge` v2->v6 adapter supporting Houdini `6.1.2d_x.48748` (`binfmt_misc`, uncompressed `STORED` APK `.so` extraction, `EM_ARM` `DT_NEEDED` preloading, and namespace path isolation; requires `vendor/intel/houdini`)
- **Power Management, Clean Power-Off & Standby (`S0i3` / `D0i3`):** Proper `early_suspend` OSPM island gating for SGX/Display/Video islands, Android 11 `bcmdhd` `SETSUSPENDMODE` packet filtering + `bcn_li_dtim=3`, and clean `S5` shutdown (secondary CPU offline, Clovertrail+ PMU `S5` entry, OSIP/SCU watchdog shutdown guards)

---

## Not Working / Known Issues

- **SELinux:** Currently running in `permissive` mode (`androidboot.selinux=permissive`).
- **VoLTE / IMS:** Not supported on this platform/modem.
- **5 GHz Wi-Fi:** Hardware (`BCM43362`) is 2.4 GHz only (`config_wifi_dual_band_support=false`).
- **GPU `gburst` 533 MHz Boost:** Not fused on Atom Z2560 silicon (`PWRGT_STS_BURST_SUPPORT_PRESENT_BIT` absent; GPU runs at 400 MHz).
- **No Fixed-Function VP9/AV1 Decode Silicon:** Atom Z2560 `VXD392` hardware decode covers `H.264/AVC`, `MPEG-4`, `H.263`, and `VC-1` only, and SGX544MP2 is OpenGL ES 2.0 only (no compute shaders); VP9 and AV1 therefore run via tuned SSSE3 CPU decoding + GPU YUV->RGB composition.
- **Modern ARMv7-Only Apps on Houdini 6.1.2:** Houdini `6.1.2d_x.48748` guest libc lacks newer Android NDK symbols (e.g., `__sF`) required by some recent ARMv7-only APKs.

---

## Planned

- **SELinux Enforcing:** Resolve remaining legacy HAL/vendor denials and switch to `enforcing`.
- **UI & Compositor Polish:** Further reduce remaining SurfaceFlinger/SystemUI frame jank and app launch latency.
- **Standby & Battery Tuning:** Long-term `S0i3` residency profiling and kernel wakelock reductions.
- **OTA / Prebuilt Releases:** Clean tagged builds and release notes once daily-driver stability is finalized.

---

## Key Port Highlights & Optimizations

- **SGX544MP2 & SurfaceFlinger Pipeline Tuning**
  - Custom `/system/etc/powervr.ini` (`ParamBufferSize=8MB`, `MaxParamBufferSize=32MB`, `PDSFragBufferSize=200KB`, enlarged vertex/index/ghosted BO limits) to eliminate mid-frame parameter buffer flushes
  - `SYS_SGX_ACTIVE_POWER_LATENCY_MS` raised from `2 ms` to `25 ms` in `sysconfig.c` so the GPU and GL3 cache stay warm across consecutive 60 Hz frames while still entering `D0i3` when idle
  - SurfaceFlinger VSync phase offsets (`2.0 ms` SF / `2.0 ms` early-GL / `1.0 ms` app -> `14.67 ms` SF work budget), `debug.sf.enable_gl_backpressure=0`, `debug.sf.latch_unsignaled=1`, `max_frame_buffer_acquired_buffers=3`, and `use_context_priority=true`
  - `GraphicBufferMapper` & `GraphicBufferAllocator` `IMapper@2.x` / `IAllocator@2.x` fast-paths (`ro.hardware.gralloc.mapper_version=2`) to skip cold-start `@4.0`/`@3.0` HAL probes, plus `GLESRenderEngine` `CLEAN_ALL` `glFlush()` and `HardwareBitmapUploader` CPU-lock stride-aligned uploads fixing post-reboot striped Recents thumbnails on PowerVR DDK 1.12
  - HWUI flags for DDK 1.12 (`disable_hardware_bitmaps=true`, `use_partial_updates=true`, `render_dirty_regions=true`, `use_buffer_age=false`), `ro.display.disable_color_fade=true` (eliminating the PowerVR DDK 1.12 ~550 ms blank black screen on screen-off/power-off), `ColorFade` EGL surface destroy-after-detach fix, and `0.5x` snappy transitions
  - Allocator & SystemUI smoothness patches (inspired by `rINanDO/galaxys2-patches`): `mallopt(M_DECAY_TIME, 1)` in `SurfaceFlinger`, `mediaswcodec`, and `media.codec`; 10 s deferred `TRIM_MEMORY_UI_HIDDEN` on notification shade collapse (`StatusBar.java`); and width-preserving relayout skip in `Clock.java`
- **CPU, Scheduler & Memory**
  - `CONFIG_CPUSETS=y` + SMT-aware cpusets (`top-app`/`foreground`: `0-3`, `system-background`: `0-1`, `background`/`restricted`: `0`) with `CAP_SYS_NICE` cgroup attach support in `kernel/cgroup.c` and `cgroup.procs` `system:system 0664` permissions so `libprocessgroup` migrates launching apps cleanly without `EACCES` overhead
  - 4-OPP `interactive` governor tuning (`800/933/1333/1600 MHz`, `go_hispeed_load=85`, `timer_rate=20000`, `boostpulse_duration=600000` for app launches, `touchboost_freq=1333000` / `touchboostpulse_duration=120000` for efficient 60 fps touch/scroll) and `800 MHz` screen-off cap in PowerHAL
  - 4-stream parallel LZ4 ZRAM (`max_comp_streams=4`, `page-cluster=0`, `swappiness=100`)
  - `deadline` I/O scheduler (`read_ahead_kb=256`), `westwood` TCP congestion control, `tcp_fastopen=3`, and unused `CONFIG_SCHEDSTATS` disabled
- **VP9 / AV1 Media Pipeline & Houdini Native Bridge**
  - Enabled Codec2 alongside Intel OMX (`debug.stagefright.ccodec=4`, `build/soong/apex/apex.go` including `libaom` + `libcodec2_soft_av1dec_aom`) with `/dev/ashmem` fallback in `C2AllocatorIon` (for 3.10 kernels without `/dev/ion`), `OMXNodeInstance` non-fatal fence-timeout handling for HWC 1.3, and `AV1D_SET_ROW_MT` / `VP9D_SET_ROW_MT` / `VP9D_SET_LOOP_FILTER_OPT` compiled cleanly for x86 `SSSE3`-only Atom Z2560
  - Fixed ART `libnativebridge` `NativeBridgeV2Callbacks` struct truncation, namespace path lookup, uncompressed APK `.so` extraction, ARM `DT_NEEDED` preloading, `ro.dalvik.vm.isa.arm=x86` dexopt mapping, and `libhoudini.so` `.gnu.version_r` `LIBC_N` `vna_hash` (`0x050d693e`) so Zygote loads Houdini v2 cleanly on Android 11
- **Clean `S5` Power-Off**
  - `kernel_power_off()` non-boot CPU offlining, Clovertrail+ `pmu_power_off()` PMU `S5` entry + `mwait(C6_HINT)`, `intel_mid_osip` MSIC `0x19` guard, `intel_scu_watchdog` shutdown flag, and `init.common.rc` `on shutdown` handling so power-off halts cleanly instead of rebooting
- **Battery Optimization Without Performance Loss**
  - Native Clovertrail+ `menu` `cpuidle` governor (`CONFIG_CPU_IDLE_GOV_MENU=y`, `menu_hrtimer` + `predicted_time`) preserving full `ATM-C6` / `ATM-S0i1` / `ATM-S0i3` deep sleep residency
  - Fixed `intel_mid_vibra` PCI runtime PM (`pm_runtime_put_sync` / `D0i3` when idle) and cut `ug31xx` fuel-gauge wakelock hold timeout from `1000 ms` to `200 ms`
  - `bcmdhd` `-DDHD_USE_EARLYSUSPEND` removed so Android 11 `wpa_supplicant` `SETSUSPENDMODE 1/0` activates BCM43362 RX packet filtering and DTIM skip on screen-off
  - `S0i3` / `D0i3` display & GFX island gating via PowerHAL -> `/sys/devices/pci0000:00/0000:00:02.0/early_suspend`
  - Idle Wi-Fi scan interval tuned to `60s`
- **Up-to-Date 2026 Timezone Data**
  - Updated to IANA **`tzdata2026f`** (`004.001|2026f|001`)

---

## Repository Layout

```text
.
├── device/asus/T00F/       # Device tree, overlays, init scripts, PowerHAL, sepolicy
├── kernel/asus/T00F/       # Linux 3.10.107 Clovertrail kernel source (lineage_T00F_defconfig)
├── vendor/asus/T00F/       # Proprietary blobs & shims (T00F-vendor-blobs.mk)
├── patches/                # Patches for AOSP / LineageOS 18.1 core repositories
└── scripts/
    ├── apply-patches.sh    # Applies patches/*.patch to a LineageOS 18.1 source tree
    ├── build18.sh          # Incremental build wrapper (mka bacon)
    └── env.sh              # Build environment variables (ccache / JDK)
```

---

## Building From Source

1. **Sync LineageOS 18.1:**
   ```bash
   mkdir -p lineage-18.1 && cd lineage-18.1
   repo init -u https://github.com/LineageOS/android.git -b lineage-18.1
   repo sync -c --no-tags --no-clone-bundle -j$(nproc)
   ```

2. **Clone this repository and copy trees into place:**
   ```bash
   git clone https://github.com/furkngld/lineage-18.1-asus-T00F.git
   cp -a lineage-18.1-asus-T00F/device/asus/T00F lineage-18.1/device/asus/
   cp -a lineage-18.1-asus-T00F/kernel/asus/T00F lineage-18.1/kernel/asus/
   cp -a lineage-18.1-asus-T00F/vendor/asus/T00F lineage-18.1/vendor/asus/
   ```

3. **Apply AOSP/LineageOS patches:**
   ```bash
   bash lineage-18.1-asus-T00F/scripts/apply-patches.sh lineage-18.1
   ```
   *(Optional: to regenerate `tzdata2026f` binaries, place `tzdata2026f.tar.gz` in `system/timezone/input_data/iana/original/` and run `LC_ALL=C python3 system/timezone/update-tzdata.py` after `lunch lineage_T00F-userdebug`.)*

4. **Build:**
   ```bash
   cd lineage-18.1
   source build/envsetup.sh
   lunch lineage_T00F-userdebug
   mka bacon -j4
   ```

---

## Important Notes

- **Intel OSIP Boot Image:** `T00F` uses an Intel OSIP `boot.img` (`mkbootimg-wrap`). Always flash via **TWRP** (`lineage-18.1-*-UNOFFICIAL-T00F.zip`) or proper OSIP tooling — never `dd` a raw `boot.img`.
- **`/system` Partition Budget:** Keep `WITH_DEXPREOPT=false` (default in `BoardConfig.mk`) so `system.img` stays within the `322,304` 4K-block (`~1.23 GiB`) partition limit.
- **3.10 Kernel Stability:** Keep `CONFIG_HZ_100=y`, `CONFIG_FRAME_POINTER=y`, `CONFIG_PROFILING=y`, `CONFIG_OPROFILE=y`, `CONFIG_KPROBES=y`, and `CONFIG_DEFAULT_IOSCHED="noop"` in `lineage_T00F_defconfig` for reliable early boot on Clovertrail+.
