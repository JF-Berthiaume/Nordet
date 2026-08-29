// Fenêtre Réglages : colonne flex défilante ; chaque réglage modifie cfg
// immédiatement, la sauvegarde NVS se fait à la fermeture.
#include "ui_internal.h"
#include "ui.h"
#include <stdio.h>

static lv_obj_t* win = nullptr;
static lv_obj_t* unit_switch;
static lv_obj_t* clock_24hr_switch;
static lv_obj_t* night_mode_switch;
static lv_obj_t* language_dropdown;
static lv_obj_t* tz_dropdown;
static lv_obj_t* night_start_dd;
static lv_obj_t* night_end_dd;
static lv_obj_t* btn_close;
static lv_obj_t* lbl_site;
static lv_obj_t* page_dd;
static lv_obj_t* cycle_dd;
static lv_obj_t* refresh_dd;
static lv_obj_t* wind_switch;
static lv_obj_t* rotate_switch;
static lv_obj_t* aqhi_dd;

static const char* HOUR_OPTIONS =
  "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";

static void on_change(lv_event_t* e);

static lv_obj_t* row(lv_obj_t* parent, const char* text) {
  lv_obj_t* r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 6, 0);
  if (text && *text) {
    lv_obj_t* l = lv_label_create(r);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  }
  return r;
}

static lv_obj_t* make_switch(lv_obj_t* r, bool on) {
  lv_obj_t* sw = lv_switch_create(r);
  if (on) lv_obj_add_state(sw, LV_STATE_CHECKED); else lv_obj_remove_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, on_change, LV_EVENT_VALUE_CHANGED, NULL);
  return sw;
}

