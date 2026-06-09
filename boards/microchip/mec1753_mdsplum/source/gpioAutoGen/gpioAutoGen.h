/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __GPIOAUGOGEN_H__
#define __GPIOAUGOGEN_H__

#include <zephyr/kernel.h>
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

#define POR_INIT_MISC            \
    SUSCLK_EC

/*******************
 * ACPI 
 *******************/
#define EC_APU_SCI_N             EC_GPIO_132 // GPIO132      | J1.23    |            | EC to notify APU a system control interrupt is triggered.

#define POR_INIT_ACPI            \
    EC_APU_SCI_N

/*******************
 * BAT_CHG 
 *******************/
#define BAT_PRSNT_N              EC_GPIO_240 // GPIO240      | J5.15    | GPIO33_13  | Notify EC that battery is present, low active
#define CHG_ACOK                 EC_GPIO_162 // GPIO162      | J4.8     |            | To notify EC, AC is present
#define CHG_EC_PROCHOT_N         EC_GPIO_207 // GPIO207      | J5.20    | GPIO33_25  | Notify EC that charger is overheating, low active

#define POR_INIT_BAT_CHG         \
    BAT_PRSNT_N,                  CHG_ACOK,                     CHG_EC_PROCHOT_N

/*******************
 * DBG 
 *******************/
#define EC_BLINK_N               EC_GPIO_044 // GPIO044      | J2.21    | GPIO33_10  | Storage acitve indication
#define EC_UART0_RXD             EC_GPIO_105 // UART0_RX     | J2.30    |            | Default used as UART function RX
#define EC_UART0_TXD             EC_GPIO_104 // UART0_TX     | J2.28    |            | Default used as UART function TX

#define POR_INIT_DBG             \
    EC_BLINK_N,                   EC_UART0_RXD,                 EC_UART0_TXD

/*******************
 * GPIO 
 *******************/
#define AC_PRSNT_N               EC_GPIO_175 // GPIO175      | J2.13    | GPIO33_6   | To notify EC that AC power source is present, low active
#define EC_AC_PD_N               EC_GPIO_205 // GPIO205      | J5.14    |            | 
#define EC_ADC_RSVD              EC_GPIO_204 // GPIO         | J4.16    |            | Reserved for ADC
#define EC_DT_SLT_AUX_RST_N      EC_GPIO_156 // GPIO156      | J2.7     | GPIO33_3   | DT AUX Reset, low active
#define EC_EVAL_19V_PWREN        EC_GPIO_142 // GPIO142      | J5.12    | GPIO33_22  | To enable EVAL's 19V power rail, high active
#define EC_EVAL_AUX_RST_N        EC_GPIO_140 // GPIO140      | J2.9     | GIO33_4    | EVAL AUX Reset, low active
#define EC_EVAL_BOMACO_EN        EC_GPIO_043 // GPIO043      | J2.23    | GPIO33_11  | To enable a mode that GPU Off, local memory maintained in self-refresh, high active
#define EC_EVAL_CARD_PWREN       EC_GPIO_057 // GPIO057      | J2.17    | GIO33_8    | To enable Eval card's power rail, high active
#define EC_EVAL_SLT_PWREN        EC_GPIO_106 // GPIO106      | J2.19    | GPIO33_9   | To enable Eval slot's power rail, high active; Alias as M2_SSD2_PWREN on Birman SLT
#define EC_SD_AUX_RST_N          EC_GPIO_033 // GPIO033      | J2.11    | GPIO33_5   | SD AUX Reset, low active
#define EC_SLT_PWRBRK_N          EC_GPIO_243 // GPIO243      | J4.18    | GPIO33_16  | To reduce PCIe device's power dissipation, low active
#define EC_TPAD_KB_BLON_N        EC_GPIO_010 // GPIO010      | J2.27    |            | default high, low active
#define EC_TPAD_TYP_GUARD_N      EC_GPIO_007 // GPIO007      | J2.25    |            | default high, low active palm rejection algorithm on the touchpad. THE I/O lets us know when there is a key activity, in order for us to ?judge? palm activity on the pad FW security is for reprogramming the FW image on the touchpad
#define EC_UDC_UART_INT_N        EC_GPIO_206 // GPIO206      | J5.18    | GPIO33_24  | UART0 interrupt from EC to UDC
#define EP_EC_INT_N              EC_GPIO_042 // GPIO042      | J5.13    | GPIO33_12  | To notify EC expander0 has an interrupt triggered. low active
#define ESPI_SAF_DETECT          EC_GPIO_067 // GPIO067      | .        |            | EC shared ROM identify 1: MAFS, 0: SAFS
#define EVAL_PRSNT_N_EC          EC_GPIO_246 // GPIO246      | J5.4     | GPIO33_19  | To notify EC the type of the card inserted in PCIe x8/16 slot
#define EVAL_PWRGD               EC_GPIO_244 // GPIO244      | J4.20    | GPIO33_17  | Notify EC, EVAL card's power is ready, high active
#define HDR_DOCK_IN_N            EC_GPIO_025 // GPIO025      | J5.2     |            | Notify EC,dock is present, low active
#define HW_LID_CLOSE_N           EC_GPIO_141 // GPIO141      | J5.10    |            | Notify EC that Lid is closed, low active
#define PD0_EC_USBC_INT_N        EC_GPIO_241 // GPIO241      | J5.17    | GPIO33_14  | To notify EC, USB PD controller0 need service from EC
#define PD1_EC_USBC_INT_N        EC_GPIO_242 // GPIO242      | J5.19    | GPIO33_15  | To notify EC, USB PD controller1 need service from EC
#define PD_PRSNT_N               EC_GPIO_255 // GPIO255      | J2.15    | GPIO33_7   | To notify EC that PD power source is present, low active

