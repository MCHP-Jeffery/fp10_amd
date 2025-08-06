/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include <errno.h>
#include <zephyr.h>
#include <device.h>
#include <drivers/espi.h>
#include <logging/log.h>
#include "gpio_ec.h"
#include "espi_hub.h"
#include "espioob_mngr.h"
#include "system.h"
#include "app_pseq.h"
#include "board_config.h"
#include "app_udc.h"
#include "sci.h"
#include "scicodes.h"
#include "errcodes.h"
#ifdef CONFIG_SOC_FAMILY_MEC
#include "mchp_vci.h"
#endif
#include "kbchost.h"
#include "task_handler.h"
#include "softstrap.h"
#include "smchost.h"

#if (CONFIG_USBC_CCGX)
#include "app_ccgx.h"
#endif
#if (CONFIG_USBC_4CC)
#include "app_4cc.h"
#endif
#include "app_usbc_task.h"
#include "app_ucsi_tunnel.h"
#include "app_btn.h"
#include "board_id.h"
#include "f_nv_options.h"
#include "ioexp_hub.h"
#include "board_vrCfg.h"
#include "board_pwrSrc.h"
#include "app_smtbty.h"
#include "app_manOs.h"
#include "dev_isl9241.h"
#include "app_acpi.h"
#include "board_init.h"
#include "acpi.h"
#include "board_sleep.h"
#include "smchost_extended.h"

LOG_MODULE_REGISTER(pwrmgmt, CONFIG_PWRMGT_LOG_LEVEL);

/* ************************** *
 *          Macro             *
 * ************************** */
#define POWER_SEQ_S5_TO_G3_DELAY         (3600)   // delay 3.6s

/* ************************** *
 *     static valuable        *
 * ************************** */
/* Track power sequencing events */
static bool pwrseq_failure;
/* init espi flag */
static bool init_espi = false;
/* System state machine */
static enum system_power_state current_state;
static enum system_power_state next_state;
/* System stage machine */
static enum system_power_seq_stage next_stage;
/* Status wait counter */
static uint32_t _s_slpS35WaitCnt = 0;
static uint32_t _s_gotoG3WaitCnt = 0;
static uint8_t _s_pwrStHadS3 = 0;
/* task slp ready */
static uint8_t *task_pseqSlpReady = NULL;

static char *system_power_state_str[] = {
	"SYSTEM_INIT_STATE",
	"SYSTEM_G3_STATE",
	"SYSTEM_S0_R_STATE",
	"SYSTEM_S0_STATE",
	"SYSTEM_S3_STATE",
	"SYSTEM_S4_STATE",
	"SYSTEM_S5_STATE"
};
/* ************************** *
 *     global valuable        *
 * ************************** */
uint32_t g_ui32_pwrBtnMissCnt = 0;
uint32_t g_pwrSeqDelay = 0;
/* This global variable is used mostly for pin configuration in board init */
uint8_t boot_mode_maf;
/* power button click to wake up vci mode */
uint8_t g_ui8PwrBtnVciFlag;
/* wwan_wlan D3 code flag */
uint8_t g_auxD3Cold = 0;

/* Handle S5 entry/exit and G3 exit */
static void app_pseq_exitS0(void);
void app_pseq_StateMachine(void);
void app_pseq_nextStep(enum system_power_seq_stage next, uint32_t delay);
void app_pseq_setupPwrCard(void);
void app_pseq_stateMonitor(void);

enum system_power_state app_pseq_systemState(void)
{
	return current_state;
}

/**
 * @brief sleep enter handler
 *
 * @param  signal: trigger signal
 * @param  status: power status
 */
static void app_pseq_slp_handler(uint32_t signal, uint32_t status)
{
	/* De-assert always indicates transition to S0 */
	if (status) {
		switch (current_state) {
		case SYSTEM_S5_STATE:
		case SYSTEM_S4_STATE:
		case SYSTEM_G3_STATE:
		case SYSTEM_S3_STATE:
			next_state = SYSTEM_S0_STATE;
			break;
		default:
			LOG_WRN("SLP_SX=1 while at %x", current_state);
			break;
		}
	} else  {
		/* SLPx assertion indicates a specific power system state */
		switch (signal) {
		case ESPI_VWIRE_SIGNAL_SLP_S3:
			LOG_DBG("SLP S3 asserted");
			next_state = SYSTEM_S3_STATE;
			break;
		case ESPI_VWIRE_SIGNAL_SLP_S4:
			LOG_DBG("SLP S4 asserted");
			next_state = SYSTEM_S4_STATE;
			break;
		case ESPI_VWIRE_SIGNAL_SLP_S5:
			LOG_DBG("SLP S5 asserted");
			next_state = SYSTEM_S5_STATE;
			break;
		default:
			break;
		}
	}
}

/**
 * @brief EC boot mode detect
 *
 * @param  boot_mode: SAF/MAF/SHARING
 */
