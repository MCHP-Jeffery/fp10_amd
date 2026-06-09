/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <errno.h>
#ifdef CONFIG_PINCTRL
#include <zephyr/drivers/pinctrl.h>
#else
#include <zephyr/drivers/pinmux.h>
#endif
#include "system.h"
#include "app_pseq.h"
#include <zephyr/logging/log.h>
#include "gpio_ec.h"
#include "common_mec172x.h"
#include "board_config.h"
#include "app_acpi.h"
#include "gpioAutoGen.h"


/** @brief EC FW app owned gpios list.
 *
 * This list is not exhaustive, it do not include driver-owned pins,
 * the initialization is done as part of corresponding Zephyr pinmux driver.
 * BSP drivers are responsible to control gpios in soc power transitions and
 * system transitions.
 *
 * Note: Pins not assigned to any app function are identified with their
 * original pin number instead of signal
 *
 */

/* APP-owned gpios */
struct gpio_ec_config AMDMEC1723_CFG[] =  {
/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO000/PIO        VCI_IN3#           ------------       I2C11_SDA          ------------       ------------       VCI_IN3#          
 * GPIO002/PIO        PWM5               SHD_CS1#           ------------       ------------       ------------       ------------      
 * GPIO003/PIO        I2C00_SDA          ------------       ------------       SPI0_CS#           ------------       ------------      
 * GPIO004/PIO        I2C00_SCL          ------------       ------------       SPI0_MOSI          ------------       ------------      
 * GPIO007/PIO        I2C03_SDA          PS2_CLK0B          ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {GPIO000,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO000     
    {SMIn_INTn_TURNER_EC, GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO002     
    {EC_I2C3_SDA_3V3_EC, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C00_SDA   
    {EC_I2C3_SCL_3V3_EC, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C00_SCL   
    {EC_TPAD_TYP_GUARD_N, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO007     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO010/PIO        I2C03_SCL          PS2_DAT0B          ------------       ------------       ------------       ------------      
 * GPIO011/PIO        nSMI_ALT           PWM4               ICT7               ------------       ------------       ------------      
 * GPIO012/PIO        I2C07_SDA          SLV_SPI_IO2        TOUT3              ------------       ------------       ------------      
 * GPIO013/PIO        I2C07_SCL          SLV_SPI_IO3        TOUT2              ------------       ------------       ------------      
 * GPIO014/PIO        PWM6               SLV_SPI_IO1        GPTP-IN2           ------------       ------------       ------------      
 * GPIO015/PIO        PWM7               ICT10              ------------       ------------       ------------       ------------      
 * GPIO016/PIO        GPTP_IN1           SHD_IO3            ICT3               ------------       ------------       ------------      
 * GPIO017/PIO        KSI0               UART0_DCD#         GPTP_IN5           ------------       ------------       ------------      
 ***************************************************************************************************/
    {EC_TPAD_KB_BLON_N,  GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO010     
    {APU_PWROK,          GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO011     
    {EC_I2C0_SDA_3V3_S0, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C07_SDA   
    {EC_I2C0_SCL_3V3_S0, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C07_SCL   
    {GPIO014,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO014     
    {NDF,                GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO015     
    {SPI_EC_ROM_D3,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_IO3     
    {SMSC_KSI_0,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI0        


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO020/PIO        KSI1               ------------       ------------       ------------       ------------       ------------      
 * GPIO021/PIO        KSI2               ------------       ------------       ------------       ------------       ------------      
 * GPIO022/PIO        GPSPI_IO3          ------------       GPTP_IN4           32kHz_OUT_ALT      ------------       ------------      
 * GPIO023/PIO        GPSPI_CLK          GPTP_IN7           ------------       ------------       ------------       ------------      
 * GPIO024/PIO        GPSPI_CS#          GPTP_IN6           I2C07_SCL_ALT      ------------       ------------       ------------      
 * GPIO025/PIO        nEMI_INT           UART_CLK           UART1_RI#          TIN0               ------------       ------------      
 * GPIO026/PIO        KSI3               UART0_DTR#         I2C12_SDA          TIN1               ------------       ------------      
 * GPIO027/PIO        KSI4               UART0_DSR#         I2C12_SCL          TIN2               ------------       ------------      
 ***************************************************************************************************/
    {SMSC_KSI_1,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI1        
    {SMSC_KSI_2,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI2        
    {EC_1V8_S5_EN,       GPIO_OUTPUT_HIGH,                                           MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO022     
    {EC_S5_PWREN,        GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO023     
    {EC_SLP_S5_N,        GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO024     
    {HDR_DOCK_IN_N,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO025     
    {SMSC_KSI_3,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI3        
    {SMSC_KSI_4,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI4        


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO030/PIO        KSI5               I2C10_SDA          TIN3               ------------       ------------       ------------      
 * GPIO031/PIO        KSI6               GPTP_OUT1          ------------       ------------       ------------       ------------      
 * GPIO032/PIO        KSI7               GPTP_OUT0          UART0_RI#          ------------       ------------       ------------      
 * GPIO033/PIO        TACH3              RC_ID0             ------------       ------------       ------------       ------------      
 * GPIO034/PIO        GPSPI_IO2          RC_ID1             ------------       SPI0_CLK           ------------       ------------      
 * GPIO035/PIO        PWM8               CTOUT1             ICT15              LED3               ------------       ------------      
 * GPIO036/PIO        ------------       RC_ID2             SPI0_MISO          ------------       ------------       ------------      
 ***************************************************************************************************/
    {SMSC_KSI_5,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI5        
    {SMSC_KSI_6,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI6        
    {SMSC_KSI_7,         GPIO_INPUT | GPIO_INT_EDGE_FALLING | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSI7        
    {EC_SD_AUX_RST_N,    GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO033     
    {APU_THERMTRIP_N,    GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO034     
    {EC_PWM0,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // PWM8        
    {APU_EC_ALERT_N,     GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO036     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO040/PIO        GPTP-OUT2          KSO00              ------------       ------------       ------------       ------------      
 * GPIO042/PIO        PECI_DAT           SB-TSI_DAT         ------------       ------------       ------------       ------------      
 * GPIO043/PIO        SB-TSI_CLK         ------------       ------------       ------------       ------------       ------------      
 * GPIO044/PIO        VREF_VTT           ------------       ------------       ------------       ------------       ------------      
 * GPIO045/PIO        KSO01              PWM2_ALT           ICT14              ------------       ------------       ------------      
 * GPIO046/PIO        KSO02              ICT11              ------------       BCM1_DAT           ------------       ------------      
 * GPIO047/PIO        KSO03              PWM3_ALT           ICT13              BCM1_CLK           ------------       ------------      
 ***************************************************************************************************/
    {SMSC_KSO_0,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO00       
    {EP_EC_INT_N,        GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO042     
    {EC_EVAL_BOMACO_EN,  GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO043     
    {EC_BLINK_N,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO044     
    {SMSC_KSO_1,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO01       
    {SMSC_KSO_2,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO02       
    {SMSC_KSO_3,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO03       


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO050/PIO        ICT0_TACH0         GTACH0             ------------       ------------       ------------       ------------      
 * GPIO051/PIO        ICT1_TACH1         GTACH1             ------------       ------------       ------------       ------------      
 * GPIO052/PIO        ICT2_TACH2         ------------       ------------       ------------       ------------       ------------      
 * GPIO053/PIO        PWM0               SLV_SPI_MSTR_INT   GPWM0              ------------       ------------       ------------      
 * GPIO054/PIO        PWM1               SLV_SPI_SCLK       GPWM1              ------------       ------------       ------------      
 * GPIO055/PIO        PWM2               SHD_CS0#           ------------       ------------       ------------       ------------      
 * GPIO056/PIO        PWM3               SHD_CLK            ------------       ------------       ------------       ------------      
 * GPIO057/PIO        VCC_PWRGD          CMP_VIN0           ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    // 
    {EC_WLAN_AUX_RST_N,  GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO051     
    {SPI_EC_APU_ROM_REQ, GPIO_INPUT | GPIO_PULL_DOWN,                                MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO052     
    {APU_EC_RESET_N,     GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO053     
    {GPIO054,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO054     
    {SPI_EC_ROM_CS0_N,   GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_CS0#    
    {SPI_EC_ROM_CLK,     GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_CLK     
    {EC_EVAL_CARD_PWREN, GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,                          MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO057     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO060/PIO        KBRST              TST_CLK_OUT        UART1_DCD#         SPI0_CS1#          ------------       ------------      
 * GPIO061/PIO        ESPI_RESET#        ------------       ------------       ------------       ------------       ------------      
 * GPIO062/PIO        ------------       I2C11_SCL          ------------       ------------       ------------       ------------      
 * GPIO063/PIO        ESPI_ALERT#        PWM6_ALT           ICT8               ------------       ------------       ------------      
 * GPIO064/PIO        SLP_S0#            ------------       ------------       ------------       ------------       LRESET#           
 * GPIO065/PIO        ESPI_CLK           I2C13_SCL          ICT5_ALT           ------------       ------------       ------------      
 * GPIO066/PIO        ESPI_CS#           I2C13_SDA          ------------       ------------       ------------       ------------      
 * GPIO067/PIO        VREF2_ADC          ------------       ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {GPIO060,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO060     
    {ESPI_EC_RESET_N,    GPIO_INPUT | GPIO_INT_EDGE_BOTH | GPIO_PULL_UP,             MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO061     
    {SYS_RST_N,          GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO062     
    {ESPI_EC_ALERT_N,    GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_ALERT# 
    {NDF_2,              GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO064     
    {ESPI_EC_CLK,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_CLK    
    {ESPI_EC_CS_N,       GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_CS#    
    {ESPI_SAF_DETECT,    GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO067     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO070/PIO        ESPI_IO0           I2C14_SDA          ------------       ------------       ------------       ------------      
 * GPIO071/PIO        ESPI_IO1           I2C14_SCL          ------------       ------------       ------------       ------------      
 * GPIO072/PIO        ESPI_IO2           I2C01_SDA_ALT      ------------       ------------       ------------       ------------      
 * GPIO073/PIO        ESPI_IO3           I2C01_SCL_ALT      ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {ESPI_EC_D0,         GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_IO0    
    {ESPI_EC_D1,         GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_IO1    
    {ESPI_EC_D2,         GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_IO2    
    {ESPI_EC_D3,         GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_OFF    },    // ESPI_IO3    


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO100/PIO        nEC_SCI_ALT        ICT6               ------------       ------------       ------------       ------------      
 * BGPO1/PIO          GPIO101            ------------       ------------       ------------       ------------       BGPO1             
 * BGPO2/PIO          GPIO102            ------------       ------------       ------------       ------------       BGPO2             
 * GPIO104/PIO        UART0_TX           ------------       ------------       ------------       ------------       ------------      
 * GPIO105/PIO        UART0_RX           ------------       ------------       ------------       ------------       ------------      
 * GPIO106/PIO        PWROK              CMP_VREF1          ------------       ------------       ------------       ------------      
 * GPIO107/PIO        nSMI               KSO04              I2C10_SCL          ------------       ------------       ------------      
 ***************************************************************************************************/
    {RSMRST_N,           GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO100     
    {EC_APU_PROCHOT_N,   GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO101     
    {KBRST_N,            GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO102     
    {EC_UART0_TXD,       GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_VTR_IO },    // UART0_TX    
    {EC_UART0_RXD,       GPIO_INPUT | GPIO_PULL_UP,                                  MCHP_GPIO_CTRL_PWRG_VTR_IO },    // UART0_RX    
    {EC_EVAL_SLT_PWREN,  GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,                          MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO106     
    {SMSC_KSO_4,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO04       


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO112/PIO        KSO05              ------------       ------------       ------------       ------------       ------------      
 * GPIO113/PIO        KSO06              ICT9               ------------       ------------       ------------       ------------      
 * GPIO114/PIO        PS2_CLK0A          nEC_SCI            ------------       ------------       ------------       ------------      
 * GPIO115/PIO        PS2_DAT0A          ------------       ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {SMSC_KSO_5,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO05       
    {SMSC_KSO_6,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO06       
    {EC_WWAN_AUX_RST_N,  GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO114     
    {SLP_S3_S0A3_N,      GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO115     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO120/PIO        KSO07              UART1_DTR#         ------------       ------------       ------------       ------------      
 * GPIO121/PIO        PVT_IO0            KSO08              ------------       ------------       ------------       ------------      
 * GPIO122/PIO        PVT_IO1            KSO09              ------------       ------------       ------------       ------------      
 * GPIO123/PIO        PVT_IO2            KSO10              ------------       ------------       ------------       ------------      
 * GPIO124/PIO        PVT_CS#            KSO11              ICT12              ------------       ------------       ------------      
 * GPIO125/PIO        PVT_CLK            KSO12              GPTP_OUT5          ------------       ------------       ------------      
 * GPIO126/PIO        PVT_IO3            KSO13              ------------       ------------       ------------       ------------      
 * GPIO127/PIO        A20M               UART1_RTS#         UART0_CTS#_ALT     ------------       ------------       ------------      
 ***************************************************************************************************/
    {SMSC_KSO_7,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO07       
    {SMSC_KSO_8,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO08       
    {SMSC_KSO_9,         GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO09       
    {SMSC_KSO_10,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO10       
    {SMSC_KSO_11,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO11       
    {SMSC_KSO_12,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO12       
    {SMSC_KSO_13,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO13[UART_BSTRAP]
    {EC_LOM_AUX_RST_N,   GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO127     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO130/PIO        I2C01_SDA          SLV_SPI_IO0        TOUT1              ------------       ------------       ------------      
 * GPIO131/PIO        I2C01_SCL          SLV_SPI_CS#        TOUT0              ------------       ------------       ------------      
 * GPIO132/PIO        I2C06_SDA          KSO16              ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {EC_I2C2_SDA_1V8_S5, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C01_SDA   
    {EC_I2C2_SCL_1V8_S5, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C01_SCL   
    {EC_APU_SCI_N,       GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO132     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO140/PIO        I2C06_SCL          ICT5               KSO17              ------------       ------------       ------------      
 * GPIO141/PIO        I2C05_SDA          ------------       SPI1_CLK           UART0_DCD#_ALT     ------------       ------------      
 * GPIO142/PIO        I2C05_SCL          ------------       SPI1_MOSI          UART0_DSR#_ALT     ------------       ------------      
 * GPIO143/PIO        I2C04_SDA          UART0_CTS#         SPI1_MISO          UART0_DTR#_ALT     ------------       ------------      
 * GPIO144/PIO        I2C04_SCL          UART0_RTS#         SPI1_CS#           UART0_RI#_ALT      ------------       ------------      
 * GPIO145/PIO        I2C09_SDA          ------------       ------------       JTAG_TDI           ------------       ------------      
 * GPIO146/PIO        I2C09_SCL          ITM                ------------       JM_TDO             ------------       ------------      
 * GPIO147/PIO        I2C15_SDA          ------------       ------------       JM_TCLK            ------------       ------------      
 ***************************************************************************************************/
    {EC_EVAL_AUX_RST_N,  GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO140     
    {HW_LID_CLOSE_N,     GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO141     
    {EC_EVAL_19V_PWREN,  GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO142     
    {SYSTEM_S5_PG,       GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO143     
    {EC_PWR_BTN_N,       GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO144     
    {EC_JTAG_TDI,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_JTAG_TDO,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_JTAG_TCK,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO150/PIO        I2C15_SCL          ------------       ------------       JM_TMS             ------------       ------------      
 * GPIO151/PIO        ICT4               KSO15              ------------       ------------       ------------       ------------      
 * GPIO152/PIO        KSO14              GPTP_OUT3          I2C07_SDA_ALT      ------------       ------------       ------------      
 * GPIO153/PIO        LED2               ------------       ------------       ------------       ------------       ------------      
 * GPIO154/PIO        I2C02_SDA          CPU_C10            ------------       ------------       ------------       ------------      
 * GPIO155/PIO        I2C02_SCL          ------------       ------------       ------------       ------------       ------------      
 * GPIO156/PIO        LED0               ------------       ------------       ------------       ------------       ------------      
 * GPIO157/PIO        LED1               ------------       ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {EC_JTAG_TMS,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {SMSC_KSO_15,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO15       
    {SMSC_KSO_14,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN | GPIO_PULL_UP,          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // KSO14       
    {EC_NUM_LED_N,       GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO153     
    {EC_I2C1_SDA_3V3_S5, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C02_SDA   
    {EC_I2C1_SCL_3V3_S5, GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // I2C02_SCL   
    {EC_DT_SLT_AUX_RST_N, GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO156     
    {EC_SCROLL_LED_N,    GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO157     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO161/PIO        VCI_IN2#           ------------       ------------       ------------       ------------       VCI_IN2#          
 * GPIO162/PIO        VCI_IN1#           ------------       ------------       ------------       ------------       VCI_IN1#          
 * GPIO165/PIO        32KHZ_IN           ------------       CTOUT0             ------------       ------------       ------------      
 ***************************************************************************************************/
    {HW_PWR_BTN_N,       GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO161     
    {CHG_ACOK,           GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO162     
    {SUSCLK_EC,          GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // 32KHZ_IN    


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO170/PIO        UART1_TX           TFDP_CLK           ------------       ------------       ------------       ------------      
 * GPIO171/PIO        UART1_RX           TFDP_DATA          (JTAG_STRAP)       ------------       ------------       ------------      
 * GPIO175/PIO        CMP_VOUT1          ------------       PWM8_ALT           ------------       ------------       ------------      
 ***************************************************************************************************/
    {GPIO170,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO170     
    {GPIO171,            GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO171     
    {AC_PRSNT_N,         GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO175     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO200/PIO        ADC00              ------------       ------------       ------------       ------------       ADC00             
 * GPIO201/PIO        ADC01              ------------       ------------       ------------       ------------       ADC01             
 * GPIO202/PIO        ADC02              ------------       ------------       ------------       ------------       ADC02             
 * GPIO203/PIO        ADC03              ------------       ------------       ------------       ------------       ADC03             
 * GPIO204/PIO        ADC04              ------------       ------------       ------------       ------------       ADC04             
 * GPIO205/PIO        ADC05              ------------       ------------       ------------       ------------       ADC05             
 * GPIO206/PIO        ADC06              ------------       ------------       ------------       ------------       ADC06             
 * GPIO207/PIO        ADC07              ------------       ------------       ------------       ------------       ADC07             
 ***************************************************************************************************/
    {EC_TRACEDATA0,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_TRACEDATA1,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_TRACEDATA2,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_TRACEDATA3,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO        
    {EC_ADC_RSVD,        GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO        
    {EC_AC_PD_N,         GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO205     
    {EC_UDC_UART_INT_N,  GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO206     
    {CHG_EC_PROCHOT_N,   GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO207     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO221/PIO        32KHZ_OUT          GPTP_IN3           CMP_VIN1           ------------       SYS_SHDN_FW#       ------------      
 * GPIO222/PIO        ------------       PROCHOT_IN#_ALT    ------------       ------------       ------------       ------------      
 * GPIO223/PIO        SHD_IO0            ------------       ------------       ------------       ------------       ------------      
 * GPIO224/PIO        GPTP-IN0           SHD_IO1            ------------       ------------       ------------       ------------      
 * GPIO226/PIO        ------------       PWRGD_S0iX         CMP_VREF0          ------------       ------------       ------------      
 * GPIO227/PIO        SHD_IO2            ------------       ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {EC_SLP_S3_S0A3_N,   GPIO_OUTPUT_LOW,                                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO221     
    {SPI_APU_EC_ROM_GNT, GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO222     
    {SPI_EC_ROM_D0,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_IO0     
    {SPI_EC_ROM_D1,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_IO1     
    {EC_CAP_LED_N,       GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN,                          MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO226     
    {SPI_EC_ROM_D2,      GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // SHD_IO2     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO240/PIO        ------------       ------------       ------------       ------------       ------------       ------------      
 * GPIO241/PIO        ------------       ------------       CMP_VOUT0          PWM0_ALT           ------------       ------------      
 * GPIO242/PIO        ------------       ------------       VCC_PWRGD_ALT      ------------       ------------       ------------      
 * GPIO243/PIO        GPSPI_IO1          ------------       ------------       ------------       ------------       ------------      
 * GPIO244/PIO        UART_CLK_ALT       ------------       PWROK_ALT          ------------       ------------       ------------      
 * GPIO245/PIO        GPSPI_IO0          ------------       ------------       ------------       ------------       ------------      
 * GPIO246/PIO        ------------       ------------       PWRGD_S0iX_ALT2    CTOUT1_ALT         ------------       ------------      
 ***************************************************************************************************/
    {BAT_PRSNT_N,        GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO240     
    {PD0_EC_USBC_INT_N,  GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO241     
    {PD1_EC_USBC_INT_N,  GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO242     
    {EC_SLT_PWRBRK_N,    GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO243     
    {EVAL_PWRGD,         GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO244     
    {SLP_S5_N,           GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO245     
    {EVAL_PRSNT_N_EC,    GPIO_INPUT,                                                 MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO246     


/***************************************************************************************************
 * FUN/PAD                                                                                                            default     
 * GPIO254/PIO        ------------       ------------       ------------       ------------       ------------       ------------      
 * GPIO255/PIO        UART1_RX_ALT       UART1_DSR#         ------------       ------------       ------------       ------------      
 ***************************************************************************************************/
    {MPM_EVENT_N,        GPIO_OUTPUT_HIGH | GPIO_OPEN_DRAIN,                         MCHP_GPIO_CTRL_PWRG_OFF    },    // GPIO254     
    {PD_PRSNT_N,         GPIO_INPUT | GPIO_INT_EDGE_BOTH,                            MCHP_GPIO_CTRL_PWRG_VTR_IO },    // GPIO255     

};

int __autoGen_initECGPIO (void )
{
    int ret = 0;
	ret = gpio_configure_array(AMDMEC1723_CFG, ARRAY_SIZE(AMDMEC1723_CFG));
    return ret;
}
/***********************************************************************
 *                                                                     *
 * Runtime GPIO settings                                               *
 *                                                                     *
 ***********************************************************************/

struct gpio_ec_config _s_AMDMEC1723_cfg_rtG3[] = {
    GPIO_RUNTIME_SWITCH_G3
};
struct gpio_ec_config _s_AMDMEC1723_cfg_rtS5S4[] = {
    GPIO_RUNTIME_SWITCH_S5S4
};
struct gpio_ec_config _s_AMDMEC1723_cfg_rtS3[] = {
    GPIO_RUNTIME_SWITCH_S3
};
struct gpio_ec_config _s_AMDMEC1723_cfg_rtS0[] = {
    GPIO_RUNTIME_SWITCH_S0
};

void __autoGen_runtimeGpioSwitching (enum system_power_state pwr_state ) {
    switch (pwr_state) {
        case SYSTEM_G3_STATE:   
			gpio_configure_array(_s_AMDMEC1723_cfg_rtG3, ARRAY_SIZE(_s_AMDMEC1723_cfg_rtG3));   
			break;
        case SYSTEM_S4_STATE:
        case SYSTEM_S5_STATE:
			gpio_configure_array(_s_AMDMEC1723_cfg_rtS5S4, ARRAY_SIZE(_s_AMDMEC1723_cfg_rtS5S4)); 
			break;
        case SYSTEM_S3_STATE:   
			gpio_configure_array(_s_AMDMEC1723_cfg_rtS3, ARRAY_SIZE(_s_AMDMEC1723_cfg_rtS3));   
			break;
        case SYSTEM_S0_STATE:
			gpio_configure_array(_s_AMDMEC1723_cfg_rtS0, ARRAY_SIZE(_s_AMDMEC1723_cfg_rtS0));
			break;  
        default:                                                   
			break;
    }
}

/***********************************************************************
 *                                                                     *
 * EC ACPI Space                                                       *
 *                                                                     *
 ***********************************************************************/

void __autogen_AcpiHandler_GIO0 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 3) return;

    if (isRead) {
        retVal |= gpio_read_pin( AC_PRSNT_N )           ? 0x01 : 0x00;	// GPIO175/CMP_VOUT1/PWM8_ALT
        retVal |= gpio_read_pin( EVAL_PWRGD )           ? 0x02 : 0x00;	// GPIO244/UART_CLK_ALT/PWROK_ALT
        retVal |= gpio_read_pin( EVAL_PRSNT_N_EC )      ? 0x04 : 0x00;	// GPIO246/PWRGD_S0iX_ALT2/CTOUT1_ALT
        retVal |= gpio_read_pin( EC_TPAD_TYP_GUARD_N )  ? 0x08 : 0x00;	// GPIO007/I2C03_SDA/PS2_CLK0B
        retVal |= gpio_read_pin( PD_PRSNT_N )           ? 0x10 : 0x00;	// GPIO255/UART1_RX_ALT/UART1_DSR#
        retVal |= gpio_read_pin( CHG_EC_PROCHOT_N )     ? 0x20 : 0x00;	// GPIO207/ADC07
        retVal |= gpio_read_pin( APU_EC_ALERT_N )       ? 0x40 : 0x00;	// GPIO036/RC_ID2/SPI0_MISO
        retVal |= gpio_read_pin( SYSTEM_S5_PG )         ? 0x80 : 0x00;	// GPIO143/I2C04_SDA/UART0_CTS#/SPI1_MISO/UART0_DTR#_ALT

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( AC_PRSNT_N ,          (retVal & 0x01) ? 1 : 0 );	// GPIO175/CMP_VOUT1/PWM8_ALT
        gpio_write_pin( EVAL_PWRGD ,          (retVal & 0x02) ? 1 : 0 );	// GPIO244/UART_CLK_ALT/PWROK_ALT
        gpio_write_pin( EVAL_PRSNT_N_EC ,     (retVal & 0x04) ? 1 : 0 );	// GPIO246/PWRGD_S0iX_ALT2/CTOUT1_ALT
        gpio_write_pin( EC_TPAD_TYP_GUARD_N , (retVal & 0x08) ? 1 : 0 );	// GPIO007/I2C03_SDA/PS2_CLK0B
        gpio_write_pin( PD_PRSNT_N ,          (retVal & 0x10) ? 1 : 0 );	// GPIO255/UART1_RX_ALT/UART1_DSR#
        gpio_write_pin( CHG_EC_PROCHOT_N ,    (retVal & 0x20) ? 1 : 0 );	// GPIO207/ADC07
        gpio_write_pin( APU_EC_ALERT_N ,      (retVal & 0x40) ? 1 : 0 );	// GPIO036/RC_ID2/SPI0_MISO
        gpio_write_pin( SYSTEM_S5_PG ,        (retVal & 0x80) ? 1 : 0 );	// GPIO143/I2C04_SDA/UART0_CTS#/SPI1_MISO/UART0_DTR#_ALT
    }
}

void __autogen_AcpiHandler_GIO1 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 4) return;

    if (isRead) {
        retVal |= gpio_read_pin( EC_TPAD_KB_BLON_N )    ? 0x01 : 0x00;	// GPIO010/I2C03_SCL/PS2_DAT0B
        retVal |= gpio_read_pin( EC_EVAL_CARD_PWREN )   ? 0x02 : 0x00;	// GPIO057/VCC_PWRGD/CMP_VIN0

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( EC_TPAD_KB_BLON_N ,   (retVal & 0x01) ? 1 : 0 );	// GPIO010/I2C03_SCL/PS2_DAT0B
        gpio_write_pin( EC_EVAL_CARD_PWREN ,  (retVal & 0x02) ? 1 : 0 );	// GPIO057/VCC_PWRGD/CMP_VIN0
    }
}

void __autogen_AcpiHandler_GIO2 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 5) return;

    if (isRead) {
        retVal |= gpio_read_pin( EC_SLT_PWRBRK_N )      ? 0x01 : 0x00;	// GPIO243/GPSPI_IO1
        retVal |= gpio_read_pin( EC_EVAL_19V_PWREN )    ? 0x04 : 0x00;	// GPIO142/I2C05_SCL/SPI1_MOSI/UART0_DSR#_ALT
        retVal |= gpio_read_pin( EC_EVAL_SLT_PWREN )    ? 0x20 : 0x00;	// GPIO106/PWROK/CMP_VREF1
        retVal |= gpio_read_pin( EC_EVAL_BOMACO_EN )    ? 0x40 : 0x00;	// GPIO043/SB-TSI_CLK
        retVal |= gpio_read_pin( ESPI_SAF_DETECT )      ? 0x80 : 0x00;	// GPIO067/VREF2_ADC

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( EC_SLT_PWRBRK_N ,     (retVal & 0x01) ? 1 : 0 );	// GPIO243/GPSPI_IO1
        gpio_write_pin( EC_EVAL_19V_PWREN ,   (retVal & 0x04) ? 1 : 0 );	// GPIO142/I2C05_SCL/SPI1_MOSI/UART0_DSR#_ALT
        gpio_write_pin( EC_EVAL_SLT_PWREN ,   (retVal & 0x20) ? 1 : 0 );	// GPIO106/PWROK/CMP_VREF1
        gpio_write_pin( EC_EVAL_BOMACO_EN ,   (retVal & 0x40) ? 1 : 0 );	// GPIO043/SB-TSI_CLK
        gpio_write_pin( ESPI_SAF_DETECT ,     (retVal & 0x80) ? 1 : 0 );	// GPIO067/VREF2_ADC
    }
}

void __autogen_AcpiHandler_GIO3 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 6) return;

    if (isRead) {
        retVal |= gpio_read_pin( EC_EVAL_AUX_RST_N )    ? 0x01 : 0x00;	// GPIO140/I2C06_SCL/ICT5/KSO17
        retVal |= gpio_read_pin( EC_LOM_AUX_RST_N )     ? 0x02 : 0x00;	// GPIO127/A20M/UART1_RTS#/UART0_CTS#_ALT
        retVal |= gpio_read_pin( EC_DT_SLT_AUX_RST_N )  ? 0x04 : 0x00;	// GPIO156/LED0
        retVal |= gpio_read_pin( EC_SD_AUX_RST_N )      ? 0x08 : 0x00;	// GPIO033/TACH3/RC_ID0
        retVal |= gpio_read_pin( EC_WWAN_AUX_RST_N )    ? 0x10 : 0x00;	// GPIO114/PS2_CLK0A/nEC_SCI
        retVal |= gpio_read_pin( EC_WLAN_AUX_RST_N )    ? 0x20 : 0x00;	// GPIO051/ICT1_TACH1/GTACH1

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( EC_EVAL_AUX_RST_N ,   (retVal & 0x01) ? 1 : 0 );	// GPIO140/I2C06_SCL/ICT5/KSO17
        gpio_write_pin( EC_LOM_AUX_RST_N ,    (retVal & 0x02) ? 1 : 0 );	// GPIO127/A20M/UART1_RTS#/UART0_CTS#_ALT
        gpio_write_pin( EC_DT_SLT_AUX_RST_N , (retVal & 0x04) ? 1 : 0 );	// GPIO156/LED0
        gpio_write_pin( EC_SD_AUX_RST_N ,     (retVal & 0x08) ? 1 : 0 );	// GPIO033/TACH3/RC_ID0
        gpio_write_pin( EC_WWAN_AUX_RST_N ,   (retVal & 0x10) ? 1 : 0 );	// GPIO114/PS2_CLK0A/nEC_SCI
        gpio_write_pin( EC_WLAN_AUX_RST_N ,   (retVal & 0x20) ? 1 : 0 );	// GPIO051/ICT1_TACH1/GTACH1
    }
}

void __autogen_AcpiHandler_GIO4 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 7) return;

    if (isRead) {
        retVal |= gpio_read_pin( CHG_ACOK )             ? 0x01 : 0x00;	// VCI_IN1#/GPIO162
        retVal |= gpio_read_pin( HW_LID_CLOSE_N )       ? 0x02 : 0x00;	// GPIO141/I2C05_SDA/SPI1_CLK/UART0_DCD#_ALT
        retVal |= gpio_read_pin( HDR_DOCK_IN_N )        ? 0x04 : 0x00;	// GPIO025/nEMI_INT/UART_CLK/UART1_RI#/TIN0
        retVal |= gpio_read_pin( BAT_PRSNT_N )          ? 0x08 : 0x00;	// GPIO240
        retVal |= gpio_read_pin( SMIn_INTn_TURNER_EC )  ? 0x10 : 0x00;	// GPIO002/PWM5/SHD_CS1#

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( CHG_ACOK ,            (retVal & 0x01) ? 1 : 0 );	// VCI_IN1#/GPIO162
        gpio_write_pin( HW_LID_CLOSE_N ,      (retVal & 0x02) ? 1 : 0 );	// GPIO141/I2C05_SDA/SPI1_CLK/UART0_DCD#_ALT
        gpio_write_pin( HDR_DOCK_IN_N ,       (retVal & 0x04) ? 1 : 0 );	// GPIO025/nEMI_INT/UART_CLK/UART1_RI#/TIN0
        gpio_write_pin( BAT_PRSNT_N ,         (retVal & 0x08) ? 1 : 0 );	// GPIO240
        gpio_write_pin( SMIn_INTn_TURNER_EC , (retVal & 0x10) ? 1 : 0 );	// GPIO002/PWM5/SHD_CS1#
    }
}


void Board_Gpio_AcpiHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	switch (ui8Idx)
	{
		case ACPI_GPIO_BASE:

			break;
		case ACPI_GPIO_BASE+1:

			break;
		case ACPI_GPIO_BASE+2:

			break;
		case ACPI_GPIO_BASE+3:
			__autogen_AcpiHandler_GIO0(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+4:
			__autogen_AcpiHandler_GIO1(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+5:
			__autogen_AcpiHandler_GIO2(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+6:
			__autogen_AcpiHandler_GIO3(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+7:
			__autogen_AcpiHandler_GIO4(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+8:
			board_ioexp_AcpiHandler_IOExp10(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+9:
			board_ioexp_AcpiHandler_IOExp11(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+10:
			board_ioexp_AcpiHandler_IOExp0(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+11:
			board_ioexp_AcpiHandler_IOExp1(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+12:
			board_ioexp_AcpiHandler_IOExp2(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+13:
			board_ioexp_AcpiHandler_IOExp3(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+14:
			board_ioexp_AcpiHandler_IOExp4(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+15:
			board_ioexp_AcpiHandler_IOExp5(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+16:
			board_ioexp_AcpiHandler_IOExp6(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+17:
			board_ioexp_AcpiHandler_IOExp7(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+18:
			board_ioexp_AcpiHandler_IOExp8(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+19:
			board_ioexp_AcpiHandler_IOExp9(isRead,ui8Idx,pui8Data);
			break;
		}

}