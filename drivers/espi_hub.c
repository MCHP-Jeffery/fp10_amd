/**
* Copyright (c) 2019 Intel Corporation
* Modifications copyright (c) 2023 Advanced Micro Devices, Inc.
*/

#include <logging/log.h>
#include <drivers/espi.h>
#include "espi_hub.h"
#include "board_config.h"
#include "espioob_mngr.h"
#include "board_config.h"
#include "acpi.h"
#ifdef CONFIG_ESPI_SAF
#include "saf_config.h"
#endif
#ifdef CONFIG_ECDBGI_SUPPORT
#include "ec_debug.h"
#endif
LOG_MODULE_REGISTER(espihub, CONFIG_ESPIHUB_LOG_LEVEL);

#ifdef ENABLE_ESPI_LTR
/* LTR requirement enable */
#define ESPI_LTR_REQ_ENABLE		1U
/* LTR latency value in unit of scale */
#define ESPI_LTR_LATENCY		2U
#endif

/* vw flags for ECRAM debug */
uint32_t g_u32_vw_SlpMscCounter = 0;
uint32_t g_u32_vw_SlpZ8Counter = 0;
uint32_t g_u32_vw_SlpZ9Counter = 0;
uint32_t g_u32_vw_SlpZ10Counter = 0;
uint32_t g_u32_vw_SMIOUTnCounter = 0;
uint32_t g_u32_vw_NMIOUTnCounter = 0;

/* true: indicates SoC in Zx; It doesn't indicate S0i3 */
static bool _s_SocZxFlag = false;

static const struct device *espi_dev;
static struct espihub_context hub;
static espi_warn_handler_t warn_handlers[ESPIHUB_MAX_HANDLER_INDEX];
static espi_state_handler_t state_handler;
static espi_acpi_handler_t acpi_handlers[MAX_ACPI_HANDLERS];
static espi_kbc_handler_t kbc_handler;
static espi_postcode_handler_t postcode_handler;
#ifdef CONFIG_UDC_MANAGEMENT
static espi_get_udc_init_status_handler_t get_udc_init_status_handler;
#endif
#ifdef CONFIG_KSCAN_EC
static espi_S0i3SelfRestore_handler_t S0i3SelfRestore_handler;
#endif/* CONFIG_KSCAN_EC */
extern uint8_t gs_eSpiMmioSpace[256];

/* eSPI CH ready */
static struct k_work_poll espi_work;
static struct k_poll_event espi_work_event;
static struct k_poll_signal espi_work_signal;
static uint8_t _s_u8_espiEventStatus = 0;

/* Registration from other modules */
int espihub_add_state_handler(espi_state_handler_t handler)
{
	__ASSERT(handler, "Handler shouldn't be NULL");
	if (state_handler) {
		LOG_ERR("Only 1 state handler supported");
		return -EINVAL;
	}

	state_handler = handler;
	return 0;
}

int espihub_add_warn_handler(enum espihub_handler type,
			      espi_warn_handler_t handler)
{
	__ASSERT(handler, "Handler shouldn't be NULL");
	if (warn_handlers[type]) {
		LOG_ERR("Only warn %d handler supported", type);
		return -EINVAL;
	}

	warn_handlers[type] = handler;
	return 0;
}

/**
 * @brief Reset the Zx status flag
 *
 * Reset Zx status flag. Should be called in power on reset and system reset.
 *
 */
void espihub_onReset(void)
{
	_s_SocZxFlag = false;
}

int espihub_add_acpi_handler(enum espihub_acpi_handler type,
			      espi_acpi_handler_t handler)
{
	__ASSERT(handler, "Handler shouldn't be NULL");
	if (acpi_handlers[type]) {
		LOG_ERR("Only 1 ACPI %d handler supported", type);
		return -EINVAL;
	}

	acpi_handlers[type] = handler;
	return 0;
}

int espihub_add_kbc_handler(espi_kbc_handler_t handler)
{
	__ASSERT(handler, "Handler shouldn't be NULL");
	if (kbc_handler) {
		LOG_ERR("Only 1 KBC handler supported");
		return -EINVAL;
	}

	kbc_handler = handler;
	return 0;
}

