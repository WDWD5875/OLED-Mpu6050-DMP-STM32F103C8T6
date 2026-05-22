#include "debug_timing.h"

#include "stm32f10x.h"

#define DWT_CTRL_REG             (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG           (*(volatile uint32_t *)0xE0001004UL)
#define DWT_CTRL_CYCCNTENA       (1UL << 0)

volatile uint32_t debug_mpu_read_cycles;
volatile uint32_t debug_mpu_read_us;
volatile uint32_t debug_oled_refresh_cycles;
volatile uint32_t debug_oled_refresh_us;
volatile uint32_t debug_total_update_cycles;
volatile uint32_t debug_total_update_us;
volatile uint32_t debug_update_count;
volatile uint32_t debug_last_read_ok;
volatile int16_t debug_gyro_raw_x;
volatile int16_t debug_gyro_raw_y;
volatile int16_t debug_gyro_raw_z;
volatile int16_t debug_accel_raw_x;
volatile int16_t debug_accel_raw_y;
volatile int16_t debug_accel_raw_z;
volatile uint32_t debug_raw_update_count;

void debug_timing_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT_CYCCNT_REG = 0U;
    DWT_CTRL_REG |= DWT_CTRL_CYCCNTENA;
}

uint32_t debug_timing_get_cycles(void)
{
    return DWT_CYCCNT_REG;
}

uint32_t debug_timing_elapsed_cycles(uint32_t start, uint32_t end)
{
    return end - start;
}

uint32_t debug_timing_cycles_to_us(uint32_t cycles)
{
    if (SystemCoreClock == 0U) {
        return 0U;
    }

    return (uint32_t)(((uint64_t)cycles * 1000000ULL) / SystemCoreClock);
}

void debug_timing_record_mpu_read(uint32_t cycles, uint32_t ok)
{
    debug_mpu_read_cycles = cycles;
    debug_mpu_read_us = debug_timing_cycles_to_us(cycles);
    debug_last_read_ok = ok;
}

void debug_timing_record_oled_refresh(uint32_t cycles)
{
    debug_oled_refresh_cycles = cycles;
    debug_oled_refresh_us = debug_timing_cycles_to_us(cycles);
}

void debug_timing_record_total_update(uint32_t cycles)
{
    debug_total_update_cycles = cycles;
    debug_total_update_us = debug_timing_cycles_to_us(cycles);
    debug_update_count++;
}

void debug_record_mpu_raw(const short gyro[3], const short accel[3])
{
    if ((gyro == 0) || (accel == 0)) {
        return;
    }

    debug_gyro_raw_x = gyro[0];
    debug_gyro_raw_y = gyro[1];
    debug_gyro_raw_z = gyro[2];
    debug_accel_raw_x = accel[0];
    debug_accel_raw_y = accel[1];
    debug_accel_raw_z = accel[2];
    debug_raw_update_count++;
}
