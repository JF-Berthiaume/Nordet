#include <unity.h>
#include <fstream>
#include <sstream>
#include <string>
#include <ArduinoJson.h>
#include "ec/ec_parser.h"
#include "weather_data.h"

void setUp() {}
void tearDown() {}

static std::string read_file(const char* path) {
  std::ifstream f(path);
  TEST_ASSERT_TRUE_MESSAGE(f.good(), path);
  std::stringstream ss; ss << f.rdbuf();
  return ss.str();
}

// Chemin réel : désérialisation AVEC le filtre (comme sur la carte), puis analyse.
static bool load(const char* path, Language lang, WeatherData& out) {
  std::string json = read_file(path);
  JsonDocument filter; ec_build_filter(filter, lang);
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json, DeserializationOption::Filter(filter));
  TEST_ASSERT_EQUAL_STRING_MESSAGE("Ok", err.c_str(), path);
  return ec_parse(doc.as<JsonVariantConst>(), lang, out);
}

#define MTL "test/fixtures/ec_montreal_2026-08-28.json"
#define NAK "test/fixtures/ec_nakusp_alerte_2026-08-28.json"
#define HIV "test/fixtures/ec_hiver_synthetique.json"

void test_montreal_meta_and_current_fr() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(MTL, LANG_FR, d));
  TEST_ASSERT_TRUE(d.meta.ok);
  TEST_ASSERT_EQUAL_STRING("qc-147", d.meta.siteId);
  TEST_ASSERT_EQUAL_STRING("Montréal", d.meta.siteName);
  TEST_ASSERT_EQUAL_STRING("secteur de l'île de Montréal", d.meta.region);
  TEST_ASSERT_EQUAL_INT64(1787972470, (long long)d.meta.lastUpdatedUtc);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 16.3f, d.current.temp);
  TEST_ASSERT_EQUAL_STRING("Généralement dégagé", d.current.condition);
  TEST_ASSERT_EQUAL_INT(31, d.current.iconCode);
  TEST_ASSERT_EQUAL_INT(69, d.current.humidity);
  TEST_ASSERT_EQUAL_INT(4, d.current.windKmh);
  TEST_ASSERT_EQUAL_INT(30, d.current.gustKmh);
  TEST_ASSERT_EQUAL_STRING("ONO", d.current.windDir);
  TEST_ASSERT_EQUAL_INT(286, d.current.bearing);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 102.0f, d.current.pressureKpa);
  TEST_ASSERT_EQUAL(TEND_RISING, d.current.tendency);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 10.6f, d.current.dewpoint);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, -2.0f, d.current.windChill);
  TEST_ASSERT_TRUE(wd_isna(d.current.humidex));
  TEST_ASSERT_EQUAL_STRING("Aéroport int. Montréal-Trudeau", d.current.station);
  TEST_ASSERT_EQUAL_INT64(1787972400, (long long)d.current.obsTimeUtc);
}

void test_montreal_sun_and_hourly() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(MTL, LANG_FR, d));
  TEST_ASSERT_EQUAL_INT64(1787998320, (long long)d.sun.sunriseUtc);
  TEST_ASSERT_EQUAL_INT64(1788046680, (long long)d.sun.sunsetUtc);
  TEST_ASSERT_EQUAL_INT(24, d.hourlyCount);
  TEST_ASSERT_EQUAL_INT64(1787976000, (long long)d.hourly[0].timeUtc);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, d.hourly[0].temp);
  TEST_ASSERT_EQUAL_INT(30, d.hourly[0].iconCode);
  TEST_ASSERT_EQUAL_INT(0, d.hourly[0].pop);
  TEST_ASSERT_EQUAL_INT(10, d.hourly[0].windKmh);
  TEST_ASSERT_EQUAL_INT(-1, d.hourly[0].gustKmh);
  TEST_ASSERT_EQUAL_STRING("O", d.hourly[0].windDir);
  TEST_ASSERT_TRUE(wd_isna(d.hourly[0].feelsLike));
  TEST_ASSERT_EQUAL_INT64(1788058800, (long long)d.hourly[23].timeUtc);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, d.hourly[23].temp);
  TEST_ASSERT_EQUAL_INT(33, d.hourly[23].iconCode);
  TEST_ASSERT_EQUAL_STRING("SO", d.hourly[23].windDir);
}