static void handle_spi_sharing(uint8_t boot_mode)
{
	switch (boot_mode) {
	case FLASH_BOOT_MODE_SAF:
		LOG_DBG("Booted in SAF mode");
		/* TODO: set FET HIGH, not possible in MECC card */
		break;
	case FLASH_BOOT_MODE_G3_SHARING:
		LOG_DBG("Booted in G3 mode");
		/* TODO: set FET LOW, not possible in MECC card */
		break;
	case FLASH_BOOT_MODE_MAF:
		boot_mode_maf = 1;
		LOG_DBG("Booted in MAF mode");
		break;
	default:
		LOG_DBG("Boot in %x mode", boot_mode);
		break;
	}
}

/**
 * @brief power sequence error handler
 *
 * @param  error_code: sequence error code
 */
void app_pseq_error(uint8_t error_code)
{
	LOG_ERR("%s: %d", __func__, error_code);

	pwrseq_failure = true;
#ifdef CONFIG_POSTCODE_MANAGEMENT
	update_error(error_code);
#endif
	k_msleep(100);
}

/**
 * @brief power sequence task init
 */
static inline int app_pseq_task_init(void)
{
	int ret = 0;

	LOG_DBG("Power initialization...");

	current_state = SYSTEM_INIT_STATE;
	next_state = SYSTEM_INIT_STATE;

	/* SW strap always takes precedence */
#ifdef CONFIG_POWER_SEQUENCE_DISABLE_TIMEOUTS
	pwrseq_timeout_disabled = true;
	LOG_WRN("SW timeouts disabled: %d", pwrseq_timeout_disabled);
#endif /* CONFIG_POWER_SEQUENCE_DISABLE_TIMEOUTS */

	handle_spi_sharing(espihub_boot_mode());

	espihub_add_state_handler(app_pseq_slp_handler);

	/* Initiate the power sequence status */
	app_pseq_nextStep(POWER_INIT, 1);

	return ret;
}

/**
 * @brief power sequence transition to S0 handler
 */
static bool app_pseq_transitionToS0(void)
{
	bool valid_transition = false;

	switch (current_state) {
	case SYSTEM_G3_STATE: /* G3 -> S0 */
		/* in case the pins were off in G3 */
		board_evalCardCtrlPins();
		valid_transition = true;
		break;
	case SYSTEM_S5_STATE: /* S5 -> S0 */
		/* call manOs Exit S5 hook */
		app_manOs_ExitS5Hook();
		valid_transition = true;
		break;
	case SYSTEM_S3_STATE: /* S3 -> S0 */
		valid_transition = true;
		break;
	case SYSTEM_S0_R_STATE: /* S0R -> S0 */
		valid_transition = true;
		break;
	default:
		/* No action */
		break;
	}

	/* sleep is not allowed in S0 */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady &= ~BIT(0);

	/* Clear the qevent buffer in S0 */
	if (!g_ui8MondernStandbySupport) {
		ACPI_ClearQueuedEvts();
	}
	/* Enable the IBF and OBE interrupt */
	acpi_ibf_intr(ACPI_EC_0, EC_ACPI_INTR_EN); /* enable EC0 IBF interrupt */
	acpi_obe_intr(ACPI_EC_0, EC_ACPI_INTR_EN); /* enable EC0 OBE interrupt */
	acpi_ibf_intr(ACPI_EC_1, EC_ACPI_INTR_EN); /* enable EC1 IBF interrupt */

	/* enable the ACPI and others in S0 */
#ifdef CONFIG_UDC_MANAGEMENT
	app_postcode_turnOn();
#endif
	/* manOs hook */
	app_manOs_EnterS0Hook();
	/* turn on CHG_PROCHOTn interrupt */
	gpio_interrupt_configure_pin(CHG_PROCHOT_N, GPIO_INT_EDGE_BOTH);
	gpio_write_pin(PROCHOT, 0);
	/* Enable ACPI notify on S3->S0 if it's MS system; from == SYS_S0_R */
	if (g_ui8MondernStandbySupport && ACPI_isHostNotifyDisable()) {
		ACPI_EnableHostNotify();
	}
	gpio_set_power(APU_THERM_TRIP, MCHP_GPIO_CTRL_PWRG_VTR_IO);
#ifdef CONFIG_BATTERY_MANAGEMENT
	dev_isl9241_setProchot();
#endif
#if (CONFIG_USBC_CCGX)
	if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx)
		app_ccgx_updatePwrStatus(SYSTEM_S0_STATE);
#endif
	return valid_transition;
}

/**
 * @brief power sequence transition to S0R handler
 */
static bool app_pseq_transitionToS0R(void)
{
	bool valid_transition = true;

	if (_s_pwrStHadS3) {
		_s_pwrStHadS3 = 0;
		/* call the sleep exit */
		board_init_apuSleepExitHandler();
	}

	switch (current_state) {
	case SYSTEM_S5_STATE: /* S5 -> S0 */
		/* call manOs Exit S5 hook */
		app_manOs_ExitS5Hook();
		valid_transition = true;
		break;
	default:
		/* No action */
		break;
	}

	/* sleep is not allowed in S0R */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady &= ~BIT(0);

	return valid_transition;
}

