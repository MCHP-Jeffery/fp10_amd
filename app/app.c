/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <errno.h>
#include <zephyr.h>
#include <device.h>
#include <soc.h>
#include <drivers/espi.h>
#include <logging/log.h>
#include "board_config.h"
#include "task_handler.h"
#include "softstrap.h"
#ifdef CONFIG_VCI
#include "app_vci.h"
#endif
#include "f_bram.h"

LOG_MODULE_REGISTER(ecfw, CONFIG_EC_LOG_LEVEL);
void main(void)
{
	int ret;
#ifdef CONFIG_VCI
	app_vci();
	app_vci_samplePwrBtn();
	app_vci_latchRst();
#endif

	f_bram_onBootUp();

	/* Delayed start for debug */
	k_sleep(K_SECONDS(CONFIG_EC_DELAYED_BOOT));

	LOG_INF("EC FW Zephyr %p %s", k_current_get(), CONFIG_BOARD);

	/* The espi block needs to be initialized before the GPIOS. This is
	 * because we must query the boot mode before assigning functions
	 * to certain pins
	 */

	ret = board_init();
	if (ret) {
		LOG_ERR("Failed to init board %d", ret);
		return;
	}
	strap_init();
	start_all_tasks();
	while (true) {
		k_msleep(2100);

	}
}
