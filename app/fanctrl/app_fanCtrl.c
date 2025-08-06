/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "app_fanCtrl.h"
#include "app_pseq.h"
#include "f_fanImplt.h"

LOG_MODULE_REGISTER(fanctrl, CONFIG_FANCTRL_LOG_LEVEL);

#define LOG_FAN    1
#define LOG_ENABLE 1

#if (LOG_FAN && LOG_ENABLE)
#define LOGFAN(frmt, ...)             LOG_INF(frmt, ##__VA_ARGS__)
#else
#define LOGFAN(frmt, ...)             while(0){}
#endif

#define _GET_INT_FROM_U16(x)   (((x) >> 8) & 0xFF)
#define _GET_DEC_FROM_U16(x)   (((uint32_t)(x) & 0x00000000FFul) *  391 / 100)

static k_tid_t g_u8fanCtrlTskId;
static struct k_timer g_u8fanCtrlTimerId;

/* variables shared with fan control */
extern uint16_t _s_u16pcbTmp, _s_u16pcbTmpQ1 /* Q87 */, _s_u16pcbTmpQ2	/* Q47 */;
extern uint16_t _s_u16dieTmp;
extern uint16_t _s_u16evalSensor;

static fanCtrlSystemContext_t g_fanCtrlContext;

static uint16_t fanCtrlReadTheramlVal(void);
static uint16_t fanCtrlCalculatedTargetSpeedFromSpeedTable(fanThermalSpeedTable_t *pSpeedTable, uint16_t previousTemp,uint16_t temp);
static uint16_t IfanCtrlTempGet(fanCtrlModuleContext_t *pModuleContext);
static uint8_t IfanCtrlTargetSpeedSet(fanCtrlModuleContext_t *pModuleContext, uint16_t targetSpeed);
static uint16_t IfanCtrlTargetSpeedClosedFeedbackCalculate(fanProfile_t *pProfile, uint16_t inputRpm, uint16_t targetRpm);
static uint16_t IfanCtrlRpmGet(fanCtrlModuleContext_t *pModuleContext);

static fanThermalSpeedTable_t s_fanCpuCurveProfileInit[eFAN_CURVE_PROFILE_MAX_NUMBER][FAN_CPU_CURVE_PROFILE_LEVEL_ITEM_NUM] = {
	[eFAN_CURVE_PROFILE_SLIENCE] =
	{
		{10, 25, 2500},
		{2, 45, 2500},
		{2, 65, 2500},
		{2, 95, 2500},
		{2, 105, 2600},
		{2, 115, 2600},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
	},

	[eFAN_CURVE_PROFILE_NORMAL] =
	{
		{10, 25, 2500},
		{2, 45, 2500},
		{2, 65, 2500},
		{2, 95, 2500},
		{2, 105, 2600},
		{2, 115, 2600},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
	},

	[eFAN_CURVE_PROFILE_PERFORMANCE] =
	{
		{10, 25, 2600},
		{5, 45, 2600},
		{5, 65, 2600},
		{5, 85, 2600},
		{5, 105, 2600},
		{5, 115, 2600},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
		{0, 0, 0},
	},

	[eFAN_CURVE_PROFILE_BIOS_OVERRIDE] =
	{
		{2, 35, 2000},
		{2, 40, 2400},
		{2, 45, 2800},
		{2, 50, 3200},
		{2, 55, 3600},
		{2, 60, 4000},
		{2, 65, 4500},
		{2, 70, 5000},
		{2, 75, 6000},
		{0, 0, 0},
	},

	[eFAN_CURVE_PROFILE_TEST] =
	{
		{2, 35, 500},
		{2, 40, 600},
		{2, 45, 800},
		{2, 50, 1000},
		{2, 55, 1300},
		{2, 60, 1600},
		{2, 65, 1900},
		{2, 70, 2500},
		{2, 75, 2600},
		{0, 0, 0},
	},
};

