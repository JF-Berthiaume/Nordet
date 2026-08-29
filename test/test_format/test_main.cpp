#include <unity.h>
#include <string.h>
#include "format.h"
#include "weather_data.h"
#include "i18n/translations.h"

void setUp() {}
void tearDown() {}

void test_day_of_week_known_dates() {
  TEST_ASSERT_EQUAL_INT(5, day_of_week(2026, 8, 28));  // vendredi
  TEST_ASSERT_EQUAL_INT(0, day_of_week(2026, 8, 30));  // dimanche
  TEST_ASSERT_EQUAL_INT(4, day_of_week(2026, 1, 1));   // jeudi
  TEST_ASSERT_EQUAL_INT(1, day_of_week(2024, 2, 26));  // lundi (bissextile)
}

void test_format_hour_24h() {
  char b[8];
  format_hour(7, true, get_strings(LANG_EN), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("07", b);
  format_hour(13, true, get_strings(LANG_EN), b, sizeof b); TEST_ASSERT_EQUAL_STRING("13", b);
  format_hour(0, true, get_strings(LANG_FR), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("00", b);
}

void test_format_hour_12h_english() {
  char b[8];
  const LocalizedStrings* en = get_strings(LANG_EN);
  format_hour(0, false, en, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("12am", b);
  format_hour(7, false, en, b, sizeof b);  TEST_ASSERT_EQUAL_STRING("7am", b);
  format_hour(12, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("Noon", b);
  format_hour(13, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("1pm", b);
  format_hour(23, false, en, b, sizeof b); TEST_ASSERT_EQUAL_STRING("11pm", b);
}

void test_format_hour_12h_french_keeps_legacy_behaviour() {
  char b[8];
  const LocalizedStrings* fr = get_strings(LANG_FR);
  format_hour(13, false, fr, b, sizeof b); TEST_ASSERT_EQUAL_STRING("1h", b);
  format_hour(12, false, fr, b, sizeof b); TEST_ASSERT_EQUAL_STRING("Midi", b);
}

void test_format_hour_invalid() {
  char b[16];
  format_hour(24, false, get_strings(LANG_EN), b, sizeof b); TEST_ASSERT_EQUAL_STRING("Invalid hour", b);
  format_hour(-1, true, get_strings(LANG_EN), b, sizeof b);  TEST_ASSERT_EQUAL_STRING("Invalid hour", b);
}

void test_format_hour_truncates_safely() {
  char b[3];
  format_hour(0, false, get_strings(LANG_EN), b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("12", b);
}

void test_url_encode() {
  char b[64];
  url_encode("Saint-Jean", b, sizeof b);     TEST_ASSERT_EQUAL_STRING("Saint-Jean", b);
  url_encode("Québec", b, sizeof b);         TEST_ASSERT_EQUAL_STRING("Qu%C3%A9bec", b);
  url_encode("Trois Rivieres", b, sizeof b); TEST_ASSERT_EQUAL_STRING("Trois%20Rivieres", b);
  url_encode("a.b_c~d", b, sizeof b);        TEST_ASSERT_EQUAL_STRING("a.b_c~d", b);
}

void test_url_encode_truncates_safely() {
  char b[6];
  url_encode("Québec", b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("Qu%C3", b);
}

void test_parse_iso8601_utc() {
  TEST_ASSERT_EQUAL_INT64(1787976000, (long long)parse_iso8601_utc("2026-08-29T04:00:00Z"));
  TEST_ASSERT_EQUAL_INT64(1787998320, (long long)parse_iso8601_utc("2026-08-29T10:12:00Z"));
  TEST_ASSERT_EQUAL_INT64(0, (long long)parse_iso8601_utc("1970-01-01T00:00:00Z"));
  TEST_ASSERT_EQUAL_INT64(951782400, (long long)parse_iso8601_utc("2000-02-29T00:00:00Z"));
  TEST_ASSERT_EQUAL_INT64(0, (long long)parse_iso8601_utc("n'importe quoi"));
  TEST_ASSERT_EQUAL_INT64(0, (long long)parse_iso8601_utc(NULL));
  TEST_ASSERT_EQUAL_INT64(0, (long long)parse_iso8601_utc("2026-13-01T00:00:00Z"));
}

void test_is_night_period_name() {
  TEST_ASSERT_TRUE(is_night_period_name("Tonight"));
  TEST_ASSERT_TRUE(is_night_period_name("Saturday night"));
  TEST_ASSERT_TRUE(is_night_period_name("Ce soir et cette nuit"));
  TEST_ASSERT_TRUE(is_night_period_name("Samedi soir et nuit"));
  TEST_ASSERT_FALSE(is_night_period_name("Today"));
  TEST_ASSERT_FALSE(is_night_period_name("Aujourd'hui"));
  TEST_ASSERT_FALSE(is_night_period_name("Samedi"));
  TEST_ASSERT_FALSE(is_night_period_name(""));
  TEST_ASSERT_FALSE(is_night_period_name(NULL));
}

void test_ec_pop_from_text() {
  TEST_ASSERT_EQUAL_INT(30, ec_pop_from_text("Ennuagement. 30 pour cent de probabilité d'averses au cours de la nuit."));
  TEST_ASSERT_EQUAL_INT(30, ec_pop_from_text("Increasing cloudiness. 30 percent chance of showers overnight."));
  TEST_ASSERT_EQUAL_INT(70, ec_pop_from_text("Nuageux avec 70 pour cent de probabilité d'averses. Maximum 21."));
  TEST_ASSERT_EQUAL_INT(-1, ec_pop_from_text("Averses. Maximum 21."));
  TEST_ASSERT_EQUAL_INT(-1, ec_pop_from_text("Vents du sud-ouest de 20 km/h. Minimum 18."));
  TEST_ASSERT_EQUAL_INT(-1, ec_pop_from_text(""));
  TEST_ASSERT_EQUAL_INT(-1, ec_pop_from_text(NULL));
}

void test_to_display_temp() {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.3f, to_display_temp(16.3f, false));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 32.0f, to_display_temp(0.0f, true));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.4f, to_display_temp(-18.0f, true));
  TEST_ASSERT_TRUE(wd_isna(to_display_temp(WD_NA, true)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_day_of_week_known_dates);
  RUN_TEST(test_format_hour_24h);
  RUN_TEST(test_format_hour_12h_english);
  RUN_TEST(test_format_hour_12h_french_keeps_legacy_behaviour);
  RUN_TEST(test_format_hour_invalid);
  RUN_TEST(test_format_hour_truncates_safely);
  RUN_TEST(test_url_encode);
  RUN_TEST(test_url_encode_truncates_safely);
  RUN_TEST(test_parse_iso8601_utc);
  RUN_TEST(test_is_night_period_name);
  RUN_TEST(test_ec_pop_from_text);
  RUN_TEST(test_to_display_temp);
  return UNITY_END();
}
