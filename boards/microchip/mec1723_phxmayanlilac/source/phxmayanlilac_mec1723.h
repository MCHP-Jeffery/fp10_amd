/*****************************************************************************
 *
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include <soc.h>
#include <system.h>
#include "mec172x_pin.h"

#ifndef __phxmayanlilac_MEC172x_H__
#define __phxmayanlilac_MEC172x_H__

#define PLATFORM_DATA(x, y)  ((x) | ((y) << 8))

/* EC_I2Cx means EC_I2C order in CRB not in silicon */
#define EC_AC_PD_N          EC_GPIO_002  // GPIO002: High: disconnect +VIN from USBC power source; Low: let PD control the USBC power source. (Set High-Z in default. Set to O when power on reset cofnig)
#define EC_I2C3_SDA         EC_GPIO_003  // I2C00_SDA: Dedicated I2C3 SDA, 3.3V S0 power well
#define EC_I2C3_SCL         EC_GPIO_004  // I2C00_SCL: Dedicated I2C3 SCL, 3.3V S0 power well
#define PS2_CLK_TP          EC_GPIO_007  // PS2_CLK0B: Clickpad PS2 clock input
#define PS2_DAT_TP			EC_GPIO_010  // PS2_DAT0B: Clickpad PS2 data input
#define APU_PWROK           EC_GPIO_011  // GPIO011: To notify EC, all system power rails are ready.
#define EC_I2C0_SDA         EC_GPIO_012  // I2C07_SDA: Dedicated I2C0 SDA, 3.3V G3 power well
#define EC_I2C0_SCL         EC_GPIO_013  // I2C07_SCL: Dedicated I2C0 SCL, 3.3V G3 power well
#define SHD_IO3             EC_GPIO_016  // SHD_IO3: Quad SPI Controller Data 3, Shared SPI port
#define SMSC_KSI_0			EC_GPIO_017  // KSI0: Keyboard Scan Matrix Input
#define SMSC_KSI_1			EC_GPIO_020  // KSI1: Keyboard Scan Matrix Input
#define SMSC_KSI_2			EC_GPIO_021  // KSI2: Keyboard Scan Matrix Input
#define EC_18ALW_EN         EC_GPIO_022  // GPIO022: To enable system's +1.8V_ALW power rail, high active
#define EC_ALW_EN           EC_GPIO_023  // GPIO023: To enable system's ALWAYS power rails, high active
#define EC_SLP_S5_N         EC_GPIO_024  // GPIO024: To notify EC, S5 is asserted, low active
#define PM_RSMRST           EC_GPIO_025  // GPIO025: EC to reset FCH, low active.
#define SMSC_KSI_3			EC_GPIO_026  // KSI3: Keyboard Scan Matrix Input
#define SMSC_KSI_4			EC_GPIO_027  // KSI4: Keyboard Scan Matrix Input
#define SMSC_KSI_5			EC_GPIO_030  // KSI5: Keyboard Scan Matrix Input
#define SMSC_KSI_6			EC_GPIO_031  // KSI6: Keyboard Scan Matrix Input
#define SMSC_KSI_7			EC_GPIO_032  // KSI7: Keyboard Scan Matrix Input
#define SD_RESET_N          EC_GPIO_033  // GPIO033: Set OD_0 on APU_RST# falling edge; Set OD_0 in S5; Controls by BIOS
#define APU_THERM_TRIP      EC_GPIO_034  // GPIO034: EC to notify APU to shutdown due to therm event. High active
#define FANOUT0_EC          EC_GPIO_035  // PWM8: EC to drive FAN PWM signal
#define APU_ALERT_N         EC_GPIO_036  // GPIO036: To nofity EC, APU SB-TSI need service from EC. High active
#define SMSC_KSO_0			EC_GPIO_040  // GPIO040: Keyboard Scan Matrix output
#define I2C_EXP_INT0_N      EC_GPIO_042  // GPIO042: To notify EC expander0 has an interrupt triggered. low active
#define EC_BOMAKO_EN        EC_GPIO_043  // GPIO043: To enable Bus Off/ Memory maintained/ Core Off mode, high active
#define EC_LED_N            EC_GPIO_044  // GPIO044: For EC debug
#define SMSC_KSO_1			EC_GPIO_045  // GPIO045: Keyboard Scan Matrix output
#define SMSC_KSO_2			EC_GPIO_046  // GPIO046: Keyboard Scan Matrix output
#define SMSC_KSO_3			EC_GPIO_047  // GPIO047: Keyboard Scan Matrix output
#define FANTACH0_EC			EC_GPIO_050  // FAN_TACH0: Notify EC, FAN's tachometer, low active
#define WLAN_RESET_N        EC_GPIO_051  // GPIO051: Set OD_0 on APU_RST# falling edge; Set OD_0 in S5; Controls by BIOS
#define SPI_ROM_REQ         EC_GPIO_052  // GPIO052: EC&BIOS shared ROM request, high active
#define SHD_CS              EC_GPIO_055  // SHD_CS#: Quad SPI Controller Chip Select, Shared SPI port
#define SHD_CLK             EC_GPIO_056  // SHD_CLK: Quad SPI Controller Clock, Shared SPI port
#define EVAL_PWREN          EC_GPIO_057  // GPIO057: To enable Eval card's power rail, high active
#define APU_RST_N           EC_GPIO_061  // ESPI_RESET#: To notify EC that APU is reset.
#define SYSRST_N            EC_GPIO_062  // GPIO062: Indicates cold reset button had pressed, low active; Power off for now
#define EC_ESPI_ALERT_N     EC_GPIO_063  // ESPI_ALERT#: eSPI Alert signal, Low-Active. Exercised only if ALERT# is configured to be pre-sented separately from the IO1 pin
#define SPI_ROM_GNT         EC_GPIO_064  // GPIO064: ESPI bus grant from APU to EC
#define ESPI_CLK_EC         EC_GPIO_065  // ESPI_CLK: eSPI Clock
#define ESPI_EC_CS_N		EC_GPIO_066  // ESPI_CS#: eSPI Chip Select, Low-Active
#define ESPI_DAT0_EC        EC_GPIO_070  // ESPI_IO0: eSPI Data 0. Input (MOSI) in x1 Bus Mode. Else, it holds the LS data bit.
#define ESPI_DAT1_EC        EC_GPIO_071  // ESPI_IO1: eSPI Data Bus, bit 1. Output (MISO) in x1 Bus Mode. Also, by default, presents ALERT# state between frames.
#define ESPI_DAT2_EC        EC_GPIO_072  // ESPI_IO2: eSPI Data Bus, bit 2. Used only in x4 mode
#define ESPI_DAT3_EC        EC_GPIO_073  // ESPI_IO3: eSPI Data Bus, bit 3. Used only in x4 mode, as MS bit
#define PROCHOT             EC_GPIO_101  // GPIO101: EC to notify APU overheating, high active
#define KBRST_N             EC_GPIO_102  // GPIO102: EC native function, to warm reset system
#define EC_UART0_TXD        EC_GPIO_104  // UART0_TX: Default used as UART function TX
#define EC_UART0_RXD        EC_GPIO_105  // UART0_RX: Default used as UART function RX
#define EVAL_SLOT_PWR       EC_GPIO_106  // GPIO106: EC to enable Eval card's slot power, high active.
#define SMSC_KSO_4			EC_GPIO_107  // GPIO107: Keyboard Scan Matrix output
#define SMSC_KSO_5			EC_GPIO_112  // GPIO112: Keyboard Scan Matrix output
#define SMSC_KSO_6			EC_GPIO_113  // GPIO113: Keyboard Scan Matrix output
#define WWAN_RESET_N        EC_GPIO_114  // GPIO114: WWAN AUX Reset, low active
#define SLP_S3              EC_GPIO_115  // GPIO115: To notify EC, S3 is asserted, low active
#define SMSC_KSO_7			EC_GPIO_120  // GPIO120: Keyboard Scan Matrix output
#define SMSC_KSO_8			EC_GPIO_121  // GPIO121: Keyboard Scan Matrix output
#define SMSC_KSO_9			EC_GPIO_122  // GPIO122: Keyboard Scan Matrix output
#define SMSC_KSO_10 		EC_GPIO_123  // GPIO123: Keyboard Scan Matrix output
#define SMSC_KSO_11 		EC_GPIO_124  // GPIO124: Keyboard Scan Matrix output
#define SMSC_KSO_12 		EC_GPIO_125  // GPIO125: Keyboard Scan Matrix output
#define SMSC_KSO_13 		EC_GPIO_126  // GPIO126: Keyboard Scan Matrix output
#define LOM_RESET_N         EC_GPIO_127  // GPIO127: GbE AUX Reset, low active
#define EC_I2C2_SDA         EC_GPIO_130  // I2C01_SDA: Dedicated I2C3 SDA, 1.8V S5 power well
#define EC_I2C2_SCL         EC_GPIO_131  // I2C01_SCL: Dedicated I2C3 SCL, 1.8V S5 power well
#define EC_SCI_N            EC_GPIO_132  // GPIO132: EC to notify APU a system control interrupt is triggered.
#define EVAL_RESET_N        EC_GPIO_140  // GPIO140: Eval Card AUX Reset, low active
#define UART_DBG_PRNST_N    EC_GPIO_141  // GPIO141: To notify EC that UART dongle is present, low active
#define EVAL_19V_EN         EC_GPIO_142  // GPIO142: To enable EVAL's 19V power rail, high active
#define ALW_SYS_PWRGD       EC_GPIO_143  // GPIO046: To notify EC that system's ALWAYS power rails is ready, high active.
#define PM_PWRBTN           EC_GPIO_144  // GPIO144: To notify APU, power button is pressed.
#define EC_JTAG_TDI         EC_GPIO_145  // GPIO145: JTAG Test Data In
#define EC_JTAG_TDO         EC_GPIO_146  // GPIO146: JTAG Test Data Out.
#define EC_JTAG_TCK         EC_GPIO_147  // GPIO147: JTAG Test Clock
#define EC_JTAG_TMS         EC_GPIO_150  // GPIO150: JTAG Test Mode Select
#define SMSC_KSO_15 		EC_GPIO_151  // GPIO151: Keyboard Scan Matrix output
#define SMSC_KSO_14 		EC_GPIO_152  // GPIO152: Keyboard Scan Matrix output
#define NUM_LED_N           EC_GPIO_153  // LED2: To light NUM LED, low active
#define EC_I2C1_SDA         EC_GPIO_154  // I2C02_SDA: Dedicated I2C1 SDA, 3.3V S5 power well
#define EC_I2C1_SCL         EC_GPIO_155  // I2C02_SCL: Dedicated I2C1 SCL, 3.3V S5 power well
#define DT_RESET_N          EC_GPIO_156  // GPIO156: DT slot AUX Reset, low active
#define SCROLL_LED_N        EC_GPIO_157  // LED1: To light SCROLL LED, low active
#define PWRBTN_EC_IN_N      EC_GPIO_161  // GPIO161: To notify EC, power button is pressed, low active
#define CHG_ACOK            EC_GPIO_162  // GPIO162: To notify EC, AC is present
#define AC_PWR_PRNST_N      EC_GPIO_175  // GPIO175: To notify EC, AC power is present, active low
#define EC_TRACEDATA0       EC_GPIO_200  // GPIO200: JTAG Test Data Out 0
#define EC_TRACEDATA1       EC_GPIO_201  // GPIO201: JTAG Test Data Out 1
#define EC_TRACEDATA2       EC_GPIO_202  // GPIO202: JTAG Test Data Out 2
#define EC_TRACEDATA3       EC_GPIO_203  // GPIO203: JTAG Test Data Out 3
#define X1_SLOT_PWREN       EC_GPIO_205  // GPIO205: To enable x1 slot power, high active
#define DDR5_PWR_EN         EC_GPIO_205  // GPIO205: To enable DDR5 SODIMM PMIC, high active
#define DDR5_SODIMM_PWR_EN  EC_GPIO_206  // GPIO206: To enable DDR5 SODIMM VIN +5V_SUS, high active
#define CHG_PROCHOT_N       EC_GPIO_207  // GPIO207: To notify EC that charger is overheating, low active
#define EC_SLP_S3_S0A3_N    EC_GPIO_221  // GPIO221: EC to enable/disable system S0 power rails.
#define SHD_IO0             EC_GPIO_223  // SHD_IO0: Quad SPI Controller Data 0, Shared SPI port
#define SHD_IO1             EC_GPIO_224  // SHD_IO1: Quad SPI Controller Data 1, Shared SPI port
#define CAP_LED_N           EC_GPIO_226  // LED3: To light CAP LED, low active
#define SHD_IO2             EC_GPIO_227  // SHD_IO2: Quad SPI Controller Data 2, Shared SPI port
#define BAT_IN_N            EC_GPIO_240  // GPIO240: Notify EC that battery is present, low active
#define USBC1_I2C_INT_N     EC_GPIO_241  // GPIO241: To notify EC, USB PD controller 1 need service from EC
#define USBC2_I2C_INT_N     EC_GPIO_242  // GPIO242: To notify EC, USB PD controller 2 need service from EC
#define EC_PWRBRK_N         EC_GPIO_243  // GPIO243: To reduce PCIe device's power dissipation, low active
#define EVAL_PWRGD          EC_GPIO_244  // GPIO244: To notify EC that charger is overheating, low active
#define SLP_S5              EC_GPIO_245  // GPIO245: To notify EC, S5 is asserted, low active
#define X1_SLOT_RST_N       EC_GPIO_246  // GPIO246: PCIe x1 slot AUX Reset, low active
#define MPM_EVENT_N         EC_GPIO_254  // GPIO254: Wireless Manageability Processor interrupt, low active
#define PD_SOURCE_ON_N      EC_GPIO_255  // GPIO255: To notify EC, USBC power source is turned on or not

