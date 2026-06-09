/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "mchp_espi.h"
#include <soc.h>
#include <zephyr/kernel.h>
#ifdef CONFIG_SOC_SERIES_MEC172X
static uintptr_t acpi_ec4_regbase = DT_REG_ADDR(DT_NODELABEL(acpi_ec4));
static uintptr_t espi_iom_regsbase = DT_REG_ADDR(DT_NODELABEL(espi0));
static uintptr_t mbox_regsbase = DT_REG_ADDR(DT_NODELABEL(mbox0));
#endif
#define MCHP_ESPI_UART0_BAR_ADDRESS 0x03F80000
#define MCHP_ESPI_MBOX_BAR_ADDRESS 0x03FC0000
#define MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS 0x03F80000
#define MCHP_ESPI_DISABLE_BAR_ADDRESS 0x00000000
#define MCHP_UART_IRQ BIT(2)
#define MCHP_DISABLE_IRQ 0xFF

int espi_xec_set_udc_port(const struct device *dev, espi_udc_status status)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct acpi_ec_regs *ACPI_EC_4_REGS = (struct acpi_ec_regs *)acpi_ec4_regbase;
	struct espi_iom_regs *ESPI_IOM_REGS = (struct espi_iom_regs *)espi_iom_regsbase;
	switch(status) {
	case ESPI_UDC_UDCPRESENT:
		/* COM1 off */
		ESPI_IOM_REGS->IOHBAR[IOB_UART0] = MCHP_ESPI_DISABLE_BAR_ADDRESS;
		/* IRQ off */
		ESPI_IOM_REGS->SIRQ[SIRQ_UART0] = MCHP_DISABLE_IRQ;
		/* Mailbox on */
		ESPI_IOM_REGS->IOHBAR[IOB_MBOX] = MCHP_ESPI_MBOX_BAR_ADDRESS |
										  MCHP_ESPI_IO_BAR_HOST_VALID;
		ESPI_IOM_REGS->IOHBAR[IOB_ACPI_EC4] = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS |
											  MCHP_ESPI_IO_BAR_HOST_VALID;
		/* 4-byte access */
		ACPI_EC_4_REGS->OS_BYTE_CTRL = MCHP_ACPI_EC_BYTE_CTRL_4B_EN;
		break;
	case ESPI_UDC_UARTDONGLE_PRESENT:
		ESPI_IOM_REGS->IOHBAR[IOB_MBOX] = MCHP_ESPI_MBOX_BAR_ADDRESS;
		ESPI_IOM_REGS->IOHBAR[IOB_ACPI_EC4] = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS;
		/* COM1 on UART0 */
		ESPI_IOM_REGS->IOHBAR[IOB_UART0] = MCHP_ESPI_UART0_BAR_ADDRESS |
										   MCHP_ESPI_IO_BAR_HOST_VALID;
		/* IRQ 4 */
		ESPI_IOM_REGS->SIRQ[SIRQ_UART0] = MCHP_UART_IRQ;
		break;
	case ESPI_UDC_NONE:
		/* Mailbox off */
		ESPI_IOM_REGS->IOHBAR[IOB_MBOX] = MCHP_ESPI_MBOX_BAR_ADDRESS;
		ESPI_IOM_REGS->IOHBAR[IOB_ACPI_EC4] = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS;
		/* COM1 off */
		ESPI_IOM_REGS->IOHBAR[IOB_UART0] = MCHP_ESPI_DISABLE_BAR_ADDRESS;
		/* IRQ off */
		ESPI_IOM_REGS->SIRQ[SIRQ_UART0] = MCHP_DISABLE_IRQ;
		break;
	default:
		break;
	}
	return true;
#else
	switch(status) {
	case ESPI_UDC_UDCPRESENT:
		/* COM1 off */
		ESPI_EIO_BAR_REGS->EC_BAR_UART_0 = MCHP_ESPI_UART0_BAR_ADDRESS;
		/* IRQ off */
		ESPI_SIRQ_REGS->UART_0_SIRQ = MCHP_DISABLE_IRQ;
		/* Mailbox on */
		ESPI_EIO_BAR_REGS->EC_BAR_MBOX = MCHP_ESPI_MBOX_BAR_ADDRESS |
										 MCHP_ESPI_IO_BAR_HOST_VALID;
		ESPI_EIO_BAR_REGS->EC_BAR_ACPI_EC_4 = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS |
											  MCHP_ESPI_IO_BAR_HOST_VALID;
		/* 4-byte access */
		ACPI_EC_4_REGS->OS_BYTE_CTRL = MCHP_ACPI_EC_BYTE_CTRL_4B_EN;
		break;
	case ESPI_UDC_UARTDONGLE_PRESENT:
		ESPI_EIO_BAR_REGS->EC_BAR_MBOX = MCHP_ESPI_MBOX_BAR_ADDRESS;
		ESPI_EIO_BAR_REGS->EC_BAR_ACPI_EC_4 = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS;
		/* COM1 on UART0 */
		ESPI_EIO_BAR_REGS->EC_BAR_UART_0 = MCHP_ESPI_UART0_BAR_ADDRESS |
										   MCHP_ESPI_IO_BAR_HOST_VALID;
		/* IRQ 4 */
		ESPI_SIRQ_REGS->UART_0_SIRQ = MCHP_UART_IRQ;

		break;
	case ESPI_UDC_NONE:
		/* Mailbox off */
		ESPI_EIO_BAR_REGS->EC_BAR_MBOX = MCHP_ESPI_MBOX_BAR_ADDRESS;      // Mailbox off
		ESPI_EIO_BAR_REGS->EC_BAR_ACPI_EC_4 = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS;
		/* COM1 off */
		ESPI_EIO_BAR_REGS->EC_BAR_UART_0 = MCHP_ESPI_UART0_BAR_ADDRESS;
		/* IRQ off */
		ESPI_SIRQ_REGS->UART_0_SIRQ = MCHP_DISABLE_IRQ;
		break;
	default:
		break;
	}
		return true;
#endif

}

int espi_xec_mimic_tx_buffer_empty(const struct device *dev)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct acpi_ec_regs *ACPI_EC_4_REGS = (struct acpi_ec_regs *)acpi_ec4_regbase;
	struct espi_iom_regs *ESPI_IOM_REGS = (struct espi_iom_regs *)espi_iom_regsbase;
	struct mbox_regs *MBOX_REGS = (struct mbox_regs *)mbox_regsbase;
	/* Mimic TX Buffer empty */
	if (ESPI_IOM_REGS->IOHBAR[IOB_MBOX] & MCHP_ESPI_IO_BAR_HOST_VALID) {
		/* IOx3F8 ~ IOx3FB */
		ACPI_EC_4_REGS->EC2OS_DATA = 0x03C20306;
		/* IOx3FD */
		MBOX_REGS->MBX_16_19 = 0x60606060;
		/* IOx3FC */
		MBOX_REGS->OS_IDX = 0x20;
		/* Leave IOx3FE and IOx3FF as 0 */
	}

	return true;
#else
	/* Mimic TX Buffer empty */
	if(ESPI_EIO_BAR_REGS->EC_BAR_MBOX & MCHP_ESPI_IO_BAR_HOST_VALID) {
		/* IOx3F8 ~ IOx3FB */
		ACPI_EC_4_REGS->EC2OS_DATA = 0x03C20306;
		/* IOx3FD */
		MBOX_REGS->MBX_16_19 = 0x60606060;
		/* IOx3FC */
		MBOX_REGS->OS_IDX = 0x20;
		/* Leave IOx3FE and IOx3FF as 0 */
	}
	return true;
#endif

}