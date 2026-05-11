/*
 * 11_threads_sync - Multi-threading & Synchronization
 *
 * Học được:
 *   - K_THREAD_DEFINE (static threads)
 *   - k_sem (semaphore)
 *   - k_mutex
 *   - k_msgq (message queue)
 *   - Thread priority & preemption
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(threads, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);
static const struct gpio_dt_spec led2 = GPIO_DT_SPEC_GET(LED2_NODE, gpios);

/* Semaphore - producer/consumer */
K_SEM_DEFINE(data_ready_sem, 0, 10);
K_SEM_DEFINE(start_sem, 0, 3);

/* Mutex - protect shared resource */
K_MUTEX_DEFINE(resource_mutex);

/* Message Queue */
struct sensor_msg {
	uint32_t timestamp;
	int32_t value;
};
K_MSGQ_DEFINE(sensor_msgq, sizeof(struct sensor_msg), 10, 4);

static int32_t shared_counter;

static int configure_led(const struct gpio_dt_spec *led, const char *name)
{
	int ret;

	if (!gpio_is_ready_dt(led)) {
		LOG_ERR("%s device not ready", name);
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(led, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		LOG_ERR("Failed to configure %s: %d", name, ret);
		return ret;
	}

	return 0;
}

/* Thread 1: Producer - simulates sensor reading */
static void producer_thread(void *p1, void *p2, void *p3)
{
	int32_t fake_value = 0;

	k_sem_take(&start_sem, K_FOREVER);

	while (1) {
		struct sensor_msg msg = {
			.timestamp = k_uptime_get_32(),
			.value = fake_value++,
		};

		k_msgq_put(&sensor_msgq, &msg, K_FOREVER);
		k_sem_give(&data_ready_sem);
		LOG_INF("[Producer] Sent value=%d", msg.value);

		if (gpio_pin_toggle_dt(&led0) < 0) {
			LOG_ERR("[Producer] Failed to toggle LED0");
		}
		k_msleep(1000);
	}
}

/* Thread 2: Consumer - processes sensor data */
static void consumer_thread(void *p1, void *p2, void *p3)
{
	struct sensor_msg msg;

	k_sem_take(&start_sem, K_FOREVER);

	while (1) {
		k_sem_take(&data_ready_sem, K_FOREVER);
		k_msgq_get(&sensor_msgq, &msg, K_FOREVER);

		k_mutex_lock(&resource_mutex, K_FOREVER);
		shared_counter += msg.value;
		k_mutex_unlock(&resource_mutex);

		LOG_INF("[Consumer] Got value=%d, total=%d",
			msg.value, shared_counter);

		if (gpio_pin_toggle_dt(&led1) < 0) {
			LOG_ERR("[Consumer] Failed to toggle LED1");
		}
	}
}

/* Thread 3: Monitor */
static void monitor_thread(void *p1, void *p2, void *p3)
{
	k_sem_take(&start_sem, K_FOREVER);

	while (1) {
		k_mutex_lock(&resource_mutex, K_FOREVER);
		LOG_INF("[Monitor] Counter=%d, MsgQ used=%u/10",
			shared_counter, k_msgq_num_used_get(&sensor_msgq));
		k_mutex_unlock(&resource_mutex);

		if (gpio_pin_toggle_dt(&led2) < 0) {
			LOG_ERR("[Monitor] Failed to toggle LED2");
		}
		k_msleep(3000);
	}
}

/* Static thread definitions */
#define STACK_SIZE 1024
#define PRODUCER_PRIORITY 5
#define CONSUMER_PRIORITY 4
#define MONITOR_PRIORITY  6

K_THREAD_DEFINE(producer_tid, STACK_SIZE, producer_thread,
		NULL, NULL, NULL, PRODUCER_PRIORITY, 0, 0);
K_THREAD_DEFINE(consumer_tid, STACK_SIZE, consumer_thread,
		NULL, NULL, NULL, CONSUMER_PRIORITY, 0, 0);
K_THREAD_DEFINE(monitor_tid, STACK_SIZE, monitor_thread,
		NULL, NULL, NULL, MONITOR_PRIORITY, 0, 0);

int main(void)
{
	int ret;

	LOG_INF("Threads & Sync demo on %s", CONFIG_BOARD_TARGET);

	ret = configure_led(&led0, "LED0");
	if (ret < 0) {
		return ret;
	}

	ret = configure_led(&led1, "LED1");
	if (ret < 0) {
		return ret;
	}

	ret = configure_led(&led2, "LED2");
	if (ret < 0) {
		return ret;
	}

	k_sem_give(&start_sem);
	k_sem_give(&start_sem);
	k_sem_give(&start_sem);

	LOG_INF("3 threads running: Producer, Consumer, Monitor");
	return 0;
}