/**
 * @brief power sequence transition to S3 handler
 */
static bool app_pseq_transitionToS3(void)
{
	bool valid_transition = false;

	switch (current_state) {
	case SYSTEM_S0_STATE: /* S0 -> S3 */
		app_pseq_exitS0();
		valid_transition = true;
		break;
	case SYSTEM_G3_STATE: /* G3 -> S3 */
		/* in case the pins were off in G3 */
		board_evalCardCtrlPins();
		valid_transition = true;
		break;
	case SYSTEM_S5_STATE: /* S5 -> S3 */
		/* call manOs Exit S5 hook */
		app_manOs_ExitS5Hook();
		valid_transition = true;
		break;
	default:
		break;
	}

	/* sleep is allowed in S3 */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady |= BIT(0);

	/* Set the flag after enter S3 */
	_s_pwrStHadS3 = 1;
	/* need to call the APU sleep handle and manos hook */
	board_init_apuSleepEnterHandler();
	app_manOs_EnterS3Hook();
#ifdef CONFIG_BATTERY_MANAGEMENT
	dev_isl9241_setProchot();
#endif
	if (g_ui8MondernStandbySupport) {
#ifdef CONFIG_SLEEP
		board_slp_enableKSxWakeup();
#endif
		/* need to disable the IBF and OBE interrupt */
		acpi_ibf_intr(ACPI_EC_0, EC_ACPI_INTR_DIS); /* disable EC0 IBF interrupt */
		acpi_obe_intr(ACPI_EC_0, EC_ACPI_INTR_DIS); /* disable EC0 OBE interrupt */
		acpi_ibf_intr(ACPI_EC_1, EC_ACPI_INTR_DIS); /* disable EC1 IBF interrupt */
	}
#if (CONFIG_USBC_CCGX)
	if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx)
		app_ccgx_updatePwrStatus(SYSTEM_S3_STATE);
#endif
	return valid_transition;
}

/**
 * @brief power sequence transition to S4 handler
 */
static bool app_pseq_transitionToS4(void)
{
	/* There is no S4 power status in EC side. So always return true */
	bool valid_transition = true;

	/* sleep is allowed in S4 */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady = true;

	switch (current_state) {
	default:
		break;
	}
	return valid_transition;
}

/**
 * @brief power sequence transition to S5 handler
 */
static bool app_pseq_transitionToS5(void)
{
	bool valid_transition = false;

	switch (current_state) {
	case SYSTEM_S3_STATE: /* S3 -> S5 */
		valid_transition = true;
		break;
	case SYSTEM_S0_STATE: /* S0 -> S5 */
		app_pseq_exitS0();
		valid_transition = true;
		break;
	case SYSTEM_G3_STATE: /* G3 -> S5 */
		/* in case the pins were off in G3 */
		board_evalCardCtrlPins();
		valid_transition = true;
		break;
	default:
		/* No action */
		break;
	}

	/* sleep is allowed in S5 */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady |= BIT(0);

	brdId_transitionToS5();

	/* clear WWAN and WLAN D3 cold flag in S5 */
	g_auxD3Cold = 0;

	/* Update the EC/PD version to MPC (Flag to make sure only report one time) */
	board_init_updateEcInfo();

	/* Clear MS flag, it is expected the flag should be set on every normal boot
	 * Also, the QEvt queue can be cleard or not properly base on this flag.
	 */
	g_ui8MondernStandbySupport = 0;

	/* Set g_slideToShutdownEnabled to 0 everytime SoC enters S4/S5
	 * As thus, delay to send PwrBtn to FCH will not happen in BIOS phase.
	 * Expecting BIOS to set this flag on during POST.
	 */
	g_slideToShutdownEnabled = 0;

	/* Ensure postcode LEDs are off at first time entering S5 */
#ifdef CONFIG_UDC_MANAGEMENT
	app_postcode_turnOff();
#endif

	/* call manOs Enter S5 hook */
	app_manOs_EnterS5Hook();

#ifdef CONFIG_BATTERY_MANAGEMENT
	dev_isl9241_setProchot();
#endif

#if (CONFIG_USBC_CCGX)
	if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx)
		app_ccgx_updatePwrStatus(SYSTEM_S5_STATE);
#endif
	return valid_transition;
}

/**
 * @brief power sequence transition to G3 handler
 */
