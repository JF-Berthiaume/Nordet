#include "app_config.h"
#include <Preferences.h>

const TimeZoneEntry TZ_TABLE[] = {
  { "NST (St. John's)", "NST3:30NDT,M3.2.0,M11.1.0" },
  { "AST (Halifax)",    "AST4ADT,M3.2.0,M11.1.0" },
  { "EST (Montréal)",   "EST5EDT,M3.2.0,M11.1.0" },
  { "CST (Winnipeg)",   "CST6CDT,M3.2.0,M11.1.0" },
  { "CST (Regina)",     "CST6" },
  { "MST (Calgary)",    "MST7MDT,M3.2.0,M11.1.0" },
  { "PST (Vancouver)",  "PST8PDT,M3.2.0,M11.1.0" },
};
const int TZ_COUNT = sizeof(TZ_TABLE) / sizeof(TZ_TABLE[0]);
const char* const TZ_OPTIONS =
  "NST (St. John's)\nAST (Halifax)\nEST (Montréal)\nCST (Winnipeg)\nCST (Regina)\nMST (Calgary)\nPST (Vancouver)";

const AqhiStation AQHI_STATIONS[] = {
  { "--", "" }, { "Gatineau", "EGLTT" }, { "Montréal", "EHHUN" }, { "Québec", "EHTWR" },
};
const int AQHI_STATION_COUNT = sizeof(AQHI_STATIONS) / sizeof(AQHI_STATIONS[0]);
const char* const AQHI_OPTIONS = "--\nGatineau\nMontréal\nQuébec";
const uint16_t AUTO_CYCLE_SECONDS[] = { 0, 10, 20, 30, 60 };
const uint8_t  REFRESH_MINUTES[]    = { 5, 10, 15, 30 };

static const char* NS = "weather";   // même espace de noms que l'Aura d'origine : les réglages existants survivent

void config_load(AppConfig& c) {
  Preferences p;
  p.begin(NS, true);
  c.use_fahrenheit   = p.getBool("useFahrenheit", false);
  c.use_24_hour      = p.getBool("use24Hour", false);
  c.use_night_mode   = p.getBool("useNightMode", false);
  c.night_start_hour = (uint8_t)p.getUChar("nightStart", 22);
  c.night_end_hour   = (uint8_t)p.getUChar("nightEnd", 6);
  c.night_brightness = (uint8_t)p.getUChar("nightBright", 0);
  c.brightness       = p.getUInt("brightness", 255);
  c.language         = (Language)p.getUInt("language", LANG_EN);
  c.tz_index         = (uint8_t)p.getUChar("tzIdx", TZ_DEFAULT_INDEX);
  if (p.isKey("siteId"))   p.getString("siteId", c.site_id, sizeof c.site_id);
  if (p.isKey("siteName")) p.getString("siteName", c.site_name, sizeof c.site_name);
  if (p.isKey("location")) p.getString("location", c.legacy_location, sizeof c.legacy_location);
  c.default_page   = (uint8_t)p.getUChar("defPage", 0);
  c.auto_cycle_idx = (uint8_t)p.getUChar("autoCycle", 0);
  c.refresh_idx    = (uint8_t)p.getUChar("refreshIdx", 1);
  c.wind_mph       = p.getBool("windMph", false);
  c.rotate_180     = p.getBool("rotate180", false);
  c.aqhi_station   = (uint8_t)p.getUChar("aqhiSt", 0);
  p.end();
  if (c.default_page > 4)   c.default_page = 0;
  if (c.auto_cycle_idx > 4) c.auto_cycle_idx = 0;
  if (c.refresh_idx > 3)    c.refresh_idx = 1;
  if (c.aqhi_station >= AQHI_STATION_COUNT) c.aqhi_station = 0;
  if (c.night_start_hour > 23) c.night_start_hour = 22;
  if (c.night_end_hour > 23)   c.night_end_hour = 6;
  if (c.tz_index >= TZ_COUNT)  c.tz_index = TZ_DEFAULT_INDEX;
  if (c.language > LANG_IT)    c.language = LANG_EN;
}

void config_save(const AppConfig& c) {
  Preferences p;
  p.begin(NS, false);
  p.putBool("useFahrenheit", c.use_fahrenheit);
  p.putBool("use24Hour", c.use_24_hour);
  p.putBool("useNightMode", c.use_night_mode);
  p.putUChar("nightStart", c.night_start_hour);
  p.putUChar("nightEnd", c.night_end_hour);
  p.putUChar("nightBright", c.night_brightness);
  p.putUInt("brightness", c.brightness);
  p.putUInt("language", (uint32_t)c.language);
  p.putUChar("tzIdx", c.tz_index);
  p.putString("siteId", c.site_id);
  p.putString("siteName", c.site_name);
  p.putUChar("defPage", c.default_page);
  p.putUChar("autoCycle", c.auto_cycle_idx);
  p.putUChar("refreshIdx", c.refresh_idx);
  p.putBool("windMph", c.wind_mph);
  p.putBool("rotate180", c.rotate_180);
  p.putUChar("aqhiSt", c.aqhi_station);
  p.end();
}