const static fanClosedFeadbackProfile_t s_fanCtrlClosedFeeadbackProfileInit[eFAN_MODULE_NUMBER_MAX] =
{
	[eFAN_MODULE_CPU_FAN1] =
	{
		.malOffset =
		{
			.length = FAN_CTRL_PROFILE_MANUAL_WITH_OFFSET_NUMBER,
			.curveOffset =
			{
				{200, 120},
				{400, 240},
				{600, 360},
				{800, 480},
				{1000, 600},
			}
		},
		.MalCurve =
		{
			.scale = 10,
			.length = FAN_CTRL_PROFILE_MANUAL_WITH_CURVE_OFFSET_NUMBER,
			.curveMap =
			{
				{13, 52},
				{26, 70},
				{39, 87},
				{52, 103},
				{65, 120},
				{78, 136},
				{91, 150},
				{104, 158},
				{117, 170},
				{130, 182},
				{143, 193},
				{156, 204},
				{169, 215},
				{182, 226},
				{195, 237},
				{208, 247},
				{221, 255},
				{234, 263},
				{247, 264},
				{260, 266},
			},
		},
		.PidCurve =
		{
			.target = 0,
			.actual = 0,
			.err = 0,
			.err_next = 0,
			.err_last = 0,
			.kp = 1.1,
			.ki = 0.1,
			.kd = 0.2,
		},
	},
};

const static fanCtrlConfigurationInit_t s_fanCtrlConfigurationInit[eFAN_MODULE_NUMBER_MAX] =
{
	[eFAN_MODULE_CPU_FAN1] =
	{
		.header =
		{
			.pNext = NULL,
			.logicId = 1,
			.pwmChannel = ePWM_CH8,
			.tachChannel = eTACH_CH0,
			.name = "SockFan",
			.type = eFAN_PWM_TACH,
			.isInit = false,
			.isDisable = false,
		},
		.profile =
		{
			.type = eFAN_PROFILE_CPU,
			.profileNumber = eFAN_CURVE_PROFILE_BIOS_OVERRIDE,
			.pTable = &s_fanCpuCurveProfileInit[0][0],
			.miniSpeed = 1000,
			.maxSpeed = 6000,
			.TachCtrlType = eFAN_RPM_NO_CONTROL,
			.pClosedFeadbackProfile = &s_fanCtrlClosedFeeadbackProfileInit[eFAN_MODULE_CPU_FAN1],
		},
		.overrideTemp = 0,
		.overrideTargetSpeed = 0,
		.overridePercentage = 0,
		.pfInit = fanPwmTachinit,
		.pfSetSpeed = fanPwmSpeedSet,
		.pfGetSpeed = fanPwmTachGet_rpm,
		.pfReadTemp = fanCtrlReadTheramlVal,
	},

};

static fanHeader_t *fanCtrlManagerHeaderGet(void)
{
	return (fanHeader_t*)g_fanCtrlContext.pManagerHeader;
}

void fanCtrlModuleInit(fanCtrlSystemContext_t *pSystemContext, fanCtrlModuleContext_t *pModuleContext, const fanCtrlConfigurationInit_t *pConfgInit)
{
	if ((pSystemContext == NULL) || (pModuleContext == NULL) || (pConfgInit == NULL))
	{
		return ;
	}

	pModuleContext->header = pConfgInit->header;
	pModuleContext->header.pNext = pSystemContext->pManagerHeader;
	pSystemContext->pManagerHeader = &pModuleContext->header;

	pModuleContext->profile = pConfgInit->profile;
	pModuleContext->overrideTemp = pConfgInit->overrideTemp;
	pModuleContext->overrideTargetSpeed = pConfgInit->overrideTargetSpeed;
	pModuleContext->overridePercentage = pConfgInit->overridePercentage;
	pModuleContext->pfInit =  pConfgInit->pfInit;
	pModuleContext->pfGetSpeed =  pConfgInit->pfGetSpeed;
	pModuleContext->pfSetSpeed =  pConfgInit->pfSetSpeed;
	pModuleContext->pfReadTemp =  pConfgInit->pfReadTemp;

	if ((pModuleContext->pfInit != NULL) && (!pModuleContext->header.isDisable))
	{
		if (pModuleContext->pfInit(pModuleContext->header.pwmChannel, pModuleContext->header.tachChannel))
		{
			pModuleContext->header.isInit = false;
		}
		else
		{
			pModuleContext->header.isInit = true;
		}
	}
}

