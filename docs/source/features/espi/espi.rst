.. _espi:

Enhanced Serial Peripheral Interface (eSPI)
***************
This document describes the EC eSPI firmware architecture for the system firmware feature. 
A system firmware feature impacts multiple firmware domain. 
The document will provide a detailed description of the how the firmware architecture for feature will be implemented and verified. 
This document also describes the interaction between domains.

Definitions
================================
-  x86 - Main processors executing the x86 Instruction Set Architecture
-  PSP - Platform Security Processor
-  PSP FW - Security firmware executed by the PSP
-  FCH - Fusion Controller Hub
-  EC - Embedded Controller 
-  eSPI - Enhanced Serial Peripheral Interface
-  OOB - Out Of Band Channel Interface
-  MAFS - General and Controller-Attached
-  CAFS - General and Controller-Attached
-  SAFS - Target Attached Flash Sharing Interface
-  TAFS - Target Attached Flash Sharing Interface
-  BARs - Base Address Registers

eSPI Peripheral Channel
***************

I/O Space Base Address Assignment Table
================================
The eSPI Peripheral Channel maps accesses in the 16-bit I/O address space into internal bus accesses to addresses occupied by the resident Host Logical Devices. The BAR defines which addresses in I/O space are claimed for each Logical Device.

In the EC system If the host enable the peripheral channel, EC will config the PnP BARs first and then config all sub-device BARs before EC report the peripheral channel ready signal to the Host. The following table lists the AMD CRB contributed assignment table.

   .. figure:: bar_assignment.PNG
      :width: 600px
      :name: bar_assignment

      Table 1-1 AMD I/O and SRAM Component BARs ASSIGNMENT TABLE

Software should ensure that no two BARs map the same eSPI I/O address. If two BARs do map to the same address. Then when an eSPI access is targeting the address with the BARs conflict, the BARs at the lowest internal address will be chosen.

   .. figure:: irq_assignment.PNG
      :width: 600px
      :name: irq_assignment

      Table 1-2 IRQ ASSIGNMENT TABLE

All enabled interrupt sources must be assigned a unique IRQ value in their registers. That is, IRQ numbers cannot be shared, and if two sources are assigned the same value, unpredictable results may occur. The value FFh, since it is the Disable encoding, is the only value that is allowed to appear in multiple registers.

The steps of config the eSPI I/O Component (Configuration Port) in code level.

- eSPI Peripheral Channel interrupt:

.. code-block:: c

   static void espi_pc_isr (const struct device *dev)

- Detect the Host enable target’s Peripheral Channel:

.. code-block:: c

   setup_espi_io_config (dev, MCHP_ESPI_IOBAR_INIT_DFLT);

- Config the I/O Component BARs and IRQ number assigned:

.. code-block:: c

   config_sub_devices(dev);
   xec_host_dev_init(dev);
   configure_sirq(dev);

- Or config the optional BARs in the UDC thread:

.. code-block:: c

   espihub_set_udc_port (espi_udc_status status)
   espi_xec_set_udc_port (espi_dev, status);


UDC UART DONGLE PRESENT - UART0 (I/O Component + VW IRQ)
================================
The EC system detects the signal of pin UART_DONGLE_PRSENT# to determine the UDC_UART_DONGLE_PRESENT status. 
If the board is in udc_uart_dongle_present case, EC will enable EC UART0 at COM1 and IRQ 4. 
The code interface is espihub_set_udc_port (ESPI_UDC_UARTDONGLE_PRESENT); 
and the handle code segment is as following:

.. code-block:: c

   case ESPI_UDC_UARTDONGLE_PRESENT:
      ESPI_IOM_REGS->IOHBAR[IOB_MBOX] = MCHP_ESPI_MBOX_BAR_ADDRESS;
      ESPI_IOM_REGS->IOHBAR[IOB_ACPI_EC4] = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS;
      ESPI_IOM_REGS->IOHBAR[IOB_UART0] = MCHP_ESPI_UART0_BAR_ADDRESS | MCHP_ESPI_IO_BAR_HOST_VALID;
      ESPI_IOM_REGS->SIRQ[SIRQ_UART0] = MCHP_UART_IRQ;

.. figure:: EC_UART.png
   :width: 600px
   :name: EC_UART

   Figure 1-3 UDC UART dongle present board design.

