/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __GPIOAUGOGEN_H__
#define __GPIOAUGOGEN_H__

#include <zephyr.h>
#include <system.h>

/***********************************************************************
 *                                                                     *
 * PIN CTRL INDEX definition sort by category                          *
 *                                                                     *
 ***********************************************************************/

/*******************
 * MISC 
 *******************/
#define SUSCLK_EC                EC_GPIO_165 // 32KHZ_IN     | J1.27    |            | Reserved susclk for EC
#define TP                       EC_GPIO_204 // GPIO         | J3.16    |            | Reserved for ADC

#define POR_INIT_MISC            \
    SUSCLK_EC,                    TP

/*******************
 * ACPI 
 *******************/
#define EC_SCI_N                 EC_GPIO_132 // GPIO132      | J1.23    |            | EC to notify APU a system control interrupt is triggered.

#define POR_INIT_ACPI            \
    EC_SCI_N

/*******************
 * BAT_CHG 
 *******************/
#define BAT_CHG1_CHG2n_SEL       EC_GPIO_205 // GPIO205      | J4.14    | GPIO33_23  | To select which battery charger to access. High -- charger1, low-- charger2 
#define BAT_IN_N                 EC_GPIO_240 // GPIO240      | J4.15    | GPIO33_13  | Notify EC that battery is present, low active
#define CHG_ACOK                 EC_GPIO_162 // GPIO162      | J3.8     |            | To notify EC, AC is present
#define CHG_PROCHOT_N            EC_GPIO_207 // GPIO207      | J4.20    | GPIO33_25  | Notify EC that charger is overheating, low active

#define POR_INIT_BAT_CHG         \
    BAT_CHG1_CHG2n_SEL,           BAT_IN_N,                     CHG_ACOK,                     CHG_PROCHOT_N

/*******************
 * DBG 
 *******************/
#define EC_LED_N                 EC_GPIO_044 // GPIO044      | J6.21    | GPIO33_10  | Storage acitve indication
#define EC_UART0_RXD             EC_GPIO_105 // UART0_RX     | J6.30    |            | Default used as UART function RX
#define EC_UART0_TXD             EC_GPIO_104 // UART0_TX     | J6.28    |            | Default used as UART function TX

#define POR_INIT_DBG             \
    EC_LED_N,                     EC_UART0_RXD,                 EC_UART0_TXD

/*******************
 * DevCtrl 
 *******************/
#define EVAL_RESET_N             EC_GPIO_140 // GPIO140      | J6.9     | GPIO33_4   | EVAL AUX Reset, low active
#define WWAN_RESET_N             EC_GPIO_114 // GPIO114      | J6.3     | GPIO33_1   | WWAN AUX Reset, low active

#define POR_INIT_DevCtrl         \
    EVAL_RESET_N,                 WWAN_RESET_N

/*******************
 * GPIO 
 *******************/