void fanCtrlSystemInit(void)
{
	uint8_t i = 0;

	for (i = 0; i < eFAN_MODULE_NUMBER_MAX; i++)
	{
		fanCtrlModuleInit(&g_fanCtrlContext, &g_fanCtrlContext.fanCtrlModuleContext[i], &s_fanCtrlConfigurationInit[i]);
	}
}

static void fan_timer_callback (struct k_timer *timer)
{
	static uint8_t _s_delay = 0;
	if (app_pseq_systemState() == SYSTEM_S0_STATE)
	{
		k_thread_resume(g_u8fanCtrlTskId);
		_s_delay = 3;
	}
	else if (_s_delay)
	{
		k_thread_resume(g_u8fanCtrlTskId);
		_s_delay --;
	}
	else
	{
		/* Clear the buffer temp */
		_s_u16pcbTmp = 0;
		_s_u16pcbTmpQ1 = 0;
		_s_u16pcbTmpQ2 = 0;
		_s_u16dieTmp = 0;
		_s_u16evalSensor = 0;
	}
}

bool app_fanCtrlInit( void )
{
	fanCtrlSystemInit();

	g_u8fanCtrlTskId = k_current_get();
	k_timer_init(&g_u8fanCtrlTimerId, fan_timer_callback, NULL);
	k_timer_start(&g_u8fanCtrlTimerId, K_MSEC(FAN_CTRL_PROC_TIMEOUT_MS), K_MSEC(FAN_CTRL_PROC_TIMEOUT_MS));

	return 1;
}

static uint16_t fanCtrlReadTheramlVal(void)
{
	uint16_t reportVal = 0;

	if (SYSTEM_S0_STATE != app_pseq_systemState())
	{
		return 0;
	}

	if (reportVal < _s_u16dieTmp)
	{
		reportVal = _s_u16dieTmp;
	}

	if (reportVal < _s_u16pcbTmp)
	{
		reportVal = _s_u16pcbTmp;
	}

	if (reportVal < _s_u16pcbTmpQ1)
	{
		reportVal = _s_u16pcbTmpQ1;
	}

	if (reportVal < _s_u16pcbTmpQ2)
	{
		reportVal = _s_u16pcbTmpQ2;
	}

	if (reportVal < _s_u16evalSensor)
	{
		reportVal = _s_u16evalSensor;
	}

	if (reportVal == 0)
		return 80;
	else
		return ((reportVal) >> 8);
}

static uint16_t fanCtrlCalculatedTargetSpeedFromSpeedTable(fanThermalSpeedTable_t *pSpeedTable, uint16_t previousTemp,uint16_t temp)
{
	uint8_t i = 0;
	int find = -1;
	uint8_t size = 0;
	uint16_t calTargetSpeed = 0;
	uint16_t speedLow = 0;
	uint16_t speedHigh  = 0;
	uint16_t tempLow = 0;
	uint16_t tempHigh  = 0;

	while ((pSpeedTable[size].tempLevel != 0) && (size < FAN_COMMON_CURVE_PROFILE_LEVEL_ITEM_NUM))
	{
		size++;
	}

	if (temp < pSpeedTable[0].tempLevel)
	{
		calTargetSpeed = 0;
	}
	else if (temp >= pSpeedTable[size-1].tempLevel)
	{
		calTargetSpeed = pSpeedTable[size-1].targetSpeed;
	}
	else
	{
		do
		{
			if ((i+1) >= size)
			{
				find = i;
				calTargetSpeed = pSpeedTable[i].targetSpeed;
			}
			else
			{
				if ((temp >= pSpeedTable[i].tempLevel) && (temp < pSpeedTable[i+1].tempLevel))
				{
					find = i;
					speedHigh = pSpeedTable[i+1].targetSpeed;
					speedLow = pSpeedTable[i].targetSpeed;
					tempHigh = pSpeedTable[i+1].tempLevel;
					tempLow = pSpeedTable[i].tempLevel;
					calTargetSpeed = ((speedHigh - speedLow)*(temp - tempLow))/(tempHigh - tempLow) + speedLow;
				}
			}

			i++;
		}while((i < size) && (find < 0));

	}

	return calTargetSpeed;
}