The setting of the UART0 BARs address is 0x03f8 and the UART HW controller function is as following table. 
The registers listed in the Runtime Register Summary table are for a single instance of the UART. 
Host access for each register listed in this table is defined as an offset in the Host address space to the Block's Base Address, as defined by the instance's Base Address Register.

The host will check the UART line status register if it's ready to accept a new char before sending the char. In the EC system the following callback function code that will handle the received the UART data.

.. code-block:: c

   static void udc_uart_rx_callback (const struct device *dev, void *user_data)

In the rest of the I/O component. The host access methods are same as this one.

UDC Universal Debug Card PRESENT - ACPI EC 4 & MailBox (I/O Component)
================================
The EC system detects the signal from io expander pin DBG_CARD_PSNT#_EC to determine the Universal Debug Card present status. 
If the board is in Universal Debug Card present case, EC will enable ACPI Embedded Controller interface (ACPI-ECI) and mailbox interface. 
The code interface is espihub_set_udc_port (ESPI_UDC_UDCPRESENT); and the handle code segment is as following:

.. code-block:: c

   case ESPI_UDC_UDCPRESENT:
      ESPI_EIO_BAR_REGS->EC_BAR_UART_0 = MCHP_ESPI_UART0_BAR_ADDRESS;
      ESPI_SIRQ_REGS->UART_0_SIRQ = MCHP_DISABLE_IRQ;
      ESPI_EIO_BAR_REGS->EC_BAR_MBOX = MCHP_ESPI_MBOX_BAR_ADDRESS | MCHP_ESPI_IO_BAR_HOST_VALID;
      ESPI_EIO_BAR_REGS->EC_BAR_ACPI_EC_4 = MCHP_ESPI_ACPI_EC4_DUMMY_BAR_ADDRESS |
                                             MCHP_ESPI_IO_BAR_HOST_VALID;
      ACPI_EC_4_REGS->OS_BYTE_CTRL = MCHP_ACPI_EC_BYTE_CTRL_4B_EN;

.. figure:: udc_present.png
   :width: 600px
   :name: udc_present

   Figure 1-4 UDC universal debug card present board design.

POSTCODE - PORT80 (I/O Component)
================================
The EC system config the PORT80 BARs to address 80h and enable this feature by default through the code segment init_p80bd0. 
The interrupt handler code interface is p80bd0_isr and the handle code segment is as following, the per char code arrive the interrupt will be trigger one times. 
The attribute register of the PORT80 controller will indicate the location of the char line, every interrupt data will be reported into the application register callback function app_udc_postcodeNotifier:

.. code-block:: c

   static void p80bd0_isr(const struct device *dev)
   {
      struct espi_xec_data *const data = (struct espi_xec_data *const)dev->data;
      struct p80bd_regs *p80regs = (struct p80bd_regs *) xec_p80bd0_cfg.regbase;
      struct espi_event evt = {ESPI_BUS_PERIPHERAL_NOTIFICATION, 0,  ESPI_PERIPHERAL_NODATA };
      int count = 8; /* limit ISR to 8 bytes */
      uint32_t dattr = p80regs->EC_DA;
      while ((dattr & MCHP_P80BD_ECDA_NE) && (count--)) {/* Not empty? */
         evt.evt_data = (dattr & 0xffu) | BIT(16);
         switch (dattr & MCHP_P80BD_ECDA_LANE_MSK) {
         case MCHP_P80BD_ECDA_LANE_0:
            evt.evt_details |= (ESPI_PERIPHERAL_INDEX_0 << 16) | ESPI_PERIPHERAL_DEBUG_PORT80;
            break;
         case MCHP_P80BD_ECDA_LANE_1:
            evt.evt_details |= (ESPI_PERIPHERAL_INDEX_1 << 16) |
                     ESPI_PERIPHERAL_DEBUG_PORT80;
            break;
         case MCHP_P80BD_ECDA_LANE_2:
            evt.evt_details |= (ESPI_PERIPHERAL_INDEX_2 << 16) |
                     ESPI_PERIPHERAL_DEBUG_PORT80;
            break;
         case MCHP_P80BD_ECDA_LANE_3:
            evt.evt_details |= (ESPI_PERIPHERAL_INDEX_3 << 16) |
                     ESPI_PERIPHERAL_DEBUG_PORT80;
            break;
         default:
            break;
         }
         if (evt.evt_details) {
            espi_send_callbacks(&data->callbacks, dev, evt);
            evt.evt_details = 0;
         }
      }
      mchp_xec_ecia_info_girq_src_clr(xec_p80bd0_cfg.ecia_info);
   }

