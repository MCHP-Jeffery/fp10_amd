/*
 * Copyright (c) 2021 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <soc.h>
#include <zephyr/logging/log.h>
#include "acpi.h"
#include "postcodemgmt.h"
#include "espi_hub.h"

LOG_MODULE_DECLARE(smchost, CONFIG_SMCHOST_LOG_LEVEL);

#define OS2EC_LSBBYTE_MASK    0xFF
#define ACPI_EC_STRUCT_SIZE	0x400

static uintptr_t regbase[] = {
	DT_REG_ADDR(DT_NODELABEL(acpi_ec0)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec1)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec2)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec3)),
};

bool acpi_get_flag(enum acpi_ec_interface num, uint8_t type)
{
	struct acpi_ec_regs *regs = (struct acpi_ec_regs *)regbase[num];

	return regs->EC_STS & type;
}

void acpi_set_flag(enum acpi_ec_interface num, uint8_t type, bool val)
{
	struct acpi_ec_regs *regs = (struct acpi_ec_regs *) regbase[num];

	if (val) {
		regs->EC_STS |= type;
	} else {
		regs->EC_STS &= ~type;
	}
}

uint8_t acpi_read_idr(enum acpi_ec_interface num)
{
	struct acpi_ec_regs *regs = (struct acpi_ec_regs *) regbase[num];

	return (regs->OS2EC_DATA & OS2EC_LSBBYTE_MASK);
}

uint8_t acpi_write_odr(enum acpi_ec_interface num, uint8_t byte)
{	
	uint8_t plt_rst = 0;
	int chk_espi_sts = espihub_retrieve_vw(ESPI_VWIRE_SIGNAL_PLTRST, &plt_rst);
	if((chk_espi_sts != 0) || (plt_rst == 0))
	{	
		LOG_DBG("acpi_write_odr: eSPI host  is not ready OR ESPI_VWIRE_SIGNAL_PLTRST signal is low");
		return 1;	
	}
	int espi_srvc_abrupt = espihub_wait_for_vwire(ESPI_VWIRE_SIGNAL_PLTRST,
			     100,
			     ESPIHUB_VW_HIGH, true);
	if(espi_srvc_abrupt != 0)
	{
		LOG_ERR("acpi_write_odr: NACK for ESPI_VWIRE_SIGNAL_PLTRST -  %d", espi_srvc_abrupt);
		return 1;
	}
	//LOG_DBG("acpi_write_odr: ESPI_VWIRE_SIGNAL_PLTRST is -  %d", plt_rst);
	//LOG_DBG("acpi_write_odr: ACK for ESPI_VWIRE_SIGNAL_PLTRST -  %d", espi_srvc_abrupt);

	if((espi_srvc_abrupt == 0) && (plt_rst == 1))
	{
		struct acpi_ec_regs *regs = (struct acpi_ec_regs *)regbase[num];

		regs->EC2OS_DATA = byte;
		return 0;
	}
	else
	{	
		LOG_WRN("acpi_write_odr:espi VW is not ready");
		return 1;
	}
}

uint8_t acpi_read_str(enum acpi_ec_interface num)
{
	struct acpi_ec_regs *regs = (struct acpi_ec_regs *)regbase[num];

	return regs->EC_STS;
}

void acpi_write_str(enum acpi_ec_interface num, uint8_t byte)
{
	struct acpi_ec_regs *regs =  (struct acpi_ec_regs *)regbase[num];

	regs->EC_STS = byte;
}

int acpi_send_byte(enum acpi_ec_interface num, uint8_t data)
{
	for (uint16_t i = 0; i < HOST_TIMEOUT; i++) {

		if (acpi_get_flag(num, ACPI_FLAG_OBF) == 1) {
			continue;
		}

		acpi_write_odr(num, data);
		return 0;
	}
	return -1;
}
