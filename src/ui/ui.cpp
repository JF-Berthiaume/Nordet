// Ossature de l'interface : fond, barre du haut, tileview des 5 pages,
// indicateur de page, horloge/date/témoin, clavier partagé.
#include "ui.h"
#include "ui_internal.h"
#include "format.h"
#include "ec/ec_icons.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

// Polices « console » : Share Tech Mono (12–20) et stencil Black Ops One (42),
// générées avec lv_font_conv (--bpp 4, accents du français).
LV_FONT_DECLARE(lv_font_stm_12);
LV_FONT_DECLARE(lv_font_stm_14);
LV_FONT_DECLARE(lv_font_stm_16);
LV_FONT_DECLARE(lv_font_stm_20);
LV_FONT_DECLARE(lv_font_bo1_42);
const lv_font_t* ui_font_12() { return &lv_font_stm_12; }
const lv_font_t* ui_font_14() { return &lv_font_stm_14; }
const lv_font_t* ui_font_16() { return &lv_font_stm_16; }
const lv_font_t* ui_font_20() { return &lv_font_stm_20; }
const lv_font_t* ui_font_42() { return &lv_font_bo1_42; }

LV_IMG_DECLARE(icon_blizzard);  LV_IMG_DECLARE(icon_blowing_snow);  LV_IMG_DECLARE(icon_clear_night);
LV_IMG_DECLARE(icon_cloudy);    LV_IMG_DECLARE(icon_drizzle);       LV_IMG_DECLARE(icon_flurries);
LV_IMG_DECLARE(icon_haze_fog_dust_smoke);  LV_IMG_DECLARE(icon_heavy_rain);  LV_IMG_DECLARE(icon_heavy_snow);
LV_IMG_DECLARE(icon_isolated_scattered_tstorms_day);  LV_IMG_DECLARE(icon_isolated_scattered_tstorms_night);
LV_IMG_DECLARE(icon_mostly_clear_night);  LV_IMG_DECLARE(icon_mostly_cloudy_day);  LV_IMG_DECLARE(icon_mostly_cloudy_night);
LV_IMG_DECLARE(icon_mostly_sunny);  LV_IMG_DECLARE(icon_partly_cloudy);  LV_IMG_DECLARE(icon_partly_cloudy_night);
LV_IMG_DECLARE(icon_scattered_showers_day);  LV_IMG_DECLARE(icon_scattered_showers_night);  LV_IMG_DECLARE(icon_showers_rain);
LV_IMG_DECLARE(icon_sleet_hail);  LV_IMG_DECLARE(icon_snow_showers_snow);  LV_IMG_DECLARE(icon_strong_tstorms);
LV_IMG_DECLARE(icon_sunny);  LV_IMG_DECLARE(icon_tornado);  LV_IMG_DECLARE(icon_wintry_mix_rain_snow);
LV_IMG_DECLARE(image_blizzard);  LV_IMG_DECLARE(image_blowing_snow);  LV_IMG_DECLARE(image_clear_night);
LV_IMG_DECLARE(image_cloudy);    LV_IMG_DECLARE(image_drizzle);       LV_IMG_DECLARE(image_flurries);
LV_IMG_DECLARE(image_haze_fog_dust_smoke);  LV_IMG_DECLARE(image_heavy_rain);  LV_IMG_DECLARE(image_heavy_snow);
LV_IMG_DECLARE(image_isolated_scattered_tstorms_day);  LV_IMG_DECLARE(image_isolated_scattered_tstorms_night);
LV_IMG_DECLARE(image_mostly_clear_night);  LV_IMG_DECLARE(image_mostly_cloudy_day);  LV_IMG_DECLARE(image_mostly_cloudy_night);
LV_IMG_DECLARE(image_mostly_sunny);  LV_IMG_DECLARE(image_partly_cloudy);  LV_IMG_DECLARE(image_partly_cloudy_night);
LV_IMG_DECLARE(image_scattered_showers_day);  LV_IMG_DECLARE(image_scattered_showers_night);  LV_IMG_DECLARE(image_showers_rain);
LV_IMG_DECLARE(image_sleet_hail);  LV_IMG_DECLARE(image_snow_showers_snow);  LV_IMG_DECLARE(image_strong_tstorms);
LV_IMG_DECLARE(image_sunny);  LV_IMG_DECLARE(image_tornado);  LV_IMG_DECLARE(image_wintry_mix_rain_snow);