The following code segment illustrates how to assembly the postcode data which is a callback function and registered through the interface espihub_add_postcode_handler(app_udc_postcodeNotifier);

.. code-block:: c

   void app_udc_postcodeNotifier(uint8_t port_index, uint8_t code)
   {
      switch (port_index) {
      case POSTCODE_PORT80:
         if (_s_port80_code != code) {
            _s_port80_code = code;
         }
         break;
      case POSTCODE_PORT81:
         if (_s_port81_code != code) {
            _s_port81_code = code;
         }
         break;
      case POSTCODE_PORT82:
         if (_s_port82_code != code) {
            _s_port82_code = code;
         }
         break;
      case POSTCODE_PORT83:
         if (_s_port83_code != code) {
            _s_port83_code = code;
         }
         break;
      default:
         break;
      }
      _s_lastPostCode = DWORD_FROM_PORTS(_s_port83_code, _s_port82_code, _s_port81_code, _s_port80_code);
      if (app_pseq_systemState() == SYSTEM_S0_STATE) {
         wake_udctask();
      }
   }

The following picture is HW designed, EC received the POSTCODE from the eSPI PORT80 peripheral channel and then EC send the POSTCODE number through the I2C physical bus into the ESP32 chip. 
The ESP32 chip directly control the four LEDs based on the EC provided data.

.. figure:: postcode_hw.PNG
   :width: 600px
   :name: postcode_hw

   Figure 1-5 The postcode led HW design.

ECRAM/Q-Event - ACPI EC 0 (I/O Component)
================================
The ACPI Embedded Controller Interface (ACPI-ECI) is a Host/EC Message Interface. 
The ACPI specification defines the standard hardware and software communications interface between the OS and an embedded controller. 
This interface allows the OS to support a standard driver that can directly communicate with the embedded controller, allowing other drivers within the system to communicate with and use the EC resources; for example, ECRAM and Q-Event code. 

The host arrived interrupt interface is static void acpi_ec0_ibf_isr (const struct device *dev), the callback function smchost_acpi_handler registered in application level. All host arrived data handle in this function.

The following steps are how to handle the ACPI-ECI data:

   1.	Check the IBF if the data in the queue buffer.
   2.	Check the CD to determine the data that is command or data? (The first data of the message always is the ACPI command as shown in the followinng table 1-6)
   3.	Refer to the ACPI command, EC need to generate the SCI to ackwnowledge the OS before performing the operation.

The following segment code illustrates the OS how to access the ECRAM through ACPI-ECI peirpheral I/O interface.

.. code-block:: c

   #define EC_SC   0x666
   #define EC_DATA 0x662
   #define EC_OBF  1
   #define EC_IBF  2
   #define EC_RETRY_CNT  5000

   uint8_t readIo8 (uint16_t Address)
   {
      uint8_t ret = 0;
      if (readIo (1, (uint32_t) Address, &ret))
         return ret;

      printf ("Fail to read IO %04x ...\n", Address);
      while (1);
   }

   void writeIo8 (uint16_t Address, uint8_t data)
   {
      writeIo (1, (uint32_t) Address, &data);
   }

   void wait4Ibe()
   {
      uint32_t retry = EC_RETRY_CNT;
   
      while(readIo8(EC_SC) & EC_IBF) {
         sleepUs (100);
         if (! retry) break;

         retry --;
      }
   }

   void wait4Obf ()
   {
      uint32_t retry = EC_RETRY_CNT;

      while(!(readIo8(EC_SC) & EC_OBF)) {
         sleepUs (100);
         if (! retry) break;

         retry --;
      }
   }

   uint8_t read_ec_ram (uint8_t index) {
      if (0xFF == readIo8(EC_SC)) {
         printf("[ERROR] Read EC_SC gets 0xFF from read_ec_ram ...\n");
         return 0xFF;
      }
      wait4Ibe ();
      writeIo8 (EC_SC, 0x80);
      wait4Ibe ();
      writeIo8 (EC_DATA, index);
      wait4Obf ();
      return readIo8 (EC_DATA);
   }

   void write_ec_ram (uint8_t index, uint8_t data) {
      if (0xFF == readIo8(EC_SC)) {
         printf("[ERROR] Read EC_SC gets 0xFF from write_ec_ram ...\n");
         return;
      }
      wait4Ibe ();
      writeIo8 (EC_SC, 0x81);
      wait4Ibe ();
      writeIo8 (EC_DATA, index);
      wait4Ibe ();
      writeIo8 (EC_DATA, data);
   }

