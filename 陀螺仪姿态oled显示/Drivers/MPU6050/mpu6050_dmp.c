#include "mpu6050_dmp.h"

#include "mpu_port_i2c.h"
#include "debug_timing.h"
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"
#include <math.h>

#define MPU6050_DMP_HZ          100U
#define MPU6050_Q30             1073741824.0f
#define RAD_TO_DEG              57.2957795f

static short gyro[3];
static short accel[3];
static short sensors;

static signed char gyro_orientation[9] = {
    -1, 0, 0,
     0,-1, 0,
     0, 0, 1
};

static unsigned short inv_row_2_scale(const signed char *row)
{
    unsigned short b;

    if (row[0] > 0) {
        b = 0;
    } else if (row[0] < 0) {
        b = 4;
    } else if (row[1] > 0) {
        b = 1;
    } else if (row[1] < 0) {
        b = 5;
    } else if (row[2] > 0) {
        b = 2;
    } else if (row[2] < 0) {
        b = 6;
    } else {
        b = 7;
    }

    return b;
}

static unsigned short inv_orientation_matrix_to_scalar(const signed char *mtx)
{
    unsigned short scalar;

    scalar = inv_row_2_scale(mtx);
    scalar |= (unsigned short)(inv_row_2_scale(mtx + 3) << 3);
    scalar |= (unsigned short)(inv_row_2_scale(mtx + 6) << 6);

    return scalar;
}

void mpu6050_dmp_i2c_init(void)
{
    mpu_port_i2c_init();
}

uint8_t mpu6050_dmp_probe(void)
{
    uint8_t id = 0U;

    if (i2cRead(MPU6050_ADDR_7BIT, 0x75U, 1U, &id) != 0) {
        return 0U;
    }

    return (id == 0x68U) ? 1U : 0U;
}

uint8_t mpu6050_dmp_init(void)
{
    if (mpu6050_dmp_probe() == 0U) {
        return 0U;
    }

    if (mpu_init() != 0) {
        return 0U;
    }
    if (mpu_set_sensors(INV_XYZ_GYRO | INV_XYZ_ACCEL) != 0) {
        return 0U;
    }
    if (mpu_configure_fifo(INV_XYZ_GYRO | INV_XYZ_ACCEL) != 0) {
        return 0U;
    }
    if (mpu_set_sample_rate(MPU6050_DMP_HZ) != 0) {
        return 0U;
    }
    if (dmp_load_motion_driver_firmware() != 0) {
        return 0U;
    }
    if (dmp_set_orientation(inv_orientation_matrix_to_scalar(gyro_orientation)) != 0) {
        return 0U;
    }
    if (dmp_enable_feature(DMP_FEATURE_6X_LP_QUAT |
                           DMP_FEATURE_SEND_RAW_ACCEL |
                           DMP_FEATURE_SEND_CAL_GYRO |
                           DMP_FEATURE_GYRO_CAL) != 0) {
        return 0U;
    }
    if (dmp_set_fifo_rate(MPU6050_DMP_HZ) != 0) {
        return 0U;
    }
    if (mpu_set_dmp_state(1) != 0) {
        return 0U;
    }

    return 1U;
}

uint8_t mpu6050_dmp_read(mpu6050_angles_t *angles)
{
    unsigned long sensor_timestamp;
    unsigned char more;
    long quat[4];
    float q0;
    float q1;
    float q2;
    float q3;

    if (angles == 0) {
        return 0U;
    }

    if (dmp_read_fifo(gyro, accel, quat, &sensor_timestamp, &sensors, &more) != 0) {
        return 0U;
    }
    debug_record_mpu_raw(gyro, accel);

    if ((sensors & INV_WXYZ_QUAT) == 0) {
        return 0U;
    }

    q0 = quat[0] / MPU6050_Q30;
    q1 = quat[1] / MPU6050_Q30;
    q2 = quat[2] / MPU6050_Q30;
    q3 = quat[3] / MPU6050_Q30;

    angles->pitch = (float)(asin(-2.0f * q1 * q3 + 2.0f * q0 * q2) * RAD_TO_DEG);
    angles->roll = (float)(atan2(2.0f * q2 * q3 + 2.0f * q0 * q1,
                                 -2.0f * q1 * q1 - 2.0f * q2 * q2 + 1.0f) * RAD_TO_DEG);
    angles->yaw = (float)(atan2(2.0f * (q1 * q2 + q0 * q3),
                                q0 * q0 + q1 * q1 - q2 * q2 - q3 * q3) * RAD_TO_DEG);

    return 1U;
}
