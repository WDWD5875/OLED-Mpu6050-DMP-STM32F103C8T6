#include "stm32f10x.h"
#include "oled_ssd1306.h"
#include "mpu6050_dmp.h"
#include "mpu_port_i2c.h"
#include "debug_timing.h"

static void format_angle(char *buf, char name, float angle)
{
    long scaled;
    long whole;
    long frac;
    uint8_t i;

    for (i = 0U; i < 16U; i++) {
        buf[i] = ' ';
    }
    buf[16] = '\0';

    scaled = (long)((angle >= 0.0f) ? (angle * 100.0f + 0.5f) : (angle * 100.0f - 0.5f));

    buf[0] = name;
    buf[1] = ':';
    if (scaled < 0) {
        buf[2] = '-';
        scaled = -scaled;
    } else {
        buf[2] = '+';
    }

    whole = scaled / 100L;
    frac = scaled % 100L;
    if (whole > 999L) {
        whole = 999L;
        frac = 99L;
    }

    buf[3] = (char)('0' + (whole / 100L) % 10L);
    buf[4] = (char)('0' + (whole / 10L) % 10L);
    buf[5] = (char)('0' + whole % 10L);
    buf[6] = '.';
    buf[7] = (char)('0' + (frac / 10L) % 10L);
    buf[8] = (char)('0' + frac % 10L);
}

int main(void)
{
    mpu6050_angles_t angles;
    char line[17];
    uint32_t raw_start_count;
    uint32_t warmup_count = 0U;
    float pitch_zero_offset = 0.0f;
    float roll_zero_offset = 0.0f;
    float yaw_zero_offset = 0.0f;
    uint32_t total_start;
    uint32_t read_start;
    uint32_t read_end;
    uint32_t oled_start;
    uint32_t oled_end;

    SystemInit();
    debug_timing_init();
    oled_init();
    mpu6050_dmp_i2c_init();

    oled_show_string(1, 1, "MPU6050 DMP");
    oled_show_string(2, 1, "OLED:I2C1");
    oled_show_string(3, 1, "MPU :I2C2");
    oled_show_string(4, 1, "Init...");

    if (mpu6050_dmp_probe() == 0U) {
        oled_clear();
        oled_show_string(1, 1, "MPU6050 ERROR");
        oled_show_string(2, 1, "Check I2C2");
        oled_show_string(3, 1, "PB10/PB11");
        while (1) {
            mpu_delay_ms(200UL);
        }
    }

    if (mpu6050_dmp_init() == 0U) {
        oled_clear();
        oled_show_string(1, 1, "DMP INIT FAIL");
        oled_show_string(2, 1, "Keep MPU still");
        while (1) {
            mpu_delay_ms(200UL);
        }
    }

    oled_clear();
    oled_show_string(1, 1, "DMP WARMING");
    oled_show_string(2, 1, "Discard FIFO");
    oled_show_string(3, 1, "Wait GXYZ=0");
    oled_show_string(4, 1, "CNT:");

    raw_start_count = debug_raw_update_count;
    while (1) {
        warmup_count++;
        (void)mpu6050_dmp_read(&angles);
        oled_show_num(4, 5, warmup_count, 8U);

        if ((debug_raw_update_count != raw_start_count) &&
            (debug_gyro_raw_x == 0) &&
            (debug_gyro_raw_y == 0) &&
            (debug_gyro_raw_z == 0)) {
            break;
        }

        mpu_delay_ms(10UL);
    }

    while (mpu6050_dmp_read(&angles) == 0U) {
        mpu_delay_ms(10UL);
    }
    pitch_zero_offset = angles.pitch;
    roll_zero_offset = angles.roll;
    yaw_zero_offset = angles.yaw;

    oled_clear();
    oled_show_string(1, 1, "MPU6050 READY");
    oled_show_string(2, 1, "P:+000.00");
    oled_show_string(3, 1, "R:+000.00");
    oled_show_string(4, 1, "Y:+000.00");

    while (1) {
        total_start = debug_timing_get_cycles();
        read_start = total_start;

        if (mpu6050_dmp_read(&angles) != 0U) {
            read_end = debug_timing_get_cycles();
            debug_timing_record_mpu_read(debug_timing_elapsed_cycles(read_start, read_end), 1U);
            angles.pitch -= pitch_zero_offset;
            angles.roll -= roll_zero_offset;
            angles.yaw -= yaw_zero_offset;

            oled_start = read_end;
            format_angle(line, 'P', angles.pitch);
            oled_show_string(2, 1, line);
            format_angle(line, 'R', angles.roll);
            oled_show_string(3, 1, line);
            format_angle(line, 'Y', angles.yaw);
            oled_show_string(4, 1, line);
            oled_end = debug_timing_get_cycles();

            debug_timing_record_oled_refresh(debug_timing_elapsed_cycles(oled_start, oled_end));
            debug_timing_record_total_update(debug_timing_elapsed_cycles(total_start, oled_end));
        } else {
            read_end = debug_timing_get_cycles();
            debug_timing_record_mpu_read(debug_timing_elapsed_cycles(read_start, read_end), 0U);
        }

        mpu_delay_ms(10UL);
    }
}