/*******************
 * ACPI
 *******************/
/*******************
 * BAT_CHG
 *******************/
#define POR_INIT_BAT_CHG         \
	BAT_IN_N,                     CHG_ACOK,                     CHG_PROCHOT_N,                 EC_SCI_N

/*******************
 * DBG
 *******************/
#define POR_INIT_DBG             \
	EC_LED_N,                     EC_UART0_RXD,                 EC_UART0_TXD

/*******************
 * GPIO
 *******************/
#define POR_INIT_GPIO            \
	AC_PWR_PRNST_N,               EC_BOMAKO_EN,                 EC_AC_PD_N,                   EC_I2C0_SCL,                  \
    EC_I2C0_SDA,                  EC_I2C1_SCL,                  EC_I2C1_SDA,                  EC_I2C2_SCL,                  \
    EC_I2C2_SDA,                  EC_I2C3_SCL,                  EC_I2C3_SDA,                  EVAL_19V_EN,                  \
	EC_PWRBRK_N,                  EVAL_PWREN,                   EVAL_PWRGD,                   EVAL_SLOT_PWR,                \
    I2C_EXP_INT0_N,               MPM_EVENT_N,                  X1_SLOT_PWREN,                USBC2_I2C_INT_N,              \
    PD_SOURCE_ON_N,               UART_DBG_PRNST_N,             USBC1_I2C_INT_N