int espihub_add_postcode_handler(espi_postcode_handler_t handler)
{
	__ASSERT(handler, "Handler shouldn't be NULL");
	if (postcode_handler) {
		LOG_ERR("Only 1 postcode handler supported");
		return -EINVAL;
	}

	postcode_handler = handler;
	return 0;
}

/* Status */
enum boot_config_mode espihub_boot_mode(void)
{
	return hub.spi_boot_mode;
}

bool espihub_reset_status(void)
{
	return hub.espi_rst_sts;
}

static void host_warn_handler(uint32_t signal, uint32_t status)
{
	LOG_DBG("%s", __func__);
	switch (signal) {
	case ESPI_VWIRE_SIGNAL_PLTRST:
		LOG_INF("PLT_RST changed %d", status);
		if (warn_handlers[ESPIHUB_PLATFORM_RESET]) {
			warn_handlers[ESPIHUB_PLATFORM_RESET](status);
		} else {
			LOG_WRN("No PLT_RST handler registered");
		}
		break;
	case ESPI_VWIRE_SIGNAL_HOST_RST_WARN:
		if (warn_handlers[ESPIHUB_RESET_WARNING]) {
			warn_handlers[ESPIHUB_RESET_WARNING](status);
		} else {
			LOG_WRN("No Host rst handler registered");
		}
		LOG_INF("Send ACK HOST RST %d", status);
		espi_send_vwire(espi_dev, ESPI_VWIRE_SIGNAL_HOST_RST_ACK,
				status);
		break;
	case ESPI_VWIRE_SIGNAL_OOB_RST_WARN:
		LOG_INF("Send OOB_RST_ACK %d", status);
		espi_send_vwire(espi_dev, ESPI_VWIRE_SIGNAL_OOB_RST_ACK,
				status);
		break;
	default:
		LOG_ERR("Host warning unhandled %d", signal);
		break;
	}
}

/* eSPI bus event handler */
static void espi_reset_handler(const struct device *dev,
			       struct espi_callback *cb,
			       struct espi_event event)
{
	LOG_WRN("%s", __func__);
	if (event.evt_type == ESPI_BUS_RESET) {
		hub.espi_rst_sts = event.evt_data;
		LOG_INF("eSPI BUS reset %d", event.evt_data);
		if (warn_handlers[ESPIHUB_BUS_RESET]) {
			warn_handlers[ESPIHUB_BUS_RESET](event.evt_data);
			espihub_evtFaNotReady();
		} else {
			LOG_WRN("No bus reset handler registered");
		}

		// espihub_set_udc_port(get_udc_init_status_handler());
	}
}

/* eSPI logical channels enable/disable event handler */
static void espi_ch_handler(const struct device *dev, struct espi_callback *cb,
			    struct espi_event event)
{
#ifdef ENABLE_ESPI_LTR
	int ltr_status;
#endif

