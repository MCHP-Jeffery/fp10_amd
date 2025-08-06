/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <stdint.h>
#include <string.h>
#include "board_smtbty.h"
#include "board_init.h"
#include "dev_isl9241.h"
#include <logging/log.h>
#include "dev_sbtsi.h"
#include "app_pseq.h"
#include "board_id.h"
#include "f_nv_options.h"
#include "board_pwrSrc.h"
#include "board_config.h"
#include "app_AcDcSwitch.h"
#include "app_acpi.h"
#include "app_thermal.h"
#include "periphmgmt.h"

LOG_MODULE_REGISTER(app_smtbty,CONFIG_BATTERY_MGMT_LOG_LEVEL);

#define BOARD_SMTBTY_LOCATION_STRING          "Near to AC jack"
#define BOARD_BATTERY_LOW_THRESHOLD         (0x80)

/* ************************** *
 *     static valuable        *
 * ************************** */
static uint8_t _s_ChegrInNvdc = true;     /* As charger will at NVDC mode after POR so set the flag as true can match the setting.
                                           * This initial setting also avoid the unnecessary NVDC to NVDC switch, which can
                                           * casue 19V glitch (~50ms) on PCIe slot.
                                           *    1 - NVDC
                                           *    0 - Bypass
                                           */
/*
 * the bit map to hold which battery(ies) caused the latest event changed notification
 */
static volatile uint32_t _s_u32BtyAlartStatus0 = 0;

/*
 * FP7/FP7r2 specific register defination
 */
static DEV_CHARGER_REG_ITEM _s_FP7_isl9241_regs[] = {

	/* Register,                          value,   Reload, Counter,   AccessCtrl         */
	{DEV_ISL9241_REG_MinSystemVoltage   ,  { 2, {0} },  2000  ,       0,  {c8bit(1100, 0010)} },  // RW  8 | [13:6]8-bit (0x0000h = disables all battery  | 0x0000 (Max. 16.32V)
                                                                                                   //       | charging)  
	{DEV_ISL9241_REG_ACProchotL         ,  { 2, {0} },  2000  ,       0,  {c8bit(1101, 0010)} },  // RW  6 | [12:7] adapter current PROCHOT# threshold    | 0x0C00 (Max. 6.4A)
	{DEV_ISL9241_REG_DCProchotL         ,  { 2, {0} },  2000  ,       0,  {c8bit(1101, 0010)} },  // RW  6 | [13:8] Battery discharging current PROCHOT# threshold | 0x1000 (Max. 12.8A)

	{DEV_ISL9241_REG_Control0           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Control1           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Control2           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Control3           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Control4           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Control7           ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },

	{DEV_ISL9241_REG_Information1       ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_Information2       ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },

	{DEV_ISL9241_REG_IADP_ADC_Results   ,  { 2, {0} },  0300  ,       0,  {c8bit(1101, 0010)} },  // Different than default, ratio := 1
	{DEV_ISL9241_REG_VSYS_ADC_Results   ,  { 2, {0} },  0310  ,       0,  {c8bit(1100, 0010)} },  // 1.5 * raw (96mV stepping)
	{DEV_ISL9241_REG_VIN_ADC_Results    ,  { 2, {0} },  0320  ,       0,  {c8bit(1100, 0010)} },  // 1.5 * raw (96mV stepping)
	{DEV_ISL9241_REG_VBAT_ADC_Results   ,  { 2, {0} },  0330  ,       0,  {c8bit(1100, 0010)} },  //           (64mV stepping)

	{DEV_ISL9241_REG_ACOKReference      ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },
	{DEV_ISL9241_REG_VIN_Voltage        ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },

	{DEV_ISL9241_REG_ChargeCurrentLimit        ,  { 2, {0} },  2000  ,       0,  {c8bit(1101, 0000)} },  // Different than default, ratio := 1
	{DEV_ISL9241_REG_AdapterCurrentLimit1, { 2, {0} },  2000  ,       0,  {c8bit(1101, 0000)} },  // Different than default, ratio := 1
	{DEV_ISL9241_REG_AdapterCurrentLimit2, { 2, {0} },  2000  ,       0,  {c8bit(1101, 0000)} },  // Different than default, ratio := 1
	/*------------------------------------------*/
	{DEV_CHARGER_REG_INVALID            ,  { 2, {0} },  1000  ,       0,  {c8bit(1100, 0000)} },  // Ending

};

#pragma pack(push, 1)
static struct {
	uint8_t  reg;
	uint16_t val;
} _chgDbg_regDump[] = {
	{DEV_ISL9241_REG_MinSystemVoltage,     0xCCCC},
	{DEV_ISL9241_REG_ACProchotL,           0xCCCC},
	{DEV_ISL9241_REG_DCProchotL,           0xCCCC},
	{DEV_ISL9241_REG_Control0,             0xCCCC},
	{DEV_ISL9241_REG_Control1,             0xCCCC},
	{DEV_ISL9241_REG_Control2,             0xCCCC},
	{DEV_ISL9241_REG_Control3,             0xCCCC},
	{DEV_ISL9241_REG_Control4,             0xCCCC},
	{DEV_ISL9241_REG_Control7,             0xCCCC},
	{DEV_ISL9241_REG_Information1,         0xCCCC},
	{DEV_ISL9241_REG_Information2,         0xCCCC},
	{DEV_ISL9241_REG_ACOKReference,        0xCCCC},
	{DEV_ISL9241_REG_ChargeCurrentLimit,   0xCCCC},
	{DEV_ISL9241_REG_AdapterCurrentLimit1, 0xCCCC},
	{DEV_ISL9241_REG_AdapterCurrentLimit2, 0xCCCC},
	{0xFF, 0xFFFF},

};
#pragma pack(pop)

static struct k_work_poll _s_chgDbg_work;
static struct k_poll_event _s_chgDbg_work_event;
static struct k_poll_signal _s_chgDbg_work_signal;

static bool _s_chgPwrSavingFlag = false;
static uint16_t _s_ctrl1, _s_ctrl3, _s_ctrl4, _s_ACOK_Ref;

/** ************************* *
 *     global valuable        *
 * ************************** */
uint8_t g_batPresentFlag = 0;
uint8_t g_batLedBlinkBreathing = 0;
uint16_t g_batLedBlinkBreathing_cnt = 0;

/**
 * @brief charger debug to refresh the setting
 */
static void _chgDbg_refreshSetting (struct k_work *w) 
{
	uint32_t idx = 0;
	while (_chgDbg_regDump[idx].reg != 0xFF) {
		dev_isl9241_reg_refresh((uint8_t *)&_chgDbg_regDump[idx].reg, (uint8_t *)&_chgDbg_regDump[idx].val);
		idx ++;
	}
	_s_chgDbg_work_event.state = K_POLL_STATE_NOT_READY;
	_s_chgDbg_work_signal.signaled = 0;
	k_work_poll_submit(
		&_s_chgDbg_work,
		&_s_chgDbg_work_event, 1,
		K_FOREVER);
}

/**
 * @brief smart battery debug ACPI handler
 *
 * @param isRead       write permission.
 * @param ui8Idx       acpi offset
 * @param pui8Data     pointer to buffer holding the data.
 */
uint8_t board_smtbty_dbgHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (ui8Idx >= MD_ACPI_HYPERPLANE_SELECTOR_OFFSET)
		return 0;

	/* write none-zero to ECRAMx30 */
	if (0x30 == ui8Idx) {
		if (isRead) {
			*pui8Data = 0;
		} else if (!isRead && *pui8Data) {
			k_poll_signal_raise(&_s_chgDbg_work_signal, 1);
		}

	/* read registers dump */
	} else if (isRead && ui8Idx < sizeof (_chgDbg_regDump)) {
		*pui8Data = *(((uint8_t *)&_chgDbg_regDump[0]) + ui8Idx);
	}

	return 1;
}