void test_montreal_daily_pairing_evening_issue() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(MTL, LANG_FR, d));
  TEST_ASSERT_EQUAL_INT(7, d.dailyCount);
  // [0] « Ce soir et cette nuit » : pas de max, icône de nuit
  TEST_ASSERT_EQUAL_INT(0, d.daily[0].dayOffset);
  TEST_ASSERT_TRUE(wd_isna(d.daily[0].high));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f, d.daily[0].low);
  TEST_ASSERT_EQUAL_INT(31, d.daily[0].iconCode);
  TEST_ASSERT_TRUE(d.daily[0].iconIsNight);
  TEST_ASSERT_EQUAL_STRING("Quelques nuages", d.daily[0].text);
  TEST_ASSERT_EQUAL_INT(-1, d.daily[0].pop);
  TEST_ASSERT_EQUAL_STRING("", d.daily[0].precipAmount);
  TEST_ASSERT_EQUAL_INT(20, d.daily[0].windMaxKmh);
  // [1] Samedi + Samedi soir et nuit
  TEST_ASSERT_EQUAL_INT(1, d.daily[1].dayOffset);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 24.0f, d.daily[1].high);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 18.0f, d.daily[1].low);
  TEST_ASSERT_EQUAL_INT(1, d.daily[1].iconCode);
  TEST_ASSERT_FALSE(d.daily[1].iconIsNight);
  TEST_ASSERT_EQUAL_STRING("Généralement ensoleillé", d.daily[1].text);
  TEST_ASSERT_EQUAL_STRING_LEN("Généralement ensoleillé. Vents devenant du sud-ouest", d.daily[1].summary, 52);
  TEST_ASSERT_EQUAL_STRING_LEN("Partiellement nuageux. Devenant dégagé ce soir.", d.daily[0].summary, 47);
  TEST_ASSERT_EQUAL_INT(30, d.daily[1].pop);        // « 30 pour cent » vient de la nuit
  TEST_ASSERT_EQUAL_INT(20, d.daily[1].windMaxKmh);
  // [2] Dimanche
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 21.0f, d.daily[2].high);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f, d.daily[2].low);
  TEST_ASSERT_EQUAL_INT(12, d.daily[2].iconCode);
  TEST_ASSERT_EQUAL_STRING("Averses", d.daily[2].text);
  TEST_ASSERT_EQUAL_INT(70, d.daily[2].pop);
  // [6] Jeudi : dernier jour, pas de nuit
  TEST_ASSERT_EQUAL_INT(6, d.daily[6].dayOffset);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 21.0f, d.daily[6].high);
  TEST_ASSERT_TRUE(wd_isna(d.daily[6].low));
  TEST_ASSERT_EQUAL_INT(70, d.daily[6].pop);
  // today
  TEST_ASSERT_TRUE(wd_isna(d.today.high));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f, d.today.low);
  TEST_ASSERT_EQUAL_INT(-1, d.today.uvIndex);      // l'UV de samedi n'est pas celui d'aujourd'hui
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 23.0f, d.today.normalHigh);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 13.0f, d.today.normalLow);
  TEST_ASSERT_EQUAL_INT(0, d.alertCount);
}

void test_montreal_english() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(MTL, LANG_EN, d));
  TEST_ASSERT_EQUAL_STRING("Montréal", d.meta.siteName);
  TEST_ASSERT_EQUAL_STRING("Mainly Clear", d.current.condition);
  TEST_ASSERT_EQUAL_STRING("Mainly sunny", d.daily[1].text);
  TEST_ASSERT_EQUAL_INT(30, d.daily[1].pop);        // « 30 percent »
  TEST_ASSERT_EQUAL(TEND_RISING, d.current.tendency);
  TEST_ASSERT_EQUAL_STRING("WNW", d.current.windDir);
}

void test_nakusp_alert_and_missing_condition() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(NAK, LANG_FR, d));
  TEST_ASSERT_EQUAL_STRING("Nakusp", d.meta.siteName);
  TEST_ASSERT_EQUAL_STRING("", d.current.condition);   // absent chez ECCC pour ce site
  TEST_ASSERT_EQUAL_INT(1, d.alertCount);
  TEST_ASSERT_EQUAL_STRING("warning", d.alerts[0].type);
  TEST_ASSERT_EQUAL_STRING("AVERTISSEMENT JAUNE - QUALITÉ DE L'AIR", d.alerts[0].description);
  TEST_ASSERT_EQUAL(ALERT_YELLOW, d.alerts[0].colour);
  TEST_ASSERT_EQUAL_INT64(1788002168, (long long)d.alerts[0].expiryUtc);
  WeatherData e;
  TEST_ASSERT_TRUE(load(NAK, LANG_EN, e));
  TEST_ASSERT_EQUAL_STRING("YELLOW WARNING - AIR QUALITY", e.alerts[0].description);
}

