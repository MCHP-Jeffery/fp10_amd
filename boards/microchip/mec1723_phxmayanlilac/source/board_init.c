/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include "ioexp_hub.h"
#include "u_rrq.h"
#if (CONFIG_USBC_4CC)
#include "app_4cc.h"
#endif
#if (CONFIG_USBC_CCGX)
#include "app_ccgx.h"
#endif
#include "amd_crb_drivers_pd.h"
#include "amd_crb_drivers_hpi.h"
#if CONFIG_USBC_TIPD_TPS6599X
#include "amd_crb_drivers_tps6599x.h"
#endif
#if CONFIG_USBC_TIPD_TPS6699X
#include "amd_crb_drivers_tps6699x.h"
#endif
#include "app_usbc_task.h"
#include "board_init.h"
#include "app_btn.h"
#include "app_pseq.h"
#include "board_pwrSrc.h"
#include "app_acpi.h"
#include "board_id.h"
#include "board_smtbty.h"
#include "f_romSig.h"
#include "app_AcDcSwitch.h"
#include "app_udc.h"
#include "fwSt.h"
#include "app_manOs.h"
#include "app_thermal.h"
#include "app_ucsi_tunnel.h"
#include "f_nv_options.h"
#include "espi_hub.h"
#include "periphmgmt.h"
#include "board_config.h"
#include <assert.h>
#include "postcode_led_hub.h"
#include <logging/log.h>
#include "i2c_hub.h"
#include "app_usbc_task.h"
#if (CONFIG_SFH)
#include "app_sfh.h"
#endif
#include "mchp_vci.h"
#include "periphmgmt.h"
#include "app_spiS0.h"

LOG_MODULE_REGISTER(brdint, CONFIG_BOARD_INIT_LOG_LEVEL);

/* ************************** *
 *          Macro             *
 * ************************** */
#define ex_SmrtMux_IO1       ex_FPR_LOCKn
#define ex_SmrtMux_IO2       ex_FPR_OFFn
#define ex_SmrtMux_IO3       ex_FPR_PWREN
#define ex_SmrtMux_IO4       ex_FPR_RSVD

/* ************************** *
 *      external valuable     *
 * ************************** */
extern uint8_t g_u8Pd0Slot;
extern uint8_t g_u8Pd1Slot;

/* ************************** *
 *      static valuable       *
 * ************************** */
static bool _s_forcePdUpdate = 0;
/* pmic DAC I2C tunnel for ACPI DAC control */
static struct k_work_poll pmicTunnel_work;
static struct k_poll_event pmicTunnel_work_event;
static struct k_poll_signal pmicTunnel_work_signal;
/* Timer for the APU Rst Trigger */
static struct k_timer g_apuRstTrigger;

/* ************************** *
 *       global variables     *
 * ************************** */
/* KBC reset trigger flag */
uint8_t g_triggerKbcRst = 0;
/* system ac limit value */
uint16_t g_sysAcLimit1 = F_AC_ADAPTER_130W_MAX_CURRENT;
/* For runtime FW status */
uint8_t g_apuRstS3Flag = 0;

struct {
	uint32_t Pin;
	uint8_t  MuxSetting[3];
} _s_smartMuxTab[] = {
		/* PIN,     Case #1, #2 */
		{ex_SmrtMux_IO1, {0, 0, 0} },
		{ex_SmrtMux_IO2, {1, 1, 1} },
		{ex_SmrtMux_IO3, {1, 1, 1} },
		{ex_SmrtMux_IO4, {0, 1, 1} }
};

/**
 * board_init_apuRstTimerEnable
 *
 * @note
 *  enable the timer after apu reset to delay the correspending handler by xxms
 */
void board_init_apuRstTimerEnable (uint32_t ms)
{
	k_timer_start(&g_apuRstTrigger, K_MSEC(ms), K_NO_WAIT);
}

/**
 * board_pmicTunnelProc
 *
 * @note
 *  pmic tunnel handler to access I2C DAC
 */
static void board_pmicTunnelProc (struct k_work *w)
{
	ACPI_PMIC_TunnelProc();

	pmicTunnel_work_event.state = K_POLL_STATE_NOT_READY;
	pmicTunnel_work_signal.signaled = 0;
	k_work_poll_submit(
		&pmicTunnel_work,
		&pmicTunnel_work_event, 1,
		K_FOREVER);
}

/**
 * board_init_apuRstTrigger
 *
 * @note
 *  APU reset trigger handler
 */
static void board_init_apuRstTrigger(struct k_timer *timer)
{
	if (!gpio_read_pin(SLP_S5) && (gpio_read_pin(SLP_S3) || g_apuRstS3Flag)) {
		/* S3 or S0i3 */
		LOG_DBG(">>>Skip ApuRstHandler");
	} else {
		/* S4 and S5 */
		board_init_apuResetHandler();

		LOG_DBG(">>>handle ApuRstHandler");

		/**
		 * app_manOs hook for APU_RST
		 */
		app_manOs_ApuRstHook();
	}
}

/**
 * board_init_pmicTunnelTrigger
 *
 * @note
 *   trigger pmic i2c tunnel access for DAC.
 */
void board_init_pmicTunnelTrigger(void)
{
	k_poll_signal_raise(&pmicTunnel_work_signal, 1);
}

void board_hpiFwUpdateCallback (DRV_HPI_FW_UPDATE_INDICATOR st)
{
	switch (st) {
		case DRV_HPI_FW_UPDATE_INIT:
		case DRV_HPI_FW_UPDATE_HAD_SKIPPED:
		case DRV_HPI_FW_UPDATE_ONE_ROW:
			break;
		case DRV_HPI_FW_UPDATE_CHECKSUM_ERROR:
			while(1);
		case DRV_HPI_FW_UPDATE_FAILED:
		case DRV_HPI_FW_UPDATE_SUCCESS:
		default:
			break;
	}
}