/**
 * @brief if battery is presented or not
 *
 * @param     u8BtyId:     battery index
 * @retval True if battery presented.
 */
bool board_battery_isPresent(uint8_t u8BtyId)
{
	return g_batPresentFlag;
}

/**
 * @brief BAT LED status set
 *
 * @param     mode:     battery led mode to set
 */
void SET_BAT_LED(bool mode)
{
	ioexp_set(ex_BAT_LEDn, (!mode) ? 1 : 0);

	/* Clear the blink and breathing flag */
	g_batLedBlinkBreathing = 0;
}

/**
 * @brief BAT LED status get
 *
 * @retval bat led status
 */
bool GET_BAT_LED(void)
{
	return ioexp_get(ex_BAT_LEDn) ? false : true;
}

/**
 * @brief charger status indicated by LED
 */
void board_smtbty_breath_led(void)
{
	/* BAT_LED blink and breathing */
	if (g_batLedBlinkBreathing == 1) {
		g_batLedBlinkBreathing_cnt++;
		/* 2s delay */
		if (g_batLedBlinkBreathing_cnt > 4) {
			g_batLedBlinkBreathing_cnt = 0;
			/* Switch LED status */
			if (GET_BAT_LED())
				SET_BAT_LED(false);
			else
				SET_BAT_LED(true);
		}
	} else if (g_batLedBlinkBreathing == 2) {
		g_batLedBlinkBreathing_cnt++;
		/* 5s delay */
		if (g_batLedBlinkBreathing_cnt > 10) {
			g_batLedBlinkBreathing_cnt = 0;
			/* Switch BAT LED status */
			if (GET_BAT_LED())
				SET_BAT_LED(false);
			else
				SET_BAT_LED(true);
		}
	}
}

/**
 * @brief calculate the battery charging current limit based on the system status and AC capability
 *
 * @param     u8BtyId:     battery index
 * @retval charging current limit
 */
uint16_t board_smtbty_chargeCurrentLimit (uint8_t u8BtyId)
{
	uint16_t chgCurLimit = 0;

	if (u8BtyId)
		return chgCurLimit;

	uint32_t inputCurLimit = board_pwrSrc_sysAcLimit();
	if (inputCurLimit < 6000) {
		/* PD source */
		if (app_pseq_systemState() != SYSTEM_S0_STATE) {
			/* in S5/S4, S3 */
			if (inputCurLimit > 512)
				chgCurLimit = inputCurLimit - 512;
			else if (inputCurLimit > 0)
				chgCurLimit = 128;
		} else {
			/* in S0 */
			if (inputCurLimit >= 4000) {
				chgCurLimit = 2560;
			} else if (inputCurLimit >= 3000) {
				chgCurLimit = 1792;
			} else {
				chgCurLimit = inputCurLimit / 3;
			}
		}
	} else {
		/* AC jack */
		chgCurLimit = inputCurLimit;
	}

	/** Battery pack spec:
	 *   RSOC<50%,  charge by 1C   (4850 mA)
	 *   RSOC>=50%, charge by 0.5C (2425mAh)
	 *
	 * limit the charge current for safty as per Tanner (2020/11/03)
	 */
	if (chgCurLimit > APP_BATTERY_MAX_CHARGE_CURRENT)
		chgCurLimit = APP_BATTERY_MAX_CHARGE_CURRENT;

	return chgCurLimit;
}

/**
 * @brief return the battery full charge capability
 *
 * @retval charging current limit
 */
uint16_t board_battery_fullChargeCapacity (void)
{
	uint16_t u16val = 0xFFFF;

	if (g_LoadfakeBatteryData) {
		u16val = FAKE_BATTERY_FULL_CHARGE_CAP;		/* Load fake battery data */
	} else {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_FullChargeCapacity, &u16val))
			u16val = 0xFFFF;
	}

	return u16val;
}

/**
 * @brief return the battery remaining capability
 *
 * @retval charging current limit
 */
uint16_t board_battery_remainingCapacity (void)
{
	uint16_t u16val = 0xFFFF;
	uint8_t u8FakeBatteryLevel = 95;

	if (g_LoadfakeBatteryData) {
		GET_NV_OPTIONS(chg_FakeDcLevel, u8FakeBatteryLevel);
		u16val = ((FAKE_BATTERY_FULL_CHARGE_CAP * u8FakeBatteryLevel) / 100);	/* Load fake battery data */
	} else {
		if (! dev_smtbty_i32CacheGet(app_battery_selectedGet(), DEV_SMTBTY_REG_RemainingCapacity, &u16val))
			u16val = 0xFFFF;
	}

	return u16val;
}

/**
 * @brief return the real battery DC prochot calculation based on the remain capabilty
 *
 * @param     level:     remain capabiltiy (0~100%)
 * @retval DC prochot threshold
 */
static uint16_t _realBatAcMap (uint8_t level)  /* level is 0 ~ 100; 0xFF means to read battery info in place */
{
	uint16_t DcProchotArr[] = {5000, 7980, 8200, 8330, 8470, 8750, 9000, 9200, 9660, 10000};

	if (0xFF == level && !g_LoadfakeBatteryData) {
		uint16_t r = board_battery_remainingCapacity();
		uint16_t f = board_battery_fullChargeCapacity();

		uint32_t tmp = r * 100 / f;

		if (tmp > 100) tmp = 100;

		level = tmp;
	}

	level /= 10;
	if (level > 9) level = 9;

	return DcProchotArr[level];
}

/**
 * @brief return the fake battery DC prochot calculation based on the remain capabilty
 *
 * @param     level:     remain capabiltiy (0~100%)
 * @retval DC prochot threshold
 */
static uint16_t _fakeBatAcMap (uint8_t level)  // level is 0 ~ 100
{
	uint16_t ret = 0;
	uint16_t FakeDcProchotArr[] = {4700, 4900, 5000, 5100, 5200, 5300, 5500, 5600, 5900, 6144};

	if (level >= 100) {
		ret = 6144;
	} else if (level <= 5) {
		ret = 3072;
	} else {      /* in region (5, 100); */
		level /= 10;
		ret = FakeDcProchotArr[level];
	}

	return ret;
}

/**
 * @brief calculate the prochot level
 *
 * @retval DC prochot threshold
 */
uint16_t board_smtbty_calculateProchotLevel(void)
{
	if (!g_isThrottleApuInDcOnly)
		return 0xFFFF;

	uint16_t DcProchotL = 0, FakeDcLevel = 95;
	GET_NV_OPTIONS(chg_DcProchotLevel, DcProchotL);
	GET_NV_OPTIONS(chg_FakeDcLevel,    FakeDcLevel);

	/** DC Prochot override logic:
     *
     * 1) return MAX. if chg_DcOnlyProchot is 0.
	 *
	 * (chg_DcOnlyProchot is 1)
	 * 2) if chg_DcProchotLevel is 0
	 *      a) Tie DC prochot level to battery level (either real or fake battery level)
	 *      b) if chg_DcProchotLevel is 0x3F
	 *           Set DC prochot to 12A for fake DC, or
	 *           Set DC prochot to 5A for real DC.
	 *      c) if chg_DcProchotLevel is in [1, 0x3E]
	 *           Set DC prochot to (chg_DcProchotLevel << 8)
	 */

	if (0 == DcProchotL) {
		if (board_battery_isPresent(0)) {    /* tie to real battery level if battery is present */
			DcProchotL = _realBatAcMap(0xFF);
		} else if (g_LoadfakeBatteryData) { /* Means AC/DC switch is enabled and ACPI is reporting fake battery */
			DcProchotL = _fakeBatAcMap(FakeDcLevel);
		} else {
			/* fix at 12A in if no battery */
			DcProchotL = 12000;
		}
	} else if (0x3F == DcProchotL) {     /* (by default 0x3F, the max DCProcht Value) */
		/* if AcDc Switch is turned on */
		if (g_LoadfakeBatteryData) {
			/* fix DCPrcohot at 12A */
			DcProchotL = 12000;
		} else {                         /* if AcDc Switch is turned off */
			/* fix at 5A */
			DcProchotL = 5000;
		}
	} else {
		DcProchotL <<= 8;
	}

	/* "((DcProchotL >> 1) & 0x3F00) << 1" because the RS2 1:2 */
	/* 0x3F00 as DcProchotL effective bits [13:8] */
	DcProchotL = ((DcProchotL >> 1) & 0x3F00) << 1;  /* DcProchotL effective bits [13:8] */
	return DcProchotL;
}

