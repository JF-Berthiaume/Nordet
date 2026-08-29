// Page Accueil : image + température + condition + ressenti + max/min,
// rangée de 4 tuiles (vent, humidité, UV, soleil), boîte 5 jours ⇄ 5 heures.
#include "ui_internal.h"
#include <stdio.h>
#include <string.h>

#define HOME_ROWS 5
#define ROW_PITCH 22
#define TILE_W 55
#define TILE_H 42

static lv_obj_t* img_today;
static lv_obj_t* lbl_temp;
static lv_obj_t* lbl_cond;
static lv_obj_t* lbl_feels;
static lv_obj_t* lbl_high;
static lv_obj_t* lbl_low;
static lv_obj_t* lbl_title;
static lv_obj_t* box_daily;
static lv_obj_t* box_hourly;
static lv_obj_t* d_day[HOME_ROWS];  static lv_obj_t* d_icon[HOME_ROWS];  static lv_obj_t* d_high[HOME_ROWS];  static lv_obj_t* d_low[HOME_ROWS];
static lv_obj_t* h_hour[HOME_ROWS]; static lv_obj_t* h_icon[HOME_ROWS];  static lv_obj_t* h_pop[HOME_ROWS];   static lv_obj_t* h_temp[HOME_ROWS];
static lv_obj_t* tile_caption[4];
static lv_obj_t* tile_value[4];
static bool showing_hourly = false;

static void background_click(lv_event_t*) { ui_settings_open(); }

static void box_click(lv_event_t*) {
  const LocalizedStrings* s = get_strings(cfg.language);
  showing_hourly = !showing_hourly;
  if (showing_hourly) {
    lv_obj_add_flag(box_daily, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lbl_title, s->hourly_forecast);
  } else {
    lv_obj_add_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(box_daily, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lbl_title, s->seven_day_forecast);
  }
}

static lv_obj_t* right_label(lv_obj_t* tile, const lv_font_t* font, uint32_t colour, int y, int h) {
  lv_obj_t* l = ui_label(tile, font, colour, "");
  lv_obj_set_pos(l, 110, y);
  lv_obj_set_size(l, 126, h);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

static void create_indicator_tiles(lv_obj_t* tile) {
  const LocalizedStrings* s = get_strings(cfg.language);
  const char* captions[4] = { s->wind, s->humidity, s->uv, s->sun };
  for (int i = 0; i < 4; i++) {
    lv_obj_t* b = ui_box(tile, TILE_W, TILE_H);
    lv_obj_set_pos(b, 6 + i * (TILE_W + 3), 130);
    lv_obj_set_style_pad_all(b, 2, LV_PART_MAIN);
    tile_caption[i] = ui_label(b, ui_font_12(), UI_COL_TEXT_DIM, captions[i]);
    lv_obj_set_size(tile_caption[i], TILE_W - 4, 13);
    lv_obj_set_pos(tile_caption[i], 0, 0);
    lv_obj_set_style_text_align(tile_caption[i], LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(tile_caption[i], LV_LABEL_LONG_CLIP);
    tile_value[i] = ui_label(b, ui_font_12(), UI_COL_TEXT, "--");
    lv_obj_set_size(tile_value[i], TILE_W - 4, 26);
    lv_obj_set_pos(tile_value[i], 0, 13);
    lv_obj_set_style_text_align(tile_value[i], LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(tile_value[i], LV_LABEL_LONG_WRAP);
  }
}

static lv_obj_t* create_box(lv_obj_t* tile) {
  lv_obj_t* b = ui_box(tile, 220, 118);
  lv_obj_set_pos(b, 10, 188);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, box_click, LV_EVENT_CLICKED, NULL);
  return b;
}

void ui_home_create(lv_obj_t* tile) {
  const LocalizedStrings* s = get_strings(cfg.language);
  lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(tile, background_click, LV_EVENT_CLICKED, NULL);

  img_today = lv_img_create(tile);
  lv_img_set_src(img_today, ui_image(-1, false));
  lv_obj_set_pos(img_today, 6, 22);

  lbl_temp  = right_label(tile, ui_font_42(), UI_COL_ACCENT, 24, 46);
  lv_label_set_text(lbl_temp, s->temp_placeholder);
  lbl_cond  = right_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, 72, 26);
  lbl_feels = right_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, 100, 13);
  lbl_high = ui_label(tile, ui_font_12(), UI_COL_TEXT, "");
  lv_obj_set_pos(lbl_high, 110, 114);
  lv_obj_set_size(lbl_high, 60, 13);
  lv_obj_set_style_text_align(lbl_high, LV_TEXT_ALIGN_RIGHT, 0);
  lbl_low = ui_label(tile, ui_font_12(), UI_COL_TEXT_DIM, "");
  lv_obj_set_pos(lbl_low, 176, 114);
  lv_obj_set_size(lbl_low, 60, 13);

  create_indicator_tiles(tile);

  lbl_title = ui_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, s->seven_day_forecast);
  lv_obj_set_pos(lbl_title, 10, 174);

  box_daily = create_box(tile);
  for (int i = 0; i < HOME_ROWS; i++) {
    int y = i * ROW_PITCH;
    d_day[i]  = ui_label(box_daily, ui_font_14(), UI_COL_TEXT, "");
    lv_obj_set_pos(d_day[i], 0, y);
    d_icon[i] = lv_img_create(box_daily);
    lv_img_set_src(d_icon[i], ui_icon(-1, false));
    lv_obj_set_pos(d_icon[i], 74, y - 1);
    lv_obj_add_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    d_high[i] = ui_label(box_daily, ui_font_14(), UI_COL_TEXT, "");
    lv_obj_align(d_high[i], LV_ALIGN_TOP_RIGHT, 0, y);
    d_low[i]  = ui_label(box_daily, ui_font_14(), UI_COL_TEXT_DIM, "");
    lv_obj_align(d_low[i], LV_ALIGN_TOP_RIGHT, -50, y);
  }

  box_hourly = create_box(tile);
  for (int i = 0; i < HOME_ROWS; i++) {
    int y = i * ROW_PITCH;
    h_hour[i] = ui_label(box_hourly, ui_font_14(), UI_COL_TEXT, "");
    lv_obj_set_pos(h_hour[i], 0, y);
    h_icon[i] = lv_img_create(box_hourly);
    lv_img_set_src(h_icon[i], ui_icon(-1, false));
    lv_obj_set_pos(h_icon[i], 74, y - 1);
    lv_obj_add_flag(h_icon[i], LV_OBJ_FLAG_HIDDEN);
    h_pop[i]  = ui_label(box_hourly, ui_font_14(), UI_COL_TEXT_DIM, "");
    lv_obj_align(h_pop[i], LV_ALIGN_TOP_RIGHT, -54, y);
    h_temp[i] = ui_label(box_hourly, ui_font_14(), UI_COL_TEXT, "");
    lv_obj_align(h_temp[i], LV_ALIGN_TOP_RIGHT, 0, y);
  }
  lv_obj_add_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
  showing_hourly = false;
}

