/*
 * 05_timer_counter - Kernel Timer + Work Queue
 *
 * Học được:
 *   - k_timer API (software timer)
 *   - Work queue scheduling
 *   - Periodic và one-shot timers
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(timer_counter, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static void timer_led_work_handler(struct k_work *work)
{
	int ret;

	ARG_UNUSED(work);

	ret = gpio_pin_toggle_dt(&led0);
	if (ret < 0) {
		LOG_ERR("Failed to toggle LED0: %d", ret);
	}
}

K_WORK_DEFINE(timer_led_work, timer_led_work_handler);

static void timer_expiry_fn(struct k_timer *timer)
{
	ARG_UNUSED(timer);

	k_work_submit(&timer_led_work);
}

K_TIMER_DEFINE(my_timer, timer_expiry_fn, NULL);

static void work_handler(struct k_work *work)
{
	int ret;
	static uint32_t count;

	LOG_INF("Work #%u at %lld ms", ++count, k_uptime_get());

	ret = gpio_pin_toggle_dt(&led1);
	if (ret < 0) {
		LOG_ERR("Failed to toggle LED1: %d", ret);
	}

	k_work_schedule(k_work_delayable_from_work(work), K_SECONDS(2));
}

K_WORK_DELAYABLE_DEFINE(my_work, work_handler);

int main(void)
{
	int ret;

	LOG_INF("Timer demo on %s", CONFIG_BOARD_TARGET);

	if (!gpio_is_ready_dt(&led0)) {
		LOG_ERR("LED0 device not ready");
		return -ENODEV;
	}
	if (!gpio_is_ready_dt(&led1)) {
		LOG_ERR("LED1 device not ready");
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure LED0: %d", ret);
		return ret;
	}

	ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure LED1: %d", ret);
		return ret;
	}

	k_timer_start(&my_timer, K_MSEC(500), K_MSEC(500));
	k_work_schedule(&my_work, K_SECONDS(3));

	while (1) {
		k_msleep(10000);
		LOG_INF("Uptime: %lld ms", k_uptime_get());
	}
	return 0;
}
