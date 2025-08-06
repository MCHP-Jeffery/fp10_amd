/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <logging/log.h>
#include "dev_lm95234.h"
#include "board_config.h"
#include "i2c_hub.h"
LOG_MODULE_REGISTER(lm95234, CONFIG_LM95234_LOG_LEVEL);

/* Macro define */
#define READ_LM95234         true
#define WRITE_LM95234        false

/*****************************************************************************
 * Function name:   dev_lm95234_access
 *                   
 * Description:     Access LM95234 Register
 * @param           isRead, reg, pData
 * @return          return ret
 * @note    
 *****************************************************************************/
uint32_t dev_lm95234_access (bool isRead, uint8_t port, uint8_t address, uint8_t reg, uint8_t *pData)
{
	uint8_t retry = 3;
	int32_t ret;

	while (retry) {
		retry --;
		ret = 0;
		if (isRead) {
			ret = i2c_hub_reg_read_byte(port, address, reg, pData);
			if (ret != 0)
				continue;
		} else {
			ret = i2c_hub_reg_write_byte (port, address, reg, *pData);
		}

		LOG_DBG("%s LM95234 [%02X], a(%d), u8 (0x%02X, %d)", isRead ? "R" : "W", reg,
		ret, *((uint8_t *)pData), *(pData));

		if (ret==0)
		return ret;
	}
	
	if (!retry) {
		LOG_ERR("[!!Fatal error!!] on %s LM95234[%02X], ret %d", isRead ? "R" : "W", reg, ret);
	}
	
	return ret;
}

/*****************************************************************************
 * Function name:   dev_lm95234_init
 *                   
 * Description:     config device
 * @param           
 * @return          NA         
 * @note    
 *****************************************************************************/
void dev_lm95234_init(uint8_t port, uint8_t address){

  uint8_t data[] = { 0x0, 0x3, 0x0, 0x1F};
  // selects diode model 2 MMBT3904
  dev_lm95234_access(WRITE_LM95234, port, address, LM95234_REG_REM_MODEL, &data[0]);

  // disable standby and enable default queue
  dev_lm95234_access(WRITE_LM95234, port, address, LM95234_REG_CONFIG, &data[1]);

  // convert rate = continuous (30 ms to 143 ms)
  dev_lm95234_access(WRITE_LM95234, port, address, LM95234_REG_CONVRATE, &data[2]);

  // enable all channel
  dev_lm95234_access(WRITE_LM95234, port, address, LM95234_REG_CHNEL_EN, &data[3]);

  // TODO: LM95234_REG_TCRIT1 LM95234_REG_TCRIT2
  return;

}

/*****************************************************************************
 * Function name:   dev_lm95234_read_temp
 *                   
 * Description:     Read signed tempareture by LM95234
 * @param           
 * @return          reture the current tempareture         
 * @note    
 *****************************************************************************/
uint16_t dev_lm95234_read_temp(DEV_LM95234_SENSOR sensor, uint8_t port, uint8_t address){	
	uint8_t data[2] = {0};
	uint16_t temp = 0;
	uint32_t ret[2];

	//check status register LM95234_REG_STATUS == 0? stauts ok: not ok
	
	//reading the MSB register first. The LSB will be locked after the MSB is read
	ret[0] = dev_lm95234_access(READ_LM95234, port, address, LM95234_REG_TEMPH(sensor), &data[0]);
	ret[1] = dev_lm95234_access(READ_LM95234, port, address, LM95234_REG_TEMPL(sensor), &data[1]);

	// check if error happened
	temp = ((ret[0] == 0) && (ret[1]) == 0) ? (data[0] << 8 | data[1]) : 0xFFFF;
	return temp;
}


