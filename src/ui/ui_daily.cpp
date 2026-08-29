// Page 7 jours : une boîte par jour (jour · icône · POP · max / min, puis
// texte abrégé · quantité de précipitations) ; toucher une boîte ouvre le
// texte complet ECCC de la période dans une boîte de message.
//
// Budget vertical (tuile 240 × 320, contenu de UI_CONTENT_Y = 24 à UI_DOTS_Y - 2 = 306) :
//   titre         : y 24 → 37  (police 12 = 13 px)
//   boîte i (0–6) : y 40 + i*38, hauteur 36 → 40–76, 78–114, 116–152, 154–190,
//                   192–228, 230–266, 268–304 ; la dernière finit à 304 ≤ 306.
//   dans la boîte (marge 4 → zone utile 212 × 28 ; y compté depuis la marge) :
//     ligne 1 : y 0  → jour / max / min police 14 (18 px, finit à 4+18 = 22 dans la boîte),
//                      icône 20 × 20 (finit à 4+20 = 24)
//     ligne 2 : y 18 → police 12 (13 px), finit à 4+18+13 = 35 ≤ 36 : sous la zone utile
//                      mais encore dans la boîte (LVGL découpe aux bords de l'objet).
//   colonnes (x depuis la marge, zone utile 0–212) :
//     jour 0–62 · icône 66–86 · POP 92–128 · min 116–162 (droite, décalage -50) · max 166–212
//     texte 0–140 · quantité 152–212
//   POP (gauche) et min (droite) partagent 116–128 : « 100% » (≈ 31 px) et « -12°C »
//   (≈ 37 px) laissent encore ~2 px entre eux dans le pire cas.
#include "ui_internal.h"
#include <stdio.h>

#define DAILY_ROW_H     36
#define DAILY_ROW_PITCH 38
#define DAILY_ROW_Y0    40
#define DAILY_LINE1_H   18      // police 14
#define DAILY_LINE2_Y   18
#define DAILY_LINE2_H   13      // police 12

static lv_obj_t* row_box[WD_DAILY_MAX];
static lv_obj_t* lbl_day[WD_DAILY_MAX];
static lv_obj_t* img_icon[WD_DAILY_MAX];
static lv_obj_t* lbl_pop[WD_DAILY_MAX];
static lv_obj_t* lbl_high[WD_DAILY_MAX];
static lv_obj_t* lbl_low[WD_DAILY_MAX];
static lv_obj_t* lbl_text[WD_DAILY_MAX];
static lv_obj_t* lbl_amount[WD_DAILY_MAX];
static lv_obj_t* mbox = nullptr;      // boîte de message ouverte (une seule à la fois)

// Étiquette à taille fixe, texte découpé (jamais de débordement).
static lv_obj_t* cell(lv_obj_t* box, const lv_font_t* font, uint32_t colour, int w, int h, lv_text_align_t align) {
  lv_obj_t* l = ui_label(box, font, colour, "");
  lv_obj_set_size(l, w, h);
  lv_obj_set_style_text_align(l, align, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  return l;
}

static void mbox_deleted(lv_event_t*) { mbox = nullptr; }

// Toucher une boîte : texte complet de la période dans une boîte de message.
static void row_click(lv_event_t* e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i < 0 || i >= wx.dailyCount || mbox) return;
  const WeatherDay& day = wx.daily[i];
  const char* body = day.summary[0] ? day.summary : (day.text[0] ? day.text : "--");

  mbox = lv_msgbox_create(lv_scr_act());
  lv_obj_t* title = lv_msgbox_add_title(mbox, ui_weekday(day.dayOffset));
  lv_obj_set_style_text_font(title, ui_font_16(), 0);
  lv_obj_t* text = lv_msgbox_add_text(mbox, body);
  lv_obj_set_style_text_font(text, ui_font_12(), 0);
  lv_msgbox_add_close_button(mbox);
  lv_obj_set_width(mbox, 230);
  lv_obj_set_style_max_height(mbox, UI_H - 16, 0);   // garde-fou : reste dans l'écran et défile
  lv_obj_center(mbox);
  lv_obj_add_event_cb(mbox, mbox_deleted, LV_EVENT_DELETE, NULL);
}

static bool page_built = false;
static lv_obj_t* page_tile = nullptr;