/**
 * @brief calculate the p3t limit based on system power budget
 *
 * @retval p3t limit
 */
uint32_t board_smtbty_calculateP3tLimit(void)
{
	uint8_t systemConfigP3tLimit = g_p3tConfigLimit; /* make a temp copy */
	uint32_t ret = 0xFFFFFFFF;   /* 0xFFFFFFFF means invalid and */
	                             /* app_thermal_updateP3tSetting() will not apply this setting */

	if (0xFF == systemConfigP3tLimit) {
		return ret;
	}

	uint8_t p3tLimitEn_DC, p3tLimitEn_AC;
	GET_NV_OPTIONS(thm_p3tLimitEn_DC, p3tLimitEn_DC);
	GET_NV_OPTIONS(thm_p3tLimitEn_AC, p3tLimitEn_AC);

	if (!p3tLimitEn_DC && !p3tLimitEn_AC) {          /* if P3T are disabled */
		return ret;                                  /* no more calculation */
	}

	uint32_t acBudget = 0;
	uint32_t dcBudget = 0;
	uint32_t dynamicPowerBudget = 0;
	uint32_t acVoltage = 0;
	uint8_t FakeDcLevel = 95;
	GET_NV_OPTIONS(chg_FakeDcLevel,    FakeDcLevel);

	if (board_pwrSrc_hasAcPowerSource()) {
		uint32_t acLimit = board_pwrSrc_sysAcLimit();
		if (acLimit >= F_AC_ADAPTER_130W_MAX_CURRENT) { /* if it is AC adapter */
			acVoltage = 19;
		} else {                                             /* then treat it as PD adapter */
			acVoltage = 20;
		}

		acBudget = (acLimit * acVoltage * 120 / 100);  /* Peak cap = CurLimit (mA) * Voltage (V) * 120% */
	} else {
		acBudget  = 0;
		acVoltage = 0;
	}

	if (!p3tLimitEn_AC && p3tLimitEn_DC && acBudget) { /* if P3T is enabled only for DC case but AC is present */
		/* return 0xFFFFFFFF */
		return ret;
	}

	/**
	 * Three cases:
	 *   p3tLimitEn_AC = 1 && p3tLimitEn_DC = 0
	 *   p3tLimitEn_AC = 0 && p3tLimitEn_DC = 1
	 *   p3tLimitEn_AC = 1 && p3tLimitEn_DC = 1
	 */

	if (board_battery_isPresent(0)) {           /* tie to real battery level if battery is present */
		/* Battery voltage use 11.55V */
		dcBudget = _realBatAcMap (0xFF) * 11550 / 1000;
	} else if (g_LoadfakeBatteryData) {       /* Means AC/DC switch is enabled and ACPI is reporting fake battery */
		/* if currently switched to AC */
		if (acBudget) {
			/* then the fake DC actual can contribute 0. */
			dcBudget = 0;
		} else {                              /* if currently switched to fake DC */
			dcBudget = _fakeBatAcMap (FakeDcLevel) * 19;
		}
	} else {
		dcBudget = 0;
	}

	if (!p3tLimitEn_DC && p3tLimitEn_AC && dcBudget) { /* if P3T is enabled only for AC case but DC (or fake DC) is present */
		/* return 0xFFFFFFFF */
		return ret;
	}

	/**
	 * P3T limit = min(
	 *                  1.125* (Adapter Peak Power + Battery Peak Power - eDP Power (brightness) - USB device being charged Power) ,
	 *                  IRM P3T Limit (i.e. 216W for highest OPN of RMB)
	 *                )
	 *
	 * 1. Adapter Peak Power be treated as 180W as pre Zhang, Tanner comment.
	 * 2. Battery Peak Power will be calculated by following the two map as Samit, Aman suggested.
	 * 3. eDP power will be fixed at 7W and USB device output power will be fixed at 0 to simplify the formula.
	 * 4. IRM P3T Limit will have to rely on the BIOS to EC interface that writes P3T limit to ECRAMxB2
	 */

	if (acBudget + dcBudget > 7000) {
		/* deduct 7000 for eDP power */
		dynamicPowerBudget = acBudget + dcBudget - 7000;
	} else {
		dynamicPowerBudget = 0;
	}
	/* times 1.125 */
	dynamicPowerBudget *= 1125;
	dynamicPowerBudget /= 1000;

	if (dynamicPowerBudget > 1000ul * systemConfigP3tLimit) {
		ret = 1000 * systemConfigP3tLimit;
	} else {
		ret = dynamicPowerBudget;
	}

	LOG_DBG("P3T Limit %dmW = MIN (1.125 x (Ac %dmW + Dc %dmW - 7W - USB 0W), IRM_SysCfg %dW) ", ret, acBudget, dcBudget, systemConfigP3tLimit);

	return ret;
}

/**
 * @brief board battery status change notify
 *
 * @param        u8BtyId:     battery index
 * @param u32ChangedBits:     battery status change bit map
 */
void board_battery_notify(uint8_t u8BtyId, uint32_t u32ChangedBits)
{
	if (u8BtyId) return;

	if (u32ChangedBits) _s_u32BtyAlartStatus0 = 1;

	/* Wakeup system in MS mode if APP_SMTBTY_TRIPPED or APP_SMTBTY_CRITICAL */
	uint32_t u32St = app_battery_flagsCacheGet(u8BtyId).u32flag;
	if ( u32St & APP_SMTBTY_TRIPPED ) {
		ACPI_NotifyHost(ACPI_SCI_BATTERY_TRIP_POINT);
		/* report only one ACPI_SCI_BATTERY in a time */
		return;
	}
	if ( (u32St & (APP_SMTBTY_WARNING | APP_SMTBTY_CRITICAL)) && !board_pwrSrc_hasAcPowerSource() ) {
	 	ACPI_NotifyHost(ACPI_SCI_BATTERY_NOTIFY);
	 	/* report only one ACPI_SCI_BATTERY in a time */
	 	return;
	}

	/**
	 * If there is a non-zero status, notify the host that a battery status
	 * change has occurred.
	 */
	if (u32ChangedBits) {
		 if (!gpio_read_pin(EC_SLP_S3_S0A3_N)) {        /* no other battery Qevent in S0i3 */
		 	LOG_DBG("Notify host ACPI_SCI_BATTERY, ALART (0x%02X", u32ChangedBits);
		 	ACPI_NotifyHost(ACPI_SCI_BATTERY_NOTIFY);
		 }
	}
}

/**
 * @brief smart battery handler in the post stage
 *
 * @param     u8BtyId:     battery index
 */
