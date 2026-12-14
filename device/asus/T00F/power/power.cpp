/*
 * Copyright (c) 2015 The CyanogenMod Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <utils/SystemClock.h>
#include <hardware/power.h>
#include <hardware/hardware.h>

#define LOG_TAG "PowerHAL"
#include <utils/Log.h>

#define TOTAL_CPUS 4
#define POWERSAVE_MIN_FREQ 800000
#define POWERSAVE_MAX_FREQ 933000
#define BIAS_PERF_MIN_FREQ 1333000
#define NORMAL_MAX_FREQ 1600000
#define SCREEN_OFF_TARGET_MAX_FREQ 1333000
#define BOOSTPULSE_PATH "/sys/devices/system/cpu/cpufreq/interactive/boostpulse"
#define TOUCHBOOSTPULSE_PATH "/sys/devices/system/cpu/cpufreq/interactive/touchboostpulse"
#define INTERACTIVE_HISPEED_PATH "/sys/devices/system/cpu/cpufreq/interactive/hispeed_freq"
#define INTERACTIVE_GO_HISPEED_PATH "/sys/devices/system/cpu/cpufreq/interactive/go_hispeed_load"
#define INTERACTIVE_TOUCHBOOST_FREQ_PATH "/sys/devices/system/cpu/cpufreq/interactive/touchboost_freq"
#define INTERACTIVE_TOUCHBOOST_DUR_PATH "/sys/devices/system/cpu/cpufreq/interactive/touchboostpulse_duration"
#define INTERACTIVE_BOOST_DUR_PATH "/sys/devices/system/cpu/cpufreq/interactive/boostpulse_duration"
#define GPU_COOLING_STATE_PATH "/sys/devices/virtual/thermal/cooling_device0/cur_state"
#define TZ_SKIN0_PATH "/sys/devices/virtual/thermal/thermal_zone0/temp"
#define TZ_SKIN1_PATH "/sys/devices/virtual/thermal/thermal_zone1/temp"
#define TZ_DIE_PATH   "/sys/devices/virtual/thermal/thermal_zone2/temp"
#define TZ_BATT_PATH  "/sys/devices/virtual/thermal/thermal_zone4/temp"

static pthread_mutex_t profile_lock = PTHREAD_MUTEX_INITIALIZER;
static int thermal_level = 0;
static bool thermal_thread_started = false;

enum {
    PROFILE_POWER_SAVE = 0,
    PROFILE_BALANCED,
    PROFILE_HIGH_PERFORMANCE,
    PROFILE_BIAS_POWER,
    PROFILE_BIAS_PERFORMANCE,
    PROFILE_MAX
};

static int current_power_profile = PROFILE_BALANCED;
static bool interactive = true;

static char *cpu_path_min[] = {
    (char *)"/sys/devices/system/cpu/cpu0/cpufreq/scaling_min_freq",
    (char *)"/sys/devices/system/cpu/cpu1/cpufreq/scaling_min_freq",
    (char *)"/sys/devices/system/cpu/cpu2/cpufreq/scaling_min_freq",
    (char *)"/sys/devices/system/cpu/cpu3/cpufreq/scaling_min_freq",
};

static char *cpu_path_max[] = {
    (char *)"/sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq",
    (char *)"/sys/devices/system/cpu/cpu1/cpufreq/scaling_max_freq",
    (char *)"/sys/devices/system/cpu/cpu2/cpufreq/scaling_max_freq",
    (char *)"/sys/devices/system/cpu/cpu3/cpufreq/scaling_max_freq",
};

#define CPU0_AVAILABLE_FREQS \
    "/sys/devices/system/cpu/cpu0/cpufreq/scaling_available_frequencies"

struct local_power_module {
    struct power_module base;
};

#define BUF_SIZE 80

static int sysfs_read(const char *path, char buf[BUF_SIZE]) {
    int len;
    int fd = open(path, O_RDONLY);

    if (fd < 0) {
        strerror_r(errno, buf, sizeof(buf));
        ALOGE("Error opening %s: %s\n", path, buf);
        return fd;
    }

    len = read(fd, buf, BUF_SIZE-1);
    if (len < 0) {
        strerror_r(errno, buf, sizeof(buf));
        ALOGE("Error read from %s: %s\n", path, buf);
    } else {
        buf[len] = '\0';
    }

    close(fd);
    return len;
}

static void sysfs_write(const char *path, const char *const s) {
    char buf[BUF_SIZE];
    int len;
    int fd = open(path, O_WRONLY);

    if (fd < 0) {
        strerror_r(errno, buf, sizeof(buf));
        ALOGE("Error opening %s: %s\n", path, buf);
        return;
    }

    len = write(fd, s, strlen(s));
    if (len < 0) {
        strerror_r(errno, buf, sizeof(buf));
        ALOGE("Error writing to %s: %s\n", path, buf);
    }

    close(fd);
}

static void sysfs_write_int(char *path, int value)
{
    char buf[80];
    snprintf(buf, 80, "%d", value);
    return sysfs_write(path, buf);
}

static void set_min_freq(int freq) {
    for (int cpu = 0; cpu < TOTAL_CPUS; cpu++)
	sysfs_write_int(cpu_path_min[cpu], freq);
}

static void set_max_freq(int freq) {
    for (int cpu = 0; cpu < TOTAL_CPUS; cpu++)
        sysfs_write_int(cpu_path_max[cpu], freq);
}

/*
 * The available OPPs are supplied by SFI and differ between the Z2560 and
 * Z2580.  Do not hard-code a frequency that may not exist on one variant.
 */
