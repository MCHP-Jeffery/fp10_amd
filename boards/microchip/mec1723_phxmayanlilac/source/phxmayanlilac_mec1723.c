/*****************************************************************************
 *
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include <soc.h>
#include <drivers/gpio.h>
#include "i2c_hub.h"
#include <logging/log.h>
#include "gpio_ec.h"
#include "espi_hub.h"
#include "board_id.h"
#include "board_config.h"
#include "board_sys_config.h"
#include "f_nv_options.h"
#include "f_romSig.h"
#include "phxmayanlilac_mec1723.h"
#include "amd_crb_drivers_spiFlash.h"
#include "acpiplanes.h"
#include "app_acpi.h"
#include "app_manOs.h"
#include "postcode_led_hub.h"
#include "soc.h"
#include "mchp_vci.h"
#include "mchp_uart.h"

LOG_MODULE_DECLARE(board, CONFIG_BOARD_LOG_LEVEL);

#define VDD_MEM_ADDR                       (0x30)        // For Phoenix/Phoenix2 FP7/FP7r2
#define GPIO_PIN_NULL                      (2ul << 14)   // [15:14]

/* wwan and wlan D3 cold flag */
extern uint8_t g_auxD3Cold;

static uintptr_t soc_ecs_regbase = DT_REG_ADDR(DT_NODELABEL(ecs));


/** @brief EC FW app owned gpios list.
 *
 * This list is not exhaustive, it do not include driver-owned pins,
 * the initialization is done as part of corresponding Zephyr pinmux driver.
 * BSP drivers are responsible to control gpios in soc power transitions and
 * system transitions.
 *
 * Note: Pins not assigned to any app function are identified with their
 * original pin number instead of signal
 *
 */