#define AC_PWR_PRNST_N           EC_GPIO_175 // GPIO175      | J6.13    | GPIO33_6   | To notify EC that AC power source is present, low active
#define EC_BOMAKO_EN             EC_GPIO_043 // GPIO043      | J6.23    | GPIO33_11  | To enable a mode that GPU Off, local memory maintained in self-refresh, high active
#define EC_I2C0_SCL              EC_GPIO_013 // I2C07_SCL    | J6.2     |            | EC I2C0 SCL
#define EC_I2C0_SDA              EC_GPIO_012 // I2C07_SDA    | J6.6     |            | EC I2C0 SDA
#define EC_I2C1_SCL              EC_GPIO_155 // I2C02_SCL    | J6.8     |            | EC I2C1 SCL
#define EC_I2C1_SDA              EC_GPIO_154 // I2C02_SDA    | J6.12    |            | EC I2C1 SDA
#define EC_I2C2_SCL              EC_GPIO_131 // I2C01_SCL    | J6.14    |            | EC I2C2 SCL
#define EC_I2C2_SDA              EC_GPIO_130 // I2C01_SDA    | J6.18    |            | EC I2C2 SDA
#define EC_I2C3_SCL              EC_GPIO_004 // I2C00_SCL    | J6.20    |            | EC I2C3 SCL
#define EC_I2C3_SDA              EC_GPIO_003 // I2C00_SDA    | J6.24    |            | EC I2C3 SDA
#define EC_PWRBRK_N              EC_GPIO_246 // GPIO246      | J4.4     | GPIO33_19  | To notify EC the type of the card inserted in PCIe x8 slot
#define ESPI_SAF_DETECT          EC_GPIO_067 // GPIO067      | .        |            | EC shared ROM identify 1: MAFS, 0: SAFS
#define EVAL_19V_EN              EC_GPIO_142 // GPIO142      | J4.12    | GPIO33_22  | To enable EVAL's 19V power rail, high active
#define EVAL_PWRBRK_N            EC_GPIO_243 // GPIO243      | J3.18    | GPIO33_16  | To reduce PCIe device's power dissipation, low active
#define EVAL_PWREN               EC_GPIO_057 // GPIO057      | J6.17    | GPIO33_8   | To enable Eval card's power rail, high active
#define EVAL_PWRGD               EC_GPIO_244 // GPIO244      | J3.20    | GPIO33_17  | Notify EC, EVAL card's power is ready, high active
#define EVAL_SLOT_PWR            EC_GPIO_106 // GPIO106      | J6.19    | GPIO33_9   | To enable Eval slot's power rail, high active; Alias as M2_SSD2_PWREN on Birman SLT
#define GPIO156                  EC_GPIO_156 // GPIO156      | J6.7     |            | GPIO156
#define I2C_EXP_INT0_N           EC_GPIO_042 // GPIO042      | J4.13    | GPIO33_12  | To notify EC expander0 has an interrupt triggered. low active
#define TPAD_KB_BL               EC_GPIO_010 // GPIO010      | J6.27    |            | default high, low active
#define TPAD_TYPING_GUARD        EC_GPIO_007 // GPIO007      | J6.25    |            | default high, low activepalm rejection algorithm on the touchpad. THE I/O lets us know when there is a key activity, in order for us to ?judge? palm activity on the pad FW security is for reprogramming the FW image on the touchpad
#define UART0_INTn_EC_UDC        EC_GPIO_206 // GPIO206      | J4.18    | GPIO33_24  | UART0 interrupt from EC to UDC
#define UART_DBG_PRNST_N         EC_GPIO_141 // GPIO141      | J4.10    | GPIO33_21  | Notify EC that UART dongle is present, low active
#define USBC1_I2C_INT_N          EC_GPIO_241 // GPIO241      | J4.17    | GPIO33_14  | To notify EC, USB PD controller0 need service from EC
#define USBC2_I2C_INT_N          EC_GPIO_242 // GPIO242      | J4.19    | GPIO33_15  | To notify EC, USB PD controller1 need service from EC

#define POR_INIT_GPIO            \
    AC_PWR_PRNST_N,               EC_BOMAKO_EN,                 EC_I2C0_SCL,                  EC_I2C0_SDA,                  \
    EC_I2C1_SCL,                  EC_I2C1_SDA,                  EC_I2C2_SCL,                  EC_I2C2_SDA,                  \
    EC_I2C3_SCL,                  EC_I2C3_SDA,                  EC_PWRBRK_N,                  ESPI_SAF_DETECT,              \
    EVAL_19V_EN,                  EVAL_PWRBRK_N,                EVAL_PWREN,                   EVAL_PWRGD,                   \
    EVAL_SLOT_PWR,                GPIO156,                      I2C_EXP_INT0_N,               TPAD_KB_BL,                   \
    TPAD_TYPING_GUARD,            UART0_INTn_EC_UDC,            UART_DBG_PRNST_N,             USBC1_I2C_INT_N,              \
    USBC2_I2C_INT_N

/*******************
 * JTAG 
 *******************/
#define EC_JTAG_TCK              EC_GPIO_147 // GPIO         | .        |            | JTAG Test Clock
#define EC_JTAG_TDI              EC_GPIO_145 // GPIO         | .        |            | JTAG Test Data In
#define EC_JTAG_TDO              EC_GPIO_146 // GPIO         | .        |            | JTAG Test Data Out.
#define EC_JTAG_TMS              EC_GPIO_150 // GPIO         | .        |            | JTAG Test Mode Select
#define EC_TRACEDATA0            EC_GPIO_200 // GPIO         | .        |            | JTAG Test Data Out 0
#define EC_TRACEDATA1            EC_GPIO_201 // GPIO         | .        |            | JTAG Test Data Out 1
#define EC_TRACEDATA2            EC_GPIO_202 // GPIO         | .        |            | JTAG Test Data Out 2
#define EC_TRACEDATA3            EC_GPIO_203 // GPIO         | .        |            | JTAG Test Data Out 3