static bool app_pseq_transitionToG3(void)
{
	bool valid_transition = false;

	switch (current_state) {
	case SYSTEM_S3_STATE: /* S3 -> G3 */
		valid_transition = true;
		break;
	case SYSTEM_S0_STATE: /* S0 -> G3 */
		app_pseq_exitS0();
		valid_transition = true;
		break;
	case SYSTEM_S5_STATE: /* S5 -> G3 */
		/* call manOs Exit S5 hook */
		app_manOs_ExitS5Hook();
		valid_transition = true;
		break;
	case SYSTEM_INIT_STATE: /* Init -> G3 */
		valid_transition = true;
		break;
	default:
		/* No action */
		break;
	}

	/* sleep is allowed in G3 */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady |= BIT(0);

#ifdef CONFIG_VR_CONFIG_TABLE
	/*
	 * VR is powered by S5 rail so in G3 means it will definately exit low pwr mode on next S5 entering
	`*/
	board_vrCfg_exitLowPwrMode();
#endif
#ifdef CONFIG_UDC_MANAGEMENT
	app_postcode_turnOff();
#endif
	LOG_WRN("[VCI]      app_vci_samplePwrBtn: %d", g_ui8PwrBtnVciFlag);
	if (g_ui8PwrBtnVciFlag) {
		g_ui8PwrBtnVciFlag = 0;
		app_pseq_nextStep(FROM_G3_TO_S0, 5);
		app_smtbty_frozen();
	}
#if (CONFIG_USBC_CCGX)
	if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx)
		app_ccgx_updatePwrStatus(SYSTEM_G3_STATE);
#endif
	return valid_transition;
}

/**
 * @brief power sequence need to update system status
 */
static void app_pseq_update(void)
{
	bool valid_sx_transition = false;

	LOG_DBG("PwrStChangeHandler: from %s to %s", system_power_state_str[current_state],
			system_power_state_str[next_state]);

	if (next_state != SYSTEM_S0_STATE && next_state != SYSTEM_S0_R_STATE) {
		_s_pwrStHadS3 = 0;
	}

	switch (next_state) {
	case SYSTEM_S0_STATE:
		valid_sx_transition = app_pseq_transitionToS0();
		if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
			amd_crb_drivers_tps_setSxAppConfig(TYPEC_PORT_0_IDX, SYSTEM_S0_STATE);
#if PD_TRIPPORT_ENABLE
			amd_crb_drivers_tps_setSxAppConfig(TYPEC_PORT_2_IDX, SYSTEM_S0_STATE);
#endif
		}
		break;
	case SYSTEM_S0_R_STATE:
		valid_sx_transition = app_pseq_transitionToS0R();
		break;
	case SYSTEM_S3_STATE:
		valid_sx_transition = app_pseq_transitionToS3();
		break;
	case SYSTEM_S4_STATE:
		valid_sx_transition = app_pseq_transitionToS4();
		break;
	case SYSTEM_S5_STATE:
		valid_sx_transition = app_pseq_transitionToS5();
		break;
	case SYSTEM_G3_STATE:
		valid_sx_transition = app_pseq_transitionToG3();
		if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
			amd_crb_drivers_tps_setSxAppConfig(TYPEC_PORT_0_IDX, SYSTEM_G3_STATE);
#if PD_TRIPPORT_ENABLE
			amd_crb_drivers_tps_setSxAppConfig(TYPEC_PORT_2_IDX, SYSTEM_G3_STATE);
#endif
		}
		break;
	default:
		break;
	}

	if (valid_sx_transition) {
		LOG_INF("System transition %s -> %s", system_power_state_str[current_state],
				system_power_state_str[next_state]);
		current_state = next_state;

		/* update GPIO setting based on power sequence */
		__autoGen_runtimeGpioSwitching(current_state);
	} else {
		LOG_ERR("Unsupported next state: %s", system_power_state_str[next_state]);
		/* Do not transition to invalid state,
		 * stay in current valid role.
		 */
		next_state = current_state;
	}
}

/**
 * @brief Routine that handles eSPI handshake with PMC.
 *
 * This routines also handles system events such as enter/exit S3/S4/S5 and
 * user events related to power/reset sequence.
 *
 * @param p1 pointer to additional task-specific data.
 * @param p2 pointer to additional task-specific data.
 * @param p2 pointer to additional task-specific data.
 *
 */
void app_pseq_thread(void *p1, void *p2, void *p3)
{
	uint32_t period = *(uint32_t *)p1;
	task_pseqSlpReady = (uint8_t*) p2;
	/* Can enter sleep before first circle */
	if (task_pseqSlpReady != NULL)
		*task_pseqSlpReady |= BIT(0);
	app_pseq_task_init();

	while (true) {
		k_msleep(period);

		/* Run the delay for stage change */
		if (g_pwrSeqDelay) {
			if (g_pwrSeqDelay >= 1)
				g_pwrSeqDelay--;

			if (0 == g_pwrSeqDelay) {
				/* The main state machine for power sequence */
				app_pseq_StateMachine();
			} else {
				/* cannot sleep during stage change */
				if (task_pseqSlpReady != NULL)
					*task_pseqSlpReady &= ~BIT(0);
			}
		} else {
			smchost_pwrbtn_post_signal_probe();
			/* monitor power sequence when without transaction */
			app_pseq_stateMonitor();
		}

		app_btn_monitor();

#ifndef CONFIG_ESPI_OOB_CHANNEL_RX_ASYNC
		/*
		 * When eSPI OOB RX callback is not enabled, downstream OOBs
		 * need to be polled within the thread. This is blocking call.
		 */
		/* Disable as OOB callback is enabled */
		oob_rx_cb_handler();
#endif
	}
}

