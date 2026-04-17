#include "ssd1306.h"

#include <stddef.h>

#include "asm_support.h"

#define SSD1306_CONTROL_COMMAND 0x00U
#define SSD1306_CONTROL_DATA    0x40U

#define SSD1306_CMD_SET_CONTRAST            0x81U
#define SSD1306_CMD_DISPLAY_ALL_ON_RESUME   0xA4U
#define SSD1306_CMD_DISPLAY_ALL_ON          0xA5U
#define SSD1306_CMD_NORMAL_DISPLAY          0xA6U
#define SSD1306_CMD_INVERT_DISPLAY          0xA7U
#define SSD1306_CMD_DISPLAY_OFF             0xAEU
#define SSD1306_CMD_DISPLAY_ON              0xAFU
#define SSD1306_CMD_MEMORY_MODE             0x20U
#define SSD1306_CMD_COLUMN_ADDR             0x21U
#define SSD1306_CMD_PAGE_ADDR               0x22U
#define SSD1306_CMD_PAGE_START              0xB0U
#define SSD1306_CMD_LOWER_COLUMN_START      0x00U
#define SSD1306_CMD_HIGHER_COLUMN_START     0x10U
#define SSD1306_CMD_START_LINE              0x40U
#define SSD1306_CMD_SEGMENT_REMAP_NORMAL    0xA0U
#define SSD1306_CMD_SEGMENT_REMAP_REVERSED  0xA1U
#define SSD1306_CMD_MULTIPLEX_RATIO         0xA8U
#define SSD1306_CMD_COM_SCAN_NORMAL         0xC0U
#define SSD1306_CMD_COM_SCAN_REVERSED       0xC8U
#define SSD1306_CMD_DISPLAY_OFFSET          0xD3U
#define SSD1306_CMD_DISPLAY_CLOCK_DIV       0xD5U
#define SSD1306_CMD_PRECHARGE               0xD9U
#define SSD1306_CMD_COM_PINS                0xDAU
#define SSD1306_CMD_VCOM_DETECT             0xDBU
#define SSD1306_CMD_CHARGE_PUMP             0x8DU
#define SSD1306_CMD_DEACTIVATE_SCROLL       0x2EU
#define SSD1306_CMD_ACTIVATE_SCROLL         0x2FU
#define SSD1306_CMD_RIGHT_SCROLL            0x26U
#define SSD1306_CMD_LEFT_SCROLL             0x27U
#define SSD1306_CMD_VERTICAL_RIGHT_SCROLL   0x29U
#define SSD1306_CMD_VERTICAL_LEFT_SCROLL    0x2AU
#define SSD1306_CMD_VERTICAL_SCROLL_AREA    0xA3U

static uint8_t g_ssd1306_address = SSD1306_DEFAULT_ADDRESS;
static uint8_t g_ssd1306_buffer[SSD1306_BUFFER_SIZE];

static const uint8_t ssd1306_digit_segments[10] = {
    0x3FU, 0x06U, 0x5BU, 0x4FU, 0x66U, 0x6DU, 0x7DU, 0x07U, 0x7FU, 0x6FU};

static i2c_bus_status_t ssd1306_send_commands(const uint8_t *commands, uint16_t count)
{
    return i2c_bus_write_prefixed(g_ssd1306_address, SSD1306_CONTROL_COMMAND, commands, count);
}

static i2c_bus_status_t ssd1306_send_command1(uint8_t command)
{
    return ssd1306_send_commands(&command, 1U);
}

