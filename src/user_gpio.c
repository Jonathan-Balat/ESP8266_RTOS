#include "user_gpio.h"
#include "freertos/FreeRTOS.h"


#define GPIO_PINS_MAX       (16)
#define GPIO_PIN_BITP_MAX   (0xFFFF)

/* GPIO PinMux Register mapping */
typedef struct
{
    uint32_t register_base: 32;
    uint8_t  func_num: 8; // TODO: Determine if _packed_ is usable, and if ESP doesn't take extra steps during arithmetic.
} gpio_pinmux_t;

static gpio_pinmux_t _gpio_pinmux[GPIO_PINS_MAX] = \
{
    {.register_base = PERIPHS_IO_MUX_GPIO0_U, .func_num = FUNC_GPIO0},
    {.register_base = PERIPHS_IO_MUX_U0TXD_U, .func_num = FUNC_GPIO1},
    {.register_base = PERIPHS_IO_MUX_GPIO2_U, .func_num = FUNC_GPIO2},
    {.register_base = PERIPHS_IO_MUX_U0RXD_U, .func_num = FUNC_GPIO3},
    {.register_base = PERIPHS_IO_MUX_GPIO4_U, .func_num = FUNC_GPIO4},
    {.register_base = PERIPHS_IO_MUX_GPIO5_U, .func_num = FUNC_GPIO5},
    {.register_base = PERIPHS_IO_MUX_SD_CLK_U, .func_num = FUNC_GPIO6}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_SD_DATA0_U, .func_num = FUNC_GPIO7}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_SD_DATA1_U, .func_num = FUNC_GPIO8}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_SD_DATA2_U, .func_num = FUNC_GPIO9}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_SD_DATA3_U, .func_num = FUNC_GPIO10}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_SD_CMD_U, .func_num = FUNC_GPIO11}, // RESERVED
    {.register_base = PERIPHS_IO_MUX_MTDI_U, .func_num = FUNC_GPIO12},
    {.register_base = PERIPHS_IO_MUX_MTCK_U, .func_num = FUNC_GPIO13},
    {.register_base = PERIPHS_IO_MUX_MTMS_U, .func_num = FUNC_GPIO14},
    {.register_base = PERIPHS_IO_MUX_MTDO_U, .func_num = FUNC_GPIO15}
};

static void *_gpio_callback_funcs[GPIO_PINS_MAX] = {};


/********** FUNCTION PROTOTYPES **********/
static void _gpio_interrupt_handler(void *arg);


/**
 * @brief GPIO configuration and management for ESP8266 RTOS project
 * 
 * @details This module handles GPIO pin initialization.
 *          All GPIO pins are available for use except GPIO 6-11, which are reserved
 *          for flash memory interface and should not be used for general purpose I/O.
 *          Initialization is done for all relevant pins and are set 
 */
void gpio_init(void)
{
    uint8_t pin_idx;

    // Initialize pins
    for (pin_idx = 0; pin_idx < GPIO_PINS_MAX; pin_idx++)
    {
        // Skips over the reserved GPIO pins.
        if ((5<pin_idx) && (pin_idx<12))
        {
            continue;
        }

        gpio_pinmux_t pin = _gpio_pinmux[pin_idx];

        // Selects GPIO Functionality from Pin Mux
        PIN_FUNC_SELECT(pin.register_base, pin.func_num);
        
        // Clears Output to LOW, and sets as an input pin.
        gpio_output_conf(0, (1<<pin_idx), 0, (1<<pin_idx)); 
    }

    // Disable all interrupt and clear callbacks until assigned by application.
    gpio_disable_interrupt(0xFFFF);
    for (pin_idx = 0; pin_idx < GPIO_PINS_MAX; pin_idx++)
    {
        gpio_intr_callback_func_clear(pin_idx);
    }

    // Assign ISR/Main GPIO interrupt handler.
    gpio_intr_handler_register(&_gpio_interrupt_handler, NULL);
}

void gpio_pin_reconfigure(uint8_t pin_num, uint8_t pin_func)
{
    PIN_FUNC_SELECT(_gpio_pinmux[pin_num].register_base, pin_func);
}

void gpio_pin_mode_output_set(uint16_t pins_bitp)
{
    gpio_output_conf(0, 0, pins_bitp, 0); 
}

void gpio_pin_mode_input_set(uint16_t pins_bitp)
{
    gpio_output_conf(0, 0, 0, pins_bitp); 
}

void gpio_pin_value_set(uint16_t pins_bitp)
{
    gpio_output_conf(pins_bitp, 0, 0, 0); 
}

void gpio_pin_value_clear(uint16_t pins_bitp)
{
    gpio_output_conf(0, pins_bitp, 0, 0); 
}

/********** INTERRUPT FUNCTIONALITY *********/
static void _gpio_interrupt_handler(void *arg)
{
    uint32_t gpio_status = GPIO_REG_READ(GPIO_STATUS_ADDRESS);
    uint32_t pin_mask;
    
    // TODO: Consider the latency of this handler.
    for (pin_mask = 1; pin_mask < GPIO_PIN_BITP_MAX; pin_mask<<=1)
    {
        if (gpio_status & pin_mask)
        {
            // TODO: Call assigned callback functions here.
            GPIO_REG_WRITE(GPIO_STATUS_W1TC_ADDRESS, pin_mask); // Clear interrupt status for this pin
        }
    }
}

void gpio_enable_interrupt(uint16_t pin_num, GPIO_INT_TYPE intr_type)
{
    if (pin_num < GPIO_PINS_MAX)
    {
        gpio_pin_intr_state_set(pin_num, intr_type);
    }  
}

void gpio_disable_interrupt(uint16_t pin_num)
{
    if (pin_num < GPIO_PINS_MAX)
    {
        gpio_pin_intr_state_set(pin_num, GPIO_PIN_INTR_DISABLE);
    }  
}

void gpio_intr_callback_func_set(uint8_t pin_num, void *func(void))
{
    if ((func != NULL) && (pin_num < GPIO_PINS_MAX))
    {
        _gpio_callback_funcs[pin_num] = func;
    }    
}

void gpio_intr_callback_func_clear(uint8_t pin_num)
{
    if (pin_num < GPIO_PINS_MAX)
    {
        _gpio_callback_funcs[pin_num] = NULL;
    }    
}