/**
 * @brief power sequence exit S0 handler
 */
static void app_pseq_exitS0(void)
{
	/* Start of exit S0 */
#ifdef CONFIG_UDC_MANAGEMENT
	app_postcode_turnOff();
#endif

	/* manOS hook */
	app_manOs_ExitS0Hook();

	/* hook eSPI on-reset */
	espihub_onReset();

	/* turn off CHG_PROCHOTn interrupt */
	gpio_interrupt_configure_pin(CHG_PROCHOT_N, GPIO_INT_DISABLE);
	gpio_write_pin(PROCHOT, 0);
	/* End of exit S0 */
}

/**
 * @brief go to power state and call the correspending handler
 *
 * @param  st: system status
 */
void app_pseq_setPwrStatus(enum system_power_state st)
{
	if (next_state != st) {
		LOG_DBG("Changing PwrSt to %s", system_power_state_str[st]);

		next_state = st;

		/* Update pwrseq state when state change request is present
		 * and no power sequence failure.
		 */
		if ((next_state != current_state) && (!pwrseq_failure)) {
			app_pseq_update();
		}

		if (st == SYSTEM_G3_STATE)
			LOG_DBG("Done of PwrSt SYS_G3");
		else if (st >= SYSTEM_S3_STATE)
			LOG_DBG("Done of PwrSt SYS_S%d", (st - 1));
		else if (st == SYSTEM_S0_STATE)
			LOG_DBG("Done of PwrSt SYS_S0");
		else if (st == SYSTEM_S0_R_STATE)
			LOG_DBG("Done of PwrSt SYS_S0_R");
	}
}

/**
 * @brief return current system status
 *
 * @retval current system status
 */
enum system_power_state app_pseq_getPwrStatus(void)
{
	return current_state;
}

/**
 * @brief switch to next state machine step
 *
 * @param  next:   new status
 * @param  delay:  ms to delay
 */
void app_pseq_nextStep(enum system_power_seq_stage next, uint32_t delay)
{
	LOG_DBG("State transfer <%d, %d>", next, delay);

	g_pwrSeqDelay = delay;
	if (STATE_NO_CHANGE != next) {
		next_stage = next;
	}
}

/**
 * @brief if it is during the system status transition
 *
 * @retval True if busy
 */
bool app_pseq_isBusy(void)
{
	return g_pwrSeqDelay ? true : false;
}

/**
 * @brief Run in the power sequence thread to maintain state machine
 */