/*******************
 * JTAG
 *******************/
#define POR_INIT_JTAG            \
    EC_JTAG_TCK,                  EC_JTAG_TDI,                  EC_JTAG_TDO,                  EC_JTAG_TMS,                  \
    EC_TRACEDATA0,                EC_TRACEDATA1,                EC_TRACEDATA2,                EC_TRACEDATA3

/*******************
 * Keyboard
 *******************/
#define POR_INIT_Keyboard        \
    CAP_LED_N,                    NUM_LED_N,                    SCROLL_LED_N,                 SMSC_KSI_0,                   \
    SMSC_KSI_1,                   SMSC_KSI_2,                   SMSC_KSI_3,                   SMSC_KSI_4,                   \
    SMSC_KSI_5,                   SMSC_KSI_6,                   SMSC_KSI_7,                   SMSC_KSO_0,                   \
    SMSC_KSO_1,                   SMSC_KSO_10,                  SMSC_KSO_11,                  SMSC_KSO_12,                  \
    SMSC_KSO_13,                  SMSC_KSO_14,                  SMSC_KSO_15,                  SMSC_KSO_2,                   \
    SMSC_KSO_3,                   SMSC_KSO_4,                   SMSC_KSO_5,                   SMSC_KSO_6,                   \
    SMSC_KSO_7,                   SMSC_KSO_8,                   SMSC_KSO_9

