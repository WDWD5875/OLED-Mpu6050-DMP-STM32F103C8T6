#ifndef MPU6050_DMP_H
#define MPU6050_DMP_H

#include <stdint.h>

typedef struct {
    float pitch;
    float roll;
    float yaw;
} mpu6050_angles_t;

void mpu6050_dmp_i2c_init(void);
uint8_t mpu6050_dmp_probe(void);
uint8_t mpu6050_dmp_init(void);
uint8_t mpu6050_dmp_read(mpu6050_angles_t *angles);

#endif