void app_pseq_StateMachine(void)
{
	switch (next_stage) {
/*
 * EC power sequence mechanism in thread
 */
		case POWER_INIT:
			app_pseq_nextStep(SETUP_GPIO_DEFAULT, 1);
			break;

		case SETUP_GPIO_DEFAULT:
			app_pseq_nextStep(ENTER_TO_G3, 10);
			break;

		case ENTER_TO_G3:
			app_pseq_setPwrStatus(SYSTEM_G3_STATE);
			break;
/*
 * G3 -> S5
 */
		case FROM_G3_TO_S5:
			gpio_write_pin(EC_ALW_EN, 1);
			gpio_write_pin(EC_18ALW_EN, 1);
			if (gpio_read_pin(ALW_SYS_PWRGD)) {
				app_pseq_nextStep(PWRGD_ASSERTED, 20);
			} else {
				app_pseq_nextStep(STATE_NO_CHANGE, 1);
			}
			app_smtbty_frozen();
			break;

		case PWRGD_ASSERTED:
			gpio_write_pin(PM_RSMRST, 0);
			gpio_write_pin(EC_ALW_EN, 1);
			gpio_write_pin(EC_18ALW_EN, 1);

			/* PD power role adjust when enter S5 */
			brdId_pdPowerRoleS5();

			/*
			 * IO expander initialization
			 * After SYSTEM_ALW_PG goes high and prior to release RSMRST# (by Endy, 2020/12/07)
			 */
			board_ioexp_initIoExp(); /* The only request of TPM_S0I3# is to set it as input before EC is going to drive EC_SLP_S5_L High */
			                         /* As it is OD_1 so this is satisfied, it will be OD_0 until BIOS set it (before hand over to OS) */

			app_pseq_nextStep(RELEASE_RSMRST, 1);
			break;

		case RELEASE_RSMRST:
#ifdef CONFIG_VR_CONFIG_TABLE
			/* Do SVI3 config before release RSMRSTn */
			board_vrCfg_vr_init();
#endif
			/* Init eSPI */
			if (!init_espi) {
				LOG_INF("eSPI init!\n");
				int ret = espihub_init();
				if (ret) {
					LOG_ERR("Failed to init espi %d", ret);
				}
				init_espi = true;
			}
			LOG_INF("PM_RSMRST rise!\n");
			gpio_write_pin(PM_RSMRST, 1);
			app_ccgx_systemPowerOn();
			app_pseq_setPwrStatus(SYSTEM_S5_STATE);

			/* Requirement from PEO:
			 *   1. needs to auto power on system from G3
			 *   2. stay in S5 if shutdown from S0
			 */
			// if (BRDID_isPEO) {
				// app_pseq_nextStep(FROM_S5S3_TO_S0, 100);
			// }
			break;
/*
 * G3 -> S0
 */
 		case FROM_G3_TO_S0:
 			gpio_write_pin(PM_RSMRST, 0);
 			gpio_write_pin(EC_ALW_EN, 1);
 			gpio_write_pin(EC_18ALW_EN, 1);

			if (gpio_read_pin(ALW_SYS_PWRGD)) {
				app_pseq_nextStep(PWRGD_ASSERTED_IN_DC_MODE, 20);
			} else {
				app_pseq_nextStep(STATE_NO_CHANGE, 1);
			}
			break;
		case PWRGD_ASSERTED_IN_DC_MODE:
			gpio_write_pin(EC_ALW_EN, 1);
			gpio_write_pin(EC_18ALW_EN, 1);

			/* PD power role adjust when enter S5 */
			brdId_pdPowerRoleS5();

			/*
			 * IO expander initialization
			 * After SYSTEM_ALW_PG goes high and prior to release RSMRST# (by Endy, 2020/12/07)
			 */
			board_ioexp_initIoExp();
			app_pseq_nextStep(RELEASE_RSMRST_IN_DC_MODE, 20);
			break;

		case RELEASE_RSMRST_IN_DC_MODE:
#ifdef CONFIG_VR_CONFIG_TABLE
			/* Do SVI3 config before release RSMRSTn */
			board_vrCfg_vr_init();
#endif
			/* Init eSPI */
			if (!init_espi) {
				LOG_INF("eSPI init!\n");
				int ret = espihub_init();
				if (ret) {
					LOG_ERR("Failed to init espi %d", ret);
				}
				init_espi = true;
			}
			LOG_INF("PM_RSMRST rise!\n");
			gpio_write_pin(PM_RSMRST, 1);
			app_ccgx_systemPowerOn();
			app_pseq_nextStep(FROM_S5S3_TO_S0, 30); // In DC case, apply 30ms delay after RSMRSTn to 1, so
			                                        // RTCCLK can stable before next step
			break;
/*
 * S5 -> G3
 */
		case FROM_S5_TO_G3:
			gpio_write_pin(EC_SLP_S5_N, 0);
			gpio_write_pin(EC_SLP_S3_S0A3_N, 0);
			gpio_write_pin(PM_RSMRST, 0);
			app_pseq_nextStep(FROM_S5_TO_G3_Part2, 10);
			break;

		case FROM_S5_TO_G3_Part2:
			gpio_write_pin(EC_18ALW_EN, 0);
			app_pseq_nextStep(FROM_S5_TO_G3_Part3, 10);
			break;

		case FROM_S5_TO_G3_Part3:
			gpio_write_pin(EC_ALW_EN, 0);
			app_pseq_setPwrStatus(SYSTEM_G3_STATE);
			break;
/*
 * S5 -> S0
 */
		/* SoC may be waken up by other reason asynchronously */
		case FROM_S5S3_TO_S0:
			/* if apply a 20ms FCH_PWRBTN here. Hence, use a side function to generate the pulse.
			 * And jump to next status to start to monitor SLP_S3/SLP_S5
			 * */
			app_btn_triggerPwrBtn(20);
			app_pseq_nextStep(FROM_S3_TO_S0, 1);
			break;
/*
 * S3 -> S0
 */
 		case FROM_S3_TO_S0:
 			if (!gpio_read_pin(SLP_S3) && !gpio_read_pin(SLP_S5)) {
 			
 				/* Maple CRB HW requires a small time gap between EC_SLP_S5_N and EC_SLP_S3_S0A3_N */
				if (0) {
					/* We can't allow this code to be preempted, and delay 500us to pull up EC_SLP_S3_S0A3_N */
	 				unsigned int key = arch_irq_lock();
	 				gpio_write_pin(EC_SLP_S5_N, 1);
	 				k_busy_wait(500);
	 				gpio_write_pin(EC_SLP_S3_S0A3_N, 1);
					arch_irq_unlock(key);
				} else {
					gpio_write_pin(EC_SLP_S5_N, 1);
					gpio_write_pin(EC_SLP_S3_S0A3_N, 1);
				}
				
				/* DDR5 PwrCtrl */
				brdId_ctrl_Ddr5SidimmPwrEn(1);

				app_pseq_setPwrStatus(SYSTEM_S0_R_STATE);
				app_pseq_nextStep(TRANSFERED_INTO_S0, 100);

				_s_slpS35WaitCnt = 0;

 			} else {
				/* Power sequence thread sleep every 1ms counter step size need to adjust based on it */
 				_s_slpS35WaitCnt += 1;
				app_pseq_nextStep(STATE_NO_CHANGE, 1);

				/* For any reason the PwrBtn pulse is not taking effect,
				 * Jump back to S5 delay 2s
				 */
				if (_s_slpS35WaitCnt > 2000) {
					/* record the power missing message and report in ECRAM for debug purpose */
					g_ui32_pwrBtnMissCnt ++;
					_s_slpS35WaitCnt = 0;

					/* set to 0 before rollback */
					brdId_ctrl_Ddr5SidimmPwrEn(0);
					app_pseq_nextStep(FROM_S0_TO_S3S5, 1);
				}
			}
 			break;

 		case TRANSFERED_INTO_S0:
			/* Set DEPOP_MUTEn to HIGH */
 			ioexp_set(ex_DEPOP_MUTEn, 1);
			app_pseq_setPwrStatus(SYSTEM_S0_STATE);
 			break;
/*
 * S0 -> S3/S5
 */
		case FROM_S0_TO_S3S5:
			ioexp_set(ex_DEPOP_MUTEn, 0);
			// Keep pin configuration same with legacy ec
			// gpio_set_power(APU_THERM_TRIP, MCHP_GPIO_CTRL_PWRG_OFF);
 			if (gpio_read_pin(SLP_S5)) {
 				/* S0 -> S5 */
 				app_pseq_nextStep(FROM_S0_TO_S5, 1);
 			} else {
 				 /* S0 -> S3 */
 				gpio_write_pin(EC_SLP_S3_S0A3_N, 0);
				app_pseq_setPwrStatus(SYSTEM_S3_STATE);
 			}
 			break;

 		case FROM_S0_TO_S5:
			/* Only Lilac RevB needs this */
			if (brdId_supportDdr5()) {
#ifdef DDR5_PWR_EN
				/* needs to assert DDR5 VR_EN more than 33ms then de-assert after when enter S5  */
				gpio_write_pin(DDR5_PWR_EN, 1);
#endif  /* DDR5_PWR_EN */
				app_pseq_nextStep(FROM_S0_TO_S5_DDR5, 1);
			}
			else {
				app_pseq_nextStep(GOING_TO_S5, 2);
			}
			break;

		case FROM_S0_TO_S5_DDR5:
			if (brdId_supportDdr5()) {
#ifdef DDR5_PWR_EN
				/* RevB needs to assert DDR5 VR_EN for 33ms then de-assert after when enter S5  */
				gpio_write_pin(DDR5_PWR_EN, 0);
#endif  /* DDR5_PWR_EN */
				app_pseq_nextStep(GOING_TO_S5, 32);
			}
			else {
				app_pseq_nextStep(GOING_TO_S5, 2);
			}
 			break;

		case GOING_TO_S5:
			gpio_write_pin(EC_SLP_S5_N, 0);
			gpio_write_pin(EC_SLP_S3_S0A3_N, 0);

#ifdef CONFIG_VR_CONFIG_TABLE
			/*
			 * Try to setup VDDCORE when enters S5
			 * (After S0 power is off, as thus even SoC bouncing up this will done before EC turn on S0 power for next run)
			 */
			board_vrCfg_setupVddCore();
#endif
			brdId_ctrl_Ddr5SidimmPwrEn(0);
			app_pseq_setPwrStatus(SYSTEM_S5_STATE);
 			break;
/*
 * S0 -> G3 -> S0
 */
 		case FORCE_RESET:
 			gpio_write_pin(EC_SLP_S5_N, 0);
 			gpio_write_pin(EC_SLP_S3_S0A3_N, 0);
 			gpio_write_pin(EC_ALW_EN, 0);
 			app_pseq_nextStep(FORCE_RESET_Part2, 20);
			break;

		case FORCE_RESET_Part2:
			/* Separated as two parts on Lilac/Mayan
			 * to insert 20ms delay before turning off
			 * EC_1_8V_ALW_EN to workaround CPLD glitch.
			 */
			gpio_write_pin(EC_18ALW_EN, 0);
			gpio_write_pin(PM_RSMRST, 0);
			app_pseq_setPwrStatus(SYSTEM_G3_STATE);
			app_pseq_nextStep(FORCE_RESET_G3_TO_S5, 3000);
			break;

		case FORCE_RESET_G3_TO_S5:
			gpio_write_pin(EC_ALW_EN, 1);
			gpio_write_pin(EC_18ALW_EN, 1);
			if (gpio_read_pin(ALW_SYS_PWRGD)) {
				app_pseq_nextStep(FORCE_RESET_PWRGD_ASSERTED, 20);
			} else {
				app_pseq_nextStep(STATE_NO_CHANGE, 1);
			}
			app_smtbty_frozen();
			break;

		case FORCE_RESET_PWRGD_ASSERTED:

			/* PD power role adjust when enter S5 */
			brdId_pdPowerRoleS5();

			/*
			 * IO expander initialization
			 * After SYSTEM_ALW_PG goes high and prior to release RSMRST# (by Endy, 2020/12/07)
			 */
			board_ioexp_initIoExp(); /* The only request of TPM_S0I3# is to set it as input before EC is going to drive EC_SLP_S5_L High */
									 /* As it is OD_1 so this is satisfied, it will be OD_0 until BIOS set it (before hand over to OS) */
#ifdef CONFIG_VR_CONFIG_TABLE
			/* Do SVI3 config before release RSMRSTn */
			board_vrCfg_vr_init();
#endif
			gpio_write_pin(PM_RSMRST, 1);
			app_pseq_setPwrStatus(SYSTEM_S5_STATE);
			app_pseq_nextStep(FROM_S5S3_TO_S0, 200);
			break;
/*
 * Sx -> G3 -(if has AC)-> S5
 */
		 case FORCE_G3:
			 gpio_write_pin(EC_SLP_S5_N, 0);
			 gpio_write_pin(EC_SLP_S3_S0A3_N, 0);
			 gpio_write_pin(PM_RSMRST, 0);
			 app_pseq_nextStep(FORCE_G3_Part2, 10);
			 break;

		 case FORCE_G3_Part2:
			 gpio_write_pin(EC_18ALW_EN, 0);
			 app_pseq_nextStep(FORCE_G3_Part3, 10);
			 break;

		 case FORCE_G3_Part3:
			 gpio_write_pin(EC_ALW_EN, 0);
			/* Update PwrStatus as G3 */
			 app_pseq_setPwrStatus(SYSTEM_G3_STATE);
			/* Force off 3000ms in G3 */
			 app_pseq_nextStep(ENTER_TO_G3, 3000);
			break;

		default:
			break;
	}
}

