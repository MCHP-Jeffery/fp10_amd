/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __GPIO_DRIVER_H__
#define __GPIO_DRIVER_H__

#include <drivers/gpio.h>
#include "mchp_gpio_ctrl.h" 

/**
 * @brief GPIO driver wrapper APIS.
 */
#define EC_GPIO_PORT_POS	8U
#define EC_GPIO_PORT_MASK	((uint32_t) 0xfU << EC_GPIO_PORT_POS)
#define EC_GPIO_PIN_POS		0U
#define EC_GPIO_PIN_MASK	((uint32_t)0x1fU << EC_GPIO_PIN_POS)

#define EC_GPIO_PORT_PIN(_port, _pin)                   \
	(((uint32_t)(_port) << EC_GPIO_PORT_POS)   |       \
	((uint32_t)(_pin) << EC_GPIO_PIN_POS))             \

#define HIGH	1
#define LOW	0

#define MCHP_GPIO	0x0
#define MCHP_AF0	0x0
#define MCHP_AF1	0x1
#define MCHP_AF2	0x2
#define MCHP_AF3	0x3
#define MCHP_AF4	0x4
#define MCHP_AF5	0x5
#define MCHP_AF6	0x6
#define MCHP_AF7	0x7
#define MCHP_AFMAX	0x8

extern uint32_t _s_Gpio_IdxOfUseWasSet[];
/*
 * This structure is used to pass an array of GPIOs and settings to
 * this driver wrapper. It encodes the gpio device and the pin in a
 * single variable.
 */
struct gpio_ec_config {
	uint32_t port_pin;
	uint32_t cfg;
	uint32_t pwr_cfg;
};

static inline uint32_t gpio_get_port(uint16_t pin)
{
	return  ((pin & EC_GPIO_PORT_MASK) >> EC_GPIO_PORT_POS);
}

static inline uint32_t gpio_get_pin(uint16_t pin)
{
	return ((pin & EC_GPIO_PIN_MASK) >> EC_GPIO_PIN_POS);
}

/**
 * @brief Routine to get the absolute gpio number
 *
 * This routine gets the absolute gpio number from the port and the
 * pin number. For e.g. GPIO_227 which is port 4 and pin 23 gets a
 * value of 227.
 *
 * @param p1 a value which combines port and pin values.
 * @retval absolute gpio number.
 */
uint32_t get_absolute_gpio_num(uint32_t port_pin);

/**
 * @brief Initialize the gpio ports.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_init(void);

/**
 * @brief Configure a specific gpio pin.
 *
 * Wrapper interface to configure a gpio pin using the standard Zephyr flags.
 * The first parameter hides the port number and pin.
 *
 * @param port_pin Encoded device and pin.
 * @param flags Standard GPIO driver flags to configure a pin.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_configure_pin(uint32_t port_pin, gpio_flags_t flags);

/**
 * @brief Configure an array of gpios.
 *
 * Wrapper to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param gpios Array containing device and pin, direction.
 * @param len Array size.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_configure_array(struct gpio_ec_config *gpios, uint32_t len);

/**
 * @brief Set the level for a pin.
 *
 * Wrapper interface to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param port_pin Encoded port/pin.
 * @param value Desired logical level.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_write_pin(uint32_t port_pin, int value);

/**
 * @brief Read the level of a pin.
 *
 * Wrapper interface to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param port_pin Encoded port/pin.
 *
 * @retval 1 If pin physical level is high.
 * @retval 0 If pin physical level is low.
 * @retval -ENODEV error when internal device validation failed.
 * @retval Negative errno code on failure.
 */
int gpio_read_pin(uint32_t port_pin);

/**
 * @brief Initialize a gpio_callback struct.
 *
 * This wrapper interface initializes a gpio_callback struct.
 * Note: The underlaying zephyr function is void.
 *
 * @param port_pin Encoded port/pin.
 * @param callback A valid Application's callback structure pointer.
 * @param handler A valid handler function pointer.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_init_callback_pin(uint32_t port_pin,
			   struct gpio_callback *callback,
			   gpio_callback_handler_t handler);
/**
 * @brief Read the power of a pin.
 *
 * Wrapper interface to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param port_pin Encoded port/pin.
 *
 * @retval 2 If pin physical level is power off.
 * @retval 0 If pin physical level is power on.
 * @retval -ENODEV error when internal device validation failed.
 * @retval Negative errno code on failure.
 */