void ui_home_refresh(const WeatherData& d) {
  const LocalizedStrings* s = get_strings(cfg.language);
  char a[32], b[32];
  time_t now = time(nullptr);

  // Bloc du haut
  ui_temp_text(a, sizeof a, d.current.temp, true);
  lv_label_set_text(lbl_temp, a);
  lv_label_set_text(lbl_cond, d.current.condition);
  float feels = WD_NA;
  if (!wd_isna(d.current.humidex)) feels = d.current.humidex;
  else if (!wd_isna(d.current.windChill) && !wd_isna(d.current.temp) && d.current.temp <= 5.0f) feels = d.current.windChill;
  if (wd_isna(feels)) lv_label_set_text(lbl_feels, "");
  else { ui_temp_text(a, sizeof a, feels, true); lv_label_set_text_fmt(lbl_feels, "%s %s", s->feels_like_temp, a); }
  ui_temp_text(a, sizeof a, d.today.high, false);
  ui_temp_text(b, sizeof b, d.today.low, false);
  lv_label_set_text_fmt(lbl_high, "%s /", a);
  lv_label_set_text(lbl_low, b);
  bool night_now = (d.current.iconCode >= 30 && d.current.iconCode <= 39) || ui_is_night_at(now);
  lv_img_set_src(img_today, ui_image(d.current.iconCode, night_now));

  // Tuiles d'indicateurs
  if (d.current.windKmh >= 0) {
    if (d.current.gustKmh > d.current.windKmh) snprintf(a, sizeof a, "%s %d\n%s %d", d.current.windDir, ui_wind_value(d.current.windKmh), s->gusts, ui_wind_value(d.current.windKmh > d.current.gustKmh ? d.current.windKmh : d.current.gustKmh));
    else snprintf(a, sizeof a, "%s %d\n%s", d.current.windDir, ui_wind_value(d.current.windKmh), ui_wind_unit());
  } else snprintf(a, sizeof a, "--");
  lv_label_set_text(tile_value[0], a);
  if (d.current.humidity >= 0) snprintf(a, sizeof a, "%d %%", d.current.humidity); else snprintf(a, sizeof a, "--");
  lv_label_set_text(tile_value[1], a);
  if (d.today.uvIndex >= 0) snprintf(a, sizeof a, "%d\n%s", d.today.uvIndex, d.today.uvCategory); else snprintf(a, sizeof a, "--");
  lv_label_set_text(tile_value[2], a);
  ui_clock_text(a, sizeof a, d.sun.sunriseUtc);
  ui_clock_text(b, sizeof b, d.sun.sunsetUtc);
  lv_label_set_text_fmt(tile_value[3], "%s\n%s", a, b);

  // Boîte 5 jours
  for (int i = 0; i < HOME_ROWS; i++) {
    if (i < d.dailyCount) {
      const WeatherDay& day = d.daily[i];
      lv_label_set_text(d_day[i], ui_weekday(day.dayOffset));
      ui_temp_text(a, sizeof a, day.high, true); lv_label_set_text(d_high[i], a);
      ui_temp_text(a, sizeof a, day.low, true);  lv_label_set_text(d_low[i], a);
      lv_img_set_src(d_icon[i], ui_icon(day.iconCode, day.iconIsNight));
      lv_obj_clear_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(d_day[i], ""); lv_label_set_text(d_high[i], ""); lv_label_set_text(d_low[i], "");
      lv_obj_add_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    }
  }
  // Boîte 5 heures
  for (int i = 0; i < HOME_ROWS; i++) {
    if (i < d.hourlyCount) {
      const WeatherHour& h = d.hourly[i];
      ui_hour_text(a, sizeof a, h.timeUtc); lv_label_set_text(h_hour[i], a);
      if (h.pop >= 0) lv_label_set_text_fmt(h_pop[i], "%d%%", h.pop); else lv_label_set_text(h_pop[i], "");
      ui_temp_text(a, sizeof a, h.temp, true); lv_label_set_text(h_temp[i], a);
      lv_img_set_src(h_icon[i], ui_icon(h.iconCode, ui_is_night_at(h.timeUtc)));
      lv_obj_clear_flag(h_icon[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(h_hour[i], ""); lv_label_set_text(h_pop[i], ""); lv_label_set_text(h_temp[i], "");
      lv_obj_add_flag(h_icon[i], LV_OBJ_FLAG_HIDDEN);
    }
  }
}
