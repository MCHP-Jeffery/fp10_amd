/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include <zephyr/kernel.h>
#include "mchp_uart.h"
#include "soc.h"
#include "f_bram.h"
#include "gpio_ec.h"
#include "board_config.h"
#include <zephyr/logging/log.h>


void md_uart_enable( uint8_t port, MD_UART_EM_BAUDRATE speed, MD_UART_EM_DATABITS dataBits, MD_UART_EM_STOPBITS stopBits, bool toSwapTxRx)
{
	UART0_Type * uartCtrl = NULL;

	switch (port) {
		case 0:
			gpio_set_power(EC_UART0_RXD, MCHP_GPIO_CTRL_PWRG_VTR_IO);
			gpio_set_power(EC_UART0_TXD, MCHP_GPIO_CTRL_PWRG_VTR_IO);
			uartCtrl = ((UART0_Type *) UART0_BASE);
			break;
		case 1:
			uartCtrl = ((UART0_Type *) UART1_BASE);
			break;
		default:
			return;
	}

	uartCtrl->ACTIVATE = 0;
	uartCtrl->CONFIG = 0;
	if (toSwapTxRx) uartCtrl->CONFIG_b.POLARITY = 1;

	uartCtrl->LINE_CR_b.DLAB = 1;						// SET_DLAB
	uartCtrl->BAUDRATE_LSB = (speed & 0xFF);			// SET_BAUD_RATE
	uartCtrl->BAUDRATE_MSB = ((speed >> 8) & 0xFF);		// SET_BAUD_RATE
	uartCtrl->LINE_CR_b.DLAB = 0;						// CLR_DLAB

	uartCtrl->LINE_CR_b.STOP_BITS = stopBits;			// stop bits
	uartCtrl->LINE_CR_b.WORD_LENGTH = dataBits;			// data bits
	uartCtrl->INT_EN = 0x04;                   //rec interrupte enable

	uartCtrl->FIFO_CR_b.RECV_FIFO_TRIGGER_LEVEL = 0x02; // trigger level 2'b00 -> 1; 2'b01 -> 4; 2'b10 -> 8; 2'b11 -> 14;
	uartCtrl->FIFO_CR_b.CLEAR_RECV_FIFO = 1;
	uartCtrl->FIFO_CR_b.CLEAR_XMIT_FIFO = 1;
	uartCtrl->FIFO_CR_b.EXRF = 1;   // Enable XMIT and RECV FIFO

	/* enable the port */
	uartCtrl->ACTIVATE = 1;
}

void md_uart_disable(uint8_t port)
{
	UART0_Type * uartCtrl = NULL;

	switch (port) {
		case 0:
			gpio_set_power(EC_UART0_RXD, MCHP_GPIO_CTRL_PWRG_OFF);
			gpio_set_power(EC_UART0_TXD, MCHP_GPIO_CTRL_PWRG_OFF);
			uartCtrl = ((UART0_Type *) UART0_BASE);
			break;
		case 1:
			uartCtrl = ((UART0_Type *) UART1_BASE);
			break;
		default:
			return;
	}

	/* disable the port */
	uartCtrl->ACTIVATE = 0;

	uartCtrl->FIFO_CR_b.RECV_FIFO_TRIGGER_LEVEL = 0;
	uartCtrl->FIFO_CR_b.CLEAR_RECV_FIFO = 1;
	uartCtrl->FIFO_CR_b.CLEAR_XMIT_FIFO = 1;
	uartCtrl->FIFO_CR_b.EXRF = 0;   // Disable XMIT and RECV FIFO

	uartCtrl->MODEM_CR_b.OUT2 = 0;

}