void board_battery_postHandler(uint8_t u8BtyId)
{
	if (u8BtyId)
		return;

	/**
	 * Tie DCProchotL setting to real battery level
	 */
	if (board_battery_isPresent(0) && g_isThrottleApuInDcOnly) {
		uint16_t u16Val;
		uint16_t DcProchotL;

		GET_NV_OPTIONS(chg_DcProchotLevel, DcProchotL);
		if (!dev_isl9241_i32CacheGet(CHGID, DEV_ISL9241_REG_DCProchotL, &u16Val)) {
			u16Val = 5000;
		}

		DcProchotL = board_smtbty_calculateProchotLevel();

		if (DcProchotL != u16Val) {
			dev_isl9241_i32Write(CHGID, DEV_ISL9241_REG_DCProchotL, DcProchotL);
			LOG_DBG ("Update DCProchotL from %dmA to %dmA", u16Val, DcProchotL);
		}
	}

	uint32_t u32P3tLimit;
	u32P3tLimit = board_smtbty_calculateP3tLimit();
	app_thermal_updateP3tSetting(u32P3tLimit);

	uint16_t u16RemainPercentage = 0;
	if (dev_smtbty_i32CacheGet(u8BtyId, DEV_SMTBTY_REG_RelativeStateOfCharge, (void *)&u16RemainPercentage)) {

	}
  #if APP_SMTBTY_CAPACITY_MODE_10MWH
	uint16_t u16Batterytmp = 0;
	if (dev_smtbty_i32CacheGet(u8BtyId, DEV_SMTBTY_REG_BatteryMode, (void *)&u16Batterytmp)) {
		    /**
			 * If bit 15 of BatteryMode is 0, it means smart battery report its capacity in mAh.
			 * EC has to write bit 15 to 1 to let battery report its capacity in 10mWh.
			 */
			if( !(u16Batterytmp & 0x8000) ) {
				u16Batterytmp = u16Batterytmp | 0x8000;			
			  if ( dev_smtbty_i32Write(u8BtyId, DEV_SMTBTY_REG_BatteryMode, (uint32_t) u16Batterytmp) ) {
					/**
					 * Update DesignCapacity, FullChargeCapacity, and RemainingCapacity immediately
					 * after EC modifies Battert Capacity Mode.
					 */
					dev_smtbty_i32Read(0, DEV_SMTBTY_REG_DesignCapacity, &u16Batterytmp);
					dev_smtbty_i32Read(0, DEV_SMTBTY_REG_FullChargeCapacity, &u16Batterytmp);
					dev_smtbty_i32Read(0, DEV_SMTBTY_REG_RemainingCapacity, &u16Batterytmp);
				}
			}
	}
	#endif

	static struct {
		uint8_t regId;
		char *  regName;
		uint16_t oldValue;
	} _s_dbg_BtyDump[] = {
		{ DEV_SMTBTY_REG_DesignCapacity,     "DesignCapacity",     0 },
		{ DEV_SMTBTY_REG_FullChargeCapacity, "FullChargeCapacity", 0 },
		{ DEV_SMTBTY_REG_RemainingCapacity,  "RemainingCapacity",  0 },
		{ DEV_SMTBTY_REG_DesignVoltage,      "DesignVoltage",      0 },
//		{ DEV_SMTBTY_REG_Current,            "Current",            0 },
//		{ DEV_SMTBTY_REG_Voltage,            "Voltage",            0 },
		{ DEV_SMTBTY_REG_BatteryStatus,      "BatteryStatus",      0 },
		{ 0, "", 0 }
	};
	for (uint8_t i = 0; _s_dbg_BtyDump[i].regId != 0; i++) {
		uint16_t u16Val;
		if (dev_smtbty_i32CacheGet(u8BtyId, _s_dbg_BtyDump[i].regId, &u16Val)) {
			if (_s_dbg_BtyDump[i].oldValue != u16Val) {
				switch (_s_dbg_BtyDump[i].regId) {
					case DEV_SMTBTY_REG_Current:
						if ((_s_dbg_BtyDump[i].oldValue > u16Val && _s_dbg_BtyDump[i].oldValue - u16Val > 30) || 
							(_s_dbg_BtyDump[i].oldValue < u16Val && u16Val - _s_dbg_BtyDump[i].oldValue > 30) ) {
							LOG_INF("BTY: %02X %-18s (0x%04X | %5d) <= (0x%04X | %5d)", _s_dbg_BtyDump[i].regId, _s_dbg_BtyDump[i].regName, u16Val, (int16_t)u16Val, _s_dbg_BtyDump[i].oldValue, (int16_t)_s_dbg_BtyDump[i].oldValue);
							_s_dbg_BtyDump[i].oldValue = u16Val;
						}
						break;
					case DEV_SMTBTY_REG_Voltage:
						if ((_s_dbg_BtyDump[i].oldValue > u16Val && _s_dbg_BtyDump[i].oldValue - u16Val > 20) || 
							(_s_dbg_BtyDump[i].oldValue < u16Val && u16Val - _s_dbg_BtyDump[i].oldValue > 20) ) {
							LOG_INF("BTY: %02X %-18s (0x%04X | %5d) <= (0x%04X | %5d)", _s_dbg_BtyDump[i].regId, _s_dbg_BtyDump[i].regName, u16Val, u16Val, _s_dbg_BtyDump[i].oldValue, _s_dbg_BtyDump[i].oldValue);
							_s_dbg_BtyDump[i].oldValue = u16Val;
						}
						break;
					default:
						LOG_INF("BTY: %02X %-18s (0x%04X | %5d) <= (0x%04X | %5d)", _s_dbg_BtyDump[i].regId, _s_dbg_BtyDump[i].regName, u16Val, u16Val, _s_dbg_BtyDump[i].oldValue, _s_dbg_BtyDump[i].oldValue);
						_s_dbg_BtyDump[i].oldValue = u16Val;
						break;
				}
			}
		}
	}

	static struct {
		uint8_t regId;
		char *  regName;
		uint16_t oldValue;
	} _s_dbg_ChgDump[] = {
		{ DEV_ISL9241_REG_VSYS_ADC_Results,"Vsys voltage",      0 },
		{ DEV_ISL9241_REG_VIN_ADC_Results, "Vin (CSIN) voltage",0 },
		{ DEV_ISL9241_REG_VBAT_ADC_Results,"Vbat voltage",      0 },
		{ 0, "", 0 }
	};
	for (uint8_t i = 0; _s_dbg_ChgDump[i].regId != 0; i++) {
		uint16_t u16Val;
		if (dev_isl9241_i32CacheGet(CHGID, _s_dbg_ChgDump[i].regId, &u16Val)) {
			if (_s_dbg_ChgDump[i].oldValue != u16Val) {
				switch (_s_dbg_ChgDump[i].regId) {
					case DEV_ISL9241_REG_VIN_ADC_Results:
					case DEV_ISL9241_REG_VSYS_ADC_Results:
						LOG_INF("CHG: %02X %-18s (0x%02X | %5d) <= (0x%02X | %5d)", _s_dbg_ChgDump[i].regId, _s_dbg_ChgDump[i].regName, u16Val, u16Val * 3 / 2, _s_dbg_ChgDump[i].oldValue, _s_dbg_ChgDump[i].oldValue * 3 / 2);
						_s_dbg_ChgDump[i].oldValue = u16Val;
						break;
					default:
						LOG_INF("CHG: %02X %-18s (0x%04X | %5d) <= (0x%04X | %5d)", _s_dbg_ChgDump[i].regId, _s_dbg_ChgDump[i].regName, u16Val, u16Val, _s_dbg_ChgDump[i].oldValue, _s_dbg_ChgDump[i].oldValue);
						_s_dbg_ChgDump[i].oldValue = u16Val;
						break;
				}
			}
		}
	}
}

/**
 * @brief get and clear the battery alart status
 *
  * @retval alart status
 */
