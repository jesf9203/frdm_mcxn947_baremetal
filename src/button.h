/*
 * Botones SW2 y SW3 de la FRDM-MCXN947 (activos en bajo, pull-up interno).
 *
 * button_is_pressed() lee el nivel actual. Además cada flanco de bajada
 * (pulsación) genera una interrupción GPIO que queda registrada hasta que
 * se consume con button_take_press().
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>

typedef enum {
	BUTTON_SW2 = 0,
	BUTTON_SW3,
	BUTTON_COUNT
} button_t;

void button_init(void);
bool button_is_pressed(button_t b);

/* true si hubo una pulsación desde la última llamada (y la consume). */
bool button_take_press(button_t b);

#endif /* BUTTON_H */