#if (CONFIG_PERIPHERAL_LOG_LEVEL)
	extern void _dumpPinSt(uint8_t st, const char * pMsg);
	#define LOG_PWRSEQ_PIN_STATUS(s, x)       _dumpPinSt(s, x);
#else
	#define LOG_PWRSEQ_PIN_STATUS(s, x)       while(0){}
#endif

/**
 * board_readDispSwSt
 *
 * @note
 *   Read if DISP_SW button is press before system power on.
 *   To trigger PD FW force update. Need to force enable 3.3V ALW if pullup is 3.3V ALW. Otherwise don't.
 */
static void board_readDispSwSt(void)
{
	uint32_t pinSt = gpio_read_pin(EC_ALW_EN);
	_s_forcePdUpdate = false;

	/* as ex_DIGIT_DISP_SW is pulled up on this power rail */
	gpio_write_pin(EC_ALW_EN, 1);
	k_msleep(5);

	if (!ioexp_get(ex_DIGIT_DISP_SW)) {
		k_msleep(5);
		if (!ioexp_get(ex_DIGIT_DISP_SW)) {
			k_msleep(10);
			if (!ioexp_get(ex_DIGIT_DISP_SW)) {
				LOG_DBG("Force the PD FW update as ex_DIGIT_DISP_SW is LOW during PorInit!!");
				_s_forcePdUpdate = true;
			}
		}
	}
	if (!pinSt) {
		gpio_write_pin(EC_ALW_EN, 0);
		k_msleep(3);
	}
}

/**
 * board_init_ifNeedForcePdFwUpdate
 *
 * @return true when need to force upgarde
 *
 * @note
 *   return if it needs force update PD FW even if the version match
 */
bool board_init_ifNeedForcePdFwUpdate(void)
{
	return _s_forcePdUpdate;
}

/**
 * board_init_informUserForPdUpdate
 *
 * @note
 *   inform user when PD FW upgarde by postcode led message
 */
void board_init_informUserForPdUpdate(void)
{
	/**
	 * This routine assumes below two variables are set as 0xFF before call to PD FW udpate routine
	 *
	 * 	g_u8Pd0Slot = 0xFF;
	 *  g_u8Pd1Slot = 0xFF;
	 *
	 * and it is doing after dev_max695x_Init()
	 *
	 * also the routine doesn't handle max695x power
	 */

	k_msleep(10);   /* wait for 3.3V_ALW stable */

	/* Print the Slot as 1-based number - "slotId + 1" - to align with BVM IDX. */
	postcode_led_hub_32bit_turnOn(16);
	if (g_u8Pd0Slot != 0xFF && g_u8Pd1Slot != 0xFF) {
		postcode_led_hub_print("P0-%X.P1-%X", (g_u8Pd0Slot + 1) & 0x0F, (g_u8Pd1Slot + 1) & 0x0F);
	} else if (g_u8Pd0Slot != 0xFF) {
		postcode_led_hub_print("PD0-SLT%X", (g_u8Pd0Slot + 1) & 0x0F);
	} else if (g_u8Pd1Slot != 0xFF) {
		postcode_led_hub_print("PD1-SLT%X", (g_u8Pd1Slot + 1) & 0x0F);
	} else {
		postcode_led_hub_print("Flash-PD");
	}
}

/**
 * board_init_platformInit
 *
 * @note
 *   board platform init
 */