static bool get_screen_off_limits(int *min_freq, int *max_freq)
{
    char buf[BUF_SIZE];
    char *save_ptr = NULL;
    char *token;
    int lowest_freq = INT_MAX;
    int capped_freq = 0;

    if (sysfs_read(CPU0_AVAILABLE_FREQS, buf) < 0)
        return false;

    for (token = strtok_r(buf, " \n", &save_ptr); token != NULL;
            token = strtok_r(NULL, " \n", &save_ptr)) {
        char *end_ptr = NULL;
        long freq = strtol(token, &end_ptr, 10);

        if (*token == '\0' || *end_ptr != '\0' || freq <= 0 || freq > INT_MAX)
            continue;

        if (freq < lowest_freq)
            lowest_freq = freq;
        if (freq <= SCREEN_OFF_TARGET_MAX_FREQ && freq > capped_freq)
            capped_freq = freq;
    }

    if (lowest_freq == INT_MAX)
        return false;

    *min_freq = lowest_freq;
    *max_freq = capped_freq ? capped_freq : lowest_freq;
    return true;
}

static void get_profile_limits(int profile, int *min_freq, int *max_freq)
{
    *min_freq = POWERSAVE_MIN_FREQ;
    *max_freq = NORMAL_MAX_FREQ;

    switch (profile) {
    case PROFILE_HIGH_PERFORMANCE:
        *min_freq = NORMAL_MAX_FREQ;
        *max_freq = NORMAL_MAX_FREQ;
        break;
    case PROFILE_BIAS_PERFORMANCE:
        *min_freq = BIAS_PERF_MIN_FREQ;
        *max_freq = NORMAL_MAX_FREQ;
        break;
    case PROFILE_BIAS_POWER:
    case PROFILE_POWER_SAVE:
        *max_freq = POWERSAVE_MAX_FREQ;
        break;
    default:
        break;
    }
}

static int get_thermal_cpu_max_freq(int level)
{
    switch (level) {
    case 4:
        return POWERSAVE_MIN_FREQ;   /* 800 MHz: emergency */
    case 3:
        return POWERSAVE_MAX_FREQ;   /* 933 MHz: critical */
    case 2:
        return BIAS_PERF_MIN_FREQ;   /* 1333 MHz: hot sustained */
    default:
        return NORMAL_MAX_FREQ;      /* 1600 MHz: cool & stealth-warm burst */
    }
}

