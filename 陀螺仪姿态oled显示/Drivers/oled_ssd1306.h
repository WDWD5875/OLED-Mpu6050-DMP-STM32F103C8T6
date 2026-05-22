#ifndef OLED_SSD1306_H
#define OLED_SSD1306_H

#include <stdint.h>

void oled_init(void);
void oled_clear(void);
void oled_set_cursor(uint8_t page, uint8_t x);
void oled_show_char(uint8_t line, uint8_t column, char ch);
void oled_show_string(uint8_t line, uint8_t column, const char *string);
void oled_show_num(uint8_t line, uint8_t column, uint32_t number, uint8_t length);
void oled_show_hex_num(uint8_t line, uint8_t column, uint32_t number, uint8_t length);

#endif
