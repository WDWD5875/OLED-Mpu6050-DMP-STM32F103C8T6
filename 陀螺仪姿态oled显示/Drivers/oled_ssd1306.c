#include "oled_ssd1306.h"
#include "oled_font.h"
#include "oled_port_i2c.h"

static void oled_write_command(uint8_t command)
{
    uint8_t buf[2];

    buf[0] = 0x00U;
    buf[1] = command;
    (void)oled_port_i2c_write(OLED_I2C_ADDR_8BIT, buf, 2U);
}

static void oled_write_data_block(const uint8_t *data, uint8_t len)
{
    uint8_t buf[17];
    uint8_t i;

    if ((data == 0) || (len == 0U) || (len > 16U)) {
        return;
    }

    buf[0] = 0x40U;
    for (i = 0U; i < len; i++) {
        buf[1U + i] = data[i];
    }

    (void)oled_port_i2c_write(OLED_I2C_ADDR_8BIT, buf, (uint16_t)(len + 1U));
}

static uint32_t oled_pow10(uint8_t length)
{
    uint32_t value = 1U;

    while (length-- != 0U) {
        value *= 10U;
    }

    return value;
}

void oled_set_cursor(uint8_t page, uint8_t x)
{
    oled_write_command((uint8_t)(0xB0U | (page & 0x07U)));
    oled_write_command((uint8_t)(0x10U | ((x & 0xF0U) >> 4)));
    oled_write_command((uint8_t)(0x00U | (x & 0x0FU)));
}

void oled_clear(void)
{
    static const uint8_t zeros[16] = {0};
    uint8_t page;
    uint8_t block;

    for (page = 0U; page < 8U; page++) {
        oled_set_cursor(page, 0U);
        for (block = 0U; block < 8U; block++) {
            oled_write_data_block(zeros, 16U);
        }
    }
}

void oled_init(void)
{
    oled_port_i2c_init();
    oled_port_delay_ms(100U);

    oled_write_command(0xAEU);
    oled_write_command(0xD5U);
    oled_write_command(0x80U);
    oled_write_command(0xA8U);
    oled_write_command(0x3FU);
    oled_write_command(0xD3U);
    oled_write_command(0x00U);
    oled_write_command(0x40U);
    oled_write_command(0xA1U);
    oled_write_command(0xC8U);
    oled_write_command(0xDAU);
    oled_write_command(0x12U);
    oled_write_command(0x81U);
    oled_write_command(0xCFU);
    oled_write_command(0xD9U);
    oled_write_command(0xF1U);
    oled_write_command(0xDBU);
    oled_write_command(0x30U);
    oled_write_command(0xA4U);
    oled_write_command(0xA6U);
    oled_write_command(0x8DU);
    oled_write_command(0x14U);
    oled_write_command(0xAFU);

    oled_clear();
}

void oled_show_char(uint8_t line, uint8_t column, char ch)
{
    uint8_t index;

    if ((line < 1U) || (line > 4U) || (column < 1U) || (column > 16U)) {
        return;
    }

    if ((ch < ' ') || (ch > '~')) {
        ch = ' ';
    }

    index = (uint8_t)(ch - ' ');
    oled_set_cursor((uint8_t)((line - 1U) * 2U), (uint8_t)((column - 1U) * 8U));
    oled_write_data_block(&OLED_F8x16[index][0], 8U);
    oled_set_cursor((uint8_t)((line - 1U) * 2U + 1U), (uint8_t)((column - 1U) * 8U));
    oled_write_data_block(&OLED_F8x16[index][8], 8U);
}

void oled_show_string(uint8_t line, uint8_t column, const char *string)
{
    while ((string != 0) && (*string != '\0') && (column <= 16U)) {
        oled_show_char(line, column, *string);
        column++;
        string++;
    }
}

void oled_show_num(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;

    for (i = 0U; i < length; i++) {
        uint32_t divisor = oled_pow10((uint8_t)(length - i - 1U));
        uint8_t digit = (uint8_t)((number / divisor) % 10U);
        oled_show_char(line, (uint8_t)(column + i), (char)('0' + digit));
    }
}

void oled_show_hex_num(uint8_t line, uint8_t column, uint32_t number, uint8_t length)
{
    uint8_t i;

    for (i = 0U; i < length; i++) {
        uint8_t shift = (uint8_t)((length - i - 1U) * 4U);
        uint8_t digit = (uint8_t)((number >> shift) & 0x0FU);
        char ch = (digit < 10U) ? (char)('0' + digit) : (char)('A' + digit - 10U);
        oled_show_char(line, (uint8_t)(column + i), ch);
    }
}