static void ssd1306_draw_seven_segment(uint8_t x, uint8_t y, uint8_t segments)
{
    const uint8_t width = 18U;
    const uint8_t height = 31U;
    const uint8_t thickness = 3U;
    const uint8_t vertical = 12U;

    if ((segments & 0x01U) != 0U) {
        ssd1306_fill_rect((uint8_t)(x + thickness), y, (uint8_t)(width - (2U * thickness)), thickness, true);
    }
    if ((segments & 0x02U) != 0U) {
        ssd1306_fill_rect((uint8_t)(x + width - thickness), (uint8_t)(y + thickness), thickness, vertical, true);
    }
    if ((segments & 0x04U) != 0U) {
        ssd1306_fill_rect((uint8_t)(x + width - thickness), (uint8_t)(y + 16U), thickness, vertical, true);
    }
    if ((segments & 0x08U) != 0U) {
        ssd1306_fill_rect((uint8_t)(x + thickness), (uint8_t)(y + height - thickness), (uint8_t)(width - (2U * thickness)), thickness, true);
    }
    if ((segments & 0x10U) != 0U) {
        ssd1306_fill_rect(x, (uint8_t)(y + 16U), thickness, vertical, true);
    }
    if ((segments & 0x20U) != 0U) {
        ssd1306_fill_rect(x, (uint8_t)(y + thickness), thickness, vertical, true);
    }
    if ((segments & 0x40U) != 0U) {
        ssd1306_fill_rect((uint8_t)(x + thickness), (uint8_t)(y + 14U), (uint8_t)(width - (2U * thickness)), thickness, true);
    }
}

static uint8_t ssd1306_glyph_width(char ch)
{
    if (ch == '.') {
        return 4U;
    }

    if (ch == '-') {
        return 10U;
    }

    return 18U;
}

static void ssd1306_draw_glyph(uint8_t x, char ch)
{
    if ((ch >= '0') && (ch <= '9')) {
        ssd1306_draw_seven_segment(x, 0U, ssd1306_digit_segments[(uint8_t)(ch - '0')]);
        return;
    }

    if (ch == '-') {
        ssd1306_fill_rect(x, 14U, 10U, 3U, true);
        return;
    }

    if (ch == '.') {
        ssd1306_fill_rect(x, 27U, 4U, 4U, true);
    }
}

const uint8_t *ssd1306_buffer(void)
{
    return g_ssd1306_buffer;
}

i2c_bus_status_t ssd1306_init(uint8_t address7)
{
    static const uint8_t init_sequence[] = {
        SSD1306_CMD_DISPLAY_OFF,
        SSD1306_CMD_DISPLAY_CLOCK_DIV, 0x80U,
        SSD1306_CMD_MULTIPLEX_RATIO, 0x1FU,
        SSD1306_CMD_DISPLAY_OFFSET, 0x00U,
        SSD1306_CMD_START_LINE | 0x00U,
        SSD1306_CMD_CHARGE_PUMP, 0x14U,
        SSD1306_CMD_MEMORY_MODE, SSD1306_ADDRESSING_HORIZONTAL,
        SSD1306_CMD_SEGMENT_REMAP_REVERSED,
        SSD1306_CMD_COM_SCAN_REVERSED,
        SSD1306_CMD_COM_PINS, 0x02U,
        SSD1306_CMD_SET_CONTRAST, 0x8FU,
        SSD1306_CMD_PRECHARGE, 0xF1U,
        SSD1306_CMD_VCOM_DETECT, 0x40U,
        SSD1306_CMD_DISPLAY_ALL_ON_RESUME,
        SSD1306_CMD_NORMAL_DISPLAY,
        SSD1306_CMD_DEACTIVATE_SCROLL,
        SSD1306_CMD_DISPLAY_ON};
    i2c_bus_status_t status;

    g_ssd1306_address = address7;
    asm_memset_u8(g_ssd1306_buffer, 0x00U, SSD1306_BUFFER_SIZE);

    status = ssd1306_send_commands(init_sequence, (uint16_t)sizeof(init_sequence));
    if (status != I2C_BUS_OK) {
        return status;
    }

    return ssd1306_flush();
}

void ssd1306_clear(void)
{
    asm_memset_u8(g_ssd1306_buffer, 0x00U, SSD1306_BUFFER_SIZE);
}

void ssd1306_fill(uint8_t pattern)
{
    asm_memset_u8(g_ssd1306_buffer, pattern, SSD1306_BUFFER_SIZE);
}