	LOG_DBG("%s", __func__);
	if (event.evt_type == ESPI_BUS_EVENT_CHANNEL_READY) {
		if (event.evt_details == ESPI_CHANNEL_VWIRE) {
#ifdef CONFIG_UDC_MANAGEMENT
			espihub_set_udc_port(get_udc_init_status_handler());
			espihub_mimic_tx_buffer_empty();
#endif
#ifdef CONFIG_KSCAN_EC
			S0i3SelfRestore_handler();
#endif/* CONFIG_KSCAN_EC */
			LOG_INF("VW channel ready: %d", event.evt_data);
			hub.host_vw_ready = event.evt_data;
			/*
			 * send vw_SLAVE_BOOT_LOAD_STATUS and vw_SLAVE_BOOT_LOAD_DONE when
			 * both flash and VW channels are ready
			 */
			espihub_evtVwReady();
		}
#ifdef CONFIG_ESPI_OOB_CHANNEL_RX_ASYNC
		if (event.evt_details == ESPI_CHANNEL_OOB) {
			/* OOB status change */
			if (event.evt_data & 0x02) {
				/* OOB channel is ready */
				if (event.evt_data & 0x01) {
					app_espi_oob_reset();
				} else {
					/* OOB channel is not ready */
				}
			}
		}
#endif
#ifdef CONFIG_ESPI_FLASH_CHANNEL
		if (event.evt_details == ESPI_CHANNEL_FLASH) {
			#ifdef CONFIG_ESPI_SAF
			int level = gpio_read_pin(ESPI_SAF_DETECT);
			LOG_WRN("ESPI_SAF_DETECT %d", level);
			if (level < 0) {
					LOG_WRN("Fail to read HW strap");
			}
			if (level) {
					LOG_INF("Enable shared ROM mode: SAFS");
					initialize_saf_bridge();
			} else {
					LOG_WRN("Enable shared ROM mode: MAF");
			}
			#endif
			/* FC status change */
			if (event.evt_data & 0x02) {
				/* Flash channel is ready */
				if (event.evt_data & 0x01) {
					espihub_evtFaReady();
				} else {
					/* Flash channel is not ready */
					espihub_evtFaNotReady();
				}
			}
		}
#endif
		if (event.evt_details == ESPI_CHANNEL_PERIPHERAL) {
			LOG_INF("PH channel is ready");
#ifdef CONFIG_UDC_MANAGEMENT
			espihub_set_udc_port(get_udc_init_status_handler());
			espihub_mimic_tx_buffer_empty();
#endif
		}
	}
}

/* eSPI vwire received event handler */
static void vwire_handler(const struct device *dev, struct espi_callback *cb,
			  struct espi_event event)
{
	LOG_INF("VWire %d sts: %d", event.evt_details, event.evt_data);
	if (event.evt_type == ESPI_BUS_EVENT_VWIRE_RECEIVED) {
		switch (event.evt_details) {
		case ESPI_VWIRE_SIGNAL_PLTRST:
			host_warn_handler(event.evt_details, event.evt_data);
			break;
		case ESPI_VWIRE_SIGNAL_SLP_S3:
		case ESPI_VWIRE_SIGNAL_SLP_S4:
		case ESPI_VWIRE_SIGNAL_SLP_S5:
			LOG_INF("SLP %d changed %d", event.evt_details,
				event.evt_data);
			if (state_handler) {
				state_handler(event.evt_details,
					      event.evt_data);
			} else {
				LOG_WRN("No state handler registered");
			}
			break;
		case ESPI_VWIRE_SIGNAL_HOST_RST_WARN:
		case ESPI_VWIRE_SIGNAL_OOB_RST_WARN:
			host_warn_handler(event.evt_details, event.evt_data);
			break;
		case ESPI_VWIRE_SIGNAL_SMIOUT:
			LOG_DBG("VW_ISR vw_NMIOUTn %d", event.evt_data);
			g_u32_vw_SMIOUTnCounter++;
			break;
		case ESPI_VWIRE_SIGNAL_NMIOUT:
			LOG_DBG("VW_ISR vw_SMIOUTn %d", event.evt_data);
			g_u32_vw_NMIOUTnCounter++;
			break;
		case ESPI_VWIRE_SIGNAL_SPI_ROM_GNT:
			break;
		case ESPI_VWIRE_SIGNAL_SLP_MSC:
			LOG_DBG("VW_ISR vw_SLP_MSC %d", event.evt_data);
			g_u32_vw_SlpMscCounter++;
			break;
		case ESPI_VWIRE_SIGNAL_Z8:
			LOG_DBG("VW_ISR vw_SLP_Z8 %d", event.evt_data);
			g_u32_vw_SlpZ8Counter++;
			/* update Zx flag in interrupt context */
			_s_SocZxFlag = !!(event.evt_data);
			break;
		case ESPI_VWIRE_SIGNAL_Z9:
			LOG_DBG("VW_ISR vw_SLP_Z9 %d", event.evt_data);
			g_u32_vw_SlpZ9Counter++;
			/* update Zx flag in interrupt context */
			_s_SocZxFlag = !!(event.evt_data);
			break;
		case ESPI_VWIRE_SIGNAL_Z10:
			LOG_DBG("VW_ISR vw_SLP_Z10 %d", event.evt_data);
			g_u32_vw_SlpZ10Counter++;
			/* update Zx flag in interrupt context */
			_s_SocZxFlag = !!(event.evt_data);
			break;
		case ESPI_VWIRE_SIGNAL_SUS_STAT:
			LOG_DBG("VW_ISR vw_sus_stat %d", event.evt_data);
			break;
		default:
			LOG_WRN("Unhandled VWire %d", event.evt_details);
			break;
		}
	}
}

