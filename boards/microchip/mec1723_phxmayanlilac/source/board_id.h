/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __BOARD_H__
#define __BOARD_H__


#include <stdint.h>
#include <stdbool.h>
#include <device.h>

#define brdId_isTV              (0) // TODO/FIXME: set to 0 for U/U

/**
 * ID assignment (Updated on 12/8/2020)
 *
 * 0/0x0E - Lilac
 * 1  - Mayan
 * 2  - Lilac DAP
 * 3  - Mayan Dap
 * F  - unknown
 *
 * D595 Lilac SKU
 *   01 - PCBA: Lilac Rev B, FP7r2 No APU 54W Max, DDR5
 *   02 - PCBA: Lilac Rev B PEO, FP7r2 No APU 54W Max, DDR5 ?
 *   03 - PCBA: Lilac Rev B, FP7r2 DM 25W Max, DDR5
 *   04 - PCBA: Lilac Rev B, FP7r2 DM 54W Max, DDR5
 *
 * D596 Lilac DAP SKU
 *   01 - N/A
 *   02 - PCBA: Lilac DAP Rev A, FP7r2 No APU 54W Max, DDR5
 *   03 - PCBA: Lilac DAP Rev A, FP7r2 DM 25W Max, DDR5
 *   04 - PCBA: Lilac DAP Rev A, FP7r2 DM 54W Max, DDR5
 *
 * D597	Mayan SKU
 *   01 - N/A
 *   02 - PCBA: Mayan Rev A, FP7 No APU 25W Max, LPDDR5 No Pop
 *   03 - PCBA: Mayan Rev A PEO, FP7 No APU 25W Max, LPDDR5 No Pop
 *   04 - PCBA: Mayan Rev A, FP7 DM 25W Max, LPDDR5 No Pop
 *
 * D598	Mayan DAP SKU
 *   01 - N/A
 *   02 - PCBA: Mayan DAP Rev A, FP7 No APU 25W Max, LPDDR5 No Pop
 *   03 - PCBA: Mayan DAP Rev A, FP7 DM 25W Max, LPDDR5 No Pop
 */

#define BRDID_isLilac           (0 == brdId() || 0x0E == brdId() || 2 == brdId() || 8 == brdId())   // True if Lilac or LilacDAP (none-KD) or LilacDAP_RE
#define BRDID_isMayan           (1 == brdId() || 3 == brdId() || 10 == brdId())                     // True if Mayan or MayanDAP (none-KD) or MayanDAP_RE
#define BRDID_isMoonglow        (4 == brdId())                                                      // True only if Moonglow
#define BRDID_isDAP             (2 == brdId() || 3 == brdId() || 8 == brdId() || 10 == brdId())     // True if LilacDAP or MayanDAP (all DAPs are none-KD)
#define BRDID_isLilac_KD        (5 == brdId() || 7 == brdId())                                      // True if Lilac_KD or Lilac_KD_RE
#define BRDID_isMayan_KD        (6 == brdId() || 9 == brdId())                                      // True if Mayan_KD or Mayan_KD_RE
#define BRDID_isKD              (BRDID_isLilac_KD || BRDID_isMayan_KD)
#define BRDID_isPEO             ((0 == brdId() && 2 == brdSku()) ||     \
                                 (1 == brdId() && 3 == brdSku()) ||     \
                                 (BRDID_isLilac_KD && 4 == brdSku()) || \
                                 (BRDID_isMayan_KD && 4 == brdSku()) )                              // Lilac SKU 2, Mayan SKU 3,
                                                                                                    // Lilac_DK SKU 4 or Mayan_KD SKU 4

#define BRDID_is54WMax          (brdId_is54WMax())                                                  // Align to Board ID ROM 20201228
#define BRDID_is25WMax          (!BRDID_is54WMax)                                                   // Align to Board ID ROM 20201228

#define BRDID_isRE              (7 == brdId() || 9 == brdId() || 8 == brdId() || 10 == brdId())     // Lilac_KD_RE or Mayan_KD_RE
#define BRDID_is_KD_RE          (7 == brdId() || 9 == brdId())
#define BRDID_is_Mayan_RE       (9 == brdId() || 10 == brdId())
#define BRDID_is_Lilac_RE       (7 == brdId() || 8 == brdId())


#define BRDID_isLilacDapRE      (8 == brdId())

/**
 * Special Rework Setting
 */
#define BRDID_isReworkedTo54W   (brdSR(9))          // bit9  - 25W reworked to 54W
#define BRDID_isReworkedTo25W   (brdSR(10))         // bit10 - 54W reworked to 25W
#define BRDID_is150WAdprOnly    (brdSR(11))         // bit11 - 150W adapter only

bool brdId_readBuf (uint32_t offset, uint32_t length, uint8_t * buf);
bool brdId_writeBuf (uint32_t offset, uint32_t length, uint8_t * buf);

/**
 * Run by PURMAIN thread that may conflict with PD thread (as I2C Controller)
 */
#define BID_ACPI_SPACE_EXPORTED_FIELD_OFFSET 0x93
#define BID_ACPI_SPACE_PAGE_BASE             0
#define BID_ACPI_SPACE_PAGE_SELECTOR_OFFSET  0x30

#define _H2C(p, b)      ((((p) >> (b*4)) & 0x0F) > 9) ? (((p) >> (b*4)) & 0x0F) + 0x37 : (((p) >> (b*4)) & 0x0F) + 0x30
/* board id */
uint8_t brdId( void );
/* SKU */
uint8_t brdSku( void );
/* Hardware version */
uint8_t brdRev( void );
/* Special rework, where bitNum is zero-based bit index, return either 1 or 0 */
uint8_t brdSR(uint8_t bitNum);
/* init board id information */
int brdId_Init();
/* is the board id for 54W */
bool brdId_is54WMax(void);
/* is the board id for PEO */
bool brdId_isPEO(void);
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