static uint16_t IfanCtrlTempGet(fanCtrlModuleContext_t *pModuleContext)
{
	if ((pModuleContext != NULL) && (pModuleContext->pfReadTemp != NULL))
	{
		return pModuleContext->pfReadTemp();
	}
	return 0;
}

static uint8_t IfanCtrlTargetSpeedSet(fanCtrlModuleContext_t *pModuleContext, uint16_t targetSpeed)
{
	uint16_t scale = 0;
	uint16_t speed;

	if (pModuleContext->header.type == eFAN_RPM_PWM)
	{
		scale = FAN_SETTING_REG_MASK;
	}
	else if ((pModuleContext->header.type == eFAN_PWM) || (pModuleContext->header.type == eFAN_PWM_TACH))
	{
		scale = FAN_PWM_DUTYCYCLE_PERCENTAGE_100;
	}
	else
	{
		return 0;
	}

    speed = FAN_CONVERT_TARGETRPM_TO_TARGETCNT(targetSpeed, 0x0, pModuleContext->profile.maxSpeed, scale);

	if ((pModuleContext != NULL) && (pModuleContext->pfSetSpeed != NULL))
	{
		return pModuleContext->pfSetSpeed(pModuleContext->header.pwmChannel, speed);
	}
	return 0;
}

static uint16_t IfanCtrlRpmGet(fanCtrlModuleContext_t *pModuleContext)
{
	uint16_t tachRpm = 0;
	uint8_t retry = 3;

	if ((pModuleContext != NULL) && (pModuleContext->pfGetSpeed != NULL))
	{
		if (pModuleContext->header.type == eFAN_PWM_TACH)
		{
			do
			{
				retry--;
				k_sleep(K_MSEC(20));
				tachRpm = pModuleContext->pfGetSpeed(pModuleContext->header.tachChannel);
			}
			while((tachRpm == 0) && (retry > 0));
		}
		else
		{
			tachRpm = pModuleContext->pfGetSpeed(pModuleContext->header.tachChannel);
		}
	}
	return tachRpm;
}

