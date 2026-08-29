// Page 24 heures : liste défilante de 24 lignes
// heure · icône · température · POP · vent. Les lignes de nuit ont un fond
// plus sombre (UI_COL_BOX_DARK), celles de jour sont transparentes.
//
// Budget vertical (tuile 240 × 320, contenu de UI_CONTENT_Y = 24 à UI_DOTS_Y - 2 = 306) :
//   titre (police 12, 13 px)          : y 24 → 37
//   colonne défilante                 : y 40 → 306 (hauteur 266 = HOURLY_COL_H)
//   contenu de la colonne             : 24 lignes × 24 px + 23 × 2 px d'écart = 622 px,
//                                       défile à l'intérieur des 266 px
// Ligne (24 px de haut, largeur = largeur de contenu de la colonne = 240 - 2 × 10 = 220) :
//   heure       police 14 (18 px) : x 0,   l 46,  y 3 → 21
//   icône       20 × 20           : x 52,          y 2 → 22
//   température police 14 (18 px) : x 80,  l 46,  y 3 → 21
//   POP         police 12 (13 px) : x 130, l 36,  y 5 → 18
//   vent        police 12 (13 px) : x 170, l 50,  y 5 → 18   (170 + 50 = 220 : bord droit)
#include "ui_internal.h"
#include <stdio.h>
#include <string.h>

#define HOURLY_COL_Y    40
#define HOURLY_COL_H    (UI_DOTS_Y - 2 - HOURLY_COL_Y)   // 266 px
#define HOURLY_ROW_H    24
#define HOURLY_FONT14_H 18
#define HOURLY_FONT12_H 13

static lv_obj_t* column = nullptr;
static lv_obj_t* rows[WD_HOURLY_MAX];
static lv_obj_t* lbl_hour[WD_HOURLY_MAX];
static lv_obj_t* img_icon[WD_HOURLY_MAX];
static lv_obj_t* lbl_temp[WD_HOURLY_MAX];
static lv_obj_t* lbl_pop[WD_HOURLY_MAX];
static lv_obj_t* lbl_wind[WD_HOURLY_MAX];

// Étiquette à largeur et hauteur fixes, tronquée : rien ne déborde de sa case.
static lv_obj_t* cell_label(lv_obj_t* row, const lv_font_t* font, uint32_t colour, int x, int y, int w, int h) {
  lv_obj_t* l = ui_label(row, font, colour, "");
  lv_obj_set_pos(l, x, y);
  lv_obj_set_size(l, w, h);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  return l;
}

static void create_row(int i) {
  lv_obj_t* r = lv_obj_create(column);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), HOURLY_ROW_H);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scrollbar_mode(r, LV_SCROLLBAR_MODE_OFF);
  // Fond : couleur et coins fixés une fois ; refresh ne joue que sur l'opacité.
  lv_obj_set_style_bg_color(r, lv_color_hex(UI_COL_BOX_DARK), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(r, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(r, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
  rows[i] = r;

  lbl_hour[i] = cell_label(r, ui_font_14(), UI_COL_TEXT, 0, 3, 46, HOURLY_FONT14_H);

  img_icon[i] = lv_img_create(r);
  lv_img_set_src(img_icon[i], ui_icon(-1, false));
  lv_obj_set_pos(img_icon[i], 52, 2);

  lbl_temp[i] = cell_label(r, ui_font_14(), UI_COL_TEXT, 80, 3, 46, HOURLY_FONT14_H);
  lbl_pop[i]  = cell_label(r, ui_font_12(), UI_COL_TEXT_DIM, 130, 5, 36, HOURLY_FONT12_H);
  lbl_wind[i] = cell_label(r, ui_font_12(), UI_COL_TEXT_DIM, 170, 5, 50, HOURLY_FONT12_H);

  lv_obj_add_flag(r, LV_OBJ_FLAG_HIDDEN);
}

static bool page_built = false;
static lv_obj_t* page_tile = nullptr;

void ui_hourly_destroy() {
  if (!page_built) return;
  lv_obj_clean(page_tile);
  page_built = false;
}

void ui_hourly_create(lv_obj_t* tile) {
  page_tile = tile;
  page_built = true;
  const LocalizedStrings* s = get_strings(cfg.language);
  ui_page_title(tile, s->page_hourly);
  column = ui_scroll_column(tile, HOURLY_COL_Y, HOURLY_COL_H);
  for (int i = 0; i < WD_HOURLY_MAX; i++) create_row(i);
}

void ui_hourly_refresh(const WeatherData& d) {
  if (!page_built) return;
  char a[32];
  int count = d.hourlyCount;
  if (count < 0) count = 0;
  if (count > WD_HOURLY_MAX) count = WD_HOURLY_MAX;

  for (int i = 0; i < WD_HOURLY_MAX; i++) {
    if (i >= count) { lv_obj_add_flag(rows[i], LV_OBJ_FLAG_HIDDEN); continue; }
    const WeatherHour& h = d.hourly[i];
    bool night = ui_is_night_at(h.timeUtc);

    ui_hour_text(a, sizeof a, h.timeUtc);
    lv_label_set_text(lbl_hour[i], a);

    lv_img_set_src(img_icon[i], ui_icon(h.iconCode, night));

    ui_temp_text(a, sizeof a, h.temp, true);
    lv_label_set_text(lbl_temp[i], a);

    if (h.pop >= 0) snprintf(a, sizeof a, "%d%%", h.pop); else a[0] = '\0';
    lv_label_set_text(lbl_pop[i], a);

    if (h.windKmh < 0) a[0] = '\0';
    else if (h.windDir[0] != '\0') snprintf(a, sizeof a, "%s %d", h.windDir, ui_wind_value(h.windKmh));
    else snprintf(a, sizeof a, "%d", ui_wind_value(h.windKmh));
    lv_label_set_text(lbl_wind[i], a);

    lv_obj_set_style_bg_opa(rows[i], night ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(rows[i], LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_scroll_to_y(column, 0, LV_ANIM_OFF);
}
