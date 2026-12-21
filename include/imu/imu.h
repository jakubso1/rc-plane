#ifndef IMU_H
#define IMU_H

// One reading from the IMU
struct imu_sample {
    float gyro_dps[3];  // Rotation rate in degrees per second (x, y, z)
    float accel_ms2[3]; // Acceleration in m/s^2 (x, y, z), gravity included
};

// Find the IMU and set its sample rate. Returns 0 if OK.
int imu_init(void);

// Read a new sample into *out. Returns 0 if OK.
int imu_read(struct imu_sample *out);

// Measure gyro bias while the board is still. Takes about 1.5 s. Returns 0 if OK.
int imu_calibrate(void);

#endif // IMU_H