static uint16_t IfanCtrlTargetSpeedClosedFeedbackCalculate(fanProfile_t *pProfile, uint16_t inputRpm, uint16_t targetRpm)
{
	uint16_t calulatedRpm = 0;
	const fanClosedFeadbackProfile_t *pfeedbackProfile = pProfile->pClosedFeadbackProfile;
	uint16_t maxSpeed = pProfile->maxSpeed;
	uint16_t miniSpeed = pProfile->miniSpeed;
	uint8_t i = 0;


	if (pProfile->TachCtrlType == eFAN_RPM_NO_CONTROL)
	{
		calulatedRpm = targetRpm;
	}
	else if (pProfile->TachCtrlType == eFAN_RPM_MANUAL_WITH_OFFSET_CONTROL)
	{
		const fanMalOffsetType_t *pMalProfile = &pfeedbackProfile->malOffset;

		if ((FAN_ABS(inputRpm, targetRpm) <= pMalProfile->curveOffset->tolerance) || (targetRpm <= (pMalProfile->curveOffset->tolerance * 2)))
		{
			return targetRpm;
		}
		else
		{
		    i = pMalProfile->length;
			do
			{
				i--;

				if (inputRpm > (targetRpm + pMalProfile->curveOffset[i].tolerance))
				{
					calulatedRpm =  targetRpm - pMalProfile->curveOffset[i].offset;
				}
				else if (inputRpm < (targetRpm - pMalProfile->curveOffset[i].tolerance))
				{
					calulatedRpm = targetRpm + pMalProfile->curveOffset[i].offset;
				}
			}while((i > 0) && (calulatedRpm == 0));
		}
	}
	else if (pProfile->TachCtrlType == eFAN_RPM_MANUAL_WITH_CURVE_MAP_CONTROL)
	{
		i = 0;
		uint16_t expectLow = 0;
		uint16_t expectHigh = 0;
		uint16_t TargetLow = 0;
		uint16_t TargetHigh = 0;
		const fanMalCurveType_t *pMapCurve = &pfeedbackProfile->MalCurve;
		uint8_t scale = pMapCurve->scale;

		while(((i+1) < pMapCurve->length) && (expectLow == 0))
		{
			if ((targetRpm >= (pMapCurve->curveMap[i].expectSpeed * scale)) && (targetRpm < (pMapCurve->curveMap[i+1].expectSpeed * scale)))
			{
				expectLow = pMapCurve->curveMap[i].expectSpeed * scale;
				expectHigh = pMapCurve->curveMap[i+1].expectSpeed * scale;
				TargetLow = pMapCurve->curveMap[i].setSpeed * scale;
				TargetHigh = pMapCurve->curveMap[i+1].setSpeed * scale;
			}
			i++;
		}

		if (expectLow == 0)
		{
			if (targetRpm >= (pMapCurve->curveMap[i].expectSpeed * scale) && (targetRpm <= pProfile->maxSpeed))
			{
				calulatedRpm = targetRpm;
			}
			else if (targetRpm < (pMapCurve->curveMap[0].expectSpeed * scale))
			{
				calulatedRpm = targetRpm;
			}
		}
		else
		{
		    calulatedRpm = ((TargetHigh - TargetLow)*(targetRpm - expectLow))/(expectHigh - expectLow) + TargetLow;
		}
	}
	else if (pProfile->TachCtrlType == eFAN_RPM_PID_CONTROL)
	{
		int increment = 0;

		fanPidType_t  fanPid = pfeedbackProfile->PidCurve;

		fanPid.target = targetRpm;
		fanPid.actual = inputRpm;
		fanPid.err = fanPid.target - fanPid.actual;
		increment = (fanPid.kp * fanPid.err) + ((fanPid.ki*(fanPid.err - fanPid.err_next)) + (fanPid.kd * (fanPid.err - (2*fanPid.err_next) + fanPid.err_last)));
		fanPid.actual += increment;
		fanPid.err_last = fanPid.err_next;
		fanPid.err_next = fanPid.err;

		calulatedRpm = fanPid.actual;
	}
	else
	{
		calulatedRpm = 0;
	}

	if (calulatedRpm > maxSpeed)
	{
		calulatedRpm = maxSpeed;
	}
	else if (calulatedRpm < miniSpeed)
	{
		calulatedRpm = miniSpeed;
	}

	return calulatedRpm;
}

