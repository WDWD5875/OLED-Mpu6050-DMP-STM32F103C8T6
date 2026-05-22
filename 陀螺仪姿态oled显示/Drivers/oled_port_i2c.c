#include "oled_port_i2c.h"

static uint8_t oled_i2c_wait_event(uint32_t event)
{
    uint32_t timeout = OLED_I2C_TIMEOUT;

    while (I2C_CheckEvent(OLED_I2C_INSTANCE, event) == ERROR) {
        if (timeout-- == 0U) {
            return 0U;
        }
    }

    return 1U;
}

static uint8_t oled_i2c_wait_not_busy(void)
{
    uint32_t timeout = OLED_I2C_TIMEOUT;

    while (I2C_GetFlagStatus(OLED_I2C_INSTANCE, I2C_FLAG_BUSY) == SET) {
        if (timeout-- == 0U) {
            return 0U;
        }
    }

    return 1U;
}

void oled_port_i2c_init(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef i2c;

    RCC_APB2PeriphClockCmd(OLED_I2C_GPIO_RCC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(OLED_I2C_RCC_APB1, ENABLE);

#if (OLED_I2C_USE_REMAP != 0U)
    GPIO_PinRemapConfig(GPIO_Remap_I2C1, ENABLE);
#endif

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = OLED_I2C_SCL_PIN | OLED_I2C_SDA_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(OLED_I2C_GPIO_PORT, &gpio);

    I2C_DeInit(OLED_I2C_INSTANCE);
    I2C_StructInit(&i2c);
    i2c.I2C_Mode = I2C_Mode_I2C;
    i2c.I2C_DutyCycle = I2C_DutyCycle_2;
    i2c.I2C_OwnAddress1 = 0x00U;
    i2c.I2C_Ack = I2C_Ack_Enable;
    i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    i2c.I2C_ClockSpeed = OLED_I2C_CLOCK_HZ;
    I2C_Init(OLED_I2C_INSTANCE, &i2c);
    I2C_Cmd(OLED_I2C_INSTANCE, ENABLE);
}

uint8_t oled_port_i2c_write(uint8_t addr8, const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == 0) || (len == 0U)) {
        return 0U;
    }

    if (oled_i2c_wait_not_busy() == 0U) {
        I2C_GenerateSTOP(OLED_I2C_INSTANCE, ENABLE);
        return 0U;
    }

    I2C_GenerateSTART(OLED_I2C_INSTANCE, ENABLE);
    if (oled_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT) == 0U) {
        I2C_GenerateSTOP(OLED_I2C_INSTANCE, ENABLE);
        return 0U;
    }

    I2C_Send7bitAddress(OLED_I2C_INSTANCE, addr8, I2C_Direction_Transmitter);
    if (oled_i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U) {
        I2C_GenerateSTOP(OLED_I2C_INSTANCE, ENABLE);
        return 0U;
    }

    for (i = 0U; i < len; i++) {
        I2C_SendData(OLED_I2C_INSTANCE, data[i]);
        if (oled_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) {
            I2C_GenerateSTOP(OLED_I2C_INSTANCE, ENABLE);
            return 0U;
        }
    }

    I2C_GenerateSTOP(OLED_I2C_INSTANCE, ENABLE);
    return 1U;
}

void oled_port_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        volatile uint32_t i;

        for (i = 0U; i < (SystemCoreClock / 8000U); i++) {
        }
    }
}
