/*
 * 01_blinky - Blink LED cơ bản trên nRF52832-DK
 *
 * Học được:
 *   - Cấu trúc project Zephyr
 *   - DeviceTree aliases
 *   - GPIO API
 *   - k_msleep()
 *
 * LEDs trên nRF52832-DK:
 *   LED1 = P0.17, LED2 = P0.18, LED3 = P0.19, LED4 = P0.20
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(blinky, LOG_LEVEL_INF);

/* Lấy LED0 từ DeviceTree alias (led0 = LED1 trên board) */
#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/* Lấy thêm LED1 (led1 = LED2 trên board) */
#define LED1_NODE DT_ALIAS(led1)
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);

#define BLINK_INTERVAL_MS 500

int main(void)
{
	int ret;
	bool led_state = true;

	LOG_INF("Blinky starting on %s", CONFIG_BOARD_TARGET);

	/* Kiểm tra device ready */
	if (!gpio_is_ready_dt(&led0)) {
		LOG_ERR("LED0 device not ready");
		return -1;
	}
	if (!gpio_is_ready_dt(&led1)) {
		LOG_ERR("LED1 device not ready");
		return -1;
	}

	/* Cấu hình GPIO output */
	ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure LED0: %d", ret);
		return ret;
	}

	ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure LED1: %d", ret);
		return ret;
	}

	LOG_INF("LEDs configured, starting blink loop...");

	/* Main loop - blink 2 LEDs xen kẽ */
	while (1) {
		gpio_pin_set_dt(&led0, led_state);
		gpio_pin_set_dt(&led1, !led_state);

		LOG_INF("LED0=%s, LED1=%s",
			led_state ? "ON" : "OFF",
			!led_state ? "ON" : "OFF");

		led_state = !led_state;
		k_msleep(BLINK_INTERVAL_MS);
	}

	return 0;
}
