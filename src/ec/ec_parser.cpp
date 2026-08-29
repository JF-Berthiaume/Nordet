#include "ec_parser.h"
#include "format.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

const char* ec_lang_key(Language lang) { return lang == LANG_FR ? "fr" : "en"; }

static void cpy(char* dst, size_t n, const char* src) { snprintf(dst, n, "%s", src ? src : ""); }

static const char* sval(JsonVariantConst v) {
  const char* s = v.as<const char*>();
  return s ? s : "";
}

// Nombre JSON ou chaîne numérique ("6") → float ; WD_NA sinon.
static float fval(JsonVariantConst v) {
  if (v.isNull()) return WD_NA;
  if (v.is<float>()) return v.as<float>();
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    if (!s || !*s) return WD_NA;
    char* end;
    float f = strtof(s, &end);
    return end == s ? WD_NA : f;
  }
  return WD_NA;
}

static int ival(JsonVariantConst v) {
  float f = fval(v);
  return wd_isna(f) ? -1 : (int)lroundf(f);
}

static PressureTendency tendency_of(const char* s) {
  if (strstr(s, "hausse") || strstr(s, "rising"))  return TEND_RISING;
  if (strstr(s, "baisse") || strstr(s, "falling")) return TEND_FALLING;
  if (strstr(s, "station") || strstr(s, "steady")) return TEND_STEADY;
  return TEND_UNKNOWN;
}

static AlertColour colour_of(const char* s) {
  if (strstr(s, "red") || strstr(s, "rouge"))   return ALERT_RED;
  if (strstr(s, "orange"))                       return ALERT_ORANGE;
  if (strstr(s, "yellow") || strstr(s, "jaune")) return ALERT_YELLOW;
  if (strstr(s, "grey") || strstr(s, "gray") || strstr(s, "gris")) return ALERT_GREY;
  return ALERT_NONE;
}

void ec_build_filter(JsonDocument& f, Language lang) {
  const char* L = ec_lang_key(lang);
  f.clear();
  JsonObject p = f["properties"].to<JsonObject>();
  p["identifier"] = true;
  p["lastUpdated"] = true;
  p["name"][L] = true;
  p["region"][L] = true;

  JsonObject cc = p["currentConditions"].to<JsonObject>();
  cc["condition"][L] = true;
  cc["iconCode"]["value"] = true;
  cc["timestamp"][L] = true;
  cc["station"]["value"][L] = true;
  static const char* const cc_vals[] = { "temperature", "dewpoint", "relativeHumidity", "pressure", "windChill", "humidex" };
  for (const char* k : cc_vals) cc[k]["value"][L] = true;
  cc["pressure"]["tendency"][L] = true;
  static const char* const wind_vals[] = { "speed", "gust", "direction", "bearing" };
  for (const char* k : wind_vals) cc["wind"][k]["value"][L] = true;

  JsonObject fg = p["forecastGroup"].to<JsonObject>();
  JsonObject rn = fg["regionalNormals"]["temperature"][0].to<JsonObject>();
  rn["class"][L] = true;
  rn["value"][L] = true;
  JsonObject fc = fg["forecasts"][0].to<JsonObject>();
  fc["period"]["textForecastName"][L] = true;
  JsonObject t0 = fc["temperatures"]["temperature"][0].to<JsonObject>();
  t0["class"][L] = true;
  t0["value"][L] = true;
  fc["abbreviatedForecast"]["icon"]["value"] = true;
  fc["abbreviatedForecast"]["pop"]["value"][L] = true;
  fc["abbreviatedForecast"]["textSummary"][L] = true;
  fc["textSummary"][L] = true;
  fc["uv"]["index"][L] = true;
  fc["uv"]["category"][L] = true;
  fc["precipitation"]["accumulation"]["amount"]["value"][L] = true;
  fc["precipitation"]["accumulation"]["amount"]["units"][L] = true;
  JsonObject w0 = fc["winds"]["periods"][0].to<JsonObject>();
  w0["speed"]["value"][L] = true;
  w0["gust"]["value"][L] = true;

  JsonObject h = p["hourlyForecastGroup"]["hourlyForecasts"][0].to<JsonObject>();
  h["timestamp"] = true;
  h["condition"][L] = true;
  h["iconCode"]["value"] = true;
  static const char* const h_vals[] = { "temperature", "lop", "humidex", "windChill" };
  for (const char* k : h_vals) h[k]["value"][L] = true;
  static const char* const hw_vals[] = { "speed", "gust", "direction" };
  for (const char* k : hw_vals) h["wind"][k]["value"][L] = true;

  JsonObject w = p["warnings"][0].to<JsonObject>();
  w["type"][L] = true;
  w["description"][L] = true;
  w["alertColourLevel"][L] = true;
  w["expiryTime"][L] = true;

  p["riseSet"]["sunrise"][L] = true;
  p["riseSet"]["sunset"][L] = true;
}