.. figure:: acpi_interface3.png
   :width: 600px
   :name: acpi_interface3

   Table 1-33 The Supported ACPI Command Description

AMD Customized CMD - ACPI EC 1 (I/O Component)
================================
The usage of the ACPI EC 1 is same as the above chapter. 
This interface is designed to for debug and AMD customized command using and the BARs is 668h.

KEYBOARD - 8042 (I/O Component)
================================
The setting of the 8042 Emulated keyboard controller address is 0x0060 and the keyboard controller function is as following table. 
The data from the Host access handle in the code function kbc0_ibf_isr. 
The EC system will get the EC_DATA and EC_KBC_STS data and push it into application for further using. 
And the registered function is kbc_handler. 
The function interface kbc0_rd_req and kbc0_wr_req allow the EC to report the message to host. 

.. figure:: 8042_1.PNG
   :width: 600px
   :name: 8042_1

   Table 1-6 I/O Component 8042 Emulated Keyboard Controller register

.. figure:: 8042_2.png
   :width: 600px
   :name: 8042_2

   Table 1-7 The host read keyboard status instruction through the peripheral I/O component.

MMIO - SRAM
================================
In addition to mapping eSPI Peripheral Channel Memory transactions into the resident Logical Devices, 
Memory transactions can be mapped into any segment of internal address space, as configured by the SRAM BARs. 
Each segment has a size that is an integer power of 2, and can be for Host access that is read-only, read/write, or write-only, configured by EC firmware. 

The following code segment config the SRAM controller register for MMIO feature, and the SRAM's BAR is FEEC2000h. 
pls check above I/O and SRAM Component BARs ASSIGNMENT TABLE.

.. code-block:: c

   __attribute__ ((aligned (256))) uint8_t gs_eSpiMmioSpace [256];
   static int init_sram0(const struct device *dev)
   {
      struct espi_xec_config *const cfg = ESPI_XEC_CONFIG (dev);
      struct espi_iom_regs *regs = (struct espi_iom_regs *) cfg->base_addr;

      //SRAM Base Address Register Format, Internal Component
      regs->SRAMBAR [0].VACCSZ = CONFIG_MMIO_ACCESS;
      regs->SRAMBAR [0].EC_SRAM_BASE_LSH = ((uint32_t) gs_eSpiMmioSpace & 0xFFFF);
      regs->SRAMBAR [0].EC_SRAM_BASE_MSH = (((uint32_t) gs_eSpiMmioSpace >> 16) & 0xFFFF);

      //SRAM BASE ADDRESS REGISTERS (BARS)
      regs->HSRAMBAR [0]. ACCSZ = CONFIG_MMIO_ACCESS.
      regs->HSRAMBAR [0]. HBASE_LSH = ((uint32_t) CONFIG_MMIO_DECODE_RANGE & 0xFFFF);
      regs->HSRAMBAR [0]. HBASE_MSH = (((uint32_t) CONFIG_MMIO_DECODE_RANGE >> 16) & 0xFFFF);
      regs->HSRAMBAR [0]. RESERVED [0] = 0;
      regs->HSRAMBAR [0]. RESERVED [1] = 0;
      return 0;
   }

eSPI Virtual Wires Channel
***************

AMD Virtual Wire Register Assignments
================================
The following Virtual Wire Register assignments to defined Virtual Wires are made by default. These assignments are necessarily fixed so that relevant hardware connections may be made within the EC. 

The IDX column holds the Index Number common to the Virtual Wire grouping SRC[n] to the right.

The DIR column holds the direction: Up is Target-to-Controller, Down is Controller-to-Target.

The SRC columns [3:0] name the Virtual Wire that the corresponding CTVW/TCVW field defines.

The VW REG column names the specific Virtual Wire register assigned to this VW group.

The DEFAULT BITS [15:0] column holds the default setting that performs the association of the given register with the given VWire group. This set of bits declares:

   - The VWire Index number of the group, in bits [7:0].
   - The Reset Domain of the group, in bits [9:8].
   - The individual Reset States of the VWire members of the group, in bits [15:12].

This 16-bit field should never be altered, except temporarily for exceptional reasons, as it can break the HW functioning of the associated VWires, at either end of the eSPI bus.

   .. figure:: AMD_VW_REGISTER_ASSIGNMENTS.PNG
      :width: 600px
      :name: CANONICAL_VW_REGISTER_ASSIGNMENTS
      
      TABLE 2-1: CANONICAL VW REGISTER ASSIGNMENTS