#define POR_INIT_JTAG            \
    EC_JTAG_TCK,                  EC_JTAG_TDI,                  EC_JTAG_TDO,                  EC_JTAG_TMS,                  \
    EC_TRACEDATA0,                EC_TRACEDATA1,                EC_TRACEDATA2,                EC_TRACEDATA3

/*******************
 * Keyboard 
 *******************/
#define CAP_LED_N                EC_GPIO_226 // GPIO226      | J5.25    |            | To light CAP LED, low active
#define NDF                      EC_GPIO_015 // GPIO015      | J5.11    |            | Keyboard Scan Matrix output
#define NDF_2                    EC_GPIO_222 // GPIO222      | J5.13    |            | Keyboard Scan Matrix output
#define NUM_LED_N                EC_GPIO_153 // GPIO153      | J5.27    |            | To light NUM LED, low active
#define SCROLL_LED_N             EC_GPIO_157 // GPIO157      | J5.29    |            | To light SCROLL LED, low active
#define SMSC_KSI_0               EC_GPIO_017 // KSI0         | J5.2     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_1               EC_GPIO_020 // KSI1         | J5.4     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_2               EC_GPIO_021 // KSI2         | J5.6     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_3               EC_GPIO_026 // KSI3         | J5.8     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_4               EC_GPIO_027 // KSI4         | J5.10    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_5               EC_GPIO_030 // KSI5         | J5.12    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_6               EC_GPIO_031 // KSI6         | J5.14    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_7               EC_GPIO_032 // KSI7         | J5.16    |            | Keyboard Scan Matrix Input
#define SMSC_KSO_0               EC_GPIO_040 // GPIO040      | J5.18    |            | Keyboard Scan Matrix output
#define SMSC_KSO_1               EC_GPIO_045 // GPIO045      | J3.18    | MDU_10K_PU | Keyboard Scan Matrix output
#define SMSC_KSO_10              EC_GPIO_123 // GPIO123      | J1.23    |            | Keyboard Scan Matrix output
#define SMSC_KSO_11              EC_GPIO_124 // GPIO124      | J6.3     |            | Keyboard Scan Matrix output
#define SMSC_KSO_12              EC_GPIO_125 // GPIO125      | J3.9     |            | Keyboard Scan Matrix output
#define SMSC_KSO_13              EC_GPIO_126 // GPIO126      | J6.9     |            | Keyboard Scan Matrix output
#define SMSC_KSO_14              EC_GPIO_152 // GPIO152      | J5.9     |            | Keyboard Scan Matrix output
#define SMSC_KSO_15              EC_GPIO_151 // GPIO151      | J5.19    |            | Keyboard Scan Matrix output
#define SMSC_KSO_2               EC_GPIO_046 // GPIO046      | J3.22    |            | Keyboard Scan Matrix output
#define SMSC_KSO_3               EC_GPIO_047 // GPIO047      | J3.24    |            | Keyboard Scan Matrix output
#define SMSC_KSO_4               EC_GPIO_107 // GPIO107      | J5.26    |            | Keyboard Scan Matrix output
#define SMSC_KSO_5               EC_GPIO_112 // GPIO112      | J5.28    |            | Keyboard Scan Matrix output
#define SMSC_KSO_6               EC_GPIO_113 // GPIO113      | J5.1     |            | Keyboard Scan Matrix output
#define SMSC_KSO_7               EC_GPIO_120 // GPIO120      | J5.3     |            | Keyboard Scan Matrix output
#define SMSC_KSO_8               EC_GPIO_121 // GPIO121      | J6.15    |            | Keyboard Scan Matrix output
#define SMSC_KSO_9               EC_GPIO_122 // GPIO122      | J3.15    |            | Keyboard Scan Matrix output

#define POR_INIT_Keyboard        \
    CAP_LED_N,                    NDF,                          NDF_2,                        NUM_LED_N,                    \
    SCROLL_LED_N,                 SMSC_KSI_0,                   SMSC_KSI_1,                   SMSC_KSI_2,                   \
    SMSC_KSI_3,                   SMSC_KSI_4,                   SMSC_KSI_5,                   SMSC_KSI_6,                   \
    SMSC_KSI_7,                   SMSC_KSO_0,                   SMSC_KSO_1,                   SMSC_KSO_10,                  \
    SMSC_KSO_11,                  SMSC_KSO_12,                  SMSC_KSO_13,                  SMSC_KSO_14,                  \
    SMSC_KSO_15,                  SMSC_KSO_2,                   SMSC_KSO_3,                   SMSC_KSO_4,                   \
    SMSC_KSO_5,                   SMSC_KSO_6,                   SMSC_KSO_7,                   SMSC_KSO_8,                   \
    SMSC_KSO_9