static const lv_img_dsc_t* const IMAGES[AURA_ICON_COUNT] = {
  &image_sunny, &image_mostly_sunny, &image_partly_cloudy, &image_mostly_cloudy_day, &image_cloudy,
  &image_haze_fog_dust_smoke, &image_drizzle, &image_scattered_showers_day, &image_showers_rain,
  &image_heavy_rain, &image_sleet_hail, &image_wintry_mix_rain_snow, &image_flurries,
  &image_snow_showers_snow, &image_heavy_snow, &image_blowing_snow, &image_blizzard,
  &image_isolated_scattered_tstorms_day, &image_strong_tstorms, &image_tornado,
  &image_clear_night, &image_mostly_clear_night, &image_partly_cloudy_night, &image_mostly_cloudy_night,
  &image_scattered_showers_night, &image_isolated_scattered_tstorms_night,
};
static const lv_img_dsc_t* const ICONS[AURA_ICON_COUNT] = {
  &icon_sunny, &icon_mostly_sunny, &icon_partly_cloudy, &icon_mostly_cloudy_day, &icon_cloudy,
  &icon_haze_fog_dust_smoke, &icon_drizzle, &icon_scattered_showers_day, &icon_showers_rain,
  &icon_heavy_rain, &icon_sleet_hail, &icon_wintry_mix_rain_snow, &icon_flurries,
  &icon_snow_showers_snow, &icon_heavy_snow, &icon_blowing_snow, &icon_blizzard,
  &icon_isolated_scattered_tstorms_day, &icon_strong_tstorms, &icon_tornado,
  &icon_clear_night, &icon_mostly_clear_night, &icon_partly_cloudy_night, &icon_mostly_cloudy_night,
  &icon_scattered_showers_night, &icon_isolated_scattered_tstorms_night,
};

const lv_img_dsc_t* ui_icon(int ec_code, bool is_night)  { return ICONS[ec_icon_from_code(ec_code, is_night)]; }
const lv_img_dsc_t* ui_image(int ec_code, bool is_night) { return IMAGES[ec_icon_from_code(ec_code, is_night)]; }

// ---------------------------------------------------------------- état
static lv_obj_t* tileview = nullptr;
static lv_obj_t* tiles[UI_PAGE_COUNT];
static lv_obj_t* top_bar = nullptr;
static lv_obj_t* lbl_clock = nullptr;
static lv_obj_t* lbl_date = nullptr;
static lv_obj_t* status_dot = nullptr;
static lv_obj_t* dots[UI_PAGE_COUNT];
static lv_obj_t* keyboard = nullptr;
static lv_timer_t* clock_timer = nullptr;
static lv_timer_t* cycle_timer = nullptr;
static int current_page = 0;

// ---------------------------------------------------------------- fabrique
lv_obj_t* ui_label(lv_obj_t* parent, const lv_font_t* font, uint32_t colour, const char* text) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(l, lv_color_hex(colour), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_label_set_text(l, text);
  return l;
}