The above VW table assignment you can config it in the code from the “mec172x-vw-routing. dtsi” file. 
The file path is ``“ZephyrEC\ecfwwork\zephyr_fork\dts\arm\microchip\mec172x\mec172x-vw-routing.dtsi”``, and the description as the following table 2-9.

   .. figure:: vw_dts.png
      :width: 600px
      :name: vw_dts

   .. figure:: vw_dts_des.png
      :width: 600px
      :name: vw_dts_des
            
      Table 2-2 The description of mchp-xec-espi-vw-routing

The eSPI vwire received event hander interface is vwire_handler. 
If you want to assign a specific VW for customized using it should assign the IRQ table in the code symbol m2s_vwires_isr and reassign the vw pin as following code segment so that the VW interrupt can handle in the code function vwire_handler. 
The common interface of VW read/write operation are espi_xec_receive_vwire and espi_xec_send_vwire.

   .. figure:: vw_crb.png
      :width: 600px
      :name: vw_crb

eSPI Out Of Band Channel
***************

eSPI Out Of Band Channel Interface Description
================================
The SMBus packets can be tunneled through eSPI as Out-Of-Band (OOB) messages. 
The whole SMBus packet is embedded inside the eSPI OOB message as data. 
Only SMBus block writes are tunneled through the eSPI OOB message. 
The following table and figure illustrate the usage of the OOB channel interface.

   .. figure:: oob_ch_cmd.png
      :width: 600px
      :name: oob_ch_cmd

      Table 3-1: OOB Channel Supported Command.

   .. figure:: oob_cycle_type.PNG
      :width: 600px
      :name: oob_cycle_type

      Table 3-2: OOB Channel Supported Cycle Type.

   .. figure:: oob_packet.png
      :width: 600px
      :name: oob_packet

      Figure 3-3: OOB (Tunneled SMBus) Message Packet Format

   .. figure:: oob_ch_status.PNG
      :width: 600px
      :name: oob_ch_status

      Table 3-4: OOB Channel Status Field.

   .. figure:: PUT_OOB.png
      :width: 600px
      :name: PUT_OOB
 
      Figure 3-5: PUT_OOB Operation.

   .. figure:: EC_ALERT.png
      :width: 600px
      :name: EC_ALERT
 
      Figure 3-6: EC Alert and update the status.

   .. figure:: GET_OOB.png
      :width: 600px
      :name: GET_OOB
 
      Figure 3-7: GET_OOB Operation.

eSPI Out Of Band Channel Usage
================================
The use of OOB differs from temperature monitoring techniques typical of I2C or PECI sensors. 
Instead of receiving nothing but responses to measurement commands sent from the EC, 
it is also possible for the EC to receive unsolicited OOB traffic from the Chipset for other reasons. 
To avoid confusion with commanded traffic, then, the OOB Channel's Receiver should be Enabled at all times by default, 
with a buffer designated in SRAM. On receiving an interrupt for incoming data, EC firmware should check first to determine whether it is a response to a command. 
The following code segment config the SRAM address into the receive and transmit register to store the coming message for OOB channel. 
The configuration enables the receive channel to receive the data any time. The interface of send and receive OOB message are espi_xec_send_oob and espi_xec_receive_oob. 
The interrupt handler is function espi_oob_rx_handler.

   .. figure:: oob_init.png
      :width: 600px
      :name: oob_init

eSPI Out Of Band Channel Communication protocol
================================

Introduction
-------------------------
This document outlines firmware support for SAFS implemented in an Embedded Controller (EC device) over eSPI as OUT-Of-Band (OOB) messages. 
All OOB messages and transaction must meet all these requirements detailed in this document that defined the rules of communication between the controller and target. 
Otherwise, the transaction is a don't care. 

The target device supports an OOB maximum 64 bytes data size. 
This requires any OOB message with a payload size greater than 64 bytes to be broken up into two messages. 
This interface is designed to support maximum 64 bytes data. 
First, the priority is to ensure your customization data design is in the number of ranges 64. 

.. note::
   This document assumes the maximum OOB data size is 64 bytes.

