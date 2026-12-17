/*
 * Consola por la VCOM del MCU-Link (LPUART4, 115200 8N1).
 *
 * TX bloqueante; RX por sondeo, sin interrupciones: console_poll_line() se
 * llama en cada vuelta del lazo y devuelve true cuando llegó una línea.
 */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>

void console_init(void);

void console_write(const char *s);
void console_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/*
 * Junta caracteres recibidos hasta '\r' o '\n'. Cuando hay una línea
 * completa la copia (sin el fin de línea, terminada en '\0') y devuelve true.
 * Lo que no cabe en 'size' se descarta.
 */
bool console_poll_line(char *line, size_t size);

#endif /* CONSOLE_H */