uint32_t board_battery_alartStatusGetAndClear(void)
{
	uint32_t u32Alart = _s_u32BtyAlartStatus0;
	LOG_INF("Report & Clear ALART (0x%02X) flags", u32Alart);
	_s_u32BtyAlartStatus0 = 0;
	return u32Alart;
}

/**
 * @brief callback when detect real battery attached
 *
 * @param     u8BtyId:     battery index
 */
void board_smtbty_onBtyAttach(uint8_t u8BtyId)
{
	SET_BAT_LED(true);

	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_DeviceName      , NULL, 0);
	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_DeviceChemistry , NULL, 0);
	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_ManufacturerName, NULL, 0);
	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_ManufactureDate , NULL, 0);
	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_ManufacturerData, NULL, 0);
	dev_smtbty_blockRead(u8BtyId, DEV_SMTBTY_REG_SerialNumber    , NULL, 0);

	/* Notify OS for battery insertion */
	ACPI_NotifyHost(ACPI_SCI_BATTERY);

	/* BAT_IN# may not indicate battery presence correctly as bad D127 (PLAT-89591) */
	g_batPresentFlag = 1;
	board_pwrSrcEvent();
	LOG_DBG("Update g_batPresentFlag to %d", g_batPresentFlag);

	/* refresh the P3T after battery attached */
	app_thermal_refreshP3tSetting();
}

/**
 * @brief callback when detect real battery detached
 *
 * @param     u8BtyId:     battery index
 */
void board_smtbty_onBtyDetach(uint8_t u8BtyId)
{
	SET_BAT_LED(false);

	/* Notify OS for battery remove */
	ACPI_NotifyHost(ACPI_SCI_BATTERY);

	/* BAT_IN# may not indicate battery presence correctly as bad D127 (PLAT-89591) */
	g_batPresentFlag = 0;
	board_pwrSrcEvent();
	LOG_DBG("Update g_batPresentFlag to %d", g_batPresentFlag);

	/* refresh the P3T after battery detached */
	app_thermal_refreshP3tSetting();
}

/**
 * @brief callback when battery status change and control BAT LED
 *
 * @param     s:     battery status
 */
void board_smtbty_signals(APP_SMTBTY_BTY_STATUS s)
{
	uint16_t u16Data;
	static uint16_t _s_fullChargedFlag = 0;

	if (s == APP_BATTERY_FULL_CHARGED) {
		/* Turn On Battery LED */
		SET_BAT_LED(true);
		if (0 == _s_fullChargedFlag) {
			ACPI_NotifyHost(ACPI_SCI_BATTERY_NOTIFY); // Battery charge done
			_s_fullChargedFlag = 1;
		}
	} else {
		_s_fullChargedFlag = 0;
	}

	switch (s) {
		case APP_BATTERY_NOT_CONNECTED:
			SET_BAT_LED(false);
			break;
		case APP_BATTERY_IDLE:
			SET_BAT_LED(true);
			break;
		case APP_BATTERY_CHARGING:
			g_batLedBlinkBreathing = 1;
			break;
		case APP_BATTERY_DISCHARGING:
			if (board_pwrSrc_hasAcPowerSource()) {
				SET_BAT_LED(false);
			} else if (dev_smtbty_i32CacheGet(0, DEV_SMTBTY_REG_RemainingCapacity, &u16Data)) {
				if (u16Data < BOARD_BATTERY_LOW_THRESHOLD) {
					/* Less than 7% */
					//SET_BAT_nLED( BLINKING );
					g_batLedBlinkBreathing = 2;
					g_batLedBlinkBreathing_cnt = 0;
				} else {
					SET_BAT_LED(false);
				}
			}
			break;
		case APP_BATTERY_FULL_DISCHARGED:
			if (board_pwrSrc_hasAcPowerSource()) {
				SET_BAT_LED(false);
			} else {
				g_batLedBlinkBreathing = 2;
				g_batLedBlinkBreathing_cnt = 0;
			}
			break;
		case APP_BATTERY_FULL_CHARGED:
			break;
		case APP_BATTERY_IS_DEAD:
			SET_BAT_LED(false);
			LOG_DBG("APP_BATTERY_IS_DEAD");
			break;
		case APP_BATTERY_REACTIVATING:
			break;
		case APP_BATTERY_PRE_CHARGE:
			//SET_BAT_nLED( BREATHING );
			g_batLedBlinkBreathing = 1;
			g_batLedBlinkBreathing_cnt = 0;
			break;
		default:
			LOG_DBG("board_smtbty_signals ==> unknow case");
			break;
	}
}

/**
 * @brief set the slot power
 *
 * @param     pin:     slot pin
 * @param     val:     slot pin val
 */
void board_smtbty_setSlotPwr(uint32_t pin, uint32_t val)
{
	if (val) {
		uint32_t nvdcMode;
		GET_NV_OPTIONS(chg_UseNvdcMode, nvdcMode);

		if (nvdcMode && _s_ChegrInNvdc) {
			gpio_write_pin(pin, 1);
		}
	} else {
		gpio_write_pin(pin, 0);
	}
}

/**
 * @brief set the charger ac limit
 *
 * @param     acLimit1:     limit1 val
 * @param     acLimit2:     limit2 val
 */
void board_smtbty_setAcLimit(uint32_t acLimit1, uint32_t acLimit2)
{
	/* acLimit1 */
	dev_isl9241_AdapterCurrentLimit1(CHGID, acLimit1);

	/* acLimit2 (0 to disable, none-zero to enable) */
	if (acLimit2) {
		dev_isl9241_AdapterCurrentLimit2(CHGID, acLimit2);
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control2, cbit(12), cbit(12));
	} else {
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control2, 0, cbit(12));
	}

	/* <15:13> AcLimit2 T2 = 3'b111 (10ms) */
	/* <12:10> AcLimit2 T1 = 3'b000 (10ms) */
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control7, 0xE000, 0xFC00);

	LOG_DBG("   >>> Update acLimit1 %d mA, acLimit2 %d mA and T1/T2 10ms/10ms", acLimit1, acLimit2);
}

/**
 * @brief switch charger mode between bypass and nvdc
 *
 * @param     targetToNvdc:     charger mode
 */
static bool _ChargerModeSwitchHelper(bool targetToNvdc)
{
	bool ret = false;

	/**
	 * Set thus pins to off before actual mode switch help for all case:
	 *
	 * 1) If the proc is switch mode from Bypass to NVDC,
	 *    these pins should be at off alreay as PCIe slot power is not allowed in Bypass mode.
	 *
	 * 2) If the proc is switch mode from NVDC to Bypass, these pins should be force to off either by
	 *    a. when option is set from ECRAM
	 *    b. or in PlatformInit() after EC POR.
	 *    So set them again here just for double safty.
	 *
	 * 3) If the proc is switch from NVDC to NVDC (invalid switch anyway), there will be 19V glitch
	 *    (~50ms) on PCIe if the PWREN pins are not at off status, do it here also helps.
	 *
	 * 4) Similar reason for Bypass to Bypass switch, PWREN pins should be forced off.
	 */

	if (BRDID_is_Lilac_RE) {
		ioexp_set(ex_X1_SLOT_PWREN, 0);
	}
	else {
		gpio_write_pin(X1_SLOT_PWREN, 0);
	}
	gpio_write_pin(EVAL_SLOT_PWR, 0);
	ioexp_set(ex_DT_PWREN,   0);

	if (targetToNvdc) {
		ret = dev_isl9241_toNvdcMode_v1(CHGID);
	} else {
		ret = dev_isl9241_toByPassMode_v1(CHGID);
	}

	if (ret) {
		/* update global reference flag if success */
		_s_ChegrInNvdc = targetToNvdc;
	}

	return ret;
}

/**
 * @brief smart battery handler in the preprocess stage
 *
 * @param     u8BtyId:     battery index
 */
