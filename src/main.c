#include <debug.h>
#include <stdbool.h>
#include <stdint.h>

#include "bmp180.h"
#include "board.h"
#include "i2c_bus.h"
#include "ssd1306.h"

static const i2c_bus_config_t g_i2c_config = {100000U, 480000U};

static void print_status(const char *label, i2c_bus_status_t status)
{
    printf("%s:%u\r\n", label, (unsigned)status);
}

static void print_boot_banner(void)
{
    printf("SystemClk:%lu\r\n", SystemCoreClock);
    printf("ChipID:%08lx\r\n", DBGMCU_GetCHIPID());
    printf("ClockPath:HSI->PLL 48MHz\r\n");
    printf("DebugUART:USART1 TX=PD5 115200\r\n");
    printf("I2C1:PC1/PC2 pull-up 10k\r\n");
    printf("OLED:SSD1306 128x32\r\n");
    printf("BARO:BMP180\r\n");
}

static void print_bmp180_reference(void)
{
    bmp180_measurement_t reference = {0};

    bmp180_run_reference_case(&reference);
    printf("BMP180Ref:T=%ld.%ldC P=%ldPa\r\n",
           reference.temperature_tenths_c / 10,
           reference.temperature_tenths_c < 0 ? -(reference.temperature_tenths_c % 10) : (reference.temperature_tenths_c % 10),
           reference.pressure_pa);
}

static void print_bmp180_calibration(void)
{
    const bmp180_calibration_t *calibration = bmp180_calibration();

    printf("BMP180ID:%02x OSS:%u\r\n", bmp180_chip_id(), bmp180_oversampling());
    printf("AC1:%d AC2:%d AC3:%d\r\n", calibration->ac1, calibration->ac2, calibration->ac3);
    printf("AC4:%u AC5:%u AC6:%u\r\n", calibration->ac4, calibration->ac5, calibration->ac6);
    printf("B1:%d B2:%d MB:%d\r\n", calibration->b1, calibration->b2, calibration->mb);
    printf("MC:%d MD:%d\r\n", calibration->mc, calibration->md);
}

int main(void)
{
    i2c_bus_status_t status;
    bmp180_measurement_t measurement = {0};

#ifdef NVIC_PriorityGroup_1
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
#endif

    SystemCoreClockUpdate();
    Delay_Init();
    board_led_init();

    USART_Printf_Init(115200);

    /* Give PlatformIO Monitor time to open after upload/reset. */
    Delay_Ms(1200);
    print_boot_banner();
    print_bmp180_reference();

    i2c_bus_init(&g_i2c_config);

    status = i2c_bus_probe(SSD1306_DEFAULT_ADDRESS);
    print_status("ProbeSSD1306", status);

    status = i2c_bus_probe(BMP180_DEFAULT_ADDRESS);
    print_status("ProbeBMP180", status);

    status = ssd1306_init(SSD1306_DEFAULT_ADDRESS);
    print_status("InitSSD1306", status);

    status = bmp180_init(BMP180_DEFAULT_ADDRESS, 0U);
    print_status("InitBMP180", status);

    if (status == I2C_BUS_OK) {
        print_bmp180_calibration();
    }

    while (1) {
        board_led_toggle();

        status = bmp180_measure(&measurement);
        if (status == I2C_BUS_OK) {
            printf("UT:%ld UP:%ld T:%ld.%ldC P:%ldPa\r\n",
                   measurement.ut,
                   measurement.up,
                   measurement.temperature_tenths_c / 10,
                   measurement.temperature_tenths_c < 0 ? -(measurement.temperature_tenths_c % 10) : (measurement.temperature_tenths_c % 10),
                   measurement.pressure_pa);

            ssd1306_draw_temperature_tenths((int16_t)measurement.temperature_tenths_c);
            status = ssd1306_flush();
            if (status != I2C_BUS_OK) {
                print_status("FlushSSD1306", status);
            }
        } else {
            print_status("MeasureBMP180", status);
            ssd1306_fill(0x00U);
            ssd1306_fill_rect(0U, 0U, SSD1306_WIDTH, 4U, true);
            ssd1306_fill_rect(0U, 28U, SSD1306_WIDTH, 4U, true);
            (void)ssd1306_flush();
        }

        Delay_Ms(500);
    }
}
