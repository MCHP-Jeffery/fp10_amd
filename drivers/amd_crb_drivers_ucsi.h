/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef AMD_CRB_DRIVERS_UCSI_H_
#define AMD_CRB_DRIVERS_UCSI_H_

#include "amd_crb_drivers_pd.h"

/* Maximum number of SVIDs that the module stores and returns */
#define UCSI_MAX_SVIDS                       (4u)

/* EC to handle the get_pdos conn but not by TI controller command/response. */
#define UCSI_EC_HANDLE_GET_PDO_CONN          (1)

/* Read the ucsi get_pdos partner response from TI PD controller 0x30/0x31 but not from data1. */
#define UCSI_READ_GET_PDO_REGISTER           (1)

#define UCSI_CABLE_CURR_3A	                 (60u)           /* Type-C cable current capacity of 3A represented in 50 mA units. */
#define UCSI_CABLE_CURR_5A	                 (100u)          /* Type-C cable current capacity of 5A represented in 50 mA units. */

#define UCSI_CABLE_SPEED_480MBPS             (0x7820)        /* USB 2.0 Type-C cable data speed capability (480 Mbps) */
#define UCSI_CABLE_SPEED_5GBPS               (0x0017)        /* USB 3.0 Type-C cable data speed capability (5 Gbps). */
#define UCSI_CABLE_SPEED_10GBPS              (0x002B)        /* USB 3.1 Type-C cable data speed capability (10 Gbps). */

#define UCSI_CABLE_VDO_DIRECTION             (0x0780)        /* Mask for directionality flags in USB-PD Cable VDO. */

#define UCSI_ALT_MODES_RECIPIENT_CONNECTOR   (0u)            /* Connector value for Alternate mode recipient. */
#define UCSI_ALT_MODES_RECIPIENT_SOP         (1u)            /* SOP value for Alternate mode recipient. */
#define UCSI_ALT_MODES_RECIPIENT_SOP_PRIME   (2u)            /* SOP' value for Alternate mode recipient. */
#define UCSI_ALT_MODES_RECIPIENT_SOP_DPRIME  (3u)            /* SOP'' value for Alternate mode recipient. */

#define UCSI_VDM_DISCOVER_ID                 (1u)            /* VDM command value for Discover Identity. */
#define UCSI_VDM_DISCOVER_SVID               (2u)            /* VDM command value for Discover SVID */
#define UCSI_VDM_DISCOVER_MODES              (3u)            /* VDM command value for Discover Modes */

#define UCSI_SRC_CUR_LEVEL_DEF               (0x00)          /* Current source value: Type-C default (900 mA). */
#define UCSI_SRC_CUR_LEVEL_1_5A              (0x01)          /* Current source value: 1.5 A */
#define UCSI_SRC_CUR_LEVEL_3A                (0x02)          /* Current source value: 3 A */
#define UCSI_SRC_CUR_LEVEL_PD                (0x03)          /* Current source value: PD */

#define UCSI_SET_RP_PPM_DEFAULT              (0)             /* UCSI command to set PPM power level to default value. */
#define UCSI_SET_RP_3A                       (1)             /* UCSI command to set PPM power level to 3 A. */
#define UCSI_SET_RP_1_5A                     (2)             /* UCSI command to set PPM power level to 1.5 A. */
#define UCSI_SET_RP_DEF                      (3)             /* UCSI command to set PPM power level to Type-C default. */

#define UCSI_POM_NO_CONSUMER                 (0x00)          /* Power Operation Mode (POM) of connector: reserved. */
#define UCSI_POM_CUR_LEVEL_DEF               (0x01)          /* Power Operation Mode (POM) of connector: Type-C default. */
#define UCSI_POM_BC                          (0x02)          /* Power Operation Mode (POM) of connector: BC 1.2 */
#define UCSI_POM_PD                          (0x03)          /* Power Operation Mode (POM) of connector: USB-PD. */

#define UCSI_POM_CUR_LEVEL_1_5A              (0x04)          /* Power Operation Mode (POM) of connector: Type-C 1.5 A. */
#define UCSI_POM_CUR_LEVEL_3A                (0x05)          /* Power Operation Mode (POM) of connector: Type-C 3 A. */

#define UCSI_STARTED                         (0x00)          /* Status value to indicate UCSI is started. */
#define UCSI_CMD_IN_PROGRESS                 (0x01)          /* Status value to indicate UCSI Command in progress. */
#define UCSI_EVENT_PENDING                   (0x02)          /* Status value to indicate UCSI event pending. */

/* UCSI Control Register Start value. This commands starts the UCSI Interface. */
#define UCSI_START                           (0x01)

/* UCSI Control Register Stop value. This command stops the UCSI interface. */
#define UCSI_STOP                            (0x02)

/* UCSI Control Register Silence value. This command silences the UCSI Port. */
#define UCSI_SILENCE                         (0x03)


/* Initialize the UCSI interface. */
void amd_crb_drivers_ec_ucsi_init(void);
/* Run the UCSI state machine */
/*
 * This function handles the commands from the EC through the UCSI registers. UCSI writes from the EC
 * are handled in interrupt context, all UCSI commands are sent in sequence by OPM. There is no event
 * queue maintained for UCSI interface.
 */
void amd_crb_drivers_ec_ucsi_task(void);
/* Handler for PD events reported. Internal function used to receive PD events from the stack and to update the UCSI registers. */
void amd_crb_drivers_ec_ucsi_pdEventHandler(uint8_t port, app_evt_t evt, alt_mode_app_evt_t alt_mode_event);
/* Function to update UCSI notifications */
void amd_crb_drivers_ec_ucsi_notify(uint8_t port, uint16_t notification);
/* Clear status & control register.*/
void amd_crb_drivers_ec_ucsi_regReset(void);
/* Clear appropriate bit_idx to 0 in the status register. */
void amd_crb_drivers_ec_ucsi_clearStatusBit(uint8_t bit_idx);
/* Set appropriate bit_idx to 1 in the status register. */
void amd_crb_drivers_ec_ucsi_setStatusBit(uint8_t bit_idx);
/* read or write the ucsi reg */
void amd_crb_drivers_ec_ucsi_regAccess(bool isRead, uint8_t reg, void * pBuf, uint32_t len);
/* ucsi callback for ucsi commnad to pd controller.*/
void amd_crb_drivers_ec_ucsi_cmdCb(uint8_t port, uint8_t* pData);
/* ucsi callback for alt mode related command to pd controller. */
void amd_crb_drivers_ec_ucsi_altModeCmdCb(uint8_t port, uint8_t* pData);
/* APCI read only feedback to UCSI. */
void amd_crb_drivers_ec_ucsi_acpiReadDone(void);
/* ucsi ccgx chip selector based on message */
uint8_t amd_crb_drivers_ec_ucsi_cypdSelector(volatile uint8_t *Ctrl, uint8_t PrevCommPort);
/* adjust the port number. */
void amd_crb_drivers_ec_ucsi_cypdAdjustPort(volatile uint8_t *Ctrl);
/* set ucsi status */
void amd_crb_drivers_ec_ucsi_setStatus(uint8_t status);

#endif /* AMD_CRB_DRIVERS_UCSI_H_ */

/* [] END OF FILE */
