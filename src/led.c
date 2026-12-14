#include "led.h"
#include "board.h"
#include "fsl_gpio.h"

typedef struct {
	GPIO_Type *gpio;
	uint32_t pin;
} led_pin_t;

static const led_pin_t s_leds[LED_COUNT] = {
	[LED_RED]   = { BOARD_LED_RED_GPIO,   BOARD_LED_RED_PIN },
	[LED_GREEN] = { BOARD_LED_GREEN_GPIO, BOARD_LED_GREEN_PIN },
	[LED_BLUE]  = { BOARD_LED_BLUE_GPIO,  BOARD_LED_BLUE_PIN },
};

/* Activo en bajo. */
#define LED_LEVEL_ON   0U
#define LED_LEVEL_OFF  1U

void led_init(void)
{
	const gpio_pin_config_t out_off = { kGPIO_DigitalOutput, LED_LEVEL_OFF };

	for (int i = 0; i < LED_COUNT; i++) {
		GPIO_PinInit(s_leds[i].gpio, s_leds[i].pin, &out_off);
	}
}

void led_set(led_t led, bool on)
{
	if (led < LED_COUNT) {
		GPIO_PinWrite(s_leds[led].gpio, s_leds[led].pin, on ? LED_LEVEL_ON : LED_LEVEL_OFF);
	}
}

void led_toggle(led_t led)
{
	if (led < LED_COUNT) {
		GPIO_PortToggle(s_leds[led].gpio, 1UL << s_leds[led].pin);
	}
}

bool led_get(led_t led)
{
	if (led >= LED_COUNT) {
		return false;
	}
	/* PDOR: nivel que se está sacando por el pin. */
	return ((s_leds[led].gpio->PDOR >> s_leds[led].pin) & 1U) == LED_LEVEL_ON;
}

void led_set_rgb(unsigned int mask)
{
	led_set(LED_RED,   (mask & 0x1U) != 0U);
	led_set(LED_GREEN, (mask & 0x2U) != 0U);
	led_set(LED_BLUE,  (mask & 0x4U) != 0U);
}