void ui_daily_destroy() {
  if (!page_built) return;
  lv_obj_clean(page_tile);
  page_built = false;
}

void ui_daily_create(lv_obj_t* tile) {
  page_tile = tile;
  page_built = true;
  const LocalizedStrings* s = get_strings(cfg.language);
  mbox = nullptr;
  ui_page_title(tile, s->page_daily);

  for (int i = 0; i < WD_DAILY_MAX; i++) {
    lv_obj_t* b = ui_box(tile, 220, DAILY_ROW_H);
    lv_obj_set_pos(b, 10, DAILY_ROW_Y0 + i * DAILY_ROW_PITCH);
    lv_obj_set_style_pad_all(b, 4, LV_PART_MAIN);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(b, row_click, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    row_box[i] = b;

    // Ligne 1 : jour · icône · POP · min · max
    lbl_day[i] = cell(b, ui_font_14(), UI_COL_TEXT, 62, DAILY_LINE1_H, LV_TEXT_ALIGN_LEFT);
    lv_obj_set_pos(lbl_day[i], 0, 0);

    img_icon[i] = lv_img_create(b);
    lv_img_set_src(img_icon[i], ui_icon(-1, false));
    lv_obj_set_pos(img_icon[i], 66, 0);
    lv_obj_add_flag(img_icon[i], LV_OBJ_FLAG_HIDDEN);

    lbl_pop[i] = cell(b, ui_font_12(), UI_COL_TEXT_DIM, 36, DAILY_LINE2_H, LV_TEXT_ALIGN_LEFT);
    lv_obj_set_pos(lbl_pop[i], 92, 0);

    lbl_high[i] = cell(b, ui_font_14(), UI_COL_TEXT, 46, DAILY_LINE1_H, LV_TEXT_ALIGN_RIGHT);
    lv_obj_align(lbl_high[i], LV_ALIGN_TOP_RIGHT, 0, 0);

    lbl_low[i] = cell(b, ui_font_14(), UI_COL_TEXT_DIM, 46, DAILY_LINE1_H, LV_TEXT_ALIGN_RIGHT);
    lv_obj_align(lbl_low[i], LV_ALIGN_TOP_RIGHT, -50, 0);

    // Ligne 2 : texte abrégé · quantité
    lbl_text[i] = cell(b, ui_font_12(), UI_COL_TEXT_SOFT, 140, DAILY_LINE2_H, LV_TEXT_ALIGN_LEFT);
    lv_obj_set_pos(lbl_text[i], 0, DAILY_LINE2_Y);

    lbl_amount[i] = cell(b, ui_font_12(), UI_COL_TEXT, 60, DAILY_LINE2_H, LV_TEXT_ALIGN_RIGHT);
    lv_obj_align(lbl_amount[i], LV_ALIGN_TOP_RIGHT, 0, DAILY_LINE2_Y);

    lv_obj_add_flag(b, LV_OBJ_FLAG_HIDDEN);
  }
}

void ui_daily_refresh(const WeatherData& d) {
  if (!page_built) return;
  char a[16];
  for (int i = 0; i < WD_DAILY_MAX; i++) {
    if (i >= d.dailyCount) { lv_obj_add_flag(row_box[i], LV_OBJ_FLAG_HIDDEN); continue; }
    const WeatherDay& day = d.daily[i];

    lv_label_set_text(lbl_day[i], ui_weekday(day.dayOffset));
    if (day.iconCode >= 0) {
      lv_img_set_src(img_icon[i], ui_icon(day.iconCode, day.iconIsNight));
      lv_obj_clear_flag(img_icon[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(img_icon[i], LV_OBJ_FLAG_HIDDEN);
    }
    if (day.pop >= 0) snprintf(a, sizeof a, "%d%%", day.pop); else a[0] = '\0';
    lv_label_set_text(lbl_pop[i], a);
    ui_temp_text(a, sizeof a, day.high, true); lv_label_set_text(lbl_high[i], a);
    ui_temp_text(a, sizeof a, day.low, true);  lv_label_set_text(lbl_low[i], a);
    lv_label_set_text(lbl_text[i], day.text);
    lv_label_set_text(lbl_amount[i], day.precipAmount);

    lv_obj_clear_flag(row_box[i], LV_OBJ_FLAG_HIDDEN);
  }
}
