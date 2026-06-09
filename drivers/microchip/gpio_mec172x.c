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
#include <zephyr/logging/log.h>
#include "gpio_ec.h"
#include "common_mec172x.h"

LOG_MODULE_REGISTER(gpio_ec, CONFIG_GPIO_EC_LOG_LEVEL);

#define MAX_PINS_PER_PORT	32
#define OCTAL_BASE		8

/* Sentinel port value marking a dummy/non-physical GPIO (mirrors the nuvoton
 * driver's EC_DUMMY_GPIO_PORT in gpio_npcx4mnx.c). */
#define EC_DUMMY_GPIO_PORT	0xff

static uint32_t * _s_gpio_uasWasSetTab = NULL;
static uint32_t _s_gpio_WasSetTab_Size = 0;

struct gpio_device {
	char name[Z_DEVICE_MAX_NAME_LEN];
	const struct device *port;
	uint32_t pinout;
};

#ifndef CONFIG_PINCTRL
static struct gpio_device pinmux_ports[] = {
	{ "pinmux_000_036", DEVICE_DT_GET(DT_NODELABEL(pinmux_000_036)) },
	{ "pinmux_040_076", DEVICE_DT_GET(DT_NODELABEL(pinmux_040_076)) },
	{ "pinmux_100_136", DEVICE_DT_GET(DT_NODELABEL(pinmux_100_136)) },
	{ "pinmux_140_176", DEVICE_DT_GET(DT_NODELABEL(pinmux_140_176)) },
	{ "pinmux_200_236", DEVICE_DT_GET(DT_NODELABEL(pinmux_200_236)) },
	{ "pinmux_240_276", DEVICE_DT_GET(DT_NODELABEL(pinmux_240_276)) },
};
#endif

static struct gpio_device ports[] = {
	{ "gpio_000_036", DEVICE_DT_GET(DT_NODELABEL(gpio_000_036)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_000_036), 2)},
	{ "gpio_040_076", DEVICE_DT_GET(DT_NODELABEL(gpio_040_076)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_040_076), 2)},
	{ "gpio_100_136", DEVICE_DT_GET(DT_NODELABEL(gpio_100_136)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_100_136), 2)},
	{ "gpio_140_176", DEVICE_DT_GET(DT_NODELABEL(gpio_140_176)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_140_176), 2)},
	{ "gpio_200_236", DEVICE_DT_GET(DT_NODELABEL(gpio_200_236)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_200_236), 2)},
	{ "gpio_240_276", DEVICE_DT_GET(DT_NODELABEL(gpio_240_276)), DT_REG_ADDR_BY_IDX(DT_NODELABEL(gpio_240_276), 2)},
	/* Handle 1 or more IO expanders */
#ifdef CONFIG_GPIO_PCA95XX
#if DT_NODE_HAS_STATUS(DT_INST(0, nxp_pca95xx), okay)
	{ "pca95xx_0", DEVICE_DT_GET(DT_INST(0, nxp_pca95xx)), 0},
#endif
#if DT_NODE_HAS_STATUS(DT_INST(1, nxp_pca95xx), okay)
	{ "pca95xx_1", DEVICE_DT_GET(DT_INST(1, nxp_pca95xx)), 0},
#endif
#endif
};

struct gpio_port_pin {
	const struct device *gpio_dev;
	gpio_pin_t pin;
};

uint32_t get_absolute_gpio_num(uint32_t port_pin)
{
	return (MAX_PINS_PER_PORT * gpio_get_port(port_pin) + gpio_get_pin(port_pin));
}

static int validate_device(uint32_t port_pin, struct gpio_port_pin *pp)
{
	uint32_t port_idx;
	gpio_pin_t pin;

	port_idx = gpio_get_port(port_pin);
	pin = gpio_get_pin(port_pin);

	/* Fail gracefully when GPIO table is misconfigured which easily
	 * results in a CPU fault
	 */
	if (port_idx >= ARRAY_SIZE(ports)) {
		return -EINVAL;
	}

	if (!ports[port_idx].port) {
		LOG_ERR("Invalid gpio dev");
		return -ENODEV;
	}

	LOG_DBG("%s: port idx: %d port ptr: %p pin: %d",
		__func__, port_idx, ports[port_idx].port, pin);

	pp->gpio_dev = ports[port_idx].port;
	pp->pin = pin;

	return 0;
}

static bool gpio_pinout_was_set(uint32_t port_pin)
{
	uint32_t port_idx;
	gpio_pin_t pin;

	port_idx = gpio_get_port(port_pin);
	pin = gpio_get_pin(port_pin);

	/* Fail gracefully when GPIO table is misconfigured which easily
	 * results in a CPU fault
	 */
	if (port_idx >= ARRAY_SIZE(ports)) {
		return -EINVAL;
	}

	if (!ports[port_idx].port) {
		LOG_ERR("Invalid gpio dev");
		return -ENODEV;
	}

	if (!ports[port_idx].pinout) {
		LOG_ERR("Invalid gpio out group");
		return -ENODEV;
	}

	uint32_t value = sys_read32(ports[port_idx].pinout);
	
	return (value & (gpio_port_pins_t)BIT(pin)) != 0 ? 1 : 0;
}