#define KEYBOARD_KSI_LIST    \
    SMSC_KSI_0,                   SMSC_KSI_1,                   SMSC_KSI_2,                   SMSC_KSI_3,                   \
    SMSC_KSI_4,                   SMSC_KSI_5,                   SMSC_KSI_6,                   SMSC_KSI_7

#define KEYBOARD_KSO_LIST    \
    SMSC_KSO_0,                   SMSC_KSO_1,                   SMSC_KSO_2,                   SMSC_KSO_3,                   \
    SMSC_KSO_4,                   SMSC_KSO_5,                   SMSC_KSO_6,                   SMSC_KSO_7,                   \
    SMSC_KSO_8,                   SMSC_KSO_9,                   SMSC_KSO_10,                  SMSC_KSO_11,                  \
    SMSC_KSO_12,                  SMSC_KSO_13,                  SMSC_KSO_14,                  SMSC_KSO_15

/*******************
 * Mouse
 *******************/
#define POR_INIT_Mouse           \
    PS2_CLK_TP,                   PS2_DAT_TP

/*******************
 * PWRSEQ
 *******************/
#define POR_INIT_PWRSEQ          \
    APU_PWROK,                    APU_RST_N,                    DDR5_SODIMM_PWR_EN,           DT_RESET_N,                   \
    EC_18ALW_EN,                  EC_ALW_EN,                    EC_SLP_S3_S0A3_N,             EC_SLP_S5_N,                  \
    EVAL_RESET_N,                 KBRST_N,                      LOM_RESET_N,                  PM_PWRBTN,                    \
	PWRBTN_EC_IN_N,               PM_RSMRST,                    SD_RESET_N,                   SLP_S3,                       \
    SLP_S5,                       ALW_SYS_PWRGD,                SYSRST_N,                     WLAN_RESET_N,                 \
    WWAN_RESET_N,                 X1_SLOT_RST_N

