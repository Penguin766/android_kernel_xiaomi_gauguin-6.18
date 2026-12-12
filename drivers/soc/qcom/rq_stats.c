// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2010-2015, 2017, 2019, The Linux Foundation. All rights reserved.
 */

#include <linux/cpu.h>
#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/kobject.h>
#include <linux/ktime.h>
#include <linux/sysfs.h>
#include <linux/workqueue.h>

#define DEFAULT_DEF_TIMER_JIFFIES 5

static struct kobject *rq_kobj;
static unsigned long def_timer_jiffies = DEFAULT_DEF_TIMER_JIFFIES;
static s64 def_start_time;
static struct delayed_work def_timer_work;

/*
 * msm-5.4 queued this from the do_timer CPU's tick; a deferrable delayed
 * work gives the same cadence without a hook in the tick code and, like
 * the tick, does not wake an idle system.
 */
static void def_work_fn(struct work_struct *work)
{
	/* Notify polling threads on change of value */
	sysfs_notify(rq_kobj, NULL, "def_timer_ms");
	queue_delayed_work(system_unbound_wq, &def_timer_work,
			   READ_ONCE(def_timer_jiffies));
}

static ssize_t def_timer_ms_show(struct kobject *kobj,
				 struct kobj_attribute *attr, char *buf)
{
	s64 diff = ktime_to_ms(ktime_get()) - def_start_time;

	return sysfs_emit(buf, "%u\n", (unsigned int)diff);
}

static ssize_t def_timer_ms_store(struct kobject *kobj,
				  struct kobj_attribute *attr,
				  const char *buf, size_t count)
{
	unsigned int val;

	if (kstrtouint(buf, 0, &val))
		return -EINVAL;

	WRITE_ONCE(def_timer_jiffies, max(msecs_to_jiffies(val), 1UL));
	def_start_time = ktime_to_ms(ktime_get());
	mod_delayed_work(system_unbound_wq, &def_timer_work,
			 READ_ONCE(def_timer_jiffies));

	return count;
}

static struct kobj_attribute def_timer_ms_attr =
	__ATTR(def_timer_ms, 0600, def_timer_ms_show, def_timer_ms_store);

static struct attribute *rq_attrs[] = {
	&def_timer_ms_attr.attr,
	NULL,
};

static const struct attribute_group rq_attr_group = {
	.attrs = rq_attrs,
};

static int __init msm_rq_stats_init(void)
{
	int ret;

	/* Create /sys/devices/system/cpu/cpu0/rq-stats/... */
	rq_kobj = kobject_create_and_add("rq-stats", &get_cpu_device(0)->kobj);
	if (!rq_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(rq_kobj, &rq_attr_group);
	if (ret) {
		kobject_put(rq_kobj);
		return ret;
	}
	kobject_uevent(rq_kobj, KOBJ_ADD);

	def_start_time = ktime_to_ms(ktime_get());
	INIT_DEFERRABLE_WORK(&def_timer_work, def_work_fn);
	queue_delayed_work(system_unbound_wq, &def_timer_work,
			   def_timer_jiffies);

	return 0;
}
late_initcall(msm_rq_stats_init);
