/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "app_acpi.h"
#include "board_config.h"
#include "board_id.h"
#include "gpio_ec.h"
#include "f_nv_options.h"
#include "app_thermal.h"
#include "board_pwrSrc.h"
#include "dev_isl9241.h"
#include "app_pseq.h"
#include "system.h"
#include "sci.h"
#include "scicodes.h"
#include "smc.h"
#include "board_id.h"
#include "app_AcDcSwitch.h"
#include "board_smtbty.h"
#include "app_thermal.h"
#include "board_smtbty.h"
#include "app_ucsi_tunnel.h"
#include "app_usbc_task.h"
#include "postcode_led_hub.h"
#include "amd_crb_drivers_hpi.h"
#if (CONFIG_USBC_4CC)
#include "app_4cc.h"
#endif
#if (CONFIG_USBC_CCGX)
#include "app_ccgx.h"
#endif
#include "f_nv_options.h"
#include "i2c_hub.h"
#include <drivers/pwm.h>
#include "ec_version.h"
#include "board_sleep.h"
#include "app_btn.h"
#include "periphmgmt.h"
#ifdef CONFIG_ECDBGI_SUPPORT
#include "ec_debug.h"
#endif
#if CONFIG_SELECTABLE_DAC_VALUE
#include "board_dac.h"
#endif
#include "dbgRw.h"
LOG_MODULE_REGISTER(acpi, CONFIG_ACPI_LOG_LEVEL);

/* ************************** *
 *          Macro             *
 * ************************** */
#ifndef I2C_DAC_PWR_PORT
#define I2C_DAC_PWR_PORT  I2C_0
#endif

#define SMART_MUX_DUTY_CYCLE        (100u)
#define SMART_MUX_PWM_FREQ_MULT     (480u)

/* ************************** *
 *     extern valuable        *
 * ************************** */
extern uint8_t g_ui8AC_Time_cnt;     /* In second, 60 stands for 1 min. */
extern uint8_t g_ui8DC_Time_cnt;     /* In second */
extern uint8_t g_ui8Virtual_ACDC_STATUS;
/* wwan and wlan D3 cold flag */
extern uint8_t g_auxD3Cold;

/* ************************** *
 *     global valuable        *
 * ************************** */
uint8_t g_slyType = 0;
/* allow Bios to write Bios info and Mac address to EC */
bool g_allow_BiosInfo_MacAddr_Report = true;

/*
 * Smart Mux 1.0 (Mayan/Lilac PoC)
 *   Implement fixed PWM backlight and Mux setting for Case 1/2
 */
uint8_t g_smartMuxSetting = 0;

/* flag for S0i3 enter */
uint8_t g_ui8MondernStandbySupport = 0;
/* flag for slide shutdown enable/disable */
uint8_t g_slideToShutdownEnabled = 0;
/* flag to reset EC */
bool g_ecResetAfterSetOptions = false;

/* WRITE-1-to-CLEAR */
uint8_t g_u8EcStateFlags = 0;

/* holds the value of macros MS_uPEP_HOOK_XXXX */
uint8_t g_aslGpFlags = 0xFF;
uint8_t g_uPepHook = 0;

/* True: USB4 disable and False: USB4 enable. As USB4 enable by default, so default value is false */
bool g_usb4Disable = false;
bool g_tbt3Disable = false;
bool g_portDisable = false;

/* Force power on re-timer for FW update */
bool g_forceRtPower = false;

/* bios debug log enable/disable flag */
bool g_biosDebugLogEnable = true;

/* ************************** *
 *     static valuable        *
 * ************************** */
/* postcode align with screen flag */
static uint8_t _s_alignPostCodeWithScreenBacklight = 0;
/* smart mux related setting */
static struct k_work_poll smartMux_work;
static struct k_poll_event smartMux_work_event;
static struct k_poll_signal smartMux_work_signal;

static const struct device *devPWM;

/*
 * ACPI fake notify queue
 *
 *   for EVENT IDs being written to the queue, EC will
 *   notify to OS later as long as ACPI notify is enabled.
 *
 *   This is a simplified version than what in PHX.
 *   It works only for EVENT set before ACPI Notify is enabled.
 */
static uint8_t _s_fakeEventId = 0;

/**
 * @brief ACPI fake notify queue
 *
 * @param isRead Host read or write.
 * @param ui8Idx acpi offset
 * @param pui8Data pointer to buffer holding the data.
 */
static void AcpiFakeNotifyQueueHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (isRead) {
		*pui8Data = _s_fakeEventId;
	} else if (*pui8Data) {
		_s_fakeEventId = *pui8Data;
	}
}

/*
 * PWM channel uses main clock frequency i.e. 48 MHz.
 * For desired frequency of 1 kHz, division should be:
 *
 * division = main clock freq / desired freq.
 *          = 48 MHz / 1 kHz = 48000.
 *
 * PWM Duty cycle = pulse width / period.
 *
 * To calculate duty cycle in percentage, multiplier should be:
 * multiplier = division / 100
 *            = 48000 / 100 =480.
 */
static void smartMux_1P0_SetPwm(bool turnOn)
{
	int ret = 0;

	if (turnOn) {
		ret = pwm_pin_set_cycles(devPWM, 0,
				SMART_MUX_PWM_FREQ_MULT * SMART_MUX_DUTY_CYCLE,
				SMART_MUX_PWM_FREQ_MULT * (SMART_MUX_DUTY_CYCLE / 2), 0);

		if (ret) {
			LOG_WRN("pwm error: %d", ret);
		}
	} else {
		/* set period and dutycycle to 0 to disable PWM module */
		ret = pwm_pin_set_cycles(devPWM, 0, 0, 0, 0);

		if (ret) {
			LOG_WRN("pwm error: %d", ret);
		}
	}
}

/**
 * @brief smart mux 1P0 timer callback
 */
static void smartMux_1P0_eventProc (struct k_work *w)
{
	if (smartMux_work_signal.result) {
		if (0 == g_smartMuxSetting) {
			/*
			 * Restore SmartMux Ctrl PINs to default
			 */
			board_init_smartMux_V0();

			/* turn off PWM */
			smartMux_1P0_SetPwm(0);
		} else if (1 == g_smartMuxSetting) {
			/*
			 * All pins Pp output (SmartMux 1.0 case 1)
			 */
			board_init_smartMux_V1();

			/* turn on PWM */
			smartMux_1P0_SetPwm(1);
		} else if (2 == g_smartMuxSetting) {
			/*
			 * All pins Pp output (SmartMux 1.0 case 2)
			 */
			board_init_smartMux_V2();

			/* turn on PWM */
			smartMux_1P0_SetPwm(1);
		}  else if (3 == g_smartMuxSetting) {
			/* Mayan/Lilac have these pins reused with FPR. Change the drive type
			 * and enable PWM if SmartMux 1.5+ is enabled
			 *
			 * All pins Pp output LOW (for SmartMux 1.5+)
			 */
			board_init_smartMux_V3();

			/* turn on PWM */
			smartMux_1P0_SetPwm(1);
		}
	}
	smartMux_work_event.state = K_POLL_STATE_NOT_READY;
	smartMux_work_signal.signaled = 0;
	k_work_poll_submit(
		&smartMux_work,
		&smartMux_work_event, 1,
		K_FOREVER);

	LOG_DBG("Apply SmartMux 1.0 setting Case %d", g_smartMuxSetting);
}

/**
 * @brief ACPI callback for ECRAM empty
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiGpioHandler_NULL (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint8_t cc = 1;
	if (isRead)
		*pui8Data = cc++;
}

/**
 * @brief ACPI callback for prochotsetting00 ECRAM 0xB2
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_ProchotSetting00 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	extern uint8_t g_p3tConfigLimit;

	if (isRead) {
		*pui8Data = g_p3tConfigLimit;
	} else {
		if (*pui8Data != g_p3tConfigLimit) {
			g_p3tConfigLimit = *pui8Data;

			app_thermal_resetP3tSetting();

#ifdef CONFIG_BATTERY_MANAGEMENT
			dev_isl9241_setProchot();
#endif
		}
	}
}

/**
 * @brief ACPI callback for prochotsetting01 ECRAM 0xB3
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_ProchotSetting01 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t u8FakeBatteryLevel; /* [6:0] */
	uint8_t p3tLimitEn_AC;      /* [7] - Enable for AC case */
	GET_NV_OPTIONS(chg_FakeDcLevel,       u8FakeBatteryLevel);
	GET_NV_OPTIONS(thm_p3tLimitEn_AC,     p3tLimitEn_AC);

	if (isRead) {
		*pui8Data = (p3tLimitEn_AC ? 0x80 : 0x00) | (0x7F & u8FakeBatteryLevel);
	} else {
		uint8_t tmp;
		bool changedFlag = false;

		tmp = 0x7F & (*pui8Data);
		if (tmp <= 100 && tmp != u8FakeBatteryLevel) {
			changedFlag = true;
			u8FakeBatteryLevel = tmp;
		}

		tmp = (0x80 & *pui8Data) ? 1 : 0;
		if (tmp != p3tLimitEn_AC) {
			changedFlag = true;
			p3tLimitEn_AC = tmp;
		}

		if (changedFlag) {
			SET_NV_OPTIONS(chg_FakeDcLevel,   u8FakeBatteryLevel);
			SET_NV_OPTIONS(thm_p3tLimitEn_AC, p3tLimitEn_AC);
#ifdef CONFIG_BATTERY_MANAGEMENT
			dev_isl9241_setProchot();
#endif
		}
	}
}

