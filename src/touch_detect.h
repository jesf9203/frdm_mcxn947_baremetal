/*
 * Detección de toque a partir de lecturas del TSI, sin dependencias de
 * hardware (se prueba con unit tests en el PC).
 *
 *   delta = lectura - línea base
 *
 * - Toque: delta > press_threshold. Suelto: delta < release_threshold
 *   (histéresis: release_threshold < press_threshold).
 * - Sin toque, la línea base sigue lentamente a la lectura (temperatura,
 *   humedad): se mueve 1/2^drift_shift de la diferencia en cada muestra.
 *   Con toque se congela para no "aprenderse" el dedo.
 */
#ifndef TOUCH_DETECT_H
#define TOUCH_DETECT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	TOUCH_EVENT_NONE = 0,
	TOUCH_EVENT_PRESSED,
	TOUCH_EVENT_RELEASED,
} touch_event_t;

typedef struct {
	int32_t baseline_q;        /* línea base en punto fijo (<< drift_shift) */
	int32_t delta;             /* última diferencia lectura - línea base */
	int32_t press_threshold;
	int32_t release_threshold;
	uint8_t drift_shift;
	bool    pressed;
} touch_detect_t;

/* Promedio de n lecturas (para calibrar la línea base). n = 0 devuelve 0. */
uint16_t touch_detect_average(const uint16_t *samples, uint32_t n);

void touch_detect_init(touch_detect_t *td, uint16_t baseline,
		       int32_t press_threshold, int32_t release_threshold,
		       uint8_t drift_shift);

/* Procesa una lectura y devuelve el cambio de estado, si lo hay. */
touch_event_t touch_detect_update(touch_detect_t *td, uint16_t counter);

uint16_t touch_detect_baseline(const touch_detect_t *td);

#endif /* TOUCH_DETECT_H */
