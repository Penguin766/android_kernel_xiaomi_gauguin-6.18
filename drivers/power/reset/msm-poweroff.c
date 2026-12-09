// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2013, The Linux Foundation. All rights reserved.
 */

#include <linux/delay.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/module.h>
#include <linux/reboot.h>
#include <linux/pm.h>
#include <linux/firmware/qcom/qcom_scm.h>
#include <linux/input/qpnp-power-on.h>

static void __iomem *msm_ps_hold;
static bool force_warm_reboot;

static void msm_deassert_ps_hold(void)
{
	qcom_scm_deassert_ps_hold();
	writel(0, msm_ps_hold);
	mdelay(10000);
}

static int do_msm_restart(struct sys_off_data *data)
{
	const char *cmd = data->cmd;
	enum pon_restart_reason reason = PON_RESTART_REASON_UNKNOWN;
	bool warm = force_warm_reboot || (cmd && *cmd);

	if (cmd) {
		if (!strncmp(cmd, "bootloader", 10))
			reason = PON_RESTART_REASON_BOOTLOADER;
		else if (!strncmp(cmd, "recovery", 8))
			reason = PON_RESTART_REASON_RECOVERY;
	}

	/* A warm reset keeps DDR in self-refresh, a hard reset does not */
	qpnp_pon_system_pwr_off(warm ? PON_POWER_OFF_WARM_RESET :
				       PON_POWER_OFF_HARD_RESET);
	if (reason)
		qpnp_pon_set_restart_reason(reason);

	msm_deassert_ps_hold();

	return NOTIFY_DONE;
}

static int do_msm_poweroff(struct sys_off_data *data)
{
	qpnp_pon_system_pwr_off(PON_POWER_OFF_SHUTDOWN);
	msm_deassert_ps_hold();

	return NOTIFY_DONE;
}

static int msm_restart_probe(struct platform_device *pdev)
{
	msm_ps_hold = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(msm_ps_hold))
		return PTR_ERR(msm_ps_hold);

	force_warm_reboot = of_property_read_bool(pdev->dev.of_node,
						  "qcom,force-warm-reboot");

	/* Ahead of the PSCI handler, which cannot do a warm reset here */
	devm_register_sys_off_handler(&pdev->dev, SYS_OFF_MODE_RESTART,
				      200, do_msm_restart, NULL);

	devm_register_sys_off_handler(&pdev->dev, SYS_OFF_MODE_POWER_OFF,
				      SYS_OFF_PRIO_DEFAULT, do_msm_poweroff,
				      NULL);

	return 0;
}

static const struct of_device_id of_msm_restart_match[] = {
	{ .compatible = "qcom,pshold", },
	{},
};
MODULE_DEVICE_TABLE(of, of_msm_restart_match);

static struct platform_driver msm_restart_driver = {
	.probe = msm_restart_probe,
	.driver = {
		.name = "msm-restart",
		.of_match_table = of_match_ptr(of_msm_restart_match),
	},
};
builtin_platform_driver(msm_restart_driver);
