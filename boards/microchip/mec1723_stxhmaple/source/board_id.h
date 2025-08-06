/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __BOARD_H__
#define __BOARD_H__


#include <stdint.h>
#include <stdbool.h>
#include <device.h>

/* board id */
uint8_t brdId( void );
/* Cfg */
uint32_t brdCfg(void);
/* SKU */
uint8_t brdSku( void );
/* Hardware version */
uint8_t brdRev( void );
/* Special rework, where bitNum is zero-based bit index, return either 1 or 0 */
uint8_t brdSR(uint8_t bitNum);
/* is the board id for PEO */
bool brdId_isPEO(void);
/* is the board id for 120W */
bool brdId_is120W();
/* is the board id for 55W  */
bool brdId_is55W();
/**
 * ID assignment (Updated on 7/27/2023)
 *
 * 0  - Maple TV (RevA)
 * 1  - Maple RevB+
 * 2  - Maple DAP
 *
 * SKUs:
 *
 *  D955 Maple
 *    01 PCBA: Maple Rev A, FP11 No APU 120W Max, LPDDR5x No Pop
 *    02 PCBA: Maple Rev B, FP11 No APU 120W Max, LPDDR5x No Pop
 *    03 PCBA: Maple Rev B, FP11 DM 120W Max, LPDDR5x No Pop
 *    04 PCBA: Maple Rev B, FP11 DM 35W Max, LPDDR5x No Pop
 *    05 PCBA: Maple SLT Rev A, FP11 No APU, 120W Max, LPDDR5x No Pop
 *    06 PCBA: Maple Rev B, FP11 No APU 120W Max, LPDDR5x No Pop, EC module header (for limited team)
 *
 *  D956  Maple DAP
 *    01  PCBA: Maple DAP Rev A, FP11 No APU 120W Max, LPDDR5x No Pop
 *    02  PCBA: Maple DAP Rev A, FP11 DM 120W Max, LPDDR5x No Pop
 *    03  PCBA: Maple DAP Rev A, FP11 DM 35W Max, LPDDR5x No Pop
 */

#define BRDID_isTV                  (0)
#define BRDID_isMapleDAP            (2 == brdId())
#define BRDID_isREVA                (0)
#define BRDID_isREVB_UU             (1)
#define BRDID_isDAP                 (BRDID_isMapleDAP)
#define BRDID_isMaple               (1 == brdId()     || \
                                     0x0E == brdId()  || \
									 BRDID_isMapleDAP )

#define BRDID_isPEO                 (brdId_isPEO())
#define BRDID_is120W                (brdId_is120W()) // True indicates the board is 120W
#define BRDID_is55W                 (brdId_is55W())     

/*
 * Platform Configuration
 */
#define CFG_OPS_PD0                   (0)
#define CFG_MSK_PD0                   (0x03)
#define CFG_OPN_PD0_TPS65994BF        (0x01)
#define CFG_OPN_PD0_CCG8DF            (0x02)
#define CFG_OPN_PD0_IT8857            (0x03)

#define CFG_OPS_PD1                   (2)
#define CFG_MSK_PD1                   (0x03)
#define CFG_OPN_PD1_TPS65994BF        (0x01)
#define CFG_OPN_PD1_CCG8SF            (0x02)
#define CFG_OPN_PD1_IT8858            (0x03)

#define CFG_OPS_RETIMER0              (4)
#define CFG_MSK_RETIMER0              (0x03)
#define CFG_OPN_RETIMER0_PS8835       (0x01)
#define CFG_OPN_RETIMER0_KB8010       (0x02)

#define CFG_OPS_RETIMER1              (6)
#define CFG_MSK_RETIMER1              (0x03)
#define CFG_OPN_RETIMER1_PS8835       (0x01)
#define CFG_OPN_RETIMER1_KB8010       (0x02)

#define CFG_OPS_RETIMER2              (8)
#define CFG_MSK_RETIMER2              (0x03)
#define CFG_OPN_RETIMER2_PS8835       (0x01)
#define CFG_OPN_RETIMER2_KB8010       (0x02)

#define CFG_OPS_DIMM                  (10)
#define CFG_MSK_DIMM                  (0x01)
#define CFG_OPN_DIMM_LpDDR5           (0x00)
#define CFG_OPN_DIMM_DDR5             (0x01)

#define _PLATFORM_CFG_                (brdCfg())
#define CHECK_CFG(X, Y)               (((_PLATFORM_CFG_ >> (CFG_OPS_##X)) & (CFG_MSK_##X)) == (CFG_OPN_##X##_##Y))

bool brdId_readBuf (uint32_t offset, uint32_t length, uint8_t * buf);
bool brdId_writeBuf (uint32_t offset, uint32_t length, uint8_t * buf);

/**
 * Run by PURMAIN thread that may conflict with PD thread (as I2C Controller)
 */
#define BID_ACPI_SPACE_EXPORTED_FIELD_OFFSET 0x93
#define BID_ACPI_SPACE_PAGE_BASE             0
#define BID_ACPI_SPACE_PAGE_SELECTOR_OFFSET  0x30

#define _H2C(p, b)      ((((p) >> (b*4)) & 0x0F) > 9) ? (((p) >> (b*4)) & 0x0F) + 0x37 : (((p) >> (b*4)) & 0x0F) + 0x30
/* init board id information */
int brdId_Init();
/* board id ACPI handler */
uint8_t acpi_brdId_Handler(uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data);
/* Board id in acpi ec name space */
void acpi_brdIdExpField_Handler(uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data);
/* use board id to determain DDR5 sequence */
void brdId_ctrl_Ddr5SidimmPwrEn(bool pin);
/* use board id to determain DDR5 sequence */
bool brdId_supportDdr5(void);
/* callback in power sequence transition from Sx to S5. */
void brdId_transitionToS5(void);
/* callback in power sequence when system enter G3 for PD controller power role */
void brdId_pdPowerRoleG3(void);
/* callback in power sequence when system enter S5 for PD controller power role */
void brdId_pdPowerRoleS5(void);

#endif /* BOARD_H */