static void apply_thermal_tuning(int level)
{
    switch (level) {
    case 0: /* Cool: full 1600MHz peak, trim post-touch tail 400ms->180ms */
        sysfs_write(INTERACTIVE_HISPEED_PATH, "1600000");
        sysfs_write(INTERACTIVE_GO_HISPEED_PATH, "65");
        sysfs_write(INTERACTIVE_TOUCHBOOST_FREQ_PATH, "1600000");
        sysfs_write(INTERACTIVE_TOUCHBOOST_DUR_PATH, "180000");
        sysfs_write(INTERACTIVE_BOOST_DUR_PATH, "200000");
        sysfs_write(GPU_COOLING_STATE_PATH, "0");
        break;
    case 1: /* Warm stealth cooling: keep 1600MHz burst, lower baseline/boost heat */
        sysfs_write(INTERACTIVE_HISPEED_PATH, "1333000");
        sysfs_write(INTERACTIVE_GO_HISPEED_PATH, "75");
        sysfs_write(INTERACTIVE_TOUCHBOOST_FREQ_PATH, "1333000");
        sysfs_write(INTERACTIVE_TOUCHBOOST_DUR_PATH, "120000");
        sysfs_write(INTERACTIVE_BOOST_DUR_PATH, "120000");
        sysfs_write(GPU_COOLING_STATE_PATH, "0");
        break;
    case 2: /* Hot: 1333MHz smooth sustained cap + 1-step GPU DVFS trim */
        sysfs_write(INTERACTIVE_HISPEED_PATH, "1333000");
        sysfs_write(INTERACTIVE_GO_HISPEED_PATH, "80");
        sysfs_write(INTERACTIVE_TOUCHBOOST_FREQ_PATH, "1333000");
        sysfs_write(INTERACTIVE_TOUCHBOOST_DUR_PATH, "80000");
        sysfs_write(INTERACTIVE_BOOST_DUR_PATH, "80000");
        sysfs_write(GPU_COOLING_STATE_PATH, "1");
        break;
    case 3: /* Critical: 933MHz safety cap + 2-step GPU DVFS trim */
        sysfs_write(INTERACTIVE_HISPEED_PATH, "933000");
        sysfs_write(INTERACTIVE_GO_HISPEED_PATH, "85");
        sysfs_write(INTERACTIVE_TOUCHBOOST_FREQ_PATH, "933000");
        sysfs_write(INTERACTIVE_TOUCHBOOST_DUR_PATH, "60000");
        sysfs_write(INTERACTIVE_BOOST_DUR_PATH, "60000");
        sysfs_write(GPU_COOLING_STATE_PATH, "2");
        break;
    default: /* Emergency: 800MHz floor + max GPU cooling */
        sysfs_write(INTERACTIVE_HISPEED_PATH, "800000");
        sysfs_write(INTERACTIVE_GO_HISPEED_PATH, "90");
        sysfs_write(INTERACTIVE_TOUCHBOOST_FREQ_PATH, "800000");
        sysfs_write(INTERACTIVE_TOUCHBOOST_DUR_PATH, "40000");
        sysfs_write(INTERACTIVE_BOOST_DUR_PATH, "40000");
        sysfs_write(GPU_COOLING_STATE_PATH, "3");
        break;
    }
}

static void apply_power_profile(void)
{
    int min_freq;
    int max_freq;
    int thermal_cap;

    get_profile_limits(current_power_profile, &min_freq, &max_freq);

    if (!interactive && !get_screen_off_limits(&min_freq, &max_freq))
        ALOGW("Unable to determine available CPU frequencies; leaving profile limits unchanged");

    thermal_cap = get_thermal_cpu_max_freq(thermal_level);
    if (max_freq > thermal_cap)
        max_freq = thermal_cap;

    if (min_freq > max_freq)
        min_freq = max_freq;

    /* Lower the minimum before capping; raise the cap before restoring it. */
    if (interactive) {
        set_max_freq(max_freq);
        set_min_freq(min_freq);
    } else {
        set_min_freq(min_freq);
        set_max_freq(max_freq);
    }

    ALOGD("%s: profile=%d interactive=%d thermal=%d min=%d max=%d", __func__,
            current_power_profile, interactive, thermal_level, min_freq, max_freq);
}

static bool write_pulse_fd(const char *path, int *fd)
{
    if (*fd < 0)
        *fd = open(path, O_WRONLY);
    if (*fd < 0)
        return false;
    if (write(*fd, "1", 1) < 0) {
        close(*fd);
        *fd = -1;
        return false;
    }
    return true;
}

static void pulse_touchboost(bool rate_limit)
{
    static int64_t last_boost_ms = 0;
    static int touchboost_fd = -1;
    static int boostpulse_fd = -1;

    int64_t now = android::elapsedRealtime();
    if (rate_limit && now - last_boost_ms < 30)
        return;

    if (write_pulse_fd(TOUCHBOOSTPULSE_PATH, &touchboost_fd) ||
        write_pulse_fd(BOOSTPULSE_PATH, &boostpulse_fd)) {
        last_boost_ms = now;
    }
}