#define KEYBOARD_KSI_LIST    \
    SMSC_KSI_0,                   SMSC_KSI_1,                   SMSC_KSI_2,                   SMSC_KSI_3,                   \
    SMSC_KSI_4,                   SMSC_KSI_5,                   SMSC_KSI_6,                   SMSC_KSI_7

#define KEYBOARD_KSO_LIST    \
    SMSC_KSO_0,                   SMSC_KSO_1,                   SMSC_KSO_2,                   SMSC_KSO_3,                   \
    SMSC_KSO_4,                   SMSC_KSO_5,                   SMSC_KSO_6,                   SMSC_KSO_7,                   \
    SMSC_KSO_8,                   SMSC_KSO_9,                   SMSC_KSO_10,                  SMSC_KSO_11,                  \
    SMSC_KSO_12,                  SMSC_KSO_13,                  SMSC_KSO_14,                  SMSC_KSO_15

/*******************
 * PERIPHERAL_INT 
 *******************/
#define SMIn_INTn_TURNER_EC      EC_GPIO_002 // GPIO002      | J4.2     | GPIO18_02  | Interrupt from Turner card to notify EC that slave need service from host

#define POR_INIT_PERIPHERAL_INT    \
    SMIn_INTn_TURNER_EC

/*******************
 * PWRSEQ 
 *******************/
#define ALW_SYS_PWRGD            EC_GPIO_143 // GPIO143      | J3.12    |            | To notify EC that system's ALWAYS power rails is ready, high active.
#define APU_PWROK                EC_GPIO_011 // GPIO011      | J3.3     |            | To notify EC, all system power rails are ready.
#define APU_RST_N                EC_GPIO_061 // ESPI_RESET#  | J3.1     |            | APU to reset eSPI slave, low active
#define EC_18ALW_EN              EC_GPIO_022 // GPIO022      | J4.3     |            | To enable system's +1.8V_ALW power rail, high active
#define EC_ALW_EN                EC_GPIO_023 // GPIO023      | J4.1     |            | To enable system's ALWAYS power rails, high active
#define EC_SLP_S3_S0A3_N         EC_GPIO_221 // GPIO221      | J3.17    |            | EC to enable/disable system S0 power rails.
#define EC_SLP_S5_N              EC_GPIO_024 // GPIO024      | J3.19    |            | EC to enable/disable system S5 power rails.
#define GPIO100                  EC_GPIO_100 // GPIO100      | .        | TP3        | EC to reset FCH, low active.
#define KBRST_N                  EC_GPIO_102 // GPIO102      | J4.5     |            | EC to Warm reset APU, low active
#define LOM_RESET_N              EC_GPIO_127 // GPIO127      | J6.5     | GPIO33_2   | LOM AUX Reset, low active
#define MPM_EVENT_N              EC_GPIO_254 // GPIO254      | J4.8     | GPIO33_20  | Wireless Manageability Processor interrupt, low active
#define PM_PWRBTN                EC_GPIO_144 // GPIO144      | J3.9     |            | To notify APU, power button is pressed.
#define PM_RSMRST                EC_GPIO_025 // GPIO025      | .        | TP3        | EC to reset FCH, low active.
#define PWRBTN_EC_IN_N           EC_GPIO_161 // GPIO161      | J3.11    |            | To notify EC, power button is pressed, low active
#define SD_RESET_N               EC_GPIO_033 // GPIO033      | J6.11    | GPIO33_5   | SD AUX Reset, low active
#define SLP_S3                   EC_GPIO_115 // GPIO115      | J3.13    |            | To notify EC, S3 is asserted, low active
#define SLP_S5                   EC_GPIO_245 // GPIO245      | J3.15    |            | EC to enable/disable system S3 power rails.
#define SYSRST_N                 EC_GPIO_062 // GPIO062      | J4.7     |            | EC to cold reset APU, low active
#define WLAN_RESET_N             EC_GPIO_051 // GPIO051      | J6.1     | GPIO33_0   | EC will keep S0 PCIe aux reset status during go into or resume from S0i3, this is to save and restore original device status. PCIe global reset will be used for PCIe trainging sequence (parallel mode) control.

