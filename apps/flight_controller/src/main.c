#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>

#include <spektrum/spektrum.h>
#include <imu/imu.h>

#define LOOP_PERIOD_MS 10
#define PRINT_EVERY 10
#define FAILSAFE_MS 200
#define SERVO_MIN_US 1000
#define SERVO_MAX_US 2000
#define SERVO_MID_US 1500

static const struct device *const rc_uart = DEVICE_DT_GET(DT_ALIAS(rc_uart));
static const struct pwm_dt_spec servo = PWM_DT_SPEC_GET(DT_PATH(zephyr_user));

// UART interrupt, pass every received byte to the Spektrum parser
static void rc_uart_isr(const struct device *dev, void *user_data) {
    uint8_t buf[16];
    ARG_UNUSED(user_data);
    uart_irq_update(dev);

    while (uart_irq_rx_ready(dev)) {
        int n = uart_fifo_read(dev, buf, sizeof(buf));
        uint32_t now = k_uptime_get_32();

        for (int i = 0; i < n; i++) {
            spektrum_feed(buf[i], now);
        }
    }
}

static void servo_set_us(uint32_t us) {
    if (us < SERVO_MIN_US) {
        us = SERVO_MIN_US;
    } else if (us > SERVO_MAX_US) {
        us = SERVO_MAX_US;
    }
    pwm_set_pulse_dt(&servo, PWM_USEC(us));
}

int main(void)
{
    if (!device_is_ready(rc_uart) || !pwm_is_ready_dt(&servo)) {
        printk("UART or PWM not ready\n");
        return 0;
    }

    if (imu_init() != 0) {
        printk("IMU not ready\n");
        return 0;
    }

    printk("Calibrating gyro, keep the board still...\n");
    if (imu_calibrate() != 0) {
        printk("Gyro calibration failed\n");
        return 0;
    }

    servo_set_us(SERVO_MID_US);

    uart_irq_callback_user_data_set(rc_uart, rc_uart_isr, NULL);
    uart_irq_rx_enable(rc_uart);

    printk("Waiting for Spektrum satellite...\n");

    uint32_t count = 0;

    while (1) {
        struct imu_sample s;
        imu_read(&s);

        if (++count % PRINT_EVERY == 0) {
            printk("gyro deg/s  x=%5d  y=%5d  z=%5d\n",
                   (int)s.gyro_dps[0], (int)s.gyro_dps[1], (int)s.gyro_dps[2]);
        }
    }
    return 0;
}