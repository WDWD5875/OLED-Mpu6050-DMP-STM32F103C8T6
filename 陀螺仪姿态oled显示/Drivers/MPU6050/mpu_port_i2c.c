#include "mpu_port_i2c.h"

static volatile unsigned long mpu_ms_ticks;

static uint8_t mpu_i2c_wait_event(uint32_t event)
{
    uint32_t timeout = MPU_I2C_TIMEOUT;

    while (I2C_CheckEvent(MPU_I2C_INSTANCE, event) == ERROR) {
        if (timeout-- == 0U) {
            return 0U;
        }
    }

    return 1U;
}

static uint8_t mpu_i2c_wait_not_busy(void)
{
    uint32_t timeout = MPU_I2C_TIMEOUT;

    while (I2C_GetFlagStatus(MPU_I2C_INSTANCE, I2C_FLAG_BUSY) == SET) {
        if (timeout-- == 0U) {
            return 0U;
        }
    }

    return 1U;
}

void mpu_port_i2c_init(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef i2c;

    RCC_APB2PeriphClockCmd(MPU_I2C_GPIO_RCC, ENABLE);
    RCC_APB1PeriphClockCmd(MPU_I2C_RCC_APB1, ENABLE);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = MPU_I2C_SCL_PIN | MPU_I2C_SDA_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU_I2C_GPIO_PORT, &gpio);

    I2C_DeInit(MPU_I2C_INSTANCE);
    I2C_StructInit(&i2c);
    i2c.I2C_Mode = I2C_Mode_I2C;
    i2c.I2C_DutyCycle = I2C_DutyCycle_2;
    i2c.I2C_OwnAddress1 = 0x00U;
    i2c.I2C_Ack = I2C_Ack_Enable;
    i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    i2c.I2C_ClockSpeed = MPU_I2C_CLOCK_HZ;
    I2C_Init(MPU_I2C_INSTANCE, &i2c);
    I2C_Cmd(MPU_I2C_INSTANCE, ENABLE);
}

int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data)
{
    uint8_t i;
    uint8_t addr8 = (uint8_t)(addr << 1);

    if ((data == 0) || (len == 0U)) {
        return 1;
    }

    if (mpu_i2c_wait_not_busy() == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_GenerateSTART(MPU_I2C_INSTANCE, ENABLE);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_Send7bitAddress(MPU_I2C_INSTANCE, addr8, I2C_Direction_Transmitter);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_SendData(MPU_I2C_INSTANCE, reg);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    for (i = 0U; i < len; i++) {
        I2C_SendData(MPU_I2C_INSTANCE, data[i]);
        if (mpu_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) {
            I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
            return 1;
        }
    }

    I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
    return 0;
}

int i2cRead(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    uint8_t i;
    uint8_t addr8 = (uint8_t)(addr << 1);

    if ((buf == 0) || (len == 0U)) {
        return 1;
    }

    if (mpu_i2c_wait_not_busy() == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_GenerateSTART(MPU_I2C_INSTANCE, ENABLE);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_Send7bitAddress(MPU_I2C_INSTANCE, addr8, I2C_Direction_Transmitter);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_SendData(MPU_I2C_INSTANCE, reg);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_GenerateSTART(MPU_I2C_INSTANCE, ENABLE);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    I2C_Send7bitAddress(MPU_I2C_INSTANCE, addr8, I2C_Direction_Receiver);
    if (mpu_i2c_wait_event(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) == 0U) {
        I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        return 1;
    }

    for (i = 0U; i < len; i++) {
        if (i == (uint8_t)(len - 1U)) {
            I2C_AcknowledgeConfig(MPU_I2C_INSTANCE, DISABLE);
            I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
        }

        if (mpu_i2c_wait_event(I2C_EVENT_MASTER_BYTE_RECEIVED) == 0U) {
            I2C_AcknowledgeConfig(MPU_I2C_INSTANCE, ENABLE);
            I2C_GenerateSTOP(MPU_I2C_INSTANCE, ENABLE);
            return 1;
        }
        buf[i] = I2C_ReceiveData(MPU_I2C_INSTANCE);
    }

    I2C_AcknowledgeConfig(MPU_I2C_INSTANCE, ENABLE);
    return 0;
}

void mpu_delay_ms(unsigned long ms)
{
    while (ms-- != 0UL) {
        volatile uint32_t i;

        mpu_ms_ticks++;
        for (i = 0U; i < (SystemCoreClock / 8000U); i++) {
        }
    }
}

void mpu_get_ms(unsigned long *time)
{
    if (time != 0) {
        *time = mpu_ms_ticks;
    }
}
