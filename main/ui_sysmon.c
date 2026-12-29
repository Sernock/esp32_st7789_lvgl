#include "ui_sysmon.h"

#include <stdio.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "esp_lvgl_port.h"
#include "esp_system.h"
#include "esp_timer.h"

#define SYSMON_CHART_POINTS     30
#define SYSMON_UPDATE_PERIOD_MS 1000

/* Theme palette */
#define COLOR_BG                lv_color_hex(0x0D151D)
#define COLOR_CARD              lv_color_hex(0x16222E)
#define COLOR_BORDER            lv_color_hex(0x25384B)
#define COLOR_GRID              lv_color_hex(0x223242)
#define COLOR_TRACK             lv_color_hex(0x1E2D3B)
#define COLOR_ACCENT            lv_color_hex(0xF2AA4C)
#define COLOR_TEXT              lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_MUTED        lv_color_hex(0x7C93A6)
#define COLOR_TEXT_SOFT         lv_color_hex(0xB8C7D4)
#define COLOR_OK                lv_color_hex(0x2ECC71)
#define COLOR_OK_DIM            lv_color_hex(0x1B4332)
#define COLOR_WARN              lv_color_hex(0xF2AA4C)
#define COLOR_CRIT              lv_color_hex(0xE74C3C)
#define COLOR_CHART             lv_color_hex(0x3498DB)

typedef struct {
    lv_obj_t *dot;
    lv_obj_t *uptime_lbl;
    lv_obj_t *ram_arc;
    lv_obj_t *ram_pct_lbl;
    lv_obj_t *free_lbl;
    lv_obj_t *min_lbl;
    lv_obj_t *chart;
    lv_chart_series_t *series;
    bool dot_on;
} sysmon_ui_t;

static sysmon_ui_t s_ui = {0};

static lv_obj_t *create_stat_card(lv_obj_t *parent, int x, int y, const char *title)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, 106, 38);
    lv_obj_set_pos(card, x, y);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(card, COLOR_CARD, LV_PART_MAIN);
    lv_obj_set_style_border_color(card, COLOR_BORDER, LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(card, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_all(card, 0, LV_PART_MAIN);

    lv_obj_t *lbl_title = lv_label_create(card);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_color(lbl_title, COLOR_TEXT_MUTED, LV_PART_MAIN);
    lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 3);

    lv_obj_t *lbl_val = lv_label_create(card);
    lv_label_set_text(lbl_val, "-- KB");
    lv_obj_set_style_text_color(lbl_val, COLOR_TEXT, LV_PART_MAIN);
    lv_obj_align(lbl_val, LV_ALIGN_BOTTOM_MID, 0, -3);

    return lbl_val;
}

static void update_stats_cb(lv_timer_t *timer)
{
    (void)timer;

    const size_t total = heap_caps_get_total_size(MALLOC_CAP_8BIT);
    const uint32_t free_heap = esp_get_free_heap_size();
    const uint32_t min_heap = esp_get_minimum_free_heap_size();
    const uint32_t used_pct = (total > 0 && free_heap <= total)
                                  ? (uint32_t)(((total - free_heap) * 100ULL) / total)
                                  : 0;

    const int64_t up_sec = esp_timer_get_time() / 1000000LL;
    const unsigned long hrs = (unsigned long)(up_sec / 3600LL);
    const unsigned long mins = (unsigned long)((up_sec % 3600LL) / 60LL);
    const unsigned long secs = (unsigned long)(up_sec % 60LL);

    char buf[32];

    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", hrs, mins, secs);
    lv_label_set_text(s_ui.uptime_lbl, buf);

    snprintf(buf, sizeof(buf), "%lu%%", (unsigned long)used_pct);
    lv_label_set_text(s_ui.ram_pct_lbl, buf);
    lv_arc_set_value(s_ui.ram_arc, (int32_t)used_pct);

    lv_color_t arc_color = COLOR_OK;
    if (used_pct >= 80) {
        arc_color = COLOR_CRIT;
    } else if (used_pct >= 60) {
        arc_color = COLOR_WARN;
    }
    lv_obj_set_style_arc_color(s_ui.ram_arc, arc_color, LV_PART_INDICATOR);

    snprintf(buf, sizeof(buf), "%lu KB", (unsigned long)(free_heap / 1024U));
    lv_label_set_text(s_ui.free_lbl, buf);

    snprintf(buf, sizeof(buf), "%lu KB", (unsigned long)(min_heap / 1024U));
    lv_label_set_text(s_ui.min_lbl, buf);

    lv_chart_set_next_value(s_ui.chart, s_ui.series, (int32_t)used_pct);

    s_ui.dot_on = !s_ui.dot_on;
    lv_obj_set_style_bg_color(s_ui.dot, s_ui.dot_on ? COLOR_OK : COLOR_OK_DIM, LV_PART_MAIN);
}