static bool is_dummy_gpio(uint32_t port_pin)
{
	uint32_t port_idx;

	port_idx = gpio_get_port(port_pin);
	return (port_idx == EC_DUMMY_GPIO_PORT);
}

static bool gpio_read_dummy_pin(uint32_t port_pin)
{
	return gpio_get_pin(port_pin);
}

int gpio_init(void)
{
	gpio_reg_was_table (_s_Gpio_IdxOfUseWasSet);
	for (int i = 0; i < ARRAY_SIZE(ports); i++) {
		/* ports[i].port is resolved at build time via DEVICE_DT_GET. */
		if (!device_is_ready(ports[i].port)) {
			LOG_ERR("Device not ready: %s", ports[i].name);
		}

		LOG_DBG("[Port %c] %p", (i+0x31), ports[i].port);
	}

	return 0;
}

int gpio_configure_pin(uint32_t port_pin, gpio_flags_t flags)
{
	int ret;
	struct gpio_port_pin pp;

	ret = validate_device(port_pin, &pp);
	if (ret) {
		LOG_ERR("Invalid pin %d", pp.pin);
		return ret;
	}

	ret = gpio_pin_configure(pp.gpio_dev, pp.pin, flags);

	if (ret) {
		LOG_ERR("Failed to configure pin %d", pp.pin);
		return ret;
	}

	return 0;
}


int  gpio_was_set(uint32_t port_pin)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return gpio_read_dummy_pin(port_pin);
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}
	return gpio_pinout_was_set(port_pin);
}

void gpio_flp(uint32_t port_pin)
{
	gpio_write_pin(port_pin, gpio_pinout_was_set(port_pin) ? 0 : 1);
}

/**
 * @brief Change GPIO attribute: input, output, or open drain
 *
 * @param port_pin gpio pin number.
 * @param type gpio type: input, output, or open drain
 */
void gpio_set_type(uint32_t port_pin,  gpio_flags_t type)
{
	gpio_configure_pin(port_pin,type);
}

void gpio_set_griq(uint32_t port_pin, bool toEnable)
{
	if (toEnable) {
		gpio_interrupt_configure_pin(port_pin,GPIO_INT_ENABLE);
		} else {
		gpio_interrupt_configure_pin(port_pin,GPIO_INT_DISABLE);
		}
		
}

uint32_t gpio_get_power (uint32_t port_pin) 
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return gpio_read_dummy_pin(port_pin);
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}

	return md_gpio_get_POWER(GPIO_Pin2Addr(port_pin));
}

int  gpio_set_power(uint32_t port_pin, uint32_t pwrSt) 
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return gpio_read_dummy_pin(port_pin);
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}
	md_gpio_set_POWER(GPIO_Pin2Addr(port_pin),pwrSt);
	return 0;

}

int  gpio_set_output_select(uint32_t port_pin, MD_GPIO_EM_OUTPUT_SELECT val) 
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return gpio_read_dummy_pin(port_pin);
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}
	md_gpio_set_OUTPUT_SELECT(GPIO_Pin2Addr(port_pin),val);
	return 0;

}


int gpio_write_pin(uint32_t port_pin, int value)
{
	int ret;
	struct gpio_port_pin pp;
	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}
	return gpio_pin_set_raw(pp.gpio_dev, pp.pin, value);
}

int gpio_read_pin(uint32_t port_pin)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return gpio_read_dummy_pin(port_pin);
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}
	for (uint8_t i = 0; _s_gpio_uasWasSetTab && i < _s_gpio_WasSetTab_Size; i++) {
		if (_s_gpio_uasWasSetTab[i] == port_pin) {
		  return gpio_pinout_was_set(port_pin);
		}
	}
	return gpio_pin_get_raw(pp.gpio_dev, pp.pin);
}

int gpio_configure_array(struct gpio_ec_config *gpios, uint32_t len)
{
	int ret;
	struct gpio_port_pin pp;

	/* Configure static board gpios */
	for (int i = 0; i < len; i++) {
		if (is_dummy_gpio(gpios[i].port_pin)) {
			continue;
		}

		ret = validate_device(gpios[i].port_pin, &pp);
		if (ret) {
			return ret;
		}

		LOG_DBG("i: %d port: %p pin: %d cfg: %x", i, pp.gpio_dev,
			pp.pin,
			gpios[i].cfg);

		if (!pp.gpio_dev) {
			LOG_ERR("Invalid port at %d", i);
			continue;
		}

		ret = gpio_pin_configure(pp.gpio_dev, pp.pin,
					 (~GPIO_INT_MASK)&gpios[i].cfg);
		ret = gpio_set_power(gpios[i].port_pin,gpios[i].pwr_cfg);

		if (ret) {
			LOG_ERR("Config fail: %d i:%d port:%p pin: %d cfg: %d",
				ret, i, pp.gpio_dev, pp.pin,
				gpios[i].cfg);
		}
	}

	return 0;
}