static void parse_current(JsonObjectConst cc, const char* L, WeatherData& d) {
  WeatherCurrent& c = d.current;
  cpy(c.condition, sizeof c.condition, sval(cc["condition"][L]));
  c.iconCode   = ival(cc["iconCode"]["value"]);
  c.temp       = fval(cc["temperature"]["value"][L]);
  c.dewpoint   = fval(cc["dewpoint"]["value"][L]);
  c.humidity   = ival(cc["relativeHumidity"]["value"][L]);
  c.windKmh    = ival(cc["wind"]["speed"]["value"][L]);
  c.gustKmh    = ival(cc["wind"]["gust"]["value"][L]);
  cpy(c.windDir, sizeof c.windDir, sval(cc["wind"]["direction"]["value"][L]));
  c.bearing    = ival(cc["wind"]["bearing"]["value"][L]);
  c.pressureKpa = fval(cc["pressure"]["value"][L]);
  c.tendency   = tendency_of(sval(cc["pressure"]["tendency"][L]));
  c.windChill  = fval(cc["windChill"]["value"][L]);
  c.humidex    = fval(cc["humidex"]["value"][L]);
  cpy(c.station, sizeof c.station, sval(cc["station"]["value"][L]));
  c.obsTimeUtc = parse_iso8601_utc(sval(cc["timestamp"][L]));
}

static float temp_of_class(JsonObjectConst f, const char* cls, const char* L) {
  for (JsonObjectConst t : f["temperatures"]["temperature"].as<JsonArrayConst>()) {
    if (strcmp(sval(t["class"][L]), cls) == 0) return fval(t["value"][L]);
  }
  return WD_NA;
}

static int pop_of(JsonObjectConst f, const char* L) {
  int p = ival(f["abbreviatedForecast"]["pop"]["value"][L]);
  if (p < 0) p = ec_pop_from_text(sval(f["textSummary"][L]));
  return p;
}

// Les 12 périodes jour/nuit d'ECCC deviennent des journées : une période de
// jour ouvre une ligne (max, icône, texte) et la nuit qui suit donne le min.
// Émission du soir : la liste commence par une nuit, qui devient « aujourd'hui »
// sans max, avec l'icône de nuit.
static void parse_daily(JsonObjectConst fg, const char* L, WeatherData& d) {
  int di = -1;
  for (JsonObjectConst f : fg["forecasts"].as<JsonArrayConst>()) {
    const char* name = sval(f["period"]["textForecastName"][L]);
    bool night = is_night_period_name(name);
    if (!night) {
      if (di + 1 >= WD_DAILY_MAX) break;
      di++;
      WeatherDay& day = d.daily[di];
      day.dayOffset = di;
      day.high = temp_of_class(f, "high", L);
      day.iconCode = ival(f["abbreviatedForecast"]["icon"]["value"]);
      day.iconIsNight = false;
      cpy(day.text, sizeof day.text, sval(f["abbreviatedForecast"]["textSummary"][L]));
      cpy(day.summary, sizeof day.summary, sval(f["textSummary"][L]));
      day.pop = pop_of(f, L);
      if (di == 0) {
        d.today.uvIndex = ival(f["uv"]["index"][L]);
        cpy(d.today.uvCategory, sizeof d.today.uvCategory, sval(f["uv"]["category"][L]));
      }
    } else {
      if (di < 0) {
        di = 0;
        WeatherDay& first = d.daily[0];
        first.dayOffset = 0;
        first.iconCode = ival(f["abbreviatedForecast"]["icon"]["value"]);
        first.iconIsNight = true;
        cpy(first.text, sizeof first.text, sval(f["abbreviatedForecast"]["textSummary"][L]));
        cpy(first.summary, sizeof first.summary, sval(f["textSummary"][L]));
      }
      WeatherDay& day = d.daily[di];
      day.low = temp_of_class(f, "low", L);
      int p = pop_of(f, L);
      if (p > day.pop) day.pop = p;
    }
    WeatherDay& day = d.daily[di];
    if (day.precipAmount[0] == '\0') {
      JsonVariantConst amt = f["precipitation"]["accumulation"]["amount"];
      float v = fval(amt["value"][L]);
      if (!wd_isna(v)) snprintf(day.precipAmount, sizeof day.precipAmount, "%g %s", (double)v, sval(amt["units"][L]));
    }
    JsonVariantConst w0 = f["winds"]["periods"][0];
    int ws = ival(w0["speed"]["value"][L]), wg = ival(w0["gust"]["value"][L]);
    int wm = ws > wg ? ws : wg;
    if (wm > day.windMaxKmh) day.windMaxKmh = wm;
  }
  d.dailyCount = di + 1;
  if (d.dailyCount > 0) {
    d.today.high = d.daily[0].high;
    d.today.low  = d.daily[0].low;
    d.today.pop  = d.daily[0].pop;
  }
  for (JsonObjectConst t : fg["regionalNormals"]["temperature"].as<JsonArrayConst>()) {
    const char* cls = sval(t["class"][L]);
    if (strcmp(cls, "high") == 0)     d.today.normalHigh = fval(t["value"][L]);
    else if (strcmp(cls, "low") == 0) d.today.normalLow  = fval(t["value"][L]);
  }
}