/**
 * @brief system status monitor and do the correspending react.
 */
void app_pseq_stateMonitor(void)
{
	enum system_power_state pwrSt = app_pseq_getPwrStatus();

	if (SYSTEM_S4_STATE != pwrSt && SYSTEM_S5_STATE != pwrSt) {
		_s_gotoG3WaitCnt = POWER_SEQ_S5_TO_G3_DELAY;
	}

	switch (pwrSt) {
		case SYSTEM_INIT_STATE:
			break;
		case SYSTEM_G3_STATE:
#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
#if STANDBY_WITH_G3_POWER
			/* do nothing here */
#else
			if (BRDID_isPEO) {
				/* do nothing here */
				/* SLT request G3_Standby mode */
				LOG_INF("Detect SLT board and keep system in G3_Standby_Mode");
			} else if (board_pwrSrc_hasAcPowerSource() || g_S5AlwEnFlag) {
				/* AC present */
				app_pseq_nextStep(FROM_G3_TO_S5, 500);
			}
#endif /* STANDBY_WITH_G3_POWER */
#endif /* CONFIG_POWER_SOURCE_MANAGEMENT */
			break;
		case SYSTEM_S0_STATE:
			if (gpio_read_pin(SLP_S3)) {
				app_pseq_nextStep(FROM_S0_TO_S3S5, 1);
			}
			break;
		case SYSTEM_S3_STATE:
			/* S3 -> S0 */
			if (!gpio_read_pin(SLP_S3)) {
				app_pseq_nextStep(FROM_S3_TO_S0, 1);
			}
			/* S3 -> S5; In case the SLP_S5n/SLP_S3_S0A3n sent from APU is mis-ordered. */
			if (gpio_read_pin(SLP_S5)) {
				app_pseq_nextStep(FROM_S0_TO_S5, 1);
			}
			break;
		case SYSTEM_S4_STATE:
		case SYSTEM_S5_STATE:
 			if (!gpio_read_pin(SLP_S3) && !gpio_read_pin(SLP_S5)) {
 				app_pseq_nextStep(FROM_S3_TO_S0, 1);
				app_smtbty_frozen();
				break;
 			}

#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
#if (!STANDBY_WITH_G3_POWER)
			if (!board_pwrSrc_hasAcPowerSource() && !g_S5AlwEnFlag) {
#endif
#endif /* CONFIG_POWER_SOURCE_MANAGEMENT */
				/* sleep is not allowed in S4/5 DC mode */
				if (task_pseqSlpReady != NULL)
					*task_pseqSlpReady &= ~BIT(0);

				/*
				 * Apply a S5 to G3 delay for
				 *   1. Keep mosfet Uxx on to allow +12V_RUN power rail discharge
				 *   2. debounce CHG_ACOK.
				 *      For example both AC, PD were connected but powered by AC,
				 *      then a removing of AC can cause system be in G3 for very short period,
				 *      which is not necessary and may cause USBC Alt. mode issue.
				*/
				if (_s_gotoG3WaitCnt > 1) {
					_s_gotoG3WaitCnt -= 1;
					break;
				} else {
					_s_gotoG3WaitCnt = 0;
				}

				app_pseq_nextStep(FROM_S5_TO_G3, 1);

				brdId_pdPowerRoleG3();

#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
#if (!STANDBY_WITH_G3_POWER)
			} else {
				_s_gotoG3WaitCnt = POWER_SEQ_S5_TO_G3_DELAY;
			}
#endif
#endif /* CONFIG_POWER_SOURCE_MANAGEMENT */
			break;
		default:
			break;
	}
}