/**
 * @brief ACPI callback for prochotsetting02 ECRAM 0xB4
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_ProchotSetting02 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Data = 0;

	uint8_t ProchotAcDebounce; /* [1:0] */
	uint8_t ProchotDuration;   /* [4:2] */
	uint8_t ProchotDcDebounce; /* [6:5] */
	uint8_t p3tLimitEn_DC;     /* [7] - Enable for DC-Only case */
	GET_NV_OPTIONS(chg_ProchotAcDebounce, ProchotAcDebounce);
	GET_NV_OPTIONS(chg_ProchotDuration,   ProchotDuration);
	GET_NV_OPTIONS(chg_ProchotDcDebounce, ProchotDcDebounce);
	GET_NV_OPTIONS(thm_p3tLimitEn_DC,     p3tLimitEn_DC);

	ui8Data = (ProchotAcDebounce & 0x03) | ((ProchotDuration & 0x07) << 2) | ((ProchotDcDebounce & 0x03) << 5) | ((p3tLimitEn_DC & 0x01) << 7);

	if (isRead) {
		*pui8Data = ui8Data;
	} else {
		if (ui8Data != *pui8Data) {
			ui8Data = *pui8Data;

			ProchotAcDebounce = ui8Data & 0x03;
			ProchotDuration = (ui8Data >> 2) & 0x07;
			ProchotDcDebounce = (ui8Data >> 5) & 0x03;
			p3tLimitEn_DC = (ui8Data >> 7) & 0x01;

			SET_NV_OPTIONS(chg_ProchotAcDebounce, ProchotAcDebounce);
			SET_NV_OPTIONS(chg_ProchotDuration,   ProchotDuration);
			SET_NV_OPTIONS(chg_ProchotDcDebounce, ProchotDcDebounce);
			SET_NV_OPTIONS(thm_p3tLimitEn_DC,     p3tLimitEn_DC);

#ifdef CONFIG_BATTERY_MANAGEMENT
			dev_isl9241_setProchot();
#endif
		}
	}
}

/**
 * @brief ACPI callback for prochotsetting03 ECRAM 0xB5
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_ProchotSetting03 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t optionVal; /* [5:0] */
	GET_NV_OPTIONS(chg_DcProchotLevel, optionVal);
	if (isRead) {
		*pui8Data = optionVal;
	} else {
		if (optionVal != (*pui8Data & 0x3F)) {
			optionVal = (*pui8Data & 0x3F);
			SET_NV_OPTIONS(chg_DcProchotLevel, optionVal);

#ifdef CONFIG_BATTERY_MANAGEMENT
			dev_isl9241_setProchot();
#endif
		}
	}
}

/**
 * @brief ACPI callback for switch01 ECRAM 0xB6
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_SW01 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Data;
	uint32_t optionVal;
	extern bool g_ucsiTunnelEnabled;

	if (isRead) {
		ui8Data = 0;

		GET_NV_OPTIONS(chg_UseNvdcMode, optionVal);
		if (!optionVal) {
			ui8Data |= 0x01;                        /* Bit[0] - !chg_UseNvdcMode */
		} else {
			ui8Data &= (~0x01);
		}

		if (g_ucsiTunnelEnabled) {
			ui8Data |= 0x02;                        /* Bit[1] - g_ucsiTunnelEnabled */
		} else {
			ui8Data &= (~0x02);
		}

		GET_NV_OPTIONS(thm_uploadOnboardTemp, optionVal);
		if (optionVal) {
			ui8Data |= 0x04;                        /* Bit[2] - thm_uploadOnboardTemp */
		} else {
			ui8Data &= (~0x04);
		}

		GET_NV_OPTIONS(thm_uploadEvalCardTemp, optionVal);
		if (optionVal) {
			ui8Data |= 0x08;                        /* Bit[3] - thm_uploadEvalCardTemp */
		} else {
			ui8Data &= (~0x08);
		}

		GET_NV_OPTIONS(f_wirelessManagability, optionVal);
		if (optionVal) {
			ui8Data |= 0x10;                        /* Bit[4] - f_wirelessManagability */
		} else {
			ui8Data &= (~0x10);
		}

		GET_NV_OPTIONS(f_s0i3KbcWake, optionVal);
		if (optionVal) {
			ui8Data |= 0x20;                        /* Bit[5] - f_s0i3KbcWake */
		} else {
			ui8Data &= (~0x20);
		}

		GET_NV_OPTIONS(pwr_keepWlanPwrInS3, optionVal);
		if (optionVal) {
			ui8Data |= 0x40;                        /* Bit[6] - pwr_keepWlanPwrInS3 */
		} else {
			ui8Data &= (~0x40);
		}

		GET_NV_OPTIONS(pwr_keepWlanPwrInS4, optionVal);
		if (optionVal) {
			ui8Data |= 0x80;                        /* Bit[7] - pwr_keepWlanPwrInS4 */
		} else {
			ui8Data &= (~0x80);
		}

		*pui8Data = ui8Data;
	} else {
		ui8Data = *pui8Data;

		if (ui8Data & (0x01)) {                     /* Bit[0] - !chg_UseNvdcMode */
			/*
			 * Ensure PCIe slot power are off in bypass mode (PLAT-76765)
			 */
			gpio_write_pin(EVAL_SLOT_PWR, 0);
#ifdef X1_SLOT_PWREN
			gpio_write_pin(X1_SLOT_PWREN, 0);
#endif
#ifdef ex_DT_PWREN
			ioexp_set(ex_DT_PWREN, 0);
#endif
			SET_NV_OPTIONS(chg_UseNvdcMode, 0);
		} else {
			SET_NV_OPTIONS(chg_UseNvdcMode, 1);
		}

		if (ui8Data & (0x02)) {                     /* Bit[1] - g_ucsiTunnelEnabled */
			g_ucsiTunnelEnabled = 1;
		} else {
			g_ucsiTunnelEnabled = 0;
		}

		if (ui8Data & (0x04)) {                     /* Bit[2] - thm_uploadOnboardTemp */
			SET_NV_OPTIONS(thm_uploadOnboardTemp, 1);
		} else {
			SET_NV_OPTIONS(thm_uploadOnboardTemp, 0);
		}

		if (ui8Data & (0x08)) {                     /* Bit[3] - thm_uploadEvalCardTemp */
			SET_NV_OPTIONS(thm_uploadEvalCardTemp, 1);
		} else {
			SET_NV_OPTIONS(thm_uploadEvalCardTemp, 0);
		}

		if (ui8Data & (0x10)) {                     /* Bit[4] - f_wirelessManagability */
			SET_NV_OPTIONS(f_wirelessManagability, 1);
			gpio_set_power(MPM_EVENT_N, MCHP_GPIO_CTRL_PWRG_VTR_IO);
		} else {
			SET_NV_OPTIONS(f_wirelessManagability, 0);
			gpio_set_power(MPM_EVENT_N, MCHP_GPIO_CTRL_PWRG_OFF);
		}

		if (ui8Data & (0x20)) {                     /* Bit[5] - f_s0i3KbcWake */
			SET_NV_OPTIONS(f_s0i3KbcWake, 1);
		} else {
			SET_NV_OPTIONS(f_s0i3KbcWake, 0);
		}

		if (ui8Data & (0x40)) {                     /* Bit[6] - pwr_keepWlanPwrInS3 */
			SET_NV_OPTIONS(pwr_keepWlanPwrInS3, 1);
		} else {
			SET_NV_OPTIONS(pwr_keepWlanPwrInS3, 0);
		}

		if (ui8Data & (0x80)) {                     /* Bit[7] - pwr_keepWlanPwrInS4 */
			SET_NV_OPTIONS(pwr_keepWlanPwrInS4, 1);
		} else {
			SET_NV_OPTIONS(pwr_keepWlanPwrInS4, 0);
		}
	}
}

