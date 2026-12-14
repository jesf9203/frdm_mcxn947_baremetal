/*
 * FRDM-MCXN947 bare-metal (sin RTOS): esqueleto con LEDs y touch pad.
 *
 * Estructura: inicialización + lazo principal (superloop) no bloqueante.
 * Las interrupciones (SysTick, TSI) solo actualizan variables; el trabajo se
 * hace en el lazo.
 *
 * Verificación de hardware incluida (puedes borrarla):
 *   - Al arrancar: secuencia rojo -> verde -> azul.
 *   - Mientras se toca el touch pad: LED azul encendido.
 *   - Si el TSI no responde: LED rojo parpadeando.
 */

#include "board.h"
#include "systick.h"
#include "led.h"
#include "touch.h"

static void startup_led_test(void)
{
	for (int i = 0; i < LED_COUNT; i++) {
		led_set((led_t)i, true);
		delay_ms(200);
		led_set((led_t)i, false);
	}
}

static void fatal_error_blink(void)
{
	for (;;) {
		led_toggle(LED_RED);
		delay_ms(150);
	}
}

int main(void)
{
	BOARD_InitHardware();
	systick_init();
	led_init();

	startup_led_test();

	if (!touch_init()) {
		fatal_error_blink();
	}

	for (;;) {
		switch (touch_poll()) {
		case TOUCH_EVENT_PRESSED:
			led_set(LED_BLUE, true);
			break;
		case TOUCH_EVENT_RELEASED:
			led_set(LED_BLUE, false);
			break;
		case TOUCH_EVENT_NONE:
		default:
			break;
		}

		/* Aquí va la lógica de la aplicación. */
	}
}