void board_smtbty_preProcessing(uint8_t u8BtyId)
{
	static uint32_t changeDelay = 0;
	/* Charger BYPASS mode. (!chg_UseNvdcMode) is target status */
	uint8_t useNvdc;
	GET_NV_OPTIONS(chg_UseNvdcMode, useNvdc);

	if (_s_ChegrInNvdc != useNvdc) {
		if (0 == changeDelay) {
			/* Bypass->NVDC needs delay but not on the opposite transition */
			changeDelay = useNvdc ? 1 : 2;
			/* 2 incsert one APP_SMTBTY_TICK_INTERVAL delay */
		}

		if (1 == changeDelay) {
			_ChargerModeSwitchHelper(useNvdc);

			/* Enable SlewRateControl to ramp DAC voltage after mode switch as per Tanner (2020/11/26) */
			dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control4, cbit(13), cbit(13));

			/**
			 * Patch for power saving after charger mode has changed
			 * It also be set whenever power source has changed (by app_pwrSrc)
			 */
			if (BOARD_PWR_BTY == board_pwrSrc_getCurrentPowerSource()) {
				if (!g_isThrottleApuInDcOnly) {
					dev_isl9241_battery_only(CHGID, true);
				}
			}

			changeDelay = 0;
		} else {
			changeDelay --;
		}
	} else {
		changeDelay = 0;
	}

	/**
	 * PLAT-81285 / PLAT-84325 / PLAT-80273
	 *   Two factors cause the charger power high on Mayan/Lilac
	 *    1. Charger RS2 is too big to trigger the DC Prochot, see PLAT-80273, so we implemented it by an alternative way.
	 *    2. Have to set CHG_THRESHOLD = 25V in DC only case to prevent the adapter inrush current when battery existing.
	 *       It was 0V on Celadon in DC only case.
	 *
	 * PPO teams have to measure charger low power data so skip the WR of #2 once APU throttle are off
	 */
	if (!(g_isThrottleApuInDcOnly || g_isThrottleApuInAcOnly)) { /* for PPO test */
		if (!board_pwrSrc_hasAcPowerSource()) {

			uint16_t ctrl1, ctrl3, ctrl4, ACOK_Ref;
			bool flag = true;

			flag &= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control1, &ctrl1);
			flag &= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control3, &ctrl3);
			flag &= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control4, &ctrl4);
			flag &= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_ACOKReference, &ACOK_Ref);

			if ( (ctrl1 & 0x28) !=  0x20 ) {
				flag = false;
			}
			if ( ctrl3 & 0x01 ) {
				flag = false;
			}
			if ( !(ctrl4 & 0x1000) ) {
				flag = false;
			}
			if (ACOK_Ref != 0) {
				flag = false;
			}

			if (!flag) {
				/* Assert Disable IMON bit5 but disable PSYS */
				dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control1, cbit(5), cbit(5) | cbit(3));

				/* Clear ADC active only if adapter is plugged in and charging enabled bit0 */
				dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control3, 0, cbit(0));

				/* Assert Disable GP Comparator for battery only mode bit12 */
				dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control4, cbit(12), cbit(12));

				dev_isl9241_ACOKReference(CHGID, 0);

				LOG_INF("   >>> charger power saving <<<");
			}
		}
	}
}

/**
 * @brief refresh smart battery status
 *
 * @param     u8BtyId:     battery index
 */
void board_smtbty_refresh(uint8_t u8BtyId)
{

}

/**
 * @brief smart battery infomation acpi handler
 *
 * @param isRead write permission.
 * @param ui8Idx acpi offset
 * @param pui8Data pointer to buffer holding the data.
 */
uint8_t board_smtbty_info_acpiHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	if (ui8Idx >= MD_ACPI_HYPERPLANE_SELECTOR_OFFSET)
		return 0;

	static uint8_t pgSel = 0;
	static uint8_t stringBuffer[32];
	uint32_t addr;
	uint16_t u16tmp;

	if (ui8Idx == 0x30) {

		if (isRead)                *pui8Data = pgSel;
		else if (*pui8Data < 2)    pgSel = *pui8Data;
		return 1;

	} else {

		if (!board_battery_isPresent(0)) {
			*pui8Data = 0;
			return 1;
		}

		addr = pgSel * 0x30 + ui8Idx;
		if (isRead) {
			/* location */
			if (addr <= 0x0F) {
				extern size_t strlen ( const char * str );
				if (addr <= strlen(BOARD_SMTBTY_LOCATION_STRING)) {
					*pui8Data = BOARD_SMTBTY_LOCATION_STRING[addr];
				} else {
					*pui8Data = 0;
				}
			}
			/* manufacturer name */
			if (addr == 0x10) {
				memset(stringBuffer, 0, sizeof(stringBuffer));
				dev_smtbty_blockCacheGet(0, DEV_SMTBTY_REG_ManufacturerName, stringBuffer, sizeof(stringBuffer));
			}
			if (addr >= 0x10 && addr <= 0x1F) {
				*pui8Data = stringBuffer[addr - 0x10];
			}

			/* device name */
			if (addr == 0x20) {
				memset(stringBuffer, 0, sizeof(stringBuffer));
				dev_smtbty_blockCacheGet(0, DEV_SMTBTY_REG_DeviceName, stringBuffer, sizeof(stringBuffer));
			}
			if (addr >= 0x20 && addr <= 0x2F) {
				*pui8Data = stringBuffer[addr - 0x20];
			}

			/* Manufacture Date (2-byte) */
			if (addr == 0x31) {
				dev_smtbty_i32CacheGet(0, DEV_SMTBTY_REG_ManufactureDate, &u16tmp);
				*pui8Data = (u16tmp >> 8) & 0xFF;
			} else if (addr == 0x30) {
				*pui8Data = u16tmp & 0xFF;
			}

			/* Serial Number (2-byte) */
			if (addr == 0x33) {
				dev_smtbty_i32CacheGet(0, DEV_SMTBTY_REG_SerialNumber, &u16tmp);
				*pui8Data = (u16tmp >> 8) & 0xFF;
			} else if (addr == 0x32) {
				*pui8Data = u16tmp & 0xFF;
			}

			/* Device Chemistry */
			if (addr == 0x38) {
				memset(stringBuffer, 0, sizeof(stringBuffer));
				dev_smtbty_blockCacheGet(0, DEV_SMTBTY_REG_DeviceChemistry, stringBuffer, sizeof(stringBuffer));
			}
			if (addr >= 0x38 && addr <= 0x3F) {
				*pui8Data = stringBuffer[addr - 0x38];
			}

			/* Manufacturer Data */
			if (addr == 0x40) {
				memset(stringBuffer, 0, sizeof(stringBuffer));
				dev_smtbty_blockCacheGet(0, DEV_SMTBTY_REG_ManufacturerData, stringBuffer, sizeof(stringBuffer));
			}
			if (addr >= 0x40 && addr <= 0x5F) {
				*pui8Data = stringBuffer[addr - 0x40];
			}
		}

		return 1;
	}
}

/**
 * @brief enable the charger
 *
 * @retval True if successful
 */
static bool _changerEnable(void)
{
	return dev_isl9241_chgEnable(CHGID);
}

/**
 * @brief disable the charger
 *
 * @retval True if successful
 */
static bool _changerDisable(void)
{
	return dev_isl9241_chgDisable(CHGID);
}

/**
 * @brief smart battery task init
 *
 * @retval True if successful
 */
