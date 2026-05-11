# nRF52832-DK Zephyr Labs

Lab exercises from beginner to advanced for mastering nRF52832-DK with Zephyr RTOS.

## Board: nRF52832-DK (PCA10040)

- **MCU:** nRF52832 (ARM Cortex-M4F, 64MHz)
- **Flash:** 512 KB
- **RAM:** 64 KB
- **BLE:** Bluetooth 5.0
- **GPIO:** 32 pins
- **LEDs:** 4 (LED1-LED4)
- **Buttons:** 4 (Button1-Button4)
- **UART:** via J-Link USB

## Cấu trúc thư mục

```
nrf52832dk-zephyr-labs/
├── 01_blinky/            # Blink LED cơ bản
├── 02_button/            # Đọc button + interrupt
├── 03_pwm_led/           # Điều khiển LED bằng PWM
├── 04_uart_shell/        # UART + Zephyr Shell
├── 05_timer_counter/     # Timer & Counter
├── 06_i2c_sensor/        # TODO: I2C communication
├── 07_spi_device/        # TODO: SPI communication
├── 08_adc_read/          # TODO: Analog-to-Digital Converter
├── 09_ble_beacon/        # BLE Advertising / Beacon
├── 10_ble_peripheral/    # BLE GATT Server
├── 11_threads_sync/      # Multi-threading & Synchronization
├── 12_power_management/  # TODO: Low Power Modes
└── README.md
```

## Cách build & flash

```bash
# Mặc định build/flash lab 02_button
./build
./flash

# Hoặc chọn lab cụ thể
./build 01_blinky
./flash 01_blinky

# Monitor UART output
minicom -D /dev/ttyACM0 -b 115200

# Monitor RTT output in terminal
./rtt
```

Script tự activate `~/zephyrproject/.venv`, set `ZEPHYR_BASE`, thêm `~/.local/bin`
và `~/.nrfutil/bin` vào `PATH`, dùng build dir `/tmp/nrf52-labs/<lab>`.
Có thể override khi cần:

```bash
BOARD=nrf52dk/nrf52832 ./build 02_button
FLASH_RUNNER=openocd ./flash 02_button
./flash 02_button -- --dev-id 000682546133
./rtt 682546133
RTT_RESET=0 ./rtt 02_button
```

`./flash` sẽ thử `west flash` trước. Nếu host Linux chưa nhận được J-Link qua
runner nhưng ổ `JLINK` đang mount, script tự fallback bằng cách copy
`zephyr.hex` vào ổ mass-storage của board. Tắt fallback này bằng:

```bash
FLASH_FALLBACK_MSD=0 ./flash 02_button
```

Ghi chú host Linux:

- `west flash` mặc định dùng Nordic `nrfutil`; cài một lần bằng `nrfutil install device`.
- nRF52-DK cần SEGGER J-Link software/udev rule để runner mở probe qua USB.
- User cần quyền serial để monitor UART, ví dụ thêm vào group `dialout` rồi logout/login lại.

## Lộ trình học

| Level | Bài | Kiến thức |
|-------|-----|-----------|
| Beginner | 01-03 | GPIO, Interrupt, PWM, DeviceTree |
| Intermediate | 04-05 | UART, Timer |
| TODO | 06-08 | I2C, SPI, ADC |
| Advanced | 09-11 | BLE, Threading |
| TODO | 12 | Power Management |

---
*Target: nrf52dk/nrf52832 (Zephyr board name)*