lv_obj_t* ui_box(lv_obj_t* parent, int w, int h) {
  lv_obj_t* b = lv_obj_create(parent);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, lv_color_hex(UI_COL_BOX), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(b, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(b, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(b, lv_color_hex(UI_COL_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_pad_all(b, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_gap(b, 0, LV_PART_MAIN);
  lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scrollbar_mode(b, LV_SCROLLBAR_MODE_OFF);
  return b;
}

lv_obj_t* ui_page_title(lv_obj_t* tile, const char* text) {
  lv_obj_t* l = ui_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, text);
  lv_obj_set_pos(l, 10, UI_CONTENT_Y);
  return l;
}

lv_obj_t* ui_scroll_column(lv_obj_t* tile, int y, int h) {
  lv_obj_t* c = lv_obj_create(tile);
  lv_obj_remove_style_all(c);
  lv_obj_set_pos(c, 0, y);
  lv_obj_set_size(c, UI_W, h);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_left(c, 10, 0);
  lv_obj_set_style_pad_right(c, 10, 0);
  lv_obj_set_style_pad_row(c, 2, 0);
  lv_obj_set_scroll_dir(c, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(c, LV_SCROLLBAR_MODE_OFF);
  lv_obj_add_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

// ---------------------------------------------------------------- formatage
void ui_temp_text(char* out, size_t n, float celsius, bool with_unit) {
  float v = to_display_temp(celsius, cfg.use_fahrenheit);
  if (wd_isna(v)) { snprintf(out, n, "--"); return; }
  if (with_unit) snprintf(out, n, "%.0f°%c", (double)v, cfg.use_fahrenheit ? 'F' : 'C');
  else snprintf(out, n, "%.0f°", (double)v);
}

void ui_hour_text(char* out, size_t n, time_t utc) {
  struct tm lt;
  localtime_r(&utc, &lt);
  format_hour(lt.tm_hour, cfg.use_24_hour, get_strings(cfg.language), out, n);
}

void ui_clock_text(char* out, size_t n, time_t utc) {
  if (utc <= 0) { snprintf(out, n, "--:--"); return; }
  struct tm lt;
  localtime_r(&utc, &lt);
  if (cfg.use_24_hour) { snprintf(out, n, "%02d:%02d", lt.tm_hour, lt.tm_min); return; }
  const LocalizedStrings* s = get_strings(cfg.language);
  int h = lt.tm_hour % 12; if (h == 0) h = 12;
  snprintf(out, n, "%d:%02d%s", h, lt.tm_min, lt.tm_hour < 12 ? s->am : s->pm);
}

const char* ui_weekday(int day_offset) {
  const LocalizedStrings* s = get_strings(cfg.language);
  if (day_offset == 0 && cfg.language != LANG_FR) return s->today;
  time_t ref = wx.meta.lastUpdatedUtc > 0 ? wx.meta.lastUpdatedUtc : time(nullptr);
  struct tm lt;
  localtime_r(&ref, &lt);
  return s->weekdays[(lt.tm_wday + day_offset) % 7];
}

const char* ui_tendency_text(PressureTendency t) {
  const LocalizedStrings* s = get_strings(cfg.language);
  switch (t) {
    case TEND_RISING:  return s->rising;
    case TEND_FALLING: return s->falling;
    case TEND_STEADY:  return s->steady;
    default:           return "";
  }
}

int ui_wind_value(int kmh) { return cfg.wind_mph ? (int)(kmh * 0.621371f + 0.5f) : kmh; }
const char* ui_wind_unit() { return cfg.wind_mph ? "mph" : "km/h"; }
void ui_wind_text(char* out, size_t n, int kmh) {
  if (kmh < 0) { snprintf(out, n, "--"); return; }
  snprintf(out, n, "%d %s", ui_wind_value(kmh), ui_wind_unit());
}

void ui_aqhi_text(char* out, size_t n, const WeatherAqhi& a) {
  if (!a.valid || wd_isna(a.value)) { snprintf(out, n, "--"); return; }
  const LocalizedStrings* s = get_strings(cfg.language);
  int v = (int)(a.value + 0.5f);
  const char* risk = v <= 3 ? s->risk_low : (v <= 6 ? s->risk_moderate : (v <= 10 ? s->risk_high : s->risk_very_high));
  snprintf(out, n, "%d %s", v, risk);
}

uint32_t ui_alert_colour(AlertColour c) {
  switch (c) {
    case ALERT_RED:    return UI_COL_ALERT_RED;
    case ALERT_ORANGE: return UI_COL_ALERT_ORANGE;
    case ALERT_YELLOW: return UI_COL_ALERT_YELLOW;
    case ALERT_GREY:   return UI_COL_ALERT_GREY;
    default:           return UI_COL_BOX;
  }
}

static int local_seconds_of_day(time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  return lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
}

bool ui_is_night_at(time_t utc) {
  if (wx.sun.sunriseUtc > 0 && wx.sun.sunsetUtc > 0) {
    int s = local_seconds_of_day(utc);
    return s < local_seconds_of_day(wx.sun.sunriseUtc) || s >= local_seconds_of_day(wx.sun.sunsetUtc);
  }
  int h = local_seconds_of_day(utc) / 3600;
  return h < 6 || h >= 20;
}

// ---------------------------------------------------------------- barre du haut
static void top_bar_tick(lv_timer_t*) {
  const LocalizedStrings* s = get_strings(cfg.language);
  struct tm lt;
  if (getLocalTime(&lt, 0) && lt.tm_year > 100) {
    char clock[16];
    if (cfg.use_24_hour) snprintf(clock, sizeof clock, "%02d:%02d", lt.tm_hour, lt.tm_min);
    else { int h = lt.tm_hour % 12; if (h == 0) h = 12; snprintf(clock, sizeof clock, "%d:%02d%s", h, lt.tm_min, lt.tm_hour < 12 ? s->am : s->pm); }
    lv_label_set_text(lbl_clock, clock);
    char date[32];
    snprintf(date, sizeof date, "%s %d %s", s->weekdays[lt.tm_wday], lt.tm_mday, s->months[lt.tm_mon]);
    lv_label_set_text(lbl_date, date);
  }
  // Témoin : vert = données fraîches (< 20 min), orange (< 60 min), rouge sinon / jamais.
  uint32_t colour = UI_COL_ALERT_RED;
  if (wx.meta.ok) {
    uint32_t age = millis() - wx.meta.fetchedAtMs;
    colour = age < 20UL * 60000UL ? UI_COL_OK : (age < 60UL * 60000UL ? UI_COL_ALERT_ORANGE : UI_COL_ALERT_RED);
  }
  lv_obj_set_style_bg_color(status_dot, lv_color_hex(colour), LV_PART_MAIN | LV_STATE_DEFAULT);
}

static void top_bar_click(lv_event_t*) {
  if (wx.alertCount > 0 && current_page != UI_PAGE_ALERTS) ui_go_to_page(UI_PAGE_ALERTS);
  else ui_settings_open();
}

static void top_bar_apply_alert() {
  // Avec une alerte : la barre prend la couleur ECCC et la date cède la place au titre de l'alerte.
  if (wx.alertCount > 0) {
    lv_obj_set_style_bg_color(top_bar, lv_color_hex(ui_alert_colour(wx.alerts[0].colour)), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(top_bar, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(lbl_date, wx.alerts[0].description);
    lv_label_set_long_mode(lbl_date, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_color(lbl_date, lv_color_hex(wx.alerts[0].colour == ALERT_YELLOW ? 0x222222 : UI_COL_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
  } else {
    lv_obj_set_style_bg_opa(top_bar, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_long_mode(lbl_date, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_color(lbl_date, lv_color_hex(UI_COL_TEXT_DIM), LV_PART_MAIN | LV_STATE_DEFAULT);
    top_bar_tick(nullptr);
  }
}

static void create_top_bar(lv_obj_t* scr) {
  top_bar = lv_obj_create(scr);
  lv_obj_remove_style_all(top_bar);
  lv_obj_set_pos(top_bar, 0, 0);
  lv_obj_set_size(top_bar, UI_W, UI_TOP_H);
  lv_obj_add_flag(top_bar, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(top_bar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(top_bar, top_bar_click, LV_EVENT_CLICKED, NULL);

  lbl_clock = ui_label(top_bar, ui_font_14(), UI_COL_ACCENT, "");
  lv_obj_align(lbl_clock, LV_ALIGN_LEFT_MID, 8, 0);

  lbl_date = ui_label(top_bar, ui_font_12(), UI_COL_TEXT_DIM, "");
  lv_obj_set_width(lbl_date, 130);
  lv_obj_set_style_text_align(lbl_date, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(lbl_date, LV_LABEL_LONG_CLIP);
  lv_obj_align(lbl_date, LV_ALIGN_CENTER, 6, 0);

  status_dot = lv_obj_create(top_bar);
  lv_obj_remove_style_all(status_dot);
  lv_obj_set_size(status_dot, 8, 8);
  lv_obj_set_style_radius(status_dot, 1, 0);      // témoin carré, style tableau de bord
  lv_obj_set_style_bg_opa(status_dot, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(status_dot, lv_color_hex(UI_COL_ALERT_RED), 0);
  lv_obj_align(status_dot, LV_ALIGN_RIGHT_MID, -8, 0);
}

// ---------------------------------------------------------------- pages
static void update_dots() {
  for (int i = 0; i < UI_PAGE_COUNT; i++)
    lv_obj_set_style_bg_opa(dots[i], i == current_page ? LV_OPA_COVER : LV_OPA_40, 0);
}

static void page_build(int idx) {
  switch (idx) {
    case UI_PAGE_HOURLY:  ui_hourly_create(tiles[idx]);  ui_hourly_refresh(wx);  break;
    case UI_PAGE_DAILY:   ui_daily_create(tiles[idx]);   ui_daily_refresh(wx);   break;
    case UI_PAGE_DETAILS: ui_details_create(tiles[idx]); ui_details_refresh(wx); break;
    case UI_PAGE_ALERTS:  ui_alerts_create(tiles[idx]);  ui_alerts_refresh(wx);  break;
    default: break;
  }
}

static void page_destroy(int idx) {
  switch (idx) {
    case UI_PAGE_HOURLY:  ui_hourly_destroy();  break;
    case UI_PAGE_DAILY:   ui_daily_destroy();   break;
    case UI_PAGE_DETAILS: ui_details_destroy(); break;
    case UI_PAGE_ALERTS:  ui_alerts_destroy();  break;
    default: break;
  }
}

// Une seule page lourde construite à la fois (voir ui_internal.h).
static void switch_page(int idx) {
  if (idx == current_page) return;
  page_destroy(current_page);
  current_page = idx;
  page_build(idx);
  update_dots();
  Serial.printf("Page %d ; tas libre %u, plus gros bloc %u\n", idx, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
}

static int released_page = -1;
void ui_page_release() {
  if (current_page == UI_PAGE_HOME || released_page >= 0) return;
  page_destroy(current_page);
  released_page = current_page;
}
void ui_page_restore() {
  if (released_page < 0) return;
  page_build(released_page);
  released_page = -1;
}

static void tileview_changed(lv_event_t*) {
  lv_obj_t* active = lv_tileview_get_tile_active(tileview);
  for (int i = 0; i < UI_PAGE_COUNT; i++) if (tiles[i] == active) { switch_page(i); break; }
}

void ui_go_to_page(int index) {
  if (index < 0 || index >= UI_PAGE_COUNT) return;
  switch_page(index);
  lv_tileview_set_tile_by_index(tileview, index, 0, LV_ANIM_ON);
}

// Défilement automatique des pages (réglage), sauté pour la page Alertes sans alerte.
static void cycle_tick(lv_timer_t*) {
  int next = (current_page + 1) % UI_PAGE_COUNT;
  if (next == UI_PAGE_ALERTS && wx.alertCount == 0) next = (next + 1) % UI_PAGE_COUNT;
  ui_go_to_page(next);
}

void ui_apply_auto_cycle() {
  if (cycle_timer) { lv_timer_del(cycle_timer); cycle_timer = nullptr; }
  uint16_t secs = AUTO_CYCLE_SECONDS[cfg.auto_cycle_idx];
  if (secs > 0) cycle_timer = lv_timer_create(cycle_tick, secs * 1000UL, NULL);
}

void ui_activity() {
  if (cycle_timer) lv_timer_reset(cycle_timer);
}

static void create_dots(lv_obj_t* scr) {
  const int pitch = 12;
  int x0 = UI_W / 2 - (UI_PAGE_COUNT * pitch) / 2 + 3;
  for (int i = 0; i < UI_PAGE_COUNT; i++) {
    dots[i] = lv_obj_create(scr);
    lv_obj_remove_style_all(dots[i]);
    lv_obj_set_size(dots[i], 6, 6);
    lv_obj_set_pos(dots[i], x0 + i * pitch, UI_DOTS_Y + 3);
    lv_obj_set_style_radius(dots[i], 1, 0);
    lv_obj_set_style_bg_color(dots[i], lv_color_hex(UI_COL_TEXT_SOFT), 0);
    lv_obj_clear_flag(dots[i], LV_OBJ_FLAG_CLICKABLE);
  }
  update_dots();
}

static void screen_background(lv_obj_t* scr) {
  lv_obj_set_style_bg_color(scr, lv_color_hex(UI_COL_BG_TOP), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_color(scr, lv_color_hex(UI_COL_BG_BOTTOM), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_grad_dir(scr, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
}

lv_obj_t* ui_keyboard() {
  if (keyboard) return keyboard;
  keyboard = lv_keyboard_create(lv_scr_act());
  lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
  return keyboard;
}

void ui_create() {
  lv_obj_t* scr = lv_scr_act();
  screen_background(scr);
  keyboard = nullptr;
  if (clock_timer) { lv_timer_del(clock_timer); clock_timer = nullptr; }
  if (cycle_timer) { lv_timer_del(cycle_timer); cycle_timer = nullptr; }

  tileview = lv_tileview_create(scr);
  lv_obj_set_size(tileview, UI_W, UI_H);
  lv_obj_set_pos(tileview, 0, 0);
  lv_obj_set_style_bg_opa(tileview, LV_OPA_TRANSP, 0);
  lv_obj_set_scrollbar_mode(tileview, LV_SCROLLBAR_MODE_OFF);
  lv_obj_add_event_cb(tileview, tileview_changed, LV_EVENT_VALUE_CHANGED, NULL);
  for (int i = 0; i < UI_PAGE_COUNT; i++) {
    tiles[i] = lv_tileview_add_tile(tileview, i, 0, LV_DIR_HOR);
    lv_obj_set_style_bg_opa(tiles[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(tiles[i], 0, 0);
  }
  ui_home_create(tiles[UI_PAGE_HOME]);

  create_top_bar(scr);
  create_dots(scr);
  current_page = 0;
  update_dots();
  clock_timer = lv_timer_create(top_bar_tick, 1000, NULL);
  top_bar_tick(nullptr);
  if (cfg.default_page < UI_PAGE_COUNT && cfg.default_page != 0) {
    lv_tileview_set_tile_by_index(tileview, cfg.default_page, 0, LV_ANIM_OFF);
    switch_page(cfg.default_page);
  }
  ui_apply_auto_cycle();

  if (wx.meta.ok) ui_refresh(wx);
}

void ui_refresh(const WeatherData& d) {
  ui_home_refresh(d);
  ui_hourly_refresh(d);
  ui_daily_refresh(d);
  ui_details_refresh(d);
  ui_alerts_refresh(d);
  top_bar_apply_alert();
  Serial.printf("Interface repeinte ; tas ESP libre %u, plus gros bloc %u\n",
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
}

void ui_show_wifi_splash() {
  lv_obj_t* scr = lv_scr_act();
  lv_obj_clean(scr);
  screen_background(scr);
  lv_obj_t* lbl = ui_label(scr, ui_font_14(), UI_COL_TEXT, get_strings(cfg.language)->wifi_config);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl);
  lv_scr_load(scr);
}
