/*
 * Temporización periódica sin dependencias de hardware (se prueba con unit
 * tests en el PC). La resta en uint32_t hace que funcione aunque el contador
 * de milisegundos se desborde (~49 días).
 */
#ifndef PERIODIC_H
#define PERIODIC_H

#include <stdbool.h>
#include <stdint.h>

/* Milisegundos transcurridos desde 'since' hasta 'now'. */
static inline uint32_t periodic_elapsed(uint32_t now, uint32_t since)
{
	return now - since;
}

/*
 * true si han pasado al menos period_ms desde *last; en ese caso *last = now.
 */
static inline bool periodic_due(uint32_t now, uint32_t *last, uint32_t period_ms)
{
	if (periodic_elapsed(now, *last) >= period_ms) {
		*last = now;
		return true;
	}
	return false;
}

#endif /* PERIODIC_H */
