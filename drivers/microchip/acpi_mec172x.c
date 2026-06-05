/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include <errno.h>
#include <zephyr.h>
#include <device.h>
#include <soc.h>
#include <logging/log.h>
#include "acpi.h"

LOG_MODULE_DECLARE(smchost, CONFIG_SMCHOST_LOG_LEVEL);

#define OS2EC_LSBBYTE_MASK    0xFF
#define ACPI_EC_STRUCT_SIZE	0x400

struct acpi_ec_int {
	uint32_t ibf_ecia_info;
	uint32_t obe_ecia_info;
};

static const struct acpi_ec_int acpi_ec_cfg[] = {
	{
		.ibf_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec0), girqs, 0),
		.obe_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec0), girqs, 1),
	},
	{
		.ibf_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec1), girqs, 0),
		.obe_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec1), girqs, 1),
	},
	{
		.ibf_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec2), girqs, 0),
		.obe_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec2), girqs, 1),
	},
	{
		.ibf_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec3), girqs, 0),
		.obe_ecia_info = DT_PROP_BY_IDX(DT_NODELABEL(acpi_ec3), girqs, 1),
	}
};

static uintptr_t regbase[] = {
	DT_REG_ADDR(DT_NODELABEL(acpi_ec0)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec1)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec2)),
	DT_REG_ADDR(DT_NODELABEL(acpi_ec3)),
};

extern void mchp_xec_ecia_info_girq_src_en(int ecia_info);
extern void mchp_xec_ecia_info_girq_src_dis(int ecia_info);
extern void mchp_xec_ecia_info_girq_src_clr(int ecia_info);

void acpi_ibf_intr(enum acpi_ec_interface num, uint8_t val)
{
	if (val == EC_ACPI_INTR_DIS) {
		mchp_xec_ecia_info_girq_src_dis(acpi_ec_cfg[num].ibf_ecia_info);
	} else if (val == EC_ACPI_INTR_EN) {
		mchp_xec_ecia_info_girq_src_en(acpi_ec_cfg[num].ibf_ecia_info);
	} else if (val == EC_ACPI_INTR_CLR) {
		mchp_xec_ecia_info_girq_src_clr(acpi_ec_cfg[num].ibf_ecia_info);
	}
}

void acpi_obe_intr(enum acpi_ec_interface num, uint8_t val)
{
	if (val == EC_ACPI_INTR_DIS) {
		mchp_xec_ecia_info_girq_src_dis(acpi_ec_cfg[num].obe_ecia_info);
	} else if (val == EC_ACPI_INTR_EN) {
		mchp_xec_ecia_info_girq_src_en(acpi_ec_cfg[num].obe_ecia_info);
	} else if (val == EC_ACPI_INTR_CLR) {
		mchp_xec_ecia_info_girq_src_clr(acpi_ec_cfg[num].obe_ecia_info);
	}
}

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

void acpi_write_odr(enum acpi_ec_interface num, uint8_t byte)
{
	struct acpi_ec_regs *regs = (struct acpi_ec_regs *)regbase[num];

	regs->EC2OS_DATA = byte;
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