void board_init_platformInit(void)
{

	uint32_t optionVal;
	int ret;

	/** ***************************************
	 * !!! Initialization order sensitively !!!
	 * ****************************************
	 *
	 * Read comments carefully before change 
	 * sequence.
	 *
	 * Summary:
	 *    - md_tick_stall() can work after md_tick_Init();
	 *    - AC_POWER_PRSNT_ECn pull-up to EC 3.3V
	 *    - CHG_ACOK can be used after DEV_ISL9241_REG_ACOKReference is set
	 *    - TI PD FW need to be downloaded before board_pwrSrc_powerOnReset to read PDO
	 *    - SPI access needs EC_1_8V_ALW_EN
	 *    - EC_1_8V_ALW_EN needs 10ms+ before stable (pwrSeq uses 20ms)
	 *    - Charger write needs app_smtbty_start()
	 *    - SPI bus must be free even no use, otherwise it can impact CPU to fetch code.
	 * ****************************************/

	/* To turn off all BGPO pins (BGPO0 is NC on EC module. And it cannot be disabled) */
	bgpo_disable();

	/* Init the RRQ */
	u_rrq_init();

	/*
	 * Load board id should be the 1st thing after I2C is initilized
	 * Other components may depend on it.
	 */
	ret = brdId_Init();
	if (ret) {
	    LOG_ERR("Failed to fetch brd id: %d", ret);
	} else {
		LOG_DBG ("Read board id 0x%02X", brdId());
	}
	/**
	 * Override the system AC Limit base on board ID.
	 *    SR11 or PEO = 150W
	 *    Others      = 130W
	 */
	if (BRDID_is150WAdprOnly || brdId_isPEO()) {
		g_sysAcLimit1 = F_AC_ADAPTER_150W_MAX_CURRENT;
	} else {
		g_sysAcLimit1 = F_AC_ADAPTER_130W_MAX_CURRENT;
	}

	/**
	 * Initialize NV option
	 */
	ret = f_nv_options_init();
	if (ret) {
	   LOG_ERR("Failed to init nv_options %d", ret);
	}

	/**
	 * Init IoExp0 for Lilac (so all pins will be input), should be done just after misc_fp7r2Barrier()
	 */
#ifdef CONFIG_IO_EXPANDER
	board_ioexp_initIoExp0();
#endif

	/* Init eSPI */
	ret = espihub_init();
	if (ret) {
		LOG_ERR("Failed to init espi %d", ret);
	}

	// md_adc_init();

	/* Sync up critical NV options */
	/* Below two are used everywhere of thread init proc, sync the stauts here to ensure they are up to date */
	GET_NV_OPTIONS(chg_DcOnlyProchot, g_isThrottleApuInDcOnly);
	GET_NV_OPTIONS(chg_AcOnlyProchot, g_isThrottleApuInAcOnly);

	/* Enable the event for PMIC/VR adjustment */
	k_poll_signal_init(&pmicTunnel_work_signal);
	k_poll_event_init(&pmicTunnel_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &pmicTunnel_work_signal);
	k_work_poll_init(&pmicTunnel_work, board_pmicTunnelProc);
	k_work_poll_submit(
		&pmicTunnel_work,
		&pmicTunnel_work_event, 1,
		K_FOREVER);

	/**
	 * Initialize postcode led
	 */
	if (!BRDID_isRE)
		postcode_led_hub_Init(MAX695, MAX695X_I2C_PORT);
	else
		postcode_led_hub_Init(MPC, MPC_I2C_PORT);
	/* preload the postcode on/off setting */
	GET_NV_OPTIONS(f_TurnOnPostCode, optionVal);
	if (optionVal)
		postcode_led_hub_set_sts(true);
	else
		postcode_led_hub_set_sts(false);

	/* turn off JTAG interface, as Zephyr cannot use Jtag to debug */
	board_turnOffJtagInterface();

	/**
	 * Ensure PCIe slot power are off in bypass mode (PLAT-76765)
	 */
	GET_NV_OPTIONS(chg_UseNvdcMode, optionVal);
	if (!optionVal) {
		gpio_write_pin(EVAL_SLOT_PWR, 0);
		ioexp_set(ex_DT_PWREN,   0);
		if (BRDID_is_Lilac_RE) {
			ioexp_set(ex_X1_SLOT_PWREN, 0);
		}
		else {
			ioexp_set(X1_SLOT_PWREN, 0);
		}
	}

	/* Initialize rom sig */
	f_romSig_init();

	/**
	 * Set the selected slot ID to 0xFF and it will be updated later depend on board config.
	 */
	g_u8Pd0Slot = g_u8Pd1Slot = 0xFF;

	/**
	 * read ex_DIGIT_DISP_SW status to override PD FW update flag
	 */
	board_readDispSwSt();

	/**
	 * Mayan/MayanDAP format
	 *
	 * Slot#  FW_NAME       Offset        Size
	 *   -    EC SIG        0x00000000    0x00001000
	 *  #0    PD TI 0       0x00001000    0x00008000  Empty
	 *  #1    PD TI 1       0x00009000    0x00008000  Empty
	 *  #2    PD TI 2       0x00011000    0x00008000  Empty
	 *        **hole**      0x00019000    0x00007000  Hole
	 *   -    PSP SIG       0x00020000    0x00001000  PSP
	 *  #3    PD TI 3       0x00021000    0x00008000  SKU2: PHX silicon,    TPS6599xBF, USB4,          Supp KB8002,         Polling/Interrupt mode.
	 *  #4    PD TI 4       0x00029000    0x00008000  SKU4: PHX silicon,    TPS6599xBF, USB4,          Supp PS8830,         Polling/Interrupt mode.   
	 *  #5    PD TI 5       0x00031000    0x00008000  SKU5: PHX silicon,    TPS6599xBF, USB3.2/DP-Alt, GPIOs AUX PN switch, Polling/Interrupt mode.
	 *  #6    PD TI 6       0x00039000    0x00008000  Empty
	 *  #7    PD TI 7       0x00041000    0x00008000  Empty
	 *  #8    PD TI 8       0x00049000    0x00008000  Empty
	 *  #9    PD TI 9       0x00051000    0x00008000  Empty
	 *  #10   PD TI 10      0x00059000    0x00008000  Empty
	 *  #11   PD TI 11      0x00061000    0x00008000  Empty
	 *  #12   PD TI 12      0x00069000    0x00008000  NA
	 *  #13   PD TI 13      0x00071000    0x00008000  NA
	 *  #14   PD TI 14      0x00079000    0x00008000  NA
	 *   -    EC FW         0x00081000    0x00040000
	 *   ~    BIOS others   0x000C1000    ....
	 */

	/**
	 * Lilac/LilacDAP format
	 *
	 * Slot#  FW_NAME       Offset        Size
	 *   -    EC SIG        0x00000000    0x00001000
	 *  #0    PD CY 0       0x00001000    0x00010000  SKU5: PHX silicon,    TPS6599xBF, USB3.2/DP-Alt, GPIOs AUX PN switch, Polling/Interrupt mode. (Lilac_KD_RE)
	 *  #1    PD CY 1       0x00011000    0x0000F000  SKU2: PHX silicon,    TPS6599xBF, USB4,          Supp KB8002,         Polling/Interrupt mode. (Lilac_KD_RE)
	 *   -    PSP SIG       0x00020000    0x00001000  PSP
	 *  #2    PD CY 2       0x00021000    0x00010000  SKU6: PHX silicon,    CYPD6127,   USB3.2/DP-Alt. GPIOs AUX PN switch, Polling/Interrupt mode.
	 *  #3    PD CY 3       0x00031000    0x00010000  SKU2: PHX silicon,    CYPD6227,   USB4,          Supp KB8002,         Polling/Interrupt mode.   
	 *  #4    PD CY 4       0x00041000    0x00010000  SKU4: PHX silicon,    CYPD6227,   USB4,          Supp PS8830,         Polling/Interrupt mode.
	 *  #5    PD CY 5       0x00051000    0x00010000  SKU7: HPT silicon,    CYPD6228,   USB4,          Supp KB8010,         Polling/Interrupt mode.
	 *  #6    PD CY 6       0x00061000    0x00010000  SKU8: HPT silicon,    CYPD6128,   USB3.2/DP-Alt. GPIOs AUX PN switch, Polling/Interrupt mode.
	 *  #7    PD CY 7       0x00071000    0x00010000  Empty
	 *   -    EC FW         0x00081000    0x00040000
	 *   ~    BIOS others   0x000C1000    ....
	 */

	/* auto detect PD type */
	if (app_ccgx_vonderIdentify()) {
		app_usbc_writeDevID(PD_DEVICE_ID_CCGx);
		LOG_WRN("Detect ccgx");
	}
	else if (app_4cc_vonderIdentify()) {
		app_usbc_writeDevID(PD_DEVICE_ID_TIx);
		LOG_WRN("Detect tps");
	}
	else {
		app_usbc_writeDevID(PD_DEVICE_ID_CCGx);
		LOG_WRN("Default ccgx");
	}
	 
	/* Load the default status from option */
	app_usbc_status.ui8Reg = 0;
	GET_NV_OPTIONS(usbc_status, app_usbc_status.ui8Reg);

	/* Separate the Parade and Kandou re-timer from board. 
	   But still need PD controller to report P8828A/PS8830 and KB8001/KB8002 */
#if (CONFIG_USBC_4CC)
	/* PdSig0 for TI PD Mayan/Mayan_KD/Lilac_KD_ER use TI PD*/
	if (BRDID_isMayan || BRDID_isMayan_KD || (BRDID_isLilac_KD && BRDID_isRE) || BRDID_isLilacDapRE) {
		app_usbc_writeDevID(PD_DEVICE_ID_TIx);
		
		/* Shut down the PD1 Gate */
		app_4cc_gpioOutputLow(9,1);
		
		/* Correct re-timer type if not match with BID */
		if (BRDID_isMayan &&
		    (app_usbc_status.field.retimer != APP_USBC_RETIMER_PS8830)) {
			app_usbc_status.field.retimer = APP_USBC_RETIMER_PS8830;
		} else if (BRDID_isMayan_KD &&
		           (app_usbc_status.field.retimer != APP_USBC_RETIMER_KB8002)) {
			app_usbc_status.field.retimer = APP_USBC_RETIMER_KB8002;
		}
		
		/* Identify TI PD type before upgrade FW AD or BF */
		app_4cc_deviceInfo();
		
		/* Only update TIPD for A0 and B0 with AC plugin */
		if ((0 == gpio_read_pin(AC_PWR_PRNST_N)) &&
			(1 == gpio_read_pin(EC_18ALW_EN))) {
#if PD_TRIPPORT_ENABLE
			/* TIPD BF */
			if ((g_pdCtrlSt[1].type[2] == 'B') && (g_pdCtrlSt[1].type[3] == 'F')) {
				/* Lilac_KD_RE use lilac_KD bios but use TI PD */
				if ((BRDID_isLilac_KD && BRDID_isRE) || BRDID_isLilacDapRE) {
					/* point to the chip1 FW location in Bios ROM (offset 0) */
					g_u8Pd1Slot = 0;
					app_4cc_init(f_romSig_getOffset(0), f_romSig_getSize(0), APP_4CC_PD_LOAD_MODE_FLASH_OVERWRITE, 1);
				} else {
					/* point to the chip1 FW location in Bios ROM (offset 5) */
					g_u8Pd1Slot = 5;
					app_4cc_init(f_romSig_getOffset(5), f_romSig_getSize(5), APP_4CC_PD_LOAD_MODE_FLASH_OVERWRITE, 1);
				}
			}
#endif
			/* TIPD BF */
			if ((g_pdCtrlSt[0].type[2] == 'B') && (g_pdCtrlSt[0].type[3] == 'F')) {
				/* Lilac_KD_RE use lilac_KD bios but use TI PD */
				if ((BRDID_isLilac_KD && BRDID_isRE) || BRDID_isLilacDapRE) {
					/* point to the chip0 FW location in Bios ROM (offset 1) */
					g_u8Pd0Slot = 1;
					app_4cc_init(f_romSig_getOffset(1), f_romSig_getSize(1), APP_4CC_PD_LOAD_MODE_FLASH_OVERWRITE, 0);
				} else if ((app_usbc_status.field.retimer == APP_USBC_RETIMER_PS8828) ||
						   (app_usbc_status.field.retimer == APP_USBC_RETIMER_PS8830)) {
					/* point to the chip0 FW location in Bios ROM (offset 4) */
					g_u8Pd0Slot = 4;
					app_4cc_init(f_romSig_getOffset(4), f_romSig_getSize(4), APP_4CC_PD_LOAD_MODE_FLASH_OVERWRITE, 0);
				} else if ((app_usbc_status.field.retimer == APP_USBC_RETIMER_KB8001) ||
				           (app_usbc_status.field.retimer == APP_USBC_RETIMER_KB8002)) {
					/* point to the chip0 FW location in Bios ROM (offset 3) */
					g_u8Pd0Slot = 3;
					app_4cc_init(f_romSig_getOffset(3), f_romSig_getSize(3), APP_4CC_PD_LOAD_MODE_FLASH_OVERWRITE, 0);
				}
			}
		} else {
			g_u8Pd0Slot = 0xFE;
			app_4cc_init(f_romSig_getOffset(0), f_romSig_getSize(0), APP_4CC_PD_LOAD_MODE_FLASH, 0);
#if PD_TRIPPORT_ENABLE
			g_u8Pd1Slot = 0xFE;
			app_4cc_init(f_romSig_getOffset(2), f_romSig_getSize(2), APP_4CC_PD_LOAD_MODE_FLASH, 1);
#endif	
		}	
			
		/* Wait status update start (Dead battery + all unattached) */
		if ((dpm_get_info (TYPEC_PORT_0_IDX)->dead_bat == true) ||
			(dpm_get_info (TYPEC_PORT_2_IDX)->dead_bat == true)) {
			/* Waiting attach event */
			if ((dpm_get_info (TYPEC_PORT_0_IDX)->attach == false)
#if PD_DUALPORT_ENABLE					
			 && (dpm_get_info (TYPEC_PORT_1_IDX)->attach == false)
#endif
#if PD_TRIPPORT_ENABLE					
			 && (dpm_get_info (TYPEC_PORT_2_IDX)->attach == false)
#endif
				 ) {
				/* wait 10 cycle */
				uint8_t waitCnt = 10;
				while(waitCnt--) {
					if (app_4cc_waitAttachEvent(TYPEC_PORT_0_IDX)
#if PD_DUALPORT_ENABLE
						|| app_4cc_waitAttachEvent(TYPEC_PORT_1_IDX)
#endif
#if PD_TRIPPORT_ENABLE
						|| app_4cc_waitAttachEvent(TYPEC_PORT_2_IDX)
#endif
						 ) {
						/* Reload the default value */
						app_4cc_loadInitialStatus(TYPEC_PORT_0_IDX);
#if PD_DUALPORT_ENABLE
						app_4cc_loadInitialStatus(TYPEC_PORT_1_IDX);
#endif
#if PD_TRIPPORT_ENABLE
						app_4cc_loadInitialStatus(TYPEC_PORT_2_IDX);
#endif
						break;
					}
					/* 100ms one cycle */
					k_msleep(100);
				}
			}
		}
		/* Wait status update end */
		
		/* Support DP alt mode in port-0 and port-1 */
		dpm_set_status(TYPEC_PORT_0_IDX)->alt_mode_enable = true;
#if PD_DUALPORT_ENABLE
		dpm_set_status(TYPEC_PORT_1_IDX)->alt_mode_enable = true;
#endif
#if PD_TRIPPORT_ENABLE
		dpm_set_status(TYPEC_PORT_2_IDX)->alt_mode_enable = true;
#endif
		
		/* Update the retimer */
		if (app_usbc_status.field.retimer != g_4cc_tiPdRetimerType[0]) {
			if (g_4cc_tiPdRetimerType[0] >= APP_USBC_RETIMER_PS8828) {
				app_usbc_status.field.retimer = g_4cc_tiPdRetimerType[0];
				SET_NV_OPTIONS(usbc_status, app_usbc_status.ui8Reg);
			}
		}
		
		if (app_usbc_status.field.retimer == APP_USBC_RETIMER_PS8830) {
			memcpy(g_pdCtrlSt[0].retimer, "PS8830", 7);
		} else if (app_usbc_status.field.retimer == APP_USBC_RETIMER_KB8002) {
			memcpy(g_pdCtrlSt[0].retimer, "KB8002", 7);
		}

		/* over-write the TIPD Tx register */
		amd_crb_drivers_tps_txVidOverwrite(TYPEC_PORT_2_IDX);
		amd_crb_drivers_tps_txVidChangeModelOpSupp(TYPEC_PORT_0_IDX, true);
		amd_crb_drivers_tps_txVidChangeModelOpSupp(TYPEC_PORT_1_IDX, true);
		amd_crb_drivers_tps_txVidChangeModelOpSupp(TYPEC_PORT_2_IDX, true);
	}
#endif
#if (CONFIG_USBC_CCGX)
	if ((BRDID_isLilac || BRDID_isLilac_KD) && (!BRDID_isRE)) {
		app_usbc_writeDevID(PD_DEVICE_ID_CCGx);
		
		/* Correct re-timer type if not match with BID */
		if (BRDID_isLilac &&
		    (app_usbc_status.field.retimer != APP_USBC_RETIMER_PS8830)) {
			app_usbc_status.field.retimer = APP_USBC_RETIMER_PS8830;
		} else if (BRDID_isLilac_KD &&
		           (app_usbc_status.field.retimer != APP_USBC_RETIMER_KB8002)) {
			app_usbc_status.field.retimer = APP_USBC_RETIMER_KB8002;
		}
		
		if (app_usbc_status.field.retimer == APP_USBC_RETIMER_PS8830) {
			memcpy(g_pdCtrlSt[0].retimer, "PS8830", 7);
		} else if (app_usbc_status.field.retimer == APP_USBC_RETIMER_KB8002) {
			memcpy(g_pdCtrlSt[0].retimer, "KB8002", 7);
		}
		
		/* Only update CYPD for A0 and B0 with AC plugin */
		if ((0 == gpio_read_pin(AC_PWR_PRNST_N)) &&
			(1 == gpio_read_pin(EC_18ALW_EN))) {
			if (app_usbc_status.field.retimer == APP_USBC_RETIMER_PS8830) {
				/* point to the chip0 FW location in Bios ROM (offset 4) */
				g_u8Pd0Slot = 4;
				if (app_ccgx_firmwareUpdate(board_hpiFwUpdateCallback, f_romSig_getOffset(4), f_romSig_getSize(4), 0)) {
					LOG_DBG("chipID:0 CCGx FW updated success, offset4!");
				}
			} else if (app_usbc_status.field.retimer == APP_USBC_RETIMER_KB8002) {
				/* PHX uses CYPD6227 + KB8002 */
				/* point to the chip0 FW location in Bios ROM (offset 3) */
				g_u8Pd0Slot = 3;
				if (app_ccgx_firmwareUpdate(board_hpiFwUpdateCallback, f_romSig_getOffset(3), f_romSig_getSize(3), 0)) {
					LOG_DBG("chipID:0 CCGx FW updated success, offset3!");
				}
			}		
#if PD_TRIPPORT_ENABLE	
			if ((BRDID_isLilac) && (BRDID_isDAP)) {
				LOG_DBG("LilacDap not chipID:1");
			/* point to the chip0 FW location in Bios ROM (offset 2) */
			} else {
				/* PHX uses CYPD6127 */
				g_u8Pd1Slot = 2;
				if (app_ccgx_firmwareUpdate(board_hpiFwUpdateCallback, f_romSig_getOffset(2), f_romSig_getSize(2), 1)) {
					LOG_DBG("chipID:1 CCGx FW updated success, offset2!");
				}
			}
#endif	
		}	
		
		/* Set Lilac dead battery */
		if (gpio_read_pin(PD_SOURCE_ON_N) == 0) {
			dpm_set_status (TYPEC_PORT_0_IDX)->dead_bat = true;
			LOG_DBG("CYPD dead bat");
		}
	}
#endif

	/**
	 * Initialize ACPI planes
	 */
	md_acpiplanes_init();
	ACPI_planeInit();

#if (CONFIG_USBC_CCGX)
	if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx)
		app_ccgx_updatePwrStatus(SYSTEM_G3_STATE);