Instruction Header Description
-------------------------
The message context header is a common header contained in each of the transaction messages. It used to help the system manages the messages’ data flow and route the message to specific instance device. It consists of an Instruction, instance, data size, data command and data content. 
The phase of the message and data context illustrate in the following table 3-8.

   .. figure:: phase_name.PNG
      :width: 600px
      :name: phase_name
 
      Table 3-8: The Phase Name Description

Packet Data Format Description
-------------------------
This chapter illustrates the packet data format. 
It consists of message context and data context. 
The data context phase could be broken-up when it exceeds the OOB maximum size setting 64 Bytes, 
the data size phase indicates the data context length. 
The messages' format show in the following table 3-9.

.. figure:: controller_packet.PNG
   :width: 600px
   :name: controller_packet

       Table 3-9: The Controller Packet Format

The package is great than 64 bytes which will be broken-up into multiple packages. 
The data context could be assembled later until all broken-up data arrived. 
The broken-up messages' format show in the following table 3-10.

   .. figure:: controller_brockenup_packet.PNG
      :width: 600px
      :name: controller_brockenup_packet
 
      Table 3-10: The controller Broken-up Packet Format

Target Packet Description
-------------------------
The target packet has fixed enhanced status, and the data format is as the following table 3-11. 
The target status description is in the table 3-12. 
The COMPLETION_FLAG Bit [0] indicates the controller's operation if it's successful and all set bits will be clean after reading.

   .. figure:: target_packet.PNG
      :width: 600px
      :name: target_packet
 
      Table 3-11: The Target Packet Format

   .. figure:: target_enhanced_status.png
      :width: 600px
      :name: target_enhanced_packet
 
      Table 3-12: The target Enhanced_Status fields description.

Instruction Endings List Description
-------------------------
   .. figure:: instruction_phase.PNG
      :width: 600px
      :name: instruction_phase
 
      Table 3-13: The target Enhanced_Status fields description.

Controller Data Endings List Description
-------------------------
   .. figure:: controller_data_ending_list.PNG
      :width: 600px
      :name: controller_data_ending_list
 
      Table 3-14: The Controller Data Endings List.

Target Data Endings List
-------------------------
   .. figure:: target_data_ending_list.png
      :width: 600px
      :name: target_data_ending_list
 
      Table 3-15: The Target Data Endings List.

eRPMC calculation
-------------------------
   .. figure:: erpmc_calculation.PNG
      :width: 600px
      :name: erpmc_calculation
 
      Table 3-16: The eRPMC calculation formula definition.

   .. figure:: erpmc_calculation2.PNG
      :width: 600px
      :name: erpmc_calculation2
 
      Table 3-17: The eRPMC extended status definition.

eSPI Flash Channel
***************

PSP vs EC For MAFS Design
================================
Current AMD Master Attached Flash Sharing (MAFS) scheme involves x86 cores to be constantly interrupted to handle SPI Flash access. The SPI Flash accesses are mainly Write/Read/Erase. This is deemed as a performance degradation.

The requirement is to provide EC with a design solution which does not interrupt x86 cores but still allows EC to proper access SPI Flash.

This design specification focuses on PSP firmware solutions and expands its scope for EC or Super I/O usage. Throughout this design document, SPI Flash and SPI ROM will be used interchangeably. This design specification is also applicable for Super I/O.

Pre-requisites
================================
EC has physical access to GPIO pin GENINT1_L_AGPIO89_PSP_INTR0. 

SMU needs to honor the semaphore mechanism so that eSPI controller provides coordination of the access between PSP and SMU to avoid any race condition. 

AMD PSP Enabled EC eSPI SPI-ROM Access System workflow
================================

   .. figure:: psp_enabled_saf.PNG
      :width: 600px
      :name: psp_enabled_saf
 
      Figure 4-1: AMD PSP Enabled EC eSPI SPI-ROM Access System Overview

EC places SPI-ROM transactions into eSPI buffer. Depending on transaction types(write/read), EC shall follow the packet data format outlined and defined in Figure 4-1-3: Peripheral Memory Write Packet Data Format and Figure 5-4-1-4: Peripheral Memory Read Packet Data Format. 

EC toggles GPIO pin GENINT1_L_AGPIO89_PSP_INTR0 as door-bell signal to PSP. This door-bell signal is interrupt based which generates interrupt to PSP. PSP is responsible to configure the GPIO and FCH for interrupt to be properly generated to PSP. This involves initialization of GPIO, RSMU interrupt logics, setting FCH interrupt input enable bit, GENINT1_L_AGPIO89_PSP_INTR0 configurations, etc. The edge trigger mode is used. 

