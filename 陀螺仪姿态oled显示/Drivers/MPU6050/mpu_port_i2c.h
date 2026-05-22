#ifndef MPU_PORT_I2C_H
#define MPU_PORT_I2C_H

#include "stm32f10x.h"
#include <stdint.h>

#ifndef MPU_I2C_INSTANCE
#define MPU_I2C_INSTANCE           I2C2
#endif

#ifndef MPU_I2C_RCC_APB1
#define MPU_I2C_RCC_APB1           RCC_APB1Periph_I2C2
#endif

#ifndef MPU_I2C_GPIO_PORT
#define MPU_I2C_GPIO_PORT          GPIOB
#endif

#ifndef MPU_I2C_GPIO_RCC
#define MPU_I2C_GPIO_RCC           RCC_APB2Periph_GPIOB
#endif

#ifndef MPU_I2C_SCL_PIN
#define MPU_I2C_SCL_PIN            GPIO_Pin_10
#endif

#ifndef MPU_I2C_SDA_PIN
#define MPU_I2C_SDA_PIN            GPIO_Pin_11
#endif

#ifndef MPU_I2C_CLOCK_HZ
#define MPU_I2C_CLOCK_HZ           100000U
#endif

#ifndef MPU_I2C_TIMEOUT
#define MPU_I2C_TIMEOUT            100000U
#endif

#define MPU6050_ADDR_7BIT          0x68U

void mpu_port_i2c_init(void);
int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);
int i2cRead(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf);
void mpu_delay_ms(unsigned long ms);
void mpu_get_ms(unsigned long *time);

#endif
