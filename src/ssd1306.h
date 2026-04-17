#ifndef SSD1306_H
#define SSD1306_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "i2c_bus.h"

#define SSD1306_DEFAULT_ADDRESS        0x3CU
#define SSD1306_WIDTH                  128U
#define SSD1306_HEIGHT                 32U
#define SSD1306_VISIBLE_PAGES          4U
#define SSD1306_BUFFER_SIZE            (SSD1306_WIDTH * SSD1306_VISIBLE_PAGES)

typedef enum
{
    SSD1306_ADDRESSING_HORIZONTAL = 0x00,
    SSD1306_ADDRESSING_VERTICAL = 0x01,
    SSD1306_ADDRESSING_PAGE = 0x02
} ssd1306_addressing_mode_t;

typedef enum
{
    SSD1306_SCROLL_5_FRAMES = 0x00,
    SSD1306_SCROLL_64_FRAMES = 0x01,
    SSD1306_SCROLL_128_FRAMES = 0x02,
    SSD1306_SCROLL_256_FRAMES = 0x03,
    SSD1306_SCROLL_3_FRAMES = 0x04,
    SSD1306_SCROLL_4_FRAMES = 0x05,
    SSD1306_SCROLL_25_FRAMES = 0x06,
    SSD1306_SCROLL_2_FRAMES = 0x07
} ssd1306_scroll_frame_t;

i2c_bus_status_t ssd1306_init(uint8_t address7);
void ssd1306_clear(void);
void ssd1306_fill(uint8_t pattern);
void ssd1306_set_pixel(uint8_t x, uint8_t y, bool on);
void ssd1306_fill_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool on);
void ssd1306_draw_temperature_tenths(int16_t temp_tenths);
i2c_bus_status_t ssd1306_flush(void);
i2c_bus_status_t ssd1306_display_on(bool on);
i2c_bus_status_t ssd1306_set_contrast(uint8_t contrast);
i2c_bus_status_t ssd1306_set_invert(bool invert);
i2c_bus_status_t ssd1306_resume_ram_content(void);
i2c_bus_status_t ssd1306_set_memory_mode(ssd1306_addressing_mode_t mode);
i2c_bus_status_t ssd1306_set_column_range(uint8_t start, uint8_t end);
i2c_bus_status_t ssd1306_set_page_range(uint8_t start_page, uint8_t end_page);
i2c_bus_status_t ssd1306_set_page_start(uint8_t page);
i2c_bus_status_t ssd1306_set_column_start(uint8_t column);
i2c_bus_status_t ssd1306_set_display_offset(uint8_t offset);
i2c_bus_status_t ssd1306_set_display_start_line(uint8_t line);
i2c_bus_status_t ssd1306_set_segment_remap(bool reverse);
i2c_bus_status_t ssd1306_set_com_scan_reverse(bool reverse);
i2c_bus_status_t ssd1306_set_multiplex_ratio(uint8_t mux_minus_one);
i2c_bus_status_t ssd1306_set_com_pins(uint8_t value);
i2c_bus_status_t ssd1306_set_display_clock(uint8_t value);
i2c_bus_status_t ssd1306_set_precharge(uint8_t value);
i2c_bus_status_t ssd1306_set_vcom_detect(uint8_t value);
i2c_bus_status_t ssd1306_set_charge_pump(bool enable);
i2c_bus_status_t ssd1306_deactivate_scroll(void);
i2c_bus_status_t ssd1306_activate_scroll(void);
i2c_bus_status_t ssd1306_set_vertical_scroll_area(uint8_t top_fixed_rows, uint8_t scroll_rows);
i2c_bus_status_t ssd1306_start_scroll_right(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame);
i2c_bus_status_t ssd1306_start_scroll_left(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame);
i2c_bus_status_t ssd1306_start_scroll_diag_right(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame, uint8_t vertical_offset);
i2c_bus_status_t ssd1306_start_scroll_diag_left(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame, uint8_t vertical_offset);
const uint8_t *ssd1306_buffer(void);

#ifdef __cplusplus
}
#endif

#endif