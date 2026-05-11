/*
 * 10_ble_peripheral - BLE GATT Server trên nRF52832-DK
 *
 * Học được:
 *   - BLE Peripheral role (connectable)
 *   - GATT service/characteristic
 *   - Connection callbacks
 *   - Read/Write characteristic từ phone
 *
 * Dùng app nRF Connect trên phone để test
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(ble_periph, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);

/* Custom Service UUID */
#define BT_UUID_CUSTOM_SVC_VAL \
	BT_UUID_128_ENCODE(0x12345678, 0x1234, 0x5678, 0x1234, 0x56789abcdef0)
#define BT_UUID_CUSTOM_SVC BT_UUID_DECLARE_128(BT_UUID_CUSTOM_SVC_VAL)

/* LED Characteristic UUID */
#define BT_UUID_LED_CHAR_VAL \
	BT_UUID_128_ENCODE(0x12345678, 0x1234, 0x5678, 0x1234, 0x56789abcdef1)
#define BT_UUID_LED_CHAR BT_UUID_DECLARE_128(BT_UUID_LED_CHAR_VAL)

static uint8_t led_value;

/* Write callback - phone gửi data để điều khiển LED */
static ssize_t write_led(struct bt_conn *conn,
			 const struct bt_gatt_attr *attr,
			 const void *buf, uint16_t len,
			 uint16_t offset, uint8_t flags)
{
	int ret;
	uint8_t value;

	ARG_UNUSED(conn);
	ARG_UNUSED(attr);
	ARG_UNUSED(flags);

	if (offset != 0) {
		return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
	}

	if (len != 1) {
		return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
	}

	value = *((const uint8_t *)buf);

	if (value > 1) {
		return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
	}

	ret = gpio_pin_set_dt(&led1, value);
	if (ret < 0) {
		LOG_ERR("Failed to set LED1: %d", ret);
		return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
	}

	led_value = value;
	LOG_INF("LED set to: %s", led_value ? "ON" : "OFF");

	return len;
}

/* Read callback */
static ssize_t read_led(struct bt_conn *conn,
			const struct bt_gatt_attr *attr,
			void *buf, uint16_t len, uint16_t offset)
{
	return bt_gatt_attr_read(conn, attr, buf, len, offset,
				 &led_value, sizeof(led_value));
}

/* Đăng ký GATT Service */
BT_GATT_SERVICE_DEFINE(custom_svc,
	BT_GATT_PRIMARY_SERVICE(BT_UUID_CUSTOM_SVC),
	BT_GATT_CHARACTERISTIC(BT_UUID_LED_CHAR,
			       BT_GATT_CHRC_READ | BT_GATT_CHRC_WRITE,
			       BT_GATT_PERM_READ | BT_GATT_PERM_WRITE,
			       read_led, write_led, &led_value),
);

/* Advertising data */
static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_CUSTOM_SVC_VAL),
};

static const struct bt_data sd[] = {
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
		sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

/* Connection callbacks */
static void connected(struct bt_conn *conn, uint8_t err)
{
	int ret;

	ARG_UNUSED(conn);

	if (err) {
		LOG_ERR("Connection failed: %d", err);
		return;
	}
	LOG_INF("Connected!");
	ret = gpio_pin_set_dt(&led0, 1);
	if (ret < 0) {
		LOG_ERR("Failed to set LED0: %d", ret);
	}
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	int err;

	ARG_UNUSED(conn);

	LOG_INF("Disconnected (reason %u)", reason);
	err = gpio_pin_set_dt(&led0, 0);
	if (err < 0) {
		LOG_ERR("Failed to clear LED0: %d", err);
	}
}

BT_CONN_CB_DEFINE(conn_cbs) = {
	.connected = connected,
	.disconnected = disconnected,
};

int main(void)
{
	int err;

	LOG_INF("BLE Peripheral starting on %s", CONFIG_BOARD_TARGET);

	if (!gpio_is_ready_dt(&led0)) {
		LOG_ERR("LED0 device not ready");
		return -ENODEV;
	}
	if (!gpio_is_ready_dt(&led1)) {
		LOG_ERR("LED1 device not ready");
		return -ENODEV;
	}

	err = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_INACTIVE);
	if (err < 0) {
		LOG_ERR("Failed to configure LED0: %d", err);
		return err;
	}

	err = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
	if (err < 0) {
		LOG_ERR("Failed to configure LED1: %d", err);
		return err;
	}

	err = bt_enable(NULL);
	if (err) {
		LOG_ERR("BT init failed: %d", err);
		return err;
	}

	err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad),
			      sd, ARRAY_SIZE(sd));
	if (err) {
		LOG_ERR("Advertising failed: %d", err);
		return err;
	}

	LOG_INF("Advertising as '%s'. Open nRF Connect to connect!",
		CONFIG_BT_DEVICE_NAME);

	while (1) {
		k_msleep(5000);
	}
	return 0;
}