Once PSP receives this door-bell signal, it controls the eSPI controller to interact with EC.  PSP then consumes the eSPI buffer and faithfully conducts the SPI-ROM transaction through Rom Armor V2 Client version.  For detailed PSP-EC communication protocol, please refer to the section “PSP-EC eSPI controller communication protocol”.

The eSPI buffer size is configurable with maximum size of 128B. EC shall truncate and streamline its data transaction into multiple of 128B, if the entire data transaction size is bigger than 128B. 

   .. figure:: memory_write.png
      :width: 600px
      :name: memory_write
 
      Figure 4-2: Peripheral Memory Write Packet Data Format

   .. figure:: memory_read.png
      :width: 600px
      :name: memory_read
 
      Figure 4-3: Peripheral Memory Read Packet Data Format

   .. figure:: completion_wo_data.png
      :width: 600px
      :name: completion_wo_data
 
      Figure 4-4: Peripheral Memory or I/O Completion with and Without Data Packet Format

   .. figure:: fa_cmd.PNG
      :width: 600px
      :name: fa_cmd
 
      Figure 4-5: Flash Access Channel Supported Command.

   .. figure:: fa_cycle.PNG
      :width: 600px
      :name: fa_cycle
 
      Figure 4-6: Flash Access Channel Supported Cycle Type.

PSP-EC eSPI controller communication protocol
================================
The following protocol is used to facilitate PSP-EC communication via eSPI controller.

eSPI controller supports software-based Flash Rom sharing. eSPI controller hardware will automatically send down “GET_FLASH_NP” to fetch and store eSPI slave's flash requests (Flash read/write/erase) to register RX FIFO.

PSP checks if the FLASH_REQ_INT is raised as an indicator that EC has raises the request for access SPI-ROM.

   .. figure:: flash_req.png
      :width: 600px
      :name: flash_req

 SMU is also using eSPI. So, there is a need to use semaphore mechanism to coordinate the access to eSPI and thus avoids any race condition conflict. 
 PSP is the SW component outlined in below table.

    .. figure:: espi_misc.PNG
      :width: 600px
      :name: espi_misc

Once the semaphore is acquired, PSP then follows the PPR to: 

   - Acquire SPI-ROM transaction data in the eSPI buffer from EC.
   - Place back SPI-ROM transaction data back to the eSPI buffer for EC to consume. (E.g., EC wants to read access to SPI-ROM)

One is GET_FLASH_NP for upstream and PUT_FLASH_C for downstream access. Detailed steps are captured below in red. Note that PSP parses the structure defined in figure 2.

More specifically the length parameter is stored in below UPCMD_HDATA1 and UPCMD_HDATA2 field.

    .. figure:: UPCMD.png
      :width: 600px
      :name: UPCMD

The actual access to SPI-ROM is conducted via Rom Armor V2 Client version which is inside PSP.  The details of Rom Armor V2 is beyond the scope of this design specification. For more details of the Rom Armor V2, please refer to the NDA document of Rom Armor porting guide.

After Rom Armor V2 is used, PSP further responds back to EC by filling out eSPI data structure outlined in Figure3.  Again, the sequence in section in red is needed. 

Note that if the eSPI buffer size is configurable with maximum size of 128B. both EC and PSP truncate and streamline its data transaction into multiple of 128B when sending data back to EC, if the entire data transaction size is bigger than 128B. This involves write 1 (write 1 to clear) to FLASH_REQ_INT, so that the next packet can be properly sent. 

Security considerations: PSP securitizes and rejects any eSPI access request to PSP NV storage area in the SPI-ROM.  

    .. figure:: flash_seq.png
      :width: 600px
      :name: flash_seq

Note: w.r.t: “GPIO pin GENINT1_L_AGPIO89_PSP_INTR0 acts as door-bell signal for PSP”

   - For RMB, PSP uses GPIO89 as door-bell.
   - For PHX, PSP use internal register as door-bell, for PHX, eSPIx34 BIT7 is used as interrupt bit.
   - PSP - https://ontrack-internal.amd.com/browse/FWDEV-41486
   - EC - https://ontrack-internal.amd.com/browse/FWDEV-41487

SAFS Mode
================================

Boot from ESPI SAFS
================================
The existing design supports to boot from ROM per eSPI peripheral channel (memory read 32 or memory write 32), which is enabled by a strap to the design input espi_rom_strap. 
And now with SAFS channel implemented, it shall facilitate PSP or HOST to access MMIO with ROM address per SAFS flash channel, and a new strap option shall be added to enable this feature to a new design input espi_safs_strap (Note 1).