/* eSPI peripheral channel notifications handler */
static void periph_handler(const struct device *dev, struct espi_callback *cb,
			   struct espi_event event)
{
	uint8_t periph_type;
	uint8_t periph_index;

	periph_type = ESPI_PERIPHERAL_TYPE(event.evt_details);
	periph_index = ESPI_PERIPHERAL_INDEX(event.evt_details);

	switch (periph_type) {
	case ESPI_PERIPHERAL_DEBUG_PORT80:
		if (postcode_handler) {
			#ifdef CONFIG_SOC_SERIES_MEC1701X
			event.evt_data = port80_read_idr(ACPI_EC_3);
			postcode_handler(event.evt_data);
			#else
			postcode_handler(periph_index, event.evt_data);
			#endif
		} else {
			LOG_WRN("No postcode handler registered");
		}
		break;
	case ESPI_PERIPHERAL_HOST_IO:
		if (acpi_handlers[ESPIHUB_ACPI_PUBLIC]) {
			acpi_handlers[ESPIHUB_ACPI_PUBLIC]();
		} else {
			LOG_WRN("No ACPI handler registered");
		}
		break;
#ifdef CONFIG_ESPI_PERIPHERAL_HOST_IO_PVT
	case ESPI_PERIPHERAL_HOST_IO_PVT:
		if (acpi_handlers[ESPIHUB_ACPI_PRIVATE_0]) {
			acpi_handlers[ESPIHUB_ACPI_PRIVATE_0]();
		} else {
			LOG_WRN("No PVT ACPI handler registered");
		}
		break;
#endif
	default:
		LOG_INF("%s periph 0x%x [%x]", __func__,
			periph_type, event.evt_data);
		break;
	}
}

/* eSPI kbc peripheral notifications handler */
static void kbc_periph_handler(const struct device *dev, struct espi_callback *cb,
			   struct espi_event event)
{
	uint8_t periph_type;
	uint8_t periph_index;

	periph_type = ESPI_PERIPHERAL_TYPE(event.evt_details);
	periph_index = ESPI_PERIPHERAL_INDEX(event.evt_details);

	switch (periph_type) {
#ifdef CONFIG_ESPI_PERIPHERAL_8042_KBC
	case ESPI_PERIPHERAL_8042_KBC:
		/* The second lowest byte contains the data and the lowest
		 * byte indicates if the information received was command
		 * or data
		 */
		if (kbc_handler) {
			kbc_handler(KBC_IBF_DATA(event.evt_data),
				    KBC_CMD_DATA(event.evt_data));
		} else {
			LOG_WRN("No KBC handler registered");
		}
		break;
#endif
	default:
		LOG_INF("%s periph 0x%x [%x]", __func__,
			periph_type, event.evt_data);
		break;
	}
}

#ifdef CONFIG_ESPI_OOB_CHANNEL_RX_ASYNC
/* eSPI bus OOB event handler */
static void espi_oob_rx_handler(const struct device *dev,
			       struct espi_callback *cb,
			       struct espi_event event)
{
	if (event.evt_type == ESPI_BUS_EVENT_OOB_RECEIVED) {
		oob_rx_cb_handler(event.evt_details, event.evt_data);
	}
}
#endif

