#pragma once

#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "lvgl.h"

/* ST7789 240x240 display parameters */
#define DISPLAY_SPI_HOST        SPI2_HOST
#define DISPLAY_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)
#define DISPLAY_H_RES           240
#define DISPLAY_V_RES           240
#define DISPLAY_DRAW_BUFF_LINES 40

/* Pinout (ESP32 DevKit "D*" labels match GPIO numbers) */
#define DISPLAY_PIN_SCLK        GPIO_NUM_18  /* D18 */
#define DISPLAY_PIN_MOSI        GPIO_NUM_23  /* D23 */
#define DISPLAY_PIN_DC          GPIO_NUM_2   /* D2  */
#define DISPLAY_PIN_CS          GPIO_NUM_NC  /* 7-pin module without CS */
#define DISPLAY_PIN_RST         GPIO_NUM_4   /* D4  */
#define DISPLAY_PIN_BL          GPIO_NUM_15  /* D15 (or GPIO_NUM_NC if tied to 3V3) */

/* SPI mode 3 is required for 240x240 ST7789 modules without CS */
#define DISPLAY_SPI_MODE        3

/**
 * @brief Initialize SPI bus, ST7789 panel, backlight, and LVGL port.
 *
 * @param[out] out_disp Handle to the created LVGL display (may be NULL).
 * @return ESP_OK on success, or an ESP-IDF error code.
 */
esp_err_t display_init(lv_display_t **out_disp);
