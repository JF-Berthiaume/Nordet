// Page Conditions : liste clé → valeur des observations de la station
// (site, station, observation, condition, pression, point de rosée, humidité,
// vent, normales, UV, soleil, mise à jour).
//
// Budget vertical (tuile 240 × 320, contenu entre UI_CONTENT_Y = 24 et 306) :
//   titre        police 12 : y 24 → 37 (13 px)
//   marge                   : 3 px
//   colonne      y 40, h 266 : 40 → 306 (= UI_DOTS_Y - 2)
//   contenu de la colonne   : 12 lignes × 20 px + 11 interlignes × 2 px = 262 px ≤ 266 (4 px libres, aucun défilement requis)
//   dans une ligne (20 px)  : étiquettes police 12 à y 3 → 16 (13 px)
// Budget horizontal (colonne : 240 - 2 × 10 px de marge = 220 px) :
//   clé   x 0,   largeur 96  (0 → 96)
//   vide             4 px    (96 → 100)
//   valeur x 100, largeur 120 (100 → 220)
#include "ui_internal.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define DETAILS_ROWS   13
#define DETAILS_ROW_H  20
#define DETAILS_KEY_W  96
#define DETAILS_VAL_X  100
#define DETAILS_VAL_W  120
#define DETAILS_LBL_Y  3      // (20 - 13) / 2, centre les étiquettes dans la ligne

enum DetailsRow {
  ROW_SITE = 0, ROW_STATION, ROW_OBSERVED, ROW_CONDITION, ROW_PRESSURE, ROW_DEWPOINT,
  ROW_HUMIDITY, ROW_WIND, ROW_NORMALS, ROW_UV, ROW_AQHI, ROW_SUN, ROW_UPDATED
};

static lv_obj_t* column = nullptr;
static lv_obj_t* row_key[DETAILS_ROWS];
static lv_obj_t* row_value[DETAILS_ROWS];

// Étiquette d'une ligne : largeur fixe, texte coupé (jamais de débordement).
static lv_obj_t* row_label(lv_obj_t* row, uint32_t colour, int x, int w, const char* text) {
  lv_obj_t* l = ui_label(row, ui_font_12(), colour, text);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  lv_obj_set_width(l, w);
  lv_obj_set_pos(l, x, DETAILS_LBL_Y);
  return l;
}

static void create_row(int i, const char* key) {
  lv_obj_t* row = lv_obj_create(column);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_PCT(100), DETAILS_ROW_H);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);
  row_key[i]   = row_label(row, UI_COL_TEXT_DIM, 0, DETAILS_KEY_W, key);
  row_value[i] = row_label(row, UI_COL_TEXT, DETAILS_VAL_X, DETAILS_VAL_W, "--");
}

static bool page_built = false;
static lv_obj_t* page_tile = nullptr;

void ui_details_destroy() {
  if (!page_built) return;
  lv_obj_clean(page_tile);
  page_built = false;
}

void ui_details_create(lv_obj_t* tile) {
  page_tile = tile;
  page_built = true;
  const LocalizedStrings* s = get_strings(cfg.language);
  ui_page_title(tile, s->page_details);
  column = ui_scroll_column(tile, 40, 266);

  const char* keys[DETAILS_ROWS] = {
    s->site, s->station, s->observed, s->condition, s->pressure, s->dewpoint,
    s->humidity, s->wind, s->normals, s->uv, s->aqhi, s->sun, s->updated
  };
  for (int i = 0; i < DETAILS_ROWS; i++) create_row(i, keys[i]);
}

// Heure locale, ou "--" si l'horodatage est absent.
static void clock_or_dash(char* out, size_t n, time_t utc) {
  if (utc <= 0) { snprintf(out, n, "--"); return; }
  ui_clock_text(out, n, utc);
}

static void set_value(int i, const char* text) {
  lv_label_set_text(row_value[i], (text && text[0]) ? text : "--");
}

