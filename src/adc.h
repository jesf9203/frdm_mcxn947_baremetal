/*
 * ADC0 (LPADC) en modo de 12 bits, disparo por software y lectura bloqueante.
 * Configuración del ejemplo lpadc/polling del SDK para la FRDM-MCXN947.
 */
#ifndef ADC_H
#define ADC_H

#include <stdbool.h>
#include <stdint.h>

void adc_init(void);

/* Convierte el canal (lado A) y devuelve la cuenta de 12 bits (0-4095). */
bool adc_read(uint8_t channel, uint16_t *raw12);

/* Cuenta de 12 bits a milivoltios con la referencia de la placa. */
uint32_t adc_raw_to_mv(uint16_t raw12);

#endif /* ADC_H */