/**
 * @brief ACPI callback for switch02 ECRAM 0xB7
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_SW02 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Data;
	uint32_t optionVal;

	bool isProchotSettingChanged = false;

	if (isRead) {
		ui8Data = 0;

		if (g_slideToShutdownEnabled) {
			ui8Data |= 0x01;                        /* Bit[0] - g_slideToShutdownEnabled */
		} else {
			ui8Data &= (~0x01);
		}

		GET_NV_OPTIONS(espi_ResetInS0i3 , optionVal);
		if (optionVal) {
			ui8Data |= 0x02;                        /* Bit[1] - g_eSPIResetInS0i3 */
		} else {
			ui8Data &= (~0x02);
		}

		if (g_allow_BiosInfo_MacAddr_Report) {
			ui8Data |= 0x04;                        // Bit[2] - bios info mac address report enable/disable
		} else {
			ui8Data &= (~0x04);
		}

		GET_NV_OPTIONS(chg_AcOnlyProchot, g_isThrottleApuInAcOnly);
		if (g_isThrottleApuInAcOnly) {
			ui8Data |= 0x08;                        /* Bit[3] - Charger PROCHOT# to throttle APU in AC only case */
		} else {
			ui8Data &= (~0x08);
		}

		GET_NV_OPTIONS(pwr_SSD0D3Cold, optionVal);
		if (optionVal) {
			ui8Data |= 0x10;                        /* Bit[4] - SSD0 D3-Code enable */
		} else {
			ui8Data &= (~0x10);
		}

		GET_NV_OPTIONS(pwr_SSD1D3Cold, optionVal);
		if (optionVal) {
			ui8Data |= 0x20;                        /* Bit[5] - SSD1 D3-Code enable */
		} else {
			ui8Data &= (~0x20);
		}

		GET_NV_OPTIONS(chg_DcOnlyProchot, g_isThrottleApuInDcOnly);
		if (g_isThrottleApuInDcOnly) {
			ui8Data |= 0x40;                        /* Bit[6] - Charger PROCHOT# to throttle APU in DC only case */
		} else {
			ui8Data &= (~0x40);
		}
		
		if (g_ui8MondernStandbySupport) {
			ui8Data |= 0x80;                        /* Bit[7] - g_ui8MondernStandbySupport */
		} else {
			ui8Data &= (~0x80);
		}

		*pui8Data = ui8Data;
	} else {
		ui8Data = *pui8Data;

		if (ui8Data & (0x01)) {                     /* Bit[0] - g_slideToShutdownEnabled */
			g_slideToShutdownEnabled = 1;
		} else {
			g_slideToShutdownEnabled = 0;
		}

		if (ui8Data & (0x02)) {                     /* Bit[1] - g_eSPIResetInS0i3 */
			SET_NV_OPTIONS(espi_ResetInS0i3, 1);
		} else {
			SET_NV_OPTIONS(espi_ResetInS0i3, 0);
		}

													/* Bit[2] - bios info mac address report enable/disable */
												    /* read only */

		if (ui8Data & (0x08)) {
			if (!g_isThrottleApuInAcOnly)
				isProchotSettingChanged = true;

			SET_NV_OPTIONS(chg_AcOnlyProchot, 1);   /* Bit[3] - Charger PROCHOT# to throttle APU in AC only case */
			g_isThrottleApuInAcOnly = 1;
		} else {
			if (g_isThrottleApuInAcOnly)
				isProchotSettingChanged = true;

			SET_NV_OPTIONS(chg_AcOnlyProchot, 0);
			g_isThrottleApuInAcOnly = 0;
		}

		if (ui8Data & (0x10)) {
			SET_NV_OPTIONS(pwr_SSD0D3Cold, 1);       /* Bit[4] - SSD0 D3-Code enable */
		} else {
			SET_NV_OPTIONS(pwr_SSD0D3Cold, 0);
		}

		if (ui8Data & (0x20)) {
			SET_NV_OPTIONS(pwr_SSD1D3Cold, 1);       /* Bit[5] - SSD1 D3-Code enable */
		} else {
			SET_NV_OPTIONS(pwr_SSD1D3Cold, 0);
		}

		if (ui8Data & (0x40)) {
			if (!g_isThrottleApuInDcOnly)
				isProchotSettingChanged = true;

			SET_NV_OPTIONS(chg_DcOnlyProchot, 1);    /* Bit[6] - Charger PROCHOT# to throttle APU in DC only case */
			g_isThrottleApuInDcOnly = 1;
		} else {
			if (g_isThrottleApuInDcOnly)
				isProchotSettingChanged = true;

			SET_NV_OPTIONS(chg_DcOnlyProchot, 0);
			g_isThrottleApuInDcOnly = 0;
		}

		if (ui8Data & (0x80)) {                     /* Bit[7] - g_ui8MondernStandbySupport */
			g_ui8MondernStandbySupport = 1;
		} else {
			g_ui8MondernStandbySupport = 0;
		}

#ifdef CONFIG_BATTERY_MANAGEMENT
		/* notify the PROCHOT reconfig event if setting changed. */
		if (isProchotSettingChanged) {
			dev_isl9241_setProchot();
		}
#endif
	}
}

/**
 * @brief ACPI callback for switch03 ECRAM 0xB8
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_SW03 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Data;
	uint32_t optionVal;
	bool max695x_status;

	if (isRead) {
		ui8Data = 0;

		GET_NV_OPTIONS(f_TurnOnPostCode, optionVal);
		if (optionVal) {
			ui8Data |= 0x01;                          /* Bit[0] - f_TurnOnPostCode */
		} else {
			ui8Data &= (~0x01);
		}

		if (_s_alignPostCodeWithScreenBacklight) {
			ui8Data |= 0x02;                          /* Bit[1] - _s_alignPostCodeWithScreenBacklight */
		} else {
			ui8Data &= (~0x02);
		}

		ui8Data &= 0xF3;
		if (g_smartMuxSetting) {                     /* Bit[3:2] - g_smartMuxSetting */
			ui8Data |= ((g_smartMuxSetting & 0x03) << 2);
		}

		if (g_biosDebugLogEnable) {                  /* Bit[4] - g_biosDebugLogEnable */
			ui8Data |= 0x10;
		} else {
			ui8Data &= (~0x10);
		}

		if (g_auxD3Cold & 0x20) {
			ui8Data |= 0x20;                         /* Bit[5] - WWAN D3-Code enable */
		} else {
			ui8Data &= (~0x20);
		}

		if (g_auxD3Cold & 0x40) {
			ui8Data |= 0x40;                         /* Bit[6] - WLAN D3-Code enable */
		} else {
			ui8Data &= (~0x40);
		}

		if (g_auxD3Cold & 0x80) {
			ui8Data |= 0x80;                        /* Bit[7] - LOM D3-Code enable */
		} else {
			ui8Data &= (~0x80);
		}

		*pui8Data = ui8Data;
	} else {
		ui8Data = *pui8Data;

		/* BIOS would read the ECRAM to compare this value. If it is the same as BIOS setting, BIOS would not write value
		 * It will have problem. So, comment out write this setting to EC NV ram.
		 * Let BIOS modify this setting every time if it is disabled.
		 */
		GET_NV_OPTIONS(f_TurnOnPostCode, optionVal);
		if (ui8Data & 0x01) {
			SET_NV_OPTIONS(f_TurnOnPostCode, 1);      /* Bit[0] - f_TurnOnPostCode */
		} else {
			SET_NV_OPTIONS(f_TurnOnPostCode, 0);
		}
		max695x_status = postcode_led_hub_get_sts();       /* refresh MAX695x setting if needed. */
		if ((ui8Data & 0x01) && !max695x_status) {
			postcode_led_hub_set_sts(true);
			postcode_led_hub_32bit_turnOn(16);
		} else if (!(ui8Data & 0x01) && max695x_status) {
			postcode_led_hub_32bit_turnOff();
			postcode_led_hub_set_sts(false);
		}

		if (ui8Data & 0x02) {
			_s_alignPostCodeWithScreenBacklight = 1;  /* Bit[1] - _s_alignPostCodeWithScreenBacklight */
		} else {
			_s_alignPostCodeWithScreenBacklight = 0;
		}

		if (g_smartMuxSetting != ((ui8Data & 0x0C) >> 2)) { /* Bit[3:2] - g_smartMuxSetting */
			g_smartMuxSetting = ((ui8Data & 0x0C) >> 2);
			k_poll_signal_raise(&smartMux_work_signal, 1);
		}

		if (ui8Data & 0x10) {                         /* Bit[4] - g_biosDebugLogEnable */
			g_biosDebugLogEnable = true;
		} else {
			g_biosDebugLogEnable = false;
		}

        if (ui8Data & (0x20)) {
            g_auxD3Cold |= 0x20;               // Bit[5] - WWAN D3-Code enable
        } else {
        	g_auxD3Cold &= (~0x20);
        }

        if (ui8Data & (0x40)) {
        	g_auxD3Cold |= 0x40;               // Bit[6] - WLAN D3-Code enable
        } else {
        	g_auxD3Cold &= (~0x40);
        }

		if (ui8Data & (0x80)) {
			g_auxD3Cold |= 0x80;               // Bit[7] - LOM D3-Code enable
		} else {
			g_auxD3Cold &= (~0x80);
		}
	}
}

/**
 * @brief ACPI callback for switch03 ECRAM 0xB8
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiSwitchHandler_SW04 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Data;

	if (isRead) {
		ui8Data = 0;
		
		if (g_auxD3Cold & 0x01) {
			ui8Data |= 0x01;                        // Bit[0] - SD D3-Code enable
		} else {
			ui8Data &= (~0x01);
		}

		*pui8Data = ui8Data;
	} else {
		ui8Data = *pui8Data;

		if (ui8Data & (0x01)) {
			g_auxD3Cold |= 0x01;                    // Bit[0] - SD D3-Code enable
		} else {
			g_auxD3Cold &= (~0x01);
		}
	}
}

/**
 * @brief DC switch handlers ECRAM 0xC7
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIDCTimeHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (isRead) {
		GET_NV_OPTIONS(chg_DcTime, *pui8Data);
	} else {
		SET_NV_OPTIONS(chg_DcTime, *pui8Data);
	}
}

/**
 * @brief AC switch handlers ECRAM 0xC8
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIACTimeHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (isRead) {
		GET_NV_OPTIONS(chg_AcTime, *pui8Data);
	} else {
		SET_NV_OPTIONS(chg_AcTime, *pui8Data);
	}
}

/**
 * @brief ACPI EC Event handler1 ECRAM 0xCB
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIEcEventFlagsHandler1(uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	/* Write-1-to-clear */
	if (isRead) {
		*pui8Data = g_u8EcStateFlags;
	} else {
		g_u8EcStateFlags &= ~(*pui8Data);
	}
}

