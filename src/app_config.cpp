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
  p.end();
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
  p.end();
}
