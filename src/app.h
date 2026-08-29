#pragma once
// Services offerts par main.cpp à l'interface (src/ui/*). L'interface ne parle
// jamais directement au réseau, à NVS ni au matériel.
#include "app_config.h"
#include "weather_data.h"
#include "ec/ec_client.h"

extern AppConfig cfg;
extern WeatherData wx;

void app_refresh_weather();                                   // télécharge puis ui_refresh
int  app_search_sites(const char* q, EcSite* out, int max);  // recherche ECCC (bloquant)
void app_apply_timezone();                                    // configTzTime selon cfg.tz_index
void app_backlight(uint32_t value);                           // 0–255
void app_night_check();                                       // réévalue le mode nuit maintenant
bool app_night_active();
void app_reset_wifi();                                        // efface les identifiants et redémarre
void app_rebuild_ui();                                        // langue changée : tout reconstruire
void app_apply_rotation();                                    // cfg.rotate_180 → écran (le tactile suit)
