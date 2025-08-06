/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __APP_FANCTRL_H__
#define __APP_FANCTRL_H__

#include <errno.h>
#include <kernel.h>
#include <zephyr.h>
#include <device.h>
#include <logging/log.h>
#include <assert.h>

#define FAN_CTRL_HEADER_NAME_LENGTH             	         (7u)
#define FAN_COMMON_CURVE_PROFILE_LEVEL_ITEM_NUM            (10u)
#define FAN_CPU_CURVE_PROFILE_NUM   				               (3u)
#define FAN_CPU_CURVE_PROFILE_LEVEL_ITEM_NUM               (10u)
#define FAN_CONVERT_TARGETRPM_TO_TARGETCNT(val, mini, max, rang) (((val) >= ((max) - (mini))) ? (rang) : (((val)*(rang))/((max) - (mini))))
#define FAN_ABS(a, b) ((a) >= (b) ? ((a) - (b)) : ((b) - (a)))
#define FAN_CTRL_PROFILE_MANUAL_WITH_OFFSET_NUMBER   	     (5u)
#define FAN_CTRL_PROFILE_MANUAL_WITH_CURVE_OFFSET_NUMBER   (20u)
#define FAN_CTRL_PROC_TIMEOUT_MS                           (1000u)
#define FAN_CTRL_DUMP_CALIBRATION_DATA_SCALE 		 	         (5u)
#define FAN_CTRL_DUMP_CALIBRATION_DATA_PENDING_COUNT 	     (3u)
#define FAN_CTRL_OVERRIDE_PERCENTAGE_SCALE 		 	   	       (100u)
#define FAN_CTRL_OVERRIDE_SPEED_ENABLE_MASK                (0x80u)
#define FAN_CTRL_OVERRIDE_SPEED_VALID_MASK                 (0x7Fu)
#define FAN_CTRL_CALIBRATION_NODEBUG                       (1)

typedef enum
{
	eFAN_MODULE_CPU_FAN1 = (0u),
	eFAN_MODULE_NUMBER_MAX,
}fanCtrlModuleList_t;

typedef enum
{
	eFAN_CURVE_PROFILE_SLIENCE  = (0u),
	eFAN_CURVE_PROFILE_NORMAL,
	eFAN_CURVE_PROFILE_PERFORMANCE,
	eFAN_CURVE_PROFILE_BIOS_OVERRIDE,
	eFAN_CURVE_PROFILE_TEST,
	eFAN_CURVE_PROFILE_MAX_NUMBER,
}fanProfileCurveListType_t;

typedef enum
{
	eFAN_RPM_PWM  = (0u),
	eFAN_PWM,
	eFAN_PWM_TACH,
	eFAN_TYPE_MAX_NUMBER,
}fanType_t;

typedef enum
{
	eFAN_PROFILE_CPU  = (0u),
	eFAN_PROFILE_COMMON,
}fanProfileType_t;

typedef struct
{
	uint8_t hypothesis;
	uint8_t tempLevel;
	uint16_t targetSpeed;
}fanThermalSpeedTable_t;

typedef enum
{
	eFAN_RPM_NO_CONTROL = (0u),
	eFAN_RPM_MANUAL_WITH_OFFSET_CONTROL,
	eFAN_RPM_MANUAL_WITH_CURVE_MAP_CONTROL,
	eFAN_RPM_PID_CONTROL,
}fanRpmControlType_t;

typedef struct
{
	uint8_t length;
	struct MaloffsetList
	{
		int tolerance;
		int offset;
	} curveOffset[FAN_CTRL_PROFILE_MANUAL_WITH_OFFSET_NUMBER];
}fanMalOffsetType_t;

typedef struct
{
	uint8_t scale;
	uint8_t length;
	struct MalCurveList
	{
		uint16_t setSpeed;     // setSpeed
		uint16_t expectSpeed;  // expect target
	} curveMap[FAN_CTRL_PROFILE_MANUAL_WITH_CURVE_OFFSET_NUMBER];
}fanMalCurveType_t;

typedef struct
{
	int target;
	int actual;
	int err;
	int err_next;
	int err_last;
	float kp;
	float ki;
	float kd;
}fanPidType_t;

typedef struct{
	fanMalOffsetType_t malOffset;
	fanMalCurveType_t MalCurve;
	fanPidType_t PidCurve;
}fanClosedFeadbackProfile_t;

typedef struct
{
	fanProfileType_t type;
	uint8_t profileNumber;
	fanThermalSpeedTable_t *pTable;
	uint16_t miniSpeed;
	uint16_t maxSpeed;
	fanRpmControlType_t TachCtrlType;
	const fanClosedFeadbackProfile_t *pClosedFeadbackProfile;
}fanProfile_t;

typedef struct fanHeader
{
	const struct fanHeader *pNext;
	uint8_t logicId;
	uint8_t pwmChannel;
	uint8_t tachChannel;
	uint8_t name[FAN_CTRL_HEADER_NAME_LENGTH];
	bool isInit;
	bool isDisable;
	fanType_t type;
}fanHeader_t;

