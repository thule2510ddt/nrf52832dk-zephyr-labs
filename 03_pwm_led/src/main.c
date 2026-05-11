/*
 * 03_pwm_led - Điều khiển LED bằng PWM (breathing effect)
 *
 * Học được:
 *   - PWM API trong Zephyr
 *   - DeviceTree PWM configuration
 *   - Tạo hiệu ứng LED "thở" (fade in/out)
 *
 * nRF52832 có 3 PWM instances (PWM0, PWM1, PWM2)
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(pwm_led, LOG_LEVEL_INF);

/* Lấy PWM LED từ DeviceTree */
static const struct pwm_dt_spec pwm_led0 = PWM_DT_SPEC_GET(DT_ALIAS(pwm_led0));

#define PWM_PERIOD_US  20000U  /* 20ms = 50Hz */
#define STEP_US        200U    /* Bước tăng/giảm duty cycle */
#define SLEEP_MS       10U     /* Delay giữa mỗi bước */

int main(void)
{
	uint32_t pulse_width = 0U;
	int direction = 1;  /* 1 = tăng, -1 = giảm */
	int ret;

	LOG_INF("PWM LED breathing demo on %s", CONFIG_BOARD_TARGET);

	if (!pwm_is_ready_dt(&pwm_led0)) {
		LOG_ERR("PWM device not ready");
		return -1;
	}

	LOG_INF("PWM period: %u us, step: %u us", PWM_PERIOD_US, STEP_US);

	while (1) {
		ret = pwm_set_dt(&pwm_led0, PWM_USEC(PWM_PERIOD_US),
				 PWM_USEC(pulse_width));
		if (ret < 0) {
			LOG_ERR("PWM set failed: %d", ret);
			return ret;
		}

		/* Cập nhật pulse width cho hiệu ứng breathing */
		pulse_width += direction * STEP_US;

		if (pulse_width >= PWM_PERIOD_US) {
			pulse_width = PWM_PERIOD_US;
			direction = -1;
			LOG_INF("Peak brightness, fading out");
		} else if (pulse_width == 0U || pulse_width > PWM_PERIOD_US) {
			pulse_width = 0U;
			direction = 1;
			LOG_INF("Min brightness, fading in");
		}

		k_msleep(SLEEP_MS);
	}

	return 0;
}