/**
 * @brief ACPI EC Event handler2 ECRAM 0xCC
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIEcEventFlagsHandler2(uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t retVal = 0;
	/* Read-only */
	if (isRead) {
		retVal |= (app_btn_isFchPwrBtnNotifyEnabled() ? 0x01 : 0x00); /* BIT[0] -  1: Notify PwrBtn; 0: Don't notify PwrBtn */

		*pui8Data = retVal;
	}
}

/**
 * @brief ACPI EC version handler ECRAM 0xB8~BC
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiEcVersionHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Length, ui8Index;

	if (isRead) {
		uint8_t ui8Buff[10];
		ui8Length = ec_version_stringGet(3, ui8Buff, sizeof(ui8Buff));
		ui8Index = ui8Idx - ACPI_EC_FW_VERSION;

		if (!ui8Length || ui8Index > ui8Length) {
			return;
		}
		*pui8Data = ui8Buff[ui8Index];
	}
}

/**
 * @brief ACPI EC build date handler ECRAM 0xBD~C0
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiEcBuildDateHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Length, ui8Index;
	static uint8_t strBuf[4] = {0, 0, 0, 0};

	if (isRead) {
		if (0 == strBuf[0]) {
			uint8_t ui8Buff[11];
			ui8Length = ec_version_stringGet(2, ui8Buff, sizeof(ui8Buff));
			if (!ui8Length) return;
			uint16_t yyyy = (ui8Buff[0] - '0') * 1000 + 
							(ui8Buff[1] - '0') * 100 + 
							(ui8Buff[2] - '0') * 10 + 
							(ui8Buff[3] - '0');
			uint8_t mm =	(ui8Buff[5] - '0') * 10 + 
							(ui8Buff[6] - '0');

			strBuf[0] = (uint8_t)((yyyy - 2010) >= 10 ? ('A' + (yyyy - 2010)) : ('0' + (yyyy - 2010)));
			strBuf[1] = (uint8_t)(mm >= 10 ? ('A' + (mm - 10)) : ('0' + mm));
			strBuf[2] = ui8Buff[8];
			strBuf[3] = ui8Buff[9];
		}

		ui8Index = ui8Idx - ACPI_EC_FW_BUILD_DATE;
		if (0 == strBuf[0] || ui8Index >= 4) {
			return;
		}
		*pui8Data = strBuf[ui8Index];
	}
}

/**
 * @brief ACPI EC build time handler ECRAM 0xC1~C6
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void AcpiEcBuildTimeHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Length, ui8Index;

	if (isRead) {
		uint8_t ui8Buff[10];
		ui8Length = ec_version_stringGet(6, ui8Buff, sizeof(ui8Buff));
		ui8Index = ui8Idx - ACPI_EC_FW_BUILD_TIME;

		if (!ui8Length || ui8Index > ui8Length) {
			return;
		}
		*pui8Data = ui8Buff[ui8Index];
	}
}


/**
 * @brief Miscellaneous status and control in acpi ec namespace
 *
 * @param isRead Host read or write.
 * @param ui8Idx acpi offset
 * @param pui8Data pointer to buffer holding the data.
 */
void ACPIMiscStatusControlHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t AcDcSwitchEnableFlag;
	GET_NV_OPTIONS(chg_AcDcSwitch, AcDcSwitchEnableFlag);
	/* Bit[1] - 1, BIOS enable AC/DC switch
	 *			0, BIOS disable AC/DC switch
	 * Bit[2] - 1, BIOS enable ACPI mode
	 *			0, BIOS disable ACPI mode
	 * Bit[7:6] - target sleep mode
	 *			0, N\A, reserved for S0i3
	 *			1, S3
	 *			2, S4
	 *			3, S5
	 */
	if (isRead) {
		if (AcDcSwitchEnableFlag) {
			*pui8Data |=  AMD_AC_DC_SWITCH_ENABLE;
		} else {
			*pui8Data &= ~AMD_AC_DC_SWITCH_ENABLE;
		}

		if (!ACPI_isHostNotifyDisable()) {
			*pui8Data |=  AMD_ACPI_MODE_ENABLE;
		} else {
			*pui8Data &= ~AMD_ACPI_MODE_ENABLE;
		}

		*pui8Data &= 0x3F; /* clear field of g_slyType. APU always read as 0. */
	} else {

		if (*pui8Data & AMD_AC_DC_SWITCH_ENABLE) {
			gpio_set_type(CHG_ACOK, GPIO_OPEN_DRAIN);

			SET_NV_OPTIONS(chg_AcDcSwitch, 1);
#ifdef CONFIG_BATTERY_MANAGEMENT
			if (!AcDcSwitchEnableFlag) {
				dev_isl9241_setProchot();
			}
#endif
		} else {
			gpio_set_type(CHG_ACOK, GPIO_INPUT);

			g_LoadfakeBatteryData = 0;
			g_ui8AC_Time_cnt = 0;
			g_ui8DC_Time_cnt = 0;
			SET_NV_OPTIONS(chg_AcDcSwitch, 0);

#ifdef CONFIG_BATTERY_MANAGEMENT
			if (AcDcSwitchEnableFlag) {
				dev_isl9241_setProchot();
			}
#endif
		}

		g_slyType = (*pui8Data >> 6) & 0x03; /* set g_slyType */

		if (*pui8Data & AMD_ACPI_MODE_ENABLE) {
			ACPI_EnableHostNotify();
		} else {
			ACPI_DisableHostNotify();
		}
	}
}

/**
 * @brief ACPI battery charge throttle ECRAM 0xEA
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryChargeThrottle (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	/* _DSM F1 charge throttle (0 to 100)
	 *
	 * A value of 40 percent indicates the battery should be
	 * charged at 40 percent of maximum rate.
	 * A value of 0 percent indicates battery charging should
	 * be stopped until this method is called again.
	 *
	 * Read charge throttle
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_CHARGE_THROTTLE)) {
		*pui8Data = app_battery_ChargeThrottleGet(app_battery_selectedGet());
	}

	/*
	 * Set charge throttle
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_CHARGE_THROTTLE)) {
		app_battery_ChargeThrottleSet(app_battery_selectedGet(), *pui8Data);
	}
}

/**
 * @brief ACPI battery low handler ECRAM 0xD2~D3
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryLowHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint16_t u16Temp;
	static uint16_t _s_u16Value;

	/*
	 * Return LSB of previously saved battery low threshold.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_LOW)) {
		*pui8Data = (uint8_t)(_s_u16Value & 0xff);
	}

	/*
	 * Save current battery low threshold, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_LOW + 1)) {
		_s_u16Value = app_battery_lowThresholdGet(app_battery_selectedGet());
		*pui8Data = (uint8_t)((_s_u16Value >> 8) & 0xff);
	}

	/*
	 * Save LSB of battery low threshold
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_LOW)) {
		_s_u16Value = (uint16_t)(*pui8Data);
	}

	/*
	 * Save MSB of battery low threshold, then set the battery low threshold.
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_LOW + 1)) {
		u16Temp = (uint16_t)(*pui8Data);
		_s_u16Value &= 0xFF;
		_s_u16Value |= ((u16Temp << 8) & 0xFF00);
		app_battery_lowThresholdSet(app_battery_selectedGet(), _s_u16Value);
	}
}

/**
 * @brief ACPI battery critical handler ECRAM 0xD4~D5
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryCriticalHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint16_t u16Temp;
	static uint16_t _s_u16Value;

	/*
	 * Return LSB of previously saved battery critical threshold.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_CRITICAL)) {
		*pui8Data = (uint8_t)(_s_u16Value & 0xff);
	}

	/*
	 * Save current battery critical threshold, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_CRITICAL + 1)) {
		_s_u16Value = app_battery_criticalThresholdGet(app_battery_selectedGet());
		*pui8Data = (uint8_t)((_s_u16Value >> 8) & 0xff);
	}

	/*
	 * Save LSB of battery critical threshold
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_CRITICAL)) {
		_s_u16Value = (uint16_t)(*pui8Data);
	}

	/*
	 * Save MSB of battery critical threshold, then set the of battery critical
	 * threshold.
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_CRITICAL + 1)) {
		u16Temp = (uint16_t)(*pui8Data);
		_s_u16Value &= 0xFF;
		_s_u16Value |= ((u16Temp << 8) & 0xFF00);
		app_battery_criticalThresholdSet(app_battery_selectedGet(), _s_u16Value);
	}
}

/**
 * @brief ACPI battery trip point handler ECRAM 0xD6~D7
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryTripPointHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint16_t u16Temp;
	static uint16_t _s_u16Value;

	/*
	 * Return LSB of previously saved battery Trip Point.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_TRIP_POINT)) {
		*pui8Data = (uint8_t)(_s_u16Value & 0xff);
	}

	/*
	 * Save current battery Trip Point, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_TRIP_POINT + 1)) {
		_s_u16Value = app_battery_tripPointGet(app_battery_selectedGet());
		*pui8Data = (uint8_t)((_s_u16Value >> 8) & 0xff);
	}

	/*
	 * Save LSB of battery Trip Point
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_TRIP_POINT)) {
		_s_u16Value = (uint16_t)(*pui8Data);
	}

	/*
	 * Save MSB of battery Trip Point, then set the battery Trip Point.
	 */
	else if(!isRead && (ui8Idx == ACPI_BATTERY_TRIP_POINT + 1)) {
		u16Temp = (uint16_t)(*pui8Data);
		_s_u16Value &= 0xFF;
		_s_u16Value |= ((u16Temp << 8) & 0xFF00);

		app_battery_clearTrippedFlag(app_battery_selectedGet());
		app_battery_tripPointSet(app_battery_selectedGet(), _s_u16Value);
	}
}

