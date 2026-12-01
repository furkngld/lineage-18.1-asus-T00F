/*
 * teo.c - the timer events oriented CPU idle governor
 *
 * Backported from Linux 5.x (Rafael J. Wysocki, Intel Corporation)
 * for Intel Atom Clovertrail+ (Linux 3.10 cpuidle API).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/cpuidle.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/pm_qos.h>
#include <linux/sched.h>
#include <linux/tick.h>
#include <linux/time.h>

/*
 * The PULSE value is added to metrics when they grow and the DECAY_SHIFT value
 * defines how much metrics decay on every update (right shift by 3 -> 1/8).
 */
#define PULSE		1024
#define DECAY_SHIFT	3

/*
 * Number of recent non-timer wakeup intervals tracked per CPU.
 */
#define INTERVALS	8

DECLARE_PER_CPU(u64, predicted_time);

struct teo_bin {
	unsigned int hits;
	unsigned int misses;
	unsigned int early_hits;
};

struct teo_cpu {
	s64 time_span_us;
	s64 sleep_length_us;
	struct teo_bin states[CPUIDLE_STATE_MAX];
	int interval_idx;
	unsigned int intervals[INTERVALS];
	int last_state_idx;
	bool needs_update;
};

static DEFINE_PER_CPU(struct teo_cpu, teo_cpus);

static void teo_update(struct cpuidle_driver *drv, struct cpuidle_device *dev)
{
	struct teo_cpu *cpu_data = per_cpu_ptr(&teo_cpus, dev->cpu);
	int i, idx_hit = -1, idx_timer = -1;
	u64 measured_us = dev->last_residency;
	u64 sleep_us = cpu_data->sleep_length_us;

	if (cpu_data->time_span_us >= cpu_data->sleep_length_us) {
		/*
		 * Woke up at or after the expected timer event; cap measured
		 * residency at the timer boundary so we do not skew non-timer
		 * intercept statistics.
		 */
		measured_us = sleep_us;
	}

	/*
	 * Decay all bins and locate both the state matching the timer sleep
	 * length (idx_timer) and the state matching the actual measured sleep
	 * duration (idx_hit).
	 */
	for (i = 0; i < drv->state_count; i++) {
		unsigned int target = drv->states[i].target_residency;

		cpu_data->states[i].hits -=
			cpu_data->states[i].hits >> DECAY_SHIFT;
		cpu_data->states[i].misses -=
			cpu_data->states[i].misses >> DECAY_SHIFT;
		cpu_data->states[i].early_hits -=
			cpu_data->states[i].early_hits >> DECAY_SHIFT;

		if (target <= sleep_us) {
			idx_timer = i;
			if (target <= measured_us)
				idx_hit = i;
		}
	}

	if (idx_timer < 0)
		return;

	if (idx_hit == idx_timer) {
		/* Sleep matched the timer-predicted state. */
		cpu_data->states[idx_timer].hits += PULSE;
	} else {
		/* Woke up early (non-timer interrupt). */
		cpu_data->states[idx_timer].misses += PULSE;
		if (idx_hit >= 0)
			cpu_data->states[idx_hit].early_hits += PULSE;

		/* Record recent non-timer wakeup interval. */
		cpu_data->intervals[cpu_data->interval_idx++] =
			(measured_us > UINT_MAX) ? UINT_MAX : (unsigned int)measured_us;
		if (cpu_data->interval_idx >= INTERVALS)
			cpu_data->interval_idx = 0;
	}
}

static bool teo_time_ok(u64 interval_us)
{
	return !tick_nohz_tick_stopped() || interval_us >= TICK_USEC;
}

