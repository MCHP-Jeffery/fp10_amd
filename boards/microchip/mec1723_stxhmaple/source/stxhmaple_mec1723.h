/*****************************************************************************
 *
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <soc.h>
#include "mec172x_pin.h"
#include "gpioAutoGen.h"

#ifndef __stxhmaple_MEC172x_H__
#define __stxhmaple_MEC172x_H__

#define PLATFORM_DATA(x, y)  ((x) | ((y) << 8))

/*******************
 * APU Power OK
 *******************/
#define PIN_LIST_DRIVER_TO_HIGH_AFTER_APU_PWROK \
     WLAN_RESET_N,               WWAN_RESET_N,                 LOM_RESET_N,                   EVAL_RESET_N,                 \
     SD_RESET_N,                 GPIO_PIN_NULL

/*******************
 * ESPI Power on
 *******************/
#define PIN_LIST_ESPI_SIGNALES_TO_PWRON \
     EC_ESPI_ALERT_N,            ESPI_CLK_EC,                  ESPI_EC_CS_N,                  ESPI_DAT0_EC,                 \
     ESPI_DAT1_EC,               ESPI_DAT2_EC,                 ESPI_DAT3_EC,                  GPIO_PIN_NULL

/*******************
 * SLP S3 high
 *******************/
#define PIN_LIST_DRIVER_TO_LOW_BEFORE_EC_SLP_S3_L_TO_HIGH \
     EVAL_RESET_N,               EVAL_PWREN,                   EVAL_SLOT_PWR,                 EC_BOMAKO_EN,                 \
     EVAL_19V_EN,                GPIO_PIN_NULL

/* Device instance names */
#define I2C_BUS_0           DT_LABEL(DT_NODELABEL(i2c_smb_0))
#define I2C_BUS_1           DT_LABEL(DT_NODELABEL(i2c_smb_1))
#define I2C_BUS_2           DT_LABEL(DT_NODELABEL(i2c_smb_2))
#define I2C_BUS_3           DT_LABEL(DT_NODELABEL(i2c_smb_3))
#define PS2_KEYBOARD        DT_LABEL(DT_NODELABEL(ps2_0))
#define PS2_MOUSE           DT_LABEL(DT_NODELABEL(ps2_1))
#define ESPI_0              DT_LABEL(DT_NODELABEL(espi0))
#define KSCAN_MATRIX        DT_LABEL(DT_NODELABEL(kscan0))
#define SPI_0               DT_LABEL(DT_NODELABEL(spi0))
#define UART_0              DT_LABEL(DT_NODELABEL(uart0))
#define PWM                 DT_LABEL(DT_NODELABEL(pwm8))
//#define ADC_CH_BASE       DT_LABEL(DT_NODELABEL(adc0))
//#define PECI_0_INST       DT_LABEL(DT_NODELABEL(peci0))

/* inputBuffer Initial positions */
#define PWR_BTN_INIT_POS		           (1)
#define AC_PRSENT_INIT_POS                 (1)
#define UART_DONGLE_PRSENT_INIT_POS        (1)
#define UART0_INTn_INIT_POS                (1)
#define SMIn_INTn_INIT_POS                 (1)
#define BAT_IN_INIT_POS                    (1)
#define CHG_OK_INIT_POS                    (0)
#define DOCK_IN_INIT_POS                   (1)
#define LID_INIT_POS                       (1)
#define DISP_SW_INIT_POS                   (0)
#define DBG_CARD_INIT_POS                  (1)
#define AC_330W_PRSNT_INIT_POS             (0)
#define CHG_PROCHOTn1_INIT_POS             (1)
#define CHG_PROCHOTn2_INIT_POS             (1)
#define DC_S5_ALW_INIT_POS                 (0)
#define PD_SRC_ON_INIT_POS                 (1)
#define CHG_PROCHOT_INIT_POS               (1)
#define APU_RST_INIT_POS                   (1)
#define APU_PWROK_INIT_POS                 (0)
#define APU_THERMALTRIP_INIT_POS           (0)
#define APU_ALERT_INIT_POS                 (1)
#define SLP_S3_INIT_POS                    (1)
#define SLP_S5_INIT_POS                    (1)
#define USB1_INT_INIT_POS                  (1)
#define USB2_INT_INIT_POS                  (1)
#define IOEXP0_INIT_POS                    (1)
#define ALW_GD_INIT_POS                    (0)

