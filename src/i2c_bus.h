#ifndef I2C_BUS_H
#define I2C_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    I2C_BUS_OK = 0,
    I2C_BUS_ERR_PARAM = 1,
    I2C_BUS_ERR_TIMEOUT = 2,
    I2C_BUS_ERR_BUSY = 3,
    I2C_BUS_ERR_NACK = 4,
    I2C_BUS_ERR_BERR = 5,
    I2C_BUS_ERR_ARLO = 6,
    I2C_BUS_ERR_OVR = 7
} i2c_bus_status_t;

typedef struct
{
    uint32_t clock_hz;
    uint32_t timeout_cycles;
} i2c_bus_config_t;

void i2c_bus_init(const i2c_bus_config_t *config);
void i2c_bus_reset(void);
i2c_bus_status_t i2c_bus_probe(uint8_t address7);
i2c_bus_status_t i2c_bus_write_prefixed(uint8_t address7, uint8_t prefix, const uint8_t *data, uint16_t length);
i2c_bus_status_t i2c_bus_write_register(uint8_t address7, uint8_t reg, uint8_t value);
i2c_bus_status_t i2c_bus_read_u8(uint8_t address7, uint8_t reg, uint8_t *value);
i2c_bus_status_t i2c_bus_read_bytes_incrementing(uint8_t address7, uint8_t start_reg, uint8_t *data, uint16_t length);

#ifdef __cplusplus
}
#endif

#endif