int gpio_init_callback_pin(uint32_t port_pin,
			   struct gpio_callback *callback,
			   gpio_callback_handler_t handler)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}

	/* zephyr function is void */
	gpio_init_callback(callback, handler, BIT(pp.pin));

	return 0;
}

int gpio_add_callback_pin(uint32_t port_pin,
			  struct gpio_callback *callback)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}

	return gpio_add_callback(pp.gpio_dev, callback);
}

int gpio_remove_callback_pin(uint32_t port_pin,
			     struct gpio_callback *callback)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}

	return gpio_remove_callback(pp.gpio_dev, callback);
}

int gpio_interrupt_configure_pin(uint32_t port_pin, gpio_flags_t flags)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);
	if (ret) {
		return ret;
	}

	return gpio_pin_interrupt_configure(pp.gpio_dev, pp.pin, flags);
}

bool gpio_port_enabled(uint32_t port_pin)
{
	int ret;
	struct gpio_port_pin pp;

	if (is_dummy_gpio(port_pin)) {
		return 0;
	}

	ret = validate_device(port_pin, &pp);

	return ret == 0;
}

int gpio_alt_fun_configure_pin(uint32_t port_pin, gpio_flags_t flags)
{
	int ret;
	uint32_t port_idx;
	struct gpio_port_pin pp;

	ret = validate_device(port_pin, &pp);
	if (ret) {
		LOG_ERR("Invalid pin %d", pp.pin);
		return ret;
	}

	port_idx = gpio_get_port(port_pin);

	pinctrl_soc_pin_t pin = {
		.pinmux = MCHP_XEC_PINMUX(
				get_absolute_gpio_num(port_pin), flags),
	};

	LOG_DBG("%s pinctrl port: %d pin: %d EC_GPIO_%o",
		__func__, port_idx, pp.pin, get_absolute_gpio_num(port_pin));
	ret = pinctrl_configure_pins(&pin, 1, PINCTRL_REG_NONE);
	if (ret) {
		LOG_ERR("Failed to configure pin control for GPIO %o",
				get_absolute_gpio_num(port_pin));
		return ret;
	}
	return 0;
}

int gpio_force_configure_pin(uint32_t port_pin, gpio_flags_t flags)
{
	int ret;
	uint32_t port_idx;
	struct gpio_port_pin pp;

	ret = validate_device(port_pin, &pp);
	if (ret) {
		LOG_ERR("Invalid pin %d", pp.pin);
		return ret;
	}

	port_idx = gpio_get_port(port_pin);

#ifdef CONFIG_PINCTRL
	pinctrl_soc_pin_t pin = {
		.pinmux = MCHP_XEC_PINMUX(
				get_absolute_gpio_num(port_pin), MCHP_GPIO),
	};

	LOG_DBG("%s pinctrl port: %d pin: %d EC_GPIO_%o",
		__func__, port_idx, pp.pin, get_absolute_gpio_num(port_pin));
	ret = pinctrl_configure_pins(&pin, 1, PINCTRL_REG_NONE);
	if (ret) {
		LOG_ERR("Failed to configure pin control for GPIO %o",
				get_absolute_gpio_num(port_pin));
		return ret;
	}
#else
	LOG_WRN("%s pinmux port: %d pin: %d ", __func__, port_idx, pp.pin);
	ret = pinmux_pin_set(pinmux_ports[port_idx].port, pp.pin,
			     MCHP_GPIO_CTRL_MUX_F0);
	if (ret) {
		LOG_ERR("Failed to switch muxing %d", pp.pin);
		return ret;
	}
#endif
	ret = gpio_pin_configure(pp.gpio_dev, pp.pin, (~GPIO_INT_MASK)&flags);

	if (ret) {
		LOG_ERR("Failed to configure pin %d", pp.pin);
		return ret;
	}

	return 0;
}

void gpio_reg_was_table (uint32_t * pTab)
{
	_s_gpio_WasSetTab_Size = 0;

	_s_gpio_uasWasSetTab = pTab;
	 for (uint8_t i = 0; !GPIO_isNullPin( pTab[i] ); i++) {
		_s_gpio_WasSetTab_Size++;
	 	}
}

#ifdef CONFIG_SOC_FAMILY_MEC
/*
 * Microchip equivalents of the nuvoton gpio_set_interrupt / gpio_was_mpm_set.
 * Same logic, different SoC API:
 *   nuvoton set_pads_irq_enable/disable  <->  Microchip gpio_set_griq (GIRQ).
 * The nuvoton versions live in drivers/nuvoton/gpio_npcx4mnx.c; only the driver
 * file for the active SoC family is compiled, so both platforms build.
 */

/* MPM (manageability) event pin-active flag. Mirrors the nuvoton driver global;
 * written by the shared app/wireless_manageability/app_manOs.c. */
unsigned char mpm_pinout_act = 1;

int gpio_set_interrupt(uint32_t port_pin, uint32_t flag)
{
	gpio_set_griq(port_pin, (flag == GPIO_CTRL_IRQ_ON));
	return 0;
}

int gpio_was_mpm_set(uint32_t port_pin)
{
	ARG_UNUSED(port_pin);
	return mpm_pinout_act;
}
#endif /* CONFIG_SOC_FAMILY_MEC */