static void parse_hourly(JsonObjectConst hg, const char* L, WeatherData& d) {
  int n = 0;
  for (JsonObjectConst h : hg["hourlyForecasts"].as<JsonArrayConst>()) {
    if (n >= WD_HOURLY_MAX) break;
    WeatherHour& x = d.hourly[n++];
    x.timeUtc  = parse_iso8601_utc(sval(h["timestamp"]));
    x.temp     = fval(h["temperature"]["value"][L]);
    x.iconCode = ival(h["iconCode"]["value"]);
    x.pop      = ival(h["lop"]["value"][L]);
    x.windKmh  = ival(h["wind"]["speed"]["value"][L]);
    x.gustKmh  = ival(h["wind"]["gust"]["value"][L]);
    cpy(x.windDir, sizeof x.windDir, sval(h["wind"]["direction"]["value"][L]));
    float hx = fval(h["humidex"]["value"][L]);
    float wc = fval(h["windChill"]["value"][L]);
    x.feelsLike = !wd_isna(hx) ? hx : wc;
  }
  d.hourlyCount = n;
}

static void parse_alerts(JsonArrayConst ws, const char* L, WeatherData& d) {
  int n = 0;
  for (JsonObjectConst w : ws) {
    if (n >= WD_ALERT_MAX) break;
    const char* type = sval(w["type"][L]);
    if (strcmp(type, "ended") == 0) continue;
    WeatherAlert& a = d.alerts[n++];
    cpy(a.type, sizeof a.type, type);
    cpy(a.description, sizeof a.description, sval(w["description"][L]));
    a.colour = colour_of(sval(w["alertColourLevel"][L]));
    a.expiryUtc = parse_iso8601_utc(sval(w["expiryTime"][L]));
  }
  d.alertCount = n;
}

bool ec_parse(JsonVariantConst feature, Language lang, WeatherData& out) {
  weather_data_clear(out);
  const char* L = ec_lang_key(lang);
  JsonObjectConst p = feature["properties"].as<JsonObjectConst>();
  if (p.isNull()) { cpy(out.meta.error, sizeof out.meta.error, "JSON: properties manquant"); return false; }
  JsonObjectConst cc = p["currentConditions"].as<JsonObjectConst>();
  JsonObjectConst fg = p["forecastGroup"].as<JsonObjectConst>();
  if (cc.isNull() && fg.isNull()) { cpy(out.meta.error, sizeof out.meta.error, "JSON: ni conditions ni prévisions"); return false; }

  cpy(out.meta.siteId, sizeof out.meta.siteId, sval(p["identifier"]));
  cpy(out.meta.siteName, sizeof out.meta.siteName, sval(p["name"][L]));
  cpy(out.meta.region, sizeof out.meta.region, sval(p["region"][L]));
  out.meta.lastUpdatedUtc = parse_iso8601_utc(sval(p["lastUpdated"]));

  if (!cc.isNull()) parse_current(cc, L, out);
  if (!fg.isNull()) parse_daily(fg, L, out);
  parse_hourly(p["hourlyForecastGroup"].as<JsonObjectConst>(), L, out);
  parse_alerts(p["warnings"].as<JsonArrayConst>(), L, out);
  out.sun.sunriseUtc = parse_iso8601_utc(sval(p["riseSet"]["sunrise"][L]));
  out.sun.sunsetUtc  = parse_iso8601_utc(sval(p["riseSet"]["sunset"][L]));
  out.meta.ok = true;
  return true;
}