void detect_boot_mode(void)
{
// [AMD]++
//	bool flash_sts;
//	int level;
//
//	if (hub.boot_config_detected) {
//		LOG_INF("Boot mode already detected");
//		return;
//	}
//
//	/* Default state */
	hub.spi_boot_mode = FLASH_BOOT_MODE_G3_SHARING;

//	flash_sts = espi_get_channel_status(espi_dev, ESPI_CHANNEL_FLASH);
//	LOG_WRN("Flash channel ready %d", flash_sts);
//	if (flash_sts) {
//		hub.spi_boot_mode = FLASH_BOOT_MODE_MAF;
//	} else {
//		level = gpio_read_pin(G3_SAF_DETECT);
//		LOG_WRN("G3_SAF_DETECT %d", level);
//		if (level < 0) {
//			LOG_WRN("Fail to read HW strap");
//			return;
//		}
//
//		if (level) {
//			hub.spi_boot_mode = FLASH_BOOT_MODE_SAF;
//		} else {
//			hub.spi_boot_mode =  FLASH_BOOT_MODE_G3_SHARING;
//		}
//	}
// [AMD]--

	hub.boot_config_detected = true;
}

/**
 * @brief event callback for espi
 */
static void _espi_eventCallback (struct k_work *w)
{
	/* Three events match and trigger VW response */
	_s_u8_espiEventStatus = 0;
	espihub_onBothFaVwChReady();

	espi_work_event.state = K_POLL_STATE_NOT_READY;
	espi_work_signal.signaled = 0;
	k_work_poll_submit(
		&espi_work,
		&espi_work_event, 1,
		K_FOREVER);
}

int espihub_init(void)
{
	int ret;

	/* Indicate to eSPI master simplest configuration: Single line,
	 * 20MHz frequency and only logical channel 0 and 1 are supported
	 */
	struct espi_cfg cfg = {
#ifdef CONFIG_POWER_SEQUENCE_MINIMUM_ESPI_CAPS
		.io_caps = ESPI_IO_MODE_SINGLE_LINE,
		.channel_caps = ESPI_CHANNEL_VWIRE | ESPI_CHANNEL_PERIPHERAL |
				ESPI_CHANNEL_OOB | ESPI_CHANNEL_FLASH,
		.max_freq = MIN_ESPI_FREQ,
#else
		.io_caps = ESPI_IO_MODE_SINGLE_LINE | ESPI_IO_MODE_QUAD_LINES,
		.channel_caps = ESPI_CHANNEL_VWIRE | ESPI_CHANNEL_PERIPHERAL |
				ESPI_CHANNEL_OOB | ESPI_CHANNEL_FLASH,
		.max_freq = MAX_ESPI_FREQ,
#endif
	};

	espi_dev = device_get_binding(ESPI_0);
	if (!espi_dev) {
		LOG_ERR("%s not found", ESPI_0);
		return -ENODEV;
	}

	LOG_DBG("About to configure eSPI device %s", __func__);
	ret = espi_config(espi_dev, &cfg);
	if (ret) {
		LOG_ERR("eSPI slave configured failed");
		return ret;
	}

	espi_init_callback(&hub.espi_bus_cb, espi_reset_handler,
			   ESPI_BUS_RESET);
	espi_init_callback(&hub.vw_rdy_cb, espi_ch_handler,
			   ESPI_BUS_EVENT_CHANNEL_READY);
	espi_init_callback(&hub.vw_cb, vwire_handler,
			   ESPI_BUS_EVENT_VWIRE_RECEIVED);
	espi_init_callback(&hub.p80_cb, periph_handler,
			   ESPI_BUS_PERIPHERAL_NOTIFICATION);

	espi_add_callback(espi_dev, &hub.espi_bus_cb);
	espi_add_callback(espi_dev, &hub.vw_rdy_cb);
	espi_add_callback(espi_dev, &hub.vw_cb);
	espi_add_callback(espi_dev, &hub.p80_cb);

#ifdef CONFIG_ESPI_PERIPHERAL_8042_KBC

	espi_init_callback(&hub.kbc_cb, kbc_periph_handler,
				ESPI_BUS_PERIPHERAL_NOTIFICATION);
	espi_add_callback(espi_dev, &hub.kbc_cb);

#endif

#ifdef CONFIG_ESPI_OOB_CHANNEL_RX_ASYNC
	espi_init_callback(&hub.oob_cb, espi_oob_rx_handler,
			   ESPI_BUS_EVENT_OOB_RECEIVED);
	espi_add_callback(espi_dev, &hub.oob_cb);
#endif

	hub.host_vw_ready = espi_get_channel_status(espi_dev,
						    ESPI_CHANNEL_VWIRE);
	LOG_DBG("%s hub.host_vw_ready: %d", __func__, hub.host_vw_ready);

#ifdef CONFIG_ECDBGI_SUPPORT
	/* Init eSPI Validation application layer */
	espi_validation_init();
#endif

	k_poll_signal_init(&espi_work_signal);
	k_poll_event_init(&espi_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &espi_work_signal);
	k_work_poll_init(&espi_work, _espi_eventCallback);
	k_work_poll_submit(
		&espi_work,
		&espi_work_event, 1,
		K_FOREVER);

	return ret;
}

