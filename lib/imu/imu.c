#include <imu/imu.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#define IMU_ODR_HZ 416 // Sample rate for gyro and accel
#define RAD_TO_DEG 57.29578f
#define CAL_SAMPLES 500 // Gyro readings averaged to find the bias

static float gyro_bias[3]; // Gyro reading when still, subtracted from every sample

static const struct device *const imu = DEVICE_DT_GET_ONE(st_lsm6dsl);

int imu_init(void) {
    if (!device_is_ready(imu)) {
        return -1;
    }

    // Gyro and accel are off until a sample rate is set
    struct sensor_value odr = { .val1 = IMU_ODR_HZ, .val2 = 0 };
    if (sensor_attr_set(imu, SENSOR_CHAN_GYRO_XYZ, SENSOR_ATTR_SAMPLING_FREQUENCY, &odr) ||
        sensor_attr_set(imu, SENSOR_CHAN_ACCEL_XYZ, SENSOR_ATTR_SAMPLING_FREQUENCY, &odr)) {
        return -2;
        }
    return 0;
}

int imu_read(struct imu_sample *out) {
    struct sensor_value g[3], a[3];

    if (sensor_sample_fetch(imu)) { // Read a new sample from the chip
        return -1;
    }
    sensor_channel_get(imu, SENSOR_CHAN_GYRO_XYZ, g);   // rad/s
    sensor_channel_get(imu, SENSOR_CHAN_ACCEL_XYZ, a);  // m/s^2

    for (int i = 0; i < 3; i++) {
        out->gyro_dps[i] = sensor_value_to_float(&g[i]) * RAD_TO_DEG - gyro_bias[i];
        out->accel_ms2[i] = sensor_value_to_float(&a[i]);
    }
    return 0;
}

int imu_calibrate(void) {
    float sum[3] = { 0 };
    struct sensor_value g[3];

    for (int n = 0; n < CAL_SAMPLES; n++) {
        if (sensor_sample_fetch(imu)) {
            return -1;
        }
        sensor_channel_get(imu, SENSOR_CHAN_GYRO_XYZ, g);
        for (int i = 0; i < 3; i++) {
            sum[i] += sensor_value_to_float(&g[i]) * RAD_TO_DEG;
        }
        k_msleep(3); // A bit slower than the 416 Hz sample rate, so each reading is new
    }

    for (int i = 0; i < 3; i++) {
        gyro_bias[i] = sum[i] / CAL_SAMPLES;
    }
    return 0;
}