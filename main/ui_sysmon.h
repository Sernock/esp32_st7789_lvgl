#pragma once

#include "lvgl.h"

/**
 * @brief Create the live ESP32 system monitor screen and start its 1s update timer.
 *
 * @param disp Target LVGL display handle.
 */
void ui_sysmon_create(lv_display_t *disp);
