#include "shell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARGS 20

/* Separa 'buf' en palabras (modifica el buffer). */
static int split(char *buf, char *argv[], int max)
{
	int argc = 0;
	char *p = buf;

	while (*p != '\0' && argc < max) {
		while (*p == ' ' || *p == '\t') {
			*p++ = '\0';
		}
		if (*p == '\0') {
			break;
		}
		argv[argc++] = p;
		while (*p != '\0' && *p != ' ' && *p != '\t') {
			p++;
		}
	}
	return argc;
}

/* Número sin signo en decimal o 0x hex, con tope 'max'. */
static bool parse_uint(const char *s, unsigned long max, unsigned long *value)
{
	char *end;
	unsigned long v;

	if (s == NULL || *s == '\0' || *s == '-') {
		return false;
	}
	v = strtoul(s, &end, 0);
	if (*end != '\0' || v > max) {
		return false;
	}
	*value = v;
	return true;
}

static bool reply(char *out, size_t size, bool ok, const char *fmt, const char *arg)
{
	(void)snprintf(out, size, fmt, arg);
	return ok;
}

static bool cmd_led(const shell_ops_t *ops, int argc, char *argv[], char *out, size_t size)
{
	static const char names[] = "rgb";
	unsigned long on;
	const char *which;

	if (argc != 3 || strlen(argv[1]) != 1U || (which = strchr(names, argv[1][0])) == NULL ||
	    !parse_uint(argv[2], 1UL, &on)) {
		return reply(out, size, false, "err uso: led <r|g|b> <0|1>", NULL);
	}
	ops->led_set((int)(which - names), on != 0UL);
	return reply(out, size, true, "ok", NULL);
}

static bool cmd_btn(const shell_ops_t *ops, char *out, size_t size)
{
	(void)snprintf(out, size, "sw2=%d sw3=%d", ops->button_pressed(0) ? 1 : 0,
		       ops->button_pressed(1) ? 1 : 0);
	return true;
}

static bool cmd_adc(const shell_ops_t *ops, int argc, char *argv[], char *out, size_t size)
{
	unsigned long ch;
	uint16_t raw;

	if (argc != 2 || !parse_uint(argv[1], 31UL, &ch)) {
		return reply(out, size, false, "err uso: adc <canal 0-31>", NULL);
	}
	if (!ops->adc_read((uint8_t)ch, &raw)) {
		return reply(out, size, false, "err adc sin respuesta", NULL);
	}
	(void)snprintf(out, size, "adc ch=%lu raw=%u mv=%lu", ch, (unsigned)raw,
		       (unsigned long)ops->adc_to_mv(raw));
	return true;
}

static bool cmd_i2c(const shell_ops_t *ops, int argc, char *argv[], char *out, size_t size)
{
	uint8_t data[SHELL_I2C_MAX];
	unsigned long addr;
	unsigned long reg;
	unsigned long v;

	if (argc < 4 || strlen(argv[1]) != 1U || !parse_uint(argv[2], 0x7FUL, &addr) ||
	    !parse_uint(argv[3], 0xFFUL, &reg)) {
		return reply(out, size, false, "err uso: i2c r <addr> <reg> <n> | i2c w <addr> <reg> <b0> ...", NULL);
	}

	if (argv[1][0] == 'r') {
		if (argc != 5 || !parse_uint(argv[4], SHELL_I2C_MAX, &v) || v == 0UL) {
			return reply(out, size, false, "err n debe ser 1-16", NULL);
		}
		if (!ops->i2c_read((uint8_t)addr, (uint8_t)reg, data, (size_t)v)) {
			return reply(out, size, false, "err i2c nack", NULL);
		}
		size_t used = (size_t)snprintf(out, size, "i2c");
		for (unsigned long i = 0; i < v && used < size; i++) {
			used += (size_t)snprintf(out + used, size - used, " %02x", (unsigned)data[i]);
		}
		return true;
	}

	if (argv[1][0] == 'w') {
		int n = argc - 4;

		if (n < 1 || n > (int)SHELL_I2C_MAX) {
			return reply(out, size, false, "err entre 1 y 16 bytes", NULL);
		}
		for (int i = 0; i < n; i++) {
			if (!parse_uint(argv[4 + i], 0xFFUL, &v)) {
				return reply(out, size, false, "err byte invalido: %s", argv[4 + i]);
			}
			data[i] = (uint8_t)v;
		}
		if (!ops->i2c_write((uint8_t)addr, (uint8_t)reg, data, (size_t)n)) {
			return reply(out, size, false, "err i2c nack", NULL);
		}
		return reply(out, size, true, "ok", NULL);
	}

	return reply(out, size, false, "err uso: i2c r|w ...", NULL);
}

bool shell_execute(const shell_ops_t *ops, const char *line, char *out, size_t out_size)
{
	char buf[96];
	char *argv[MAX_ARGS];
	int argc;

	if (out_size == 0U) {
		return false;
	}
	out[0] = '\0';
	(void)snprintf(buf, sizeof(buf), "%s", line);
	argc = split(buf, argv, MAX_ARGS);
	if (argc == 0) {
		return false;
	}

	if (strcmp(argv[0], "ping") == 0) {
		return reply(out, out_size, true, "pong", NULL);
	}
	if (strcmp(argv[0], "ver") == 0) {
		return reply(out, out_size, true, "%s", ops->version);
	}
	if (strcmp(argv[0], "led") == 0) {
		return cmd_led(ops, argc, argv, out, out_size);
	}
	if (strcmp(argv[0], "btn") == 0) {
		return cmd_btn(ops, out, out_size);
	}
	if (strcmp(argv[0], "adc") == 0) {
		return cmd_adc(ops, argc, argv, out, out_size);
	}
	if (strcmp(argv[0], "i2c") == 0) {
		return cmd_i2c(ops, argc, argv, out, out_size);
	}
	if (strcmp(argv[0], "help") == 0) {
		return reply(out, out_size, true, "ping ver led btn adc i2c help", NULL);
	}
	return reply(out, out_size, false, "err comando desconocido: %s", argv[0]);
}
