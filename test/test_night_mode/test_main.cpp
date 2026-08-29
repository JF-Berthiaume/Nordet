#include <unity.h>
#include "night_mode_rules.h"

void setUp() {}
void tearDown() {}

void test_wraps_past_midnight() {
  TEST_ASSERT_TRUE(night_mode_is_time(22, 22, 6));
  TEST_ASSERT_TRUE(night_mode_is_time(23, 22, 6));
  TEST_ASSERT_TRUE(night_mode_is_time(0, 22, 6));
  TEST_ASSERT_TRUE(night_mode_is_time(5, 22, 6));
  TEST_ASSERT_FALSE(night_mode_is_time(6, 22, 6));
  TEST_ASSERT_FALSE(night_mode_is_time(12, 22, 6));
  TEST_ASSERT_FALSE(night_mode_is_time(21, 22, 6));
}

void test_same_day_range() {
  TEST_ASSERT_TRUE(night_mode_is_time(1, 1, 5));
  TEST_ASSERT_TRUE(night_mode_is_time(4, 1, 5));
  TEST_ASSERT_FALSE(night_mode_is_time(5, 1, 5));
  TEST_ASSERT_FALSE(night_mode_is_time(0, 1, 5));
}

void test_degenerate_and_invalid() {
  TEST_ASSERT_FALSE(night_mode_is_time(10, 8, 8));
  TEST_ASSERT_FALSE(night_mode_is_time(24, 22, 6));
  TEST_ASSERT_FALSE(night_mode_is_time(-1, 22, 6));
  TEST_ASSERT_FALSE(night_mode_is_time(3, 25, 6));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_wraps_past_midnight);
  RUN_TEST(test_same_day_range);
  RUN_TEST(test_degenerate_and_invalid);
  return UNITY_END();
}
