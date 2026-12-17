#include "i2c_bus.h"
#include "board.h"
#include "fsl_lpi2c.h"

#define I2C_BAUD_HZ 100000U

void i2c_bus_init(void)
{
	lpi2c_master_config_t cfg;

	BOARD_InitI2c();

	LPI2C_MasterGetDefaultConfig(&cfg);
	cfg.baudRate_Hz = I2C_BAUD_HZ;
	LPI2C_MasterInit(BOARD_I2C, &cfg, BOARD_I2C_CLK_HZ);
}

static bool transfer(uint8_t addr, uint8_t reg, uint8_t *data, size_t len, lpi2c_direction_t dir)
{
	lpi2c_master_transfer_t xfer = {
		.flags = kLPI2C_TransferDefaultFlag,
		.slaveAddress = addr,
		.direction = dir,
		.subaddress = reg,
		.subaddressSize = 1U,
		.data = data,
		.dataSize = len,
	};

	return LPI2C_MasterTransferBlocking(BOARD_I2C, &xfer) == kStatus_Success;
}

bool i2c_bus_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
	return transfer(addr, reg, data, len, kLPI2C_Read);
}

bool i2c_bus_write_reg(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len)
{
	/* El SDK no modifica el buffer en escritura, pero lo declara sin const. */
	return transfer(addr, reg, (uint8_t *)data, len, kLPI2C_Write);
}