PSP or Host can always use MMIO read or write with ROM address to access ROM at any time, and controller shall take care to convert those MMIO read or write to SAFS protocol. 
For any Put_Flash_NP, controller will ensure it shall not be issued down to device until FLASH_NP_FREE becomes 1b. Once FLASH_C_AVAIL becomes 1b, controller shall automatically issue GET_FLASH_C to device to get it.

Note 1. Plz refer to FCH IOMUX for the strap setting as the following table.

    .. figure:: boot_from_saf.png
      :width: 600px
      :name: boot_from_saf

No eSPI Initialization Taken
================================
In the early stage of system boot, PSP or HOST might directly send MMIO read with ROM address to eSPI controller for offchip ROM fetching without any eSPI initialization taken.

As default, device behaves with:

   -	Non-Alert mode, Single I/O mode, 20MHz, CRC disabled, 16 bytes of wait time.
   -	Flash Access Channel Maximum Read Request Size as 64 bytes.
   -	Flash Access Channel Maximum Payload Size Slelected as 64 bytes
   -	Flash Block Erase Size as 4K bytes
   -	Flash Sharing Mode as HwInit
   -	Flash Access Channel Enable as disabled.

For the minimum setting to be required for boot from ROM, controller need take below action:

   1)	send in-band reset.
   2)	Send SET_CONFIGURATION to enable VW channel for device first (with data 0x1 and address 0x20), 
   3)	Then poll device VW channel readiness (to get 0x20[1] to become 1)
   4)	Send Platform Reset de-assertion VW to device (when ACPI negates PltRstB to controller)
   5)	Send SET_CONFIGURATION to set SAFS selected and enable Flash Channel for device (address 0x40 with data 0x0000_1925)
   6)	Poll device SAFS channel readiness (to get 0x40[1] to become 1)

Note: controller won't observe Alert input until tINIT is met.

Once these steps are done, controller can execute MMIO read from or write to SAFS ROM.

There's no timeline defined to poll and get the SAFS readiness from device, and a status register is added to tell which step the hardware initialization execution reaches.

    .. figure:: espi_reserved.PNG
      :width: 600px
      :name: espi_reserved

eSPI Configuration
================================
The sequence of eSPI configuration process.

    .. figure:: espi_config2.png
      :width: 600px
      :name: espi_config2

      Figure 4-7: Send In-Band-Reset.

    .. figure:: espi_config3.png
      :width: 600px
      :name: espi_config3

      Figure 4-8: SET_CONFIGURATION, offset_20H (Set Virtual Wire Channel Enable)

    .. figure:: espi_config4.png
      :width: 600px
      :name: espi_config3

      Figure 4-9: GET_CONFIGURATION, offset_20H (Get Virtual Wire Channel Is Not Ready)

    .. figure:: espi_config5.png
      :width: 600px
      :name: espi_config5

      Figure 4-10: GET_CONFIGURATION, offset_20H (Get Virtual Wire Channel Is Ready)

    .. figure:: espi_config6.png
      :width: 600px
      :name: espi_config6

      Figure 4-11: PUT_VWIRE (dessert VW ESPI_VWIRE_SIGNAL_PLTRST)

    .. figure:: espi_config7.png
      :width: 600px
      :name: espi_config7

      Figure 4-12: SET_CONFIGURATION, offset_40H (Set Flash Channel Enable)

    .. figure:: espi_config8.png
      :width: 600px
      :name: espi_config8

      Figure 4-13: GET_CONFIGURATION, offset_40H (Get Flash Channel Is Not Ready)

    .. figure:: espi_config9.png
      :width: 600px
      :name: espi_config9

      Figure 4-14: GET_CONFIGURATION, offset_40H (Get Flash Channel Is Ready)

    .. figure:: espi_config10.png
      :width: 600px
      :name: espi_config10

      Figure 4-15: PUT_FLASH_NP (Read SPI_ROM Address 0x0020000 if it's SAFS mode)

    .. figure:: espi_config11.png
      :width: 600px
      :name: espi_config11

      Figure 4-16: GET_VWIRE (EC Send ESPI_VWIRE_SIGNAL_SLV_BOOT_DONE & ESPI_VWIRE_SIGNAL_SLV_BOOT_STS)