#define POR_INIT_PWRSEQ          \
    ALW_SYS_PWRGD,                APU_PWROK,                    APU_RST_N,                    EC_18ALW_EN,                  \
    EC_ALW_EN,                    EC_SLP_S3_S0A3_N,             EC_SLP_S5_N,                  GPIO100,                      \
    KBRST_N,                      LOM_RESET_N,                  MPM_EVENT_N,                  PM_PWRBTN,                    \
    PM_RSMRST,                    PWRBTN_EC_IN_N,               SD_RESET_N,                   SLP_S3,                       \
    SLP_S5,                       SYSRST_N,                     WLAN_RESET_N

/*******************
 * PwrSrcCtrl 
 *******************/
#define PD_SOURCE_ON_N           EC_GPIO_255 // GPIO255      | J6.15    | GPIO33_7   | To notify EC that PD power source is present, low active
#define PROCHOT                  EC_GPIO_101 // GPIO101      | J3.4     |            | EC to notify APU overheating, low active

#define POR_INIT_PwrSrcCtrl      \
    PD_SOURCE_ON_N,               PROCHOT

/*******************
 * SYS_BUS 
 *******************/
#define EC_ESPI_ALERT_N          EC_GPIO_063 // ESPI_ALERT#  | J1.5     |            | eSPI Alert signal, Low-Active. Exercised only if ALERT# is configured to be pre-sented separately from the IO1 pin
#define ESPI_CLK_EC              EC_GPIO_065 // ESPI_CLK     | J1.2     |            | eSPI Clock 
#define ESPI_DAT0_EC             EC_GPIO_070 // ESPI_IO0     | J1.6     |            | eSPI Data Bus, bit 0. Input (MOSI) in x1 Bus Mode. Else, it holds the LS data bit. 
#define ESPI_DAT1_EC             EC_GPIO_071 // ESPI_IO1     | J1.8     |            | eSPI Data Bus, bit 1. Output (MISO) in x1 Bus Mode. Also, by default, presents ALERT# state between frames. 
#define ESPI_DAT2_EC             EC_GPIO_072 // ESPI_IO2     | J1.12    |            | eSPI Data Bus, bit 2. Used only in x4 mode
#define ESPI_DAT3_EC             EC_GPIO_073 // ESPI_IO3     | J1.14    |            | eSPI Data Bus, bit 3. Used only in x4 mode, as MS bit
#define ESPI_EC_CS_N             EC_GPIO_066 // ESPI_CS#     | J1.7     |            | eSPI Chip Select, Low-Active
#define SHD_CLK                  EC_GPIO_056 // SHD_CLK      | J1.18    |            | Quad SPI Controller Clock, Shared SPI port
#define SHD_CS                   EC_GPIO_055 // SHD_CS0#     | J3.7     |            | Quad SPI Controller Chip Select, Shared SPI port. 172x: Boot Source select strap, must use as RSMRST# for MAFS.
#define SHD_IO0                  EC_GPIO_223 // SHD_IO0      | J1.24    |            | Quad SPI Controller Data 0, Shared SPI port
#define SHD_IO1                  EC_GPIO_224 // SHD_IO1      | J1.20    |            | Quad SPI Controller Data 1, Shared SPI port
#define SHD_IO2                  EC_GPIO_227 // SHD_IO2      | J1.30    |            | Quad SPI Controller Data 2, Shared SPI port
#define SHD_IO3                  EC_GPIO_016 // SHD_IO3      | J1.16    |            | Quad SPI Controller Data 3, Shared SPI port
#define SPI_ROM_GNT              EC_GPIO_064 // GPIO064      | J1.1     |            | SPI bus grant from APU to EC
#define SPI_ROM_REQ              EC_GPIO_052 // GPIO052      | J1.3     |            | EC to notify APU that EC need to use ROM.

#define POR_INIT_SYS_BUS         \
    EC_ESPI_ALERT_N,              ESPI_CLK_EC,                  ESPI_DAT0_EC,                 ESPI_DAT1_EC,                 \
    ESPI_DAT2_EC,                 ESPI_DAT3_EC,                 ESPI_EC_CS_N,                 SHD_CLK,                      \
    SHD_CS,                       SHD_IO0,                      SHD_IO1,                      SHD_IO2,                      \
    SHD_IO3,                      SPI_ROM_GNT,                  SPI_ROM_REQ

