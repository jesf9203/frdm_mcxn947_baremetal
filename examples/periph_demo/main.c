/*
 * periph_demo: firmware de prueba de GPIO, UART, I2C y ADC.
 *
 * Expone los periféricos por la consola (VCOM, 115200 8N1) con los comandos
 * de src/shell.h, para probarlos igual en Renode (renode/tests/periph_demo.robot)
 * y en la placa con un terminal serie.
 *
 * Además avisa sin que se le pregunte:
 *   "evt sw2" / "evt sw3"   al presionar un botón (interrupción GPIO)
 *
 * No reemplaza la aplicación (src/main.c): es un objetivo aparte del CMake.
 */

#include "board.h"
#include "systick.h"
#include "led.h"
#include "button.h"
#include "console.h"
#include "i2c_bus.h"
#include "adc.h"
#include "shell.h"
#include "version.h"

static void ops_led_set(int led, bool on)
{
	led_set((led_t)led, on);
}

static bool ops_button_pressed(int button)
{
	return button_is_pressed((button_t)button);
}

static const shell_ops_t s_ops = {
	.version = g_fw_version,
	.led_set = ops_led_set,
	.button_pressed = ops_button_pressed,
	.adc_read = adc_read,
	.adc_to_mv = adc_raw_to_mv,
	.i2c_read = i2c_bus_read_reg,
	.i2c_write = i2c_bus_write_reg,
};

int main(void)
{
	char line[96];
	char out[128];

	BOARD_InitHardware();
	systick_init();
	led_init();
	button_init();
	console_init();
	i2c_bus_init();
	adc_init();

	console_printf("\r\nperiph_demo %s\r\nready\r\n", g_fw_version);

	for (;;) {
		if (console_poll_line(line, sizeof(line))) {
			(void)shell_execute(&s_ops, line, out, sizeof(out));
			console_printf("%s\r\n", out);
		}
		if (button_take_press(BUTTON_SW2)) {
			console_write("evt sw2\r\n");
		}
		if (button_take_press(BUTTON_SW3)) {
			console_write("evt sw3\r\n");
		}
	}
}