#define POR_INIT_GPIO            \
    AC_PRSNT_N,                   EC_AC_PD_N,                   EC_ADC_RSVD,                  EC_DT_SLT_AUX_RST_N,          \
    EC_EVAL_19V_PWREN,            EC_EVAL_AUX_RST_N,            EC_EVAL_BOMACO_EN,            EC_EVAL_CARD_PWREN,           \
    EC_EVAL_SLT_PWREN,            EC_SD_AUX_RST_N,              EC_SLT_PWRBRK_N,              EC_TPAD_KB_BLON_N,            \
    EC_TPAD_TYP_GUARD_N,          EC_UDC_UART_INT_N,            EP_EC_INT_N,                  ESPI_SAF_DETECT,              \
    EVAL_PRSNT_N_EC,              EVAL_PWRGD,                   HDR_DOCK_IN_N,                HW_LID_CLOSE_N,               \
    PD0_EC_USBC_INT_N,            PD1_EC_USBC_INT_N,            PD_PRSNT_N

/*******************
 * I2C 
 *******************/
#define EC_I2C0_SCL_3V3_S0       EC_GPIO_013 // I2C07_SCL    | J2.2     |            | EC I2C0 SCL
#define EC_I2C0_SDA_3V3_S0       EC_GPIO_012 // I2C07_SDA    | J2.6     |            | EC I2C0 SDA
#define EC_I2C1_SCL_3V3_S5       EC_GPIO_155 // I2C02_SCL    | J2.8     |            | EC I2C1 SCL
#define EC_I2C1_SDA_3V3_S5       EC_GPIO_154 // I2C02_SDA    | J2.12    |            | EC I2C1 SDA
#define EC_I2C2_SCL_1V8_S5       EC_GPIO_131 // I2C01_SCL    | J2.14    |            | EC I2C2 SCL
#define EC_I2C2_SDA_1V8_S5       EC_GPIO_130 // I2C01_SDA    | J2.18    |            | EC I2C2 SDA
#define EC_I2C3_SCL_3V3_EC       EC_GPIO_004 // I2C00_SCL    | J2.20    |            | EC I2C3 SCL
#define EC_I2C3_SDA_3V3_EC       EC_GPIO_003 // I2C00_SDA    | J2.24    |            | EC I2C3 SDA

