/*
 * 02_button - Đọc button với GPIO interrupt trên nRF52832-DK
 *
 * Học được:
 *   - GPIO input configuration
 *   - GPIO interrupt callback
 *   - Debounce bằng k_msleep
 *   - Kết hợp button + LED
 *
 * Buttons trên nRF52832-DK:
 *   Button1 = P0.13, Button2 = P0.14, Button3 = P0.15, Button4 = P0.16
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(button, LOG_LEVEL_INF);

/* Button từ DeviceTree */
#define BUTTON0_NODE DT_ALIAS(sw0)
static const struct gpio_dt_spec button0 = GPIO_DT_SPEC_GET(BUTTON0_NODE, gpios);

/* LED để toggle khi nhấn button */
#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

#define LED1_NODE DT_ALIAS(led1)
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);

/* Callback data */
static struct gpio_callback button_cb_data;
static atomic_t press_count;

#define DEBOUNCE_DELAY_MS 30

static void button_debounce_work_handler(struct k_work *work)
{
	int ret;

	ARG_UNUSED(work);

	ret = gpio_pin_get_dt(&button0);
	if (ret < 0) {
		LOG_ERR("Failed to read button: %d", ret);
		return;
	}

	if (ret == 0) {
		return;
	}

	atomic_inc(&press_count);

	ret = gpio_pin_toggle_dt(&led1);
	if (ret < 0) {
		LOG_ERR("Failed to toggle LED1: %d", ret);
	}
}

K_WORK_DELAYABLE_DEFINE(button_work, button_debounce_work_handler);

/* ISR - Button interrupt handler */
static void button_pressed_cb(const struct device *dev, struct gpio_callback *cb,
			      uint32_t pins)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(cb);
	ARG_UNUSED(pins);

	k_work_reschedule(&button_work, K_MSEC(DEBOUNCE_DELAY_MS));
}

int main(void)
{
	int ret;

	LOG_INF("Button demo starting on %s", CONFIG_BOARD_TARGET);

	/* Kiểm tra devices ready */
	if (!gpio_is_ready_dt(&button0) || !gpio_is_ready_dt(&led0) ||
	    !gpio_is_ready_dt(&led1)) {
		LOG_ERR("Device not ready");
		return -1;
	}

	/* Cấu hình LED output */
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

	/* Cấu hình Button input với pull-up (active low trên nRF52832-DK) */
	ret = gpio_pin_configure_dt(&button0, GPIO_INPUT);
	if (ret < 0) {
		LOG_ERR("Failed to configure button: %d", ret);
		return ret;
	}

	/* Cấu hình interrupt cho button - trigger on falling edge (nhấn xuống) */
	ret = gpio_pin_interrupt_configure_dt(&button0, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure interrupt: %d", ret);
		return ret;
	}

	/* Đăng ký callback */
	gpio_init_callback(&button_cb_data, button_pressed_cb, BIT(button0.pin));
	ret = gpio_add_callback(button0.port, &button_cb_data);
	if (ret < 0) {
		LOG_ERR("Failed to add button callback: %d", ret);
		return ret;
	}

	LOG_INF("Button configured with interrupt. Press Button1!");

	/* Main loop - hiển thị trạng thái */
	atomic_val_t last_count = 0;

	while (1) {
		atomic_val_t count = atomic_get(&press_count);

		if (count != last_count) {
			last_count = count;
			LOG_INF("Button pressed %ld times", count);
		}

		/* LED0 blink để biết chương trình đang chạy */
		ret = gpio_pin_toggle_dt(&led0);
		if (ret < 0) {
			LOG_ERR("Failed to toggle LED0: %d", ret);
			return ret;
		}
		k_msleep(250);
	}

	return 0;
}