static int handle_vw_ack(enum espi_vwire_signal signal, uint8_t value)
{
	int ret;

	LOG_DBG("%s", __func__);
	switch (signal) {
	case ESPI_VWIRE_SIGNAL_SUS_WARN:
		ret = espi_send_vwire(espi_dev, ESPI_VWIRE_SIGNAL_SUS_ACK,
				      value);
		break;
	default:
		LOG_ERR("Ack for %d not supported", signal);
		return -EINVAL;
	}

	return ret;
}


int espihub_wait_for_vwire(enum espi_vwire_signal signal, uint16_t timeout,
		   uint8_t exp_level, bool ack_required)
{
	int ret;
	uint8_t level;
	int loop_cnt = timeout;

	do {
		ret = espi_receive_vwire(espi_dev, signal, &level);
		if (ret) {
			LOG_ERR("Failed to read %x %d", signal, ret);
			return -EIO;
		}

		if (exp_level == level) {
			break;
		}

		k_usleep(100);
		loop_cnt--;
	} while (loop_cnt > 0 || (timeout == WAIT_TIMEOUT_FOREVER));

	if (loop_cnt == 0) {
		LOG_DBG("VWIRE %d is %x", signal, level);
		return -ETIMEDOUT;
	}

	if (ack_required) {
		handle_vw_ack(signal, level);
	}

	return 0;
}

int espihub_wait_for_espi_reset(uint8_t exp_sts, uint16_t timeout)
{
	int loop_cnt = timeout;

	do {
		if (exp_sts == hub.espi_rst_sts) {
			break;
		}
		k_usleep(100);
		loop_cnt--;
	} while (loop_cnt > 0 || (timeout == WAIT_TIMEOUT_FOREVER));

	if (loop_cnt == 0) {
		return -ETIMEDOUT;
	}

	return 0;
}

int espihub_retrieve_vw(enum espi_vwire_signal signal,
			uint8_t *level)
{
	if (!hub.host_vw_ready) {
		LOG_ERR("eSPI host not ready to receive VWs");
	}

	return espi_receive_vwire(espi_dev, signal, level);
}

int espihub_send_vw(enum espi_vwire_signal signal, uint8_t level)
{
	/* Per SoC spec need to ensure that eSPI host is ready */
	if (!hub.host_vw_ready) {
		LOG_ERR("eSPI host not ready to receive VWs");
		return -EINVAL;
	}

	return espi_send_vwire(espi_dev, signal, level);
}

int espihub_retrieve_oob(struct espi_oob_packet *resp_pckt)
{
	return espi_receive_oob(espi_dev, resp_pckt);
}

int espihub_send_oob(struct espi_oob_packet *req_pckt)
{
	return espi_send_oob(espi_dev, req_pckt);
}

int espihub_kbc_write(enum lpc_peripheral_opcode cmd, uint32_t data)
{
	uint32_t ldata = data;

	return espi_write_lpc_request(espi_dev, cmd, &ldata);
}

int espihub_kbc_read(enum lpc_peripheral_opcode cmd, uint32_t *data)
{
	return espi_read_lpc_request(espi_dev, cmd, data);
}

#ifdef ENABLE_ESPI_LTR
int espihub_send_ltr(void)
{
	struct ltr_cfg_pkt req;

	req.ltr_req = ESPI_LTR_REQ_ENABLE;
	req.ltr_scale = ESPI_LTR_SCALE_1MSEC;
	req.latency = ESPI_LTR_LATENCY;

	return espi_send_ltr(espi_dev, &req);
}
#endif

