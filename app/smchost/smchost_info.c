/**
* Copyright (c) 2019 Intel Corporation
* Modifications copyright (c) 2023 Advanced Micro Devices, Inc.
*/

#include <logging/log.h>
#include "board_id.h"
#include "board_config.h"
#include "smc.h"
#include "smchost.h"
#include "smchost_commands.h"
#include "app_pseq.h"
#include "espi_hub.h"
#include "system.h"
#include "flashhdr.h"

LOG_MODULE_DECLARE(smchost, CONFIG_SMCHOST_LOG_LEVEL);

static struct acpi_hid_btn_sci btn_ctrl;

uint8_t check_btn_sci_sts(uint8_t btn_sci_en_dis)
{
	uint8_t ret = 0;

	switch (btn_sci_en_dis) {
	case HID_BTN_SCI_PWR:
		ret = btn_ctrl.pwr_btn_en_dis;
		break;
	case HID_BTN_SCI_VOL_UP:
		ret = btn_ctrl.vol_up_en_dis;
		break;
	case HID_BTN_SCI_VOL_DOWN:
		ret = btn_ctrl.vol_down_en_dis;
		break;
	case HID_BTN_SCI_HOME:
		ret = btn_ctrl.win_btn_en_dis;
		break;
	case HID_BTN_SCI_ROT_LOCK:
		ret = btn_ctrl.rot_lock_en_dis;
		break;
	default:
		break;
	}

	return ret;
}
