/*
 * Touch pad de la FRDM-MCXN947 (TSI0 canal 3, self-capacitance), no bloqueante.
 *
 * Uso en el lazo principal:
 *
 *     touch_init();
 *     for (;;) {
 *         switch (touch_poll()) {
 *         case TOUCH_EVENT_PRESSED:  ...; break;
 *         case TOUCH_EVENT_RELEASED: ...; break;
 *         default: break;
 *         }
 *     }
 *
 * Funcionamiento: cada TOUCH_SCAN_PERIOD_MS se dispara un escaneo por
 * software; la interrupción de fin de escaneo guarda la lectura y
 * touch_poll() la procesa. Al tocar, el contador del TSI SUBE respecto a la
 * línea base: delta = contador - baseline (medido: ruido ±5, dedo ~+390).
 */
#ifndef TOUCH_H
#define TOUCH_H

#include <stdbool.h>
#include <stdint.h>

#include "touch_detect.h"

/* Ajustables según el pad y la carcasa. */
#define TOUCH_SCAN_PERIOD_MS     20U   /* periodo entre escaneos */
#define TOUCH_THRESHOLD          150   /* delta para considerar "tocado" */
#define TOUCH_RELEASE_THRESHOLD  75    /* delta para considerar "suelto" (histéresis) */

/* touch_event_t y la lógica de detección están en touch_detect.h. */

/*
 * Inicializa el TSI y calibra la línea base (no tocar el pad durante el
 * arranque). Requiere BOARD_InitHardware() y systick_init().
 * Devuelve false si el TSI no responde (p. ej. sin reloj funcional).
 */
bool touch_init(void);

/* Llamar continuamente desde el lazo principal. Devuelve los cambios de estado. */
touch_event_t touch_poll(void);

/* Estado actual (con histéresis). */
bool touch_is_pressed(void);

/* Diagnóstico: última lectura, línea base y delta. */
uint16_t touch_get_counter(void);
uint16_t touch_get_baseline(void);
int32_t touch_get_delta(void);

#endif /* TOUCH_H */