void ssd1306_set_pixel(uint8_t x, uint8_t y, bool on)
{
    uint16_t index;
    uint8_t bit_mask;

    if ((x >= SSD1306_WIDTH) || (y >= SSD1306_HEIGHT)) {
        return;
    }

    index = (uint16_t)x + (((uint16_t)y >> 3) * SSD1306_WIDTH);
    bit_mask = (uint8_t)(1U << (y & 0x07U));

    if (on) {
        g_ssd1306_buffer[index] |= bit_mask;
    } else {
        g_ssd1306_buffer[index] &= (uint8_t)~bit_mask;
    }
}

void ssd1306_fill_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool on)
{
    uint8_t x_end;
    uint8_t y_end;
    uint8_t xi;
    uint8_t yi;

    if ((width == 0U) || (height == 0U) || (x >= SSD1306_WIDTH) || (y >= SSD1306_HEIGHT)) {
        return;
    }

    x_end = (uint8_t)(x + width);
    y_end = (uint8_t)(y + height);

    if (x_end > SSD1306_WIDTH) {
        x_end = SSD1306_WIDTH;
    }

    if (y_end > SSD1306_HEIGHT) {
        y_end = SSD1306_HEIGHT;
    }

    for (yi = y; yi < y_end; ++yi) {
        for (xi = x; xi < x_end; ++xi) {
            ssd1306_set_pixel(xi, yi, on);
        }
    }
}

void ssd1306_draw_temperature_tenths(int16_t temp_tenths)
{
    char glyphs[6];
    uint8_t widths[6];
    uint8_t count = 0U;
    uint8_t index;
    uint8_t x = 0U;
    uint8_t total_width = 0U;
    uint16_t gap_total;
    int16_t magnitude = temp_tenths;
    uint16_t whole;
    uint8_t tenths;

    ssd1306_clear();

    if (magnitude < 0) {
        glyphs[count++] = '-';
        magnitude = (int16_t)-magnitude;
    }

    whole = (uint16_t)(magnitude / 10);
    tenths = (uint8_t)(magnitude % 10);

    if (whole > 99U) {
        whole = 99U;
        tenths = 9U;
    }

    if (whole >= 10U) {
        glyphs[count++] = (char)('0' + (whole / 10U));
        glyphs[count++] = (char)('0' + (whole % 10U));
    } else {
        glyphs[count++] = (char)('0' + whole);
    }

    glyphs[count++] = '.';
    glyphs[count++] = (char)('0' + tenths);

    for (index = 0U; index < count; ++index) {
        widths[index] = ssd1306_glyph_width(glyphs[index]);
        total_width = (uint8_t)(total_width + widths[index]);
    }

    gap_total = (uint16_t)(count - 1U) * 2U;
    if ((uint16_t)total_width + gap_total < SSD1306_WIDTH) {
        x = (uint8_t)((SSD1306_WIDTH - total_width - gap_total) / 2U);
    }

    for (index = 0U; index < count; ++index) {
        ssd1306_draw_glyph(x, glyphs[index]);
        x = (uint8_t)(x + widths[index] + 2U);
    }
}

i2c_bus_status_t ssd1306_flush(void)
{
    uint16_t offset;
    i2c_bus_status_t status;

    status = ssd1306_set_memory_mode(SSD1306_ADDRESSING_HORIZONTAL);
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = ssd1306_set_column_range(0U, (uint8_t)(SSD1306_WIDTH - 1U));
    if (status != I2C_BUS_OK) {
        return status;
    }

    status = ssd1306_set_page_range(0U, (uint8_t)(SSD1306_VISIBLE_PAGES - 1U));
    if (status != I2C_BUS_OK) {
        return status;
    }

    for (offset = 0U; offset < SSD1306_BUFFER_SIZE; offset += 32U) {
        uint16_t chunk = (uint16_t)(SSD1306_BUFFER_SIZE - offset);

        if (chunk > 32U) {
            chunk = 32U;
        }

        status = i2c_bus_write_prefixed(g_ssd1306_address,
                                        SSD1306_CONTROL_DATA,
                                        &g_ssd1306_buffer[offset],
                                        chunk);
        if (status != I2C_BUS_OK) {
            return status;
        }
    }

    return I2C_BUS_OK;
}