static void pulse_launchboost(void)
{
    static int boostpulse_fd = -1;
    write_pulse_fd(BOOSTPULSE_PATH, &boostpulse_fd);
    pulse_touchboost(false);
}

static void power_set_interactive(struct power_module *, int on)
{
    pthread_mutex_lock(&profile_lock);
    interactive = on != 0;
    apply_power_profile();
    pthread_mutex_unlock(&profile_lock);

    if (on) {
        /*
         * Android 11 SystemSuspend (useSuspendCounter = true) only writes "mem"
         * to /sys/power/state and never writes "on". Kernel earlysuspend.c
         * keeps try_to_suspend() running in a 0.5s loop until PM_SUSPEND_ON
         * is restored, which calls pm_suspend()/psb_runtime_suspend (-EBUSY)
         * and puts Synaptics touch into LPWG while the screen is awake.
         */
        sysfs_write("/sys/power/state", "on");
    }

    sysfs_write("/sys/bus/i2c/devices/i2c-0/0-0020/input/input1/screen_interactive",
                on ? "1" : "0");
    /* Trigger Intel Clovertrail psb_powermgmt OSPM early_suspend/late_resume for S0i3 */
    sysfs_write("/sys/devices/pci0000:00/0000:00:02.0/early_suspend",
                on ? "0" : "1");

    if (on) {
        pthread_mutex_lock(&profile_lock);
        if (interactive && current_power_profile != PROFILE_POWER_SAVE)
            pulse_touchboost(false);
        pthread_mutex_unlock(&profile_lock);
    }
}

static int sysfs_read_int(const char *path)
{
    char buf[32];
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;
    ssize_t len = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (len <= 0)
        return -1;
    buf[len] = '\0';
    return (int)strtol(buf, NULL, 10);
}

static int compute_thermal_level(int cur, int skin, int die, int batt)
{
    /*
     * Calibrated for T00F (skin1 sits near SMB358 charger IC and reaches
     * ~48-52C under light load while charging). Keep daily/charging use in
     * Tier 0 (full 1600MHz), engage stealth cooling at 47/60/41C, sustained
     * 1333MHz at 52/68/44C, critical 933MHz at 57/76/47C, emergency 800MHz
     * at 62/84/50C.
     */
    int target = 0;
    if (skin >= 62000 || die >= 84000 || batt >= 50000)
        target = 4;
    else if (skin >= 57000 || die >= 76000 || batt >= 47000)
        target = 3;
    else if (skin >= 52000 || die >= 68000 || batt >= 44000)
        target = 2;
    else if (skin >= 47000 || die >= 60000 || batt >= 41000)
        target = 1;

    if (target >= cur)
        return target;

    /* Step down with hysteresis to avoid frequency chatter */
    if (cur >= 4 && (skin > 58000 || die > 78000 || batt > 47000))
        return 4;
    if (cur >= 3 && (skin > 53000 || die > 70000 || batt > 44000))
        return 3;
    if (cur >= 2 && (skin > 48000 || die > 62000 || batt > 42000))
        return 2;
    if (cur >= 1 && (skin > 43000 || die > 55000 || batt > 39000))
        return 1;

    return 0;
}

static void *thermal_monitor_thread(void *)
{
    /* Apply cool-tier efficient governor tuning at startup */
    pthread_mutex_lock(&profile_lock);
    apply_thermal_tuning(thermal_level);
    pthread_mutex_unlock(&profile_lock);

    for (;;) {
        int skin0 = sysfs_read_int(TZ_SKIN0_PATH);
        int skin1 = sysfs_read_int(TZ_SKIN1_PATH);
        int skin = (skin1 > skin0) ? skin1 : skin0;
        int die = sysfs_read_int(TZ_DIE_PATH);
        int batt = sysfs_read_int(TZ_BATT_PATH);

        if (skin > 0 || die > 0 || batt > 0) {
            pthread_mutex_lock(&profile_lock);
            int next = compute_thermal_level(thermal_level, skin, die, batt);
            if (next != thermal_level) {
                ALOGI("thermal: level %d -> %d (skin=%d die=%d batt=%d mC)",
                      thermal_level, next, skin, die, batt);
                thermal_level = next;
                apply_thermal_tuning(thermal_level);
                apply_power_profile();
            }
            bool is_awake = interactive;
            pthread_mutex_unlock(&profile_lock);
            sleep(is_awake ? 3 : 10);
        } else {
            sleep(10);
        }
    }
    return NULL;
}

