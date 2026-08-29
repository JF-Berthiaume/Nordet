#include "format.h"
#include "weather_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int day_of_week(int y, int m, int d) {
  static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

void format_hour(int hour, bool use_24h, const LocalizedStrings* s, char* out, size_t n) {
  if (n == 0) return;
  if (hour < 0 || hour > 23) { snprintf(out, n, "%s", s->invalid_hour); return; }
  if (use_24h) { snprintf(out, n, "%02d", hour); return; }
  if (hour == 0)  { snprintf(out, n, "12%s", s->am); return; }
  if (hour == 12) { snprintf(out, n, "%s", s->noon); return; }
  snprintf(out, n, "%d%s", hour % 12, hour < 12 ? s->am : s->pm);
}

void url_encode(const char* in, char* out, size_t n) {
  if (n == 0) return;
  size_t o = 0;
  for (const unsigned char* p = (const unsigned char*)in; *p; ++p) {
    unsigned char c = *p;
    bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
    if (unreserved) {
      if (o + 1 >= n) break;
      out[o++] = (char)c;
    } else {
      if (o + 3 >= n) break;
      snprintf(out + o, n - o, "%%%02X", c);
      o += 3;
    }
  }
  out[o] = '\0';
}

// Jours depuis 1970-01-01 pour une date civile (Howard Hinnant, days_from_civil).
static long days_from_civil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (long)era * 146097 + (long)doe - 719468;
}

time_t parse_iso8601_utc(const char* s) {
  int y, mo, d, h, mi, se;
  if (!s || sscanf(s, "%4d-%2d-%2d%*1[T ]%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &se) != 6) return 0;
  if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60) return 0;
  return (time_t)days_from_civil(y, (unsigned)mo, (unsigned)d) * 86400 + h * 3600 + mi * 60 + se;
}

bool is_night_period_name(const char* name) {
  if (!name) return false;
  char low[64];
  size_t i = 0;
  for (; name[i] && i < sizeof low - 1; i++) low[i] = (char)tolower((unsigned char)name[i]);
  low[i] = '\0';
  return strstr(low, "night") != NULL || strstr(low, "nuit") != NULL;
}

int ec_pop_from_text(const char* text) {
  if (!text) return -1;
  for (const char* p = text; *p; p++) {
    if (!isdigit((unsigned char)*p)) continue;
    if (p > text && isdigit((unsigned char)p[-1])) continue;
    char* end;
    long v = strtol(p, &end, 10);
    while (*end == ' ') end++;
    if (strncmp(end, "pour cent", 9) == 0 || strncmp(end, "percent", 7) == 0 || *end == '%') {
      if (v >= 0 && v <= 100) return (int)v;
    }
    p = end - 1;
  }
  return -1;
}

float to_display_temp(float celsius, bool use_fahrenheit) {
  if (wd_isna(celsius)) return WD_NA;
  return use_fahrenheit ? celsius * 9.0f / 5.0f + 32.0f : celsius;
}