/**
 * @brief ACPI battery temperature handler ECRAM 0xD8~D9
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryTemperatureHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_TEMPERATURE)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_TEMPERATURE + 1)) {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_Temperature, &ui16Data))
			ui16Data = 0xFFFF;
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery max error handler ECRAM 0xDA~DB
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryMaxErrorHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_MAX_ERROR)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_MAX_ERROR + 1)) {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_MaxError, &ui16Data))
			ui16Data = 0xFFFF;
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery cycle count handler ECRAM 0xDC~DD
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryCycleCountHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_CYCLE_COUNT)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_CYCLE_COUNT + 1)) {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_CycleCount, &ui16Data))
			ui16Data = 0xFFFF;
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery current handler ECRAM 0xDE~DF
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryCurrentHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static int16_t i16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_CURRENT)) {
		*pui8Data = (uint8_t)(i16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_CURRENT + 1)) {
		if (g_LoadfakeBatteryData) {
			if (g_ui8Virtual_ACDC_STATUS & ACPI_BATTERY_CONNECTED) {
				if (g_ui8Virtual_ACDC_STATUS & ACPI_AC_CONNECTED) {
					/* AC+DC so report as charging */
					i16Data = FAKE_BATTERY_CHARGE_CURRENT;
				} else {
					/* DC only so discharging */
					i16Data = FAKE_BATTERY_DISCHARGE_CURRENT;
				}
			} else {
				i16Data = 0;
			}
		} else {
			if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_Current, &i16Data))
				i16Data = 0x0;
		}
		*pui8Data = (uint8_t)((i16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery voltage handler ECRAM 0xDA~DB
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryVoltageHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_VOLTAGE)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_VOLTAGE + 1)) {
		if (!g_LoadfakeBatteryData) {
			if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_Voltage, &ui16Data))
				ui16Data = 0xFFFF;
		} else {
			ui16Data = FAKE_BATTERY_VOLTAGE;
		}
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery design voltage handler ECRAM 0xDC~DD
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryDesignVoltageHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_DESIGN_VOLTAGE)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_DESIGN_VOLTAGE + 1)) {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_DesignVoltage, &ui16Data))
			ui16Data = 0xFFFF;
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery remaining capacity handler ECRAM 0xDE~DF
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryRemainingCapacityHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if( isRead && (ui8Idx == ACPI_BATTERY_REMAINING_CAPACITY) ) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if( isRead && (ui8Idx == ACPI_BATTERY_REMAINING_CAPACITY + 1) ) {
		ui16Data = board_battery_remainingCapacity();    /* lock the data on high byte read */
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery full charge capacity handler ECRAM 0xE0~E1
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryFullChargeCapacityHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;
	static uint16_t ui16Rsvd;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_FULL_CHARGE_CAPACITY)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_FULL_CHARGE_CAPACITY + 1)) {
		ui16Data = board_battery_fullChargeCapacity();    /* lock the data on high byte read */
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}

	/*
	 * On write, to set the reserved battery capacity
	 */
	else if((!isRead) && (ui8Idx == ACPI_BATTERY_FULL_CHARGE_CAPACITY)) {
		ui16Rsvd = (0x00FF & (uint16_t)*pui8Data);
	}

	else if((!isRead) && (ui8Idx == ACPI_BATTERY_FULL_CHARGE_CAPACITY + 1)) {
		ui16Rsvd |= (((uint16_t)*pui8Data) << 8);
		dev_smtbty_setRsvdBtyCapacity(ui16Rsvd);
	}
}

/**
 * @brief ACPI battery design capacity handler ECRAM 0xE1~E2
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryDesignCapacityHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t ui16Data;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_DESIGN_CAPACITY)) {
		*pui8Data = (uint8_t)(ui16Data & 0xff);
	}

	/*
	 * Save current battery data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_DESIGN_CAPACITY + 1)) {
		if (!g_LoadfakeBatteryData) {
			if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_DesignCapacity, &ui16Data))
				ui16Data = 0xFFFF;
		} else {
			ui16Data = FAKE_BATTERY_CAPACITY;		// Load fake battery data
		}
		*pui8Data = (uint8_t)((ui16Data >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery measurement accuracy handler ECRAM 0xD0~D1
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryMeasurementAccuracyHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	static uint16_t _s_u16Value;

	/*
	 * Return LSB of previously saved battery data.
	 */
	if(isRead && (ui8Idx == ACPI_BATTERY_MEASUREACCURACY)) {
		*pui8Data = (uint8_t)(_s_u16Value & 0xff);
	}

	/*
	 * Save current measurement accuracy data, return MSB
	 */
	else if(isRead && (ui8Idx == ACPI_BATTERY_MEASUREACCURACY + 1)) {
//		_s_u16Value = app_battery_lowThresholdGet(app_battery_selectedGet());
		_s_u16Value = 96000 >> 8; // Fix to 96% for now
		*pui8Data = (uint8_t)((_s_u16Value >> 8) & 0xff);
	}
}

/**
 * @brief ACPI battery count handler ECRAM 0xEB
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryCountHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	/*
	 * Return the current alert status.
	 */
	if(isRead)
	{
		*pui8Data = (uint8_t)app_battery_countGet();
	}
}

/**
 * @brief ACPI battery select handler ECRAM 0xEC
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatterySelectHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	/*
	 * Return the currently selected battery.
	 */
	if(isRead) {
		*pui8Data = app_battery_selectedGet();
	}

	/*
	 * Select a new battery.
	 */
	else {
		app_battery_selectedSet(*pui8Data);
	}
}

/**
 * @brief ACPI battery alert handler ECRAM 0xEF
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryAlertHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	/*
	 * Return the current alert status.
	 */
	if(isRead)
	{
		*pui8Data = (uint8_t)(board_battery_alartStatusGetAndClear() & 0xff);
	}
}

/**
 * @brief ACPI asl Gp Flag handler ECRAM 0xF0
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPI_aslGpFlag (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if(isRead) {
		uint8_t supportS0i3KbcWake;
		uint8_t m_espi_ResetInS0i3;
		GET_NV_OPTIONS(f_s0i3KbcWake, supportS0i3KbcWake);
		GET_NV_OPTIONS(espi_ResetInS0i3 , m_espi_ResetInS0i3);
		/**
		 ASL GP Flags used to control KBC restore sequence doing by ASL upon S0i3 exit
		 It covers the KBC wake case and KBC restore case (other wake source than KBC)
		
		 As thus, a meaningful flag should be returned only if
			a) KBC Wake of S0i3 is enabled
			b) eSPI bus is in reset status in S0i3 */

		if (supportS0i3KbcWake&& m_espi_ResetInS0i3) {
			if ( MS_uPEP_HOOK_DISPLAY_OFF == g_uPepHook ||    /* Display off */
				   MS_uPEP_HOOK_DRIPs_ENTER == g_uPepHook ||  /* DRIPs_ENTER (20H2) */
				   MS_uPEP_HOOK_MS_ENTER == g_uPepHook ) {    /* MS_ENTER (20H2) */
				g_aslGpFlags = 0xFF;
			}
			if (MS_uPEP_HOOK_Q_EVT == g_uPepHook) {           /* _Q70 */
				g_aslGpFlags = 0x22;                          /* ENKB + WKB4 */
			}

			*pui8Data = g_aslGpFlags;
			g_aslGpFlags = 0;

		} else {
			*pui8Data = 0xFF;
		}
	}
}

/**
 * @brief ACPI uPep Flag handler ECRAM 0xF1
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPI_uPepHook (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	extern uint8_t g_ui8isKbcWakeEvent;
	uint8_t optionVal;

	if(isRead) {
		*pui8Data = g_uPepHook;
	} else {
		g_uPepHook = *pui8Data;
		LOG_DBG("[S0i3]     uPEP hook Fun: %d; KBC Wake: %d", g_uPepHook, g_ui8isKbcWakeEvent);
		if (MS_uPEP_HOOK_DISPLAY_OFF == g_uPepHook) {
			if (postcode_led_hub_get_sts()) {
				/*
				 * if postcode is currently enabled
				 * and _s_alignPostCodeWithScreenBacklight is true
				 */
				if (_s_alignPostCodeWithScreenBacklight) {
					postcode_led_hub_32bit_turnOff();
					postcode_led_hub_set_sts(false);
				}
			}
		} else if (MS_uPEP_HOOK_DISPLAY_ON == g_uPepHook) {     /* Display on */
#ifdef CONFIG_SLEEP
			board_slp_disableKSxWakeup();
#endif
			if (!postcode_led_hub_get_sts()) {
				GET_NV_OPTIONS(f_TurnOnPostCode, optionVal);
				/*
				 * if postcode is not force off for PPO testing (f_TurnOnPostCode)
				 * and _s_alignPostCodeWithScreenBacklight is true
				 */
				if (optionVal && _s_alignPostCodeWithScreenBacklight) {
					postcode_led_hub_set_sts(true);
					postcode_led_hub_32bit_turnOn(16);
				}
			}
		} else if (MS_uPEP_HOOK_OS_ENTER == g_uPepHook) {
			app_smtbty_unfrozen();
		}
	}
}