void fanCtrlDumpTheCalibrationData(fanCtrlSystemContext_t *pfanCtrlContext)
{
	const fanHeader_t *pCurItemHeader = (fanHeader_t*)pfanCtrlContext->pManagerHeader;
	fanCtrlModuleContext_t *pCurItemModuleContext = NULL;
	static uint8_t pending = 0;

	#if (LOG_FAN && LOG_ENABLE)
		LOGFAN("Fan calibration start");
	#endif

	pending++;

	if (pending >= FAN_CTRL_DUMP_CALIBRATION_DATA_PENDING_COUNT)
	{
		pending = 0;

		while (pCurItemHeader != NULL)
		{
			if ((pCurItemHeader->isInit) && (!pCurItemHeader->isDisable))
			{
				if ((pCurItemHeader->type == eFAN_RPM_PWM) || (pCurItemHeader->type == eFAN_PWM) || (pCurItemHeader->type == eFAN_PWM_TACH))
				{
					pCurItemModuleContext = (fanCtrlModuleContext_t*)pCurItemHeader;

					 if ((pCurItemModuleContext->overrideTargetSpeed & FAN_CTRL_OVERRIDE_SPEED_VALID_MASK) <= FAN_CTRL_OVERRIDE_PERCENTAGE_SCALE)
					 {
					 	pCurItemModuleContext->overridePercentage = ((FAN_CTRL_DUMP_CALIBRATION_DATA_SCALE + pCurItemModuleContext->overridePercentage) & FAN_CTRL_OVERRIDE_SPEED_VALID_MASK);
						pCurItemModuleContext->overridePercentage |= FAN_CTRL_OVERRIDE_SPEED_ENABLE_MASK;
					 }

					pCurItemHeader = pCurItemHeader->pNext;
				}
			}
		}
	}
}

void fanCtrlEvaluateProcess(fanCtrlSystemContext_t *pfanCtrlContext)
{
	if (pfanCtrlContext != NULL)
	{
		uint8_t profileNumber = 0;
		fanThermalSpeedTable_t *pSpeedTable = NULL;
		uint16_t inputTemp = 0;
		uint16_t previousTemp = 0;
		uint16_t previousTargetSpeed = 0;
		uint16_t previousCalculatedRpm = 0;
		uint32_t targetSpeed = 0;
		uint16_t readSpeed = 0;
		uint16_t calculatedRpm = 0;

		fanCtrlModuleContext_t *pCurItemModuleContext = NULL;
		const fanHeader_t *pCurItemHeader = (fanHeader_t*)pfanCtrlContext->pManagerHeader;

		while (pCurItemHeader != NULL)
		{
			if ((pCurItemHeader->isInit) && (!pCurItemHeader->isDisable))
			{
				if ((pCurItemHeader->type == eFAN_RPM_PWM) || (pCurItemHeader->type == eFAN_PWM) || (pCurItemHeader->type == eFAN_PWM_TACH))
				{
					pCurItemModuleContext = (fanCtrlModuleContext_t*)pCurItemHeader;

					profileNumber =  pCurItemModuleContext->profile.profileNumber;
	 				pSpeedTable =  &pCurItemModuleContext->profile.pTable[profileNumber*FAN_COMMON_CURVE_PROFILE_LEVEL_ITEM_NUM];
	 				previousTemp = pCurItemModuleContext->reportInputTemp;
					previousTargetSpeed = pCurItemModuleContext->reporTargetRpm;
					previousCalculatedRpm = pCurItemModuleContext->reporCalculatedRpm;

					if (pCurItemModuleContext->overrideTemp > 0)
					{
						inputTemp = pCurItemModuleContext->overrideTemp;
					}
					else
					{
						inputTemp = IfanCtrlTempGet(pCurItemModuleContext);
					}

					if (pCurItemModuleContext->overrideTargetSpeed > 0)
					{
						targetSpeed = pCurItemModuleContext->overrideTargetSpeed;
					}
					else if (pCurItemModuleContext->overridePercentage > 0)
					{
						targetSpeed = ((pCurItemModuleContext->overridePercentage & FAN_CTRL_OVERRIDE_SPEED_VALID_MASK) * pCurItemModuleContext->profile.maxSpeed) / FAN_CTRL_OVERRIDE_PERCENTAGE_SCALE;
					}
					else
					{
						targetSpeed = fanCtrlCalculatedTargetSpeedFromSpeedTable(pSpeedTable, previousTemp, inputTemp);
					}

					if (previousTargetSpeed !=0)
					{
						readSpeed = IfanCtrlRpmGet(pCurItemModuleContext);
					}
					else
					{
						readSpeed = 0;
					}

					/* ignore the first RPM */
					if (readSpeed != 0)
					{
						calculatedRpm = IfanCtrlTargetSpeedClosedFeedbackCalculate(&pCurItemModuleContext->profile, readSpeed, targetSpeed);
					}
					else
					{
						calculatedRpm = targetSpeed;
					}

					if (previousCalculatedRpm != calculatedRpm)
					{
						IfanCtrlTargetSpeedSet(pCurItemModuleContext, calculatedRpm);
					}

					if (calculatedRpm > 0)
					{
						k_sleep(K_MSEC(100));
						readSpeed = IfanCtrlRpmGet(pCurItemModuleContext);
					}
					else
					{
						readSpeed = 0;
					}

					pCurItemModuleContext->reportInputTemp = inputTemp;
					pCurItemModuleContext->reporTargetRpm = targetSpeed;
					pCurItemModuleContext->reporCalculatedRpm = calculatedRpm;
					pCurItemModuleContext->reportRealRpm = readSpeed;
				}
				else
				{
					#if (LOG_FAN && LOG_ENABLE)
						LOGFAN("Fan %d category does not support", pCurItemHeader->logicId);
					#endif
				}
				#if (LOG_FAN && LOG_ENABLE)
					LOGFAN("Fan %d: inputTemp: %d targetRpm %d CalculatedRpm %d reportRealRpm %d", pCurItemHeader->logicId, inputTemp, targetSpeed, calculatedRpm, readSpeed);
				#endif

			}
			else
			{
				#if (LOG_FAN && LOG_ENABLE)
					LOGFAN("Fan %d is disable", pCurItemHeader->logicId);
				#endif
			}
			pCurItemHeader = pCurItemHeader->pNext;
		}
	}
}