#define POR_INIT_I2C             \
    EC_I2C0_SCL_3V3_S0,           EC_I2C0_SDA_3V3_S0,           EC_I2C1_SCL_3V3_S5,           EC_I2C1_SDA_3V3_S5,           \
    EC_I2C2_SCL_1V8_S5,           EC_I2C2_SDA_1V8_S5,           EC_I2C3_SCL_3V3_EC,           EC_I2C3_SDA_3V3_EC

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
#define EC_CAP_LED_N             EC_GPIO_226 // GPIO226      | J3.25    |            | To light CAP LED, low active
#define EC_NUM_LED_N             EC_GPIO_153 // GPIO153      | J3.27    |            | To light NUM LED, low active
#define EC_SCROLL_LED_N          EC_GPIO_157 // GPIO157      | J3.29    |            | To light SCROLL LED, low active
#define NDF                      EC_GPIO_015 // GPIO015      | .        |            | Keyboard Scan Matrix output
#define NDF_2                    EC_GPIO_064 // GPIO064      | .        |            | Keyboard Scan Matrix output
#define SMSC_KSI_0               EC_GPIO_017 // KSI0         | J3.2     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_1               EC_GPIO_020 // KSI1         | J3.4     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_2               EC_GPIO_021 // KSI2         | J3.6     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_3               EC_GPIO_026 // KSI3         | J3.8     |            | Keyboard Scan Matrix Input
#define SMSC_KSI_4               EC_GPIO_027 // KSI4         | J3.10    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_5               EC_GPIO_030 // KSI5         | J3.12    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_6               EC_GPIO_031 // KSI6         | J3.14    |            | Keyboard Scan Matrix Input
#define SMSC_KSI_7               EC_GPIO_032 // KSI7         | J3.16    |            | Keyboard Scan Matrix output
#define SMSC_KSO_0               EC_GPIO_040 // KSO00        | J3.18    |            | Keyboard Scan Matrix output
#define SMSC_KSO_1               EC_GPIO_045 // KSO01        | J3.20    |            | Keyboard Scan Matrix output
#define SMSC_KSO_10              EC_GPIO_123 // KSO10        | J3.9     |            | Keyboard Scan Matrix output
#define SMSC_KSO_11              EC_GPIO_124 // KSO11        | J3.11    |            | Keyboard Scan Matrix output
#define SMSC_KSO_12              EC_GPIO_125 // KSO12        | J3.13    |            | Keyboard Scan Matrix output
#define SMSC_KSO_13              EC_GPIO_126 // KSO13[UART_BSTRAP]  | J3.15    |            | Keyboard Scan Matrix output
#define SMSC_KSO_14              EC_GPIO_152 // KSO14        | J3.17    |            | Keyboard Scan Matrix output
#define SMSC_KSO_15              EC_GPIO_151 // KSO15        | J3.19    |            | Keyboard Scan Matrix output
#define SMSC_KSO_2               EC_GPIO_046 // KSO02        | J3.22    |            | Keyboard Scan Matrix output
#define SMSC_KSO_3               EC_GPIO_047 // KSO03        | J3.24    |            | Keyboard Scan Matrix output
#define SMSC_KSO_4               EC_GPIO_107 // KSO04        | J3.26    |            | Keyboard Scan Matrix output
#define SMSC_KSO_5               EC_GPIO_112 // KSO05        | J3.28    |            | Keyboard Scan Matrix output
#define SMSC_KSO_6               EC_GPIO_113 // KSO06        | J3.1     |            | Keyboard Scan Matrix output
#define SMSC_KSO_7               EC_GPIO_120 // KSO07        | J3.3     |            | Keyboard Scan Matrix output
#define SMSC_KSO_8               EC_GPIO_121 // KSO08        | J3.5     |            | Keyboard Scan Matrix output
#define SMSC_KSO_9               EC_GPIO_122 // KSO09        | J3.7     |            | Keyboard Scan Matrix output

#define POR_INIT_Keyboard        \
    EC_CAP_LED_N,                 EC_NUM_LED_N,                 EC_SCROLL_LED_N,              NDF,                          \
    NDF_2,                        SMSC_KSI_0,                   SMSC_KSI_1,                   SMSC_KSI_2,                   \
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
#define SMIn_INTn_TURNER_EC      EC_GPIO_002 // GPIO002      | .        | GPIO18_02  | Interrupt from Turner card to notify EC that slave need service from host

#define POR_INIT_PERIPHERAL_INT    \
    SMIn_INTn_TURNER_EC

/*******************
 * PWRSEQ 
 *******************/
