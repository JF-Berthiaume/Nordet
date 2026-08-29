// Dialogue Ville : champ + clavier, recherche ECCC, liste des sites, sauvegarde.
#include "ui_internal.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t* win = nullptr;
static lv_obj_t* textarea;
static lv_obj_t* results_dd;
static lv_obj_t* btn_save;
static EcSite sites[EC_SEARCH_MAX];
static int site_count = 0;
static char dd_opts[EC_SEARCH_MAX * 100];

static void populate() {
  dd_opts[0] = '\0';
  for (int i = 0; i < site_count; i++) {
    char line[100];
    if (sites[i].region[0]) snprintf(line, sizeof line, "%s, %s\n", sites[i].name, sites[i].region);
    else snprintf(line, sizeof line, "%s\n", sites[i].name);
    strncat(dd_opts, line, sizeof dd_opts - strlen(dd_opts) - 1);
  }
  if (site_count > 0) {
    lv_dropdown_set_options_static(results_dd, dd_opts);
    lv_obj_add_flag(results_dd, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(btn_save, lv_palette_main(LV_PALETTE_GREEN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_flag(btn_save, LV_OBJ_FLAG_CLICKABLE);
  } else {
    lv_dropdown_set_options(results_dd, "");
  }
}

static void search(const char* q) {
  int n = app_search_sites(q, sites, EC_SEARCH_MAX);
  site_count = n < 0 ? 0 : n;
  populate();
}

static void ta_click(lv_event_t* e) {
  lv_obj_t* kb = ui_keyboard();
  lv_keyboard_set_textarea(kb, (lv_obj_t*)lv_event_get_target(e));
  lv_obj_move_foreground(kb);
  lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
}

static void kb_done(lv_event_t* e) {
  lv_obj_t* kb = (lv_obj_t*)lv_event_get_target(e);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  if (lv_event_get_code(e) == LV_EVENT_READY && win) {
    const char* q = lv_textarea_get_text(textarea);
    if (q && *q) search(q);
  }
}

static void on_save(lv_event_t*) {
  uint16_t idx = lv_dropdown_get_selected(results_dd);
  if (idx >= site_count) return;
  snprintf(cfg.site_id, sizeof cfg.site_id, "%s", sites[idx].id);
  snprintf(cfg.site_name, sizeof cfg.site_name, "%s", sites[idx].name);
  config_save(cfg);
  lv_obj_del(win);
  win = nullptr;
  app_refresh_weather();
}

static void on_cancel(lv_event_t*) {
  lv_obj_add_flag(ui_keyboard(), LV_OBJ_FLAG_HIDDEN);
  lv_obj_del(win);
  win = nullptr;
}

void ui_location_open() {
  if (win) return;
  const LocalizedStrings* s = get_strings(cfg.language);
  lv_obj_t* kb = ui_keyboard();
  lv_obj_add_event_cb(kb, kb_done, LV_EVENT_READY, NULL);
  lv_obj_add_event_cb(kb, kb_done, LV_EVENT_CANCEL, NULL);

  win = lv_win_create(lv_scr_act());
  lv_obj_set_size(win, UI_W, UI_H);
  lv_obj_set_pos(win, 0, 0);
  lv_obj_set_style_height(lv_win_get_header(win), 30, 0);
  lv_obj_t* title = lv_win_add_title(win, s->change_location);
  lv_obj_set_style_text_font(title, ui_font_16(), 0);
  lv_obj_set_style_margin_left(title, 10, 0);
  lv_obj_t* cont = lv_win_get_content(win);

  lv_obj_t* lbl = lv_label_create(cont);
  lv_label_set_text(lbl, s->city);
  lv_obj_set_style_text_font(lbl, ui_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 5, 10);

  textarea = lv_textarea_create(cont);
  lv_textarea_set_one_line(textarea, true);
  lv_textarea_set_placeholder_text(textarea, s->city_placeholder);
  lv_obj_set_width(textarea, 165);
  lv_obj_align_to(textarea, lbl, LV_ALIGN_OUT_RIGHT_MID, 5, 0);
  lv_obj_add_event_cb(textarea, ta_click, LV_EVENT_CLICKED, NULL);

  lv_obj_t* lbl2 = lv_label_create(cont);
  lv_label_set_text(lbl2, s->search_results);
  lv_obj_set_style_text_font(lbl2, ui_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_align(lbl2, LV_ALIGN_TOP_LEFT, 5, 50);

  results_dd = lv_dropdown_create(cont);
  lv_obj_set_width(results_dd, 205);
  lv_obj_align(results_dd, LV_ALIGN_TOP_LEFT, 5, 70);
  lv_obj_set_style_text_font(results_dd, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(results_dd, ui_font_12(), LV_PART_SELECTED | LV_STATE_DEFAULT);
  lv_obj_t* list = lv_dropdown_get_list(results_dd);
  lv_obj_set_style_text_font(list, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_max_height(list, 150, 0);
  lv_dropdown_set_options(results_dd, "");
  lv_obj_clear_flag(results_dd, LV_OBJ_FLAG_CLICKABLE);
  site_count = 0;

  btn_save = lv_btn_create(cont);
  lv_obj_set_size(btn_save, 80, 40);
  lv_obj_align(btn_save, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
  lv_obj_add_event_cb(btn_save, on_save, LV_EVENT_CLICKED, NULL);
  lv_obj_set_style_bg_color(btn_save, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_clear_flag(btn_save, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t* l_save = lv_label_create(btn_save);
  lv_label_set_text(l_save, s->save);
  lv_obj_set_style_text_font(l_save, ui_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(l_save);

  lv_obj_t* btn_cancel = lv_btn_create(cont);
  lv_obj_set_size(btn_cancel, 80, 40);
  lv_obj_align_to(btn_cancel, btn_save, LV_ALIGN_OUT_LEFT_MID, -5, 0);
  lv_obj_add_event_cb(btn_cancel, on_cancel, LV_EVENT_CLICKED, NULL);
  lv_obj_t* l_cancel = lv_label_create(btn_cancel);
  lv_label_set_text(l_cancel, s->cancel);
  lv_obj_set_style_text_font(l_cancel, ui_font_14(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(l_cancel);
}