#define SBRMI_SLV_ADDRESS_PKG0             (0x78 >> 1)
#define SYS_CONFIG_MAX_P3T_LIMIT           (216000)      // P3T max. 216W for Phx

#define EC_DEBUG_LED(x)     gpio_write_pin(EC_LED_N, !(x))
#define KBC_CAPS_LOCK       CAP_LED_N
#define KBC_SCROLL_LOCK     SCROLL_LED_N
#define KBC_NUM_LOCK        NUM_LED_N

/* IOEXP  */
#define DEV_PCA9535_MAX_CHIP_NUM    7
#define IOEXP_SETBIT            	dev_pca9535_setBit
#define IOEXP_SETOUTPUT         	dev_pca9535_setOutput
#define IOEXP_SMARTREAD         	dev_pca9535_smartRead
#define IOEXP_SETMODE             dev_pca9535_setPuOd

/* MP2845-SVI3  */
#define DEV_SVI3_V2               (1)
#define MP2845_I2C_PORT           I2C_2
#define MP2845_I2C_ADDRESS_ID0    (0x20)
#define MP2845_I2C_ADDRESS_ID1    (0x24)
#define SVRTABLE_CRCCHECK_UPDATE_ENABLE (1)

/* CPLD -- I2C_2 */
#define CPLD_I2C_PORT           	I2C_2
#define SCAN_I2C_PORT          	 	I2C_2

/* INA219 -- I2C_2 */
#define INA219_I2C_PORT         	I2C_2
#define INA219_I2C_ADDRESS      	(0x40)

/* ISL9241-CHARGER -- I2C_0 */
#define CHARGER_I2C_PORT        	I2C_0
#define CHARGER_I2C_ADDRESS     	(0x09)

/* SB-TSI -- I2C_7 */
#define SBTSI_I2C_PORT         	 	I2C_7
#define SBTSI_I2C_ADDRESS       	(0x4C)

/* BATTERY -- I2C_0 */
#define BATTERY_I2C_PORT 			I2C_0
#define BATTERY_I2C_ADDRESS 		(0x0B)

/* TMP432 -- I2C_7 */
#define TMP432_I2C_PORT 			I2C_7
#define TMP432_I2C_ADDRESS 			(0x4D)

/* LM95234 -- I2C_7 */
#define LM95234_I2C_PORT 			I2C_7
#define LM95234_I2C_ADDRESS 		(0x4E)

/* MAX695X-Postcode -- I2C_2 */
#define MAX695X_I2C_PORT 			I2C_2
#define MAX695X_LOW_I2C_ADDRESS 	(0x38)
#define MAX695X_HIGH_I2C_ADDRESS 	(0x39)

/* MPC-Postcode -- I2C_2 */
#define MPC_I2C_PORT 				I2C_2
#define MPC_I2C_ADDRESS 			(0x37)

/* HPI PD -- I2C_10 */
#define HPI_I2C_PORT          		I2C_0
#define I2C_HPI_ADDRESS_ID1    		(0x08)
#define I2C_HPI_ADDRESS_ID2    		(0x40)

/* TI PD -- I2C_10 */
#define TPS_I2C_PORT   				I2C_0
#define I2C_4CC_ADDRESS_P0      	(0x20)
#define I2C_4CC_ADDRESS_P1      	(0x24)
#define I2C_4CC_ADDRESS_P2       	(0x22)

/* SFH SLAVE -- I2C_10 */
#define SFH_I2C_PORT   				I2C_10
#define SFH_I2C_SLAVE_ADDRESS      	(0x58)

/* board id -- I2C_0 */
#define EEPROM_DRIVER_I2C_ADDR      (0x54)

/* DAC -- I2C_0 */
#define I2C_DAC_PWR_PORT  I2C_0

/*
 * Smart battery
 */
#define APP_SMTBTY_DEBUG_ENABLE             (1)
#define MAX_BATTERY_SUPPORTED               (1)
#define APP_BATTERY_NO_BATT_CHARGE_VOLTAGE  (12000)   // If there is no battery adjust the charger output voltage to 12V
#define APP_BATTERY_FULL_CHARGE_VOLTAGE     (13200)   /* 3-cell */
#define APP_BATTERY_MIN_BATTERY_VOLTAGE     (10176)   /* [13:6] 0x27C0; 3.4V/cell */