int espihub_write_flash(struct espi_flash_packet *pckt)
{
	return espi_write_flash(espi_dev, pckt);
}

int espihub_read_flash(struct espi_flash_packet *pckt)
{
	return espi_read_flash(espi_dev, pckt);
}

int espihub_erase_flash(struct espi_flash_packet *pckt)
{
	return espi_flash_erase(espi_dev, pckt);
}

#ifdef CONFIG_UDC_MANAGEMENT
int espihub_set_udc_port(espi_udc_status status)
{
	return espi_xec_set_udc_port(espi_dev, status);
}

int espihub_mimic_tx_buffer_empty(void)
{
	return espi_xec_mimic_tx_buffer_empty(espi_dev);
}

int espihub_add_get_udc_init_status_handler(espi_get_udc_init_status_handler_t handler)
{
	get_udc_init_status_handler = handler;
	return true;
}
#endif/* CONFIG_UDC_MANAGEMENT */

#ifdef CONFIG_KSCAN_EC
int espihub_add_S0i3SelfRestore_handler(espi_S0i3SelfRestore_handler_t handler)
{
	S0i3SelfRestore_handler = handler;
	return true;
}
#endif/* CONFIG_KSCAN_EC */

bool espihub_socInZx(void)
{
	return _s_SocZxFlag;
}

void espihub_evtVwPltRstH(void)
{
	_s_u8_espiEventStatus |= ESPIHUB_EVT_VW_PLTRST_H;

	if (_s_u8_espiEventStatus == (ESPIHUB_EVT_VW_PLTRST_H |
			                      ESPIHUB_EVT_VW_READY |
								  ESPIHUB_EVT_FA_READY)) {
		//k_poll_signal_raise(&espi_work_signal, 1);
	}

	k_poll_signal_raise(&espi_work_signal, 1);
}

void espihub_evtFaNotReady(void)
{
	_s_u8_espiEventStatus &= ~ESPIHUB_EVT_FA_READY;
	//k_poll_signal_reset(&espi_work_signal);
}

void espihub_evtFaReady(void)
{
	_s_u8_espiEventStatus |= ESPIHUB_EVT_FA_READY;
	if (_s_u8_espiEventStatus == (ESPIHUB_EVT_VW_PLTRST_H |
								  ESPIHUB_EVT_VW_READY |
								  ESPIHUB_EVT_FA_READY)) {
		//k_poll_signal_raise(&espi_work_signal, 1);
	}
}

void espihub_evtVwReady(void)
{
	_s_u8_espiEventStatus |= ESPIHUB_EVT_VW_READY;
	if (_s_u8_espiEventStatus == (ESPIHUB_EVT_VW_PLTRST_H |
								  ESPIHUB_EVT_VW_READY |
								  ESPIHUB_EVT_FA_READY)) {
		//k_poll_signal_raise(&espi_work_signal, 1);
	}
}

void espihub_onBothFaVwChReady(void)
{
	/*
	 * Sent by EC or BMC upon completion of Slave Boot Load from the
	 * master attached flash
	 *
	 * 1 - The boot code load was successful and that the integrity of the
	 *     image is intact, or the boot code load from master attached flash
	 *     is not required.
	 */
	espi_send_vwire(espi_dev, ESPI_VWIRE_SIGNAL_SLV_BOOT_STS, 1);

	/*
	 * Sent when EC or BMC has completed its boot process as indication
	 * to eSPI master to continue with the G3 to S0 exit.
	 *
	 * 1 - Active high.
	 */
	espi_send_vwire(espi_dev, ESPI_VWIRE_SIGNAL_SLV_BOOT_DONE, 1);

	LOG_INF("Set vw_SLAVE_BOOT_LOAD_STATUS and vw_SLAVE_BOOT_LOAD_DONE to HIGH");

#ifdef CONFIG_UDC_MANAGEMENT
	espihub_set_udc_port(get_udc_init_status_handler());
	espihub_mimic_tx_buffer_empty();
#endif
}

