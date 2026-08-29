#pragma once
#include <stdint.h>
#include "i18n/translations.h"

#define TZ_DEFAULT_INDEX 2   // Est (Montréal), choix de J-F

struct TimeZoneEntry { const char* label; const char* posix; };
struct AqhiStation { const char* label; const char* id; };   // stations de cote air santé (ECCC aqhi-stations)
extern const AqhiStation AQHI_STATIONS[];
extern const int AQHI_STATION_COUNT;
extern const char* const AQHI_OPTIONS;      // menu déroulant, '\n'
extern const uint16_t AUTO_CYCLE_SECONDS[]; // 0 = arrêt
extern const uint8_t  REFRESH_MINUTES[];
// Fuseaux canadiens, dans l'ordre du menu déroulant.
extern const TimeZoneEntry TZ_TABLE[];
extern const int TZ_COUNT;
// Options du menu déroulant, séparées par '\n'.
extern const char* const TZ_OPTIONS;

struct AppConfig {
  bool     use_fahrenheit   = false;
  bool     use_24_hour      = false;
  bool     use_night_mode   = false;
  uint8_t  night_start_hour = 22;
  uint8_t  night_end_hour   = 6;
  uint8_t  night_brightness = 0;      // 0 = écran éteint la nuit (comportement d'origine)
  uint32_t brightness       = 255;
  Language language         = LANG_EN;
  uint8_t  tz_index         = TZ_DEFAULT_INDEX;
  char     site_id[16]      = "";     // identifiant ECCC, ex. "qc-147"
  char     site_name[48]    = "";
  char     legacy_location[64] = "";  // ancien réglage Open-Meteo (« Ville, Province »), pour migration
  uint8_t  default_page     = 0;      // 0 accueil … 4 alertes
  uint8_t  auto_cycle_idx   = 0;      // index dans AUTO_CYCLE_SECONDS
  uint8_t  refresh_idx      = 1;      // index dans REFRESH_MINUTES (10 min)
  bool     wind_mph         = false;
  bool     rotate_180       = false;
  uint8_t  aqhi_station     = 0;      // index dans AQHI_STATIONS (0 = aucune)
};

void config_load(AppConfig& c);
void config_save(const AppConfig& c);
