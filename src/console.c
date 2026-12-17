#include "console.h"
#include "board.h"
#include "fsl_lpuart.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define LINE_MAX 96U

static char   s_rx[LINE_MAX];
static size_t s_rx_len;

void console_init(void)
{
	lpuart_config_t cfg;

	BOARD_InitConsole();

	LPUART_GetDefaultConfig(&cfg);
	cfg.baudRate_Bps = BOARD_CONSOLE_BAUD;
	cfg.enableTx = true;
	cfg.enableRx = true;
	(void)LPUART_Init(BOARD_CONSOLE_UART, &cfg, BOARD_CONSOLE_CLK_HZ);
	s_rx_len = 0U;
}

void console_write(const char *s)
{
	(void)LPUART_WriteBlocking(BOARD_CONSOLE_UART, (const uint8_t *)s, strlen(s));
}

void console_printf(const char *fmt, ...)
{
	char buf[128];
	va_list ap;

	va_start(ap, fmt);
	(void)vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	console_write(buf);
}

bool console_poll_line(char *line, size_t size)
{
	while ((LPUART_GetStatusFlags(BOARD_CONSOLE_UART) & (uint32_t)kLPUART_RxDataRegFullFlag) != 0U) {
		char c = (char)LPUART_ReadByte(BOARD_CONSOLE_UART);

		if (c == '\r' || c == '\n') {
			if (s_rx_len == 0U) {
				continue; /* "\r\n": el segundo carácter no es otra línea */
			}
			size_t n = (s_rx_len < size - 1U) ? s_rx_len : size - 1U;
			memcpy(line, s_rx, n);
			line[n] = '\0';
			s_rx_len = 0U;
			return true;
		}
		if (s_rx_len < LINE_MAX) {
			s_rx[s_rx_len++] = c;
		}
	}
	return false;
}