bool board_smtbty_taskInit(void)
{
	k_msleep(10);
	/**
	 * Set repDelay to (2ms, 300ms). The 1st delay
	 * should be short enough to ensure ADC is updated
	 * in time on each EC wakeup.
	 */

	app_smtbty_init();
	/**
	 * !! NOTE !!
	 * In order to use the platform specific charger registers table,
	 * the ratio of DEV_ISL9241_REG_ChargeCurrentLimit and DEV_ISL9241_REG_AdapterCurrentLimit1 is 1.
	 * replacing dev_charger_init() to below three lines:
	 */
	dev_isl9241_register_platform_table(CHGID, _s_FP7_isl9241_regs ,_s_platform_chgBufTable);
	dev_isl9241_i32Write(CHGID, DEV_CHARGER_REG_ChargerChargingVoltage, APP_BATTERY_FULL_CHARGE_VOLTAGE);
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control3, 0x0001, 0x0001); // enable charger all ADC, it may be disabled in DC only case

	/**
	 * fixed charger settings
	 */
	/* 01. Tracking charger curren = 256mA or 3'b111 */
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control2, 0xE000, 0xE000);
	/* 02. Charger PROCHOT# related settings */
	/*     02.a Set AC/DC threshold */
	dev_isl9241_AdapterACProchotL(CHGID, g_sysAcLimit1 * 95 / 100);                   /* AC = AcLimit1 * 0.95 */
	dev_isl9241_AdapterDCProchotL(CHGID, APP_BATTERY_MAX_DISCHARGE_CURRENT * 95 / 100); /* DC = 5000mA * 0.95 */
	/*     02.b Set CHG_PROCHOT# parameters (default 7us debounce + 10ms duration)
	 *          [10:9] = 2'b10  - 500us debounce
	 *          [ 8:6] = 3'b100 - 1ms Duration
	 */
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control2, 0x0500, 0x07C0);
	/*     02.c set Bit<4:3> 2'b11 12A (lowest) (RS2 = 5mO) for PSYS disabled case */
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control0, (0x03 << 3), (0x03 << 3)); 
	/*     02.d set PSYS = enabled so DEV_ISL9241_REG_DCProchotL taking effect */
	if (g_isThrottleApuInDcOnly) {
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control1, cbit(3), cbit(3)); 
	}

	/* 03. Enable SlewRateControl to ramp DAC voltage as per Tanner (2020/11/26) */
	dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control4, cbit(13), cbit(13));

	/* 04. Set the prochot registers */
	dev_isl9241_prochot_register(board_smtbty_setProchotGate);

	/*
	 * register charger function calls
	 */
	APP_SMTBTY_CLIENT_ENTITY * pCfg = app_smtbty_getClientEntity();
//	pCfg->pfnPresent = board_battery_isPresent; use the default one by polling I2C as the bad D127 issue (PLAT-89591)
	pCfg->pfnIsAcPresent = board_pwrSrc_hasAcPowerSource;
	pCfg->pfnBatteryLed = board_smtbty_signals;
	pCfg->pfnNotify = board_battery_notify;
	pCfg->pfnOnBatteryAttach = board_smtbty_onBtyAttach;
	pCfg->pfnOnBatteryDetach = board_smtbty_onBtyDetach;
	pCfg->pfnRefresh = board_smtbty_refresh;
	pCfg->pfnPreProcessing = board_smtbty_preProcessing;
	pCfg->pfnPostProcessing = board_battery_postHandler;
	pCfg->pfnGetChargeCurrentLimit = board_smtbty_chargeCurrentLimit;
	pCfg->pfnChgEnble = _changerEnable;
	pCfg->pfnChgDisable = _changerDisable;
	app_smtbty_start();

	/* Turn Off Battery LED */
	SET_BAT_LED(false);

	/* reserve 10% of battery capicity by default */
	dev_smtbty_setRsvdBtyCapacity(342);

	/**
	 * For debug purpose to dump critical charger settings
	 */
	// _s_chgRefreshEventId = md_event_aloc(1, false, true, _chgDbg_refreshSetting);
	k_poll_signal_init(&_s_chgDbg_work_signal);
	k_poll_event_init(&_s_chgDbg_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &_s_chgDbg_work_signal);
	k_work_poll_init(&_s_chgDbg_work, _chgDbg_refreshSetting);
	k_work_poll_submit(
		&_s_chgDbg_work,
		&_s_chgDbg_work_event, 1,
		K_FOREVER);
	md_acpiplanes_register_fun(board_smtbty_dbgHandler, 0x0B);

	return true;
}

/**
 * @brief set up the prochot threshold based on the power source fake or real AC/DC
 */
