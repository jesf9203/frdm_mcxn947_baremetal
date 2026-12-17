/*
 * Intérprete de comandos de texto (una línea -> una respuesta).
 *
 * No toca hardware: recibe las operaciones como punteros a función, así que
 * se prueba en el PC (tests/test_shell.c) y en Renode/placa se le pasan las
 * implementaciones reales.
 *
 * Comandos (números en decimal o 0x hex):
 *   ping                              -> pong
 *   ver                               -> <cadena de versión>
 *   led <r|g|b> <0|1>                 -> ok
 *   btn                               -> sw2=<0|1> sw3=<0|1>      (1 = presionado)
 *   adc <canal>                       -> adc ch=<c> raw=<0-4095> mv=<mV>
 *   i2c r <addr> <reg> <n>            -> i2c <b0> <b1> ...        (hex, n <= 16)
 *   i2c w <addr> <reg> <b0> [b1 ...]  -> ok
 *   help                              -> lista de comandos
 * Errores: "err <motivo>".
 */
#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SHELL_I2C_MAX 16U

typedef struct {
	const char *version;
	void (*led_set)(int led, bool on);            /* 0 = rojo, 1 = verde, 2 = azul */
	bool (*button_pressed)(int button);           /* 0 = SW2, 1 = SW3 */
	bool (*adc_read)(uint8_t channel, uint16_t *raw12);
	uint32_t (*adc_to_mv)(uint16_t raw12);
	bool (*i2c_read)(uint8_t addr, uint8_t reg, uint8_t *data, size_t len);
	bool (*i2c_write)(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len);
} shell_ops_t;

/*
 * Ejecuta 'line' y escribe la respuesta (sin fin de línea) en 'out'.
 * Devuelve false si el comando no se reconoce o tiene un error.
 */
bool shell_execute(const shell_ops_t *ops, const char *line, char *out, size_t out_size);

#endif /* SHELL_H */