#define APU_EC_RESET_N           EC_GPIO_053 // GPIO053      | .        | TP7        | TEMP placeholder: APU_EC_RESET# wired to unused GPIO053/TP7 (no dedicated pin on MEC1753 Plum)
#define APU_PWROK                EC_GPIO_011 // GPIO011      | J4.3     |            | To notify EC, all system power rails are ready.
#define EC_1V8_S5_EN             EC_GPIO_022 // GPIO022      | J5.3     |            | To enable system's +1.8V_ALW power rail, high active
#define EC_LOM_AUX_RST_N         EC_GPIO_127 // GPIO127      | J2.5     | GPIO33_2   | LOM AUX Reset, low active
#define EC_PWR_BTN_N             EC_GPIO_144 // GPIO144      | J4.9     |            | To notify APU, power button is pressed.
#define EC_S5_PWREN              EC_GPIO_023 // GPIO023      | J5.1     |            | To enable system's ALWAYS power rails, high active
#define EC_SLP_S3_S0A3_N         EC_GPIO_221 // GPIO221      | J4.17    |            | EC to enable/disable system S0 power rails.
#define EC_SLP_S5_N              EC_GPIO_024 // GPIO024      | J4.19    |            | EC to enable/disable system S5 power rails.
#define EC_WLAN_AUX_RST_N        EC_GPIO_051 // GPIO051      | J2.1     | GIO33_0    | EC will keep S0 PCIe aux reset status during go into or resume from S0i3, this is to save and restore original device status. PCIe global reset will be used for PCIe trainging sequence (parallel mode) control.
#define EC_WWAN_AUX_RST_N        EC_GPIO_114 // GPIO114      | J2.3     | GPIO33_1   | WWAN AUX Reset, low active
#define ESPI_EC_RESET_N          EC_GPIO_061 // GPIO061      | J4.1     |            | APU to reset eSPI slave, low active
#define HW_PWR_BTN_N             EC_GPIO_161 // GPIO161      | J4.11    |            | To notify EC, power button is pressed, low active
#define KBRST_N                  EC_GPIO_102 // GPIO102      | J5.5     |            | EC to Warm reset APU, low active
#define MPM_EVENT_N              EC_GPIO_254 // GPIO254      | J5.8     | GPIO33_20  | Wireless Manageability Processor interrupt, low active
#define RSMRST_N                 EC_GPIO_100 // GPIO100      | J4.7     | TP3        | EC to reset FCH, low active.
#define SLP_S3_S0A3_N            EC_GPIO_115 // GPIO115      | J4.13    |            | To notify EC, S3 is asserted, low active
#define SLP_S5_N                 EC_GPIO_245 // GPIO245      | J4.15    |            | EC to enable/disable system S3 power rails.
#define SYSTEM_S5_PG             EC_GPIO_143 // GPIO143      | J4.12    |            | To notify EC that system's ALWAYS power rails is ready, high active.
#define SYS_RST_N                EC_GPIO_062 // GPIO062      | J5.7     |            | EC to cold reset APU, low active

#define POR_INIT_PWRSEQ          \
    APU_EC_RESET_N,               APU_PWROK,                    EC_1V8_S5_EN,                 EC_LOM_AUX_RST_N,             \
    EC_PWR_BTN_N,                 EC_S5_PWREN,                  EC_SLP_S3_S0A3_N,             EC_SLP_S5_N,                  \
    EC_WLAN_AUX_RST_N,            EC_WWAN_AUX_RST_N,            ESPI_EC_RESET_N,              HW_PWR_BTN_N,                 \
    KBRST_N,                      MPM_EVENT_N,                  RSMRST_N,                     SLP_S3_S0A3_N,                \
    SLP_S5_N,                     SYSTEM_S5_PG,                 SYS_RST_N

/*******************
 * SYS_BUS 
 *******************/
#define ESPI_EC_ALERT_N          EC_GPIO_063 // ESPI_ALERT#  | J1.5     |            | eSPI Alert signal, Low-Active. Exercised only if ALERT# is configured to be pre-sented separately from the IO1 pin
#define ESPI_EC_CLK              EC_GPIO_065 // ESPI_CLK     | J1.2     |            | eSPI Clock 
#define ESPI_EC_CS_N             EC_GPIO_066 // ESPI_CS#     | J1.7     |            | eSPI Chip Select, Low-Active
#define ESPI_EC_D0               EC_GPIO_070 // ESPI_IO0     | J1.6     |            | eSPI Data Bus, bit 0. Input (MOSI) in x1 Bus Mode. Else, it holds the LS data bit. 
#define ESPI_EC_D1               EC_GPIO_071 // ESPI_IO1     | J1.8     |            | eSPI Data Bus, bit 1. Output (MISO) in x1 Bus Mode. Also, by default, presents ALERT# state between frames. 
#define ESPI_EC_D2               EC_GPIO_072 // ESPI_IO2     | J1.12    |            | eSPI Data Bus, bit 2. Used only in x4 mode
#define ESPI_EC_D3               EC_GPIO_073 // ESPI_IO3     | J1.14    |            | eSPI Data Bus, bit 3. Used only in x4 mode, as MS bit
#define SPI_APU_EC_ROM_GNT       EC_GPIO_222 // GPIO222      | J1.1     |            | SPI bus grant from APU to EC
#define SPI_EC_APU_ROM_REQ       EC_GPIO_052 // GPIO052      | J1.3     |            | EC to notify APU that EC need to use ROM.
#define SPI_EC_ROM_CLK           EC_GPIO_056 // SHD_CLK      | J1.18    |            | Quad SPI Controller Clock, Shared SPI port
#define SPI_EC_ROM_CS0_N         EC_GPIO_055 // SHD_CS0#     | J1.29    |            | Quad SPI Controller Chip Select, Shared SPI port. 172x: Boot Source select strap, must use as RSMRST# for MAFS.
#define SPI_EC_ROM_D0            EC_GPIO_223 // SHD_IO0      | J1.24    |            | Quad SPI Controller Data 0, Shared SPI port
#define SPI_EC_ROM_D1            EC_GPIO_224 // SHD_IO1      | J1.20    |            | Quad SPI Controller Data 1, Shared SPI port
#define SPI_EC_ROM_D2            EC_GPIO_227 // SHD_IO2      | J1.30    |            | Quad SPI Controller Data 2, Shared SPI port
#define SPI_EC_ROM_D3            EC_GPIO_016 // SHD_IO3      | J1.26    |            | Quad SPI Controller Data 3, Shared SPI port