#endif

#ifdef CONFIG_BATTERY_MANAGEMENT
	/* Init the smart battery and charger */
	board_smtbty_taskInit();
#endif /* CONFIG_BATTERY_MANAGEMENT */

	/* app usbc task init before 1.8V alw shut down (EC cannot access PD controller I2C in G3) */
	/* after 1.8V alw shut down EC will run the G3->S5 power sequence in app_pseq thread */
	app_usbc_task_init();

#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
	/* power on reset charger setting */
	board_pwrSrc_powerOnReset();
#endif /* CONFIG_POWER_SOURCE_MANAGEMENT */

    /* set PD to sink only from G3' to G3 */
	brdId_pdPowerRoleG3();

	/* Reset AUX and PWRENs */
	board_init_apuResetHandler();

	/* Init FW status planes */
	fwSt_init();

	/* Init FW status planes */
	app_manOs_init();

#ifndef CONFIG_ESPI_SAF
		//
		// SPI S0 sharing tester
		//
		app_spiS0_Init();
#endif


	/* Init the timer for APU reset trigger */
	k_timer_init(&g_apuRstTrigger, board_init_apuRstTrigger, NULL);
#if (CONFIG_SFH)
	/* Init SFH */
    app_sfh_init ();
#endif
	/** ****************************************
	 *
	 * Turn EC_1_8V_ALW_EN off before exit platform
	 * initialization. This power rail will set
	 * properly later by power sequence routine.
	 *
	 * ****************************************/
	gpio_write_pin(EC_18ALW_EN, 0);
}


