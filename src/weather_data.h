#pragma once
#include <stdint.h>
#include <time.h>

#define WD_DAILY_MAX  7
#define WD_HOURLY_MAX 24
#define WD_ALERT_MAX  3
#define WD_NA (-999.0f)                 // flottant « absent »
static inline bool wd_isna(float v) { return v <= -998.0f; }

enum PressureTendency { TEND_UNKNOWN = 0, TEND_RISING, TEND_FALLING, TEND_STEADY };
enum AlertColour { ALERT_NONE = 0, ALERT_GREY, ALERT_YELLOW, ALERT_ORANGE, ALERT_RED };

struct WeatherCurrent {
  float temp;                 // °C
  char  condition[40];        // texte ECCC dans la langue demandée
  int   iconCode;             // code ECCC 0–48, -1 si absent
  int   humidity;             // %, -1
  int   windKmh, gustKmh;     // -1
  char  windDir[5];           // "ONO", "" si absent
  int   bearing;              // degrés, -1
  float pressureKpa;
  PressureTendency tendency;
  float dewpoint, windChill, humidex;
  char  station[40];
  time_t obsTimeUtc;          // 0 si absent
};

struct WeatherToday {
  float high, low;            // WD_NA si la période correspondante manque
  int   uvIndex;              // -1
  char  uvCategory[16];
  int   pop;                  // %, -1
  float normalHigh, normalLow;
};

struct WeatherDay {
  int   dayOffset;            // 0 = aujourd'hui, 1 = demain…
  float high, low;
  int   iconCode;             // -1
  bool  iconIsNight;          // vrai si l'icône vient d'une période de nuit (pas de jour disponible)
  int   pop;                  // -1
  char  precipAmount[16];     // "5 mm", "10 cm", ""
  int   windMaxKmh;           // -1
  char  text[96];             // texte abrégé ECCC
  char  summary[160];         // texte complet de la période (jour, ou nuit si seule)
};

struct WeatherHour {
  time_t timeUtc;             // 0 si absent
  float  temp;
  int    iconCode;
  int    pop;
  int    windKmh, gustKmh;
  char   windDir[5];
  float  feelsLike;           // humidex ou refroidissement éolien, WD_NA sinon
};

struct WeatherSun { time_t sunriseUtc, sunsetUtc; };

struct WeatherAlert {
  char type[24];              // "warning", "watch", "advisory", "statement"
  char description[160];
  AlertColour colour;
  time_t expiryUtc;
};

struct WeatherAqhi {
  bool   valid;
  float  value;               // 1–10+
  time_t forecastUtc;         // heure visée par la prévision retenue
  char   station[24];
};

struct WeatherMeta {
  char siteId[16];
  char siteName[48];
  char region[48];
  time_t lastUpdatedUtc;
  uint32_t fetchedAtMs;
  bool ok;
  char error[64];
};

struct WeatherData {
  WeatherMeta    meta;
  WeatherCurrent current;
  WeatherToday   today;
  WeatherDay     daily[WD_DAILY_MAX];  int dailyCount;
  WeatherHour    hourly[WD_HOURLY_MAX]; int hourlyCount;
  WeatherSun     sun;
  WeatherAlert   alerts[WD_ALERT_MAX]; int alertCount;
  WeatherAqhi    aqhi;
};

// Met toutes les valeurs à « absent ».
static inline void weather_data_clear(WeatherData& d) {
  d = WeatherData{};
  d.current.temp = d.current.pressureKpa = d.current.dewpoint = d.current.windChill = d.current.humidex = WD_NA;
  d.current.iconCode = d.current.humidity = d.current.windKmh = d.current.gustKmh = d.current.bearing = -1;
  d.today.high = d.today.low = d.today.normalHigh = d.today.normalLow = WD_NA;
  d.today.uvIndex = d.today.pop = -1;
  d.aqhi.value = WD_NA;
  for (int i = 0; i < WD_DAILY_MAX; i++) {
    d.daily[i].high = d.daily[i].low = WD_NA;
    d.daily[i].iconCode = d.daily[i].pop = d.daily[i].windMaxKmh = -1;
  }
  for (int i = 0; i < WD_HOURLY_MAX; i++) {
    d.hourly[i].temp = d.hourly[i].feelsLike = WD_NA;
    d.hourly[i].iconCode = d.hourly[i].pop = d.hourly[i].windKmh = d.hourly[i].gustKmh = -1;
  }
}
