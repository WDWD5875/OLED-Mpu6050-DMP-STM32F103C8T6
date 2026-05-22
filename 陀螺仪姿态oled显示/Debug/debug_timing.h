#ifndef DEBUG_TIMING_H
#define DEBUG_TIMING_H

#include <stdint.h>

extern volatile uint32_t debug_mpu_read_cycles;
extern volatile uint32_t debug_mpu_read_us;
extern volatile uint32_t debug_oled_refresh_cycles;
extern volatile uint32_t debug_oled_refresh_us;
extern volatile uint32_t debug_total_update_cycles;
extern volatile uint32_t debug_total_update_us;
extern volatile uint32_t debug_update_count;
extern volatile uint32_t debug_last_read_ok;
extern volatile int16_t debug_gyro_raw_x;
extern volatile int16_t debug_gyro_raw_y;
extern volatile int16_t debug_gyro_raw_z;
extern volatile int16_t debug_accel_raw_x;
extern volatile int16_t debug_accel_raw_y;
extern volatile int16_t debug_accel_raw_z;
extern volatile uint32_t debug_raw_update_count;

void debug_timing_init(void);
uint32_t debug_timing_get_cycles(void);
uint32_t debug_timing_elapsed_cycles(uint32_t start, uint32_t end);
uint32_t debug_timing_cycles_to_us(uint32_t cycles);
void debug_timing_record_mpu_read(uint32_t cycles, uint32_t ok);
void debug_timing_record_oled_refresh(uint32_t cycles);
void debug_timing_record_total_update(uint32_t cycles);
void debug_record_mpu_raw(const short gyro[3], const short accel[3]);

#endif
