/*
 * Maestro I2C en LPI2C2 (header Arduino), 100 kHz, transferencias bloqueantes.
 *
 * Patrón típico de sensor: escribir el número de registro y leer/escribir
 * a partir de él (con repeated start en la lectura).
 */
#ifndef I2C_BUS_H
#define I2C_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void i2c_bus_init(void);

bool i2c_bus_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, size_t len);
bool i2c_bus_write_reg(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len);

#endif /* I2C_BUS_H */
