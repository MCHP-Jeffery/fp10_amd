/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __MCHP_UART_H__
#define __MCHP_UART_H__

#define UART0            0
#define UART1            1
#define UART0_BASE       0x400F2400UL
#define UART1_BASE       0x400F2800UL

#define     __I     volatile             /*!< Defines 'read only' permissions */
#define     __O     volatile             /*!< Defines 'write only' permissions */
#define     __IO    volatile             /*!< Defines 'read / write' permissions */
/**
  * @brief The 16550 UART (Universal Asynchronous Receiver/Transmitter) is a
 full-function Two Pin Serial Port that supports the standard RS-232 Interface.  (UART0)
  */

typedef struct {                                    /*!< (@ 0x400F2400) UART0 Structure                                        */
  
  union {
    __IO uint8_t   BAUDRATE_LSB;                    /*!< (@ 0x400F2400) UART Programmable BAUD Rate Generator (LSB) Register
                                                         (DLAB=1)                                                              */
    __I  uint8_t   RX_DATA_TX_DATA;                 /*!< (@ 0x400F2400) UART Receive (Read) / Transmit (Write) Buffer
                                                         Register (DLAB=0)                                                     */
    __O  uint8_t   TX_DATA;                         /*!< (@ 0x400F2400) UART Transmit Buffer Register                          */
    __I  uint8_t   RX_DATA;                         /*!< (@ 0x400F2400) UART Receive Buffer Register                           */
  };
  
  union {
    union {
      __IO uint8_t   INT_EN;                        /*!< (@ 0x400F2401) UART Interrupt Enable Register (DLAB=0)                */
      
      struct {
        __IO uint8_t   ERDAI    :  1;               /*!< [0..0] ERDAI This bit enables the Received Data Available Interrupt
                                                         (and timeout interrupts in the FIFO mode) when set to logic
                                                          '1'.                                                                 */
        __IO uint8_t   ETHREI   :  1;               /*!< [1..1] ETHREI This bit enables the Transmitter Holding Register
                                                         Empty Interrupt when set to logic '1'.                                */
        __IO uint8_t   ELSI     :  1;               /*!< [2..2] ELSI This bit enables the Received Line Status Interrupt
                                                         when set to logic '1'.                                                */
        __IO uint8_t   EMSI     :  1;               /*!< [3..3] EMSI This bit enables the MODEM Status Interrupt when
                                                         set to logic '1'.                                                     */
      } INT_EN_b;                                   /*!< [4] BitSize                                                           */
    };
    __IO uint8_t   BAUDRATE_MSB;                    /*!< (@ 0x400F2401) UART Programmable BAUD Rate Generator (MSB) Register
                                                         (DLAB=1). [6:0] BAUD_RATE_DIVISOR_MSB, [7:7] BAUD_CLK_SEL 
                                                          1=If CLK_SRC is '0', the baud clock is derived from the 1.8432MHz_Clk.
                                                          If CLK_SRC is '1', this bit has no effect
                                                          0=If CLK_SRC is '0', the baud clock is derived from the 24MHz_Clk.
                                                          If CLK_SRC is '1', this bit has no effect                            */
  };
  
  union {
    union {
      __IO uint8_t   INT_ID;                        /*!< (@ 0x400F2402) UART Interrupt Identification Register                 */
      
      struct {
        __I  uint8_t   IPEND    :  1;               /*!< [0..0] IPEND This bit can be used in either a hardwired prioritized
                                                         or polled environment to indicate whether an interrupt is pending.
                                                                                                                               */
        __I  uint8_t   INTID    :  3;               /*!< [1..3] INTID These bits identify the highest priority interrupt
                                                         pending                                                               */
             uint8_t            :  2;
        __I  uint8_t   FIFO_EN  :  2;               /*!< [6..7] These two bits are set when the FIFO CONTROL Register
                                                         bit 0 equals 1.                                                       */
      } INT_ID_b;                                   /*!< [8] BitSize                                                           */
    };
    
    union {
      __IO uint8_t   FIFO_CR;                       /*!< (@ 0x400F2402) UART FIFO Control Register                             */
      
      struct {
        __O  uint8_t   EXRF     :  1;               /*!< [0..0] EXRF Enable XMIT and RECV FIFO.                                */
        __O  uint8_t   CLEAR_RECV_FIFO:  1;         /*!< [1..1] CLEAR_RECV_FIFO Setting this bit to a logic '1' clears
                                                         all bytes in the RCVR FIFO and resets its counter logic to '0'.
                                                                                                                               */
        __O  uint8_t   CLEAR_XMIT_FIFO:  1;         /*!< [2..2] CLEAR_XMIT_FIFO Setting this bit to a logic '1' clears
                                                         all bytes in the XMIT FIFO and resets its counter logic to '0'
                                                          . The shift register is not cleared. This bit is self-clearing.
                                                                                                                               */
        __IO uint8_t   DMA_MODE_SELECT:  1;         /*!< [3..3] DMA_MODE_SELECT Writing to this bit has no effect on
                                                         the operation of the UART. The RXRDY and TXRDY pins are not
                                                          available on this chip.                                              */
             uint8_t            :  2;
        __IO uint8_t   RECV_FIFO_TRIGGER_LEVEL:  2; /*!< [6..7] RECV_FIFO_TRIGGER_LEVEL These bits are used to set the
                                                         trigger level for the RCVR FIFO interrupt.                            */
      } FIFO_CR_b;                                  /*!< [8] BitSize                                                           */
    };
  };
  
  union {
    __IO uint8_t   LINE_CR;                         /*!< (@ 0x400F2403) UART Line Control Register                             */
    
    struct {
      __IO uint8_t   WORD_LENGTH:  2;               /*!< [0..1] WORD_LENGTH These two bits specify the number of bits
                                                         in each transmitted or received serial character.                     */
      __IO uint8_t   STOP_BITS  :  1;               /*!< [2..2] STOP_BITS This bit specifies the number of stop bits
                                                         in each transmitted or received serial character.                     */
      __IO uint8_t   ENABLE_PARITY:  1;             /*!< [3..3] ENABLE_PARITY Parity Enable bit.                               */
      __IO uint8_t   PARITY_SELECT:  1;             /*!< [4..4] PARITY_SELECT Even Parity Select bit.                          */
      __IO uint8_t   STICK_PARITY:  1;              /*!< [5..5] STICK_PARITY Stick Parity bit.                                 */
      __IO uint8_t   BREAK_CONTROL:  1;             /*!< [6..6] BREAK_CONTROL Set Break Control bit                            */
      __IO uint8_t   DLAB       :  1;               /*!< [7..7] DLAB Divisor Latch Access Bit (DLAB).                          */
    } LINE_CR_b;                                    /*!< [8] BitSize                                                           */
  };
  
  union {
    __IO uint8_t   MODEM_CR;                        /*!< (@ 0x400F2404) UART Modem Control Register                            */
    
    struct {
      __IO uint8_t   DTR        :  1;               /*!< [0..0] DTR This bit controls the Data Terminal Ready (nDTR)
                                                         output.                                                               */
      __IO uint8_t   RTS        :  1;               /*!< [1..1] RTS This bit controls the Request To Send (nRTS) output.
                                                                                                                               */
      __IO uint8_t   OUT1       :  1;               /*!< [2..2] OUT1 This bit controls the Output 1 (OUT1) bit.                */
      __IO uint8_t   OUT2       :  1;               /*!< [3..3] OUT2 This bit is used to enable an UART interrupt.             */
      __IO uint8_t   LOOPBACK   :  1;               /*!< [4..4] LOOPBACK This bit provides the loopback feature for diagnostic
                                                         testing of the Serial Port.                                           */
    } MODEM_CR_b;                                   /*!< [5] BitSize                                                           */
  };
  
  union {
    __I  uint8_t   LINE_STS;                        /*!< (@ 0x400F2405) UART Line Status Register                              */
    
    struct {
      __I  uint8_t   DATA_READY :  1;               /*!< [0..0] DATA_READY Data Ready. It is set to a logic '1' whenever
                                                         a complete incoming character has been received and transferred
                                                          into the Receiver Buffer Register or the FIFO                        */
      __I  uint8_t   OVERRUN    :  1;               /*!< [1..1] OVERRUN Overrun Error.                                         */
      __I  uint8_t   PE         :  1;               /*!< [2..2] PARITY ERROR Parity Error.                                     */
      __I  uint8_t   FRAME_ERROR:  1;               /*!< [3..3] FRAME_ERROR Framing Error.                                     */
      __I  uint8_t   BREAK_INTERRUPT:  1;           /*!< [4..4] BREAK_INTERRUPT Break Interrupt.                               */
      __I  uint8_t   TRANSMIT_EMPTY:  1;            /*!< [5..5] TRANSMIT_EMPTY Transmitter Holding Register Empty Bit
                                                         5 indicates that the Serial Port is ready to accept a new character
                                                          for transmission.                                                    */
      __I  uint8_t   TRANSMIT_ERROR:  1;            /*!< [6..6] Transmitter Empty. Bit 6 is set to a logic '1' whenever
                                                         the Transmitter Holding Register (THR) and Transmitter Shift
                                                          Register (TSR) are both empty.                                       */
      __I  uint8_t   FIFO_ERROR :  1;               /*!< [7..7] FIFO_ERROR                                                     */
    } LINE_STS_b;                                   /*!< [8] BitSize                                                           */
  };
  
  union {
    __I  uint8_t   MODEM_STS;                       /*!< (@ 0x400F2406) UART Modem Status Register                             */
    
    struct {
      __I  uint8_t   CTS        :  1;               /*!< [0..0] CTS Delta Clear To Send (DCTS).                                */
      __I  uint8_t   DSR        :  1;               /*!< [1..1] DSR Delta Data Set Ready (DDSR).                               */
      __I  uint8_t   RI         :  1;               /*!< [2..2] RI Trailing Edge of Ring Indicator (TERI).                     */
      __I  uint8_t   DCD        :  1;               /*!< [3..3] DCD Delta Data Carrier Detect (DDCD).                          */
      __IO uint8_t   nCTS       :  1;               /*!< [4..4] nCTS This bit is the complement of the Clear To Send
                                                         (nCTS) input.                                                         */
      __IO uint8_t   nDSR       :  1;               /*!< [5..5] This bit is the complement of the Data Set Ready (nDSR)
                                                         input.                                                                */
      __IO uint8_t   nRI        :  1;               /*!< [6..6] nRI This bit is the complement of the Ring Indicator
                                                         (nRI) input.                                                          */
      __IO uint8_t   nDCD       :  1;               /*!< [7..7] nDCD This bit is the complement of the Data Carrier Detect
                                                         (nDCD) input.                                                         */
    } MODEM_STS_b;                                  /*!< [8] BitSize                                                           */
  };
  __IO uint8_t   SCRATCHPAD;                        /*!< (@ 0x400F2407) UART Scratchpad Register This 8 bit read/write
                                                         register has no effect on the operation of the Serial Port.
                                                          It is intended as a scratchpad register to be used by the programmer
                                                          to hold data temporarily.                                            */
  __I  uint32_t  RESERVED[202];
  __IO uint8_t   ACTIVATE;                          /*!< (@ 0x400F2730) UART Activate Register. [0:0] ACTIVATE When this
                                                         bit is 1, the UART logical device is powered and functional.
                                                          When this bit is 0, the UART logical device is powered down
                                                          and inactive.                                                        */
  __I  uint8_t   RESERVED1[191];
  
  union {
    __IO uint8_t   CONFIG;                          /*!< (@ 0x400F27F0) UART Config Select Register                            */
    
    struct {
      __IO uint8_t   CLK_SRC    :  1;               /*!< [0..0] CLK_SRC 1=The UART Baud Clock is derived from an external
                                                         clock source, 0=The UART Baud Clock is derived from one of the
                                                          two internal clock sources                                           */
      __IO uint8_t   POWER      :  1;               /*!< [1..1] POWER 1=The RESET reset signal is derived from nSIO_RESET,
                                                         0=The RESET reset signal is derived from VCC1_RESET                   */
      __IO uint8_t   POLARITY   :  1;               /*!< [2..2] POLARITY 1=The UART_TX and UART_RX pins functions are
                                                         inverted, 0=The UART_TX and UART_RX pins functions are not inverted
                                                                                                                               */
    } CONFIG_b;                                     /*!< [3] BitSize                                                           */
  };
} UART0_Type;

