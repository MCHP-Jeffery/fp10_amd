/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <errno.h>
#include <drivers/i2c.h>
#include <logging/log.h>
#include "board_config.h"
#include "amd_crb_drivers_pd.h"
#include "amd_crb_drivers_ucsi.h"

#define PD_ALT_MODE_NUM                   (1)

/* PD FW version objects for two chips */
PD_VR_CTRL_STATUS g_pdCtrlSt[2];

dpm_status_t g_pd_dpm_status[NO_OF_TYPEC_PORTS];

port_type_t g_pd_dpm_port_type[NO_OF_TYPEC_PORTS];         /**< Current port type (DFP/UFP) for each PD port. */

#if CONFIG_EC_UCSI_ENABLE
/* SVIDs supported in device*/
static uint16_t _s_pd_svids[NO_OF_TYPEC_PORTS][UCSI_MAX_SVIDS] = {0};
/* Modes supported in device */
static uint32_t _s_pd_modes[NO_OF_TYPEC_PORTS][UCSI_MAX_SVIDS] = {{PD_ALT_MODE_NUM}};
#endif

/* ALT MODE NUMBER */
static uint8_t _s_pd_altmode_num[NO_OF_TYPEC_PORTS] = {0};

/* Current alt mode ID */
static uint32_t _s_pd_altmode_id[NO_OF_TYPEC_PORTS] = {MODE_NOT_SUPPORTED};

/**
 * dpm_get_info
 *
 * @param [in]   port;     port number
 * @return dpm_status_t
 * @note
 *  return pd dpm status
 */
const dpm_status_t* dpm_get_info(uint8_t port)
{
	return &g_pd_dpm_status[port];
}

/**
 * dpm_set_status
 *
 * @param [in]   port;     port number
 * @return dpm_status_t
 * @note
 *  set pd dpm status
 */
dpm_status_t* dpm_set_status(uint8_t port)
{
	return &g_pd_dpm_status[port];
}

/**
 * get_alt_mode_numb
 *
 * @param [in]   port;     port number
 * @return pd alt mode number
 * @note
 *  get pd alt mode number
 */
uint8_t get_alt_mode_numb(uint8_t port)
{
	if (port == TYPEC_PORT_0_IDX)
		return _s_pd_altmode_num[TYPEC_PORT_0_IDX];
	
#if PD_DUALPORT_ENABLE	
	else if (port == TYPEC_PORT_1_IDX)
		return _s_pd_altmode_num[TYPEC_PORT_1_IDX];
#endif /* PD_DUALPORT_ENABLE */	
	
#if PD_TRIPPORT_ENABLE	
	else if (port == TYPEC_PORT_2_IDX)
		return _s_pd_altmode_num[TYPEC_PORT_2_IDX];
#endif /* PD_TRIPPORT_ENABLE */
	else
		return 0;
}

/**
 * set_alt_mode_numb
 *
 * @param [in]   port;     port number
 * @param [in]   num;      alt mode number
 * @note
 *  set pd alt mode number
 */
void set_alt_mode_numb(uint8_t port, uint8_t num)
{
	if (port == TYPEC_PORT_0_IDX)
		_s_pd_altmode_num[TYPEC_PORT_0_IDX] = num;
#if PD_DUALPORT_ENABLE		
	else if (port == TYPEC_PORT_1_IDX)
		_s_pd_altmode_num[TYPEC_PORT_1_IDX] = num;
#endif /* PD_DUALPORT_ENABLE */	
#if PD_TRIPPORT_ENABLE		
	else if (port == TYPEC_PORT_2_IDX)
		_s_pd_altmode_num[TYPEC_PORT_2_IDX] = num;
#endif /* PD_TRIPPORT_ENABLE */		
}

/**
 * set_alt_mode_info
 *
 * @param [in]   port;     port number
 * @param [in]   index;    alt mode index
 * @param [in]   svid;     svid data
 * @param [in]   mode;     mode data
 * @note
 *  set pd alt mode info
 */
void set_alt_mode_info(uint8_t port, uint8_t index, uint16_t svid, uint32_t mode)
{
#if CONFIG_EC_UCSI_ENABLE
	if (index < UCSI_MAX_SVIDS) {
		_s_pd_svids[port][index] = svid;
		_s_pd_modes[port][index] = mode;
	}
#endif
}

/**
 * get_alt_mode_svids_supp
 *
 * @param [in]   port;     port number
 * @param [in]   index;    svid index
 * @return svid
 * @note
 *  get pd alt mode svid support
 */
uint16_t get_alt_mode_svids_supp(uint8_t port, uint8_t index)
{
#if CONFIG_EC_UCSI_ENABLE
	return _s_pd_svids[port][index];
#else
	return 0;
#endif
}

/**
 * get_alt_mode_modes_supp
 *
 * @param [in]   port;     port number
 * @param [in]   index;    mode index
 * @return mode
 * @note
 *  get pd alt mode modes support
 */
uint32_t get_alt_mode_modes_supp(uint8_t port, uint8_t index)
{
#if CONFIG_EC_UCSI_ENABLE
	return _s_pd_modes[port][index];
#else
	return 0;
#endif
}

/**
 * get_alt_mode_modes_supp
 *
 * @param [in]   port;     port number
 * @return mode id
 * @note
 *  get current alt mode id
 */
uint32_t get_cur_alt_mode_id(uint8_t port)
{
	return _s_pd_altmode_id[port];
}

/**
 * set_cur_alt_mode_id
 *
 * @param [in]   port;     port number
 * @param [in]   mode_id;  mode id data
 * @note
 *  set current alt mode id
 */
void set_cur_alt_mode_id(uint8_t port, uint32_t mode_id)
{
	_s_pd_altmode_id[port] = mode_id;
}

/**
 * div_round_up
 *
 * @param [in]   x;     unsigned integer x
 * @param [in]   y;     unsigned integer y
 * @return rounded up to the right interger
 * @note
 *  divide two unsigned integers and return the quotient rounded up to the right integer
 */
uint32_t div_round_up(uint32_t x, uint32_t y)
{
    volatile uint32_t z = 0;
    volatile uint32_t count = 0;

    if (y != 0) {
        z = (x) + (y) - 1;

        while (z >= (y)) {
            z = z - (y);
            count ++;
        }
    }

    return count;
}