void board_smtbty_setProchotGate(void)
{
	/* +20210827+Apply the charger setting pre PEO testing result */
	uint8_t hasBattery = board_battery_isPresent(0);
	uint8_t powerSource =
				( hasBattery ? 0x01 : 0x00 ) |
				( (board_pwrSrc_hasAcPowerSource()) ? 0x02 : 0x00 );

	/**
	 * Override the charger setting for AC/DC switch enabled case
	 */
	uint8_t AcDcSwitchEnableFlag;
	GET_NV_OPTIONS(chg_AcDcSwitch, AcDcSwitchEnableFlag);
	uint16_t DcProchotLevel;
	uint8_t ProchotAcDebounce = 0, ProchotDuration = 0, ProchotDcDebounce = 0;
	uint32_t u32P3tLimit;

	uint32_t currentAcLimit = board_pwrSrc_sysAcLimit();
	uint32_t acLimit1, acLimit2, AcProchotL;
	uint16_t DcProchotL = board_smtbty_calculateProchotLevel();  /* for real battery */

	if (AcDcSwitchEnableFlag) {
		/* Fixed 12A (even in PD-only case) */
		uint16_t AcProchot = 12000;
		DcProchotLevel = board_smtbty_calculateProchotLevel();

		GET_NV_OPTIONS(chg_ProchotAcDebounce, ProchotAcDebounce);
		GET_NV_OPTIONS(chg_ProchotDuration,   ProchotDuration);
		GET_NV_OPTIONS(chg_ProchotDcDebounce, ProchotDcDebounce);
		
		if (BRDID_isPEO)
		{
			ProchotAcDebounce = 1; /* force to 100us debounce for PEO board */
			ProchotDcDebounce = 1;
		}

		/* fake DC and switched to DC */
		if (!powerSource) {
			AcProchot = DcProchotLevel; /* Set ACProchotL by following DCProchotL */
		}

		dev_isl9241_AdapterACProchotL(CHGID, AcProchot);
		dev_isl9241_AdapterDCProchotL(CHGID, DcProchotLevel);
		dev_isl9241_SetProchotDuration(CHGID, (EM_DEV_CHARGER_PROCHOT_DURATION)ProchotDuration);
		/** use AC debounce setting will be more make sense
		 * 1. Pure DC to mimic AC+DC - AC Debounce setting will be more safe
		 * 2. Pure AC to mimit AC+DC - AC Debounce setting - no choice.
		 * 3. Both AC/DC are presnet - Use AC Debounce setting will be more safe
		 */
		dev_isl9241_SetProchotDebounce(CHGID, (EM_DEV_CHARGER_PROCHOT_DEBOUNCE)ProchotAcDebounce);

		board_smtbty_setAcLimit(12000, 12000);

		LOG_INF ("ACDC-SW: AcProcH %dmA; DcProcH %dmA; Duration/Debounce %d/%d; AcLimit(12A, 12A)", AcProchot, DcProchotLevel, ProchotDuration, ProchotAcDebounce);

		u32P3tLimit = board_smtbty_calculateP3tLimit();
		app_thermal_updateP3tSetting(u32P3tLimit);

		return;
	}

	/**
	 * Apply the AcLimit override table for AC only case
	 */
	if (currentAcLimit >= F_AC_ADAPTER_130W_MAX_CURRENT) {
		acLimit1 = acLimit2 = 12000;            /* AC Jack case fix at 12A */
		AcProchotL = F_AC_ADAPTER_150W_MAX_CURRENT * 120 / 100;
	} else {
		acLimit1 = currentAcLimit;              /* the PDO data */
		acLimit2 = acLimit1;                    /* PD case limit2 := limit1 */
		AcProchotL = currentAcLimit * 95 / 100; /* set prochot to 95% of AcLimit */
	}

	/**
	 * Double confirm battery presence in DC only case
	 * (EDKII-1594)
	 * The corner case is, if BIOS turns off AcDcSwitch unexpected, it will enter
	 * below "case 1" that programs AcLimit to 0. This will result in Charger turn off
	 * AC_IN (the only source in fake DC case).
	 */
	if (1 == powerSource) {
		/* Assume D127 is not broken, so HIGH means no-battery */
		if (gpio_read_pin(BAT_IN_N)) {
			/* override the power source to AC-only */
			powerSource = 2;
			LOG_INF("XXXX-01: board_smtbty_setProchotGate() override power source to AC-only");
		} else {                 /* In case BAT_IN_N low as the bad D127, do additional check by I2C */
			uint32_t tmp;
			if (!dev_smtbty_i32Read(0, DEV_SMTBTY_REG_ChargingVoltage, &tmp)) {
				/* override the power source to AC-only */
				powerSource = 2;
				LOG_INF("XXXX-02: board_smtbty_setProchotGate() override power source to AC-only");
			}
		}
	}

	char * pwrSrcCase = "";

	/**
	 * Debounce/Duration come from NV Option by default
	 */
	GET_NV_OPTIONS(chg_ProchotAcDebounce, ProchotAcDebounce);
	GET_NV_OPTIONS(chg_ProchotDuration,   ProchotDuration);
	GET_NV_OPTIONS(chg_ProchotDcDebounce, ProchotDcDebounce);
	
	if (BRDID_isPEO)
	{
		ProchotAcDebounce = 1; /* force to 100us debounce for PEO board */
		ProchotDcDebounce = 1;
	}

	switch (powerSource) {
		case 1: /* DC only */
			AcProchotL = 0xFFFF;

			acLimit1 = acLimit2 = 0;
			dev_isl9241_SetProchotDebounce(CHGID, (EM_DEV_CHARGER_PROCHOT_DEBOUNCE)ProchotDcDebounce); // DC debounce setting
			LOG_INF ("Prochot Debounce (DC setting) %d", ProchotDcDebounce);

			pwrSrcCase = "DC_ONLY";
			break;

		case 2: /* AC only */
			AcProchotL = g_isThrottleApuInAcOnly ? AcProchotL : 0xFFFF;
			DcProchotL = 0xFFFF;

			dev_isl9241_SetProchotDebounce(CHGID, (EM_DEV_CHARGER_PROCHOT_DEBOUNCE)ProchotAcDebounce); // AC debounce setting
			LOG_INF ("Prochot Debounce (AC setting) %d", ProchotAcDebounce);

			pwrSrcCase = "AC_ONLY";
			break;

		case 3: /* AC + DC */
			AcProchotL = 0xFFFF;

			acLimit1 = currentAcLimit;
			acLimit2 = currentAcLimit * 130 / 100;
			dev_isl9241_SetProchotDebounce(CHGID, (EM_DEV_CHARGER_PROCHOT_DEBOUNCE)ProchotAcDebounce); // AC debounce setting
			LOG_INF ("Prochot Debounce (AC setting) %d", ProchotAcDebounce);

			pwrSrcCase = "AC-+-DC";
			break;

		case 0: /* impossible */
		default:
			break;
	}

	/* apply the setting */
	dev_isl9241_AdapterACProchotL(CHGID, AcProchotL);
	dev_isl9241_AdapterDCProchotL(CHGID, DcProchotL);
	dev_isl9241_SetProchotDuration(CHGID, (EM_DEV_CHARGER_PROCHOT_DURATION)ProchotDuration);
	board_smtbty_setAcLimit(acLimit1, acLimit2);

	LOG_INF ("%s: AcProcH %dmA; DcProcH %dmA; Duration %d; AcLimit(%dmA, %dmA)", 
							pwrSrcCase, AcProchotL, DcProchotL, ProchotDuration, acLimit1, acLimit2);

	u32P3tLimit = board_smtbty_calculateP3tLimit();
	app_thermal_updateP3tSetting(u32P3tLimit);
	/* -20210827-Apply the charger setting pre PEO testing result */
}

/** **************************************************
 * Charger power saving helper when enter/exit S0i3
 * ***************************************************/
/**
 * @brief charger power saving when enter S0i3
 */
void board_smtbty_chgPwrSavingS0i3Enter(void)
{
	uint8_t powerSource =
				( (board_battery_isPresent(0)) ? 0x01 : 0x00 ) |
				( (board_pwrSrc_hasAcPowerSource()) ? 0x02 : 0x00 );

	uint8_t AcDcSwitchEnableFlag;
	GET_NV_OPTIONS(chg_AcDcSwitch, AcDcSwitchEnableFlag);

	/* in case DC-only and not AcDcSwitch */
	if (1 == powerSource && !AcDcSwitchEnableFlag) {
		/* Assume D127 is not broken, so HIGH means no-battery */
		if (gpio_read_pin(BAT_IN_N)) {
			/* override the power source to AC-only */
			powerSource = 2;
			LOG_DBG("XXXX-01: board_smtbty_setProchotGate() override power source to AC-only");
		/* In case BAT_INn low as the bad D127, do additional check by I2C */
		} else {
			uint32_t tmp;
			if (!dev_smtbty_i32Read(0, DEV_SMTBTY_REG_ChargingVoltage, &tmp)) {
				/* override the power source to AC-only */
				powerSource = 2;
				LOG_DBG("XXXX-02: board_smtbty_setProchotGate() override power source to AC-only");
			}
		}
	}

	if (1 == powerSource) {
		_s_chgPwrSavingFlag = true;

		/* step 01 - save charger settings */
		_s_chgPwrSavingFlag |= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control1, &_s_ctrl1);
		_s_chgPwrSavingFlag |= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control3, &_s_ctrl3);
		_s_chgPwrSavingFlag |= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_Control4, &_s_ctrl4);
		_s_chgPwrSavingFlag |= dev_isl9241_i32Read(CHGID, DEV_ISL9241_REG_ACOKReference, &_s_ACOK_Ref);

		/* step 02 - force charger low power */
		/* Assert Disable IMON bit5 but disable PSYS */
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control1, cbit(5), cbit(5) | cbit(3));
		/* Clear ADC active only if adapter is plugged in and charging enabled bit0 */
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control3, 0, cbit(0));
		/* Assert Disable GP Comparator for battery only mode bit12 */
		dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control4, cbit(12), cbit(12));
		/* CHG_THRESHOLD = 0V */
		dev_isl9241_ACOKReference(CHGID, 0);

	} else {
		_s_chgPwrSavingFlag = false;
	}
}

/**
 * @brief charger power saving resume when exit S0i3
 */
void board_smtbty_chgPwrSavingS0i3Exit(void)
{
	if (_s_chgPwrSavingFlag) {
		dev_isl9241_i32Write(CHGID, DEV_ISL9241_REG_Control1, _s_ctrl1);
		dev_isl9241_i32Write(CHGID, DEV_ISL9241_REG_Control3, _s_ctrl3);
		dev_isl9241_i32Write(CHGID, DEV_ISL9241_REG_Control4, _s_ctrl4);
		dev_isl9241_i32Write(CHGID, DEV_ISL9241_REG_ACOKReference, _s_ACOK_Ref);

		dev_isl9241_setProchot();
		_s_chgPwrSavingFlag = false;
	}
}

