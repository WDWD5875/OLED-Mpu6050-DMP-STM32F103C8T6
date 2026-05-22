#ifndef OLED_PORT_I2C_H
#define OLED_PORT_I2C_H

#include "stm32f10x.h"
#include <stdint.h>

/*
 * SSD1306 OLED I2C 端口层。
 *
 * 默认使用 STM32F103 硬件 I2C1 重映射：
 * SCL = PB8, SDA = PB9。
 *
 * 如果你的项目使用 I2C1 默认脚：
 * SCL = PB6, SDA = PB7，
 * 可以把 OLED_I2C_USE_REMAP 改成 0。
 */
#ifndef OLED_I2C_INSTANCE
#define OLED_I2C_INSTANCE          I2C1
#endif

#ifndef OLED_I2C_RCC_APB1
#define OLED_I2C_RCC_APB1          RCC_APB1Periph_I2C1
#endif

#ifndef OLED_I2C_GPIO_PORT
#define OLED_I2C_GPIO_PORT         GPIOB
#endif

#ifndef OLED_I2C_GPIO_RCC
#define OLED_I2C_GPIO_RCC          RCC_APB2Periph_GPIOB
#endif

#ifndef OLED_I2C_USE_REMAP
#define OLED_I2C_USE_REMAP         1U
#endif

#if (OLED_I2C_USE_REMAP != 0U)
#define OLED_I2C_SCL_PIN           GPIO_Pin_8
#define OLED_I2C_SDA_PIN           GPIO_Pin_9
#else
#define OLED_I2C_SCL_PIN           GPIO_Pin_6
#define OLED_I2C_SDA_PIN           GPIO_Pin_7
#endif

#ifndef OLED_I2C_CLOCK_HZ
#define OLED_I2C_CLOCK_HZ          400000U
#endif

/* SSD1306 常见 7bit 地址是 0x3C，对应标准库发送用 8bit 地址 0x78。 */
#ifndef OLED_I2C_ADDR_8BIT
#define OLED_I2C_ADDR_8BIT         0x78U
#endif

#ifndef OLED_I2C_TIMEOUT
#define OLED_I2C_TIMEOUT           100000U
#endif

void oled_port_i2c_init(void);
uint8_t oled_port_i2c_write(uint8_t addr8, const uint8_t *data, uint16_t len);
void oled_port_delay_ms(uint32_t ms);

#endif