static void power_init(struct power_module *) {
    pthread_mutex_lock(&profile_lock);
    if (!thermal_thread_started) {
        pthread_t tid;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        if (pthread_create(&tid, &attr, thermal_monitor_thread, NULL) == 0) {
            thermal_thread_started = true;
        } else {
            ALOGE("thermal: failed to start monitor thread");
        }
        pthread_attr_destroy(&attr);
    }
    pthread_mutex_unlock(&profile_lock);
}

static void set_power_profile(int profile) {
    if (profile < PROFILE_POWER_SAVE || profile >= PROFILE_MAX) {
        ALOGE("%s: invalid profile %d", __func__, profile);
        return;
    }

    current_power_profile = profile;
    apply_power_profile();
}

static void power_hint( __attribute__((unused)) struct power_module *module,
                      power_hint_t hint, void *data)
{
    if (hint == POWER_HINT_LOW_POWER) {
        /*
         * R-era frameworks signal battery saver through POWER_HINT_LOW_POWER
         * (POWER_HINT_SET_PROFILE no longer exists in the power HAL header).
         * A nonzero data value means battery saver is on.
         */
        int profile = data ? (*(int32_t *)data ? PROFILE_POWER_SAVE
                                               : PROFILE_BALANCED)
                           : PROFILE_BALANCED;

        pthread_mutex_lock(&profile_lock);
        set_power_profile(profile);
        pthread_mutex_unlock(&profile_lock);
        return;
    }

    // Skip other hints in powersave mode
    if (current_power_profile == PROFILE_POWER_SAVE)
        return;

    switch (hint) {
    case POWER_HINT_INTERACTION: {
        pthread_mutex_lock(&profile_lock);
        if (interactive)
            pulse_touchboost(true);
        pthread_mutex_unlock(&profile_lock);
        break;
    }

    case POWER_HINT_LAUNCH: {
        bool launch_on = (data && *(int32_t *)data);
        pthread_mutex_lock(&profile_lock);
        /*
         * When cool (thermal_level == 0), use BIAS_PERFORMANCE (min 1333MHz)
         * + boostpulse. When warm (thermal_level >= 1), skip min-freq pinning
         * and rely on boostpulse only so CPU bursts to 1600MHz on demand and
         * immediately drops back to 800MHz between frames.
         */
        int profile = (launch_on && thermal_level == 0)
                          ? PROFILE_BIAS_PERFORMANCE
                          : PROFILE_BALANCED;
        set_power_profile(profile);
        if (interactive) {
            if (launch_on)
                pulse_launchboost();
            else
                pulse_touchboost(false);
        }
        pthread_mutex_unlock(&profile_lock);
        break;
    }

    case POWER_HINT_VSYNC:
        break;

    default:
        break;
    }
}

static struct hw_module_methods_t power_module_methods = {
    .open = NULL,
};

void set_feature(struct power_module *module __unused, feature_t feature, int state)
{
    char tmp_str[BUF_SIZE];
#ifdef TAP_TO_WAKE_NODE
    if (feature == POWER_FEATURE_DOUBLE_TAP_TO_WAKE) {
        snprintf(tmp_str, BUF_SIZE, "%d", state);
        sysfs_write(TAP_TO_WAKE_NODE, tmp_str);
    }
#endif
}

// get_feature/POWER_FEATURE_SUPPORTED_PROFILES are gone in the R-era power
// HAL header; profiles are now driven through POWER_HINT_LOW_POWER.

struct local_power_module HAL_MODULE_INFO_SYM = {
    .base = {
       .common = {
            .tag = HARDWARE_MODULE_TAG,
            .module_api_version = POWER_MODULE_API_VERSION_0_3,
            .hal_api_version = HARDWARE_HAL_API_VERSION,
            .id = POWER_HARDWARE_MODULE_ID,
            .name = "Mofd_v1 Power HAL",
            .author = "The CyanogenMod Project",
            .methods = &power_module_methods,
            .dso = 0,
            .reserved = {0},
        },
        .init = power_init,
        .setInteractive = power_set_interactive,
        .powerHint = power_hint,
        .setFeature = set_feature,
    },
};