i2c_bus_status_t ssd1306_display_on(bool on)
{
    return ssd1306_send_command1(on ? SSD1306_CMD_DISPLAY_ON : SSD1306_CMD_DISPLAY_OFF);
}

i2c_bus_status_t ssd1306_set_contrast(uint8_t contrast)
{
    const uint8_t command[] = {SSD1306_CMD_SET_CONTRAST, contrast};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_invert(bool invert)
{
    return ssd1306_send_command1(invert ? SSD1306_CMD_INVERT_DISPLAY : SSD1306_CMD_NORMAL_DISPLAY);
}

i2c_bus_status_t ssd1306_resume_ram_content(void)
{
    return ssd1306_send_command1(SSD1306_CMD_DISPLAY_ALL_ON_RESUME);
}

i2c_bus_status_t ssd1306_set_memory_mode(ssd1306_addressing_mode_t mode)
{
    const uint8_t command[] = {SSD1306_CMD_MEMORY_MODE, (uint8_t)mode};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_column_range(uint8_t start, uint8_t end)
{
    const uint8_t command[] = {SSD1306_CMD_COLUMN_ADDR, start, end};

    return ssd1306_send_commands(command, 3U);
}

i2c_bus_status_t ssd1306_set_page_range(uint8_t start_page, uint8_t end_page)
{
    const uint8_t command[] = {SSD1306_CMD_PAGE_ADDR, (uint8_t)(start_page & 0x07U), (uint8_t)(end_page & 0x07U)};

    return ssd1306_send_commands(command, 3U);
}

i2c_bus_status_t ssd1306_set_page_start(uint8_t page)
{
    return ssd1306_send_command1((uint8_t)(SSD1306_CMD_PAGE_START | (page & 0x07U)));
}

i2c_bus_status_t ssd1306_set_column_start(uint8_t column)
{
    const uint8_t command[] = {
        (uint8_t)(SSD1306_CMD_LOWER_COLUMN_START | (column & 0x0FU)),
        (uint8_t)(SSD1306_CMD_HIGHER_COLUMN_START | ((column >> 4) & 0x0FU))};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_display_offset(uint8_t offset)
{
    const uint8_t command[] = {SSD1306_CMD_DISPLAY_OFFSET, offset};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_display_start_line(uint8_t line)
{
    return ssd1306_send_command1((uint8_t)(SSD1306_CMD_START_LINE | (line & 0x3FU)));
}

i2c_bus_status_t ssd1306_set_segment_remap(bool reverse)
{
    return ssd1306_send_command1(reverse ? SSD1306_CMD_SEGMENT_REMAP_REVERSED : SSD1306_CMD_SEGMENT_REMAP_NORMAL);
}

i2c_bus_status_t ssd1306_set_com_scan_reverse(bool reverse)
{
    return ssd1306_send_command1(reverse ? SSD1306_CMD_COM_SCAN_REVERSED : SSD1306_CMD_COM_SCAN_NORMAL);
}

i2c_bus_status_t ssd1306_set_multiplex_ratio(uint8_t mux_minus_one)
{
    const uint8_t command[] = {SSD1306_CMD_MULTIPLEX_RATIO, mux_minus_one};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_com_pins(uint8_t value)
{
    const uint8_t command[] = {SSD1306_CMD_COM_PINS, value};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_display_clock(uint8_t value)
{
    const uint8_t command[] = {SSD1306_CMD_DISPLAY_CLOCK_DIV, value};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_precharge(uint8_t value)
{
    const uint8_t command[] = {SSD1306_CMD_PRECHARGE, value};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_vcom_detect(uint8_t value)
{
    const uint8_t command[] = {SSD1306_CMD_VCOM_DETECT, value};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_set_charge_pump(bool enable)
{
    const uint8_t command[] = {SSD1306_CMD_CHARGE_PUMP, (uint8_t)(enable ? 0x14U : 0x10U)};

    return ssd1306_send_commands(command, 2U);
}

i2c_bus_status_t ssd1306_deactivate_scroll(void)
{
    return ssd1306_send_command1(SSD1306_CMD_DEACTIVATE_SCROLL);
}

i2c_bus_status_t ssd1306_activate_scroll(void)
{
    return ssd1306_send_command1(SSD1306_CMD_ACTIVATE_SCROLL);
}

i2c_bus_status_t ssd1306_set_vertical_scroll_area(uint8_t top_fixed_rows, uint8_t scroll_rows)
{
    const uint8_t command[] = {SSD1306_CMD_VERTICAL_SCROLL_AREA, (uint8_t)(top_fixed_rows & 0x3FU), (uint8_t)(scroll_rows & 0x7FU)};

    return ssd1306_send_commands(command, 3U);
}

i2c_bus_status_t ssd1306_start_scroll_right(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame)
{
    const uint8_t command[] = {
        SSD1306_CMD_RIGHT_SCROLL,
        0x00U,
        (uint8_t)(start_page & 0x07U),
        (uint8_t)frame,
        (uint8_t)(end_page & 0x07U),
        0x00U,
        0xFFU,
        SSD1306_CMD_ACTIVATE_SCROLL};

    return ssd1306_send_commands(command, 8U);
}

i2c_bus_status_t ssd1306_start_scroll_left(uint8_t start_page, uint8_t end_page, ssd1306_scroll_frame_t frame)
{
    const uint8_t command[] = {
        SSD1306_CMD_LEFT_SCROLL,
        0x00U,
        (uint8_t)(start_page & 0x07U),
        (uint8_t)frame,
        (uint8_t)(end_page & 0x07U),
        0x00U,
        0xFFU,
        SSD1306_CMD_ACTIVATE_SCROLL};

    return ssd1306_send_commands(command, 8U);
}

i2c_bus_status_t ssd1306_start_scroll_diag_right(uint8_t start_page,
                                                  uint8_t end_page,
                                                  ssd1306_scroll_frame_t frame,
                                                  uint8_t vertical_offset)
{
    const uint8_t command[] = {
        SSD1306_CMD_VERTICAL_RIGHT_SCROLL,
        0x00U,
        (uint8_t)(start_page & 0x07U),
        (uint8_t)frame,
        (uint8_t)(end_page & 0x07U),
        (uint8_t)(vertical_offset & 0x3FU),
        SSD1306_CMD_ACTIVATE_SCROLL};
    i2c_bus_status_t status;

    status = ssd1306_set_vertical_scroll_area(0U, SSD1306_HEIGHT);
    if (status != I2C_BUS_OK) {
        return status;
    }

    return ssd1306_send_commands(command, 7U);
}

i2c_bus_status_t ssd1306_start_scroll_diag_left(uint8_t start_page,
                                                 uint8_t end_page,
                                                 ssd1306_scroll_frame_t frame,
                                                 uint8_t vertical_offset)
{
    const uint8_t command[] = {
        SSD1306_CMD_VERTICAL_LEFT_SCROLL,
        0x00U,
        (uint8_t)(start_page & 0x07U),
        (uint8_t)frame,
        (uint8_t)(end_page & 0x07U),
        (uint8_t)(vertical_offset & 0x3FU),
        SSD1306_CMD_ACTIVATE_SCROLL};
    i2c_bus_status_t status;

    status = ssd1306_set_vertical_scroll_area(0U, SSD1306_HEIGHT);
    if (status != I2C_BUS_OK) {
        return status;
    }

    return ssd1306_send_commands(command, 7U);
}