void fanctrl_thread(void *p1, void *p2, void *p3)
{
	app_fanCtrlInit();

	while(1)
	{
	//#ifndef FAN_CTRL_CALIBRATION_NODEBUG
		//fanCtrlDumpTheCalibrationData(&g_fanCtrlContext);
	//#endif
		fanCtrlEvaluateProcess(&g_fanCtrlContext);

		k_thread_suspend(g_u8fanCtrlTskId);
	}
}

void app_fwSt_fanDebug_Handler(uint8_t isRead, uint8_t ui8Idx, uint8_t *pui8Data)
{
	uint8_t position;
	static fanCtrlAcpiData_t s_fanCtrlData;
	fanCtrlModuleContext_t *pCurItemModuleContext = NULL;
	struct fanCtrlAcpiCommonDataRead *pCommonRead = &s_fanCtrlData.flexible.commonRead;
	struct fanCtrlAcpiCommonDataWrite *pCommonWrite = &s_fanCtrlData.flexible.commonWrite;
	struct fanCtrlAcpiTableDataWrite *pTableWrite = &s_fanCtrlData.flexible.tableWrite;

	const fanHeader_t *pCurItemHeader = (fanHeader_t*)fanCtrlManagerHeaderGet();

	if (ui8Idx >= (FAN_CTRL_ACPI_FLEXIBLE_DATA_LENGTH__MAX + 2))
	{
		return ;
	}

	if (isRead)
	{
		if (ui8Idx == 0)
		{
			memset(&s_fanCtrlData, 0x0, sizeof(fanCtrlAcpiData_t));
			s_fanCtrlData.commandId = *pui8Data;
		}
		else if (ui8Idx == 1)
		{
			s_fanCtrlData.instanceId = *pui8Data;

			while (pCurItemHeader != NULL)
			{
				if (pCurItemHeader->logicId == s_fanCtrlData.instanceId)
				{
					if ((pCurItemHeader->type == eFAN_RPM_PWM) || (pCurItemHeader->type == eFAN_PWM) || (pCurItemHeader->type == eFAN_PWM_TACH))
					{
						pCurItemModuleContext = (fanCtrlModuleContext_t*)pCurItemHeader;

						pCommonRead->isDisabled = (((pCurItemModuleContext->header.isInit != 0) && (pCurItemModuleContext->header.isDisable == 0)) ? 1 : 0);
						pCommonRead->maxSpeed = pCurItemModuleContext->profile.maxSpeed;
						pCommonRead->profileNumber = pCurItemModuleContext->profile.profileNumber;
						pCommonRead->temperature = pCurItemModuleContext->reportInputTemp;
						pCommonRead->targetSpeed = pCurItemModuleContext->reporTargetRpm;
						pCommonRead->readSpeed = pCurItemModuleContext->reportRealRpm;
					}
				}

				pCurItemHeader = pCurItemHeader->pNext;
			}

		}
		else if (ui8Idx < sizeof(struct fanCtrlAcpiCommonDataRead))
		{
			*pui8Data = s_fanCtrlData.flexible.rawData[ui8Idx - 2];
		}
	}
	else
	{
		if (ui8Idx == 0)
		{
			memset(&s_fanCtrlData, 0x0, sizeof(fanCtrlAcpiData_t));
			s_fanCtrlData.commandId = *pui8Data;
		}
		else if (ui8Idx == 1)
		{
			s_fanCtrlData.instanceId = *pui8Data;
		}
		else
		{
			s_fanCtrlData.flexible.rawData[ui8Idx - 2] = *pui8Data;

			if (s_fanCtrlData.commandId == eFAN_CTRL_ACPI_COMMONDATA_WRITE_COMMANID && ((ui8Idx - 2) == (sizeof(struct fanCtrlAcpiCommonDataWrite) -1)))
			{
				while (pCurItemHeader != NULL)
				{
					if (pCurItemHeader->logicId == s_fanCtrlData.instanceId)
					{
						if ((pCurItemHeader->type == eFAN_RPM_PWM) || (pCurItemHeader->type == eFAN_PWM) || (pCurItemHeader->type == eFAN_PWM_TACH))
						{
							pCurItemModuleContext = (fanCtrlModuleContext_t*)pCurItemHeader;

							pCurItemModuleContext->profile.maxSpeed = pCommonWrite->maxSpeed;
							pCurItemModuleContext->overrideTemp = pCommonWrite->overrideTemp;
							pCurItemModuleContext->overrideTargetSpeed = pCommonWrite->overrideTargetSpeed;
							if (pCommonWrite->overridePercentage > 0)
							{
								pCurItemModuleContext->overridePercentage = (uint8_t)((pCommonWrite->overridePercentage & FAN_CTRL_OVERRIDE_SPEED_VALID_MASK) | FAN_CTRL_OVERRIDE_SPEED_ENABLE_MASK);
							}
							else
							{
								pCurItemModuleContext->overridePercentage = 0x0u;
							}

							pCurItemModuleContext->profile.profileNumber = pCommonWrite->profileNumber;
						}
					}

					pCurItemHeader = pCurItemHeader->pNext;
				}

			}
			else if (s_fanCtrlData.commandId == eFAN_CTRL_ACPI_TABLE_WRITE_COMMANID && ((ui8Idx - 2) == (sizeof(struct fanCtrlAcpiTableDataWrite) -1)))
			{
				while (pCurItemHeader != NULL)
				{
					if (pCurItemHeader->logicId == s_fanCtrlData.instanceId)
					{
						if ((pCurItemHeader->type == eFAN_RPM_PWM) || (pCurItemHeader->type == eFAN_PWM) || (pCurItemHeader->type == eFAN_PWM_TACH))
						{
							pCurItemModuleContext = (fanCtrlModuleContext_t*)pCurItemHeader;

							position =  (FAN_CPU_CURVE_PROFILE_LEVEL_ITEM_NUM * pTableWrite->profileNumber) + (pTableWrite->frame * sizeof(struct fanTable));

							memcpy(&pCurItemModuleContext->profile.pTable[position], &pTableWrite->table , (sizeof(struct fanTable)));
						}
					}

					pCurItemHeader = pCurItemHeader->pNext;
				}

			}
		}
	}
	return ;
}

