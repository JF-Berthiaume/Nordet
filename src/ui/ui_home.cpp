// Page Accueil, style tableau de bord :
//   y 24–110  gauche : température (stencil 42), condition (2 lignes), max/min
//   y 22–114  droite : compas des vents (92 px)
//   y 110–206 gauche : radar 24 h (96 px) ; droite : 5 indicateurs (RES, HUM, UV, BAR, SOL)
//   y 210–224 titre de la table ; y 226–306 table 4 lignes jours ⇄ heures (toucher = bascule)
#include "ui_internal.h"
#include "ui_widgets.h"
#include <stdio.h>
#include <string.h>

#define ROWS 4
#define ROW_PITCH 18
#define HUD_ROWS 5

static lv_obj_t* lbl_temp;
static lv_obj_t* lbl_cond;
static lv_obj_t* img_cond;
static lv_obj_t* lbl_hilo;
static UiCompass compass;
static UiRadar radar;
static lv_obj_t* hud_key[HUD_ROWS];
static lv_obj_t* hud_val[HUD_ROWS];
static lv_obj_t* lbl_title;
static lv_obj_t* box_daily;
static lv_obj_t* box_hourly;
static lv_obj_t* d_day[ROWS];  static lv_obj_t* d_icon[ROWS];  static lv_obj_t* d_pop[ROWS];  static lv_obj_t* d_high[ROWS];  static lv_obj_t* d_low[ROWS];
static lv_obj_t* h_hour[ROWS]; static lv_obj_t* h_icon[ROWS];  static lv_obj_t* h_pop[ROWS];  static lv_obj_t* h_temp[ROWS];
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

static lv_obj_t* fixed_label(lv_obj_t* parent, const lv_font_t* font, uint32_t colour, int x, int y, int w, int h, lv_text_align_t align, lv_label_long_mode_t mode) {
  lv_obj_t* l = ui_label(parent, font, colour, "");
  lv_obj_set_pos(l, x, y);
  lv_obj_set_size(l, w, h);
  lv_obj_set_style_text_align(l, align, 0);
  lv_label_set_long_mode(l, mode);
  return l;
}

static lv_obj_t* create_box(lv_obj_t* tile) {
  lv_obj_t* b = ui_box(tile, 228, 80);
  lv_obj_set_pos(b, 6, 226);
  lv_obj_set_style_pad_top(b, 3, LV_PART_MAIN);
  lv_obj_set_style_pad_bottom(b, 3, LV_PART_MAIN);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, box_click, LV_EVENT_CLICKED, NULL);
  return b;
}