/*******************
 * THERMAL 
 *******************/
#define APU_ALERT_N              EC_GPIO_036 // GPIO036      | J3.2     |            | To nofity EC, APU SB-TSI need service from EC
#define APU_THERM_TRIP           EC_GPIO_034 // GPIO034      | J3.5     |            | To notify EC that APU is shutdown
#define FANOUT0_EC               EC_GPIO_035 // PWM8         | J5.11    |            | EC to drive FAN PWM signal
#define FANTACH0_EC              EC_GPIO_050 // ICT0_TACH0   | J4.9     |            | Notify EC, FAN's tachometer, low active

#define POR_INIT_THERMAL         \
    APU_ALERT_N,                  APU_THERM_TRIP,               FANOUT0_EC,                   FANTACH0_EC

/*******************
 * UNUSED 
 *******************/
#define GPIO000                  EC_GPIO_000 // GPIO000      | .        | TP8        | Not connected
#define GPIO014                  EC_GPIO_014 // GPIO014      | .        |            | 
#define GPIO053                  EC_GPIO_053 // GPIO053      | .        | TP7        | Not connected
#define GPIO054                  EC_GPIO_054 // GPIO054      | .        | TP10       | Not connected
#define GPIO060                  EC_GPIO_060 // GPIO060      | J4.5     |            | Not connected
#define GPIO170                  EC_GPIO_170 // GPIO170      | J3.4     |            | Not connected
#define GPIO171                  EC_GPIO_171 // GPIO171      | .        |            | Not connected

#define POR_INIT_UNUSED          \
    GPIO000,                      GPIO014,                      GPIO053,                      GPIO054,                      \
    GPIO060,                      GPIO170,                      GPIO171

/* Runtime GPIO settings */
#define GPIO_RUNTIME_SWITCH_G3                                         \
    {SD_RESET_N,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,          MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_BOMAKO_EN,       GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {WLAN_RESET_N,       GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,          MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EVAL_PWREN,         GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,           MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_ESPI_ALERT_N,    GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_CLK_EC,        GPIO_INPUT,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT0_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT1_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT2_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT3_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EVAL_SLOT_PWR,      GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,           MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {WWAN_RESET_N,       GPIO_OUTPUT_HIGH,                            MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {LOM_RESET_N,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,          MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EVAL_RESET_N,       GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,           MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EVAL_19V_EN,        GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {CHG_PROCHOT_N,      GPIO_INPUT | GPIO_INT_EDGE_BOTH,             MCHP_GPIO_CTRL_PWRG_OFF    },    \


#define GPIO_RUNTIME_SWITCH_S5S4                                       \
    {EC_ESPI_ALERT_N,    GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_CLK_EC,        GPIO_INPUT,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT0_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT1_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT2_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT3_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {CHG_PROCHOT_N,      GPIO_INPUT | GPIO_INT_EDGE_BOTH,             MCHP_GPIO_CTRL_PWRG_OFF    },    \


#define GPIO_RUNTIME_SWITCH_S3                                         \
    {ESPI_CLK_EC,        GPIO_INPUT,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT0_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT1_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT2_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_DAT3_EC,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {CHG_PROCHOT_N,      GPIO_INPUT | GPIO_INT_EDGE_BOTH,             MCHP_GPIO_CTRL_PWRG_OFF    },    \


#define GPIO_RUNTIME_SWITCH_S0                                         \
    {CHG_PROCHOT_N,      GPIO_INPUT | GPIO_INT_EDGE_BOTH,             MCHP_GPIO_CTRL_PWRG_VTR_IO },    \



/**
 * @brief change GPIO group status based on power sequence
 *
 * @param current power sequence status
 * @retval void
 */
void __autoGen_runtimeGpioSwitching (enum system_power_state pwr_state);

/**
 * @brief Initialize EC GPIO
 *
 * @retval 0 if successful
 */
int __autoGen_initECGPIO (void );


/***********************************************************************
 *                                                                     *
 * Forward declaration for EC ACPI space handlers                      *
 *                                                                     *
 ***********************************************************************/
extern void Board_Gpio_AcpiHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data);
 
#endif // end of __GPIOAUGOGEN_H__