uint32_t gpio_get_power (uint32_t port_pin);
/**
 * @brief Set the power for a pin.
 *
 * Wrapper interface to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param port_pin Encoded port/pin.
 * @param value Desired logical level.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int  gpio_set_power(uint32_t port_pin, uint32_t pwrSt);
/**
 * @brief output select for a pin.
 *
 * Wrapper interface to configure several GPIOs by receiving
 * an array containing the encoded Port/Pin, flags and direction.
 *
 * @param port_pin Encoded port/pin.
 * @param value Desired select.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int  gpio_set_output_select(uint32_t port_pin, MD_GPIO_EM_OUTPUT_SELECT val);

/**
 * @brief Add an application callback.
 *
 * This wrapper interface adds a callback pointer to be triggered in the
 * application context.
 *
 * Note: Callbacks may be added to the device from within a callback
 * handler invocation
 *
 * @param port_pin Encoded port/pin.
 * @param callback A valid Application's callback structure pointer.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_add_callback_pin(uint32_t port_pin,
			  struct gpio_callback *callback);

/**
 * @brief Remove an application callback.
 *
 * This wrapper interface adds a callback pointer to be triggered in the
 * application context.
 *
 * Note: It is explicitly permitted, within a callback handler, to
 * remove the registration for the callback that is running.
 *
 * @param port_pin Encoded port/pin.
 * @param callback A valid Application's callback structure pointer.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_remove_callback_pin(uint32_t port_pin,
			     struct gpio_callback *callback);

/**
 * @brief Configure pin interrupt.
 *
 * This wrapper interface configures interrupt capabilities for a given pin.
 *
 * @param port_pin Encoded port/pin.
 * @param flags Interrupt configuration flags as defined by GPIO_INT_*.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_interrupt_configure_pin(uint32_t port_pin, gpio_flags_t flags);

/**
 * @brief Validate if a specific gpio port was initialized.
 *
 * This function is expected to be called after gpio_init otherwise
 * it will always return -ENODEV.
 *
 * @param port_pin Encoded port/pin.
 *
 * @retval -ENODEV error when internal device validation failed.
 * @retval true  if successful, false otherwise.
 */
bool gpio_port_enabled(uint32_t port_pin);
/**
 * @brief Allow to force GPIO onfiguration on a specific gpio pin.
 *
 * Note: This is temporary solution until proper solution to SAF DTS
 * configuring pins in alternate function.
 *
 * @param port_pin Encoded device and pin.
 * @param flags Standard GPIO driver flags to configure a pin.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_force_configure_pin(uint32_t port_pin, gpio_flags_t flags);
/**
 * @brief Allow to force GPIO alt function on a specific gpio pin.
 *
 * Note: This is temporary solution until proper solution to SAF DTS
 * configuring pins in alternate function.
 *
 * @param port_pin Encoded device and pin.
 * @param flags Standard GPIO driver flags to configure a pin.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int gpio_alt_fun_configure_pin(uint32_t port_pin, gpio_flags_t flags);

/**
 * @brief Allow to get the previous write value to gpio.
 *
 * @param port_pin Encoded device and pin.
 *
 * @retval 0 if successful, negative errno code on failure.
 */
int  gpio_was_set(uint32_t port_pin);

/**
 * @brief Change GPIO attribute: input, output, or open drain
 *
 * @param port_pin gpio pin number.
 * @param type gpio type: input, output, or open drain
 */
void gpio_set_type(uint32_t port_pin, gpio_flags_t type);
/**
 * @brief set GPIO select
 *
 * @param port_pin gpio pin number.
 * @param type gpio type: input, output, or open drain
 */
void md_gpio_set_OUTPUT_SELECT(uint32_t * addr, MD_GPIO_EM_OUTPUT_SELECT val);
/**
 * @brief get GPIO select
 *
 * @param port_pin gpio pin number.
 * @param type 
 */
uint8_t md_gpio_get_OUTPUT_SELECT(uint32_t * addr);
/**
 * @brief Change GPIO out control: 1,0
 *
 * @param port_pin gpio pin number.
 * @retval 0  OUTPUT_SELECT__PinCtrl16.
 * @retval 1  OUTPUT_SELECT__OutputReg.
 */
void md_gpio_set_OUTPUT(uint32_t * addr, uint8_t val);
/**
 * @brief gpio regwas_table
 *
 * @retval 0  The table for register gpio.
 */
void gpio_reg_was_table (uint32_t * pTab);


#endif /* __GPIO_DRIVER_H__*/
