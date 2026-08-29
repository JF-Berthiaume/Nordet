// Page Alertes : une carte par alerte ECCC (type, description, expiration),
// colorée selon le niveau (jaune / orange / rouge / gris), ou « Aucune alerte ».
//
// Budget vertical (tuile 240 × 320, contenu utile y 24–306) :
//   titre     y 24–37   police 12 = 13 px
//   colonne   y 40–306  ui_scroll_column(40, 266), défilante, pad 10 à gauche/droite, pad_row 2
//   carte     largeur 220, hauteur au contenu :
//             pad 6 + type 13 + 2 + description 13 × n + 2 + expiration 13 + pad 6 = 42 + 13 n
//             n = lignes de la description (largeur 200, police 12 : ~30 caractères par ligne,
//             160 caractères max → n ≤ 6) : 55 px (1 ligne) à 120 px (6 lignes).
//   3 cartes (max WD_ALERT_MAX) à 120 px + 2 × 2 = 364 > 266 : la colonne défile ;
//   la colonne étant bornée à 266 px, rien ne dépasse y = 306.
//
// Exception documentée au contrat (§5 des règles) : refresh() vide la colonne
// (lv_obj_clean) et recrée son contenu, car le nombre d'alertes varie (0–3) et
// change rarement. Le titre et la colonne, eux, ne sont créés qu'une fois.
#include "ui_internal.h"
#include <stdio.h>
#include <string.h>

#define CARD_W        220               // largeur d'une carte (colonne 240 - 2 × 10 de pad)
#define CARD_INNER_W  (CARD_W - 12)     // largeur intérieure (pad_all 6 de ui_box)
#define DESC_W        200               // largeur de la description (retour à la ligne)
#define CARD_TEXT_DARK 0x202020         // texte foncé sur fond jaune

static lv_obj_t* lbl_title = nullptr;
static lv_obj_t* column = nullptr;

// Étiquette d'une ligne de carte : largeur fixe, texte coupé.
static lv_obj_t* card_line(lv_obj_t* card, uint32_t colour, const char* text) {
  lv_obj_t* l = ui_label(card, ui_font_12(), colour, text);
  lv_obj_set_width(l, CARD_INNER_W);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  return l;
}

static void create_card(const WeatherAlert& a) {
  const LocalizedStrings* s = get_strings(cfg.language);
  uint32_t text_colour = a.colour == ALERT_YELLOW ? CARD_TEXT_DARK : 0xFFFFFF;

  lv_obj_t* b = ui_box(column, CARD_W, LV_SIZE_CONTENT);
  lv_obj_set_height(b, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(b, lv_color_hex(ui_alert_colour(a.colour)), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(b, lv_color_hex(ui_alert_colour(a.colour)), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(b, 2, LV_PART_MAIN);

  if (a.type[0] != '\0') card_line(b, text_colour, a.type);

  lv_obj_t* desc = ui_label(b, ui_font_12(), text_colour, a.description[0] != '\0' ? a.description : "--");
  lv_obj_set_width(desc, DESC_W);
  lv_label_set_long_mode(desc, LV_LABEL_LONG_WRAP);

  if (a.expiryUtc > 0) {
    char clock[16], line[48];
    ui_clock_text(clock, sizeof clock, a.expiryUtc);
    snprintf(line, sizeof line, "%s %s", s->until, clock);
    card_line(b, text_colour, line);
  }
}

static void create_no_alerts() {
  const LocalizedStrings* s = get_strings(cfg.language);
  lv_obj_t* l = ui_label(column, ui_font_14(), UI_COL_TEXT_SOFT, s->no_alerts);
  lv_obj_set_width(l, LV_PCT(100));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
}

// Reconstruit le contenu de la colonne à partir des alertes de d.
static void rebuild(const WeatherData& d) {
  lv_obj_clean(column);
  if (d.alertCount <= 0) { create_no_alerts(); return; }
  int n = d.alertCount < WD_ALERT_MAX ? d.alertCount : WD_ALERT_MAX;
  for (int i = 0; i < n; i++) create_card(d.alerts[i]);
}

static bool page_built = false;
static lv_obj_t* page_tile = nullptr;

void ui_alerts_destroy() {
  if (!page_built) return;
  lv_obj_clean(page_tile);
  page_built = false;
}

void ui_alerts_create(lv_obj_t* tile) {
  page_tile = tile;
  page_built = true;
  const LocalizedStrings* s = get_strings(cfg.language);
  lbl_title = ui_page_title(tile, s->page_alerts);
  column = ui_scroll_column(tile, 40, UI_DOTS_Y - 2 - 40);   // 40–306 : 266 px
  create_no_alerts();
}

void ui_alerts_refresh(const WeatherData& d) {
  if (!page_built) return;
  if (!column) return;
  rebuild(d);
}
