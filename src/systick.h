/*
 * Base de tiempo de 1 ms con SysTick.
 */
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/* Configura SysTick a 1 kHz. Requiere SystemCoreClock ya actualizado. */
void systick_init(void);

/* Milisegundos desde systick_init() (se desborda a los ~49 días). */
uint32_t millis(void);

/* Espera activa. Usar solo en arranque/pruebas: bloquea el lazo principal. */
void delay_ms(uint32_t ms);

/*
 * true si han pasado al menos period_ms desde *last; en ese caso actualiza
 * *last. Útil para tareas periódicas no bloqueantes en el lazo principal.
 */
int every_ms(uint32_t *last, uint32_t period_ms);

#endif /* SYSTICK_H */
