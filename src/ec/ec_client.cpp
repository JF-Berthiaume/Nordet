#include "ec_client.h"
#include "ec_parser.h"
#include "format.h"
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

static const char* BASE = "https://api.weather.gc.ca/collections/citypageweather-realtime/items";

// Ouvre la connexion HTTPS et lance le GET. Retourne le code HTTP (ou < 0).
// Décision D7 : pas de validation du certificat (données publiques, lecture seule).
static int ec_get(WiFiClientSecure& client, HTTPClient& http, const char* url) {
  client.setInsecure();
  client.setTimeout(20);
  http.useHTTP10(true);          // pas de « chunked » : le flux JSON est lu tel quel
  http.setTimeout(20000);
  http.setReuse(false);
  if (!http.begin(client, url)) return -100;
  return http.GET();
}

bool ec_fetch(const char* site_id, Language lang, WeatherData& out) {
  static WeatherData tmp;       // ~3 Ko : hors pile (loopTask = 8 Ko)
  char url[192];
  snprintf(url, sizeof url, "%s/%s?f=json", BASE, site_id);

  WiFiClientSecure client;
  HTTPClient http;
  uint32_t t0 = millis();
  int code = ec_get(client, http, url);
  if (code != HTTP_CODE_OK) {
    snprintf(out.meta.error, sizeof out.meta.error, "HTTP %d", code);
    http.end();
    return false;
  }

  JsonDocument filter;
  ec_build_filter(filter, lang);
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter),
                                             DeserializationOption::NestingLimit(20));
  http.end();
  if (err) {
    snprintf(out.meta.error, sizeof out.meta.error, "JSON: %s", err.c_str());
    return false;
  }
  if (!ec_parse(doc.as<JsonVariantConst>(), lang, tmp)) {
    snprintf(out.meta.error, sizeof out.meta.error, "%s", tmp.meta.error);
    return false;
  }
  tmp.meta.fetchedAtMs = millis();
  Serial.printf("ECCC %s : %lu ms, tas libre %u\n", site_id, (unsigned long)(millis() - t0), (unsigned)ESP.getFreeHeap());
  out = tmp;
  return true;
}

bool ec_fetch_aqhi(const char* location_id, time_t now_utc, WeatherAqhi& out) {
  out.valid = false;
  out.value = WD_NA;
  out.forecastUtc = 0;
  out.station[0] = '\0';
  char url[256];
  snprintf(url, sizeof url,
           "https://api.weather.gc.ca/collections/aqhi-forecasts-realtime/items?f=json&location_id=%s&sortby=-forecast_datetime&limit=40&skipGeometry=true",
           location_id);
  WiFiClientSecure client;
  HTTPClient http;
  int code = ec_get(client, http, url);
  if (code != HTTP_CODE_OK) {
    Serial.printf("AQHI %s : HTTP %d\n", location_id, code);
    http.end();
    return false;
  }
  JsonDocument filter;
  JsonObject f0 = filter["features"][0]["properties"].to<JsonObject>();
  f0["forecast_datetime"] = true;
  f0["aqhi"] = true;
  f0["location_name_fr"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter),
                                             DeserializationOption::NestingLimit(20));
  http.end();
  if (err) {
    Serial.printf("AQHI %s : JSON %s\n", location_id, err.c_str());
    return false;
  }
  // Liste décroissante : la dernière entrée dont l'heure ≥ maintenant − 1 h est l'heure courante.
  time_t best_t = 0;
  float best_v = WD_NA;
  const char* station = "";
  for (JsonObjectConst f : doc["features"].as<JsonArrayConst>()) {
    JsonObjectConst p = f["properties"];
    time_t t = parse_iso8601_utc(p["forecast_datetime"] | "");
    if (t == 0) continue;
    if (t + 3600 < now_utc) break;
    best_t = t;
    best_v = p["aqhi"].as<float>();
    station = p["location_name_fr"] | "";
  }
  if (best_t == 0 || wd_isna(best_v)) {
    Serial.printf("AQHI %s : aucune prévision pour l'heure courante\n", location_id);
    return true;
  }
  out.valid = true;
  out.value = best_v;
  out.forecastUtc = best_t;
  snprintf(out.station, sizeof out.station, "%s", station);
  Serial.printf("AQHI %s : %.0f (%s)\n", location_id, (double)best_v, station);
  return true;
}

int ec_search(const char* query, Language lang, EcSite* results, int max) {
  if (max > EC_SEARCH_MAX) max = EC_SEARCH_MAX;
  char enc[96];
  url_encode(query, enc, sizeof enc);
  char url[256];
  snprintf(url, sizeof url, "%s?f=json&q=%s&limit=%d&skipGeometry=true", BASE, enc, max);

  WiFiClientSecure client;
  HTTPClient http;
  int code = ec_get(client, http, url);
  if (code != HTTP_CODE_OK) {
    Serial.printf("Recherche ECCC : HTTP %d\n", code);
    http.end();
    return -1;
  }

  const char* L = ec_lang_key(lang);
  JsonDocument filter;
  JsonObject f0 = filter["features"][0].to<JsonObject>();
  f0["id"] = true;
  f0["properties"]["name"][L] = true;
  f0["properties"]["region"][L] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter),
                                             DeserializationOption::NestingLimit(20));
  http.end();
  if (err) {
    Serial.printf("Recherche ECCC : JSON %s\n", err.c_str());
    return -1;
  }
  int n = 0;
  for (JsonObjectConst f : doc["features"].as<JsonArrayConst>()) {
    if (n >= max) break;
    EcSite& s = results[n];
    snprintf(s.id, sizeof s.id, "%s", f["id"] | "");
    snprintf(s.name, sizeof s.name, "%s", f["properties"]["name"][L] | "");
    snprintf(s.region, sizeof s.region, "%s", f["properties"]["region"][L] | "");
    if (s.id[0]) n++;
  }
  Serial.printf("Recherche ECCC « %s » : %d résultat(s)\n", query, n);
  return n;
}