void test_winter_morning_issue_snow_windchill_red_alert() {
  WeatherData d;
  TEST_ASSERT_TRUE(load(HIV, LANG_FR, d));
  TEST_ASSERT_FLOAT_WITHIN(0.05f, -18.4f, d.current.temp);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -27.0f, d.current.windChill);
  TEST_ASSERT_EQUAL(TEND_FALLING, d.current.tendency);
  TEST_ASSERT_EQUAL_INT(2, d.dailyCount);           // Aujourd'hui + Ce soir = 1 jour, Samedi = 1 jour
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -15.0f, d.daily[0].high);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -22.0f, d.daily[0].low);
  TEST_ASSERT_EQUAL_INT(17, d.daily[0].iconCode);
  TEST_ASSERT_FALSE(d.daily[0].iconIsNight);
  TEST_ASSERT_EQUAL_STRING("10 cm", d.daily[0].precipAmount);
  TEST_ASSERT_EQUAL_INT(60, d.daily[0].pop);
  TEST_ASSERT_EQUAL_INT(50, d.daily[0].windMaxKmh);
  TEST_ASSERT_EQUAL_STRING("Neige", d.daily[0].text);
  TEST_ASSERT_EQUAL_INT(1, d.today.uvIndex);
  TEST_ASSERT_EQUAL_STRING("bas", d.today.uvCategory);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -10.0f, d.daily[1].high);
  TEST_ASSERT_TRUE(wd_isna(d.daily[1].low));
  TEST_ASSERT_EQUAL_INT(2, d.hourlyCount);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -27.0f, d.hourly[0].feelsLike);
  TEST_ASSERT_EQUAL_INT(70, d.hourly[0].pop);
  TEST_ASSERT_EQUAL_INT(45, d.hourly[0].gustKmh);
  TEST_ASSERT_EQUAL_INT(1, d.alertCount);           // l'alerte « ended » est ignorée
  TEST_ASSERT_EQUAL(ALERT_RED, d.alerts[0].colour);
  TEST_ASSERT_EQUAL_STRING("AVERTISSEMENT ROUGE - TEMPÊTE HIVERNALE", d.alerts[0].description);
  TEST_ASSERT_EQUAL_INT64(1768521600, (long long)d.alerts[0].expiryUtc);
}

void test_rejects_empty_or_malformed() {
  JsonDocument doc;
  WeatherData d;
  deserializeJson(doc, "{}");
  TEST_ASSERT_FALSE(ec_parse(doc.as<JsonVariantConst>(), LANG_FR, d));
  TEST_ASSERT_TRUE(strlen(d.meta.error) > 0);
  deserializeJson(doc, "{\"type\":\"Feature\",\"properties\":{\"name\":{\"fr\":\"X\"}}}");
  TEST_ASSERT_FALSE(ec_parse(doc.as<JsonVariantConst>(), LANG_FR, d));
  TEST_ASSERT_FALSE(d.meta.ok);
}

void test_partial_feature_is_tolerated() {
  JsonDocument doc;
  WeatherData d;
  deserializeJson(doc, "{\"properties\":{\"identifier\":\"qc-1\",\"currentConditions\":{\"temperature\":{\"value\":{\"fr\":5.5}}}}}");
  TEST_ASSERT_TRUE(ec_parse(doc.as<JsonVariantConst>(), LANG_FR, d));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.5f, d.current.temp);
  TEST_ASSERT_EQUAL_INT(-1, d.current.iconCode);
  TEST_ASSERT_EQUAL_INT(0, d.dailyCount);
  TEST_ASSERT_EQUAL_INT(0, d.hourlyCount);
  TEST_ASSERT_EQUAL_INT(0, d.alertCount);
  TEST_ASSERT_EQUAL_INT64(0, (long long)d.sun.sunriseUtc);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_montreal_meta_and_current_fr);
  RUN_TEST(test_montreal_sun_and_hourly);
  RUN_TEST(test_montreal_daily_pairing_evening_issue);
  RUN_TEST(test_montreal_english);
  RUN_TEST(test_nakusp_alert_and_missing_condition);
  RUN_TEST(test_winter_morning_issue_snow_windchill_red_alert);
  RUN_TEST(test_rejects_empty_or_malformed);
  RUN_TEST(test_partial_feature_is_tolerated);
  return UNITY_END();
}