#define UART0_DEV                           ((UART0_Type              *) UART0_BASE)

typedef enum {
	MD_UART_EM_BAUDRATE__600     = 192,
	MD_UART_EM_BAUDRATE__1200    = 96,
	MD_UART_EM_BAUDRATE__3600    = 32,
	MD_UART_EM_BAUDRATE__4800    = 24,
	MD_UART_EM_BAUDRATE__9600    = 12,
	MD_UART_EM_BAUDRATE__19200   = 6,
	MD_UART_EM_BAUDRATE__115200  = 1,

	MD_UART_EM_BAUDRATE__125000  = 0x8000 + 12,
	MD_UART_EM_BAUDRATE__187500  = 0x8000 + 8,
	MD_UART_EM_BAUDRATE__500000  = 0x8000 + 3,
	MD_UART_EM_BAUDRATE__1500000 = 0x8000 + 1,
} MD_UART_EM_BAUDRATE;

typedef enum {
	MD_UART_EM_DATABITS__5       = 0,
	MD_UART_EM_BAUDRATE__6       = 1,
	MD_UART_EM_BAUDRATE__7       = 2,
	MD_UART_EM_BAUDRATE__8       = 3,
} MD_UART_EM_DATABITS;

typedef enum {
	MD_UART_EM_STOPBITS__1       = 0,
	MD_UART_EM_STOPBITS__1P5_2   = 1,
} MD_UART_EM_STOPBITS;

/* Single byte mode */
void md_uart_enable( uint8_t port, MD_UART_EM_BAUDRATE speed, MD_UART_EM_DATABITS dataBits, MD_UART_EM_STOPBITS stopBits, bool toSwapTxRx);
void md_uart_disable(uint8_t port);

#define _UART_PUTC_(c)  while(UART0_DEV->LINE_STS_b.TRANSMIT_EMPTY == 0);UART0_DEV->TX_DATA = (unsigned char)(c)

#endif // end of __MCHP_UART_H__