#define APP_BATTERY_REACTIVING_VOLTAGE      (13200)
#define APP_BATTERY_REACTIVING_CURRENT      (256)

#define APP_BATTERY_PRECHARGE_THRESHOLD     (0x30)
#define APP_BATTERY_PRECHARGE_VOLTAGE       (13200)
#define APP_BATTERY_PRECHARGE_CURRENT       (512)

#define APP_BATTERY_MAX_CHARGE_CURRENT      (3520)    /* [12:2] 0x097C; 0.5C */
#define APP_BATTERY_MAX_DISCHARGE_CURRENT   (5000)

#define MAX_CHARGER_SUPPORTED           	(2)
#define F_AC_ADAPTER_VIN_VOLTAGE        	(19000)   /* 19000mV */
#define F_AC_ADAPTER_VIN_VOLTAGE_330        (19500)   /* 19000mV */
#define F_AC_ADAPTER_130W_MAX_CURRENT   	(6848)    /* 6848mA for 130W adapter */
#define F_AC_ADAPTER_150W_MAX_CURRENT   	(7872)   /* 7552mA@19V = 143.4W adapter / 7872mA@19V = 149.56W adapter */
#define F_AC_ADAPTER_330W_MAX_CURRENT  		(16900)   /* 16900mA@19V = 321W adapter */
#define APP_SMTBTY_CAPACITY_MODE_10MWH      (1)    /* 1: 10mWh; 0: mAh */
// Charger ID
#define AC_SINK   0
#define PD_SINK   1
#define DEV_CHARGER_ID_TO_PORT(chgId)    (chgId & 0x01)

#define DEV_CHARGER_CURRENT_PORT         (gpio_read_pin(BAT_CHG1_CHG2n_SEL) ? PD_SINK : AC_SINK)
#define DEV_CHARGER_SWITCH_TO_PORT(port)         do {                                                                              \
                                         if (((port) & 0x7F) == AC_SINK || ((port) & 0x7F) == PD_SINK) {                 \
                                           while (DEV_CHARGER_CURRENT_PORT != (port & 0x7F)) {                             \
                                             gpio_write_pin(BAT_CHG1_CHG2n_SEL, (port) & 0x01);                                \
                                             k_busy_wait(5);                                                           \
                                           }                                                                             \
                                           k_busy_wait(30);                                                            \
                                         } else {                                                                        \
                                           LOG_ERR("[ASSERT] Unknow Charger port %08X", (port));                           \
                                         }                                                                               \
                                       } while (0)

/* AMD espi specific virtual wires */
#define ESPI_VWIRE_SIGNAL_Z8                   ESPI_VWIRE_SIGNAL_SLV_GPIO_0
#define ESPI_VWIRE_SIGNAL_Z9                   ESPI_VWIRE_SIGNAL_SLV_GPIO_1
#define ESPI_VWIRE_SIGNAL_Z10                  ESPI_VWIRE_SIGNAL_SLV_GPIO_2
#define ESPI_VWIRE_SIGNAL_SLP_MSC              ESPI_VWIRE_SIGNAL_SLV_GPIO_3
#define ESPI_VWIRE_SIGNAL_RTC_TIME_REQ         ESPI_VWIRE_SIGNAL_SLV_GPIO_4
#define ESPI_VWIRE_SIGNAL_CPU_TEMP_REQ         ESPI_VWIRE_SIGNAL_SLV_GPIO_5
#define ESPI_VWIRE_SIGNAL_SPI_ROM_GNT          ESPI_VWIRE_SIGNAL_SLV_GPIO_6
#define ESPI_VWIRE_SIGNAL_ATOMIC_SPI_ROM_REQ   ESPI_VWIRE_SIGNAL_SLV_GPIO_7
#define ESPI_VWIRE_SIGNAL_SPI_ROM_REQ          ESPI_VWIRE_SIGNAL_SLV_GPIO_8

#define MD_ACPI_HYPERPLANE_MAX_PLANES   (30)

/* smart pd sink path on/off */
#define PD_SINK_PATH_CTRL               (1)
/* smart prochot for DC mode hotplug PD source */
#define PD_DC_HOTPLUG_PROCHOT           (1)

/* GPIO port table */
extern uint32_t _s_autogen_PorInitTable[];

extern void board_uart_disable(void);
extern void board_uart_enable(void);


#endif /* __stxhmaple_MEC172x_H__ */