void ui_details_refresh(const WeatherData& d) {
  if (!page_built) return;
  const LocalizedStrings* s = get_strings(cfg.language);
  char v[96], a[24], b[24];

  // 1. Site : « Montréal (qc-147) »
  if (d.meta.siteName[0] && d.meta.siteId[0]) snprintf(v, sizeof v, "%s (%s)", d.meta.siteName, d.meta.siteId);
  else if (d.meta.siteName[0])                snprintf(v, sizeof v, "%s", d.meta.siteName);
  else                                        snprintf(v, sizeof v, "%s", d.meta.siteId);
  set_value(ROW_SITE, v);

  // 2. Station
  set_value(ROW_STATION, d.current.station);

  // 3. Heure d'observation
  clock_or_dash(v, sizeof v, d.current.obsTimeUtc);
  set_value(ROW_OBSERVED, v);

  // 4. Condition
  set_value(ROW_CONDITION, d.current.condition);

  // 5. Pression + tendance
  if (wd_isna(d.current.pressureKpa)) snprintf(v, sizeof v, "--");
  else {
    const char* t = ui_tendency_text(d.current.tendency);
    if (t[0]) snprintf(v, sizeof v, "%.1f kPa %s", (double)d.current.pressureKpa, t);
    else      snprintf(v, sizeof v, "%.1f kPa", (double)d.current.pressureKpa);
  }
  set_value(ROW_PRESSURE, v);

  // 6. Point de rosée
  ui_temp_text(v, sizeof v, d.current.dewpoint, true);
  set_value(ROW_DEWPOINT, v);

  // 7. Humidité
  if (d.current.humidity >= 0) snprintf(v, sizeof v, "%d %%", d.current.humidity);
  else                         snprintf(v, sizeof v, "--");
  set_value(ROW_HUMIDITY, v);

  // 8. Vent : « ONO 25 km/h raf. 40 »
  if (d.current.windKmh < 0) snprintf(v, sizeof v, "--");
  else {
    if (d.current.windDir[0]) snprintf(a, sizeof a, "%s %d", d.current.windDir, ui_wind_value(d.current.windKmh));
    else                      snprintf(a, sizeof a, "%d", ui_wind_value(d.current.windKmh));
    if (d.current.gustKmh > d.current.windKmh) snprintf(v, sizeof v, "%s %s %d %s", a, s->gusts, ui_wind_value(d.current.gustKmh), ui_wind_unit());
    else                                       snprintf(v, sizeof v, "%s %s", a, ui_wind_unit());
  }
  set_value(ROW_WIND, v);

  // 9. Normales saisonnières : « 24° / 13° »
  if (wd_isna(d.today.normalHigh) && wd_isna(d.today.normalLow)) snprintf(v, sizeof v, "--");
  else {
    ui_temp_text(a, sizeof a, d.today.normalHigh, false);
    ui_temp_text(b, sizeof b, d.today.normalLow, false);
    snprintf(v, sizeof v, "%s / %s", a, b);
  }
  set_value(ROW_NORMALS, v);

  // 10. UV du jour : « 6 élevé »
  if (d.today.uvIndex < 0)        snprintf(v, sizeof v, "--");
  else if (d.today.uvCategory[0]) snprintf(v, sizeof v, "%d %s", d.today.uvIndex, d.today.uvCategory);
  else                            snprintf(v, sizeof v, "%d", d.today.uvIndex);
  set_value(ROW_UV, v);

  // 11. Lever - coucher
  if (d.sun.sunriseUtc <= 0 && d.sun.sunsetUtc <= 0) snprintf(v, sizeof v, "--");
  else {
    ui_clock_text(a, sizeof a, d.sun.sunriseUtc);
    ui_clock_text(b, sizeof b, d.sun.sunsetUtc);
    snprintf(v, sizeof v, "%s - %s", a, b);
  }
  set_value(ROW_SUN, v);

  // 12. Dernière mise à jour ECCC
  clock_or_dash(v, sizeof v, d.meta.lastUpdatedUtc);
  set_value(ROW_UPDATED, v);

  // 13. Cote air santé (prévision ECCC pour l'heure courante, station choisie)
  ui_aqhi_text(v, sizeof v, d.aqhi);
  set_value(ROW_AQHI, v);
}