/**
 * @brief ACPI uPep Flag handler ECRAM 0xF1
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIChargerStatusHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Status = 0;

	if (isRead) {
		uint8_t AcDcSwitchEnableFlag;
		GET_NV_OPTIONS(chg_AcDcSwitch, AcDcSwitchEnableFlag);

		if (AcDcSwitchEnableFlag) {
			/* AC/DC switch is on and in DC mode */
			ui8Status = g_ui8Virtual_ACDC_STATUS;
		} else {
			if ( ( app_battery_flagsCalculate(app_battery_selectedGet()).u32flag & (APP_SMTBTY_CONNECTED | APP_SMTBTY_DEAD) ) == APP_SMTBTY_CONNECTED ) {
				ui8Status |=  ACPI_BATTERY_CONNECTED;
			} else {
				ui8Status &= ~ACPI_BATTERY_CONNECTED;  
			}

			if (board_pwrSrc_hasAcPowerSource()) {
				ui8Status |=  ACPI_AC_CONNECTED;
			} else {
				ui8Status &= ~ACPI_AC_CONNECTED;  
			}
		}
		*pui8Data = ui8Status;
	}
}

/**
 * @brief ACPI status handler ECRAM 0xED
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPIBatteryStatusHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Status = 0;

	if(isRead) {

		uint32_t ui32BatSt;
		uint16_t u16BatRemainCapacity = 0, u16BatFullChargeCapacity = 0;
		int16_t i16BatteryCurrent = 0;
		ui32BatSt = (uint32_t)app_battery_flagsCalculate(app_battery_selectedGet()).u32flag;
		dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_RemainingCapacity, &u16BatRemainCapacity);
		dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_FullChargeCapacity, &u16BatFullChargeCapacity);
		dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_Current, &i16BatteryCurrent);

		if( (board_pwrSrc_hasAcPowerSource()) &&
			(u16BatRemainCapacity < u16BatFullChargeCapacity) && 
			(i16BatteryCurrent > 0) &&
			(ui32BatSt & APP_SMTBTY_CHARGING) ) {
			ui8Status |= AMD_BATTERY_CHARGING;
		} else {
			ui8Status &= ~AMD_BATTERY_CHARGING;
		}

		if ( ui32BatSt & APP_SMTBTY_TRIPPED ) {
			ui8Status |= AMD_BATTERY_TRIPPED;
		} else {
			ui8Status &= ~AMD_BATTERY_TRIPPED;
		}

		*pui8Data = ui8Status;
	} else {
		uint8_t u8tmp = *pui8Data;

		if (u8tmp & AMD_BATTERY_TRIPPED) {
			app_battery_clearTrippedFlag(app_battery_selectedGet());
		}
	}
}

/**
 * PMIC/VR adjustment
 */

#define ACPI_PMIC_TUNNEL_SUCCESS        (0xAC)
#define ACPI_PMIC_TUNNEL_ERROR          (0xE2)
#define ACPI_PMIC_TUNNEL_ONGOING        (0xCC)

static uint8_t _s_pmic_addr = 0;        // ECRAMx92
static uint8_t _s_pmic_idx = 0;         // ECRAMx90	
static uint8_t _s_pmic_val = 0;         // ECRAMx91
static uint8_t _s_pmic_status = 0xe2;   // ECRAMx92

/**
 * @brief ACPI PMIC handler ECRAM 0x90
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPI_PMIC_TunnelHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (isRead) {
		switch (ui8Idx) {
			case ACPI_PMIC_TUNNEL_BASE:       *pui8Data = _s_pmic_idx; break;
			case ACPI_PMIC_TUNNEL_BASE + 1:   *pui8Data = _s_pmic_val; break;
			case ACPI_PMIC_TUNNEL_BASE + 2:   *pui8Data = _s_pmic_status; break;
			default:
				return;
		}
	} else {
		_s_pmic_status = ACPI_PMIC_TUNNEL_ONGOING;
		switch (ui8Idx) {
			case ACPI_PMIC_TUNNEL_BASE:        _s_pmic_idx = *pui8Data;	break;
			case ACPI_PMIC_TUNNEL_BASE + 1:    _s_pmic_val = *pui8Data;	break;
			case ACPI_PMIC_TUNNEL_BASE + 2:    _s_pmic_addr = *pui8Data; board_init_pmicTunnelTrigger(); break;
			default:
				return;
		}
	}
}

/**
 * @brief ACPI PMIC I2C tunnel process
 */
void ACPI_PMIC_TunnelProc (void)
{
	int ret = 0;
	if (_s_pmic_addr & 0x01) {  /* I2C read */
		ret = i2c_hub_write_read(I2C_DAC_PWR_PORT, (_s_pmic_addr >> 1), &_s_pmic_idx, 1, &_s_pmic_val, 1);

		if (ret == 0) {
			_s_pmic_status = ACPI_PMIC_TUNNEL_SUCCESS;
		} else {
			_s_pmic_status = ACPI_PMIC_TUNNEL_ERROR;
		}
		LOG_DBG("Read  PMIC/VR on I2C [%d] Addr: %02X, Idx: %02X, Val: %02X; ret = %d",
			I2C_DAC_PWR_PORT, _s_pmic_addr, _s_pmic_idx, _s_pmic_val, ret);
	} else {                    /* I2C write */
		ret = i2c_hub_burst_write_multi_cmd(I2C_DAC_PWR_PORT, (_s_pmic_addr >> 1), &_s_pmic_idx, 1, &_s_pmic_val, 1);
		if (ret == 0) {
			_s_pmic_status = ACPI_PMIC_TUNNEL_SUCCESS;
		} else {
			_s_pmic_status = ACPI_PMIC_TUNNEL_ERROR;
		}
		LOG_DBG("Write PMIC/VR on I2C [%d] Addr: %02X, Idx: %02X, Val: %02X; ret = %d",
			I2C_DAC_PWR_PORT, _s_pmic_addr, _s_pmic_idx, _s_pmic_val, ret);
	}
}

/**
 * @brief ACPI USB status handler ECRAM 0xFE
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void ACPI_UsbStatus (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	uint8_t ui8Status = 0;

	if (isRead) {
		if (g_forceRtPower)
			*pui8Data |= 0x80;

		if (g_usb4Disable)
			*pui8Data |= 0x10;
		
		if (g_tbt3Disable)
			*pui8Data |= 0x20;
		
		if (g_portDisable)
			*pui8Data |= 0x40;
	} else {
		ui8Status = *pui8Data;

		/* bit-4/5 assert, it means disable USB4 TBT3 both */
		if ((ui8Status & 0x30) == 0x30) {
			if (!((g_usb4Disable == true) && (g_tbt3Disable == true))) {
				LOG_DBG("Disable USB4 and TBT3");
				g_usb4Disable = true;
				g_tbt3Disable = true;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_usb4Tbt3Disable(TYPEC_PORT_0_IDX);
					app_4cc_usb4Tbt3Disable(TYPEC_PORT_1_IDX);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_usb4Tbt3Disable(TYPEC_PORT_0_IDX, 0);
					amd_crb_drivers_hpi_usb4Tbt3Disable(TYPEC_PORT_1_IDX, 0);
				}
			}
		/* bit-4/5 de-assert, it means enable USB4 TBT3 both */
		} else if ((ui8Status & 0x30) == 0x00) {
			if (!((g_usb4Disable == false) && (g_tbt3Disable == false))) {
				LOG_DBG("Enable USB4 and TBT3");
				g_usb4Disable = false;
				g_tbt3Disable = false;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_usb4Tbt3Enable(TYPEC_PORT_0_IDX);
					app_4cc_usb4Tbt3Enable(TYPEC_PORT_1_IDX);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_usb4Tbt3Enable(TYPEC_PORT_0_IDX, 0);
					amd_crb_drivers_hpi_usb4Tbt3Enable(TYPEC_PORT_1_IDX, 0);
				}
			}
		/* bit-4 assert, it means disable USB4 only */
		} else if ((ui8Status & 0x30) == 0x10) {
			if (!((g_usb4Disable == true) && (g_tbt3Disable == false))) {
				LOG_DBG("Disable USB4 and Enable TBT3");
				g_usb4Disable = true;
				g_tbt3Disable = false;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_usb4DisableTbt3Enable(TYPEC_PORT_0_IDX);
					app_4cc_usb4DisableTbt3Enable(TYPEC_PORT_1_IDX);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_usb4DisableTbt3Enable(TYPEC_PORT_0_IDX, 0);
					amd_crb_drivers_hpi_usb4DisableTbt3Enable(TYPEC_PORT_1_IDX, 0);
				}
			}
		/* bit-5 assert, it means disable TBT3 only */
		} else if ((ui8Status & 0x30) == 0x20) {
			if (!((g_usb4Disable == false) && (g_tbt3Disable == true))) {
				LOG_DBG("Enable USB4 and disable TBT3 ");
				g_usb4Disable = false;
				g_tbt3Disable = true;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_usb4EnableTbt3Disable(TYPEC_PORT_0_IDX);
					app_4cc_usb4EnableTbt3Disable(TYPEC_PORT_1_IDX);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_usb4EnableTbt3Disable(TYPEC_PORT_0_IDX, 0);
					amd_crb_drivers_hpi_usb4EnableTbt3Disable(TYPEC_PORT_1_IDX, 0);
				}
			}		
		}
		
		if (ui8Status & 0x40)
		{
			/* Disable port */
			if (g_portDisable == false) {
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_0_IDX, PRT_NULL);
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_1_IDX, PRT_NULL);
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_2_IDX, PRT_NULL);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_portDisable(TYPEC_PORT_0_IDX, 0);
					amd_crb_drivers_hpi_portDisable(TYPEC_PORT_1_IDX, 0);
					amd_crb_drivers_hpi_portDisable(TYPEC_PORT_0_IDX, 1);
				}
				g_portDisable = true;
			}
		} else {
			/* Enable port */
			if (g_portDisable == true) {
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_0_IDX, PRT_DUAL);
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_1_IDX, PRT_DUAL);
					amd_crb_drivers_tps_portConfigStateMachine(TYPEC_PORT_2_IDX, PRT_DUAL);
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					amd_crb_drivers_hpi_resetChip(0);
					amd_crb_drivers_hpi_resetChip(1);
				}		
				g_portDisable = false;
			}			
		}
		/* process the RT force power on/off for FW upgrade */
		if (ui8Status & 0x80) {
			if (g_forceRtPower == false) {
				g_forceRtPower = true;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_forceRtPower(TYPEC_PORT_0_IDX, true);  /* Enable TR0 */
					app_4cc_forceRtPower(TYPEC_PORT_1_IDX, true);  /* Enable TR1 */
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					app_ccgx_forceUsb4Tbt3(0, true);  /* Enable TR0/1 */
				}
			}
		} else {
			if (g_forceRtPower == true) {
				g_forceRtPower = false;
				if (app_usbc_readDevID() == PD_DEVICE_ID_TIx) {
					app_4cc_forceRtPower(TYPEC_PORT_0_IDX, false);  /* disable TR0 */
					app_4cc_forceRtPower(TYPEC_PORT_1_IDX, false);  /* disable TR1 */
				} else if (app_usbc_readDevID() == PD_DEVICE_ID_CCGx) {
					app_ccgx_forceUsb4Tbt3(0, false);  /* Disable TR0/1 */
				}
			}
		}
	}
}

