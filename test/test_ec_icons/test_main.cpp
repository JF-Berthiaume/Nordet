#include <unity.h>
#include "ec/ec_icons.h"

void setUp() {}
void tearDown() {}

void test_day_codes() {
  TEST_ASSERT_EQUAL(ICON_SUNNY,                 ec_icon_from_code(0, false));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_SUNNY,          ec_icon_from_code(1, false));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY,         ec_icon_from_code(2, false));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLOUDY_DAY,     ec_icon_from_code(3, false));
  TEST_ASSERT_EQUAL(ICON_SCATTERED_SHOWERS_DAY, ec_icon_from_code(6, false));
  TEST_ASSERT_EQUAL(ICON_FLURRIES,              ec_icon_from_code(8, false));
  TEST_ASSERT_EQUAL(ICON_ISOLATED_SCATTERED_TSTORMS_DAY, ec_icon_from_code(9, false));
}

void test_night_codes() {
  TEST_ASSERT_EQUAL(ICON_CLEAR_NIGHT,             ec_icon_from_code(30, true));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLEAR_NIGHT,      ec_icon_from_code(31, true));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY_NIGHT,     ec_icon_from_code(32, true));
  TEST_ASSERT_EQUAL(ICON_MOSTLY_CLOUDY_NIGHT,     ec_icon_from_code(33, true));
  TEST_ASSERT_EQUAL(ICON_SCATTERED_SHOWERS_NIGHT, ec_icon_from_code(36, true));
  TEST_ASSERT_EQUAL(ICON_ISOLATED_SCATTERED_TSTORMS_NIGHT, ec_icon_from_code(39, true));
  TEST_ASSERT_EQUAL(ICON_CLEAR_NIGHT,             ec_icon_from_code(30, false));
}

void test_day_and_night_codes_follow_hint() {
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY,       ec_icon_from_code(22, false));
  TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY_NIGHT, ec_icon_from_code(22, true));
  TEST_ASSERT_EQUAL(ICON_CLOUDY,              ec_icon_from_code(10, false));
  TEST_ASSERT_EQUAL(ICON_CLOUDY,              ec_icon_from_code(10, true));
}

void test_precipitation_codes() {
  TEST_ASSERT_EQUAL(ICON_SHOWERS_RAIN,         ec_icon_from_code(12, false));
  TEST_ASSERT_EQUAL(ICON_HEAVY_RAIN,           ec_icon_from_code(13, false));
  TEST_ASSERT_EQUAL(ICON_SLEET_HAIL,           ec_icon_from_code(14, false));
  TEST_ASSERT_EQUAL(ICON_WINTRY_MIX_RAIN_SNOW, ec_icon_from_code(15, false));
  TEST_ASSERT_EQUAL(ICON_FLURRIES,             ec_icon_from_code(16, false));
  TEST_ASSERT_EQUAL(ICON_SNOW_SHOWERS_SNOW,    ec_icon_from_code(17, false));
  TEST_ASSERT_EQUAL(ICON_BLIZZARD,             ec_icon_from_code(18, false));
  TEST_ASSERT_EQUAL(ICON_STRONG_TSTORMS,       ec_icon_from_code(19, false));
  TEST_ASSERT_EQUAL(ICON_HAZE_FOG_DUST_SMOKE,  ec_icon_from_code(24, false));
  TEST_ASSERT_EQUAL(ICON_BLOWING_SNOW,         ec_icon_from_code(25, false));
  TEST_ASSERT_EQUAL(ICON_SLEET_HAIL,           ec_icon_from_code(27, false));
  TEST_ASSERT_EQUAL(ICON_DRIZZLE,              ec_icon_from_code(28, false));
  TEST_ASSERT_EQUAL(ICON_BLOWING_SNOW,         ec_icon_from_code(40, false));
  TEST_ASSERT_EQUAL(ICON_TORNADO,              ec_icon_from_code(42, false));
  TEST_ASSERT_EQUAL(ICON_HAZE_FOG_DUST_SMOKE,  ec_icon_from_code(44, false));
  TEST_ASSERT_EQUAL(ICON_STRONG_TSTORMS,       ec_icon_from_code(46, false));
}

void test_unknown_codes_fall_back_to_cloudy() {
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(-1, false));
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(29, false));
  TEST_ASSERT_EQUAL(ICON_CLOUDY, ec_icon_from_code(99, true));
}

void test_every_official_code_maps_inside_enum() {
  for (int c = 0; c <= 48; c++) {
    TEST_ASSERT_TRUE(ec_icon_from_code(c, false) < AURA_ICON_COUNT);
    TEST_ASSERT_TRUE(ec_icon_from_code(c, true) < AURA_ICON_COUNT);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_day_codes);
  RUN_TEST(test_night_codes);
  RUN_TEST(test_day_and_night_codes_follow_hint);
  RUN_TEST(test_precipitation_codes);
  RUN_TEST(test_unknown_codes_fall_back_to_cloudy);
  RUN_TEST(test_every_official_code_maps_inside_enum);
  return UNITY_END();
}
