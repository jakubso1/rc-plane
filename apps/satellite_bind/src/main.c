#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

// Puts a Spektrum satellite in bind mode by pulsing its data line right after power-up.
// Satellite data wire on D0 (PA1). Unplug and replug USB to run it, a reset is not enough.

#define SAT_PIN 1 // PA1 = D0
#define BIND_PULSES 3 // 3 = DSM2, 10-bit, 22 ms (what the DX7 sends)
#define PULSE_US 120 // Length of each low and high half of a pulse
#define BIND_AT_MS 60 // Satellite listens for pulses about 20-140 ms after power-up

static const struct device *const gpioa = DEVICE_DT_GET(DT_NODELABEL(gpioa));

int main(void) {
    if (!device_is_ready(gpioa)) {
        printk("GPIOA not ready\n");
        return 0;
    }

    gpio_pin_configure(gpioa, SAT_PIN, GPIO_OUTPUT_HIGH); // Line idles high

    while (k_uptime_get_32() < BIND_AT_MS) {
        // Wait until we are inside the satellite's bind window
    }

    for (int i = 0; i < BIND_PULSES; i++) {
        gpio_pin_set(gpioa, SAT_PIN, 0);
        k_busy_wait(PULSE_US);
        gpio_pin_set(gpioa, SAT_PIN, 1);
        k_busy_wait(PULSE_US);
    }

    gpio_pin_configure(gpioa, SAT_PIN, GPIO_INPUT); // Release the line, the satellite drives it from now on

    printk("Bind pulses sent. Satellite LED should blink fast.\n");
    printk("Now turn on the DX7 while holding its bind button.\n");
    return 0;
}