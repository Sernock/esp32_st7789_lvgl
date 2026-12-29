#include "esp_err.h"
#include "display.h"
#include "ui_sysmon.h"

void app_main(void)
{
    lv_display_t *disp = NULL;
    ESP_ERROR_CHECK(display_init(&disp));
    ui_sysmon_create(disp);
}