typedef struct
{
	fanHeader_t header;
	fanProfile_t profile;
	uint8_t overrideTemp;
	uint16_t overrideTargetSpeed;
	uint8_t overridePercentage;
	uint8_t (*pfInit)(uint8_t, uint8_t);
	uint8_t (*pfSetSpeed)(uint8_t, uint16_t);
	uint16_t (*pfGetSpeed)(uint8_t);
	uint16_t (*pfReadTemp)(void);
}fanCtrlConfigurationInit_t;

typedef struct
{
	fanHeader_t header;
	fanProfile_t profile;
	uint8_t overrideTemp;
	uint16_t overrideTargetSpeed;
	uint8_t overridePercentage;
	uint8_t (*pfInit)(uint8_t, uint8_t);
	uint16_t (*pfGetSpeed)(uint8_t);
	uint8_t (*pfSetSpeed)(uint8_t, uint16_t);
	uint16_t (*pfReadTemp)(void);
	uint16_t reportInputTemp;
	uint16_t reporTargetRpm;
	uint16_t reporCalculatedRpm;
	uint16_t reportRealRpm;
}fanCtrlModuleContext_t;

typedef struct
{
	fanHeader_t *pManagerHeader;
	fanCtrlModuleContext_t fanCtrlModuleContext[eFAN_MODULE_NUMBER_MAX];
}fanCtrlSystemContext_t;

#pragma pack(push, 1)

enum fanAcpiCmdId
{
	eFAN_CTRL_ACPI_COMMONDATA_WRITE_COMMANID = (0x0u),
	eFAN_CTRL_ACPI_TABLE_WRITE_COMMANID,
};

#define FAN_CTRL_ACPI_FLEXIBLE_DATA_LENGTH__MAX      	(9u)

typedef struct                                 	/* 11 - Byte [0:11] */
{
	uint8_t commandId;						   	/* 0 - Byte [0] 	| indicate the flexible buffer category   */
	uint8_t instanceId;                        	/* 1 - Byte [1] 	| which fan selected   */

    union fanCtrlAcpiDataFlexible
	{
		uint8_t rawData[FAN_CTRL_ACPI_FLEXIBLE_DATA_LENGTH__MAX]; /* 9 - Byte [2:10]: original array data */
		struct fanCtrlAcpiCommonDataRead
		{
			uint8_t isDisabled;       			/* 1 - Byte [2]    	| Is this fan disabled */
			uint16_t maxSpeed;        			/* 2 - Byte [3:4]  	| Current fan maxSpeed*/
			uint8_t profileNumber;    			/* 1 - Byte [5]    	| The profile number that define which table is using */
			uint8_t temperature;      			/* 1 - Byte [6]    	| Current temperature */
			uint16_t targetSpeed;     			/* 2 - Byte [7:8]  	| Target Speed  */
			uint16_t readSpeed;       			/* 2 - Byte [9:10] 	| Read the RPM */
		} commonRead; 						    /* 9 - Byte [2:10] 	| EC report the Fan status to Host */

		struct fanCtrlAcpiCommonDataWrite
		{
			uint16_t maxSpeed;        			/* 2 - Byte [2:3]  	| Set maximum speed */
			uint8_t overrideTemp;          		/* 1 - Byte [4]     | Set a fixed theraml value to override system thermal. if it's not zero */
			uint16_t overrideTargetSpeed;  		/* 2 - Byte [5:6]   | Set a fixed fan speed to override system speed. if it's not zero */
			uint8_t profileNumber;          	/* 1 - Byte [7]     | Set a profile number that define which table is using */
			uint8_t	overridePercentage;			/* 1 - Byte [8]     | Set a fixed fan speed base on max speed percentage to override system speed. if it's not zero */
		} commonWrite;						    /* 7 - Byte [2:8]   | Host override several configuration to EC */

		struct fanCtrlAcpiTableDataWrite
		{
			uint8_t profileNumber;          	/* 1 - Byte [2]     | Select a profile number */
			uint8_t frame;						/* 1 - Byte [3]     | The frame of speed table */
			struct fanTable
			{
				uint8_t hypothesis;     		/* 1 - Byte [4]   	| The hypothesis in the table */
				uint8_t tempLevel;      		/* 1 - Byte [5] 	| The temperature level in the table */
				uint16_t targetSpeed;   		/* 2 - Byte [6:7]   | The fan speed in the table */
			} table;
		} tableWrite;							/* 6 - Byte [2:7] 	| Host override several table to EC */

	} flexible;
}fanCtrlAcpiData_t;
#pragma pack(pop)

//#define _STATIC_ASSERT(condition, name)  typedef char name[(condition) ? 1 : -1]
//_STATIC_ASSERT(sizeof(union fanCtrlAcpiDataFlexible == FAN_CTRL_ACPI_FLEXIBLE_DATA_LENGTH__MAX), "union fanCtrlAcpiDataFlexible length does not match FAN_CTRL_ACPI_FLEXIBLE_DATA_LENGTH__MAX");

void fanctrl_thread(void *p1, void *p2, void *p3);
void app_fwSt_fanDebug_Handler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data);

#endif // end of __APP_FANCTRL_H__

