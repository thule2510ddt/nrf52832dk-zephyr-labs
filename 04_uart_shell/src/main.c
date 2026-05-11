/*
 * 04_uart_shell - UART + Zephyr Shell trên nRF52832-DK
 *
 * Học được:
 *   - Zephyr Shell subsystem
 *   - Tạo custom shell commands
 *   - UART console
 *   - Uptime, device info qua shell
 *
 * Kết nối UART qua J-Link USB, mở terminal 115200 baud
 * Gõ "help" để xem danh sách commands
 */

#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/shell/shell_string_conv.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(uart_shell, LOG_LEVEL_INF);

/* LEDs */
#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)
#define LED3_NODE DT_ALIAS(led3)

static const struct gpio_dt_spec leds[] = {
	GPIO_DT_SPEC_GET(LED0_NODE, gpios),
	GPIO_DT_SPEC_GET(LED1_NODE, gpios),
	GPIO_DT_SPEC_GET(LED2_NODE, gpios),
	GPIO_DT_SPEC_GET(LED3_NODE, gpios),
};

#define NUM_LEDS ARRAY_SIZE(leds)

/* ============================================================
 * Custom Shell Commands
 * ============================================================ */

static int parse_led_num(const struct shell *sh, const char *arg, size_t *led_num)
{
	int err;
	long value = shell_strtol(arg, 10, &err);

	if (err != 0 || value < 0 || value >= (long)NUM_LEDS) {
		shell_error(sh, "Invalid LED number (0-%zu)", NUM_LEDS - 1U);
		return -EINVAL;
	}

	*led_num = (size_t)value;
	return 0;
}

/* Command: led on <n> */
static int cmd_led_on(const struct shell *sh, size_t argc, char **argv)
{
	int ret;
	size_t led_num;

	ARG_UNUSED(argc);

	ret = parse_led_num(sh, argv[1], &led_num);
	if (ret < 0) {
		return ret;
	}

	ret = gpio_pin_set_dt(&leds[led_num], 1);
	if (ret < 0) {
		shell_error(sh, "Failed to set LED%zu: %d", led_num, ret);
		return ret;
	}

	shell_print(sh, "LED%zu ON", led_num);
	return 0;
}

/* Command: led off <n> */
static int cmd_led_off(const struct shell *sh, size_t argc, char **argv)
{
	int ret;
	size_t led_num;

	ARG_UNUSED(argc);

	ret = parse_led_num(sh, argv[1], &led_num);
	if (ret < 0) {
		return ret;
	}

	ret = gpio_pin_set_dt(&leds[led_num], 0);
	if (ret < 0) {
		shell_error(sh, "Failed to set LED%zu: %d", led_num, ret);
		return ret;
	}

	shell_print(sh, "LED%zu OFF", led_num);
	return 0;
}

/* Command: led toggle <n> */
static int cmd_led_toggle(const struct shell *sh, size_t argc, char **argv)
{
	int ret;
	size_t led_num;

	ARG_UNUSED(argc);

	ret = parse_led_num(sh, argv[1], &led_num);
	if (ret < 0) {
		return ret;
	}

	ret = gpio_pin_toggle_dt(&leds[led_num]);
	if (ret < 0) {
		shell_error(sh, "Failed to toggle LED%zu: %d", led_num, ret);
		return ret;
	}

	shell_print(sh, "LED%zu toggled", led_num);
	return 0;
}

/* Command: status */
static int cmd_status(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "nRF52832-DK Status");
	shell_print(sh, "Board:   %s", CONFIG_BOARD_TARGET);
	shell_print(sh, "Uptime:  %lld ms", k_uptime_get());
	shell_print(sh, "Threads: (use 'kernel threads')");
	return 0;
}

/* Đăng ký subcommands cho "led" */
SHELL_STATIC_SUBCMD_SET_CREATE(sub_led,
	SHELL_CMD_ARG(on, NULL, "Turn LED on: led on <0-3>", cmd_led_on, 2, 0),
	SHELL_CMD_ARG(off, NULL, "Turn LED off: led off <0-3>", cmd_led_off, 2, 0),
	SHELL_CMD_ARG(toggle, NULL, "Toggle LED: led toggle <0-3>", cmd_led_toggle, 2, 0),
	SHELL_SUBCMD_SET_END
);

/* Đăng ký root commands */
SHELL_CMD_REGISTER(led, &sub_led, "LED control commands", NULL);
SHELL_CMD_REGISTER(status, NULL, "Show board status", cmd_status);

int main(void)
{
	int ret;

	LOG_INF("UART Shell demo on %s", CONFIG_BOARD_TARGET);

	/* Cấu hình tất cả LEDs */
	for (size_t i = 0; i < NUM_LEDS; i++) {
		if (!gpio_is_ready_dt(&leds[i])) {
			LOG_ERR("LED%zu not ready", i);
			return -ENODEV;
		}

		ret = gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_INACTIVE);
		if (ret < 0) {
			LOG_ERR("Failed to configure LED%zu: %d", i, ret);
			return ret;
		}
	}

	LOG_INF("Shell ready! Type 'help' for commands.");
	LOG_INF("Try: 'led on 0', 'led toggle 2', 'status'");

	/* Shell chạy tự động, main không cần loop */
	return 0;
}