/* APP-owned gpios */
struct gpio_ec_config AMDMEC1723_CFG[] =  {
/*	Port Signal			Config												Power Sources       */
	{ EC_AC_PD_N,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO002, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ EC_I2C0_SDA,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO003, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EC_I2C0_SCL,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO004, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ PS2_CLK_TP,		GPIO_INPUT,		 									MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO007, PAD_None, IN  , INT_None   , PWR_OFF
	{ PS2_DAT_TP,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO010, PAD_None, IN  , INT_None   , PWR_OFF
	{ APU_PWROK,		GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO011, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ EC_I2C3_SDA,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO012, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EC_I2C3_SCL,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO013, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ SHD_IO3,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO016, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ SMSC_KSI_0,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO017, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_1,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO020, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_2,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO021, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ EC_18ALW_EN,		GPIO_OUTPUT_HIGH,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO022, PAD_None, O_1 , INT_None   , PWR_VTR(0)
	{ EC_ALW_EN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO023, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ EC_SLP_S5_N,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO024, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ PM_RSMRST,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO025, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ SMSC_KSI_3,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO026, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_4,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO027, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_5,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO030, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_6,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO031, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SMSC_KSI_7,		GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO032, PAD_PU  , IN  , INT_FALLING, PWR_VTR(0)
	{ SD_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO033, PAD_None, OD_1, INT_None   , PWR_OFF
	{ APU_THERM_TRIP,	GPIO_INPUT | GPIO_INT_EDGE_BOTH | GPIO_PULL_UP,		MCHP_GPIO_CTRL_PWRG_OFF },	    // GPIO034, PAD_PU  , OD_0, INT_BOTH   , PWR_OFF
	{ APU_ALERT_N,		GPIO_INPUT | GPIO_INT_EDGE_BOTH | GPIO_PULL_UP,		MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO036, PAD_PU  , IN  , INT_BOTH   , PWR_VTR(0)
	{ SMSC_KSO_0,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO040, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ I2C_EXP_INT0_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO042, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ EC_BOMAKO_EN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO043, PAD_None, O_0 , INT_None   , PWR_OFF
	{ EC_LED_N,			GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO044, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_1,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO045, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_2,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO046, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_3,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO047, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ FANTACH0_EC,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO050, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ WLAN_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO051, PAD_None, OD_1, INT_None   , PWR_OFF
	{ SPI_ROM_REQ,		GPIO_INPUT | GPIO_PULL_DOWN,					    MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO052, PAD_PD  , IN  , INT_None   , PWR_VTR(0)
	{ SHD_CS,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO055, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ SHD_CLK,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO056, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ EVAL_PWREN,		GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO057, PAD_None, OD_0, INT_None   , PWR_OFF
	{ APU_RST_N,		GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO061, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ SYSRST_N,			GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO062, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ EC_ESPI_ALERT_N,	GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO063, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ SPI_ROM_GNT,		GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO064, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ ESPI_CLK_EC,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO065, PAD_None, IN  , INT_None   , PWR_OFF
	{ ESPI_EC_CS_N,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO066, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ ESPI_DAT0_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO070, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ ESPI_DAT1_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO071, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ ESPI_DAT2_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO072, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ ESPI_DAT3_EC,		GPIO_INPUT | GPIO_PULL_UP,							MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO073, PAD_PU  , IN  , INT_None   , PWR_OFF
	{ PROCHOT,			GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO101, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ KBRST_N,			GPIO_OUTPUT_LOW,					                MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO102, PAD_None, OD_0, INT_None   , PWR_VTR(0)
	{ EVAL_SLOT_PWR,	GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO106, PAD_None, OD_0, INT_None   , PWR_OFF
	{ SMSC_KSO_4,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO107, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_5,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO112, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_6,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO113, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ WWAN_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO114, PAD_None, OD_1, INT_None   , PWR_OFF
	{ SLP_S3,			GPIO_INPUT | GPIO_INT_EDGE_BOTH | GPIO_PULL_UP,		MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO115, PAD_PU  , IN  , INT_BOTH   , PWR_VTR(0)
	{ SMSC_KSO_7,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO120, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_8,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO121, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_9,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO122, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_10,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO123, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_11,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO124, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_12,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO125, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_13,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO126, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ LOM_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO127, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ EC_I2C2_SDA,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO130, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EC_I2C2_SCL,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO131, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EC_SCI_N,			GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO132, PAD_None, O_1 , INT_None   , PWR_VTR(0)
	{ EVAL_RESET_N,		GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO140, PAD_None, OD_0, INT_None   , PWR_OFF
	{ UART_DBG_PRNST_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO141, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ EVAL_19V_EN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO142, PAD_None, O_0 , INT_None   , PWR_OFF
	{ ALW_SYS_PWRGD,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO143, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ PM_PWRBTN,		GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO144, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ SMSC_KSO_15,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO151, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ SMSC_KSO_14,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,	MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO152, PAD_PU  , OD_1, INT_None   , PWR_VTR(0)
	{ NUM_LED_N,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO153, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ EC_I2C1_SDA,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO154, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EC_I2C1_SCL,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO155, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ DT_RESET_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO156, PAD_None, OD_1, INT_None   , PWR_OFF
	{ SCROLL_LED_N,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO157, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ PWRBTN_EC_IN_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO161, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ CHG_ACOK,			GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO162, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ AC_PWR_PRNST_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO175, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ DDR5_PWR_EN,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO205, PAD_None, OD_1, INT_None   , PWR_OFF
	{ X1_SLOT_PWREN,	GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO205, PAD_None, OD_1, INT_None   , PWR_OFF
	{ DDR5_SODIMM_PWR_EN, GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO206, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ CHG_PROCHOT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO207, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ EC_SLP_S3_S0A3_N,	GPIO_OUTPUT_LOW,									MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO221, PAD_None, O_0 , INT_None   , PWR_VTR(0)
	{ SHD_IO0,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO223, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ SHD_IO1,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO224, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ CAP_LED_N,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO226, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ SHD_IO2,			GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO227, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ BAT_IN_N,	  	    GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },   // GPIO240, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ USBC1_I2C_INT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO241, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ USBC2_I2C_INT_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO242, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
	{ EC_PWRBRK_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO243, PAD_None, OD_1, INT_None   , PWR_VTR(0)
	{ EVAL_PWRGD,		GPIO_INPUT,											MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO244, PAD_None, IN  , INT_None   , PWR_VTR(0)
	{ SLP_S5,			GPIO_INPUT | GPIO_INT_EDGE_BOTH | GPIO_PULL_UP,		MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO245, PAD_PU  , IN  , INT_BOTH   , PWR_VTR(0)
	{ X1_SLOT_RST_N,	GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO246, PAD_None, OD_1, INT_None   , PWR_OFF
	{ MPM_EVENT_N,		GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,					MCHP_GPIO_CTRL_PWRG_OFF },		// GPIO254, PAD_None, OD_1, INT_None   , PWR_OFF
	{ PD_SOURCE_ON_N,	GPIO_INPUT | GPIO_INT_EDGE_BOTH,					MCHP_GPIO_CTRL_PWRG_VTR_IO },	// GPIO255, PAD_None, IN  , INT_BOTH   , PWR_VTR(0)
};

uint32_t _s_autogen_PorInitTable[] = {
    POR_INIT_BAT_CHG,
    POR_INIT_DBG,
    POR_INIT_GPIO,
    POR_INIT_JTAG,
    POR_INIT_Keyboard,
    POR_INIT_Mouse,
    POR_INIT_PWRSEQ,
    POR_INIT_SYS_BUS,
    POR_INIT_THREMAL,

    GPIO_PIN_NULL
};

uint32_t _s_Gpio_IdxOfUseWasSet[] = {
	EC_PWRBRK_N,
	EVAL_19V_EN,

	GPIO_PIN_NULL
};
	
void board_uart_disable(void)
{
	md_uart_disable(UART0);
}

void board_uart_enable(void)
{
	md_uart_enable(UART0, MD_UART_EM_BAUDRATE__115200, MD_UART_EM_BAUDRATE__8, MD_UART_EM_STOPBITS__1, false);
}

int board_init(void)
{
	int ret;

	/* VDD_MEM: 0.95V */
	uint8_t vdd_mem_data[2] = {0xFB, 0x55}; 

#if CONFIG_LOG
	board_uart_enable();
#else
	board_uart_disable();
#endif

	/**
	 * Get Sys Config from rom 
	 */
	ret = brdSysConfig_Init();
	if (ret) {
		LOG_ERR("Failed to get Sys Config from rom: %d", ret);
		return ret;
	}

	/**
	 * Get binding with GPIO driver
	 */
	ret = gpio_init();
	if (ret) {
		LOG_ERR("Failed to initialize gpio devs: %d", ret);
		return ret;
	}

	/**
	 * Initialize EC GPIO
	 */
	ret = gpio_configure_array(AMDMEC1723_CFG, ARRAY_SIZE(AMDMEC1723_CFG));
	if (ret) {
		LOG_ERR("%s: %d", __func__, ret);
		return ret;
	}

	/* set vci_in to gpio mode to change pin status */
	md_vci_set_alt_func_to_gpio();

	/**
	 * Initialize I2C BUS
	 */
	ret = i2c_hub_config(I2C_7);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_2);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_10);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_0);
	if (ret) {
		return ret;
	}

	/**
	 * Program VDD_MEM
	 */
	i2c_hub_write(I2C_0, vdd_mem_data, sizeof(vdd_mem_data), VDD_MEM_ADDR);

	/**
	 * Initialize SPI Flash
	 */
	ret = amd_crb_drivers_sFlashInit();
	if (ret) {
		return ret;
	}

	/**
	 * Detect boot mode
	 */
	detect_boot_mode();

	/**
	 * Initialize the platform
	 */
	board_init_platformInit();

	k_msleep(100);

	return 0;
}

int board_suspend(void)
{

	return 0;
}

int board_resume(void)
{

	return 0;
}

/**
 * This is run from APU_PWROK_SVID ISR context
 */
void board_onApuPwrOK(void)
{
	uint32_t pinList[] = {
		PIN_LIST_DRIVER_TO_HIGH_AFTER_APU_PWROK,
	};
	uint32_t eSPIPins[] = {
		PIN_LIST_ESPI_SIGNALES_TO_PWRON,
	};

	/* power on and set the APU_PWRON + ESPI pins */
	for (uint8_t i = 0; !GPIO_isNullPin(pinList[i]); i++) {
		gpio_write_pin(pinList[i], 1);
		gpio_set_power(pinList[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}

	for (uint8_t i = 0; !GPIO_isNullPin(eSPIPins[i]); i++) {
		gpio_set_power(eSPIPins[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}

	/* set the WWAN and WLAN based on the NV option */
    if (g_auxD3Cold & 0x20) {
        gpio_write_pin(WWAN_RESET_N, 0);
        LOG_DBG("WWAN: %d", gpio_read_pin( WWAN_RESET_N ));
    }
	if (g_auxD3Cold & 0x40) {
		gpio_write_pin(WLAN_RESET_N, 0);
		LOG_DBG("WLAN: %d", gpio_read_pin( WLAN_RESET_N ));
	}
	if (g_auxD3Cold & 0x80) {
		gpio_write_pin( LOM_RESET_N , 0);
		LOG_DBG("LOM: %d", gpio_read_pin( LOM_RESET_N ));
	}
	if (g_auxD3Cold & 0x01) {
		gpio_write_pin( SD_RESET_N , 0);
		LOG_DBG("SD: %d", gpio_read_pin( SD_RESET_N ));
	}
}

/**
* PLAT-84470
* Init all of the pin status to 0 on APU_RST# but keep them untouched across S3/S0i3
*/
void board_evalCardCtrlPins(void)
{
	uint32_t pinList[] = {
		PIN_LIST_DRIVER_TO_LOW_BEFORE_EC_SLP_S3_L_TO_HIGH,
	};

	for (uint8_t i = 0; !GPIO_isNullPin(pinList[i]); i++) {
		gpio_write_pin(pinList[i], 0);
		gpio_set_power(pinList[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}
}

/**
 * @brief turn off the jtag interface in case of current leakage
 *
 * @param void
 * @retval void
 */
void board_turnOffJtagInterface (void)
{
	uint32_t jtagPins[] = { POR_INIT_JTAG };
	struct ecs_regs *regs = (struct ecs_regs *)soc_ecs_regbase;

	/* turn off JTAG pins */
	for (uint8_t i = 0; i < sizeof(jtagPins) / sizeof(uint32_t); i++) {
		gpio_set_power(jtagPins[i], MCHP_GPIO_CTRL_PWRG_OFF);
	}

	/* turn off JTAG interface */
	regs->DEBUG_CTRL = 0;
	regs->ETM_CTRL = 0;
}
