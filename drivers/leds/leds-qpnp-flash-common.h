/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 */

#ifndef __LEDS_QPNP_FLASH_COMMON_H
#define __LEDS_QPNP_FLASH_COMMON_H

#include <linux/leds.h>
#include <linux/rculist.h>
#include <linux/string.h>

static inline struct led_classdev *trigger_to_lcdev(struct led_trigger *trig)
{
	struct led_classdev *led_cdev;

	rcu_read_lock();
	list_for_each_entry_rcu(led_cdev, &trig->led_cdevs, trig_list) {
		if (led_cdev->default_trigger &&
		    !strcmp(led_cdev->default_trigger, trig->name)) {
			rcu_read_unlock();
			return led_cdev;
		}
	}
	rcu_read_unlock();

	return NULL;
}

#endif