static lv_obj_t* make_dropdown(lv_obj_t* r, const char* options, uint16_t selected, int width) {
  lv_obj_t* dd = lv_dropdown_create(r);
  lv_dropdown_set_options(dd, options);
  lv_dropdown_set_selected(dd, selected);
  lv_obj_set_width(dd, width);
  lv_obj_set_style_text_font(dd, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(dd, ui_font_12(), LV_PART_SELECTED | LV_STATE_DEFAULT);
  lv_obj_t* list = lv_dropdown_get_list(dd);
  lv_obj_set_style_text_font(list, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_max_height(list, 140, 0);      // la liste reste dans l'écran et défile
  lv_obj_add_event_cb(dd, on_change, LV_EVENT_VALUE_CHANGED, NULL);
  return dd;
}

static lv_obj_t* make_button(lv_obj_t* r, const char* text, int w, lv_event_cb_t cb, uint32_t colour) {
  lv_obj_t* b = lv_btn_create(r);
  lv_obj_set_size(b, w, 34);
  if (colour) {
    lv_obj_set_style_bg_color(b, lv_color_hex(colour), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(b, lv_color_darken(lv_color_hex(colour), 40), LV_PART_MAIN | LV_STATE_PRESSED);
  }
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_center(l);
  return b;
}

static void close_and_save() {
  config_save(cfg);
  lv_obj_t* kb = ui_keyboard();
  lv_keyboard_set_textarea(kb, nullptr);
  lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
  lv_obj_del(win);
  win = nullptr;
  lbl_site = nullptr;
}

static void on_close(lv_event_t*) {
  close_and_save();
  app_night_check();
  ui_refresh(wx);      // unités et format d'heure
}

static void on_location(lv_event_t*) { ui_location_open(); }

static void on_reset_wifi(lv_event_t*) {
  const LocalizedStrings* s = get_strings(cfg.language);
  lv_obj_t* mbox = lv_msgbox_create(lv_scr_act());
  lv_obj_t* title = lv_msgbox_add_title(mbox, s->reset);
  lv_obj_set_style_text_font(title, ui_font_16(), 0);
  lv_obj_t* text = lv_msgbox_add_text(mbox, s->reset_confirmation);
  lv_obj_set_style_text_font(text, ui_font_12(), 0);
  lv_msgbox_add_close_button(mbox);
  lv_obj_t* btn_no = lv_msgbox_add_footer_button(mbox, s->cancel);
  lv_obj_set_style_text_font(btn_no, ui_font_12(), 0);
  lv_obj_t* btn_yes = lv_msgbox_add_footer_button(mbox, s->reset);
  lv_obj_set_style_text_font(btn_yes, ui_font_12(), 0);
  lv_obj_set_style_bg_color(btn_yes, lv_palette_main(LV_PALETTE_RED), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(btn_yes, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_width(mbox, 230);
  lv_obj_center(mbox);
  lv_obj_add_event_cb(btn_yes, [](lv_event_t*) { app_reset_wifi(); }, LV_EVENT_CLICKED, NULL);
  lv_obj_add_event_cb(btn_no, [](lv_event_t* e) { lv_obj_del((lv_obj_t*)lv_event_get_user_data(e)); }, LV_EVENT_CLICKED, mbox);
}

static void on_change(lv_event_t* e) {
  lv_obj_t* tgt = (lv_obj_t*)lv_event_get_target(e);
  if (tgt == unit_switch)       cfg.use_fahrenheit = lv_obj_has_state(unit_switch, LV_STATE_CHECKED);
  if (tgt == clock_24hr_switch) cfg.use_24_hour = lv_obj_has_state(clock_24hr_switch, LV_STATE_CHECKED);
  if (tgt == night_mode_switch) cfg.use_night_mode = lv_obj_has_state(night_mode_switch, LV_STATE_CHECKED);
  if (tgt == night_start_dd)    cfg.night_start_hour = (uint8_t)lv_dropdown_get_selected(night_start_dd);
  if (tgt == night_end_dd)      cfg.night_end_hour = (uint8_t)lv_dropdown_get_selected(night_end_dd);
  if (tgt == page_dd)        cfg.default_page = (uint8_t)lv_dropdown_get_selected(page_dd);
  if (tgt == cycle_dd)     { cfg.auto_cycle_idx = (uint8_t)lv_dropdown_get_selected(cycle_dd); ui_apply_auto_cycle(); }
  if (tgt == refresh_dd)     cfg.refresh_idx = (uint8_t)lv_dropdown_get_selected(refresh_dd);
  if (tgt == wind_switch)    cfg.wind_mph = lv_obj_has_state(wind_switch, LV_STATE_CHECKED);
  if (tgt == rotate_switch) { cfg.rotate_180 = lv_obj_has_state(rotate_switch, LV_STATE_CHECKED); app_apply_rotation(); }
  if (tgt == aqhi_dd)        cfg.aqhi_station = (uint8_t)lv_dropdown_get_selected(aqhi_dd);
  if (tgt == tz_dropdown) {
    cfg.tz_index = (uint8_t)lv_dropdown_get_selected(tz_dropdown);
    app_apply_timezone();
  }
  if (tgt == language_dropdown) {
    cfg.language = (Language)lv_dropdown_get_selected(language_dropdown);
    close_and_save();
    app_rebuild_ui();
  }
}

void ui_settings_open() {
  if (win) return;
  const LocalizedStrings* s = get_strings(cfg.language);
  ui_keyboard();

  win = lv_win_create(lv_scr_act());
  lv_obj_set_size(win, UI_W, UI_H);
  lv_obj_set_pos(win, 0, 0);
  lv_obj_set_style_height(lv_win_get_header(win), 30, 0);
  lv_obj_t* title = lv_win_add_title(win, s->aura_settings);
  lv_obj_set_style_text_font(title, ui_font_16(), 0);
  lv_obj_set_style_margin_left(title, 10, 0);

  lv_obj_t* cont = lv_win_get_content(win);
  lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(cont, 8, 0);
  lv_obj_set_scroll_dir(cont, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(cont, LV_SCROLLBAR_MODE_AUTO);

  lv_obj_t* r = row(cont, s->brightness);
  lv_obj_t* slider = lv_slider_create(r);
  lv_slider_set_range(slider, 1, 255);
  lv_slider_set_value(slider, cfg.brightness, LV_ANIM_OFF);
  lv_obj_set_width(slider, 110);
  lv_obj_add_event_cb(slider, [](lv_event_t* e) {
    cfg.brightness = lv_slider_get_value((lv_obj_t*)lv_event_get_target(e));
    app_backlight(cfg.brightness);
  }, LV_EVENT_VALUE_CHANGED, NULL);

  r = row(cont, s->use_night_mode);
  night_mode_switch = make_switch(r, cfg.use_night_mode);

  r = row(cont, s->night_start);
  night_start_dd = make_dropdown(r, HOUR_OPTIONS, cfg.night_start_hour, 58);
  lv_obj_t* l_end = lv_label_create(r);
  lv_label_set_text(l_end, s->night_end);
  lv_obj_set_style_text_font(l_end, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  night_end_dd = make_dropdown(r, HOUR_OPTIONS, cfg.night_end_hour, 58);

  r = row(cont, s->night_brightness);
  lv_obj_t* nslider = lv_slider_create(r);
  lv_slider_set_range(nslider, 0, 80);
  lv_slider_set_value(nslider, cfg.night_brightness, LV_ANIM_OFF);
  lv_obj_set_width(nslider, 90);
  lv_obj_add_event_cb(nslider, [](lv_event_t* e) {
    cfg.night_brightness = (uint8_t)lv_slider_get_value((lv_obj_t*)lv_event_get_target(e));
    if (app_night_active()) app_backlight(cfg.night_brightness);
  }, LV_EVENT_VALUE_CHANGED, NULL);

  r = row(cont, s->use_fahrenheit);
  unit_switch = make_switch(r, cfg.use_fahrenheit);
  lv_obj_t* l24 = lv_label_create(r);
  lv_label_set_text(l24, s->use_24hr);
  lv_obj_set_style_text_font(l24, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  clock_24hr_switch = make_switch(r, cfg.use_24_hour);

  r = row(cont, s->timezone);
  tz_dropdown = make_dropdown(r, TZ_OPTIONS, cfg.tz_index, 130);

  r = row(cont, s->language_label);
  language_dropdown = make_dropdown(r, "English\nEspañol\nDeutsch\nFrançais\nTürkçe\nSvenska\nItaliano", cfg.language, 120);

  // Pages et cadence
  char pages[160];
  snprintf(pages, sizeof pages, "%s\n%s\n%s\n%s\n%s", s->page_home, s->page_hourly, s->page_daily, s->page_details, s->page_alerts);
  r = row(cont, s->set_default_page);
  page_dd = make_dropdown(r, pages, cfg.default_page, 120);

  char cycles[64];
  snprintf(cycles, sizeof cycles, "%s\n10 s\n20 s\n30 s\n60 s", s->off);
  r = row(cont, s->set_auto_cycle);
  cycle_dd = make_dropdown(r, cycles, cfg.auto_cycle_idx, 80);

  r = row(cont, s->set_refresh);
  refresh_dd = make_dropdown(r, "5 min\n10 min\n15 min\n30 min", cfg.refresh_idx, 80);

  r = row(cont, s->set_wind_mph);
  wind_switch = make_switch(r, cfg.wind_mph);
  lv_obj_t* l_rot = lv_label_create(r);
  lv_label_set_text(l_rot, s->set_rotate);
  lv_obj_set_style_text_font(l_rot, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  rotate_switch = make_switch(r, cfg.rotate_180);

  r = row(cont, s->aqhi);
  aqhi_dd = make_dropdown(r, AQHI_OPTIONS, cfg.aqhi_station, 100);

  r = row(cont, s->location);
  lbl_site = lv_label_create(r);
  lv_label_set_text(lbl_site, cfg.site_name[0] ? cfg.site_name : "--");
  lv_obj_set_style_text_font(lbl_site, ui_font_12(), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_width(lbl_site, 150);
  lv_label_set_long_mode(lbl_site, LV_LABEL_LONG_DOT);

  r = row(cont, "");
  make_button(r, s->location_btn, 68, on_location, 0);
  make_button(r, s->reset_wifi, 68, on_reset_wifi, 0xd8323c);
  btn_close = make_button(r, s->close, 60, on_close, 0);
}
