#include "night_mode_rules.h"

bool night_mode_is_time(int hour, int start, int end) {
  if (hour < 0 || hour > 23 || start < 0 || start > 23 || end < 0 || end > 23) return false;
  if (start == end) return false;
  if (start < end) return hour >= start && hour < end;
  return hour >= start || hour < end;
}
