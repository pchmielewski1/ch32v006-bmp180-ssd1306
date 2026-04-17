#ifndef BMP180_H
#define BMP180_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "i2c_bus.h"

#define BMP180_DEFAULT_ADDRESS 0x77U
#define BMP180_CHIP_ID_REG     0xD0U
#define BMP180_CHIP_ID_VALUE   0x55U

typedef struct
{
    int16_t ac1;
    int16_t ac2;
    int16_t ac3;
    uint16_t ac4;
    uint16_t ac5;
    uint16_t ac6;
    int16_t b1;
    int16_t b2;
    int16_t mb;
    int16_t mc;
    int16_t md;
} bmp180_calibration_t;

typedef struct
{
    int32_t ut;
    int32_t up;
    int32_t b5;
    int32_t temperature_tenths_c;
    int32_t pressure_pa;
} bmp180_measurement_t;

i2c_bus_status_t bmp180_init(uint8_t address7, uint8_t oversampling);
bool bmp180_ready(void);
uint8_t bmp180_chip_id(void);
uint8_t bmp180_oversampling(void);
const bmp180_calibration_t *bmp180_calibration(void);
i2c_bus_status_t bmp180_measure(bmp180_measurement_t *measurement);
void bmp180_run_reference_case(bmp180_measurement_t *measurement);

#ifdef __cplusplus
}
#endif

#endif