/**
 * board_init_kbcRst
 *
 * @note
 *   Handle KBRSTn by FW (6ms applied here but the Spec required 6us)
 *   For AMD, at least 150us is needed.
 */
void board_init_kbcRst(void)
{
	if (g_triggerKbcRst == 1) {
		gpio_write_pin(KBRST_N, 1);
		k_msleep(6);
		gpio_write_pin(KBRST_N, 0);

		g_triggerKbcRst = 0;
	}
}

/**
 * board_init_apuResetHandler
 *
 * @note
 *   This handler is called whenever APU_RST# had asserted
 *   >>EXCEPT<<
 *   the assertion in S3/S0i3 state
 */
void board_init_apuResetHandler (void)
{
	LOG_DBG("APU RESET proc ... Reset ex_TPM_S0I3n to 1");
	/* U117 */
	IOEXP_BatchStart;
	IOEXP_BatchSet(ex_TPM_S0I3n, 1);        /* IO_0 = 1 to allow PCIe reset to TPM; */
	                                        /* BIOS set it to 0 in S0i3 platform just before hand over to OS */
	IOEXP_BatchEnd;

	/*
	 * Reset EVAL ctrl pins to 0
	 */
	board_evalCardCtrlPins();

	/*
	 * Reset system config on APU-RESET
	 */

	/* this setting can keep across S0i3 */
	g_p3tConfigLimit = 0xFF;

	/* EC will not set P3T again after S0i3 */
	app_thermal_resetP3tSetting ();

	/*
	 * Hook eSPI on-reset handler
	 */
	//app_espi_onReset();
}