/**
 * Table of ACPI handlers to be supported in this application.
 */
const MD_ACPIPLANES_HANDLER_TABLE g_sAPCIHandlerTable[] =
{

	{ 0x5F,                                     AcpiFakeNotifyQueueHandler},
#if 0 /*TODO*/	 
	/* 0x60 - 0x8F UCSI */
	{ ACPI_UCSI_BASE,                           f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  1,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  2,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  3,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  4,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  5,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  6,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  7,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  8,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE +  9,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 10,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 11,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 12,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 13,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 14,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 15,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 16,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 17,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 18,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 19,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 20,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 21,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 22,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 23,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 24,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 25,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 26,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 27,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 28,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 29,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 30,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 31,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 32,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 33,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 34,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 35,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 36,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 37,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 38,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 39,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 40,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 41,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 42,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 43,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 44,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 45,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 46,                      f_ucsi_tunnel_AcpiSpaceHandler },
	{ ACPI_UCSI_BASE + 47,                      f_ucsi_tunnel_AcpiSpaceHandler },
#endif /*TODO*/
	{ ACPI_PMIC_TUNNEL_BASE,                    ACPI_PMIC_TunnelHandler },
	{ ACPI_PMIC_TUNNEL_BASE + 1,                ACPI_PMIC_TunnelHandler },
	{ ACPI_PMIC_TUNNEL_BASE + 2,                ACPI_PMIC_TunnelHandler },

	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE,          acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 1,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 2,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 3,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 4,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 5,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 6,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 7,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 8,      acpi_brdIdExpField_Handler },
	{ ACPI_BOARD_ID_EXPORT_FIELD_BASE + 9,      acpi_brdIdExpField_Handler },

	/* 0x9D */
	{ ACPI_GPIO_BASE,                           Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 1,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 2,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 3,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 4,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 5,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 6,                       Board_Gpio_AcpiHandler },
	{ ACPI_GPIO_BASE + 7,                       Board_Gpio_AcpiHandler },
	/* 0xA5 */
	{ ACPI_GPIO_BASE + 8,                       Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 9,                       Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 10,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 11,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 12,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 13,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 14,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 15,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 16,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 17,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 18,                      Board_Gpio_AcpiHandler }, // RW
	{ ACPI_GPIO_BASE + 19,                      Board_Gpio_AcpiHandler }, // RW

	// 0xB2 : DC Prochot setting
	{ ACPI_SWITCH_BASE - 4,                     AcpiSwitchHandler_ProchotSetting00 },
	{ ACPI_SWITCH_BASE - 3,                     AcpiSwitchHandler_ProchotSetting01 },
	{ ACPI_SWITCH_BASE - 2,                     AcpiSwitchHandler_ProchotSetting02 },
	{ ACPI_SWITCH_BASE - 1,                     AcpiSwitchHandler_ProchotSetting03 },

	/* 0xB6 : switches group 1 */
	{ ACPI_SWITCH_BASE,                         AcpiSwitchHandler_SW01 },
	/* 0xB7 : switches group 2 */
	{ ACPI_SWITCH_BASE + 1,                     AcpiSwitchHandler_SW02 },

	/* EC firmware version string (5 + 4 + 6) */
	{ ACPI_EC_FW_VERSION,                       AcpiEcVersionHandler },
	{ ACPI_EC_FW_VERSION + 1,                   AcpiEcVersionHandler },
	{ ACPI_EC_FW_VERSION + 2,                   AcpiEcVersionHandler },
	{ ACPI_EC_FW_VERSION + 3,                   AcpiEcVersionHandler },
	{ ACPI_EC_FW_VERSION + 4,                   AcpiEcVersionHandler },

	{ ACPI_EC_FW_BUILD_DATE,                    AcpiEcBuildDateHandler },
	{ ACPI_EC_FW_BUILD_DATE + 1,                AcpiEcBuildDateHandler },
	{ ACPI_EC_FW_BUILD_DATE + 2,                AcpiEcBuildDateHandler },
	{ ACPI_EC_FW_BUILD_DATE + 3,                AcpiEcBuildDateHandler },

	{ ACPI_EC_FW_BUILD_TIME,                    AcpiEcBuildTimeHandler },
	{ ACPI_EC_FW_BUILD_TIME + 1,                AcpiEcBuildTimeHandler },
	{ ACPI_EC_FW_BUILD_TIME + 2,                AcpiEcBuildTimeHandler },
	{ ACPI_EC_FW_BUILD_TIME + 3,                AcpiEcBuildTimeHandler },
	{ ACPI_EC_FW_BUILD_TIME + 4,                AcpiEcBuildTimeHandler },
	{ ACPI_EC_FW_BUILD_TIME + 5,                AcpiEcBuildTimeHandler },

	/* ACPI_ACDC_SWITCH_BASE */
	{ ACPI_DC_TIME,                             ACPIDCTimeHandler },
	/* ACPI_ACDC_SWITCH_BASE + 1 */
	{ ACPI_AC_TIME,                             ACPIACTimeHandler },

	/* DPTC margin */
	//Offset(0xC9),
	//{F_DPTC_ACPI_SPACE_BASE,                    f_dptc_acpiHandler},
	//{F_DPTC_ACPI_SPACE_BASE + 1,                f_dptc_acpiHandler},

	/* 0xCB */
	{ ACPI_SYS_EVENT_FLAGS,                     ACPIEcEventFlagsHandler1 },

	/* 0xCC */
	{ ACPI_SYS_EVENT_FLAGS + 1,                 ACPIEcEventFlagsHandler2 },

	/* 0xCD */
	{ ACPI_SYS_EVENT_FLAGS + 2,                 AcpiSwitchHandler_SW03 },

	/* 0xCE */
	{ ACPI_SYS_EVENT_FLAGS + 3,                 AcpiSwitchHandler_SW04 },

	/* 0xCF */
	{ ACPI_MISC_STATUS_CONTROL,                 ACPIMiscStatusControlHandler },

