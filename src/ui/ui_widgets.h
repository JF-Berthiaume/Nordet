#pragma once
// Instruments « tactiques » : compas des vents et radar 24 h. Chaque instrument
// est un conteneur carré transparent ; l'appelant le positionne.
#include <lvgl.h>
#include "weather_data.h"

struct UiCompass {
  lv_obj_t* root;
  lv_obj_t* needle;
  lv_obj_t* lbl_speed;
  lv_obj_t* lbl_unit;
  lv_obj_t* lbl_from;
  int size;
  lv_point_precise_t pts[2];
};
// Cadran de `size` px (≥ 80). Lettres N/E/S/O traduites.
void ui_compass_create(UiCompass& c, lv_obj_t* parent, int size);
// bearing = d'où vient le vent (degrés, -1 inconnu) ; l'aiguille pointe où il va.
void ui_compass_set(UiCompass& c, int bearing, const char* from_text, int kmh, int gust_kmh);

struct UiRadar {
  lv_obj_t* root;
  lv_obj_t* sector[24];
  lv_obj_t* sweep;
  lv_obj_t* marker;
  lv_obj_t* lbl_centre;
  int size;
  lv_point_precise_t sweep_pts[2];
  lv_point_precise_t marker_pts[2];
  int32_t sweep_angle;
};
// Cadran horaire de `size` px : 24 secteurs (0 h en haut, 12 h en bas) colorés
// selon la probabilité de précipitations de l'heure ; balayage animé ; repère de l'heure courante.
void ui_radar_create(UiRadar& r, lv_obj_t* parent, int size);
void ui_radar_set(UiRadar& r, const WeatherData& d, int current_local_hour);