/** ***************************************************
 * AUX# reset and PwrEn may have to be restored on Sleep Exit.
 * Below two static variables are shared between SleepEnter 
 * and SleepExit so as to restore the status.
 * ***************************************************/
static uint16_t _s_pinStU124 = 0;  /* status of U124 */
static uint16_t _s_pinStU117 = 0;  /* status of U117 */
static uint16_t _s_pwrEnRest = 0;  /* status of U117 (ex_TPM_PWR_EN/ex_DT_PWREN) and native GPIO EVAL_SLOT_PWR/X1_SLOT_PWREN */

/**
 * board_init_apuSleepEnterHandler
 *
 * @note
 *   handler to process apu sleep mode enter
 */
void board_init_apuSleepEnterHandler (void)
{
	/**
	 * Don't touch AUX reset across S3/S0i3
	 */
	_s_pinStU124 = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U124_I2C2_0x22, IOEXP_I2C_PORT_U124_I2C2_0x22, 0xFFFF);
	_s_pinStU117 = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U117_I2C2_0x21, IOEXP_I2C_PORT_U117_I2C2_0x21, 0xFFFF);

	_s_pwrEnRest = 0;
	_s_pwrEnRest |= gpio_read_pin(EVAL_SLOT_PWR) ? 0x0001 : 0; /* bit0 EVAL_SLOT_PWR */
	if (BRDID_is_Lilac_RE) {
		_s_pwrEnRest |= ioexp_get(ex_X1_SLOT_PWREN) ? 0x0002 : 0; /* bit1 X1_SLOT_PWREN */
	}
	else {
		_s_pwrEnRest |= gpio_read_pin(X1_SLOT_PWREN) ? 0x0002 : 0; /* bit1 X1_SLOT_PWREN */
	}

	uint32_t need2keepWlanPwr;
	GET_NV_OPTIONS(pwr_keepWlanPwrInS3, need2keepWlanPwr);

	if (g_ui8MondernStandbySupport) {
		/* Modern standby case */
		LOG_DBG("S0i3 enter proc ... U124:%04X, U117:%04X, EvSlot/X1Slot:%02X", _s_pinStU124, _s_pinStU117, _s_pwrEnRest);

		IOEXP_BatchStart;
		/* U124 */
		if (_s_pinStU124 & IOEXP_BitMask(ex_M2_SSD1_PWREN)) { /* if SSD1 power is enabled */
			/* and SSD1 is working as NVMe */
			if (ioexp_get(ex_M2_SSD1_PEDET)) {
				/* then turn off its power while SoC in S0i3 */
				IOEXP_BatchSet(ex_M2_SSD1_PWREN, 0);
			}
		}
		/* M2_SSD0 can work in NVMe mode only */
		IOEXP_BatchSet(ex_M2_SSD0_PWREN, 0);
		IOEXP_BatchEnd;

		/* ex_SMBUS1_BUFF_EN : S0i3 power saving purpose */
		if (_s_pinStU117 & IOEXP_BitMask(ex_SMBUS1_BUFF_EN)) { /* if ex_SMBUS1_BUFF_EN is enabled */
			/* set it to off in S0i3 for power saving */
			ioexp_set(ex_SMBUS1_BUFF_EN, 0);
		}

#ifdef CONFIG_BATTERY_MANAGEMENT
		/* PLAT-85968 */
		board_smtbty_chgPwrSavingS0i3Enter();
#endif

	} else {
		/* S3 */
		LOG_DBG("S3 enter proc ... U124:%04X, U117:%04X, EvSlot/X1Slot:%02X", _s_pinStU124, _s_pinStU117, _s_pwrEnRest);

		/* U124 */
		IOEXP_BatchStart;
		IOEXP_BatchSet(ex_M2_SSD1_PWREN, 0);	 /* IO_5 = 0 */
		IOEXP_BatchSet(ex_WWAN_PWREN, 0); 		 /* IO_11 = 0 */
		/** Assume mOS only enabled in S0i3 platform **
		 * Thus S3 can only occurs for mOS sleep.
		 * Otherwise, below expression has to differentiate it is mOS_S3 vs HOST_S3 case
		 */
		if (!need2keepWlanPwr && !app_manOs_getEnFlag()) {  /* pwr_keepWlanPwrInS3, required by [CZN] PLAT-64301 */
			/* IO_12 (Keep if need2keepWlanPwr or mOS_S3) */
			IOEXP_BatchSet(ex_WLAN_PWREN, 0);
		}
		IOEXP_BatchSet(ex_SD_PWREN, 0); 	     /* IO_12 = 0 */
		IOEXP_BatchSet(ex_M2_SSD0_PWREN, 0);	 /* IO_13 = 0 */
		IOEXP_BatchEnd;

		IOEXP_BatchStart;                        /* U117 */
		IOEXP_BatchSet(ex_TPM_PWR_EN, 0);        /* IO_1 = 0 */
		IOEXP_BatchEnd;
	}
}