static int teo_select(struct cpuidle_driver *drv, struct cpuidle_device *dev)
{
	struct teo_cpu *cpu_data = per_cpu_ptr(&teo_cpus, dev->cpu);
	int latency_req = pm_qos_request(PM_QOS_CPU_DMA_LATENCY);
	struct timespec t;
	u64 sleep_length_us;
	unsigned int hits = 0, misses = 0, early_hits = 0;
	unsigned int max_early_idx = 0;
	int constraint_idx = drv->state_count;
	int idx = -1;
	int i;

	if (cpu_data->needs_update) {
		teo_update(drv, dev);
		cpu_data->needs_update = false;
	}

	if (unlikely(latency_req == 0)) {
		per_cpu(predicted_time, dev->cpu) = 0;
		cpu_data->last_state_idx = 0;
		return 0;
	}

	t = ktime_to_timespec(tick_nohz_get_sleep_length());
	sleep_length_us = (u64)t.tv_sec * USEC_PER_SEC +
			  (u32)(t.tv_nsec / NSEC_PER_USEC);
	cpu_data->sleep_length_us = sleep_length_us;

	/*
	 * Find the deepest enabled idle state that fits both the next timer
	 * event (target_residency <= sleep_length_us) and the PM QoS latency
	 * constraint, while accumulating hit/miss/early_hit metrics.
	 */
	for (i = CPUIDLE_DRIVER_STATE_START; i < drv->state_count; i++) {
		struct cpuidle_state *s = &drv->states[i];
		struct cpuidle_state_usage *su = &dev->states_usage[i];

		if (s->disabled || su->disable) {
			/* Still account for metrics in disabled states. */
			if (idx < 0)
				early_hits += cpu_data->states[i].early_hits;
			continue;
		}

		if (idx < 0)
			idx = i; /* first enabled state */

		if (s->target_residency > sleep_length_us)
			break;

		if (s->exit_latency > latency_req) {
			if (constraint_idx == drv->state_count)
				constraint_idx = i;
			break;
		}

		idx = i;
		hits += cpu_data->states[i].hits;
		misses += cpu_data->states[i].misses;
		if (cpu_data->states[i].early_hits >=
		    cpu_data->states[max_early_idx].early_hits)
			max_early_idx = i;
	}

	if (idx < 0)
		idx = 0;

	/*
	 * If non-timer wakeups (misses) outweigh timer hits for states at or
	 * below the timer-selected state, check whether recent non-timer
	 * intervals point to a shallower state that avoids wasted entry energy
	 * and exit latency.
	 */
	if (idx > CPUIDLE_DRIVER_STATE_START && misses > hits) {
		u64 span_us = drv->states[idx].target_residency;
		u64 avg_us = 0;
		unsigned int count = 0;

		for (i = 0; i < INTERVALS; i++) {
			unsigned int iv = cpu_data->intervals[i];
			if (iv < span_us && teo_time_ok(iv)) {
				avg_us += iv;
				count++;
			}
		}

		if (count > INTERVALS / 2) {
			avg_us = div_u64(avg_us, count);
			for (i = idx - 1; i >= CPUIDLE_DRIVER_STATE_START; i--) {
				struct cpuidle_state *s = &drv->states[i];
				struct cpuidle_state_usage *su = &dev->states_usage[i];

				if (s->disabled || su->disable)
					continue;
				if (s->exit_latency > latency_req)
					continue;
				idx = i;
				if (s->target_residency <= avg_us)
					break;
			}
			sleep_length_us = avg_us;
		} else if (max_early_idx < (unsigned int)idx &&
			   early_hits + cpu_data->states[max_early_idx].early_hits > hits) {
			struct cpuidle_state *s = &drv->states[max_early_idx];
			struct cpuidle_state_usage *su = &dev->states_usage[max_early_idx];

			if (!s->disabled && !su->disable &&
			    s->exit_latency <= latency_req) {
				idx = max_early_idx;
				sleep_length_us = s->target_residency;
			}
		}
	}

	if (idx >= constraint_idx && constraint_idx > 0)
		idx = constraint_idx - 1;

	per_cpu(predicted_time, dev->cpu) = sleep_length_us;
	cpu_data->last_state_idx = idx;
	cpu_data->time_span_us = sleep_length_us;
	return idx;
}

static void teo_reflect(struct cpuidle_device *dev, int index)
{
	struct teo_cpu *cpu_data = per_cpu_ptr(&teo_cpus, dev->cpu);

	cpu_data->last_state_idx = index;
	cpu_data->time_span_us = dev->last_residency;
	cpu_data->needs_update = true;
}

static int teo_enable_device(struct cpuidle_driver *drv,
			     struct cpuidle_device *dev)
{
	struct teo_cpu *cpu_data = per_cpu_ptr(&teo_cpus, dev->cpu);

	memset(cpu_data, 0, sizeof(*cpu_data));
	return 0;
}

static struct cpuidle_governor teo_governor = {
	.name =		"teo",
	.rating =	25,
	.enable =	teo_enable_device,
	.select =	teo_select,
	.reflect =	teo_reflect,
	.owner =	THIS_MODULE,
};

static int __init teo_governor_init(void)
{
	return cpuidle_register_governor(&teo_governor);
}

static void __exit teo_governor_exit(void)
{
	cpuidle_unregister_governor(&teo_governor);
}

MODULE_LICENSE("GPL");
module_init(teo_governor_init);
module_exit(teo_governor_exit);
