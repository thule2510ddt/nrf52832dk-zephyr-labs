/*
 * 09_ble_beacon - BLE Advertising / iBeacon trên nRF52832-DK
 *
 * Học được:
 *   - Bluetooth subsystem init
 *   - BLE advertising data
 *   - Broadcast mode (non-connectable)
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(ble_beacon, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/* iBeacon UUID: custom */
static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_NO_BREDR),
	BT_DATA_BYTES(BT_DATA_MANUFACTURER_DATA,
		      0x4C, 0x00,       /* Apple company ID */
		      0x02, 0x15,       /* iBeacon type + length */
		      /* UUID: 01234567-89AB-CDEF-0123-456789ABCDEF */
		      0x01, 0x23, 0x45, 0x67,
		      0x89, 0xAB, 0xCD, 0xEF,
		      0x01, 0x23, 0x45, 0x67,
		      0x89, 0xAB, 0xCD, 0xEF,
		      0x00, 0x01,       /* Major */
		      0x00, 0x01,       /* Minor */
		      0xC5),            /* TX power (-59 dBm) */
};

int main(void)
{
	int err;

	LOG_INF("BLE Beacon starting on %s", CONFIG_BOARD_TARGET);

	if (!gpio_is_ready_dt(&led0)) {
		LOG_ERR("LED0 device not ready");
		return -ENODEV;
	}

	err = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_INACTIVE);
	if (err < 0) {
		LOG_ERR("Failed to configure LED0: %d", err);
		return err;
	}

	/* Init Bluetooth */
	err = bt_enable(NULL);
	if (err) {
		LOG_ERR("BT init failed: %d", err);
		return err;
	}
	LOG_INF("Bluetooth initialized");

	/* Start advertising (non-connectable) */
	err = bt_le_adv_start(BT_LE_ADV_NCONN, ad, ARRAY_SIZE(ad), NULL, 0);
	if (err) {
		LOG_ERR("Advertising failed: %d", err);
		return err;
	}
	LOG_INF("iBeacon advertising started!");

	while (1) {
		err = gpio_pin_toggle_dt(&led0);
		if (err < 0) {
			LOG_ERR("Failed to toggle LED0: %d", err);
			return err;
		}
		k_msleep(1000);
	}
	return 0;
}
