#include "ui_widgets.h"
#include "ui_internal.h"
#include <math.h>
#include <stdio.h>

static const float DEG = 3.14159265f / 180.0f;

// Point sur un cercle de centre (cx, cy), angle en degrés depuis le haut, sens horaire.
static void polar(int cx, int cy, int r, float deg, lv_point_precise_t& out) {
  out.x = (lv_value_precise_t)(cx + r * sinf(deg * DEG) + 0.5f);
  out.y = (lv_value_precise_t)(cy - r * cosf(deg * DEG) + 0.5f);
}

static lv_obj_t* square(lv_obj_t* parent, int size) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, size, size);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static lv_obj_t* ring(lv_obj_t* parent, int size, int width, uint32_t colour) {
  lv_obj_t* a = lv_arc_create(parent);
  lv_obj_set_size(a, size, size);
  lv_obj_center(a);
  lv_arc_set_rotation(a, 270);
  lv_arc_set_bg_angles(a, 0, 360);
  lv_arc_set_value(a, 0);
  lv_obj_remove_style(a, NULL, LV_PART_KNOB);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_color(a, lv_color_hex(colour), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_style_pad_all(a, 0, LV_PART_MAIN);
  lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
  return a;
}

static lv_obj_t* line(lv_obj_t* parent, lv_point_precise_t* pts, int width, uint32_t colour) {
  lv_obj_t* l = lv_line_create(parent);
  lv_line_set_points(l, pts, 2);
  lv_obj_set_style_line_width(l, width, 0);
  lv_obj_set_style_line_color(l, lv_color_hex(colour), 0);
  lv_obj_set_style_line_rounded(l, false, 0);
  lv_obj_set_pos(l, 0, 0);
  return l;
}

// ---------------------------------------------------------------- compas
void ui_compass_create(UiCompass& c, lv_obj_t* parent, int size) {
  const LocalizedStrings* s = get_strings(cfg.language);
  c.size = size;
  c.root = square(parent, size);
  int cx = size / 2, cy = size / 2, r = size / 2 - 2;
  ring(c.root, size - 2, 2, UI_COL_BORDER);
  // Graduations principales (4 traits) et lettres
  static lv_point_precise_t ticks[4][2];
  for (int i = 0; i < 4; i++) {
    polar(cx, cy, r - 1, i * 90.0f, ticks[i][0]);
    polar(cx, cy, r - 6, i * 90.0f, ticks[i][1]);
    line(c.root, ticks[i], 2, UI_COL_TEXT_SOFT);
    lv_obj_t* l = ui_label(c.root, ui_font_12(), UI_COL_TEXT_DIM, s->compass[i]);
    lv_point_precise_t p; polar(cx, cy, r - 13, i * 90.0f, p);
    lv_obj_set_pos(l, (int)p.x - 4, (int)p.y - 7);
  }
  // Aiguille
  c.pts[0].x = cx; c.pts[0].y = cy; c.pts[1].x = cx; c.pts[1].y = cy - (r - 8);
  c.needle = line(c.root, c.pts, 3, UI_COL_ACCENT);
  // Vitesse au centre, unité et provenance sous le centre
  c.lbl_speed = ui_label(c.root, ui_font_16(), UI_COL_TEXT, "--");
  lv_obj_set_size(c.lbl_speed, size, 20);
  lv_obj_set_style_text_align(c.lbl_speed, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(c.lbl_speed, 0, cy - 12);
  c.lbl_unit = ui_label(c.root, ui_font_12(), UI_COL_TEXT_DIM, "");
  lv_obj_set_size(c.lbl_unit, size, 13);
  lv_obj_set_style_text_align(c.lbl_unit, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(c.lbl_unit, 0, cy + 6);
  c.lbl_from = nullptr;
  lv_obj_move_foreground(c.lbl_speed);
}

void ui_compass_set(UiCompass& c, int bearing, const char* from_text, int kmh, int gust_kmh) {
  int cx = c.size / 2, cy = c.size / 2, r = c.size / 2 - 2;
  char buf[24];
  if (bearing >= 0) {
    // Le vent va à l'opposé de sa provenance : l'aiguille pointe où il souffle.
    float to = (float)((bearing + 180) % 360);
    polar(cx, cy, r - 8, to, c.pts[1]);
    polar(cx, cy, 10, to + 180.0f, c.pts[0]);
    lv_line_set_points(c.needle, c.pts, 2);
    lv_obj_clear_flag(c.needle, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(c.needle, LV_OBJ_FLAG_HIDDEN);
  }
  if (kmh >= 0) snprintf(buf, sizeof buf, "%d", ui_wind_value(kmh)); else snprintf(buf, sizeof buf, "--");
  lv_label_set_text(c.lbl_speed, buf);
  if (kmh >= 0 && gust_kmh > kmh) snprintf(buf, sizeof buf, "%s %d", from_text && *from_text ? from_text : "", ui_wind_value(gust_kmh));
  else snprintf(buf, sizeof buf, "%s %s", from_text && *from_text ? from_text : "", ui_wind_unit());
  lv_label_set_text(c.lbl_unit, buf);
}

// ---------------------------------------------------------------- radar 24 h
static void sweep_anim(void* obj, int32_t v) {
  UiRadar* r = (UiRadar*)obj;
  r->sweep_angle = v;
  int cx = r->size / 2, cy = r->size / 2;
  r->sweep_pts[0].x = cx; r->sweep_pts[0].y = cy;
  polar(cx, cy, r->size / 2 - 10, (float)v, r->sweep_pts[1]);
  lv_line_set_points(r->sweep, r->sweep_pts, 2);
}

void ui_radar_create(UiRadar& r, lv_obj_t* parent, int size) {
  r.size = size;
  r.root = square(parent, size);
  int cx = size / 2, cy = size / 2;
  // Anneau de secteurs : 24 arcs de 15°, 0 h en haut
  for (int i = 0; i < 24; i++) {
    lv_obj_t* a = lv_arc_create(r.root);
    lv_obj_set_size(a, size - 2, size - 2);
    lv_obj_center(a);
    lv_arc_set_rotation(a, 270 + i * 15);
    lv_arc_set_bg_angles(a, 0, 13);
    lv_arc_set_value(a, 0);
    lv_obj_remove_style(a, NULL, LV_PART_KNOB);
    lv_obj_set_style_arc_width(a, 9, LV_PART_MAIN);
    lv_obj_set_style_arc_color(a, lv_color_hex(UI_COL_BOX_DARK), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_pad_all(a, 0, LV_PART_MAIN);
    lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
    r.sector[i] = a;
  }
  ring(r.root, size - 24, 1, UI_COL_BORDER);           // cercle intérieur
  // Repère de l'heure courante (trait radial) et balayage
  r.marker_pts[0].x = cx; r.marker_pts[0].y = cy; r.marker_pts[1].x = cx; r.marker_pts[1].y = 2;
  r.marker = line(r.root, r.marker_pts, 2, UI_COL_TEXT);
  r.sweep_angle = 0;
  r.sweep_pts[0].x = cx; r.sweep_pts[0].y = cy; r.sweep_pts[1].x = cx; r.sweep_pts[1].y = 12;
  r.sweep = line(r.root, r.sweep_pts, 2, UI_COL_OK);
  lv_obj_set_style_line_opa(r.sweep, LV_OPA_70, 0);
  r.lbl_centre = ui_label(r.root, ui_font_12(), UI_COL_TEXT_DIM, "24 h");
  lv_obj_set_size(r.lbl_centre, size, 13);
  lv_obj_set_style_text_align(r.lbl_centre, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(r.lbl_centre, 0, cy - 6);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, &r);
  lv_anim_set_exec_cb(&a, sweep_anim);
  lv_anim_set_values(&a, 0, 359);
  lv_anim_set_duration(&a, 4000);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
}

static uint32_t pop_colour(int pop) {
  if (pop < 0)  return UI_COL_BOX_DARK;
  if (pop < 20) return 0x3d4a33;
  if (pop < 50) return 0x7c8a55;
  if (pop < 80) return UI_COL_ACCENT;
  return UI_COL_ALERT_RED;
}

void ui_radar_set(UiRadar& r, const WeatherData& d, int current_local_hour) {
  for (int i = 0; i < 24; i++) lv_obj_set_style_arc_color(r.sector[i], lv_color_hex(UI_COL_BOX_DARK), LV_PART_MAIN);
  for (int i = 0; i < d.hourlyCount && i < 24; i++) {
    struct tm lt;
    time_t t = d.hourly[i].timeUtc;
    localtime_r(&t, &lt);
    int h = lt.tm_hour;
    if (h < 0 || h > 23) continue;
    lv_obj_set_style_arc_color(r.sector[h], lv_color_hex(pop_colour(d.hourly[i].pop)), LV_PART_MAIN);
  }
  int cx = r.size / 2, cy = r.size / 2;
  if (current_local_hour >= 0 && current_local_hour <= 23) {
    float deg = current_local_hour * 15.0f;
    polar(cx, cy, r.size / 2 - 2, deg, r.marker_pts[1]);
    polar(cx, cy, r.size / 2 - 13, deg, r.marker_pts[0]);
    lv_line_set_points(r.marker, r.marker_pts, 2);
    lv_obj_clear_flag(r.marker, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(r.marker, LV_OBJ_FLAG_HIDDEN);
  }
}