/*******************
 * SYS_BUS
 *******************/
#define POR_INIT_SYS_BUS         \
    EC_ESPI_ALERT_N,              SHD_CLK,                      SHD_CS,                       SHD_IO0,                      \
    SHD_IO1,                   	  SHD_IO2,                      SHD_IO3,                      ESPI_CLK_EC,                  \
    ESPI_DAT0_EC,                 ESPI_DAT1_EC,                 ESPI_DAT2_EC,                 ESPI_DAT3_EC,                 \
    ESPI_EC_CS_N,                 SPI_ROM_GNT,                  SPI_ROM_REQ

/*******************
 * THREMAL
 *******************/
#define POR_INIT_THREMAL         \
    APU_ALERT_N,                  PROCHOT,                      APU_THERM_TRIP,               FANOUT0_EC,                   \
    FANTACH0_EC

/*******************
 * APU Power OK
 *******************/
#define PIN_LIST_DRIVER_TO_HIGH_AFTER_APU_PWROK \
     WLAN_RESET_N,               WWAN_RESET_N,                 LOM_RESET_N,                   DT_RESET_N,                   \
     SD_RESET_N,                 X1_SLOT_RST_N,                X1_SLOT_PWREN,                 GPIO_PIN_NULL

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
#define BAT_IN_INIT_POS                    (1)
#define CHG_OK_INIT_POS                    (0)
#define DOCK_IN_INIT_POS                   (1)
#define LID_INIT_POS                       (1)
#define DBG_CARD_INIT_POS                  (1)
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

/* Runtime GPIO settings */