/**
 * board_init_apuSleepExitHandler
 *
 * @note
 *   handler to process apu sleep mode exit
 */
void board_init_apuSleepExitHandler (void)
{
	/**
	 * Bugcheck 0xEF CRITICAL_PROCESS_DIED
	 *
	 *   One possible casue of Bugcheck 0xEF is NVMe/SSD be powered off
	 *   unexpectedly by on S0i3 resume as it executes app_misc_ApuResetHandler()
	 *
	 *   Log trace of a failed case as below:
	 *
	 *   >>> APU_RST_L_BUF <<< is 0
	 *   >>> SLP_S3_S0A3n <<< is 0
	 *   [PWRSEQ]     State transfer <17, 1>
	 *   [PWRSEQ]     Set pwr state 3
	 *   [PWRSEQ]     PwrStChangeHandler: from 0 to 3
	 *   S0i3 enter proc ... AUX:01DC, PwrEn:01FC
	 *   R IoExp 20 00 5F A 2
	 *   W IoExp 1A 01 1C A 2
	 *   [ManOS]      Set        _s_mosSt            (0xFF) st_UNINIT
	 *   R IoExp 21 00 AD A 2
	 *   R IoExp 21 00 AC A 2
	 *   >>> SLP_S3_S0A3n <<< is 1
	 *   [PWRSEQ]     State transfer <14, 1>
	 *   [PWRSEQ]     Set pwr state -1
	 *   [PWRSEQ]     PwrStChangeHandler: from 3 to -1
	 *   S0i3 exit proc ... AUX:01DC, PwrEn:01FC
	 *   W IoExp 1A 01 3C A 2
	 *   [PWRSEQ]     State transfer <16, 100>
	 *   R IoExp 21 00 AE A 2
	 *   R IoExp 21 00 AF A 2
	 *   HOOK_Init: set MsFlag 1, u8hadS3 1, KbcWakeEvt 0
	 *   HOOK_Init: set KbcWakeEvt = 2
	 *   APU RESET proc ... Set all AUX reset to 0 and all PwrEn (except network devices) to 0  << **unexpected**
	 *   W IoExp 1A 01 04 A 2
	 *   W IoExp 18 01 90 A 2
	 *   >>> APU_RST_L_BUF <<< is 1
	 *   [PWRSEQ]     Set pwr state 0
	 *   
	 *   The only possibility that causing this sequence is SoC exit S0i3 right away
	 *   (less than APP_MISC_APU_RST_MINIMUM_PULSE) millisecond. Hence ApuSleepExitHandler
	 */

	if (g_ui8MondernStandbySupport) {
		uint32_t ssd0d3c, ssd1d3c;

		GET_NV_OPTIONS(pwr_SSD0D3Cold, ssd0d3c);
		GET_NV_OPTIONS(pwr_SSD1D3Cold, ssd1d3c);
		/* Modern standby case */
		LOG_DBG("S0i3 exit proc ... U124:%04X, U117:%04X, EvSlot/X1Slot:%02X, SSD3C(%d, %d)", _s_pinStU124, _s_pinStU117, _s_pwrEnRest, ssd0d3c, ssd1d3c);

		IOEXP_BatchStart;
		/* U124 */
		if ((!ssd1d3c) && (_s_pinStU124 & IOEXP_BitMask(ex_M2_SSD1_PWREN))) { /* if SSD1 power was enabled */
			IOEXP_BatchSet(ex_M2_SSD1_PWREN, 1); /* then turn it on */
		}
		if ((!ssd0d3c) && (_s_pinStU124 & IOEXP_BitMask(ex_M2_SSD0_PWREN))) { /* if SSD0 power was enabled */
			IOEXP_BatchSet(ex_M2_SSD0_PWREN, 1); /* then turn it on */
		}
		IOEXP_BatchEnd;

		/* ex_SMBUS1_BUFF_EN : S0i3 power saving purpose */
		if (_s_pinStU117 & IOEXP_BitMask(ex_SMBUS1_BUFF_EN)) {   /* if ex_SMBUS1_BUFF_EN was enabled */
			ioexp_set(ex_SMBUS1_BUFF_EN, 1);                     /* restore its status */
		}

#ifdef CONFIG_BATTERY_MANAGEMENT
		/* PLAT-85968 */
		board_smtbty_chgPwrSavingS0i3Exit();
#endif

	} else {
		/* S3 */
		LOG("S3 exit proc ... U124:%04X, U117:%04X, EvSlot/X1Slot:%02X", _s_pinStU124, _s_pinStU117, _s_pwrEnRest);

		IOEXP_BatchStart;
		/* U124 */
		if (_s_pinStU124 & IOEXP_BitMask(ex_M2_SSD1_PWREN)) {    /* if SSD1 power was enabled */
			IOEXP_BatchSet(ex_M2_SSD1_PWREN, 1);                 /* then turn it on */
		}
		if (_s_pinStU124 & IOEXP_BitMask(ex_WWAN_PWREN)) {       /* if WWAN power was enabled */
			IOEXP_BatchSet(ex_WWAN_PWREN, 1);                    /* then turn it on */
		}
		if (_s_pinStU124 & IOEXP_BitMask(ex_WLAN_PWREN)) {       /* if WLAN power was enabled */
			IOEXP_BatchSet(ex_WLAN_PWREN, 1);                    /* then turn it on */
		}
		if (_s_pinStU124 & IOEXP_BitMask(ex_SD_PWREN)) {         /* if SD power was enabled */
			IOEXP_BatchSet(ex_SD_PWREN, 1);                      /* then turn it on */
		}
		if (_s_pinStU124 & IOEXP_BitMask(ex_M2_SSD0_PWREN)) {    /* if SSD0 power was enabled */
			IOEXP_BatchSet(ex_M2_SSD0_PWREN, 1);                 /* then turn it on */
		}
		IOEXP_BatchEnd;

		IOEXP_BatchStart;
		/* U117 */
		if (_s_pinStU117 & IOEXP_BitMask(ex_TPM_PWR_EN)) {
			IOEXP_BatchSet(ex_TPM_PWR_EN, 1);
		}
		IOEXP_BatchEnd;
	}
}

