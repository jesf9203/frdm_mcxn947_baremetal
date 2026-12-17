#include "button.h"
#include "board.h"
#include "fsl_gpio.h"

typedef struct {
	GPIO_Type *gpio;
	uint32_t pin;
} button_pin_t;

static const button_pin_t s_buttons[BUTTON_COUNT] = {
	[BUTTON_SW2] = { BOARD_SW2_GPIO, BOARD_SW2_PIN },
	[BUTTON_SW3] = { BOARD_SW3_GPIO, BOARD_SW3_PIN },
};

static volatile bool s_pressed[BUTTON_COUNT];

void button_init(void)
{
	const gpio_pin_config_t in = { kGPIO_DigitalInput, 0U };

	BOARD_InitButtons();

	for (int i = 0; i < BUTTON_COUNT; i++) {
		GPIO_PinInit(s_buttons[i].gpio, s_buttons[i].pin, &in);
		GPIO_SetPinInterruptConfig(s_buttons[i].gpio, s_buttons[i].pin, kGPIO_InterruptFallingEdge);
		s_pressed[i] = false;
	}
	NVIC_ClearPendingIRQ(BOARD_SW_IRQn);
	NVIC_EnableIRQ(BOARD_SW_IRQn);
}

bool button_is_pressed(button_t b)
{
	return (b < BUTTON_COUNT) && (GPIO_PinRead(s_buttons[b].gpio, s_buttons[b].pin) == 0U);
}

bool button_take_press(button_t b)
{
	bool pressed;

	if (b >= BUTTON_COUNT) {
		return false;
	}
	__disable_irq();
	pressed = s_pressed[b];
	s_pressed[b] = false;
	__enable_irq();
	return pressed;
}

/* SW2 y SW3 están en GPIO0, línea de interrupción 0. */
void GPIO00_IRQHandler(void)
{
	uint32_t flags = GPIO_GpioGetInterruptFlags(GPIO0);

	for (int i = 0; i < BUTTON_COUNT; i++) {
		if ((flags & (1UL << s_buttons[i].pin)) != 0U) {
			s_pressed[i] = true;
		}
	}
	GPIO_GpioClearInterruptFlags(GPIO0, flags);
	__DSB();
}