void ui_home_create(lv_obj_t* tile) {
  const LocalizedStrings* s = get_strings(cfg.language);
  lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(tile, background_click, LV_EVENT_CLICKED, NULL);

  // Bloc gauche
  lbl_temp = fixed_label(tile, ui_font_42(), UI_COL_ACCENT, 6, 24, 130, 42, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
  lv_label_set_text(lbl_temp, s->temp_placeholder);
  img_cond = lv_img_create(tile);
  lv_img_set_src(img_cond, ui_icon(-1, false));
  lv_obj_set_pos(img_cond, 6, 70);
  lbl_cond = fixed_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, 30, 68, 106, 28, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_WRAP);
  lbl_hilo = fixed_label(tile, ui_font_12(), UI_COL_TEXT, 6, 96, 130, 14, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);

  // Compas (droite)
  ui_compass_create(compass, tile, 92);
  lv_obj_set_pos(compass.root, 142, 22);

  // Radar (gauche) et colonne d'indicateurs (droite)
  ui_radar_create(radar, tile, 96);
  lv_obj_set_pos(radar.root, 6, 110);
  for (int i = 0; i < HUD_ROWS; i++) {
    int y = 116 + i * 18;
    hud_key[i] = fixed_label(tile, ui_font_12(), UI_COL_TEXT_DIM, 108, y, 36, 14, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    lv_label_set_text(hud_key[i], s->hud[i]);
    hud_val[i] = fixed_label(tile, ui_font_12(), UI_COL_TEXT, 146, y, 90, 14, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    lv_label_set_text(hud_val[i], "--");
  }

  // Table du bas
  lbl_title = fixed_label(tile, ui_font_12(), UI_COL_TEXT_SOFT, 8, 210, 226, 14, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
  lv_label_set_text(lbl_title, s->seven_day_forecast);

  box_daily = create_box(tile);
  for (int i = 0; i < ROWS; i++) {
    int y = i * ROW_PITCH;
    d_day[i]  = fixed_label(box_daily, ui_font_14(), UI_COL_TEXT, 0, y, 52, 16, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    d_icon[i] = lv_img_create(box_daily);
    lv_img_set_src(d_icon[i], ui_icon(-1, false));
    lv_obj_set_pos(d_icon[i], 56, y - 2);
    lv_obj_add_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    d_pop[i]  = fixed_label(box_daily, ui_font_14(), UI_COL_TEXT_DIM, 82, y, 40, 16, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    d_high[i] = fixed_label(box_daily, ui_font_14(), UI_COL_TEXT, 170, y, 46, 16, LV_TEXT_ALIGN_RIGHT, LV_LABEL_LONG_CLIP);
    d_low[i]  = fixed_label(box_daily, ui_font_14(), UI_COL_TEXT_DIM, 124, y, 44, 16, LV_TEXT_ALIGN_RIGHT, LV_LABEL_LONG_CLIP);
  }
  box_hourly = create_box(tile);
  for (int i = 0; i < ROWS; i++) {
    int y = i * ROW_PITCH;
    h_hour[i] = fixed_label(box_hourly, ui_font_14(), UI_COL_TEXT, 0, y, 52, 16, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    h_icon[i] = lv_img_create(box_hourly);
    lv_img_set_src(h_icon[i], ui_icon(-1, false));
    lv_obj_set_pos(h_icon[i], 56, y - 2);
    lv_obj_add_flag(h_icon[i], LV_OBJ_FLAG_HIDDEN);
    h_pop[i]  = fixed_label(box_hourly, ui_font_14(), UI_COL_TEXT_DIM, 82, y, 40, 16, LV_TEXT_ALIGN_LEFT, LV_LABEL_LONG_CLIP);
    h_temp[i] = fixed_label(box_hourly, ui_font_14(), UI_COL_TEXT, 170, y, 46, 16, LV_TEXT_ALIGN_RIGHT, LV_LABEL_LONG_CLIP);
  }
  lv_obj_add_flag(box_hourly, LV_OBJ_FLAG_HIDDEN);
  showing_hourly = false;
}

static const char* tendency_sign(PressureTendency t) {
  switch (t) { case TEND_RISING: return "+"; case TEND_FALLING: return "-"; case TEND_STEADY: return "="; default: return ""; }
}

void ui_home_refresh(const WeatherData& d) {
  char a[32], b[32];
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);

  ui_temp_text(a, sizeof a, d.current.temp, true);
  lv_label_set_text(lbl_temp, a);
  lv_label_set_text(lbl_cond, d.current.condition[0] ? d.current.condition : (d.daily[0].text[0] ? d.daily[0].text : ""));
  ui_temp_text(a, sizeof a, d.today.high, false);
  ui_temp_text(b, sizeof b, d.today.low, false);
  lv_label_set_text_fmt(lbl_hilo, "%s / %s", a, b);

  bool night_now = (d.current.iconCode >= 30 && d.current.iconCode <= 39) || ui_is_night_at(now);
  lv_img_set_src(img_cond, ui_icon(d.current.iconCode >= 0 ? d.current.iconCode : d.daily[0].iconCode, night_now));
  ui_compass_set(compass, d.current.bearing, d.current.windDir, d.current.windKmh, d.current.gustKmh);
  ui_radar_set(radar, d, (lt.tm_year > 100) ? lt.tm_hour : -1);

  // Indicateurs : RES, HUM, UV, BAR, SOL
  float feels = WD_NA;
  if (!wd_isna(d.current.humidex)) feels = d.current.humidex;
  else if (!wd_isna(d.current.windChill) && !wd_isna(d.current.temp) && d.current.temp <= 5.0f) feels = d.current.windChill;
  ui_temp_text(a, sizeof a, feels, true);
  lv_label_set_text(hud_val[0], a);
  if (d.current.humidity >= 0) snprintf(a, sizeof a, "%d %%", d.current.humidity); else snprintf(a, sizeof a, "--");
  lv_label_set_text(hud_val[1], a);
  if (d.today.uvIndex >= 0) snprintf(a, sizeof a, "%d %s", d.today.uvIndex, d.today.uvCategory); else snprintf(a, sizeof a, "--");
  lv_label_set_text(hud_val[2], a);
  if (!wd_isna(d.current.pressureKpa)) snprintf(a, sizeof a, "%.1f %s", (double)d.current.pressureKpa, tendency_sign(d.current.tendency)); else snprintf(a, sizeof a, "--");
  lv_label_set_text(hud_val[3], a);
  ui_clock_text(a, sizeof a, d.sun.sunriseUtc);
  ui_clock_text(b, sizeof b, d.sun.sunsetUtc);
  lv_label_set_text_fmt(hud_val[4], "%s %s", a, b);

  for (int i = 0; i < ROWS; i++) {
    if (i < d.dailyCount) {
      const WeatherDay& day = d.daily[i];
      lv_label_set_text(d_day[i], ui_weekday(day.dayOffset));
      if (day.pop >= 0) lv_label_set_text_fmt(d_pop[i], "%d%%", day.pop); else lv_label_set_text(d_pop[i], "");
      ui_temp_text(a, sizeof a, day.high, false); lv_label_set_text(d_high[i], a);
      ui_temp_text(a, sizeof a, day.low, false);  lv_label_set_text(d_low[i], a);
      lv_img_set_src(d_icon[i], ui_icon(day.iconCode, day.iconIsNight));
      lv_obj_clear_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(d_day[i], ""); lv_label_set_text(d_pop[i], ""); lv_label_set_text(d_high[i], ""); lv_label_set_text(d_low[i], "");
      lv_obj_add_flag(d_icon[i], LV_OBJ_FLAG_HIDDEN);
    }
  }
  for (int i = 0; i < ROWS; i++) {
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