#ifdef CONFIG_BATTERY_MANAGEMENT
	/* ACPI_BATTERY_BASE */
	{ ACPI_BATTERY_MEASUREACCURACY,             ACPIBatteryMeasurementAccuracyHandler },
	{ ACPI_BATTERY_MEASUREACCURACY + 1,         ACPIBatteryMeasurementAccuracyHandler },
	/* ACPI_BATTERY_BASE + 0x02/0x03 */
	{ ACPI_BATTERY_LOW,                         ACPIBatteryLowHandler },
	{ ACPI_BATTERY_LOW + 1,                     ACPIBatteryLowHandler },
	/* ACPI_BATTERY_BASE + 0x04/0x05 */
	{ ACPI_BATTERY_CRITICAL,                    ACPIBatteryCriticalHandler },
	{ ACPI_BATTERY_CRITICAL + 1,                ACPIBatteryCriticalHandler },
	/* ACPI_BATTERY_BASE + 0x06/0x07 */
	{ ACPI_BATTERY_TRIP_POINT,                  ACPIBatteryTripPointHandler },
	{ ACPI_BATTERY_TRIP_POINT + 1,              ACPIBatteryTripPointHandler },
	/* ACPI_BATTERY_BASE + 0x08/0x09 */
	{ ACPI_BATTERY_TEMPERATURE,                 ACPIBatteryTemperatureHandler },
	{ ACPI_BATTERY_TEMPERATURE + 1,             ACPIBatteryTemperatureHandler },
	/* ACPI_BATTERY_BASE + 0x0A/0x0B */
	{ ACPI_BATTERY_MAX_ERROR,                   ACPIBatteryMaxErrorHandler },
	{ ACPI_BATTERY_MAX_ERROR + 1,               ACPIBatteryMaxErrorHandler },
	/* ACPI_BATTERY_BASE + 0x0C/0x0D */
	{ ACPI_BATTERY_CYCLE_COUNT,                 ACPIBatteryCycleCountHandler },
	{ ACPI_BATTERY_CYCLE_COUNT + 1,             ACPIBatteryCycleCountHandler },
	/* ACPI_BATTERY_CURRENT + 0x0E/0x0F */
	{ ACPI_BATTERY_CURRENT,                     ACPIBatteryCurrentHandler },
	{ ACPI_BATTERY_CURRENT + 1,                 ACPIBatteryCurrentHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x10/0x11 */
	{ ACPI_BATTERY_VOLTAGE,                     ACPIBatteryVoltageHandler },
	{ ACPI_BATTERY_VOLTAGE + 1,                 ACPIBatteryVoltageHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x12/0x13 */
	{ ACPI_BATTERY_DESIGN_VOLTAGE,              ACPIBatteryDesignVoltageHandler },
	{ ACPI_BATTERY_DESIGN_VOLTAGE + 1,          ACPIBatteryDesignVoltageHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x14/0x15 */
	{ ACPI_BATTERY_REMAINING_CAPACITY,          ACPIBatteryRemainingCapacityHandler },
	{ ACPI_BATTERY_REMAINING_CAPACITY + 1,      ACPIBatteryRemainingCapacityHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x16/0x17 */
	{ ACPI_BATTERY_FULL_CHARGE_CAPACITY,        ACPIBatteryFullChargeCapacityHandler },
	{ ACPI_BATTERY_FULL_CHARGE_CAPACITY + 1,    ACPIBatteryFullChargeCapacityHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x18/0x19 */
	{ ACPI_BATTERY_DESIGN_CAPACITY,             ACPIBatteryDesignCapacityHandler },
	{ ACPI_BATTERY_DESIGN_CAPACITY + 1,         ACPIBatteryDesignCapacityHandler },
	/* ACPI_BATTERY_CHARGE_THROTTLE + 0x1A */
	{ ACPI_BATTERY_CHARGE_THROTTLE,             ACPIBatteryChargeThrottle },
	/* ACPI_BATTERY_VOLTAGE + 0x1B/0x1C */
	{ ACPI_BATTERY_COUNT,                       ACPIBatteryCountHandler },
	{ ACPI_BATTERY_SELECT,                      ACPIBatterySelectHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x1D */
	{ ACPI_BATTERY_STATUS,                      ACPIBatteryStatusHandler },
	/* ACPI_BATTERY_VOLTAGE + 0x1E */
	{ ACPI_CHARGER_STATUS,                      ACPIChargerStatusHandler },

	/* ACPI_BATTERY_VOLTAGE + 0x1F */
	{ ACPI_BATTERY_ALERT,                       ACPIBatteryAlertHandler },
#endif

	/* Bios hook */
	{ ACPI_BIOS_HOOK_SPACE,                     ACPI_aslGpFlag },
	{ ACPI_BIOS_HOOK_SPACE + 1,                 ACPI_uPepHook },

	{ ACPI_THERMAL,                             ACPIThermalHandler },
	{ ACPI_THERMAL + 1,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 2,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 3,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 4,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 5,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 6,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 7,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 8,                         ACPIThermalHandler },
	{ ACPI_THERMAL + 9,                         ACPIThermalHandler },

	{ ACPI_USB_HOST_STATUS,                     ACPI_UsbStatus },
};

/**
 * ACPI functions
 */
bool ACPI_isModernStandbyWakeupEvent(uint8_t ui8QEvt)
{
	switch (ui8QEvt) {
		case ACPI_SCI_KB_WAKEUP:
		case ACPI_SCI_LBDOCK_ON:
		case ACPI_SCI_LBDOCK_OFF:
		case ACPI_SCI_LID_OPEN:
		case ACPI_SCI_LID_CLOSE:
		case ACPI_SCI_TOUCH_PAD_STATUS_CHANGED:
		case ACPI_SCI_AC:
		case ACPI_SCI_BATTERY:
		case ACPI_SCI_BATTERY_TRIP_POINT:
		case ACPI_SCI_BATTERY_NOTIFY:
			return true;
		default:
			return false;
	}
}

/**
 * @brief send qevent code to buffer
 *
 * @param     ui8QEvt:     qevent code
 */
void ACPI_NotifyHost(uint8_t ui8QEvt)
{
	if ( (!ACPI_isHostNotifyDisable()) || 
		(g_ui8MondernStandbySupport && SYSTEM_S3_STATE == app_pseq_systemState()  && ACPI_isModernStandbyWakeupEvent(ui8QEvt))) {

		enqueue_sci(ui8QEvt);

	} else {
		LOG_DBG("QEvt is disabled, skip to send 0x%02X.", ui8QEvt);
	}
}

/**
 * @brief clear qevent buffer
 */
void ACPI_ClearQueuedEvts (void)
{
	sci_queue_flush();
}

/**
 * @brief enable qevent report
 */
void ACPI_EnableHostNotify(void)
{
#ifdef CONFIG_BATTERY_MANAGEMENT
	if (!g_acpi_state_flags.acpi_mode) {
		dev_isl9241_setProchot();
	}
#endif
	
	g_acpi_state_flags.acpi_mode = 1;
	LOG_DBG("Enable ACPI host notify.");
	
	if (_s_fakeEventId) {
		enqueue_sci(_s_fakeEventId);
		_s_fakeEventId = 0;
	}
}

/**
 * @brief disable qevent report
 */
void ACPI_DisableHostNotify(void)
{
	g_acpi_state_flags.acpi_mode = 0;
	LOG_DBG("Disable ACPI host notify.");
}

/**
 * @brief return if qevent report is disabled
 *
 * @retval 0 if disable.
 */
uint8_t ACPI_isHostNotifyDisable(void)
{
	return (g_acpi_state_flags.acpi_mode ? 0 : 1);
}

/**
 * @brief ACPI handler init
 */
void ACPI_planeInit(void)
{
	LOG_INF("%s: Entry", __FUNCTION__);

	md_acpiplanes_register_tab(g_sAPCIHandlerTable, sizeof(g_sAPCIHandlerTable) / sizeof(MD_ACPIPLANES_HANDLER_TABLE), MD_ACPI_HYPERPLANE_FIXED_PLANE_ID);
	md_acpiplanes_register_fun(acpi_brdId_Handler, 0);

	md_acpiplanes_register_fun(dbgRw_acpiHandler, 0xDB);

	/* Register ACPI planes for eSPI validation */
#if CONFIG_ECDBGI_ESPI_SLAVE_CAPABILITIES
	md_acpiplanes_register_fun(app_espi_cfg_acpiHandler, 0xE0);
#endif

#if CONFIG_ECDBGI_ESPI_PC_BUS_MASTER_TEST
	md_acpiplanes_register_fun(app_espi_pc_acpiHandler,  0xE1);
#endif

#if CONFIG_ECDBGI_ESPI_VW_INFORMATION
	md_acpiplanes_register_fun(app_espi_vw_acpiHandler,  0xE2);
	md_acpiplanes_register_fun(app_espi_vw_aggr_acpiHandler, 0xA2);
#endif

#if CONFIG_ECDBGI_ESPI_OOB_TEST
	md_acpiplanes_register_fun(app_espi_oob_acpiHandler, 0xE3);
#endif

#if CONFIG_ECDBGI_ESPI_FA_TEST
	md_acpiplanes_register_fun(app_espi_fa_acpiHandler, 0xE5);
#endif

#if CONFIG_SELECTABLE_DAC_VALUE
    md_acpiplanes_register_fun(board_dac_Tunnel_acpiHandler, 0xF3);
#endif

	/* acpi planes for battery strings */
#ifdef CONFIG_BATTERY_MANAGEMENT
	md_acpiplanes_register_fun(board_smtbty_info_acpiHandler, 0x89);
#endif

	/* Setup event for Smart Mux 1.0 */
	k_poll_signal_init(&smartMux_work_signal);
	k_poll_event_init(&smartMux_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &smartMux_work_signal);
	k_work_poll_init(&smartMux_work, smartMux_1P0_eventProc);
	k_work_poll_submit(
		&smartMux_work,
		&smartMux_work_event, 1,
		K_FOREVER);

	/* Init the PWM */
	devPWM = device_get_binding(PWM);
	if (!devPWM) {
			LOG_ERR("Failed to bind %s", PWM);
	};
}

