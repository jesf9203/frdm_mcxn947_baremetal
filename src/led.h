/*
 * LED RGB de la FRDM-MCXN947 (tres LEDs independientes, activos en bajo).
 * Esta API trabaja en lógica positiva: led_set(LED_RED, true) lo enciende.
 */
#ifndef LED_H
#define LED_H

#include <stdbool.h>

typedef enum {
	LED_RED = 0,
	LED_GREEN,
	LED_BLUE,
	LED_COUNT
} led_t;

/* Configura los tres pines como salida, todos apagados. */
void led_init(void);

void led_set(led_t led, bool on);
void led_toggle(led_t led);
bool led_get(led_t led);

/* Enciende/apaga los tres a la vez (bit0 = rojo, bit1 = verde, bit2 = azul). */
void led_set_rgb(unsigned int mask);

#endif /* LED_H */