void ui_sysmon_create(lv_display_t *disp)
{
    lvgl_port_lock(0);

    lv_obj_t *scr = lv_display_get_screen_active(disp);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, COLOR_BG, LV_PART_MAIN);

    /* Header */
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "ESP32 MONITOR");
    lv_obj_set_style_text_color(title, COLOR_ACCENT, LV_PART_MAIN);
    lv_obj_set_pos(title, 10, 6);

    s_ui.dot = lv_obj_create(scr);
    lv_obj_set_size(s_ui.dot, 8, 8);
    lv_obj_set_pos(s_ui.dot, 152, 10);
    lv_obj_set_style_radius(s_ui.dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_ui.dot, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_ui.dot, COLOR_OK, LV_PART_MAIN);

    s_ui.uptime_lbl = lv_label_create(scr);
    lv_label_set_text(s_ui.uptime_lbl, "00:00:00");
    lv_obj_set_style_text_color(s_ui.uptime_lbl, COLOR_TEXT_SOFT, LV_PART_MAIN);
    lv_obj_align(s_ui.uptime_lbl, LV_ALIGN_TOP_RIGHT, -10, 6);

    /* RAM usage arc gauge */
    s_ui.ram_arc = lv_arc_create(scr);
    lv_obj_set_size(s_ui.ram_arc, 96, 96);
    lv_arc_set_rotation(s_ui.ram_arc, 135);
    lv_arc_set_bg_angles(s_ui.ram_arc, 0, 270);
    lv_arc_set_range(s_ui.ram_arc, 0, 100);
    lv_obj_remove_style(s_ui.ram_arc, NULL, LV_PART_KNOB);
    lv_obj_remove_flag(s_ui.ram_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(s_ui.ram_arc, 9, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_ui.ram_arc, 9, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_ui.ram_arc, COLOR_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_ui.ram_arc, COLOR_OK, LV_PART_INDICATOR);
    lv_obj_align(s_ui.ram_arc, LV_ALIGN_TOP_MID, 0, 30);

    s_ui.ram_pct_lbl = lv_label_create(s_ui.ram_arc);
    lv_label_set_text(s_ui.ram_pct_lbl, "--%");
    lv_obj_set_style_text_color(s_ui.ram_pct_lbl, COLOR_TEXT, LV_PART_MAIN);
    lv_obj_align(s_ui.ram_pct_lbl, LV_ALIGN_CENTER, 0, -6);

    lv_obj_t *ram_sub = lv_label_create(s_ui.ram_arc);
    lv_label_set_text(ram_sub, "RAM");
    lv_obj_set_style_text_color(ram_sub, COLOR_TEXT_MUTED, LV_PART_MAIN);
    lv_obj_align(ram_sub, LV_ALIGN_CENTER, 0, 12);

    /* Free / Min heap cards */
    s_ui.free_lbl = create_stat_card(scr, 10, 130, "FREE");
    s_ui.min_lbl = create_stat_card(scr, 124, 130, "MIN");

    /* Live RAM usage history chart */
    s_ui.chart = lv_chart_create(scr);
    lv_obj_set_size(s_ui.chart, 220, 46);
    lv_obj_set_pos(s_ui.chart, 10, 174);
    lv_chart_set_type(s_ui.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(s_ui.chart, SYSMON_CHART_POINTS);
    lv_chart_set_range(s_ui.chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_set_update_mode(s_ui.chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_div_line_count(s_ui.chart, 3, 0);
    lv_obj_set_style_bg_color(s_ui.chart, COLOR_CARD, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_ui.chart, COLOR_BORDER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_ui.chart, 1, LV_PART_MAIN);
    lv_obj_set_style_line_color(s_ui.chart, COLOR_GRID, LV_PART_MAIN);
    lv_obj_set_style_radius(s_ui.chart, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_ui.chart, 4, LV_PART_MAIN);
    lv_obj_set_style_size(s_ui.chart, 0, 0, LV_PART_INDICATOR);

    s_ui.series = lv_chart_add_series(s_ui.chart, COLOR_CHART, LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_all_values(s_ui.chart, s_ui.series, 0);

    /* Footer */
    lv_obj_t *footer = lv_label_create(scr);
    char footer_buf[48];
    snprintf(footer_buf, sizeof(footer_buf), "CPU %d MHz  |  IDF %s",
             CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ, esp_get_idf_version());
    lv_label_set_text(footer, footer_buf);
    lv_obj_set_style_text_color(footer, COLOR_TEXT_MUTED, LV_PART_MAIN);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -2);

    /* Initial update + periodic timer running in the LVGL task */
    update_stats_cb(NULL);
    lv_timer_create(update_stats_cb, SYSMON_UPDATE_PERIOD_MS, NULL);

    lvgl_port_unlock();
}