#define POR_INIT_SYS_BUS         \
    ESPI_EC_ALERT_N,              ESPI_EC_CLK,                  ESPI_EC_CS_N,                 ESPI_EC_D0,                   \
    ESPI_EC_D1,                   ESPI_EC_D2,                   ESPI_EC_D3,                   SPI_APU_EC_ROM_GNT,           \
    SPI_EC_APU_ROM_REQ,           SPI_EC_ROM_CLK,               SPI_EC_ROM_CS0_N,             SPI_EC_ROM_D0,                \
    SPI_EC_ROM_D1,                SPI_EC_ROM_D2,                SPI_EC_ROM_D3

/*******************
 * THERMAL 
 *******************/
#define APU_EC_ALERT_N           EC_GPIO_036 // GPIO036      | J4.2     |            | To nofity EC, APU SB-TSI need service from EC
#define APU_THERMTRIP_N          EC_GPIO_034 // GPIO034      | J4.5     |            | To notify EC that APU is shutdown
#define EC_APU_PROCHOT_N         EC_GPIO_101 // GPIO101      | J4.4     |            | EC to notify APU overheating, low active
#define EC_PWM0                  EC_GPIO_035 // PWM8         | J5.11    |            | EC to drive FAN PWM signal

#define POR_INIT_THERMAL         \
    APU_EC_ALERT_N,               APU_THERMTRIP_N,              EC_APU_PROCHOT_N,             EC_PWM0

/*******************
 * UNUSED 
 *******************/
#define GPIO000                  EC_GPIO_000 // GPIO000      | .        | TP8        | Not connected
#define GPIO014                  EC_GPIO_014 // GPIO014      | .        |            | 
#define GPIO054                  EC_GPIO_054 // GPIO054      | .        | TP10       | Not connected
#define GPIO060                  EC_GPIO_060 // GPIO060      | .        |            | Not connected
#define GPIO170                  EC_GPIO_170 // GPIO170      | J3.4     |            | Not connected
#define GPIO171                  EC_GPIO_171 // GPIO171      | .        |            | Not connected

#define POR_INIT_UNUSED          \
    GPIO000,                      GPIO014,                      GPIO054,                      GPIO060,                      \
    GPIO170,                      GPIO171

/* Runtime GPIO settings */
#define GPIO_RUNTIME_SWITCH_G3                                         \
    {EC_SD_AUX_RST_N,    GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_EVAL_BOMACO_EN,  GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_WLAN_AUX_RST_N,  GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_EVAL_CARD_PWREN, GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,           MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_ALERT_N,    GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CLK,        GPIO_INPUT,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D0,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D1,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D2,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D3,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_EVAL_SLT_PWREN,  GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,           MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_WWAN_AUX_RST_N,  GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_LOM_AUX_RST_N,   GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_EVAL_AUX_RST_N,  GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_EVAL_19V_PWREN,  GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {EC_DT_SLT_AUX_RST_N, GPIO_OUTPUT_LOW,                             MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {MPM_EVENT_N,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,          MCHP_GPIO_CTRL_PWRG_OFF    },    \


#define GPIO_RUNTIME_SWITCH_S5S4                                       \
    {ESPI_EC_ALERT_N,    GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CLK,        GPIO_INPUT,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D0,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D1,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D2,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \
    {ESPI_EC_D3,         GPIO_INPUT | GPIO_PULL_UP,                   MCHP_GPIO_CTRL_PWRG_OFF    },    \


#define GPIO_RUNTIME_SWITCH_S3                                         \


#define GPIO_RUNTIME_SWITCH_S0                                         \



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
