#include "bmp180.h"

#include <stddef.h>

#include <debug.h>

#define BMP180_REG_CONTROL            0xF4U
#define BMP180_REG_RESULT_MSB         0xF6U
#define BMP180_REG_CALIB_START        0xAAU
#define BMP180_REG_CALIB_LENGTH       22U

#define BMP180_CMD_TEMPERATURE        0x2EU
#define BMP180_CMD_PRESSURE_BASE      0x34U

typedef struct
{
    uint8_t address;
    uint8_t chip_id;
    uint8_t oversampling;
    uint8_t ready;
    bmp180_calibration_t calibration;
} bmp180_device_t;

static bmp180_device_t g_bmp180 = {0};

static const bmp180_calibration_t g_bmp180_reference_calibration = {
    408,
    -72,
    -14383,
    32741U,
    32757U,
    23153U,
    6190,
    4,
    -32768,
    -8711,
    2868};

static const uint8_t g_bmp180_pressure_delay_ms[4] = {5U, 8U, 14U, 26U};

static int16_t bmp180_read_i16(const uint8_t *buffer)
{
    return (int16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
}

static uint16_t bmp180_read_u16(const uint8_t *buffer)
{
    return (uint16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
}

static uint8_t bmp180_calibration_is_valid(const bmp180_calibration_t *calibration)
{
    const uint8_t *bytes = (const uint8_t *)calibration;
    uint8_t index;

    for (index = 0U; index < BMP180_REG_CALIB_LENGTH; index += 2U) {
        uint16_t value = (uint16_t)(((uint16_t)bytes[index] << 8) | bytes[index + 1U]);

        if ((value == 0x0000U) || (value == 0xFFFFU)) {
            return 0U;
        }
    }

    return 1U;
}

static void bmp180_decode_calibration(bmp180_calibration_t *calibration, const uint8_t *raw)
{
    calibration->ac1 = bmp180_read_i16(&raw[0]);
    calibration->ac2 = bmp180_read_i16(&raw[2]);
    calibration->ac3 = bmp180_read_i16(&raw[4]);
    calibration->ac4 = bmp180_read_u16(&raw[6]);
    calibration->ac5 = bmp180_read_u16(&raw[8]);
    calibration->ac6 = bmp180_read_u16(&raw[10]);
    calibration->b1 = bmp180_read_i16(&raw[12]);
    calibration->b2 = bmp180_read_i16(&raw[14]);
    calibration->mb = bmp180_read_i16(&raw[16]);
    calibration->mc = bmp180_read_i16(&raw[18]);
    calibration->md = bmp180_read_i16(&raw[20]);
}

static int32_t bmp180_compute_b5(const bmp180_calibration_t *calibration, int32_t ut)
{
    int32_t x1;
    int32_t x2;

    x1 = ((ut - (int32_t)calibration->ac6) * (int32_t)calibration->ac5) >> 15;
    x2 = ((int32_t)calibration->mc << 11) / (x1 + (int32_t)calibration->md);

    return x1 + x2;
}

static int32_t bmp180_compute_temperature(int32_t b5)
{
    return (b5 + 8) >> 4;
}

static int32_t bmp180_compute_pressure(const bmp180_calibration_t *calibration,
                                       int32_t up,
                                       int32_t b5,
                                       uint8_t oversampling)
{
    int32_t b6;
    int32_t x1;
    int32_t x2;
    int32_t x3;
    int32_t b3;
    uint32_t b4;
    uint32_t b7;
    int32_t pressure;

    b6 = b5 - 4000;
    x1 = ((int32_t)calibration->b2 * ((b6 * b6) >> 12)) >> 11;
    x2 = ((int32_t)calibration->ac2 * b6) >> 11;
    x3 = x1 + x2;
    b3 = (((((int32_t)calibration->ac1 * 4) + x3) << oversampling) + 2) >> 2;

    x1 = ((int32_t)calibration->ac3 * b6) >> 13;
    x2 = ((int32_t)calibration->b1 * ((b6 * b6) >> 12)) >> 16;
    x3 = (x1 + x2 + 2) >> 2;
    b4 = ((uint32_t)calibration->ac4 * (uint32_t)(x3 + 32768)) >> 15;
    b7 = (uint32_t)(up - b3) * (uint32_t)(50000U >> oversampling);

    if (b7 < 0x80000000U) {
        pressure = (int32_t)((b7 << 1) / b4);
    } else {
        pressure = (int32_t)((b7 / b4) << 1);
    }

    x1 = (pressure >> 8) * (pressure >> 8);
    x1 = (x1 * 3038) >> 16;
    x2 = (-7357 * pressure) >> 16;
    pressure += (x1 + x2 + 3791) >> 4;

    return pressure;
}

static i2c_bus_status_t bmp180_read_uncompensated_temperature(int32_t *ut)
{
    uint8_t msb;
    uint8_t lsb;
    i2c_bus_status_t status;

    status = i2c_bus_write_register(g_bmp180.address, BMP180_REG_CONTROL, BMP180_CMD_TEMPERATURE);
    if (status != I2C_BUS_OK) {
        return status;
    }

    Delay_Ms(5U);

    status = i2c_bus_read_u8(g_bmp180.address, BMP180_REG_RESULT_MSB, &msb);
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = i2c_bus_read_u8(g_bmp180.address, (uint8_t)(BMP180_REG_RESULT_MSB + 1U), &lsb);
    if (status != I2C_BUS_OK) {
        return status;
    }

    *ut = (int32_t)(((uint16_t)msb << 8) | lsb);
    return I2C_BUS_OK;
}

static i2c_bus_status_t bmp180_read_uncompensated_pressure(int32_t *up)
{
    uint8_t msb;
    uint8_t lsb;
    uint8_t xlsb;
    uint8_t command;
    i2c_bus_status_t status;

    command = (uint8_t)(BMP180_CMD_PRESSURE_BASE + (g_bmp180.oversampling << 6));

    status = i2c_bus_write_register(g_bmp180.address, BMP180_REG_CONTROL, command);
    if (status != I2C_BUS_OK) {
        return status;
    }

    Delay_Ms(g_bmp180_pressure_delay_ms[g_bmp180.oversampling & 0x03U]);

    status = i2c_bus_read_u8(g_bmp180.address, BMP180_REG_RESULT_MSB, &msb);
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = i2c_bus_read_u8(g_bmp180.address, (uint8_t)(BMP180_REG_RESULT_MSB + 1U), &lsb);
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = i2c_bus_read_u8(g_bmp180.address, (uint8_t)(BMP180_REG_RESULT_MSB + 2U), &xlsb);
    if (status != I2C_BUS_OK) {
        return status;
    }

    *up = (int32_t)((((uint32_t)msb << 16) | ((uint32_t)lsb << 8) | xlsb) >> (8U - g_bmp180.oversampling));
    return I2C_BUS_OK;
}

i2c_bus_status_t bmp180_init(uint8_t address7, uint8_t oversampling)
{
    uint8_t raw[BMP180_REG_CALIB_LENGTH];
    i2c_bus_status_t status;

    if (oversampling > 3U) {
        return I2C_BUS_ERR_PARAM;
    }

    g_bmp180.address = address7;
    g_bmp180.oversampling = oversampling;
    g_bmp180.ready = 0U;

    status = i2c_bus_read_u8(address7, BMP180_CHIP_ID_REG, &g_bmp180.chip_id);
    if (status != I2C_BUS_OK) {
        return status;
    }

    if (g_bmp180.chip_id != BMP180_CHIP_ID_VALUE) {
        return I2C_BUS_ERR_PARAM;
    }

    status = i2c_bus_read_bytes_incrementing(address7, BMP180_REG_CALIB_START, raw, BMP180_REG_CALIB_LENGTH);
    if (status != I2C_BUS_OK) {
        return status;
    }

    bmp180_decode_calibration(&g_bmp180.calibration, raw);

    if (bmp180_calibration_is_valid(&g_bmp180.calibration) == 0U) {
        return I2C_BUS_ERR_PARAM;
    }

    g_bmp180.ready = 1U;
    return I2C_BUS_OK;
}

bool bmp180_ready(void)
{
    return g_bmp180.ready != 0U;
}

uint8_t bmp180_chip_id(void)
{
    return g_bmp180.chip_id;
}

uint8_t bmp180_oversampling(void)
{
    return g_bmp180.oversampling;
}

const bmp180_calibration_t *bmp180_calibration(void)
{
    return &g_bmp180.calibration;
}

i2c_bus_status_t bmp180_measure(bmp180_measurement_t *measurement)
{
    i2c_bus_status_t status;

    if ((measurement == NULL) || (g_bmp180.ready == 0U)) {
        return I2C_BUS_ERR_PARAM;
    }

    status = bmp180_read_uncompensated_temperature(&measurement->ut);
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = bmp180_read_uncompensated_pressure(&measurement->up);
    if (status != I2C_BUS_OK) {
        return status;
    }

    measurement->b5 = bmp180_compute_b5(&g_bmp180.calibration, measurement->ut);
    measurement->temperature_tenths_c = bmp180_compute_temperature(measurement->b5);
    measurement->pressure_pa = bmp180_compute_pressure(&g_bmp180.calibration,
                                                       measurement->up,
                                                       measurement->b5,
                                                       g_bmp180.oversampling);
    return I2C_BUS_OK;
}

void bmp180_run_reference_case(bmp180_measurement_t *measurement)
{
    if (measurement == NULL) {
        return;
    }

    measurement->ut = 27898;
    measurement->up = 23843;
    measurement->b5 = bmp180_compute_b5(&g_bmp180_reference_calibration, measurement->ut);
    measurement->temperature_tenths_c = bmp180_compute_temperature(measurement->b5);
    measurement->pressure_pa = bmp180_compute_pressure(&g_bmp180_reference_calibration,
                                                       measurement->up,
                                                       measurement->b5,
                                                       0U);
}