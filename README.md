# ESP32 + ST7789 (240x240) + LVGL 9

A live system monitor for `ESP32` built with `ESP-IDF 6.1.1`, `esp_lcd`, `esp_lvgl_port`, and `LVGL 9`.

![alt text](esp.jpeg)

## Features

- Live RAM usage arc gauge (green / amber / red threshold coloring)
- Current free heap and minimum free heap cards
- 30-second rolling RAM usage line chart (`lv_chart`)
- Uptime counter (`HH:MM:SS`) and blinking heartbeat indicator
- CPU frequency and ESP-IDF version footer

## Project Structure

```text
main/
├── CMakeLists.txt      # registers source files for the main component
├── idf_component.yml   # managed dependencies (lvgl, esp_lvgl_port)
├── main.c              # app_main() entry point
├── display.h / .c      # SPI bus, ST7789 driver, backlight, and esp_lvgl_port setup
└── ui_sysmon.h / .c    # LVGL 9 system monitor screen
```

## Wiring (ST7789 240x240 without CS)

> **Warning:** Connect `VCC` to **`3V3`** only (do not use `5V` / `VIN`).

| ST7789 | ESP32 DevKit | Macro in `main/display.h` |
|---|---|---|
| `GND` | `GND` | — |
| `VCC` | `3V3` | — |
| `SCL` / `SCK` | `D18` | `DISPLAY_PIN_SCLK` (`GPIO_NUM_18`) |
| `SDA` / `MOSI` | `D23` | `DISPLAY_PIN_MOSI` (`GPIO_NUM_23`) |
| `RES` / `RST` | `D4` | `DISPLAY_PIN_RST` (`GPIO_NUM_4`) |
| `DC` | `D2` | `DISPLAY_PIN_DC` (`GPIO_NUM_2`) |
| `BLK` / `BL` | `D15` or `3V3` | `DISPLAY_PIN_BL` (`GPIO_NUM_15` / `GPIO_NUM_NC`) |
| `CS` | not connected | `DISPLAY_PIN_CS` (`GPIO_NUM_NC`, `SPI mode 3`) |

## Build & Flash

Activate your ESP-IDF environment, then run:

```bash
idf.py -p /dev/ttyUSB0 build flash monitor
```

Press `Ctrl + ]` to exit the serial monitor.

### Serial Port Troubleshooting

- **Permission denied:** add your user to the `dialout` group (`uucp` on Arch-based distros) and log out/in (or run `newgrp dialout` for the current shell):
  ```bash
  sudo usermod -aG dialout $USER
  ```
- **Port busy:** find or release the process holding `/dev/ttyUSB0`:
  ```bash
  lsof /dev/ttyUSB0
  fuser -k /dev/ttyUSB0
  ```