#define GPIO_RUNTIME_SWITCH_G3                                                                        \
	{ SD_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { EC_BOMAKO_EN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_OFF },\
    { WLAN_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { EVAL_PWREN,		GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { EC_ESPI_ALERT_N,	GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_CLK_EC,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_EC_CS_N,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT0_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT1_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT2_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT3_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { EVAL_SLOT_PWR,	GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { WWAN_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { EVAL_RESET_N,		GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { LOM_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_OFF },\
    { DT_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { EVAL_19V_EN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_OFF },\
    { X1_SLOT_PWREN,	GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { CHG_PROCHOT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_OFF },\
    { X1_SLOT_RST_N,	GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },\

#define GPIO_RUNTIME_SWITCH_S5S4                                                                      \
    { EC_ESPI_ALERT_N,	GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_CLK_EC,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_EC_CS_N,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT0_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT1_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT2_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT3_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { CHG_PROCHOT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_OFF },\

#define GPIO_RUNTIME_SWITCH_S3                                                                        \
    { EC_ESPI_ALERT_N,	GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_CLK_EC,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_EC_CS_N,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT0_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT1_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT2_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { ESPI_DAT3_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },\
    { CHG_PROCHOT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_OFF },\

#define GPIO_RUNTIME_SWITCH_S0                                                                        \
    { CHG_PROCHOT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },\

#define IOEXP_SETBIT            	dev_pca9535_setBit
#define IOEXP_SETOUTPUT         	dev_pca9535_setOutput
#define IOEXP_SMARTREAD         	dev_pca9535_smartRead
#define IOEXP_SETMODE               dev_pca9535_setPuOd

/* MP2845-SVI3  */
#define DEV_SVI3_V2               (0)
#define MP2845_I2C_PORT         	I2C_2
#define MP2845_I2C_ADDRESS      	(0x20)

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
#define SBTSI_I2C_ADDRESS       	(0x98 >> 1)

/* BATTERY -- I2C_0 */
#define BATTERY_I2C_PORT 			I2C_0
#define BATTERY_I2C_ADDRESS 		(0x0B)

/* TMP432 -- I2C_7 */
#define TMP432_I2C_PORT 			I2C_7
#define TMP432_I2C_ADDRESS 			(0x9A >> 1)

/* MAX695X-Postcode -- I2C_2 */
#define MAX695X_I2C_PORT 			I2C_2
#define MAX695X_LOW_I2C_ADDRESS 	(0x38)
#define MAX695X_HIGH_I2C_ADDRESS 	(0x39)

/* MPC-Postcode -- I2C_2 */
#define MPC_I2C_PORT 				I2C_2
#define MPC_I2C_ADDRESS 			(0x37)

/* HPI PD -- I2C_10 */
#define HPI_I2C_PORT          		I2C_10
#define I2C_HPI_ADDRESS_ID1    		(0x08)
#define I2C_HPI_ADDRESS_ID2    		(0x40)

/* TI PD -- I2C_10 */
#define TPS_I2C_PORT   				I2C_10
#define I2C_4CC_ADDRESS_P0      	(0x20)
#define I2C_4CC_ADDRESS_P1      	(0x24)
#define I2C_4CC_ADDRESS_P2      	(0x21)

/* SFH SLAVE -- I2C_0 */
#define SFH_I2C_PORT   				I2C_0
#define SFH_I2C_SLAVE_ADDRESS      	(0x58)

/*
 * Smart battery
 */
#define APP_SMTBTY_DEBUG_ENABLE           (1)
#define MAX_BATTERY_SUPPORTED             (1)
#define APP_BATTERY_FULL_CHARGE_VOLTAGE   (13200)   /* 3-cell */
#define APP_BATTERY_MIN_BATTERY_VOLTAGE   (10176)   /* [13:6] 0x27C0; 3.4V/cell */

#define APP_BATTERY_REACTIVING_VOLTAGE    (13200)
#define APP_BATTERY_REACTIVING_CURRENT    (256)

#define APP_BATTERY_PRECHARGE_THRESHOLD   (0x30)
#define APP_BATTERY_PRECHARGE_VOLTAGE     (13200)
#define APP_BATTERY_PRECHARGE_CURRENT     (512)

#define APP_BATTERY_MAX_CHARGE_CURRENT    (2428)    /* [12:2] 0x097C; 0.5C */
#define APP_BATTERY_MAX_DISCHARGE_CURRENT (5000)

#define MAX_CHARGER_SUPPORTED           (1)
#define F_AC_ADAPTER_VIN_VOLTAGE        (19000)   /* 19000mV */
#define F_AC_ADAPTER_130W_MAX_CURRENT   (6848)    /* 6848mA for 130W adapter */
#define F_AC_ADAPTER_150W_MAX_CURRENT   (7872)    /* 7552mA@19V = 143.4W adapter / 7872mA@19V = 149.56W adapter */
#define APP_SMTBTY_CAPACITY_MODE_10MWH     (1)    /* 1: 10mWh; 0: mAh */
#define CHGID  0  /* define a dummy charger ID */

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

/* GPIO port table */
extern uint32_t _s_autogen_PorInitTable[];

/**
 * @brief change GPIO group status based on power sequence
 *
 * @param current power sequence status
 * @retval void
 */
void __autoGen_runtimeGpioSwitching (enum system_power_state pwr_state);

/***********************************************************************
 *                                                                     *
 * Forward declaration for EC ACPI space handlers                      *
 *                                                                     *
 ***********************************************************************/
extern void Board_Gpio_AcpiHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data);

extern void board_uart_disable(void);

extern void board_uart_enable(void);


#endif /* __phxmayanlilac_MEC172x_H__ */