/**
 * board_init_smartMux_V0
 *
 * @note
 *   smart mux setting V0
 */
void board_init_smartMux_V0(void)
{
	for (uint8_t i = 0; i < 4; i++) {
		IOEXP_SETBIT( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			IOEXP_IsPushPullPin(_s_smartMuxTab[i].Pin) ? 1 : 0,
			IOEXP_IsOpenDrainPin(_s_smartMuxTab[i].Pin) ? 1 : 0,
			IOEXP_PORSeting(_s_smartMuxTab[i].Pin));

		IOEXP_SETMODE( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			IOEXP_IsPushPullPin(_s_smartMuxTab[i].Pin) ? 1 : 0,
			IOEXP_IsOpenDrainPin(_s_smartMuxTab[i].Pin) ? 1 : 0);
	}
}

/**
 * board_init_smartMux_V1
 *
 * @note
 *   smart mux setting V1
 */
void board_init_smartMux_V1(void)
{
	for (uint8_t i = 0; i < 4; i++) {
		IOEXP_SETBIT( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0,
			_s_smartMuxTab[i].MuxSetting[0]);

		IOEXP_SETMODE( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0);
	}
}

/**
 * board_init_smartMux_V2
 *
 * @note
 *   smart mux setting V2
 */
void board_init_smartMux_V2(void)
{
	for (uint8_t i = 0; i < 4; i++) {
		IOEXP_SETBIT( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0,
			_s_smartMuxTab[i].MuxSetting[1]);

		IOEXP_SETMODE( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0);
	}
}

/**
 * board_init_smartMux_V3
 *
 * @note
 *   smart mux setting V3
 */
void board_init_smartMux_V3(void)
{
	for (uint8_t i = 0; i < 4; i++) {
		IOEXP_SETBIT( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0,
			_s_smartMuxTab[i].MuxSetting[2]);

		IOEXP_SETMODE( IOEXP_I2cSlvAddr(_s_smartMuxTab[i].Pin), IOEXP_I2cPort(_s_smartMuxTab[i].Pin), IOEXP_IdxOfGroup(_s_smartMuxTab[i].Pin),
			1,
			0);
	}
}

/**
 * board_init_updateEcInfo
 *
 * @note
 *   update EC and PD version to MPC
 */
void board_init_updateEcInfo(void)
{

}
